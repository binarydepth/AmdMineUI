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
#include <QLocale>
#include <QMap>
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
    QComboBox *jurisdiction = new QComboBox;
    QCheckBox *localRules = new QCheckBox(
        "&I agree to the front-end terms and have checked the rules where I will use this app.");
    QPushButton *start = new QPushButton("&Start mining");
    QPushButton *eula = new QPushButton("Read front-end terms...");
    QPushButton *stop = new QPushButton("S&top");
    QLabel *status = new QLabel("Not running");
    QPlainTextEdit *log = new QPlainTextEdit;
    QProcess *process = new QProcess(this);
    QTimer *killTimer = new QTimer(this);

    Window() {
        setWindowTitle("AMD Mine UI");
        resize(760, 790);
        auto *layout = new QVBoxLayout(this);
        auto *intro = new QLabel("Configure Team Red Miner and start it when you are ready.");
        intro->setWordWrap(true);
        layout->addWidget(intro);

        auto *terms = new QLabel(
            "AMD Mine UI is an independent front end, not the miner or a mining "
            "service. It launches third-party software under its own terms. Use it "
            "only where lawful; check local rules, permissions, power costs and "
            "hardware suitability. Mining is not guaranteed to be profitable. "
            "Your country or region is self-selected and is not verified.");
        terms->setWordWrap(true);
        layout->addWidget(terms);
        jurisdiction->addItem("Select your country or region");
        QMap<QString, int> countries;
        const auto locales = QLocale::matchingLocales(
            QLocale::AnyLanguage, QLocale::AnyScript, QLocale::AnyCountry);
        for (const auto &locale : locales) {
            const auto country = locale.country();
            if (country == QLocale::AnyCountry) continue;
            const auto name = QLocale::countryToString(country);
            if (!name.isEmpty())
                countries.insert(name, static_cast<int>(country));
        }
        for (auto it = countries.cbegin(); it != countries.cend(); ++it)
            jurisdiction->addItem(it.key(), it.value());
        jurisdiction->addItem("Other / not listed", -1);
        jurisdiction->setToolTip(
            "This self-reported choice is used only for the on-screen acknowledgment.");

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
        form->addRow("&Country or region:", jurisdiction);
        form->addRow(QString(), localRules);
        layout->addLayout(form);
        layout->addWidget(eula, 0, Qt::AlignLeft);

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
        updateStartEnabled();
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
        connect(jurisdiction, qOverload<int>(&QComboBox::currentIndexChanged),
                this, [this] { updateStartEnabled(); });
        connect(localRules, &QCheckBox::toggled, this,
                [this] { updateStartEnabled(); });
        connect(eula, &QPushButton::clicked, this, [this] {
            QMessageBox::information(this, "AMD Mine UI front-end terms",
                "Permission: You may use this front end for lawful purposes and "
                "must follow these terms and applicable laws. This permission "
                "covers AMD Mine UI only; it does not license Team Red Miner, "
                "drivers, coins, pools, or other third-party software.\n\n"
                "What it does: This independent app lets you configure and start "
                "a miner you provide, or run its offline benchmark. It is not "
                "affiliated with or endorsed by Team Red Miner, a coin, or a pool. "
                "It does not provide mining services or promise rewards, "
                "profitability, availability, legality, or hardware compatibility.\n\n"
                "Your responsibility: Select the country or region where you "
                "will use the app. Check local rules, including those for mining, "
                "electricity, hardware, sanctions, and taxes. Obtain permission "
                "to use the device and power supply. Do not use the app where "
                "its use is prohibited. This app does not determine your location, "
                "check legal compliance, or give legal advice.\n\n"
                "Data and risks: Your region choice is used only for this "
                "on-screen acknowledgment. The front end does not save or send "
                "it. Pool credentials are passed to the miner as process "
                "arguments and may be visible to other local processes. The "
                "front end is provided as-is, to the extent allowed by law. "
                "You are responsible for deciding whether it is suitable for you.");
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
                updateStartEnabled();
                stop->setEnabled(false);
            }
        });
        connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
                this, [this](int code, QProcess::ExitStatus exitStatus) {
            killTimer->stop();
            status->setText(exitStatus == QProcess::CrashExit
                                ? "Miner stopped unexpectedly"
                                : QString("Miner exited (%1)").arg(code));
            updateStartEnabled();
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

private:
    void updateStartEnabled() {
        start->setEnabled(process->state() == QProcess::NotRunning &&
                          jurisdiction->currentIndex() > 0 &&
                          localRules->isChecked());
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
