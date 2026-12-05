#pragma once

#include <QObject>
#include <QString>
#include <QElapsedTimer>

#include "EncoderWorker.h"

class RecordingSession : public QObject
{
    Q_OBJECT

public:
    explicit RecordingSession(QObject* parent = nullptr);

    bool start(const QString& filePath, int framesPerSecond);
    bool writeFrame(const QImage& frame);
    void pause();
    void resume();
    void stop();

    bool isRecording() const;

signals:
    void errorOccurred(const QString& message);

private:
    EncoderWorker worker;

    bool recording = false;
    QElapsedTimer recordingClock;

    qint64 pausedDurationMs = 0;
    qint64 pauseStartedMs = -1;
    qint64 lastTimestamp = -1;
};


