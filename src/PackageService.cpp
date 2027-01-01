// SPDX-License-Identifier: GPL-3.0-or-later
#include "PackageService.h"

#include "ConfigManager.h"
#include "HostEnv.h"

#include <QDir>
#include <QRegularExpression>
#include <QStandardPaths>
#include <algorithm>

#include <alpm.h>

namespace {

bool isKernelPackage(const QString &name)
{
    return name.startsWith(QStringLiteral("linux-cachyos")) ||
           name == QStringLiteral("linux") ||
           name == QStringLiteral("linux-lts") ||
           name == QStringLiteral("linux-zen") ||
           name == QStringLiteral("linux-hardened");
}

bool isGpuPackage(const QString &name)
{
    return name.contains(QStringLiteral("nvidia")) ||
           name.contains(QStringLiteral("mesa")) ||
           name.contains(QStringLiteral("vulkan")) ||
           name.contains(QStringLiteral("amdgpu")) ||
           name.contains(QStringLiteral("intel-media")) ||
           name.contains(QStringLiteral("opencl"));
}

bool isBrowserPackage(const QString &name)
{
    return name.contains(QStringLiteral("firefox")) ||
           name.contains(QStringLiteral("chromium")) ||
           name.contains(QStringLiteral("brave")) ||
           name.contains(QStringLiteral("zen-browser")) ||
           name.contains(QStringLiteral("vivaldi")) ||
           name.contains(QStringLiteral("librewolf"));
}

bool isTerminalPackage(const QString &name)
{
    return name == QStringLiteral("kitty") ||
           name == QStringLiteral("alacritty") ||
           name == QStringLiteral("konsole") ||
           name == QStringLiteral("ghostty") ||
           name == QStringLiteral("wezterm") ||
           name == QStringLiteral("foot");
}

QString mapRepoToSource(const QString &repo)
{
    if (repo.startsWith(QStringLiteral("cachyos"), Qt::CaseInsensitive)) {
        return QStringLiteral("CachyOS");
    }
    return QStringLiteral("Arch");
}

} // namespace

PackageService::PackageService(ConfigManager *config, QObject *parent)
    : QAbstractListModel(parent)
    , m_config(config)
{
    m_clockTimer.setInterval(30000);
    connect(&m_clockTimer, &QTimer::timeout, this, &PackageService::lastCheckedChanged);
    m_clockTimer.start();
}

PackageService::~PackageService()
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

int PackageService::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_filtered.size();
}

QVariant PackageService::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_filtered.size()) {
        return {};
    }
    const PackageUpdate &pkg = m_filtered.at(index.row());
    switch (role) {
    case NameRole:             return pkg.name;
    case DescriptionRole:      return pkg.description;
    case OldVersionRole:       return pkg.oldVersion;
    case NewVersionRole:       return pkg.newVersion;
    case SourceRole:           return pkg.source;
    case RepoNameRole:         return pkg.repoName;
    case AppIdRole:            return pkg.appId;
    case IconNameRole:         return pkg.iconName;
    case IconToneRole:         return pkg.iconTone;
    case DownloadSizeRole:     return pkg.downloadSize;
    case DownloadSizeTextRole: return pkg.downloadSize > 0 ? formatBytes(pkg.downloadSize) : QString();
    case ImportantRole:        return pkg.important;
    default:                   return {};
    }
}

QHash<int, QByteArray> PackageService::roleNames() const
{
    return {
        {NameRole, "name"},
        {DescriptionRole, "description"},
        {OldVersionRole, "oldVersion"},
        {NewVersionRole, "newVersion"},
        {SourceRole, "source"},
        {RepoNameRole, "repoName"},
        {AppIdRole, "appId"},
        {IconNameRole, "iconName"},
        {IconToneRole, "iconTone"},
        {DownloadSizeRole, "downloadSize"},
        {DownloadSizeTextRole, "downloadSizeText"},
        {ImportantRole, "important"},
    };
}

QStringList PackageService::aurPackageNames() const
{
    QStringList names;
    for (const auto &pkg : m_allUpdates) {
        if (pkg.source == QStringLiteral("AUR")) {
            names << pkg.name;
        }
    }
    return names;
}

QString PackageService::formatBytes(qint64 bytes)
{
    if (bytes <= 0) {
        return QStringLiteral("0 B");
    }
    const double kb = 1024.0;
    const double mb = kb * 1024.0;
    const double gb = mb * 1024.0;
    if (bytes >= gb) {
        return QStringLiteral("%1 GB").arg(bytes / gb, 0, 'f', 2);
    }
    if (bytes >= mb) {
        return QStringLiteral("%1 MB").arg(bytes / mb, 0, 'f', bytes >= 10 * mb ? 0 : 1);
    }
    if (bytes >= kb) {
        return QStringLiteral("%1 KB").arg(bytes / kb, 0, 'f', 0);
    }
    return QStringLiteral("%1 B").arg(bytes);
}

QString PackageService::lastCheckedText() const
{
    if (m_checking) {
        return QStringLiteral("Checking for updates…");
    }
    if (!m_lastChecked.isValid()) {
        return QStringLiteral("Not checked yet");
    }
    const qint64 secs = m_lastChecked.secsTo(QDateTime::currentDateTime());
    if (secs < 60) {
        return QStringLiteral("Last checked just now");
    }
    const qint64 mins = secs / 60;
    if (mins < 60) {
        return QStringLiteral("Last checked %1m ago").arg(mins);
    }
    const qint64 hours = mins / 60;
    return QStringLiteral("Last checked %1h ago").arg(hours);
}

QString PackageService::totalDownloadText() const
{
    if (m_totalDownloadBytes <= 0) {
        return QString();
    }
    return formatBytes(m_totalDownloadBytes);
}

QString PackageService::summaryText() const
{
    if (m_checking) {
        return QStringLiteral("Scanning repositories for available package updates…");
    }
    if (m_allUpdates.isEmpty()) {
        return QStringLiteral("%1 · Everything looks healthy").arg(lastCheckedText());
    }

    QStringList sources;
    bool hasCachy = false, hasArch = false, hasAur = false, hasFlatpak = false;
    for (const auto &pkg : m_allUpdates) {
        if (pkg.source == QStringLiteral("CachyOS")) hasCachy = true;
        else if (pkg.source == QStringLiteral("Arch")) hasArch = true;
        else if (pkg.source == QStringLiteral("AUR")) hasAur = true;
        else if (pkg.source == QStringLiteral("Flatpak")) hasFlatpak = true;
    }
    if (hasCachy) sources << QStringLiteral("CachyOS");
    if (hasArch) sources << QStringLiteral("Arch");
    if (hasAur) sources << QStringLiteral("AUR");
    if (hasFlatpak) sources << QStringLiteral("Flatpak");

    QString sourceList;
    if (sources.size() == 1) sourceList = sources.first();
    else if (sources.size() == 2) sourceList = sources.join(QStringLiteral(" and "));
    else if (sources.size() > 2) {
        sourceList = sources.mid(0, sources.size() - 1).join(QStringLiteral(", ")) + QStringLiteral(", and ") + sources.last();
    }

    const QString noun = (m_allUpdates.size() == 1) ? QStringLiteral("update") : QStringLiteral("updates");
    QString text = sourceList.isEmpty()
        ? QStringLiteral("%1 %2 available").arg(m_allUpdates.size()).arg(noun)
        : QStringLiteral("%1 %2 across %3").arg(m_allUpdates.size()).arg(noun, sourceList);

    if (m_totalDownloadBytes > 0) {
        text += QStringLiteral(" (~%1)").arg(formatBytes(m_totalDownloadBytes));
    }
    return text;
}

void PackageService::setSearchQuery(const QString &query)
{
    if (m_searchQuery == query) {
        return;
    }
    m_searchQuery = query;
    applyFilter();
    emit filterChanged();
    emit stateChanged();
}

void PackageService::setSourceFilter(const QString &source)
{
    if (m_sourceFilter == source) {
        return;
    }
    m_sourceFilter = source;
    applyFilter();
    emit filterChanged();
    emit stateChanged();
}

void PackageService::setIncludeAurDevel(bool include)
{
    if (m_includeAurDevel == include) {
        return;
    }
    m_includeAurDevel = include;
    emit filterChanged();
    refresh();
}

void PackageService::assignIcon(PackageUpdate &pkg) const
{
    if (isKernelPackage(pkg.name)) {
        pkg.iconName = QStringLiteral("cpu");
        pkg.iconTone = QStringLiteral("teal");
    } else if (pkg.name == QStringLiteral("systemd") || pkg.name == QStringLiteral("glibc") ||
               pkg.name.startsWith(QStringLiteral("pacman"))) {
        pkg.iconName = QStringLiteral("gear");
        pkg.iconTone = QStringLiteral("info");
    } else if (isGpuPackage(pkg.name)) {
        pkg.iconName = QStringLiteral("gpu");
        pkg.iconTone = QStringLiteral("positive");
    } else if (isBrowserPackage(pkg.name)) {
        pkg.iconName = QStringLiteral("globe");
        pkg.iconTone = QStringLiteral("warning");
    } else if (isTerminalPackage(pkg.name)) {
        pkg.iconName = QStringLiteral("terminal");
        pkg.iconTone = QStringLiteral("cyan");
    } else if (pkg.source == QStringLiteral("AUR")) {
        pkg.iconName = QStringLiteral("box");
        pkg.iconTone = QStringLiteral("accent");
    } else if (pkg.source == QStringLiteral("Flatpak")) {
        pkg.iconName = QStringLiteral("archive");
        pkg.iconTone = QStringLiteral("cyan");
    } else {
        pkg.iconName = QStringLiteral("package");
        pkg.iconTone = (pkg.source == QStringLiteral("CachyOS")) ? QStringLiteral("teal") : QStringLiteral("info");
    }
}

void PackageService::enrichWithAlpm(QVector<PackageUpdate> &updates)
{
    alpm_errno_t err = ALPM_ERR_OK;
    alpm_handle_t *handle = alpm_initialize("/", "/var/lib/pacman", &err);
    if (!handle) {
        return;
    }

    alpm_db_t *localDb = alpm_get_localdb(handle);
    QList<alpm_db_t *> syncDbs;

    // Register all local sync DBs read-only so we can resolve repo name, description & download size.
    const QDir syncDir(QStringLiteral("/var/lib/pacman/sync"));
    const QStringList dbFiles = syncDir.entryList({QStringLiteral("*.db")}, QDir::Files);
    for (const QString &dbFile : dbFiles) {
        const QString repoName = dbFile.left(dbFile.size() - 3);
        if (alpm_db_t *sdb = alpm_register_syncdb(handle, repoName.toUtf8().constData(), 0)) {
            syncDbs.append(sdb);
        }
    }

    for (PackageUpdate &pkg : updates) {
        if (pkg.source != QStringLiteral("Flatpak") && localDb) {
            if (alpm_pkg_t *localPkg = alpm_db_get_pkg(localDb, pkg.name.toUtf8().constData())) {
                if (const char *desc = alpm_pkg_get_desc(localPkg)) {
                    pkg.description = QString::fromUtf8(desc);
                }
                if (pkg.oldVersion.isEmpty()) {
                    if (const char *ver = alpm_pkg_get_version(localPkg)) {
                        pkg.oldVersion = QString::fromUtf8(ver);
                    }
                }
            }
        }

        if (pkg.source == QStringLiteral("Arch")) {
            for (alpm_db_t *sdb : syncDbs) {
                if (alpm_pkg_t *syncPkg = alpm_db_get_pkg(sdb, pkg.name.toUtf8().constData())) {
                    const char *repo = alpm_db_get_name(sdb);
                    pkg.repoName = repo ? QString::fromUtf8(repo) : QString();
                    pkg.source = mapRepoToSource(pkg.repoName);
                    pkg.downloadSize = static_cast<qint64>(alpm_pkg_get_size(syncPkg));
                    if (pkg.description.isEmpty()) {
                        if (const char *desc = alpm_pkg_get_desc(syncPkg)) {
                            pkg.description = QString::fromUtf8(desc);
                        }
                    }
                    break;
                }
            }
        }

        if (pkg.description.isEmpty()) {
            if (pkg.source == QStringLiteral("AUR")) {
                pkg.description = QStringLiteral("AUR package update");
            } else if (pkg.source == QStringLiteral("Flatpak")) {
                pkg.description = QStringLiteral("Flatpak application update");
            } else {
                pkg.description = QStringLiteral("System package update");
            }
        }

        const bool highlighted = m_config && m_config->isHighlightedPackage(pkg.name);
        pkg.important = highlighted || isKernelPackage(pkg.name) || isGpuPackage(pkg.name);
        assignIcon(pkg);
    }

    alpm_release(handle);
}

void PackageService::refresh()
{
    if (m_checking) {
        return;
    }

    m_checking = true;
    m_hasError = false;
    m_errorMessage.clear();
    m_errors.clear();
    m_pendingBatch.clear();
    m_inFlightChecks = 0;

    emit stateChanged();
    emit lastCheckedChanged();

    startOfficialCheck();
    startAurCheck();
    startFlatpakCheck();

    if (m_inFlightChecks == 0) {
        finishRefresh();
    }
}

void PackageService::startOfficialCheck()
{
    const QString checkupdates = QStandardPaths::findExecutable(QStringLiteral("checkupdates"));
    if (checkupdates.isEmpty()) {
        m_errors << QStringLiteral("checkupdates is not installed (install pacman-contrib).");
        return;
    }

    ++m_inFlightChecks;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        const QString stdoutText = QString::fromUtf8(proc->readAllStandardOutput());
        const QString stderrText = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();

        if (status == QProcess::NormalExit && exitCode == 0) {
            static const QRegularExpression lineRe(QStringLiteral("^(\\S+)\\s+(\\S+)\\s+->\\s+(\\S+)$"));
            const QStringList lines = stdoutText.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const auto m = lineRe.match(line.trimmed());
                if (!m.hasMatch()) continue;
                PackageUpdate pkg;
                pkg.name = m.captured(1);
                pkg.oldVersion = m.captured(2);
                pkg.newVersion = m.captured(3);
                pkg.source = QStringLiteral("Arch");
                m_pendingBatch.append(pkg);
            }
        } else if (exitCode != 2) {
            // Exit code 2 means no updates available in checkupdates.
            m_errors << (stderrText.isEmpty()
                ? QStringLiteral("Could not check official repositories.")
                : stderrText.section(QLatin1Char('\n'), 0, 0));
        }

        if (--m_inFlightChecks == 0) {
            finishRefresh();
        }
    });

    HostEnv::applyToProcess(*proc);
    proc->start(checkupdates, {});
}

void PackageService::startAurCheck()
{
    if (m_config && m_config->noAur()) {
        return;
    }
    const QString helper = m_config ? m_config->aurHelper() : QStringLiteral("paru");
    if (helper.isEmpty() || QStandardPaths::findExecutable(helper).isEmpty()) {
        return;
    }

    ++m_inFlightChecks;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        const QString stdoutText = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        if (status == QProcess::NormalExit && exitCode == 0) {
            static const QRegularExpression lineRe(QStringLiteral("^(\\S+)\\s+(\\S+)\\s+->\\s+(\\S+)"));
            const QStringList lines = stdoutText.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const auto m = lineRe.match(line.trimmed());
                if (!m.hasMatch()) continue;
                PackageUpdate pkg;
                pkg.name = m.captured(1);
                pkg.oldVersion = m.captured(2);
                pkg.newVersion = m.captured(3);
                pkg.source = QStringLiteral("AUR");
                pkg.repoName = QStringLiteral("aur");
                m_pendingBatch.append(pkg);
            }
        }

        if (--m_inFlightChecks == 0) {
            finishRefresh();
        }
    });

    QStringList args = {QStringLiteral("-Qua")};
    if (m_includeAurDevel) {
        args << QStringLiteral("--devel");
    }
    HostEnv::applyToProcess(*proc);
    proc->start(helper, args);
}

void PackageService::startFlatpakCheck()
{
    if (m_config && m_config->noFlatpak()) {
        return;
    }
    const QString flatpak = QStandardPaths::findExecutable(QStringLiteral("flatpak"));
    if (flatpak.isEmpty()) {
        return;
    }

    ++m_inFlightChecks;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        const QString stdoutText = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        if (status == QProcess::NormalExit && exitCode == 0) {
            const QStringList lines = stdoutText.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const QStringList cols = line.split(QLatin1Char('\t'));
                if (cols.isEmpty() || cols.first().trimmed().isEmpty()) continue;
                PackageUpdate pkg;
                pkg.appId = cols.at(0).trimmed();
                pkg.name = cols.size() > 1 && !cols.at(1).trimmed().isEmpty()
                    ? cols.at(1).trimmed()
                    : pkg.appId;
                pkg.newVersion = cols.size() > 2 ? cols.at(2).trimmed() : QString();
                pkg.repoName = cols.size() > 3 ? cols.at(3).trimmed() : QStringLiteral("flathub");
                pkg.source = QStringLiteral("Flatpak");
                pkg.description = QStringLiteral("Flatpak application (%1)").arg(pkg.appId);
                m_pendingBatch.append(pkg);
            }
        }

        if (--m_inFlightChecks == 0) {
            finishRefresh();
        }
    });

    HostEnv::applyToProcess(*proc);
    proc->start(flatpak, {QStringLiteral("remote-ls"), QStringLiteral("--updates"),
                          QStringLiteral("--columns=application,name,version,branch")});
}

void PackageService::finishRefresh()
{
    enrichWithAlpm(m_pendingBatch);

    std::sort(m_pendingBatch.begin(), m_pendingBatch.end(), [](const PackageUpdate &a, const PackageUpdate &b) {
        if (a.important != b.important) return a.important > b.important;
        if (a.source != b.source) {
            const auto rank = [](const QString &s) {
                if (s == QStringLiteral("CachyOS")) return 0;
                if (s == QStringLiteral("Arch")) return 1;
                if (s == QStringLiteral("AUR")) return 2;
                return 3;
            };
            if (rank(a.source) != rank(b.source)) return rank(a.source) < rank(b.source);
        }
        return a.name.toLower() < b.name.toLower();
    });

    m_allUpdates = std::move(m_pendingBatch);
    m_importantCount = 0;
    m_totalDownloadBytes = 0;
    for (const auto &pkg : m_allUpdates) {
        if (pkg.important) ++m_importantCount;
        m_totalDownloadBytes += pkg.downloadSize;
    }

    m_checking = false;
    m_lastChecked = QDateTime::currentDateTime();
    if (!m_errors.isEmpty() && m_allUpdates.isEmpty()) {
        m_hasError = true;
        m_errorMessage = m_errors.join(QStringLiteral(" "));
    }

    applyFilter();
    emit stateChanged();
    emit lastCheckedChanged();
}

void PackageService::applyFilter()
{
    const QString needle = m_searchQuery.trimmed().toLower();
    QVector<PackageUpdate> out;
    out.reserve(m_allUpdates.size());

    for (const auto &pkg : m_allUpdates) {
        if (m_sourceFilter == QStringLiteral("Important")) {
            if (!pkg.important) continue;
        } else if (m_sourceFilter != QStringLiteral("All")) {
            if (pkg.source != m_sourceFilter) continue;
        }

        if (!needle.isEmpty()) {
            const bool match = pkg.name.toLower().contains(needle) ||
                               pkg.description.toLower().contains(needle) ||
                               pkg.source.toLower().contains(needle);
            if (!match) continue;
        }
        out.append(pkg);
    }

    beginResetModel();
    m_filtered = std::move(out);
    endResetModel();
}

QVariantMap PackageService::toCardMap(const PackageUpdate &pkg) const
{
    return {
        {QStringLiteral("name"), pkg.name},
        {QStringLiteral("description"), pkg.description},
        {QStringLiteral("oldVersion"), pkg.oldVersion},
        {QStringLiteral("newVersion"), pkg.newVersion},
        {QStringLiteral("source"), pkg.source},
        {QStringLiteral("repoName"), pkg.repoName},
        {QStringLiteral("appId"), pkg.appId},
        {QStringLiteral("iconName"), pkg.iconName},
        {QStringLiteral("iconTone"), pkg.iconTone},
        {QStringLiteral("important"), pkg.important},
    };
}

QVariantList PackageService::topImportantCards() const
{
    QVariantList result;
    const QString needle = m_searchQuery.trimmed().toLower();
    for (const auto &pkg : m_allUpdates) {
        if (!pkg.important) continue;
        if (!needle.isEmpty() && !pkg.name.toLower().contains(needle) &&
            !pkg.description.toLower().contains(needle)) {
            continue;
        }
        result.append(toCardMap(pkg));
        if (result.size() >= 3) break;
    }
    return result;
}

QVariantList PackageService::topPendingCards() const
{
    QVariantList result;
    const QString needle = m_searchQuery.trimmed().toLower();
    // Prefer non-important packages here so Overview doesn't repeat the Important row.
    for (const auto &pkg : m_allUpdates) {
        if (pkg.important) continue;
        if (!needle.isEmpty() && !pkg.name.toLower().contains(needle) &&
            !pkg.description.toLower().contains(needle)) {
            continue;
        }
        result.append(toCardMap(pkg));
        if (result.size() >= 3) break;
    }
    if (result.isEmpty()) {
        for (const auto &pkg : m_allUpdates) {
            if (!needle.isEmpty() && !pkg.name.toLower().contains(needle) &&
                !pkg.description.toLower().contains(needle)) {
                continue;
            }
            result.append(toCardMap(pkg));
            if (result.size() >= 3) break;
        }
    }
    return result;
}
