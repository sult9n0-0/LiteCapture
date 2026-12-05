#include "ScreenCapture.h"

#include <QGuiApplication>
#include <QScreen>
#include <QPixmap>
#include <QPainter>
#include <windows.h>
#include <cstring>
#include <QElapsedTimer>
#include <QDebug>

ScreenCapture::ScreenCapture(QObject* parent)
    : QObject(parent)
{
    connect(&timer, &QTimer::timeout,
            this, &ScreenCapture::captureFrame);
}

void ScreenCapture::start(int framesPerSecond)
{
    if (capturing)
        return;

    framesPerSecond = qBound(1, framesPerSecond, 60);
    capturing = true;

    captureFrame();
    timer.start(1000 / framesPerSecond);
}

void ScreenCapture::stop()
{
    timer.stop();
    capturing = false;
}

bool ScreenCapture::isCapturing() const
{
    return capturing;
}

void ScreenCapture::captureFrame()
{
    QElapsedTimer captureClock;
    captureClock.start();
    QScreen* screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;

    QPixmap frame = screen->grabWindow(0);
    if (frame.isNull())
        return;

    QImage image = frame.toImage().convertToFormat(
        QImage::Format_ARGB32
    );

    CURSORINFO cursor{};
    cursor.cbSize = sizeof(CURSORINFO);

    if (GetCursorInfo(&cursor) &&
        cursor.flags == CURSOR_SHOWING)
    {
        ICONINFO info{};

        if (GetIconInfo(cursor.hCursor, &info))
        {
            HBITMAP source = info.hbmColor
                ? info.hbmColor : info.hbmMask;

            BITMAP sourceInfo{};

            if (source &&
                GetObject(source, sizeof(BITMAP), &sourceInfo))
            {
                const int width = sourceInfo.bmWidth;
                const int height = info.hbmColor
                    ? sourceInfo.bmHeight
                    : sourceInfo.bmHeight / 2;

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
                    dc, &bitmap, DIB_RGB_COLORS,
                    &pixels, nullptr, 0
                ) : nullptr;

                if (dib && pixels)
                {
                    HGDIOBJ oldBitmap = SelectObject(dc, dib);

                    DrawIconEx(
                        dc, 0, 0, cursor.hCursor,
                        width, height, 0, nullptr, DI_NORMAL
                    );

                    QImage cursorImage(
                        static_cast<uchar*>(pixels),
                        width, height, width * 4,
                        QImage::Format_ARGB32
                    );

                    const QRect geometry = screen->geometry();
                    const int x = cursor.ptScreenPos.x
                        - geometry.left() - info.xHotspot;
                    const int y = cursor.ptScreenPos.y
                        - geometry.top() - info.yHotspot;

                    QPainter painter(&image);
                    painter.drawImage(x, y, cursorImage);

                    SelectObject(dc, oldBitmap);
                }

                if (dib)
                    DeleteObject(dib);
                if (dc)
                    DeleteDC(dc);
            }

            if (info.hbmColor)
                DeleteObject(info.hbmColor);
            if (info.hbmMask)
                DeleteObject(info.hbmMask);
        }
    }

    static QElapsedTimer reportClock;
    static int frameCount = 0;
    static qint64 totalCaptureNs = 0;

    if (!reportClock.isValid())
        reportClock.start();

    ++frameCount;
    totalCaptureNs += captureClock.nsecsElapsed();

    if (reportClock.elapsed() >= 2000)
    {
        const double averageMs =
            totalCaptureNs / 1000000.0 / frameCount;

        qDebug() << "Capture FPS:"
                 << frameCount * 1000.0 / reportClock.elapsed()
                 << "| Average capture time:"
                 << averageMs << "ms";

        frameCount = 0;
        totalCaptureNs = 0;
        reportClock.restart();
    }
    emit frameReady(image);
}






