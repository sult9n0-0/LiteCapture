#pragma once

#include <QFrame>
#include <QString>

class QWidget;

class Panel : public QFrame
{
public:
    Panel(
        const QString& title,
        const QString& subtitle,
        QWidget* content,
        QWidget* parent = nullptr
    );
};
