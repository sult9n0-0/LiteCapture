#include "PreviewPanel.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QStackedLayout>
#include <QSizePolicy>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QPixmap>

class PreviewGlyph : public QWidget
{
public:
    explicit PreviewGlyph(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setFixedSize(64, 52);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        QPen pen(QColor("#64748B"), 2.5);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);

        painter.drawRoundedRect(QRectF(8, 5, 48, 32), 4, 4);
        painter.drawLine(QPointF(32, 37), QPointF(32, 44));
        painter.drawLine(QPointF(21, 45), QPointF(43, 45));
    }
};

class PreviewImageWidget : public QWidget
{
public:
    explicit PreviewImageWidget(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(1, 1);
        setAttribute(Qt::WA_OpaquePaintEvent);
    }

    void setImage(const QImage& image)
    {
        currentFrame = image;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), QColor("#080A0D"));

        if (currentFrame.isNull())
            return;

        QSize scaledSize = currentFrame.size();
        scaledSize.scale(size(), Qt::KeepAspectRatio);

        const QRect targetRect(
            (width() - scaledSize.width()) / 2,
            (height() - scaledSize.height()) / 2,
            scaledSize.width(),
            scaledSize.height()
        );

        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        painter.drawImage(targetRect, currentFrame);
    }

private:
    QImage currentFrame;
};

PreviewPanel::PreviewPanel(QWidget* parent)
    : QFrame(parent)
{
    setObjectName("previewPanel");
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 20);
    layout->setSpacing(14);

    auto* heading = new QLabel("LIVE PREVIEW");
    heading->setObjectName("previewHeading");

    auto* stage = new QFrame;
    stage->setObjectName("previewStage");
    stage->setMinimumHeight(280);

    auto* stack = new QStackedLayout(stage);

    idleWidget = new QWidget;
    auto* idleLayout = new QVBoxLayout(idleWidget);
    idleLayout->setAlignment(Qt::AlignCenter);
    idleLayout->setSpacing(10);

    auto* icon = new PreviewGlyph;

    auto* message = new QLabel("Engine Offline");
    message->setAlignment(Qt::AlignCenter);
    message->setStyleSheet(
        "color: #E7EAF0; font-size: 14pt; font-weight: bold;"
    );

    auto* detail = new QLabel(
        "No source preview is currently available."
    );
    detail->setAlignment(Qt::AlignCenter);
    detail->setStyleSheet("color: #8490A0;");

    idleLayout->addWidget(icon, 0, Qt::AlignCenter);
    idleLayout->addWidget(message);
    idleLayout->addWidget(detail);

    imageWidget = new PreviewImageWidget;
    imageWidget->setMinimumSize(1, 1);

    stack->addWidget(idleWidget);
    stack->addWidget(imageWidget);
    stack->setCurrentWidget(idleWidget);

    layout->addWidget(heading);
    layout->addWidget(stage, 1);
}

void PreviewPanel::setPreviewImage(const QImage& image)
{
    if (image.isNull() || !imageWidget)
        return;

    imageWidget->setImage(image);

    auto* stack = qobject_cast<QStackedLayout*>(
        imageWidget->parentWidget()->layout()
    );

    if (stack)
        stack->setCurrentWidget(imageWidget);
}


