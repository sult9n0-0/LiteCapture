#include "Panel.h"
#include "PreviewPanel.h"
#include "capture/ScreenCapture.h"
#include "capture/DxgiCapture.h"
#include "core/RecordingController.h"
#include "core/RecordingSession.h"
#include <QApplication>
#include <QMutex>
#include <QMutexLocker>
#include <QTimer>
#include <QCheckBox>
#include <QComboBox>
#include <QElapsedTimer>
#include <QFrame>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QWidget>

static QLabel* makeLabel(const QString& text, int size = 10, bool bold = false)
{
    auto* label = new QLabel(text);
    QFont font = label->font();
    font.setPointSize(size);
    font.setBold(bold);
    label->setFont(font);
    label->setWordWrap(true);
    label->setMinimumHeight(label->sizeHint().height() + 8);
    return label;
}

static QFrame* makePanel(
    const QString& title,
    const QString& subtitle,
    QWidget* content,
    QWidget* parent = nullptr)
{
    return new Panel(title, subtitle, content, parent);
}
static QFrame* makeTogglePanel(const QString& title, const QString& subtitle)
{
    auto* panel = new QFrame;
    panel->setObjectName("panel");

    auto* layout = new QHBoxLayout(panel);
    layout->setContentsMargins(14, 8, 14, 8);
    layout->setSpacing(12);

    auto* textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);

    auto* heading = new QLabel(title);
    heading->setStyleSheet(
        "font-size: 10pt; font-weight: bold; padding: 0;"
    );

    auto* description = new QLabel(subtitle);
    description->setWordWrap(true);
    description->setStyleSheet(
        "font-size: 8pt; color: #8490A0; padding: 0;"
    );

    textLayout->addWidget(heading);
    textLayout->addWidget(description);
    layout->addLayout(textLayout, 1);

    auto* toggle = new QPushButton("OFF");
    toggle->setCheckable(true);
    toggle->setMinimumSize(54, 28);
    toggle->setMaximumWidth(64);
    toggle->setStyleSheet(R"(
        QPushButton {
            background: #252C37;
            color: #AAB3C0;
            border: 1px solid #3A4351;
            border-radius: 14px;
            padding: 3px 8px;
            font-size: 8pt;
            font-weight: bold;
        }
        QPushButton:checked {
            background: #2585E8;
            color: white;
            border-color: #2585E8;
        }
    )");

    QObject::connect(toggle, &QPushButton::toggled,
        toggle, [toggle](bool enabled) {
            toggle->setText(enabled ? "ON" : "OFF");
        });

    layout->addWidget(toggle);
    return panel;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #101318;
            color: #E7EAF0;
            font-family: "Segoe UI";
            font-size: 10pt;
        }

        QFrame#panel {
            background-color: #1B2029;
            border: 1px solid #303744;
            border-radius: 12px;
        }

        QLabel {
            background: transparent;
            border: none;
            padding: 2px 0;
        }

        QComboBox {
            background-color: #252C37;
            border: 1px solid #3A4351;
            border-radius: 6px;
            padding: 9px 12px;
            min-height: 22px;
        }

        QComboBox QAbstractItemView {
            background-color: #252C37;
            selection-background-color: #2585E8;
        }

        QCheckBox {
            spacing: 8px;
            padding: 5px 0;
        }

        QPushButton {
            background-color: #2585E8;
            color: white;
            border: none;
            border-radius: 7px;
            padding: 12px 18px;
            min-height: 24px;
            font-weight: bold;
        }

        QPushButton:disabled {
            background-color: #343B46;
            color: #858D99;
            border: 1px solid #454D59;
        }

        QPushButton#secondaryButton {
            background-color: #252C37;
            border: 1px solid #3A4351;
        }
    )");

    QMainWindow window;
    auto* recorder = new RecordingController(&window);
    auto* recordingSession = new RecordingSession(&window);
    window.setWindowTitle("LiteCapture");
    window.resize(1050, 800);
    window.setMinimumSize(850, 700);

    auto* central = new QWidget;
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(20, 16, 20, 16);
    mainLayout->setSpacing(12);

    // Header
    auto* header = new QHBoxLayout;

    auto* brand = makeLabel("LiteCapture", 18, true);
    QFont brandFont("Segoe UI");
    brandFont.setPixelSize(27);
    brandFont.setWeight(QFont::DemiBold);
    brand->setFont(brandFont);
    brand->setMinimumHeight(38);

    auto* statusWidget = new QWidget;
    auto* statusLayout = new QHBoxLayout(statusWidget);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(8);

    auto* statusDot = new QFrame;
    statusDot->setFixedSize(9, 9);
    statusDot->setStyleSheet(
        "background: #E0A84B; border-radius: 4px;"
    );

    auto* status = makeLabel("ENGINE OFFLINE", 9, true);
    status->setStyleSheet("color: #E0A84B;");

    statusLayout->addWidget(statusDot);
    statusLayout->addWidget(status);

    header->addWidget(brand);
    header->addStretch();
    header->addWidget(statusWidget);
    mainLayout->addLayout(header);



    // Studio sidebar
    auto* sidebarWidget = new QWidget;
    sidebarWidget->setMaximumWidth(390);

    auto* sidebarLayout = new QVBoxLayout(sidebarWidget);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(8);

    // Capture source
    auto* sourceContent = new QWidget;
    auto* sourceLayout = new QVBoxLayout(sourceContent);
    sourceLayout->setContentsMargins(0, 0, 0, 0);

    auto* sourceCombo = new QComboBox;
    sourceCombo->addItems({"Full Screen", "Select Window", "Custom Region"});
    sourceLayout->addWidget(sourceCombo);

    sidebarLayout->addWidget(
        makePanel("Capture Source", "Choose what you want to record.", sourceContent)
    );

    // First card row
    auto* inputRow = new QVBoxLayout;
    inputRow->setSpacing(8);

    inputRow->addWidget(
        makeTogglePanel("Microphone", "Record your microphone input.")
    );
    inputRow->addWidget(
        makeTogglePanel("System Audio", "Capture audio from your computer.")
    );

    sidebarLayout->addLayout(inputRow);

    // Second card row
    auto* cameraRow = new QVBoxLayout;
    cameraRow->setSpacing(8);

    cameraRow->addWidget(
        makeTogglePanel("Webcam", "Include your camera in the recording.")
    );

    auto* qualityContent = new QWidget;
    auto* qualityLayout = new QVBoxLayout(qualityContent);
    qualityLayout->setContentsMargins(0, 0, 0, 0);
    qualityLayout->setSpacing(10);

    auto* resolution = new QComboBox;
    resolution->addItems({"720p", "1080p", "1440p", "2160p"});
    resolution->setCurrentText("1080p");

    auto* fps = new QComboBox;
    fps->addItems({"24 FPS", "30 FPS", "60 FPS"});
    fps->setCurrentText("30 FPS");

    qualityLayout->addWidget(resolution);
    qualityLayout->addWidget(fps);

    cameraRow->addWidget(
        makePanel("Recording Quality", "Choose resolution and frame rate.", qualityContent)
    );

    sidebarLayout->addLayout(cameraRow);

    sidebarLayout->addStretch();

    auto* workspace = new QHBoxLayout;
    workspace->setSpacing(16);

    auto* preview = new PreviewPanel;
    auto* capture = new ScreenCapture(&window);
    auto* dxgiCapture = new DxgiCapture(&window);

    QMutex previewMutex;
    QImage latestPreviewFrame;

    QObject::connect(
        dxgiCapture,
        &DxgiCapture::captureError,
        &window,
        [](const QString& message) {
            qWarning() << "DXGI error:" << message;
        }
    );

    QObject::connect(fps, &QComboBox::currentTextChanged,
        &window, [dxgiCapture](const QString& value) {
            dxgiCapture->setTargetFps(
                value.section(" ", 0, 0).toInt()
            );
        });

    QObject::connect(
        dxgiCapture,
        &DxgiCapture::frameReady,
        &window,
        [&](const QImage& frame) {
            {
                QMutexLocker locker(&previewMutex);
                latestPreviewFrame = frame;
            }

            if (recorder->state() ==
                RecordingController::State::Recording)
            {
                recordingSession->writeFrame(frame);
            }
        }
    );

    auto* previewTimer = new QTimer(&window);
    previewTimer->setInterval(16);

    QObject::connect(previewTimer, &QTimer::timeout,
        &window, [&]() {
            QImage frame;

            {
                QMutexLocker locker(&previewMutex);
                if (latestPreviewFrame.isNull())
                    return;

                frame = latestPreviewFrame;
            }

            preview->setPreviewImage(frame);
        });

    previewTimer->start();
    workspace->addWidget(preview, 3);
    workspace->addWidget(sidebarWidget, 2);

    mainLayout->addLayout(workspace, 1);

    // Recording panel
    auto* recordingContent = new QWidget;
    auto* recordingLayout = new QVBoxLayout(recordingContent);
    recordingLayout->setContentsMargins(0, 0, 0, 0);
    recordingLayout->setSpacing(14);

    auto* timer = makeLabel("00:00:00", 30, true);
    QFont timerFont("Consolas");
    timerFont.setPixelSize(34);
    timerFont.setWeight(QFont::Bold);
    timer->setFont(timerFont);
    timer->setAlignment(Qt::AlignCenter);
    timer->setMinimumHeight(58);

    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(12);

    auto* startButton = new QPushButton("Start Recording");

    auto* pauseButton = new QPushButton("Pause");
    pauseButton->setObjectName("secondaryButton");
    pauseButton->setEnabled(false);

    auto* stopButton = new QPushButton("Stop");
    stopButton->setObjectName("secondaryButton");
    stopButton->setEnabled(false);

    buttons->addWidget(startButton);
    buttons->addWidget(pauseButton);
    buttons->addWidget(stopButton);

    QObject::connect(startButton, &QPushButton::clicked,
    &window, [recordingSession, recorder, capture, fps, &window]() {
        const QString path = QFileDialog::getSaveFileName(
            &window,
            "Save Recording",
            "LiteCapture_Recording.mp4",
            "MP4 Video (*.mp4)"
        );

        if (path.isEmpty())
            return;

        const int selectedFps = fps->currentText().section(" ", 0, 0).toInt();
        if (!recordingSession->start(path, selectedFps))
            return;

        recorder->start();
    });

    QObject::connect(pauseButton, &QPushButton::clicked,
        recorder, [recorder, recordingSession]() {
            if (recorder->state() == RecordingController::State::Recording)
            {
                recordingSession->pause();
                recorder->pause();
            }
            else
            {
                recordingSession->resume();
                recorder->resume();
            }
        });
    QObject::connect(stopButton, &QPushButton::clicked,
        &window, [recordingSession, recorder]() {
            recordingSession->stop();
            recorder->stop();
        });

    QObject::connect(recordingSession, &RecordingSession::errorOccurred,
        &window, [recordingSession, recorder, &window](const QString& message) {
            recordingSession->stop();
            recorder->stop();
            QMessageBox::critical(&window, "Recording Error", message);
        });

    QObject::connect(recorder, &RecordingController::stateChanged,
        &window, [=](RecordingController::State state) {
            const bool active =
                state == RecordingController::State::Recording ||
                state == RecordingController::State::Paused;

            startButton->setEnabled(
                state == RecordingController::State::Idle ||
                state == RecordingController::State::Stopped
            );

            pauseButton->setEnabled(active);
            stopButton->setEnabled(active);

            pauseButton->setText(
                state == RecordingController::State::Paused
                    ? "Resume" : "Pause"
            );
        });

    QObject::connect(recorder, &RecordingController::elapsedTimeChanged,
                     timer, &QLabel::setText);

    recordingLayout->addWidget(timer);
    recordingLayout->addLayout(buttons);

    mainLayout->addWidget(
        makePanel("Recording", "Recording controls and session timer.", recordingContent)
    );



    window.setCentralWidget(central);
    window.show();
    // Legacy capture is retained as a fallback but not started.
    dxgiCapture->start();

    return app.exec();
}

























