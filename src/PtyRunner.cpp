// SPDX-License-Identifier: GPL-3.0-or-later
#include "PtyRunner.h"

#include "ConfigManager.h"
#include "HostEnv.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {

constexpr int kMaxLogChars = 240000;
constexpr qint64 kMaxPkgbuildBytes = 131072;

bool isSafePkgName(const QString &name)
{
    if (name.isEmpty() || name.size() > 160) {
        return false;
    }
    if (name.contains(QLatin1Char('/')) || name.contains(QStringLiteral("..")) || name.contains(QLatin1Char('\0'))) {
        return false;
    }
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9@._+:-]+$"));
    return re.match(name).hasMatch();
}

} // namespace

PtyRunner::PtyRunner(ConfigManager *config, QObject *parent)
    : QObject(parent)
    , m_config(config)
{
    m_waitTimer.setInterval(120);
    connect(&m_waitTimer, &QTimer::timeout, this, &PtyRunner::pollChildExit);

    m_promptTimer.setSingleShot(true);
    m_promptTimer.setInterval(260);
    connect(&m_promptTimer, &QTimer::timeout, this, &PtyRunner::detectPrompt);

    m_elapsedTimerTick.setInterval(1000);
    connect(&m_elapsedTimerTick, &QTimer::timeout, this, [this]() {
        if (m_running) {
            emit stateChanged();
        }
    });
}

PtyRunner::~PtyRunner()
{
    if (m_childPid > 0) {
        ::kill(m_childPid, SIGTERM);
        ::waitpid(m_childPid, nullptr, WNOHANG);
    }
    cleanupPty();
}

QString PtyRunner::terminalLog() const
{
    if (m_partialLine.isEmpty()) {
        return m_terminalLog;
    }
    return m_terminalLog + m_partialLine;
}

int PtyRunner::logLineCount() const
{
    const QString full = terminalLog();
    if (full.trimmed().isEmpty()) {
        return 0;
    }
    int count = full.count(QLatin1Char('\n'));
    if (!full.endsWith(QLatin1Char('\n'))) {
        ++count;
    }
    return qMax(1, count);
}

QString PtyRunner::elapsedText() const
{
    const qint64 ms = m_running ? m_elapsed.elapsed() : m_finalElapsedMs;
    const qint64 totalSec = qMax<qint64>(0, ms / 1000);
    const qint64 mins = totalSec / 60;
    const qint64 secs = totalSec % 60;
    if (mins > 0) {
        return QStringLiteral("%1 minute%2 %3 second%4")
            .arg(mins)
            .arg(mins == 1 ? QString() : QStringLiteral("s"))
            .arg(secs)
            .arg(secs == 1 ? QString() : QStringLiteral("s"));
    }
    return QStringLiteral("%1 second%2")
        .arg(secs)
        .arg(secs == 1 ? QString() : QStringLiteral("s"));
}

QString PtyRunner::stripAnsi(const QString &input)
{
    QString out = input;
    static const QRegularExpression oscRe(QStringLiteral("\\x1B\\][^\\x07\\x1B]*(\\x07|\\x1B\\\\)"));
    static const QRegularExpression csiRe(QStringLiteral("\\x1B\\[[0-9;?]*[ -/]*[@-~]"));
    static const QRegularExpression singleRe(QStringLiteral("\\x1B[@-Z\\\\-_]"));
    out.remove(oscRe);
    out.remove(csiRe);
    out.remove(singleRe);
    return out;
}

bool PtyRunner::acquireLockAndCheckDb(bool checksPacmanLock)
{
    m_dbLocked = false;
    m_alreadyRunning = false;

    if (checksPacmanLock && QFileInfo::exists(QStringLiteral("/var/lib/pacman/db.lck"))) {
        m_dbLocked = true;
        finishJob(false, 1, QStringLiteral("The package database is locked (/var/lib/pacman/db.lck). Wait for any other package manager to finish."));
        return false;
    }

    auto lock = std::make_unique<QLockFile>(QDir::tempPath() + QStringLiteral("/patchwing.lock"));
    lock->setStaleLockTime(0);
    if (!lock->tryLock(0)) {
        m_alreadyRunning = true;
        finishJob(false, 17, QStringLiteral("Another Patchwing operation is already running."));
        return false;
    }
    m_lockFile = std::move(lock);
    return true;
}

void PtyRunner::startFullUpgrade(bool includeAurDevel, int expectedPackages, const QStringList &knownAurPackages)
{
    if (m_running) {
        return;
    }

    m_aurPackages.clear();
    for (const QString &pkg : knownAurPackages) {
        recordAurPackageCandidate(pkg);
    }

    QVector<PtyCommand> cmds;
    const QString priv = m_config ? m_config->privilegeCommand() : QStringLiteral("sudo");
    const bool useAur = m_config && !m_config->noAur() && !m_config->aurHelper().isEmpty()
        && !QStandardPaths::findExecutable(m_config->aurHelper()).isEmpty();

    if (useAur) {
        const QString helper = m_config->aurHelper();
        QStringList args = {QStringLiteral("-Syu")};
        if (includeAurDevel) {
            args << QStringLiteral("--devel");
        }
        // Keep sudo alive across long AUR builds so the user only authorizes once.
        // If pkexec is selected, pass --sudo pkexec so KDE/Polkit handles auth/biometrics natively
        // (and do NOT enable --sudoloop, which would spam repeated Polkit dialogs).
        if (priv == QStringLiteral("pkexec") && !QStandardPaths::findExecutable(QStringLiteral("pkexec")).isEmpty()) {
            args << QStringLiteral("--sudo") << QStringLiteral("pkexec");
        } else if (priv == QStringLiteral("sudo") || priv == QStringLiteral("sudo-rs")) {
            if (!QStandardPaths::findExecutable(priv).isEmpty()) {
                args << QStringLiteral("--sudo") << priv;
            }
            args << QStringLiteral("--sudoloop");
        } else if (!priv.isEmpty() && !QStandardPaths::findExecutable(priv).isEmpty()) {
            args << QStringLiteral("--sudo") << priv;
        }
        args << QStringLiteral("--color") << QStringLiteral("never");
        cmds.append({QStringLiteral("Updating system and AUR packages…"), helper, args, true});
    } else {
        const QString privBin = QStandardPaths::findExecutable(priv).isEmpty() ? QStringLiteral("pkexec") : priv;
        cmds.append({
            QStringLiteral("Updating system packages…"),
            privBin,
            {QStringLiteral("pacman"), QStringLiteral("-Syu"), QStringLiteral("--color"), QStringLiteral("never")},
            true
        });
    }

    if (m_config && !m_config->noFlatpak() && !QStandardPaths::findExecutable(QStringLiteral("flatpak")).isEmpty()) {
        cmds.append({
            QStringLiteral("Updating Flatpak applications…"),
            QStringLiteral("flatpak"),
            {QStringLiteral("update"), QStringLiteral("-y")},
            true
        });
    }

    if (!acquireLockAndCheckDb(true)) {
        return;
    }
    startQueue(QStringLiteral("upgrade"), QStringLiteral("Updating your system"), std::move(cmds), expectedPackages);
}

void PtyRunner::startRemoveOrphans(const QStringList &packages)
{
    if (m_running || packages.isEmpty()) {
        return;
    }
    m_aurPackages.clear();
    QStringList cleanPkgs;
    for (const QString &pkg : packages) {
        const QString trimmed = pkg.trimmed();
        if (isSafePkgName(trimmed)) {
            cleanPkgs << trimmed;
        }
    }
    if (cleanPkgs.isEmpty()) {
        return;
    }

    const QString priv = m_config ? m_config->privilegeCommand() : QStringLiteral("sudo");
    const QString privBin = QStandardPaths::findExecutable(priv).isEmpty() ? QStringLiteral("pkexec") : priv;
    QStringList args = {QStringLiteral("pacman"), QStringLiteral("-Rns"), QStringLiteral("--color"), QStringLiteral("never")};
    args << cleanPkgs;

    if (!acquireLockAndCheckDb(true)) {
        return;
    }
    startQueue(QStringLiteral("orphans"), QStringLiteral("Removing orphan packages"),
               {{QStringLiteral("Removing unused dependencies…"), privBin, args, false}}, cleanPkgs.size());
}

void PtyRunner::startCleanCache(int keepOld, int keepUninstalled)
{
    if (m_running) {
        return;
    }
    m_aurPackages.clear();
    const QString priv = m_config ? m_config->privilegeCommand() : QStringLiteral("sudo");
    const QString privBin = QStandardPaths::findExecutable(priv).isEmpty() ? QStringLiteral("pkexec") : priv;

    QVector<PtyCommand> cmds;
    if (keepUninstalled >= 0) {
        // Combine both paccache passes into one elevated invocation so the user only authenticates once.
        cmds.append({
            QStringLiteral("Pruning old and uninstalled cached packages…"),
            privBin,
            {QStringLiteral("sh"), QStringLiteral("-c"),
             QStringLiteral("paccache -rk \"$1\" && paccache -ruk \"$2\""),
             QStringLiteral("patchwing-cache"),
             QString::number(qMax(0, keepOld)),
             QString::number(qMax(0, keepUninstalled))},
            false
        });
    } else {
        cmds.append({
            QStringLiteral("Pruning old cached package versions…"),
            privBin,
            {QStringLiteral("paccache"), QStringLiteral("-rk"), QString::number(qMax(0, keepOld))},
            false
        });
    }

    if (!acquireLockAndCheckDb(false)) {
        return;
    }
    startQueue(QStringLiteral("cache"), QStringLiteral("Cleaning package cache"), std::move(cmds));
}

void PtyRunner::startCleanUnusedFlatpaks()
{
    if (m_running || QStandardPaths::findExecutable(QStringLiteral("flatpak")).isEmpty()) {
        return;
    }
    m_aurPackages.clear();
    if (!acquireLockAndCheckDb(false)) {
        return;
    }
    startQueue(QStringLiteral("flatpak"), QStringLiteral("Checking unused Flatpak runtimes"),
               {{QStringLiteral("Removing unused Flatpak runtimes…"), QStringLiteral("flatpak"),
                 {QStringLiteral("uninstall"), QStringLiteral("--unused")}, false}});
}

void PtyRunner::startRestartServices(const QStringList &services)
{
    if (m_running || services.isEmpty()) {
        return;
    }
    m_aurPackages.clear();
    QStringList safeUnits;
    static const QRegularExpression unitRe(QStringLiteral("^[A-Za-z0-9@._:-]+\\.service$"));
    for (const QString &svc : services) {
        const QString trimmed = svc.trimmed();
        if (unitRe.match(trimmed).hasMatch()) {
            safeUnits << trimmed;
        }
    }
    if (safeUnits.isEmpty()) {
        return;
    }

    const QString priv = m_config ? m_config->privilegeCommand() : QStringLiteral("sudo");
    const QString privBin = QStandardPaths::findExecutable(priv).isEmpty() ? QStringLiteral("pkexec") : priv;
    QStringList args = {QStringLiteral("systemctl"), QStringLiteral("restart")};
    args << safeUnits;

    if (!acquireLockAndCheckDb(false)) {
        return;
    }
    startQueue(QStringLiteral("services"), QStringLiteral("Restarting background services"),
               {{QStringLiteral("Restarting selected services…"), privBin, args, false}}, safeUnits.size());
}

void PtyRunner::startKeepCurrentConfig(const QString &fullPath)
{
    if (m_running) {
        return;
    }
    if (!fullPath.startsWith(QStringLiteral("/etc/")) ||
        fullPath.contains(QStringLiteral("..")) ||
        (!fullPath.endsWith(QStringLiteral(".pacnew")) && !fullPath.endsWith(QStringLiteral(".pacsave")))) {
        return;
    }
    m_aurPackages.clear();

    const QString priv = m_config ? m_config->privilegeCommand() : QStringLiteral("sudo");
    const QString privBin = QStandardPaths::findExecutable(priv).isEmpty() ? QStringLiteral("pkexec") : priv;

    if (!acquireLockAndCheckDb(false)) {
        return;
    }
    startQueue(QStringLiteral("configs"), QStringLiteral("Removing unused config file"),
               {{QStringLiteral("Removing %1…").arg(fullPath), privBin,
                 {QStringLiteral("rm"), QStringLiteral("-f"), QStringLiteral("--"), fullPath}, false}});
}

void PtyRunner::startQueue(const QString &kind, const QString &title, QVector<PtyCommand> commands, int expectedPackages)
{
    m_queue = std::move(commands);
    m_jobKind = kind;
    m_jobTitle = title;
    m_running = true;
    m_finished = false;
    m_succeeded = false;
    m_exitCode = 0;
    m_errorSummary.clear();
    m_terminalLog.clear();
    m_partialLine.clear();
    m_lastLineWasBlank = false;
    m_pendingCr = false;
    m_progress = 0.04;
    m_packageIndex = 0;
    m_packageTotal = qMax(0, expectedPackages);
    m_currentStep = (kind == QStringLiteral("upgrade")) ? 2 : (kind == QStringLiteral("services") ? 4 : 3);
    m_finalElapsedMs = 0;
    m_jobStartTime = QDateTime::currentDateTimeUtc();
    m_elapsed.start();
    m_elapsedTimerTick.start();
    clearInputPrompt();

    emit logChanged();
    emit stateChanged();

    launchNextCommand();
}

void PtyRunner::launchNextCommand()
{
    if (m_queue.isEmpty()) {
        if (m_jobKind == QStringLiteral("upgrade") && m_config) {
            m_config->recordUpdateCompletedToday();
        }
        finishJob(true, 0);
        return;
    }

    m_activeCmd = m_queue.takeFirst();
    m_currentAction = m_activeCmd.stageTitle;
    m_statusDetail = m_packageTotal > 0
        ? QStringLiteral("%1 of %2 packages").arg(m_packageIndex).arg(m_packageTotal)
        : QStringLiteral("Working…");

    commitLine(QStringLiteral("$ %1 %2").arg(m_activeCmd.program, m_activeCmd.args.join(QLatin1Char(' '))));
    emit logChanged();
    emit stateChanged();

    int masterFd = -1;
    int slaveFd = -1;
    struct winsize ws{};
    ws.ws_row = 30;
    ws.ws_col = 100;
    if (::openpty(&masterFd, &slaveFd, nullptr, nullptr, &ws) != 0) {
        finishJob(false, -1, QStringLiteral("Could not allocate pseudo-terminal: %1").arg(QString::fromLocal8Bit(std::strerror(errno))));
        return;
    }

    std::vector<QByteArray> utf8Args;
    utf8Args.reserve(m_activeCmd.args.size() + 1);
    utf8Args.push_back(m_activeCmd.program.toUtf8());
    for (const QString &arg : m_activeCmd.args) {
        utf8Args.push_back(arg.toUtf8());
    }
    std::vector<char *> argv;
    argv.reserve(utf8Args.size() + 1);
    for (auto &ba : utf8Args) {
        argv.push_back(ba.data());
    }
    argv.push_back(nullptr);

    const pid_t pid = ::fork();
    if (pid < 0) {
        ::close(masterFd);
        ::close(slaveFd);
        finishJob(false, -1, QStringLiteral("Could not start child process."));
        return;
    }

    if (pid == 0) {
        ::close(masterFd);
        ::setsid();
        ::ioctl(slaveFd, TIOCSCTTY, 0);
        ::dup2(slaveFd, STDIN_FILENO);
        ::dup2(slaveFd, STDOUT_FILENO);
        ::dup2(slaveFd, STDERR_FILENO);
        if (slaveFd > STDERR_FILENO) {
            ::close(slaveFd);
        }
        HostEnv::applyInChildProcess();
        ::setenv("TERM", "xterm-256color", 1);
        ::setenv("LANG", "C.UTF-8", 1);
        ::setenv("LC_ALL", "C.UTF-8", 1);
        ::setenv("PAGER", "cat", 1);
        ::setenv("GIT_PAGER", "cat", 1);
        ::setenv("PARU_PAGER", "cat", 1);
        ::execvp(argv[0], argv.data());
        _exit(127);
    }

    ::close(slaveFd);
    m_masterFd = masterFd;
    m_childPid = pid;

    const int flags = ::fcntl(m_masterFd, F_GETFL, 0);
    if (flags >= 0) {
        ::fcntl(m_masterFd, F_SETFL, flags | O_NONBLOCK);
    }

    m_notifier = new QSocketNotifier(m_masterFd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &PtyRunner::onMasterReadable);
    m_waitTimer.start();
}

void PtyRunner::onMasterReadable()
{
    if (m_masterFd < 0) {
        return;
    }

    char buf[4096];
    QByteArray chunk;
    while (true) {
        const ssize_t n = ::read(m_masterFd, buf, sizeof(buf));
        if (n > 0) {
            chunk.append(buf, static_cast<qsizetype>(n));
        } else {
            break;
        }
    }

    if (!chunk.isEmpty()) {
        appendRawOutput(chunk);
        m_promptTimer.start();
    }
}

void PtyRunner::commitLine(const QString &rawLine)
{
    // Strip trailing whitespace only so indentation in PKGBUILDs / diffs is preserved.
    QString line = rawLine;
    while (!line.isEmpty() && (line.back() == QLatin1Char(' ') || line.back() == QLatin1Char('\t'))) {
        line.chop(1);
    }

    const bool isBlank = line.isEmpty();
    if (isBlank) {
        // Collapse repeated blank lines (fixes pacman/paru/PTY redraw blank-line floods).
        if (m_terminalLog.isEmpty() || m_lastLineWasBlank) {
            return;
        }
        m_lastLineWasBlank = true;
        m_terminalLog += QLatin1Char('\n');
        return;
    }

    m_lastLineWasBlank = false;
    parseProgressFromLine(line);
    m_terminalLog += line + QLatin1Char('\n');
}

void PtyRunner::appendRawOutput(const QByteArray &bytes)
{
    const QString cleaned = stripAnsi(QString::fromUtf8(bytes));
    if (cleaned.isEmpty()) {
        return;
    }

    for (const QChar ch : cleaned) {
        if (m_pendingCr) {
            m_pendingCr = false;
            if (ch == QLatin1Char('\n')) {
                // Standard CRLF line terminator — commit current line cleanly!
                commitLine(m_partialLine);
                m_partialLine.clear();
                continue;
            }
            // Standalone CR — overwrite current line in-place (progress bars).
            m_partialLine.clear();
        }

        if (ch == QLatin1Char('\r')) {
            m_pendingCr = true;
        } else if (ch == QLatin1Char('\n')) {
            commitLine(m_partialLine);
            m_partialLine.clear();
        } else if (ch == QLatin1Char('\b')) {
            if (!m_partialLine.isEmpty()) {
                m_partialLine.chop(1);
            }
        } else if (ch.unicode() >= 32 || ch == QLatin1Char('\t')) {
            m_partialLine.append(ch);
        }
    }

    if (m_terminalLog.size() > kMaxLogChars) {
        m_terminalLog = m_terminalLog.right(kMaxLogChars);
    }

    emit logChanged();
    emit stateChanged();
}

void PtyRunner::recordAurPackageCandidate(const QString &rawName)
{
    const QString name = rawName.trimmed();
    if (!isSafePkgName(name) || m_aurPackages.contains(name)) {
        return;
    }
    if (!findPkgbuildDir(name).isEmpty()) {
        m_aurPackages.append(name);
    }
}

void PtyRunner::parseProgressFromLine(const QString &line)
{
    const QString trimmed = line.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }

    // Track paru/yay AUR PKGBUILD downloads: ":: (1/1) Downloaded PKGBUILD: spicetify-cli"
    static const QRegularExpression dlPkgbuildRe(QStringLiteral("Downloaded PKGBUILD:\\s*([A-Za-z0-9@._+:-]+)"));
    if (const auto m = dlPkgbuildRe.match(trimmed); m.hasMatch()) {
        recordAurPackageCandidate(m.captured(1));
    }

    // Track paru/yay "Parsing SRCINFO: spicetify-cli"
    static const QRegularExpression srcinfoRe(QStringLiteral("Parsing SRCINFO:\\s*([A-Za-z0-9@._+:-]+)"));
    if (const auto m = srcinfoRe.match(trimmed); m.hasMatch()) {
        recordAurPackageCandidate(m.captured(1));
    }

    // Track "Building spicetify-cli 2.47.0-1"
    static const QRegularExpression aurBuildRe(QStringLiteral("(?:Building|Retrieving)\\s+([A-Za-z0-9@._+:-]+)"));
    if (trimmed.startsWith(QStringLiteral("::")) && trimmed.contains(QStringLiteral("Building "))) {
        if (const auto m = aurBuildRe.match(trimmed); m.hasMatch()) {
            recordAurPackageCandidate(m.captured(1));
        }
    }

    // Track "(x/y) upgrading foo..."
    static const QRegularExpression stepRe(QStringLiteral("^\\((\\d+)/(\\d+)\\)\\s+(upgrading|installing|reinstalling|removing|checking|loading)\\s+(.+)$"),
                                           QRegularExpression::CaseInsensitiveOption);
    if (const auto sm = stepRe.match(trimmed); sm.hasMatch()) {
        const int idx = sm.captured(1).toInt();
        const int tot = sm.captured(2).toInt();
        const QString verb = sm.captured(3).toLower();
        const QString target = sm.captured(4).trimmed();
        if (tot > 0) {
            m_packageIndex = idx;
            m_packageTotal = tot;
            const double stageFrac = static_cast<double>(idx) / static_cast<double>(tot);
            if (verb == QStringLiteral("checking") || verb == QStringLiteral("loading")) {
                m_progress = qMax(m_progress, 0.15 + stageFrac * 0.25);
                m_currentAction = QStringLiteral("Verifying %1").arg(target);
            } else {
                m_progress = qMax(m_progress, 0.40 + stageFrac * 0.55);
                const QString titleVerb = verb.left(1).toUpper() + verb.mid(1);
                m_currentAction = QStringLiteral("%1 %2").arg(titleVerb, target);
            }
            m_statusDetail = QStringLiteral("%1 of %2 packages").arg(idx).arg(tot);
        }
        return;
    }

    if (trimmed.startsWith(QStringLiteral(":: Synchronizing package databases"))) {
        m_currentAction = QStringLiteral("Synchronizing package databases…");
        m_progress = qMax(m_progress, 0.08);
    } else if (trimmed.startsWith(QStringLiteral(":: Starting full system upgrade"))) {
        m_currentAction = QStringLiteral("Resolving updates…");
        m_progress = qMax(m_progress, 0.14);
    } else if (trimmed.startsWith(QStringLiteral(":: Looking for PKGBUILD upgrades"))) {
        m_currentAction = QStringLiteral("Checking AUR packages…");
        m_progress = qMax(m_progress, 0.18);
    } else if (trimmed.startsWith(QStringLiteral(":: Retrieving packages"))) {
        m_currentAction = QStringLiteral("Downloading packages…");
        m_progress = qMax(m_progress, 0.22);
    } else if (trimmed.startsWith(QStringLiteral(":: Processing package changes"))) {
        m_currentAction = QStringLiteral("Installing packages…");
        m_progress = qMax(m_progress, 0.42);
    } else if (trimmed.startsWith(QStringLiteral(":: Running post-transaction hooks"))) {
        m_currentAction = QStringLiteral("Running post-update hooks…");
        m_progress = qMax(m_progress, 0.94);
        m_statusDetail = QStringLiteral("Finalizing system hooks");
    } else if (trimmed.contains(QStringLiteral("downloading")) && trimmed.contains(QStringLiteral(".pkg.tar"))) {
        const QString pkg = trimmed.section(QLatin1Char(' '), 0, 0);
        m_currentAction = QStringLiteral("Downloading %1…").arg(pkg);
    }
}

QStringList PtyRunner::resolveReviewPackages() const
{
    QStringList out = m_aurPackages;

    // Fallback: inspect AUR helper cache dirs for any PKGBUILD modified during this run.
    const QString cacheHome = qEnvironmentVariable("XDG_CACHE_HOME", QDir::homePath() + QStringLiteral("/.cache"));
    const QStringList roots = {
        cacheHome + QStringLiteral("/paru/clone"),
        cacheHome + QStringLiteral("/yay"),
        cacheHome + QStringLiteral("/pikaur/build"),
    };
    const QDateTime cutoff = m_jobStartTime.isValid()
        ? m_jobStartTime.addSecs(-5)
        : QDateTime::currentDateTimeUtc().addSecs(-120);

    for (const QString &root : roots) {
        QDir dir(root);
        if (!dir.exists()) continue;
        const QStringList subdirs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &sub : subdirs) {
            if (!isSafePkgName(sub) || out.contains(sub)) continue;
            const QFileInfo fi(dir.filePath(sub + QStringLiteral("/PKGBUILD")));
            if (fi.exists() && fi.lastModified().toUTC() >= cutoff) {
                out.append(sub);
            }
        }
    }
    return out;
}

void PtyRunner::detectPrompt()
{
    if (!m_running || m_masterFd < 0) {
        return;
    }

    const QString tail = m_partialLine.trimmed();
    const QString lastFullLine = m_terminalLog.section(QLatin1Char('\n'), -2, -2).trimmed();
    const QString probe = tail.isEmpty() ? lastFullLine : tail;
    if (probe.isEmpty()) {
        return;
    }

    // 1. Sudo / password prompt
    if (probe.contains(QRegularExpression(QStringLiteral("(\\[sudo\\].*password|Password:|doas.*password)"), QRegularExpression::CaseInsensitiveOption))
        && probe.endsWith(QLatin1Char(':'))) {
        m_needsInput = true;
        m_inputKind = QStringLiteral("password");
        m_inputTitle = QStringLiteral("Administrator password required");
        m_inputDescription = QStringLiteral("Enter your password to authorize this system operation. It is sent directly to the process and never saved.");
        m_inputPromptLine = probe;
        m_inputPackage.clear();
        m_inputPackages.clear();
        m_inputDeclineLabel = QStringLiteral("Cancel");
        m_statusDetail = QStringLiteral("Waiting for password");
        emit inputChanged();
        emit stateChanged();
        return;
    }

    // 2. AUR PKGBUILD review prompt (paru: "Proceed to review? [Y/n]:" — note 'n' aborts/skips the package!)
    if (probe.contains(QStringLiteral("Review PKGBUILD"), Qt::CaseInsensitive) ||
        probe.contains(QStringLiteral("Proceed to review"), Qt::CaseInsensitive) ||
        probe.contains(QStringLiteral("Packages to show diffs"), Qt::CaseInsensitive)) {
        const bool isParuReview = probe.contains(QStringLiteral("Proceed to review"), Qt::CaseInsensitive);
        m_inputPackages = resolveReviewPackages();
        m_inputPackage = m_inputPackages.isEmpty() ? QString() : m_inputPackages.first();
        m_needsInput = true;
        m_inputKind = QStringLiteral("pkgbuild");
        m_inputTitle = QStringLiteral("Your input is needed to continue");
        if (m_inputPackages.size() == 1) {
            m_inputDescription = QStringLiteral("Review the build instructions (PKGBUILD) for %1 before compiling.").arg(m_inputPackage);
        } else if (m_inputPackages.size() > 1) {
            m_inputDescription = QStringLiteral("Review the build instructions (PKGBUILD) for %1 AUR packages before compiling.").arg(m_inputPackages.size());
        } else {
            m_inputDescription = QStringLiteral("The AUR helper is asking whether you want to review build instructions before compiling.");
        }
        m_inputPromptLine = probe;
        m_inputDeclineLabel = isParuReview ? QStringLiteral("Skip package") : QStringLiteral("Skip review");
        m_statusDetail = QStringLiteral("Waiting for PKGBUILD review");
        emit inputChanged();
        emit stateChanged();
        return;
    }

    // 3. Standard [Y/n] confirmation
    if (probe.contains(QStringLiteral("[Y/n]"))) {
        m_needsInput = true;
        m_inputKind = QStringLiteral("confirm_yn");
        m_inputTitle = QStringLiteral("Confirmation needed");
        m_inputDescription = probe;
        m_inputPromptLine = probe;
        m_inputPackage.clear();
        m_inputPackages.clear();
        m_inputDeclineLabel = QStringLiteral("No");
        m_statusDetail = QStringLiteral("Waiting for a response");
        emit inputChanged();
        emit stateChanged();
        return;
    }

    // 4. Standard [y/N] confirmation
    if (probe.contains(QStringLiteral("[y/N]"))) {
        m_needsInput = true;
        m_inputKind = QStringLiteral("confirm_ny");
        m_inputTitle = QStringLiteral("Confirmation needed");
        m_inputDescription = probe;
        m_inputPromptLine = probe;
        m_inputPackage.clear();
        m_inputPackages.clear();
        m_inputDeclineLabel = QStringLiteral("Skip");
        m_statusDetail = QStringLiteral("Waiting for a response");
        emit inputChanged();
        emit stateChanged();
        return;
    }

    // 5. Generic selection / free-form prompt
    if (probe.contains(QStringLiteral("Enter a selection"), Qt::CaseInsensitive) ||
        probe.contains(QStringLiteral("Enter a number"), Qt::CaseInsensitive) ||
        probe.contains(QStringLiteral("Diffs to show"), Qt::CaseInsensitive) ||
        probe.contains(QStringLiteral("CleanBuild"), Qt::CaseInsensitive) ||
        (probe.startsWith(QStringLiteral("::")) && probe.endsWith(QLatin1Char('?')))) {
        m_needsInput = true;
        m_inputKind = QStringLiteral("generic");
        m_inputTitle = QStringLiteral("Your input is needed to continue");
        m_inputDescription = QStringLiteral("Reply below or press Enter to accept the default choice.");
        m_inputPromptLine = probe;
        m_inputPackage.clear();
        m_inputPackages.clear();
        m_inputDeclineLabel = QStringLiteral("Abort");
        m_statusDetail = QStringLiteral("Waiting for a response");
        emit inputChanged();
        emit stateChanged();
    }
}

void PtyRunner::clearInputPrompt()
{
    if (!m_needsInput) {
        return;
    }
    m_needsInput = false;
    m_inputKind.clear();
    m_inputTitle.clear();
    m_inputDescription.clear();
    m_inputPromptLine.clear();
    m_inputPackage.clear();
    m_inputPackages.clear();
    m_inputDeclineLabel.clear();
    emit inputChanged();
}

void PtyRunner::sendInput(const QString &text, bool echo)
{
    if (m_masterFd < 0) {
        return;
    }
    QByteArray payload = text.toUtf8();
    if (!payload.endsWith('\n')) {
        payload.append('\n');
    }
    const ssize_t ignored = ::write(m_masterFd, payload.constData(), static_cast<size_t>(payload.size()));
    Q_UNUSED(ignored);

    if (echo) {
        commitLine(m_partialLine + text);
        m_partialLine.clear();
        emit logChanged();
    }
    clearInputPrompt();
    emit stateChanged();
}

void PtyRunner::sendPassword(const QString &password)
{
    if (m_masterFd < 0) {
        return;
    }
    QByteArray payload = password.toUtf8();
    payload.append('\n');
    const ssize_t ignored = ::write(m_masterFd, payload.constData(), static_cast<size_t>(payload.size()));
    Q_UNUSED(ignored);
    payload.fill('\0');

    commitLine(m_partialLine + QStringLiteral("••••••••"));
    m_partialLine.clear();
    clearInputPrompt();
    emit logChanged();
    emit stateChanged();
}

void PtyRunner::sendCancel()
{
    if (m_masterFd >= 0) {
        const char ctrlC = 0x03;
        const ssize_t ignored = ::write(m_masterFd, &ctrlC, 1);
        Q_UNUSED(ignored);
    }
    if (m_childPid > 0) {
        ::kill(m_childPid, SIGINT);
    }
    m_queue.clear();
    clearInputPrompt();
    m_currentAction = QStringLiteral("Cancelling…");
    emit stateChanged();
}

void PtyRunner::pollChildExit()
{
    if (m_childPid <= 0) {
        m_waitTimer.stop();
        return;
    }

    int status = 0;
    const pid_t res = ::waitpid(m_childPid, &status, WNOHANG);
    if (res == 0) {
        return;
    }

    onMasterReadable();
    if (!m_partialLine.isEmpty()) {
        commitLine(m_partialLine);
        m_partialLine.clear();
        emit logChanged();
    }

    const int exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    m_childPid = -1;
    cleanupPty();

    if (exitCode != 0) {
        m_queue.clear();
        finishJob(false, exitCode, QStringLiteral("Command exited with code %1. Open technical details to inspect the log.").arg(exitCode));
        return;
    }

    launchNextCommand();
}

void PtyRunner::cleanupPty()
{
    m_waitTimer.stop();
    m_promptTimer.stop();
    if (m_notifier) {
        delete m_notifier;
        m_notifier = nullptr;
    }
    if (m_masterFd >= 0) {
        ::close(m_masterFd);
        m_masterFd = -1;
    }
}

void PtyRunner::finishJob(bool ok, int code, const QString &errMsg)
{
    cleanupPty();
    m_elapsedTimerTick.stop();
    m_finalElapsedMs = m_elapsed.isValid() ? m_elapsed.elapsed() : 0;
    m_running = false;
    m_finished = true;
    m_succeeded = ok;
    m_exitCode = code;
    m_errorSummary = errMsg;
    if (ok) {
        m_progress = 1.0;
        m_currentAction = (m_jobKind == QStringLiteral("upgrade"))
            ? QStringLiteral("Update complete!")
            : QStringLiteral("Done!");
        m_statusDetail = QStringLiteral("Completed in %1").arg(elapsedText());
    } else {
        m_currentAction = QStringLiteral("Action stopped");
        m_statusDetail = errMsg.isEmpty() ? QStringLiteral("Exit code %1").arg(code) : errMsg;
    }
    clearInputPrompt();
    m_lockFile.reset();

    emit stateChanged();
    emit jobCompleted(m_jobKind, ok);
}

void PtyRunner::reset()
{
    if (m_running) {
        return;
    }
    m_finished = false;
    m_succeeded = false;
    m_exitCode = 0;
    m_dbLocked = false;
    m_alreadyRunning = false;
    m_errorSummary.clear();
    m_progress = 0.0;
    emit stateChanged();
}

QString PtyRunner::findPkgbuildDir(const QString &packageName) const
{
    if (!isSafePkgName(packageName)) {
        return QString();
    }
    const QString cacheHome = qEnvironmentVariable("XDG_CACHE_HOME", QDir::homePath() + QStringLiteral("/.cache"));
    const QStringList candidates = {
        cacheHome + QStringLiteral("/paru/clone/") + packageName,
        cacheHome + QStringLiteral("/yay/") + packageName,
        cacheHome + QStringLiteral("/pikaur/build/") + packageName,
    };
    for (const QString &dir : candidates) {
        if (QFileInfo::exists(dir + QStringLiteral("/PKGBUILD"))) {
            return dir;
        }
    }
    return QString();
}

bool PtyRunner::hasPkgbuild(const QString &packageName) const
{
    return !findPkgbuildDir(packageName).isEmpty();
}

bool PtyRunner::hasAnyPkgbuild() const
{
    if (!m_inputPackages.isEmpty()) {
        for (const QString &pkg : m_inputPackages) {
            if (hasPkgbuild(pkg)) return true;
        }
    }
    return !m_inputPackage.isEmpty() && hasPkgbuild(m_inputPackage);
}

QString PtyRunner::readPkgbuild(const QString &packageName) const
{
    const QString dir = findPkgbuildDir(packageName);
    if (dir.isEmpty()) {
        return QString();
    }
    QFile file(dir + QStringLiteral("/PKGBUILD"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    return QString::fromUtf8(file.read(kMaxPkgbuildBytes));
}

QString PtyRunner::readPkgbuildDiff(const QString &packageName) const
{
    const QString dir = findPkgbuildDir(packageName);
    if (dir.isEmpty() || !QFileInfo::exists(dir + QStringLiteral("/.git"))) {
        return QString();
    }
    const QString git = QStandardPaths::findExecutable(QStringLiteral("git"));
    if (git.isEmpty()) {
        return QString();
    }

    QProcess proc;
    HostEnv::applyToProcess(proc);
    proc.start(git, {QStringLiteral("-C"), dir, QStringLiteral("show"), QStringLiteral("--no-color"),
                     QStringLiteral("--stat"), QStringLiteral("-p"), QStringLiteral("HEAD")});
    if (!proc.waitForFinished(2000) || proc.exitCode() != 0) {
        return QString();
    }
    const QByteArray raw = proc.readAllStandardOutput().left(kMaxPkgbuildBytes);
    return QString::fromUtf8(raw).trimmed();
}
