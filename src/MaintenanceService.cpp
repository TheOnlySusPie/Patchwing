// SPDX-License-Identifier: GPL-3.0-or-later
#include "MaintenanceService.h"

#include "ConfigManager.h"
#include "HostEnv.h"
#include "PackageService.h"

#include <QDesktopServices>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrl>

#include <alpm.h>

MaintenanceService::MaintenanceService(ConfigManager *config, QObject *parent)
    : QObject(parent)
    , m_config(config)
{
}

MaintenanceService::~MaintenanceService()
{
    const auto procs = findChildren<QProcess *>();
    for (QProcess *proc : procs) {
        if (proc->state() != QProcess::NotRunning) {
            proc->disconnect(this);
            proc->terminate();
            if (!proc->waitForFinished(250)) {
                proc->kill();
                proc->waitForFinished(250);
            }
        }
    }
}

QString MaintenanceService::orphanSizeText() const
{
    return PackageService::formatBytes(m_orphanTotalBytes);
}

QString MaintenanceService::cacheSizeText() const
{
    return PackageService::formatBytes(m_cacheBytes);
}

int MaintenanceService::cleanupBadgeCount() const
{
    return m_orphans.size() + (m_cacheBytes > 0 ? 1 : 0);
}

QString MaintenanceService::servicesSummaryText() const
{
    if (m_rebootRequired) {
        return QStringLiteral("Reboot recommended");
    }
    if (m_servicesScanned && !m_servicesList.isEmpty()) {
        return m_servicesList.size() == 1
            ? QStringLiteral("1 restart suggested")
            : QStringLiteral("%1 restarts suggested").arg(m_servicesList.size());
    }
    return QStringLiteral("No reboot needed");
}

QString MaintenanceService::describeService(const QString &unit)
{
    if (unit == QStringLiteral("NetworkManager.service")) {
        return QStringLiteral("Manages network connections. Restarting may briefly interrupt your connection.");
    }
    if (unit == QStringLiteral("accounts-daemon.service")) {
        return QStringLiteral("Provides user account information and settings to desktop apps.");
    }
    if (unit == QStringLiteral("ananicy-cpp.service")) {
        return QStringLiteral("Automatically adjusts process priorities for smoother responsiveness.");
    }
    if (unit == QStringLiteral("avahi-daemon.service")) {
        return QStringLiteral("Discovers printers and devices on your local network (mDNS/DNS-SD).");
    }
    if (unit == QStringLiteral("intel_lpmd.service")) {
        return QStringLiteral("Intel Low Power Mode daemon for idle power efficiency.");
    }
    if (unit == QStringLiteral("ollama.service")) {
        return QStringLiteral("Runs local AI language models in the background.");
    }
    if (unit == QStringLiteral("polkit.service")) {
        return QStringLiteral("Handles system-wide authorization and password/biometric prompts.");
    }
    if (unit == QStringLiteral("power-profiles-daemon.service")) {
        return QStringLiteral("Manages power saving, balanced, and performance profiles.");
    }
    if (unit == QStringLiteral("udisks2.service")) {
        return QStringLiteral("Handles mounting and managing storage drives and USB devices.");
    }
    if (unit == QStringLiteral("systemd-timesyncd.service") || unit == QStringLiteral("chronyd.service")) {
        return QStringLiteral("Keeps the system clock synchronized with internet time servers.");
    }
    if (unit == QStringLiteral("systemd-journald.service")) {
        return QStringLiteral("Collects and stores system log messages.");
    }
    if (unit == QStringLiteral("systemd-udevd.service")) {
        return QStringLiteral("Handles hardware device detection and events.");
    }
    if (unit == QStringLiteral("systemd-resolved.service")) {
        return QStringLiteral("Resolves domain names and caches DNS lookups.");
    }
    if (unit == QStringLiteral("dbus.service") || unit == QStringLiteral("dbus-broker.service")) {
        return QStringLiteral("Message bus that lets system services and desktop apps talk.");
    }
    if (unit == QStringLiteral("sshd.service")) {
        return QStringLiteral("Accepts incoming SSH remote connections.");
    }
    if (unit == QStringLiteral("cups.service")) {
        return QStringLiteral("Manages local and network printers.");
    }
    if (unit == QStringLiteral("bluetooth.service")) {
        return QStringLiteral("Manages Bluetooth wireless devices.");
    }
    if (unit == QStringLiteral("firewalld.service") || unit == QStringLiteral("ufw.service") || unit == QStringLiteral("nftables.service")) {
        return QStringLiteral("Enforces firewall rules for incoming and outgoing network traffic.");
    }
    if (unit == QStringLiteral("docker.service") || unit == QStringLiteral("containerd.service") || unit == QStringLiteral("podman.service")) {
        return QStringLiteral("Runs and manages software containers.");
    }
    if (unit == QStringLiteral("libvirtd.service") || unit == QStringLiteral("virtqemud.service")) {
        return QStringLiteral("Manages virtual machines.");
    }
    return QString();
}

QString MaintenanceService::serviceIconName(const QString &unit)
{
    const QString u = unit.toLower();
    if (u.contains(QStringLiteral("polkit")) || u.contains(QStringLiteral("account")) ||
        u.contains(QStringLiteral("ssh")) || u.contains(QStringLiteral("firewall")) ||
        u.contains(QStringLiteral("ufw")) || u.contains(QStringLiteral("nftables")) ||
        u.contains(QStringLiteral("apparmor")) || u.contains(QStringLiteral("fail2ban"))) {
        return QStringLiteral("shield");
    }
    if (u.contains(QStringLiteral("avahi")) || u.contains(QStringLiteral("resolved")) ||
        u.contains(QStringLiteral("nginx")) || u.contains(QStringLiteral("caddy")) ||
        u.contains(QStringLiteral("httpd"))) {
        return QStringLiteral("globe");
    }
    if (u.contains(QStringLiteral("network")) || u.contains(QStringLiteral("wifi")) ||
        u.contains(QStringLiteral("iwd")) || u.contains(QStringLiteral("wpa_")) ||
        u.contains(QStringLiteral("bluetooth")) || u.contains(QStringLiteral("tailscale")) ||
        u.contains(QStringLiteral("dhcp")) || u.contains(QStringLiteral("wg-quick"))) {
        return QStringLiteral("wifi");
    }
    if (u.contains(QStringLiteral("ananicy")) || u.contains(QStringLiteral("lpmd")) ||
        u.contains(QStringLiteral("thermal")) || u.contains(QStringLiteral("cpupower")) ||
        u.contains(QStringLiteral("tuned")) || u.contains(QStringLiteral("gamemode")) ||
        u.contains(QStringLiteral("irqbalance"))) {
        return QStringLiteral("cpu");
    }
    if (u.contains(QStringLiteral("power")) || u.contains(QStringLiteral("upower")) ||
        u.contains(QStringLiteral("acpid")) || u.contains(QStringLiteral("tlp"))) {
        return QStringLiteral("power");
    }
    if (u.contains(QStringLiteral("udisks")) || u.contains(QStringLiteral("smart")) ||
        u.contains(QStringLiteral("fstrim")) || u.contains(QStringLiteral("snapper")) ||
        u.contains(QStringLiteral("lvm")) || u.contains(QStringLiteral("mdmonitor")) ||
        u.contains(QStringLiteral("btrfs"))) {
        return QStringLiteral("drive");
    }
    if (u.contains(QStringLiteral("ollama")) || u.contains(QStringLiteral("nvidia")) ||
        u.contains(QStringLiteral("rocm")) || u.contains(QStringLiteral("lact")) ||
        u.contains(QStringLiteral("coolercontrol"))) {
        return QStringLiteral("gpu");
    }
    if (u.contains(QStringLiteral("docker")) || u.contains(QStringLiteral("container")) ||
        u.contains(QStringLiteral("podman")) || u.contains(QStringLiteral("libvirt")) ||
        u.contains(QStringLiteral("qemu"))) {
        return QStringLiteral("box");
    }
    if (u.contains(QStringLiteral("timesync")) || u.contains(QStringLiteral("chrony")) ||
        u.contains(QStringLiteral("ntp"))) {
        return QStringLiteral("clock");
    }
    if (u.contains(QStringLiteral("cups")) || u.contains(QStringLiteral("colord")) ||
        u.contains(QStringLiteral("sane"))) {
        return QStringLiteral("files");
    }
    if (u.contains(QStringLiteral("journal")) || u.contains(QStringLiteral("syslog")) ||
        u.contains(QStringLiteral("audit")) || u.contains(QStringLiteral("cron"))) {
        return QStringLiteral("news");
    }
    if (u.contains(QStringLiteral("udev")) || u.contains(QStringLiteral("dbus")) ||
        u.contains(QStringLiteral("pipewire")) || u.contains(QStringLiteral("wireplumber")) ||
        u.contains(QStringLiteral("pulse")) || u.contains(QStringLiteral("rtkit"))) {
        return QStringLiteral("gear");
    }
    return QStringLiteral("activity");
}

QString MaintenanceService::serviceIconTone(const QString &unit)
{
    const QString icon = serviceIconName(unit);
    if (icon == QStringLiteral("shield")) return QStringLiteral("warning");
    if (icon == QStringLiteral("cpu")) return QStringLiteral("teal");
    if (icon == QStringLiteral("power")) return QStringLiteral("warning");
    if (icon == QStringLiteral("drive")) return QStringLiteral("teal");
    if (icon == QStringLiteral("gpu")) return QStringLiteral("positive");
    if (icon == QStringLiteral("box")) return QStringLiteral("accent");
    if (icon == QStringLiteral("globe")) return QStringLiteral("cyan");
    if (icon == QStringLiteral("wifi")) return QStringLiteral("info");
    if (icon == QStringLiteral("gear")) return QStringLiteral("cyan");
    return QStringLiteral("info");
}

QString MaintenanceService::findTerminalEmulator()
{
    for (const QString &term : {QStringLiteral("konsole"), QStringLiteral("kitty"),
                                QStringLiteral("alacritty"), QStringLiteral("gnome-terminal"),
                                QStringLiteral("foot"), QStringLiteral("xterm")}) {
        const QString found = QStandardPaths::findExecutable(term);
        if (!found.isEmpty()) {
            return found;
        }
    }
    return QString();
}

void MaintenanceService::refresh()
{
    if (m_checking) {
        return;
    }
    m_checking = true;
    m_inFlight = 0;

    m_checkservicesInstalled = !QStandardPaths::findExecutable(QStringLiteral("checkservices")).isEmpty();
    m_snapperInstalled = !QStandardPaths::findExecutable(QStringLiteral("snapper")).isEmpty();
    m_flatpakInstalled = !QStandardPaths::findExecutable(QStringLiteral("flatpak")).isEmpty();

    emit stateChanged();

    checkKernelReboot();
    checkOrphans();
    checkCache();
    checkPacnewFiles();

    if (m_inFlight == 0) {
        m_checking = false;
        emit stateChanged();
    }
}

void MaintenanceService::checkKernelReboot()
{
    m_runningKernel = QSysInfo::kernelVersion();
    const QString kernelFile = QStringLiteral("/usr/lib/modules/%1/vmlinuz").arg(m_runningKernel);
    m_rebootRequired = !QFileInfo::exists(kernelFile);
}

void MaintenanceService::checkOrphans()
{
    const QString pacman = QStandardPaths::findExecutable(QStringLiteral("pacman"));
    if (pacman.isEmpty()) {
        return;
    }

    ++m_inFlight;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        QVariantList list;
        qint64 totalBytes = 0;

        if (status == QProcess::NormalExit && exitCode == 0) {
            const QStringList names = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            alpm_errno_t err = ALPM_ERR_OK;
            alpm_handle_t *handle = alpm_initialize("/", "/var/lib/pacman", &err);
            alpm_db_t *localDb = handle ? alpm_get_localdb(handle) : nullptr;

            for (const QString &rawName : names) {
                const QString name = rawName.trimmed();
                if (name.isEmpty()) continue;
                QString desc = QStringLiteral("Unused dependency");
                qint64 size = 0;
                if (localDb) {
                    if (alpm_pkg_t *pkg = alpm_db_get_pkg(localDb, name.toUtf8().constData())) {
                        if (const char *d = alpm_pkg_get_desc(pkg)) {
                            desc = QString::fromUtf8(d);
                        }
                        size = static_cast<qint64>(alpm_pkg_get_isize(pkg));
                    }
                }
                totalBytes += size;
                list.append(QVariantMap{
                    {QStringLiteral("name"), name},
                    {QStringLiteral("description"), desc},
                    {QStringLiteral("sizeBytes"), size},
                    {QStringLiteral("sizeText"), PackageService::formatBytes(size)},
                });
            }

            if (handle) {
                alpm_release(handle);
            }
        }

        m_orphans = std::move(list);
        m_orphanTotalBytes = totalBytes;
        finishCheck();
    });

    HostEnv::applyToProcess(*proc);
    proc->start(pacman, {QStringLiteral("-Qtdq")});
}

void MaintenanceService::checkCache()
{
    const QString paccache = QStandardPaths::findExecutable(QStringLiteral("paccache"));
    if (paccache.isEmpty()) {
        m_cacheBytes = 0;
        m_cachePackageCount = 0;
        return;
    }

    const int keep = m_config ? m_config->keepOldPackages() : 3;
    ++m_inFlight;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        qint64 bytes = 0;
        int count = 0;
        if (status == QProcess::NormalExit && exitCode == 0) {
            static const QRegularExpression re(
                QStringLiteral("(\\d+)\\s+candidate[s]?\\s*\\(disk space saved:\\s*([0-9.]+)\\s*(B|KiB|MiB|GiB|KB|MB|GB)\\)"),
                QRegularExpression::CaseInsensitiveOption);
            const auto m = re.match(out);
            if (m.hasMatch()) {
                count = m.captured(1).toInt();
                const double val = m.captured(2).toDouble();
                const QString unit = m.captured(3).toUpper();
                if (unit == QStringLiteral("GIB") || unit == QStringLiteral("GB")) {
                    bytes = static_cast<qint64>(val * 1024.0 * 1024.0 * 1024.0);
                } else if (unit == QStringLiteral("MIB") || unit == QStringLiteral("MB")) {
                    bytes = static_cast<qint64>(val * 1024.0 * 1024.0);
                } else if (unit == QStringLiteral("KIB") || unit == QStringLiteral("KB")) {
                    bytes = static_cast<qint64>(val * 1024.0);
                } else {
                    bytes = static_cast<qint64>(val);
                }
            }
        }

        m_cachePackageCount = count;
        m_cacheBytes = bytes;
        finishCheck();
    });

    HostEnv::applyToProcess(*proc);
    proc->start(paccache, {QStringLiteral("-d"), QStringLiteral("-k"), QString::number(keep)});
}

void MaintenanceService::checkPacnewFiles()
{
    const QString pacdiff = QStandardPaths::findExecutable(QStringLiteral("pacdiff"));
    if (pacdiff.isEmpty()) {
        m_configFiles.clear();
        return;
    }

    ++m_inFlight;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        QVariantList files;
        if (status == QProcess::NormalExit && exitCode == 0) {
            const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (const QString &rawPath : lines) {
                const QString path = rawPath.trimmed();
                if (path.isEmpty()) continue;
                QString kind = QStringLiteral(".pacnew");
                if (path.endsWith(QStringLiteral(".pacsave"))) {
                    kind = QStringLiteral(".pacsave");
                }
                const QString base = path.endsWith(kind) ? path.left(path.size() - kind.size()) : path;
                files.append(QVariantMap{
                    {QStringLiteral("path"), base},
                    {QStringLiteral("fullPath"), path},
                    {QStringLiteral("kind"), kind},
                });
            }
        }

        m_configFiles = std::move(files);
        finishCheck();
    });

    HostEnv::applyToProcess(*proc);
    proc->start(pacdiff, {QStringLiteral("-o")});
}

void MaintenanceService::scanServicesWithElevation()
{
    if (m_servicesScanning || !m_checkservicesInstalled) {
        return;
    }
    const QString pkexec = QStandardPaths::findExecutable(QStringLiteral("pkexec"));
    const QString checkservices = QStandardPaths::findExecutable(QStringLiteral("checkservices"));
    if (pkexec.isEmpty() || checkservices.isEmpty()) {
        m_servicesScanError = QStringLiteral("pkexec or checkservices is unavailable.");
        emit stateChanged();
        return;
    }

    m_servicesScanning = true;
    m_servicesScanError.clear();
    emit stateChanged();

    // Exact same ignored display-manager units as cachy-update's restart_services.sh
    const QStringList args = {
        checkservices, QStringLiteral("-F"), QStringLiteral("-P"), QStringLiteral("-R"),
        QStringLiteral("-i"), QStringLiteral("gdm.service"),
        QStringLiteral("-i"), QStringLiteral("plasmalogin.service"),
        QStringLiteral("-i"), QStringLiteral("sddm.service"),
        QStringLiteral("-i"), QStringLiteral("lightdm.service"),
        QStringLiteral("-i"), QStringLiteral("lxdm.service"),
        QStringLiteral("-i"), QStringLiteral("slim.service"),
        QStringLiteral("-i"), QStringLiteral("xdm.service"),
        QStringLiteral("-i"), QStringLiteral("greetd.service"),
        QStringLiteral("-i"), QStringLiteral("nodm.service"),
        QStringLiteral("-i"), QStringLiteral("ly.service"),
        QStringLiteral("-i"), QStringLiteral("lemurs.service"),
    };

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        const QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();

        m_servicesScanning = false;
        if (status == QProcess::NormalExit && (exitCode == 0 || exitCode == 1)) {
            QStringList units;
            static const QRegularExpression unitRe(QStringLiteral("'([A-Za-z0-9@._:-]+\\.service)'"));
            auto it = unitRe.globalMatch(out);
            while (it.hasNext()) {
                const QString unit = it.next().captured(1);
                if (!units.contains(unit)) {
                    units << unit;
                }
            }

            // Look up real systemd descriptions in a single read-only batch call for unknown services.
            QHash<QString, QString> systemdDescs;
            const QString systemctl = QStandardPaths::findExecutable(QStringLiteral("systemctl"));
            if (!systemctl.isEmpty() && !units.isEmpty()) {
                QProcess descProc;
                HostEnv::applyToProcess(descProc);
                QStringList descArgs = {QStringLiteral("show"), QStringLiteral("-p"), QStringLiteral("Id,Description")};
                descArgs << units;
                descProc.start(systemctl, descArgs);
                if (descProc.waitForFinished(2500) && descProc.exitCode() == 0) {
                    const QString raw = QString::fromUtf8(descProc.readAllStandardOutput());
                    const QStringList blocks = raw.split(QStringLiteral("\n\n"), Qt::SkipEmptyParts);
                    for (const QString &block : blocks) {
                        QString id;
                        QString desc;
                        const QStringList lines = block.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
                        for (const QString &line : lines) {
                            if (line.startsWith(QStringLiteral("Id="))) id = line.mid(3).trimmed();
                            else if (line.startsWith(QStringLiteral("Description="))) desc = line.mid(12).trimmed();
                        }
                        if (!id.isEmpty() && !desc.isEmpty()) {
                            systemdDescs.insert(id, desc);
                        }
                    }
                }
            }

            QVariantList items;
            for (const QString &unit : units) {
                QString desc = describeService(unit);
                if (desc.isEmpty()) {
                    desc = systemdDescs.value(unit, QStringLiteral("Background system service using updated libraries."));
                }
                items.append(QVariantMap{
                    {QStringLiteral("name"), unit},
                    {QStringLiteral("description"), desc},
                    {QStringLiteral("iconName"), serviceIconName(unit)},
                    {QStringLiteral("iconTone"), serviceIconTone(unit)},
                    {QStringLiteral("status"), QStringLiteral("Running")},
                });
            }
            m_servicesList = std::move(items);
            m_servicesScanned = true;
        } else {
            m_servicesScanError = err.isEmpty()
                ? QStringLiteral("Service scan cancelled or failed.")
                : err.section(QLatin1Char('\n'), 0, 0);
        }
        emit stateChanged();
    });

    HostEnv::applyToProcess(*proc);
    proc->start(pkexec, args);
}

void MaintenanceService::openConfigDiff(const QString &basePath, const QString &fullPath)
{
    if (!fullPath.startsWith(QStringLiteral("/etc/")) || !basePath.startsWith(QStringLiteral("/etc/")) ||
        fullPath.contains(QStringLiteral("..")) || basePath.contains(QStringLiteral(".."))) {
        return;
    }

    const QString term = findTerminalEmulator();
    if (term.isEmpty()) {
        m_lastActionNotice = QStringLiteral("No terminal emulator found to launch diff.");
        emit noticeChanged();
        return;
    }

    const QString diffRaw = (m_config && !m_config->diffProg().isEmpty())
        ? m_config->diffProg()
        : QStringLiteral("diff -u");
    const QStringList diffParts = diffRaw.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (diffParts.isEmpty()) {
        return;
    }

    QStringList termArgs;
    const QString termBase = QFileInfo(term).fileName();
    if (termBase == QStringLiteral("konsole") || termBase == QStringLiteral("alacritty") || termBase == QStringLiteral("xterm")) {
        termArgs << QStringLiteral("-e");
    } else if (termBase == QStringLiteral("gnome-terminal")) {
        termArgs << QStringLiteral("--");
    }

    // Use read-only diff/viewer in terminal; users merge manually with elevated editor if desired.
    termArgs << QStringLiteral("sh") << QStringLiteral("-c")
             << QStringLiteral("\"$@\"; echo; printf 'Press Enter to close...'; read _")
             << QStringLiteral("patchwing-diff")
             << diffParts.first();
    for (int i = 1; i < diffParts.size(); ++i) {
        termArgs << diffParts.at(i);
    }
    termArgs << basePath << fullPath;

    HostEnv::startDetachedClean(term, termArgs);
}

void MaintenanceService::openConfigFolder()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QStringLiteral("/etc")));
}

void MaintenanceService::requestReboot()
{
    const QString systemctl = QStandardPaths::findExecutable(QStringLiteral("systemctl"));
    if (!systemctl.isEmpty()) {
        HostEnv::startDetachedClean(systemctl, {QStringLiteral("reboot")});
    }
}

void MaintenanceService::finishCheck()
{
    if (--m_inFlight <= 0) {
        m_inFlight = 0;
        m_checking = false;
        emit stateChanged();
    }
}
