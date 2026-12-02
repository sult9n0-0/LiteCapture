#pragma once

#include <QObject>
#include <QImage>
#include <QTimer>

class ScreenCapture : public QObject
{
    Q_OBJECT

public:
    explicit ScreenCapture(QObject* parent = nullptr);

    void start(int framesPerSecond = 10);
    void stop();
    bool isCapturing() const;

signals:
    void frameReady(const QImage& frame);

private:
    void captureFrame();

    QTimer timer;
    bool capturing = false;
};
