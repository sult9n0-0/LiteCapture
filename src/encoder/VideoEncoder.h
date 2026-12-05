#pragma once

#include <windows.h>
#include <QString>
#include <QImage>

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

class VideoEncoder
{
public:
    VideoEncoder();
    ~VideoEncoder();

    bool open(
        const QString& filePath,
        int width,
        int height,
        int framesPerSecond
    );

    bool writeFrame(const QImage& image, LONGLONG timestamp);
    void close();

    bool isOpen() const;

private:
    IMFSinkWriter* sinkWriter = nullptr;
    DWORD streamIndex = 0;
    int videoWidth = 0;
    int videoHeight = 0;
    LONGLONG frameDuration = 0;
    LONGLONG frameCount = 0;
    bool opened = false;
    bool mediaFoundationStarted = false;
    bool comInitialized = false;
};

