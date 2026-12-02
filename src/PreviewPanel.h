#pragma once

#include <QFrame>
#include <QImage>
#include <QImage>

class QLabel;

class PreviewPanel : public QFrame
{
public:
    explicit PreviewPanel(QWidget* parent = nullptr);

    void setPreviewImage(const QImage& image);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    QLabel* imageLabel = nullptr;
    QWidget* idleWidget = nullptr;
    QImage currentFrame;

    void updatePreview();
};

