#include "VideoEncoder.h"

#include <QCoreApplication>
#include <QImage>
#include <QFileInfo>
#include <QDir>
#include <QDebug>

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    const QString path =
        QDir::tempPath() + "/LiteCaptureEncoderTest.mp4";

    VideoEncoder encoder;

    if (!encoder.open(path, 640, 360, 30))
    {
        qCritical() << "Encoder initialization failed";
        return 1;
    }

    for (int i = 0; i < 150; ++i)
    {
        QImage frame(640, 360, QImage::Format_RGB32);
        frame.fill(QColor(i % 255, 100, 200));

        if (!encoder.writeFrame(frame, i * 10000000LL / 30))
        {
            qCritical() << "Frame failed:" << i;
            encoder.close();
            return 2;
        }
    }

    encoder.close();

    QFileInfo output(path);

    if (!output.exists() || output.size() == 0)
    {
        qCritical() << "MP4 output missing or empty";
        return 3;
    }

    qInfo() << "MP4 created:" << output.absoluteFilePath();
    qInfo() << "File size:" << output.size() << "bytes";

    return 0;
}

