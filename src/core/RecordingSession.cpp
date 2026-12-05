#include "RecordingSession.h"

RecordingSession::RecordingSession(QObject* parent)
    : QObject(parent)
{
    connect(
        &worker,
        &EncoderWorker::recordingError,
        this,
        &RecordingSession::errorOccurred
    );
}

bool RecordingSession::start(
    const QString& filePath,
    int fps)
{
    if (recording || filePath.isEmpty())
        return false;

    if (!worker.startRecording(filePath, fps))
        return false;

    recording = true;
    pausedDurationMs = 0;
    pauseStartedMs = -1;
    lastTimestamp = -1;
    recordingClock.start();

    return true;
}

bool RecordingSession::writeFrame(const QImage& frame)
{
    if (!recording || frame.isNull() || pauseStartedMs >= 0)
        return false;

    const qint64 elapsedMs =
        recordingClock.elapsed() - pausedDurationMs;

    qint64 timestamp = elapsedMs * 10000LL;

    if (timestamp <= lastTimestamp)
        timestamp = lastTimestamp + 1;

    lastTimestamp = timestamp;

    return worker.enqueueFrame(frame, timestamp);
}

void RecordingSession::pause()
{
    if (!recording || pauseStartedMs >= 0)
        return;

    pauseStartedMs = recordingClock.elapsed();
    worker.pauseRecording();
}

void RecordingSession::resume()
{
    if (!recording || pauseStartedMs < 0)
        return;

    pausedDurationMs +=
        recordingClock.elapsed() - pauseStartedMs;

    pauseStartedMs = -1;
    worker.resumeRecording();
}

void RecordingSession::stop()
{
    if (!recording)
        return;

    recording = false;
    pauseStartedMs = -1;

    worker.stopRecording();
}

bool RecordingSession::isRecording() const
{
    return recording;
}
