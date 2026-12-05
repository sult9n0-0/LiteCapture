#include "EncoderWorker.h"

#include <QMutexLocker>

namespace
{
    constexpr int MaxQueuedFrames = 8;
}

EncoderWorker::EncoderWorker(QObject* parent)
    : QThread(parent)
{
}

EncoderWorker::~EncoderWorker()
{
    stopRecording();
}

bool EncoderWorker::startRecording(
    const QString& path,
    int fps)
{
    if (path.isEmpty() || isRunning())
        return false;

    {
        QMutexLocker locker(&mutex);

        outputPath = path;
        framesPerSecond = qBound(1, fps, 60);

        frames.clear();
        recording = true;
        paused = false;
        stopping = false;
    }

    start();
    return true;
}

bool EncoderWorker::enqueueFrame(
    const QImage& frame,
    qint64 timestamp)
{
    if (frame.isNull())
        return false;

    QMutexLocker locker(&mutex);

    if (!recording || paused || stopping)
        return false;

    if (frames.size() >= MaxQueuedFrames)
        frames.dequeue();

    frames.enqueue({frame, timestamp});
    condition.wakeOne();

    return true;
}

void EncoderWorker::pauseRecording()
{
    QMutexLocker locker(&mutex);

    if (recording && !stopping)
        paused = true;
}

void EncoderWorker::resumeRecording()
{
    QMutexLocker locker(&mutex);

    if (recording && !stopping)
        paused = false;
}

void EncoderWorker::stopRecording()
{
    {
        QMutexLocker locker(&mutex);

        if (!isRunning())
        {
            recording = false;
            paused = false;
            stopping = false;
            frames.clear();
            return;
        }

        stopping = true;
        paused = false;
        condition.wakeAll();
    }

    wait();
}

void EncoderWorker::run()
{
    bool encoderFailed = false;

    while (true)
    {
        FrameItem item;

        {
            QMutexLocker locker(&mutex);

            while (frames.isEmpty() && !stopping)
                condition.wait(&mutex);

            if (frames.isEmpty() && stopping)
                break;

            item = frames.dequeue();
        }

        if (!encoder.isOpen())
        {
            const int width = item.image.width() & ~1;
            const int height = item.image.height() & ~1;

            if (width < 2 || height < 2 ||
                !encoder.open(
                    outputPath,
                    width,
                    height,
                    framesPerSecond))
            {
                emit recordingError(
                    "Could not initialize MP4 encoder."
                );

                encoderFailed = true;
                break;
            }
        }

        if (!encoder.writeFrame(item.image, item.timestamp))
        {
            emit recordingError(
                "Failed to encode a video frame."
            );

            encoderFailed = true;
            break;
        }
    }

    encoder.close();

    {
        QMutexLocker locker(&mutex);

        if (encoderFailed)
            frames.clear();

        recording = false;
        paused = false;
        stopping = false;
    }
}
