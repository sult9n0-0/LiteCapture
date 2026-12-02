#include <QApplication>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle("LiteCapture");
    window.resize(900, 600);

    auto *central = new QWidget(&window);
    auto *layout = new QVBoxLayout(central);

    auto *title = new QLabel("LiteCapture");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "font-size: 32px;"
        "font-weight: bold;"
        "color: #4da3ff;"
    );

    auto *status = new QLabel("Ready to record");
    status->setAlignment(Qt::AlignCenter);

    auto *startButton = new QPushButton("Start Recording");
    startButton->setMinimumHeight(48);

    QObject::connect(startButton, &QPushButton::clicked,
                     [&status]() {
        status->setText("Recording engine is not connected yet.");
    });

    layout->addStretch();
    layout->addWidget(title);
    layout->addWidget(status);
    layout->addWidget(startButton);
    layout->addStretch();

    window.setCentralWidget(central);
    window.show();

    return app.exec();
}
