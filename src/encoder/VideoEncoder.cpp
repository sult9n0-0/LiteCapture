#include "VideoEncoder.h"

#include <QImage>
#include <cstring>

VideoEncoder::VideoEncoder() = default;

VideoEncoder::~VideoEncoder()
{
    close();
}

bool VideoEncoder::open(
    const QString& filePath,
    int width,
    int height,
    int framesPerSecond)
{
    close();

    if (width <= 0 || height <= 0 ||
        width % 2 || height % 2 ||
        framesPerSecond <= 0 || filePath.isEmpty())
        return false;

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    if (hr == S_OK || hr == S_FALSE)
        comInitialized = true;
    else if (hr != RPC_E_CHANGED_MODE)
        return false;

    hr = MFStartup(MF_VERSION, MFSTARTUP_FULL);
    if (FAILED(hr))
    {
        close();
        return false;
    }

    mediaFoundationStarted = true;

    videoWidth = width;
    videoHeight = height;
    frameDuration = 10000000LL / framesPerSecond;
    frameCount = 0;

    const std::wstring path = filePath.toStdWString();

    hr = MFCreateSinkWriterFromURL(
        path.c_str(), nullptr, nullptr, &sinkWriter
    );

    if (FAILED(hr))
    {
        close();
        return false;
    }

    IMFMediaType* outputType = nullptr;
    IMFMediaType* inputType = nullptr;

    hr = MFCreateMediaType(&outputType);

    if (SUCCEEDED(hr))
        hr = outputType->SetGUID(
            MF_MT_MAJOR_TYPE, MFMediaType_Video);

    if (SUCCEEDED(hr))
        hr = outputType->SetGUID(
            MF_MT_SUBTYPE, MFVideoFormat_H264);

    if (SUCCEEDED(hr))
        hr = outputType->SetUINT32(
            MF_MT_AVG_BITRATE, 8000000);

    if (SUCCEEDED(hr))
        hr = MFSetAttributeSize(
            outputType, MF_MT_FRAME_SIZE, width, height);

    if (SUCCEEDED(hr))
        hr = MFSetAttributeRatio(
            outputType, MF_MT_FRAME_RATE,
            framesPerSecond, 1);

    if (SUCCEEDED(hr))
        hr = MFSetAttributeRatio(
            outputType, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);

    if (SUCCEEDED(hr))
        hr = outputType->SetUINT32(
            MF_MT_INTERLACE_MODE,
            MFVideoInterlace_Progressive);

    if (SUCCEEDED(hr))
        hr = sinkWriter->AddStream(
            outputType, &streamIndex);

    if (outputType)
        outputType->Release();

    if (SUCCEEDED(hr))
        hr = MFCreateMediaType(&inputType);

    if (SUCCEEDED(hr))
        hr = inputType->SetGUID(
            MF_MT_MAJOR_TYPE, MFMediaType_Video);

    if (SUCCEEDED(hr))
        hr = inputType->SetGUID(
            MF_MT_SUBTYPE, MFVideoFormat_RGB32);

    if (SUCCEEDED(hr))
        hr = inputType->SetUINT32(
            MF_MT_DEFAULT_STRIDE, width * 4);

    if (SUCCEEDED(hr))
        hr = MFSetAttributeSize(
            inputType, MF_MT_FRAME_SIZE, width, height);

    if (SUCCEEDED(hr))
        hr = MFSetAttributeRatio(
            inputType, MF_MT_FRAME_RATE,
            framesPerSecond, 1);

    if (SUCCEEDED(hr))
        hr = MFSetAttributeRatio(
            inputType, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);

    if (SUCCEEDED(hr))
        hr = inputType->SetUINT32(
            MF_MT_INTERLACE_MODE,
            MFVideoInterlace_Progressive);

    if (SUCCEEDED(hr))
        hr = sinkWriter->SetInputMediaType(
            streamIndex, inputType, nullptr);

    if (inputType)
        inputType->Release();

    if (SUCCEEDED(hr))
        hr = sinkWriter->BeginWriting();

    if (FAILED(hr))
    {
        close();
        return false;
    }

    opened = true;
    return true;
}

bool VideoEncoder::writeFrame(const QImage& image, LONGLONG timestamp)
{
    if (!opened || image.isNull())
        return false;

    QImage frame = image.scaled(
        videoWidth, videoHeight,
        Qt::IgnoreAspectRatio,
        Qt::FastTransformation
    ).convertToFormat(QImage::Format_RGB32);

    IMFMediaBuffer* buffer = nullptr;
    IMFSample* sample = nullptr;

    const DWORD bufferSize =
        static_cast<DWORD>(frame.sizeInBytes());

    HRESULT hr = MFCreateMemoryBuffer(
        bufferSize, &buffer);

    if (SUCCEEDED(hr))
    {
        BYTE* destination = nullptr;
        DWORD maximumLength = 0;

        hr = buffer->Lock(
            &destination, &maximumLength, nullptr);

        if (SUCCEEDED(hr))
        {
            std::memcpy(
                destination,
                frame.constBits(),
                bufferSize
            );

            buffer->Unlock();
            hr = buffer->SetCurrentLength(bufferSize);
        }
    }

    if (SUCCEEDED(hr))
        hr = MFCreateSample(&sample);

    if (SUCCEEDED(hr))
        hr = sample->AddBuffer(buffer);

    if (SUCCEEDED(hr))
        hr = sample->SetSampleTime(timestamp);

    if (SUCCEEDED(hr))
        hr = sample->SetSampleDuration(frameDuration);

    if (SUCCEEDED(hr))
        hr = sinkWriter->WriteSample(streamIndex, sample);

    if (sample)
        sample->Release();

    if (buffer)
        buffer->Release();

    if (SUCCEEDED(hr))
        ++frameCount;

    return SUCCEEDED(hr);
}

void VideoEncoder::close()
{
    if (sinkWriter)
    {
        if (opened)
            sinkWriter->Finalize();

        sinkWriter->Release();
        sinkWriter = nullptr;
    }

    opened = false;

    if (mediaFoundationStarted)
    {
        MFShutdown();
        mediaFoundationStarted = false;
    }

    if (comInitialized)
    {
        CoUninitialize();
        comInitialized = false;
    }
}

bool VideoEncoder::isOpen() const
{
    return opened;
}

