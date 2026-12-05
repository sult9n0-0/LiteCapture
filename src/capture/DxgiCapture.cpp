#include "DxgiCapture.h"

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>

#include <QDebug>
#include <QPainter>
#include <cstring>
#include <chrono>

static void drawCursor(QImage& image, const RECT& outputRect)
{
    CURSORINFO cursor{};
    cursor.cbSize = sizeof(CURSORINFO);

    if (!GetCursorInfo(&cursor) || cursor.flags != CURSOR_SHOWING)
        return;

    ICONINFO info{};

    if (!GetIconInfo(cursor.hCursor, &info))
        return;

    HBITMAP source = info.hbmColor ? info.hbmColor : info.hbmMask;
    BITMAP sourceInfo{};

    if (source && GetObject(source, sizeof(BITMAP), &sourceInfo))
    {
        const int width = sourceInfo.bmWidth;
        const int height = info.hbmColor
            ? sourceInfo.bmHeight : sourceInfo.bmHeight / 2;

        HDC dc = CreateCompatibleDC(nullptr);

        BITMAPINFO bitmap{};
        bitmap.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bitmap.bmiHeader.biWidth = width;
        bitmap.bmiHeader.biHeight = -height;
        bitmap.bmiHeader.biPlanes = 1;
        bitmap.bmiHeader.biBitCount = 32;
        bitmap.bmiHeader.biCompression = BI_RGB;

        void* pixels = nullptr;
        HBITMAP dib = dc ? CreateDIBSection(
            dc, &bitmap, DIB_RGB_COLORS, &pixels, nullptr, 0
        ) : nullptr;

        if (dib && pixels)
        {
            HGDIOBJ oldBitmap = SelectObject(dc, dib);

            DrawIconEx(dc, 0, 0, cursor.hCursor,
                       width, height, 0, nullptr, DI_NORMAL);

            QImage cursorImage(
                static_cast<uchar*>(pixels),
                width, height, width * 4,
                QImage::Format_ARGB32
            );

            const int x = cursor.ptScreenPos.x
                - outputRect.left - info.xHotspot;
            const int y = cursor.ptScreenPos.y
                - outputRect.top - info.yHotspot;

            QPainter painter(&image);
            painter.drawImage(x, y, cursorImage);

            SelectObject(dc, oldBitmap);
        }

        if (dib) DeleteObject(dib);
        if (dc) DeleteDC(dc);
    }

    if (info.hbmColor) DeleteObject(info.hbmColor);
    if (info.hbmMask) DeleteObject(info.hbmMask);
}
DxgiCapture::DxgiCapture(QObject* parent)
    : QObject(parent)
{
}

DxgiCapture::~DxgiCapture()
{
    stop();
}

void DxgiCapture::start()
{
    if (running.exchange(true))
        return;

    workerThread = std::thread(
        &DxgiCapture::captureLoop,
        this
    );
}

void DxgiCapture::stop()
{
    running = false;

    if (workerThread.joinable())
        workerThread.join();
}

void DxgiCapture::setTargetFps(int fps)
{
    if (fps < 1) fps = 1;
    if (fps > 240) fps = 240;

    targetFps.store(fps);
}

void DxgiCapture::captureLoop()
{
    qDebug() << "DXGI capture worker started.";

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGIOutputDuplication* duplication = nullptr;
    IDXGIDevice* dxgiDevice = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIOutput* output = nullptr;
    IDXGIOutput1* output1 = nullptr;
    ID3D11Texture2D* stagingTexture = nullptr;
    int acquiredFrames = 0;
    int captureWidth = 0;
    int captureHeight = 0;
    QImage frameBuffer;
    double totalReadbackMs = 0.0;
    double totalCopyMs = 0.0;
    double totalCursorMs = 0.0;
    int timingFrames = 0;
    auto timingReport = std::chrono::steady_clock::now();
    auto nextFrameTime = std::chrono::steady_clock::time_point{};
    DXGI_OUTPUT_DESC outputDesc{};
    RECT outputRect{};

    HRESULT result = D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr,
        0,
        D3D11_SDK_VERSION,
        &device,
        nullptr,
        &context
    );

    if (FAILED(result))
    {
        emit captureError("Direct3D device creation failed.");
        goto cleanup;
    }

    result = device->QueryInterface(
        __uuidof(IDXGIDevice),
        reinterpret_cast<void**>(&dxgiDevice)
    );

    if (FAILED(result))
    {
        emit captureError("Could not obtain DXGI device.");
        goto cleanup;
    }

    result = dxgiDevice->GetAdapter(&adapter);

    if (FAILED(result))
    {
        emit captureError("Could not obtain DXGI adapter.");
        goto cleanup;
    }

    result = adapter->EnumOutputs(0, &output);

    if (FAILED(result))
    {
        emit captureError("Could not locate primary display.");
        goto cleanup;
    }

    output->GetDesc(&outputDesc);
    outputRect = outputDesc.DesktopCoordinates;

    result = output->QueryInterface(
        __uuidof(IDXGIOutput1),
        reinterpret_cast<void**>(&output1)
    );

    if (FAILED(result))
    {
        emit captureError("Could not obtain DXGI output interface.");
        goto cleanup;
    }

    result = output1->DuplicateOutput(device, &duplication);

    if (FAILED(result))
    {
        emit captureError("Desktop duplication initialization failed.");
        goto cleanup;
    }

    qDebug() << "DXGI desktop duplication initialized.";

    while (running)
    {
        DXGI_OUTDUPL_FRAME_INFO frameInfo{};
        IDXGIResource* desktopResource = nullptr;

        result = duplication->AcquireNextFrame(
            100,
            &frameInfo,
            &desktopResource
        );

        if (result == DXGI_ERROR_WAIT_TIMEOUT)
            continue;

        if (FAILED(result))
        {
            if (result == DXGI_ERROR_ACCESS_LOST || result == DXGI_ERROR_INVALID_CALL)
            {
                qDebug() << "DXGI access lost. Recovering desktop duplication...";

                if (duplication)
                {
                    duplication->Release();
                    duplication = nullptr;
                }

                if (stagingTexture)
                {
                    stagingTexture->Release();
                    stagingTexture = nullptr;
                }

                captureWidth = 0;
                captureHeight = 0;

                while (running)
                {
                    if (output1)
                    {
                        output1->Release();
                        output1 = nullptr;
                    }

                    if (output)
                    {
                        output->Release();
                        output = nullptr;
                    }

                    result = adapter->EnumOutputs(0, &output);

                    if (SUCCEEDED(result))
                        result = output->GetDesc(&outputDesc);

                    if (SUCCEEDED(result))
                    {
                        outputRect = outputDesc.DesktopCoordinates;

                        result = output->QueryInterface(
                            __uuidof(IDXGIOutput1),
                            reinterpret_cast<void**>(&output1)
                        );
                    }

                    if (SUCCEEDED(result))
                    {
                        result = output1->DuplicateOutput(
                            device,
                            &duplication
                        );
                    }

                    if (SUCCEEDED(result))
                    {
                        nextFrameTime = {};

                        qDebug() << "DXGI desktop duplication recovered.";
                        break;
                    }

                    if (output1)
                    {
                        output1->Release();
                        output1 = nullptr;
                    }

                    if (output)
                    {
                        output->Release();
                        output = nullptr;
                    }

                    qDebug() << "DXGI recovery retry failed. HRESULT:"
                             << Qt::hex
                             << static_cast<unsigned int>(result);

                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(500)
                    );
                }

                continue;
            }

            qDebug() << "DXGI AcquireNextFrame failed. HRESULT:"
                     << Qt::hex
                     << static_cast<unsigned int>(result);

            if (result == DXGI_ERROR_DEVICE_REMOVED)
                emit captureError("DXGI graphics device was removed.");
            else
                emit captureError("DXGI frame acquisition failed.");

            break;
        }

        const auto now = std::chrono::steady_clock::now();
        const int fps = targetFps.load();

        if (now < nextFrameTime)
        {
            desktopResource->Release();
            const HRESULT releaseResult = duplication->ReleaseFrame();
            if (FAILED(releaseResult))
                qDebug() << "ReleaseFrame failed:" << Qt::hex
                         << static_cast<unsigned int>(releaseResult);
            continue;
        }

        nextFrameTime = now +
            std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                std::chrono::duration<double>(1.0 / fps)
            );

        ID3D11Texture2D* desktopTexture = nullptr;

        result = desktopResource->QueryInterface(
            __uuidof(ID3D11Texture2D),
            reinterpret_cast<void**>(&desktopTexture)
        );

        if (SUCCEEDED(result))
        {
            D3D11_TEXTURE2D_DESC desc{};
            desktopTexture->GetDesc(&desc);

            if (!stagingTexture)
            {
                D3D11_TEXTURE2D_DESC stagingDesc = desc;
                stagingDesc.Usage = D3D11_USAGE_STAGING;
                stagingDesc.BindFlags = 0;
                stagingDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                stagingDesc.MiscFlags = 0;

                result = device->CreateTexture2D(
                    &stagingDesc,
                    nullptr,
                    &stagingTexture
                );

                if (SUCCEEDED(result))
                {
                    captureWidth = desc.Width;
                    captureHeight = desc.Height;
                }
            }

            if (stagingTexture)
            {
                const auto readbackStart = std::chrono::steady_clock::now();

                context->CopyResource(stagingTexture, desktopTexture);

                D3D11_MAPPED_SUBRESOURCE mapped{};

                result = context->Map(
                    stagingTexture,
                    0,
                    D3D11_MAP_READ,
                    0,
                    &mapped
                );

                const auto readbackEnd = std::chrono::steady_clock::now();

                if (SUCCEEDED(result))
                {
                    totalReadbackMs +=
                        std::chrono::duration<double, std::milli>(
                            readbackEnd - readbackStart
                        ).count();

                    if (frameBuffer.size() != QSize(captureWidth, captureHeight))
                    {
                        frameBuffer = QImage(
                            captureWidth,
                            captureHeight,
                            QImage::Format_ARGB32
                        );
                    }

                    const auto copyStart = std::chrono::steady_clock::now();

                    for (int y = 0; y < captureHeight; ++y)
                    {
                        std::memcpy(
                            frameBuffer.scanLine(y),
                            static_cast<const char*>(mapped.pData)
                                + y * mapped.RowPitch,
                            captureWidth * 4
                        );
                    }

                    const auto copyEnd = std::chrono::steady_clock::now();

                    totalCopyMs +=
                        std::chrono::duration<double, std::milli>(
                            copyEnd - copyStart
                        ).count();

                    context->Unmap(stagingTexture, 0);

                    const auto cursorStart = std::chrono::steady_clock::now();
                    drawCursor(frameBuffer, outputRect);
                    const auto cursorEnd = std::chrono::steady_clock::now();

                    totalCursorMs +=
                        std::chrono::duration<double, std::milli>(
                            cursorEnd - cursorStart
                        ).count();

                    emit frameReady(frameBuffer);

                    ++timingFrames;

                    const auto reportNow = std::chrono::steady_clock::now();

                    if (std::chrono::duration<double>(
                            reportNow - timingReport
                        ).count() >= 2.0)
                    {
                        if (timingFrames > 0)
                        {
                            qDebug() << "Capture stage averages:"
                                     << "Readback:"
                                     << totalReadbackMs / timingFrames << "ms"
                                     << "| Pixel copy:"
                                     << totalCopyMs / timingFrames << "ms"
                                     << "| Cursor:"
                                     << totalCursorMs / timingFrames << "ms";
                        }

                        totalReadbackMs = 0.0;
                        totalCopyMs = 0.0;
                        totalCursorMs = 0.0;
                        timingFrames = 0;
                        timingReport = reportNow;
                    }
                }
            }

            desktopTexture->Release();
        }

        desktopResource->Release();
        const HRESULT releaseResult = duplication->ReleaseFrame();
        if (FAILED(releaseResult))
            qDebug() << "ReleaseFrame failed:" << Qt::hex
                     << static_cast<unsigned int>(releaseResult);

        ++acquiredFrames;

        if (acquiredFrames % 120 == 0)
            qDebug() << "DXGI frames acquired:" << acquiredFrames;
    }

cleanup:
    if (stagingTexture) stagingTexture->Release();
    if (duplication) duplication->Release();
    if (output1) output1->Release();
    if (output) output->Release();
    if (adapter) adapter->Release();
    if (dxgiDevice) dxgiDevice->Release();
    if (context) context->Release();
    if (device) device->Release();

    qDebug() << "DXGI capture worker stopped.";
}

