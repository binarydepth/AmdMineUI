#include "qt_bridge.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QStringList>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace {
QApplication *app;
StartCallback startCallback;

class Window : public QWidget {
public:
    QLineEdit *executable = new QLineEdit;
    QComboBox *algorithm = new QComboBox;
    QLineEdit *pool = new QLineEdit;
    QLineEdit *user = new QLineEdit;
    QLineEdit *password = new QLineEdit;
    QCheckBox *benchmark = new QCheckBox("Run an offline benchmark");
    QPushButton *start = new QPushButton("&Start mining");
    QPushButton *stop = new QPushButton("S&top");
    QLabel *status = new QLabel("Not running");
    QPlainTextEdit *log = new QPlainTextEdit;
    QProcess *process = new QProcess(this);
    QTimer *killTimer = new QTimer(this);

    Window() {
        setWindowTitle("AMD Mine UI");
        resize(760, 680);
        auto *layout = new QVBoxLayout(this);
        auto *intro = new QLabel("Configure Team Red Miner and start it when you are ready.");
        intro->setWordWrap(true);
        layout->addWidget(intro);

        auto *form = new QFormLayout;
        auto *executableRow = new QHBoxLayout;
        executable->setText("teamredminer");
        executable->setToolTip("Path to the Team Red Miner executable, or a program on PATH");
        auto *browse = new QPushButton("&Browse...");
        executableRow->addWidget(executable);
        executableRow->addWidget(browse);
        auto *executableLabel = new QLabel("&Miner:");
        executableLabel->setBuddy(executable);
        form->addRow(executableLabel, executableRow);
        form->addRow("&Algorithm:", algorithm);
        pool->setPlaceholderText("stratum+ssl://pool.example:port");
        form->addRow("&Pool URL:", pool);
        form->addRow("&Wallet / user:", user);
        password->setText("x");
        password->setEchoMode(QLineEdit::Password);
        form->addRow("Pass&word:", password);
        form->addRow(QString(), benchmark);
        layout->addLayout(form);

        auto *hint = new QLabel("Pool credentials are passed to the miner as command-line arguments. "
                                "Verify the algorithm, network and pool before mining.");
        hint->setWordWrap(true);
        layout->addWidget(hint);

        auto *actions = new QHBoxLayout;
        actions->addWidget(start);
        actions->addWidget(stop);
        actions->addStretch();
        actions->addWidget(status);
        layout->addLayout(actions);
        auto *logLabel = new QLabel("&Miner output:");
        logLabel->setBuddy(log);
        layout->addWidget(logLabel);
        log->setReadOnly(true);
        log->setMaximumBlockCount(5000);
        layout->addWidget(log, 1);
        stop->setEnabled(false);
        process->setProcessChannelMode(QProcess::MergedChannels);
        killTimer->setSingleShot(true);
        connect(killTimer, &QTimer::timeout, process, [this] {
            if (process->state() != QProcess::NotRunning) process->kill();
        });

        connect(browse, &QPushButton::clicked, this, [this] {
            const auto path = QFileDialog::getOpenFileName(this, "Select Team Red Miner");
            if (!path.isEmpty()) executable->setText(path);
        });
        connect(benchmark, &QCheckBox::toggled, this, [this](bool checked) {
            pool->setEnabled(!checked);
            user->setEnabled(!checked);
            password->setEnabled(!checked);
        });
        connect(start, &QPushButton::clicked, this, [this] {
            if (!startCallback) return;
            auto exe = executable->text().toUtf8();
            auto url = pool->text().toUtf8();
            auto name = user->text().toUtf8();
            auto pass = password->text().toUtf8();
            startCallback(exe.data(), algorithm->currentIndex(), url.data(),
                          name.data(), pass.data(), benchmark->isChecked());
        });
        connect(stop, &QPushButton::clicked, this, [this] {
            status->setText("Stopping...");
            stop->setEnabled(false);
            process->terminate();
            killTimer->start(3000);
        });
        connect(process, &QProcess::started, this, [this] {
            status->setText("Running");
            start->setEnabled(false);
            stop->setEnabled(true);
        });
        connect(process, &QProcess::readyReadStandardOutput, this, [this] {
            log->moveCursor(QTextCursor::End);
            log->insertPlainText(QString::fromLocal8Bit(process->readAllStandardOutput()));
            log->moveCursor(QTextCursor::End);
        });
        connect(process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            log->appendPlainText("\nMiner error: " + process->errorString());
            if (error == QProcess::FailedToStart) {
                status->setText("Failed to start");
                start->setEnabled(true);
                stop->setEnabled(false);
            }
        });
        connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
                this, [this](int code, QProcess::ExitStatus exitStatus) {
            killTimer->stop();
            status->setText(exitStatus == QProcess::CrashExit
                                ? "Miner stopped unexpectedly"
                                : QString("Miner exited (%1)").arg(code));
            start->setEnabled(true);
            stop->setEnabled(false);
        });
    }

protected:
    void closeEvent(QCloseEvent *event) override {
        if (process->state() != QProcess::NotRunning) {
            if (QMessageBox::question(this, "Stop miner?",
                "The miner is still running. Stop it and close the window?")
                != QMessageBox::Yes) {
                event->ignore();
                return;
            }
            process->terminate();
            if (!process->waitForFinished(3000)) {
                process->kill();
                process->waitForFinished();
            }
        }
        event->accept();
    }
};

Window *window;
}

extern "C" {
void ui_init() {
    static int argc = 1;
    static char name[] = "amd-mine-ui";
    static char *argv[] = {name, nullptr};
    app = new QApplication(argc, argv);
    window = new Window;
}

void ui_add_algorithm(const char *label) {
    window->algorithm->addItem(QString::fromUtf8(label));
}

void ui_set_start_callback(StartCallback callback) { startCallback = callback; }

void ui_error(const char *message) {
    QMessageBox::warning(window, "Check configuration", QString::fromUtf8(message));
}

void ui_start(const char *program, const char *const *args, int count) {
    QStringList arguments;
    for (int i = 0; i < count; ++i) arguments.append(QString::fromUtf8(args[i]));
    const auto executable = QString::fromUtf8(program);
    if (QFileInfo(executable).isAbsolute())
        window->process->setWorkingDirectory(QFileInfo(executable).absolutePath());
    else
        window->process->setWorkingDirectory(QString());
    window->log->clear();
    window->status->setText("Starting...");
    window->start->setEnabled(false);
    window->process->start(executable, arguments);
}

int ui_exec() {
    window->show();
    return app->exec();
}
}
