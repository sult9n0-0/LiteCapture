#pragma once

#include <QImage>
#include <QString>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QQueue>

#include "../encoder/VideoEncoder.h"

class EncoderWorker : public QThread
{
    Q_OBJECT

public:
    explicit EncoderWorker(QObject* parent = nullptr);
    ~EncoderWorker() override;

    bool startRecording(
        const QString& path,
        int fps
    );

    bool enqueueFrame(const QImage& frame, qint64 timestamp);
    void pauseRecording();
    void resumeRecording();
    void stopRecording();

signals:
    void recordingError(const QString& message);

protected:
    void run() override;

private:
    struct FrameItem
    {
        QImage image;
        qint64 timestamp = 0;
    };

    VideoEncoder encoder;
    QString outputPath;

    QMutex mutex;
    QWaitCondition condition;
    QQueue<FrameItem> frames;

    int framesPerSecond = 30;
    bool recording = false;
    bool paused = false;
    bool stopping = false;

    qint64 nextTimestamp = 0;
};


