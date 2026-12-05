#include "RecordingController.h"

#include <QString>

RecordingController::RecordingController(QObject* parent)
    : QObject(parent)
{
    sessionTimer.setInterval(1000);

    connect(&sessionTimer, &QTimer::timeout, this, [this]() {
        ++elapsedSeconds;

        const int hours = elapsedSeconds / 3600;
        const int minutes = (elapsedSeconds % 3600) / 60;
        const int seconds = elapsedSeconds % 60;

        emit elapsedTimeChanged(
            QString("%1:%2:%3")
                .arg(hours, 2, 10, QChar('0'))
                .arg(minutes, 2, 10, QChar('0'))
                .arg(seconds, 2, 10, QChar('0'))
        );
    });
}

RecordingController::State RecordingController::state() const
{
    return currentState;
}

void RecordingController::start()
{
    if (currentState == State::Idle ||
        currentState == State::Stopped)
    {
        elapsedSeconds = 0;
        emit elapsedTimeChanged("00:00:00");

        sessionTimer.start();
        setState(State::Recording);
    }
}

void RecordingController::pause()
{
    if (currentState == State::Recording)
    {
        sessionTimer.stop();
        setState(State::Paused);
    }
}

void RecordingController::resume()
{
    if (currentState == State::Paused)
    {
        sessionTimer.start();
        setState(State::Recording);
    }
}

void RecordingController::stop()
{
    if (currentState == State::Recording ||
        currentState == State::Paused)
    {
        sessionTimer.stop();
        setState(State::Stopped);
    }
}

void RecordingController::setState(State nextState)
{
    if (currentState == nextState)
        return;

    currentState = nextState;
    emit stateChanged(currentState);
}
