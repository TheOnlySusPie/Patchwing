// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDateTime>
#include <QElapsedTimer>
#include <QLockFile>
#include <QObject>
#include <QSocketNotifier>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>
#include <memory>

class ConfigManager;

struct PtyCommand {
    QString stageTitle;
    QString program;
    QStringList args;
    bool isUpgradeStep = false;
};

class PtyRunner : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY stateChanged)
    Q_PROPERTY(bool succeeded READ succeeded NOTIFY stateChanged)
    Q_PROPERTY(int exitCode READ exitCode NOTIFY stateChanged)
    Q_PROPERTY(QString jobKind READ jobKind NOTIFY stateChanged)
    Q_PROPERTY(QString jobTitle READ jobTitle NOTIFY stateChanged)

    Q_PROPERTY(int currentStep READ currentStep NOTIFY stateChanged)
    Q_PROPERTY(double progress READ progress NOTIFY stateChanged)
    Q_PROPERTY(int percent READ percent NOTIFY stateChanged)
    Q_PROPERTY(QString currentAction READ currentAction NOTIFY stateChanged)
    Q_PROPERTY(QString statusDetail READ statusDetail NOTIFY stateChanged)
    Q_PROPERTY(QString elapsedText READ elapsedText NOTIFY stateChanged)
    Q_PROPERTY(int packageIndex READ packageIndex NOTIFY stateChanged)
    Q_PROPERTY(int packageTotal READ packageTotal NOTIFY stateChanged)
    Q_PROPERTY(bool dbLocked READ dbLocked NOTIFY stateChanged)
    Q_PROPERTY(bool alreadyRunning READ alreadyRunning NOTIFY stateChanged)
    Q_PROPERTY(QString errorSummary READ errorSummary NOTIFY stateChanged)

    Q_PROPERTY(QString terminalLog READ terminalLog NOTIFY logChanged)
    Q_PROPERTY(int logLineCount READ logLineCount NOTIFY logChanged)

    Q_PROPERTY(bool needsInput READ needsInput NOTIFY inputChanged)
    Q_PROPERTY(QString inputKind READ inputKind NOTIFY inputChanged) // "generic", "pkgbuild", "confirm_yn", "confirm_ny", "password"
    Q_PROPERTY(QString inputTitle READ inputTitle NOTIFY inputChanged)
    Q_PROPERTY(QString inputDescription READ inputDescription NOTIFY inputChanged)
    Q_PROPERTY(QString inputPromptLine READ inputPromptLine NOTIFY inputChanged)
    Q_PROPERTY(QString inputPackage READ inputPackage NOTIFY inputChanged)
    Q_PROPERTY(QStringList inputPackages READ inputPackages NOTIFY inputChanged)
    Q_PROPERTY(QString inputDeclineLabel READ inputDeclineLabel NOTIFY inputChanged)

public:
    explicit PtyRunner(ConfigManager *config, QObject *parent = nullptr);
    ~PtyRunner() override;

    bool running() const { return m_running; }
    bool finished() const { return m_finished; }
    bool succeeded() const { return m_succeeded; }
    int exitCode() const { return m_exitCode; }
    QString jobKind() const { return m_jobKind; }
    QString jobTitle() const { return m_jobTitle; }

    int currentStep() const { return m_currentStep; }
    double progress() const { return m_progress; }
    int percent() const { return qBound(0, static_cast<int>(m_progress * 100.0 + 0.5), 100); }
    QString currentAction() const { return m_currentAction; }
    QString statusDetail() const { return m_statusDetail; }
    QString elapsedText() const;
    int packageIndex() const { return m_packageIndex; }
    int packageTotal() const { return m_packageTotal; }
    bool dbLocked() const { return m_dbLocked; }
    bool alreadyRunning() const { return m_alreadyRunning; }
    QString errorSummary() const { return m_errorSummary; }

    QString terminalLog() const;
    int logLineCount() const;

    bool needsInput() const { return m_needsInput; }
    QString inputKind() const { return m_inputKind; }
    QString inputTitle() const { return m_inputTitle; }
    QString inputDescription() const { return m_inputDescription; }
    QString inputPromptLine() const { return m_inputPromptLine; }
    QString inputPackage() const { return m_inputPackage; }
    QStringList inputPackages() const { return m_inputPackages; }
    QString inputDeclineLabel() const { return m_inputDeclineLabel; }

    Q_INVOKABLE void startFullUpgrade(bool includeAurDevel, int expectedPackages, const QStringList &knownAurPackages = {});
    Q_INVOKABLE void startRemoveOrphans(const QStringList &packages);
    Q_INVOKABLE void startCleanCache(int keepOld, int keepUninstalled);
    Q_INVOKABLE void startCleanUnusedFlatpaks();
    Q_INVOKABLE void startRestartServices(const QStringList &services);
    Q_INVOKABLE void startKeepCurrentConfig(const QString &fullPath);

    Q_INVOKABLE void sendInput(const QString &text, bool echo = true);
    Q_INVOKABLE void sendPassword(const QString &password);
    Q_INVOKABLE void sendCancel();
    Q_INVOKABLE void reset();

    Q_INVOKABLE QString readPkgbuild(const QString &packageName) const;
    Q_INVOKABLE QString readPkgbuildDiff(const QString &packageName) const;
    Q_INVOKABLE bool hasPkgbuild(const QString &packageName) const;
    Q_INVOKABLE bool hasAnyPkgbuild() const;

signals:
    void stateChanged();
    void logChanged();
    void inputChanged();
    void jobCompleted(const QString &jobKind, bool succeeded);

private:
    bool acquireLockAndCheckDb(bool checksPacmanLock);
    void startQueue(const QString &kind, const QString &title, QVector<PtyCommand> commands, int expectedPackages = 0);
    void launchNextCommand();
    void onMasterReadable();
    void pollChildExit();
    void cleanupPty();
    void appendRawOutput(const QByteArray &bytes);
    void commitLine(const QString &line);
    void parseProgressFromLine(const QString &line);
    void recordAurPackageCandidate(const QString &name);
    QStringList resolveReviewPackages() const;
    void detectPrompt();
    void clearInputPrompt();
    void finishJob(bool ok, int code, const QString &errMsg = QString());
    QString findPkgbuildDir(const QString &packageName) const;
    static QString stripAnsi(const QString &input);

    ConfigManager *m_config = nullptr;
    std::unique_ptr<QLockFile> m_lockFile;

    QVector<PtyCommand> m_queue;
    PtyCommand m_activeCmd;

    int m_masterFd = -1;
    pid_t m_childPid = -1;
    QSocketNotifier *m_notifier = nullptr;
    QTimer m_waitTimer;
    QTimer m_promptTimer;
    QTimer m_elapsedTimerTick;
    QElapsedTimer m_elapsed;
    QDateTime m_jobStartTime;
    qint64 m_finalElapsedMs = 0;

    bool m_running = false;
    bool m_finished = false;
    bool m_succeeded = false;
    int m_exitCode = 0;
    QString m_jobKind;
    QString m_jobTitle;

    int m_currentStep = 2;
    double m_progress = 0.0;
    QString m_currentAction;
    QString m_statusDetail;
    int m_packageIndex = 0;
    int m_packageTotal = 0;
    bool m_dbLocked = false;
    bool m_alreadyRunning = false;
    QString m_errorSummary;
    QStringList m_aurPackages;

    QString m_terminalLog;
    QString m_partialLine;
    bool m_lastLineWasBlank = false;
    bool m_pendingCr = false;

    bool m_needsInput = false;
    QString m_inputKind;
    QString m_inputTitle;
    QString m_inputDescription;
    QString m_inputPromptLine;
    QString m_inputPackage;
    QStringList m_inputPackages;
    QString m_inputDeclineLabel;
};
