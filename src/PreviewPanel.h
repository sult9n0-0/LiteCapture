#pragma once

#include <QFrame>
#include <QImage>

class PreviewImageWidget;
class QWidget;

class PreviewPanel : public QFrame
{
public:
    explicit PreviewPanel(QWidget* parent = nullptr);

    void setPreviewImage(const QImage& image);

private:
    PreviewImageWidget* imageWidget = nullptr;
    QWidget* idleWidget = nullptr;
};
