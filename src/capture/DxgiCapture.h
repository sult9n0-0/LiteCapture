#pragma once

#include <QObject>
#include <QImage>
#include <thread>
#include <atomic>


class DxgiCapture : public QObject
{
    Q_OBJECT

public:
    explicit DxgiCapture(QObject* parent = nullptr);
    ~DxgiCapture();
    void start();
    void stop();
    void setTargetFps(int fps);

signals:
    void frameReady(const QImage& frame);
    void captureError(const QString& message);

private:
    void captureLoop();

    std::atomic<bool> running{false};
    std::atomic<int> targetFps{30};
    std::thread workerThread;

};
