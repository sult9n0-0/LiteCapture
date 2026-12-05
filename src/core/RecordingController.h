#pragma once

#include <QObject>
#include <QTimer>
#include <QString>

class RecordingController : public QObject
{
    Q_OBJECT

public:
    enum class State
    {
        Idle,
        Recording,
        Paused,
        Stopped
    };
    Q_ENUM(State)

    explicit RecordingController(QObject* parent = nullptr);

    State state() const;

public slots:
    void start();
    void pause();
    void resume();
    void stop();

signals:
    void stateChanged(State state);
    void elapsedTimeChanged(const QString& time);

private:
    void setState(State nextState);

    State currentState = State::Idle;
    QTimer sessionTimer;
    int elapsedSeconds = 0;
};

