#include "Panel.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QSizePolicy>

Panel::Panel(
    const QString& title,
    const QString& subtitle,
    QWidget* content,
    QWidget* parent
) : QFrame(parent)
{
    setObjectName("panel");
    setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Preferred
    );

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 10, 14, 12);
    layout->setSpacing(6);

    auto* heading = new QLabel(title);
    heading->setObjectName("cardTitle");
    heading->setWordWrap(true);

    auto* description = new QLabel(subtitle);
    description->setObjectName("cardSubtitle");
    description->setWordWrap(true);

    layout->addWidget(heading);
    layout->addWidget(description);

    if (content)
        layout->addWidget(content);
}

