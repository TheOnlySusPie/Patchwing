// SPDX-License-Identifier: GPL-3.0-or-later
#include "PackageDetailService.h"

#include "HostEnv.h"
#include "PackageService.h"

#include <QDateTime>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>
#include <QUrlQuery>

#include <alpm.h>
#include <alpm_list.h>

PackageDetailService::PackageDetailService(QObject *parent)
    : QObject(parent)
{
}

PackageDetailService::~PackageDetailService()
{
    cancelPending();
}

void PackageDetailService::cancelPending()
{
    if (m_aurReply) {
        m_aurReply->abort();
        m_aurReply->deleteLater();
        m_aurReply = nullptr;
    }
    if (m_notesReply) {
        m_notesReply->abort();
        m_notesReply->deleteLater();
        m_notesReply = nullptr;
    }
    if (m_flatpakProc) {
        m_flatpakProc->disconnect(this);
        if (m_flatpakProc->state() != QProcess::NotRunning) {
            m_flatpakProc->terminate();
            if (!m_flatpakProc->waitForFinished(250)) {
                m_flatpakProc->kill();
                m_flatpakProc->waitForFinished(250);
            }
        }
        m_flatpakProc->deleteLater();
        m_flatpakProc = nullptr;
    }
}

void PackageDetailService::close()
{
    ++m_requestId;
    cancelPending();
    if (!m_open) {
        return;
    }
    m_open = false;
    m_loading = false;
    m_loadingNotes = false;
    emit stateChanged();
}

void PackageDetailService::openPackage(const QString &name,
                                       const QString &source,
                                       const QString &repoName,
                                       const QString &oldVersion,
                                       const QString &newVersion,
                                       const QString &description,
                                       const QString &appId,
                                       bool important,
                                       const QString &iconName,
                                       const QString &iconTone)
{
    ++m_requestId;
    cancelPending();

    m_open = true;
    m_loading = false;
    m_loadingNotes = false;

    m_name = name;
    m_source = source;
    m_repoName = repoName;
    m_appId = appId;
    m_oldVersion = oldVersion;
    m_newVersion = newVersion;
    m_description = description;
    m_important = important;
    m_iconName = iconName.isEmpty() ? QStringLiteral("package") : iconName;
    m_iconTone = iconTone.isEmpty() ? QStringLiteral("info") : iconTone;

    m_upstreamUrl.clear();
    m_packagePageUrl.clear();
    m_licensesText.clear();
    m_packager.clear();
    m_buildDateText.clear();
    m_downloadSizeText.clear();
    m_installedSizeText.clear();
    m_sizeDeltaText.clear();
    m_depends.clear();
    m_optDependsCount = 0;
    m_aurVotes = 0;
    m_aurOutOfDate = false;

    m_releaseMatchedVersion = false;
    m_releaseTitle.clear();
    m_releaseTag.clear();
    m_releaseDateText.clear();
    m_releaseUrl.clear();
    m_releaseNotes.clear();
    m_releaseNoteStatus.clear();

    if (m_source == QStringLiteral("AUR")) {
        m_packagePageUrl = QStringLiteral("https://aur.archlinux.org/packages/%1").arg(m_name);
        loadFromAlpm();
        loadFromAurRpc();
    } else if (m_source == QStringLiteral("Flatpak")) {
        loadFromFlatpak();
    } else {
        loadFromAlpm();
        if (m_source == QStringLiteral("Arch") && !m_repoName.isEmpty()) {
            m_packagePageUrl = QStringLiteral("https://archlinux.org/packages/%1/x86_64/%2/").arg(m_repoName, m_name);
        } else if (m_source == QStringLiteral("CachyOS")) {
            m_packagePageUrl = QStringLiteral("https://github.com/CachyOS/CachyOS-PKGBUILDS");
        }
        if (!m_upstreamUrl.isEmpty()) {
            fetchReleaseNotes(m_upstreamUrl);
        } else {
            fetchArchPackagingCommits();
        }
    }

    emit stateChanged();
}

void PackageDetailService::loadFromAlpm()
{
    alpm_errno_t err = ALPM_ERR_OK;
    alpm_handle_t *handle = alpm_initialize("/", "/var/lib/pacman", &err);
    if (!handle) {
        return;
    }

    alpm_db_t *localDb = alpm_get_localdb(handle);
    alpm_pkg_t *localPkg = localDb ? alpm_db_get_pkg(localDb, m_name.toUtf8().constData()) : nullptr;

    alpm_pkg_t *syncPkg = nullptr;
    const QDir syncDir(QStringLiteral("/var/lib/pacman/sync"));
    const QStringList dbFiles = syncDir.entryList({QStringLiteral("*.db")}, QDir::Files);
    for (const QString &dbFile : dbFiles) {
        const QString repo = dbFile.left(dbFile.size() - 3);
        if (alpm_db_t *sdb = alpm_register_syncdb(handle, repo.toUtf8().constData(), 0)) {
            if (alpm_pkg_t *cand = alpm_db_get_pkg(sdb, m_name.toUtf8().constData())) {
                syncPkg = cand;
                if (m_repoName.isEmpty()) {
                    m_repoName = repo;
                }
                break;
            }
        }
    }

    alpm_pkg_t *pkg = syncPkg ? syncPkg : localPkg;
    if (pkg) {
        if (const char *desc = alpm_pkg_get_desc(pkg)) {
            m_description = QString::fromUtf8(desc);
        }
        if (const char *url = alpm_pkg_get_url(pkg)) {
            m_upstreamUrl = QString::fromUtf8(url);
        }
        if (const char *packager = alpm_pkg_get_packager(pkg)) {
            QString pk = QString::fromUtf8(packager);
            // Strip email inside angle brackets for cleaner UI copy.
            pk.remove(QRegularExpression(QStringLiteral("\\s*<[^>]*>")));
            m_packager = pk.trimmed();
        }
        const alpm_time_t bdate = alpm_pkg_get_builddate(pkg);
        if (bdate > 0) {
            m_buildDateText = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(bdate)).date().toString(QStringLiteral("MMM d, yyyy"));
        }

        QStringList licenses;
        for (alpm_list_t *it = alpm_pkg_get_licenses(pkg); it; it = alpm_list_next(it)) {
            licenses << QString::fromUtf8(static_cast<const char *>(it->data));
        }
        m_licensesText = licenses.join(QStringLiteral(", "));

        QStringList deps;
        for (alpm_list_t *it = alpm_pkg_get_depends(pkg); it; it = alpm_list_next(it)) {
            const auto *dep = static_cast<const alpm_depend_t *>(it->data);
            if (dep && dep->name) {
                deps << QString::fromUtf8(dep->name);
            }
        }
        m_depends = deps;

        int optCount = 0;
        for (alpm_list_t *it = alpm_pkg_get_optdepends(pkg); it; it = alpm_list_next(it)) {
            ++optCount;
        }
        m_optDependsCount = optCount;

        if (syncPkg) {
            const qint64 dl = static_cast<qint64>(alpm_pkg_get_size(syncPkg));
            if (dl > 0) {
                m_downloadSizeText = PackageService::formatBytes(dl);
            }
            const qint64 newIsize = static_cast<qint64>(alpm_pkg_get_isize(syncPkg));
            if (newIsize > 0) {
                m_installedSizeText = PackageService::formatBytes(newIsize);
            }
            if (localPkg) {
                const qint64 oldIsize = static_cast<qint64>(alpm_pkg_get_isize(localPkg));
                const qint64 delta = newIsize - oldIsize;
                if (qAbs(delta) < 1024) {
                    m_sizeDeltaText = QStringLiteral("No change");
                } else if (delta > 0) {
                    m_sizeDeltaText = QStringLiteral("+%1").arg(PackageService::formatBytes(delta));
                } else {
                    m_sizeDeltaText = QStringLiteral("−%1").arg(PackageService::formatBytes(-delta));
                }
            }
        } else if (localPkg) {
            const qint64 isize = static_cast<qint64>(alpm_pkg_get_isize(localPkg));
            if (isize > 0) {
                m_installedSizeText = PackageService::formatBytes(isize);
            }
        }
    }

    alpm_release(handle);
}

void PackageDetailService::loadFromAurRpc()
{
    m_loading = true;
    const int reqId = m_requestId;

    QUrl url(QStringLiteral("https://aur.archlinux.org/rpc/v5/info"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("arg[]"), m_name);
    url.setQuery(q);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Patchwing/0.1.1"));
    req.setTransferTimeout(6000);

    m_aurReply = m_nam.get(req);
    connect(m_aurReply, &QNetworkReply::finished, this, [this, reqId]() {
        if (reqId != m_requestId || !m_aurReply) {
            return;
        }
        QNetworkReply *reply = m_aurReply;
        m_aurReply = nullptr;
        m_loading = false;

        if (reply->error() == QNetworkReply::NoError) {
            const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            const QJsonArray results = doc.object().value(QStringLiteral("results")).toArray();
            if (!results.isEmpty()) {
                const QJsonObject obj = results.first().toObject();
                const QString desc = obj.value(QStringLiteral("Description")).toString().trimmed();
                if (!desc.isEmpty()) m_description = desc;
                const QString u = obj.value(QStringLiteral("URL")).toString().trimmed();
                if (!u.isEmpty()) m_upstreamUrl = u;
                const QString maint = obj.value(QStringLiteral("Maintainer")).toString().trimmed();
                if (!maint.isEmpty()) m_packager = maint + QStringLiteral(" (AUR)");
                const qint64 lastMod = obj.value(QStringLiteral("LastModified")).toInteger();
                if (lastMod > 0) {
                    m_buildDateText = QDateTime::fromSecsSinceEpoch(lastMod).date().toString(QStringLiteral("MMM d, yyyy"));
                }
                m_aurVotes = obj.value(QStringLiteral("NumVotes")).toInt();
                m_aurOutOfDate = !obj.value(QStringLiteral("OutOfDate")).isNull();

                const QJsonArray licArr = obj.value(QStringLiteral("License")).toArray();
                QStringList lics;
                for (const auto &v : licArr) lics << v.toString();
                if (!lics.isEmpty()) m_licensesText = lics.join(QStringLiteral(", "));

                const QJsonArray depArr = obj.value(QStringLiteral("Depends")).toArray();
                if (!depArr.isEmpty()) {
                    QStringList deps;
                    for (const auto &v : depArr) deps << v.toString();
                    m_depends = deps;
                }
            }
        }
        reply->deleteLater();

        if (!m_upstreamUrl.isEmpty()) {
            fetchReleaseNotes(m_upstreamUrl);
        } else {
            m_releaseNoteStatus = QStringLiteral("No upstream link found for automatic release notes.");
        }
        emit stateChanged();
    });
}

void PackageDetailService::loadFromFlatpak()
{
    const QString flatpak = QStandardPaths::findExecutable(QStringLiteral("flatpak"));
    if (flatpak.isEmpty() || m_appId.isEmpty()) {
        m_releaseNoteStatus = QStringLiteral("Release notes aren't available for this Flatpak package.");
        return;
    }

    m_loading = true;
    const int reqId = m_requestId;

    auto *proc = new QProcess(this);
    m_flatpakProc = proc;
    HostEnv::applyToProcess(*proc);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, reqId](int exitCode, QProcess::ExitStatus status) {
        if (reqId != m_requestId) {
            proc->deleteLater();
            return;
        }
        m_flatpakProc = nullptr;
        m_loading = false;
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        proc->deleteLater();

        if (status == QProcess::NormalExit && exitCode == 0) {
            const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const int colon = line.indexOf(QLatin1Char(':'));
                if (colon <= 0) continue;
                const QString key = line.left(colon).trimmed().toLower();
                const QString val = line.mid(colon + 1).trimmed();
                if (key == QStringLiteral("license") && !val.isEmpty()) {
                    m_licensesText = val;
                } else if (key == QStringLiteral("installed") && !val.isEmpty()) {
                    m_installedSizeText = val;
                } else if (key == QStringLiteral("origin") && !val.isEmpty()) {
                    m_repoName = val;
                } else if (key == QStringLiteral("date") && !val.isEmpty()) {
                    m_buildDateText = val.left(10);
                } else if (key == QStringLiteral("subject") && !val.isEmpty() && m_description.startsWith(QStringLiteral("Flatpak application"))) {
                    m_description = val;
                }
            }
        }
        m_releaseNoteStatus = QStringLiteral("Automatic release notes aren't available for Flatpak apps yet.");
        emit stateChanged();
    });

    proc->start(flatpak, {QStringLiteral("info"), m_appId});
}

QString PackageDetailService::parseGitHubRepo(const QString &url)
{
    static const QRegularExpression re(QStringLiteral("^https?://(?:www\\.)?github\\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)"));
    const auto m = re.match(url.trimmed());
    if (!m.hasMatch()) {
        return QString();
    }
    const QString owner = m.captured(1);
    QString repo = m.captured(2);
    if (repo.endsWith(QStringLiteral(".git"))) {
        repo.chop(4);
    }
    // Skip organization/meta URLs that aren't project repos
    if (owner.isEmpty() || repo.isEmpty()) {
        return QString();
    }
    return owner + QLatin1Char('/') + repo;
}

QString PackageDetailService::extractUpstreamVersion(const QString &pkgver)
{
    QString v = pkgver.trimmed();
    // Strip epoch "1:"
    const int colon = v.indexOf(QLatin1Char(':'));
    if (colon >= 0) {
        v = v.mid(colon + 1);
    }
    // Strip pkgrel "-1" / "-1.1"
    const int dash = v.lastIndexOf(QLatin1Char('-'));
    if (dash > 0) {
        v = v.left(dash);
    }
    return v.trimmed();
}

QString PackageDetailService::formatMarkdownNotes(const QString &md)
{
    QString out = md;
    out.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    out.replace(QRegularExpression(QStringLiteral("\\n{3,}")), QStringLiteral("\n\n"));
    out = out.trimmed();
    if (out.size() > 4000) {
        out = out.left(3997).trimmed() + QStringLiteral("…");
    }
    return out;
}

bool PackageDetailService::parseGitLabRepo(const QString &url, QString &hostOut, QString &projectPathOut)
{
    const QUrl u(url.trimmed());
    if (!u.isValid() || (u.scheme() != QStringLiteral("http") && u.scheme() != QStringLiteral("https"))) {
        return false;
    }
    const QString host = u.host().toLower();
    if (host.isEmpty() || host.contains(QStringLiteral("github.com"))) {
        return false;
    }
    QString path = u.path();
    while (path.startsWith(QLatin1Char('/'))) path = path.mid(1);
    while (path.endsWith(QLatin1Char('/'))) path.chop(1);
    if (path.endsWith(QStringLiteral(".git"))) path.chop(4);
    const int treeIdx = path.indexOf(QStringLiteral("/-/"));
    if (treeIdx > 0) path = path.left(treeIdx);

    const QStringList segments = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    if (segments.size() < 2) {
        return false;
    }
    const bool looksLikeGitLab = host.contains(QStringLiteral("gitlab")) ||
                                 host.startsWith(QStringLiteral("git.")) ||
                                 host == QStringLiteral("invent.kde.org") ||
                                 host == QStringLiteral("salsa.debian.org") ||
                                 host == QStringLiteral("code.videolan.org");
    if (!looksLikeGitLab) {
        return false;
    }
    hostOut = host;
    projectPathOut = segments.join(QLatin1Char('/'));
    return true;
}

void PackageDetailService::fetchReleaseNotes(const QString &upstreamUrl)
{
    const QString ghSlug = parseGitHubRepo(upstreamUrl);
    if (!ghSlug.isEmpty()) {
        fetchGitHubReleaseNotes(ghSlug);
        return;
    }

    QString glHost;
    QString glPath;
    if (parseGitLabRepo(upstreamUrl, glHost, glPath)) {
        fetchGitLabReleaseNotes(glHost, glPath);
        return;
    }

    if (m_source == QStringLiteral("Arch") || m_source == QStringLiteral("CachyOS")) {
        fetchArchPackagingCommits();
    } else {
        m_releaseNoteStatus = QStringLiteral("Automatic release notes are supported for GitHub and GitLab projects. Use the upstream link below for this package's changelog.");
    }
}

void PackageDetailService::fetchGitHubReleaseNotes(const QString &slug)
{
    m_loadingNotes = true;
    m_releaseNoteStatus = QStringLiteral("Checking GitHub releases…");
    const int reqId = m_requestId;

    const QUrl apiUrl(QStringLiteral("https://api.github.com/repos/%1/releases?per_page=8").arg(slug));
    QNetworkRequest req(apiUrl);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Patchwing/0.1.1"));
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setTransferTimeout(6000);

    m_notesReply = m_nam.get(req);
    connect(m_notesReply, &QNetworkReply::finished, this, [this, reqId]() {
        if (reqId != m_requestId || !m_notesReply) {
            return;
        }
        QNetworkReply *reply = m_notesReply;
        m_notesReply = nullptr;
        m_loadingNotes = false;

        if (reply->error() != QNetworkReply::NoError) {
            reply->deleteLater();
            if (m_source == QStringLiteral("Arch") || m_source == QStringLiteral("CachyOS")) {
                fetchArchPackagingCommits();
            } else {
                m_releaseNoteStatus = QStringLiteral("Couldn't fetch GitHub release notes right now. Open upstream to view the changelog.");
            }
            emit stateChanged();
            return;
        }

        const QJsonArray releases = QJsonDocument::fromJson(reply->readAll()).array();
        reply->deleteLater();

        const QString targetVer = extractUpstreamVersion(m_newVersion);
        QJsonObject matched;
        QJsonObject fallback;

        for (const auto &val : releases) {
            const QJsonObject rel = val.toObject();
            if (rel.value(QStringLiteral("draft")).toBool()) continue;
            if (fallback.isEmpty()) {
                fallback = rel;
            }
            const QString tag = rel.value(QStringLiteral("tag_name")).toString();
            QString normTag = tag;
            if (normTag.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
                normTag = normTag.mid(1);
            }
            if (!targetVer.isEmpty() && (normTag == targetVer || tag == targetVer || normTag.contains(targetVer))) {
                matched = rel;
                m_releaseMatchedVersion = true;
                break;
            }
        }

        const QJsonObject chosen = matched.isEmpty() ? fallback : matched;
        if (chosen.isEmpty()) {
            if (m_source == QStringLiteral("Arch") || m_source == QStringLiteral("CachyOS")) {
                fetchArchPackagingCommits();
                return;
            }
            m_releaseNoteStatus = QStringLiteral("No GitHub releases were published for this repository.");
        } else {
            m_releaseTag = chosen.value(QStringLiteral("tag_name")).toString();
            m_releaseTitle = chosen.value(QStringLiteral("name")).toString().trimmed();
            if (m_releaseTitle.isEmpty()) m_releaseTitle = m_releaseTag;
            m_releaseUrl = chosen.value(QStringLiteral("html_url")).toString();
            const QString published = chosen.value(QStringLiteral("published_at")).toString();
            if (!published.isEmpty()) {
                const QDateTime dt = QDateTime::fromString(published, Qt::ISODate);
                if (dt.isValid()) {
                    m_releaseDateText = dt.date().toString(QStringLiteral("MMM d, yyyy"));
                }
            }
            m_releaseNotes = formatMarkdownNotes(chosen.value(QStringLiteral("body")).toString());
            if (m_releaseNotes.isEmpty()) {
                m_releaseNoteStatus = QStringLiteral("This GitHub release doesn't include written release notes.");
            } else {
                m_releaseNoteStatus = m_releaseMatchedVersion
                    ? QStringLiteral("Matched GitHub release notes for %1").arg(m_releaseTag)
                    : QStringLiteral("Latest GitHub release (%1)").arg(m_releaseTag);
            }
        }

        emit stateChanged();
    });
}

void PackageDetailService::fetchGitLabReleaseNotes(const QString &host, const QString &projectPath)
{
    m_loadingNotes = true;
    m_releaseNoteStatus = QStringLiteral("Checking GitLab releases on %1…").arg(host);
    const int reqId = m_requestId;

    const QString encodedPath = QString::fromLatin1(QUrl::toPercentEncoding(projectPath));
    const QUrl apiUrl(QStringLiteral("https://%1/api/v4/projects/%2/releases?per_page=8").arg(host, encodedPath));
    QNetworkRequest req(apiUrl);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Patchwing/0.1.1"));
    req.setTransferTimeout(6000);

    m_notesReply = m_nam.get(req);
    connect(m_notesReply, &QNetworkReply::finished, this, [this, reqId, host]() {
        if (reqId != m_requestId || !m_notesReply) {
            return;
        }
        QNetworkReply *reply = m_notesReply;
        m_notesReply = nullptr;
        m_loadingNotes = false;

        if (reply->error() != QNetworkReply::NoError) {
            reply->deleteLater();
            if (m_source == QStringLiteral("Arch") || m_source == QStringLiteral("CachyOS")) {
                fetchArchPackagingCommits();
            } else {
                m_releaseNoteStatus = QStringLiteral("No GitLab release notes found on %1. Open upstream for the full changelog.").arg(host);
            }
            emit stateChanged();
            return;
        }

        const QJsonArray releases = QJsonDocument::fromJson(reply->readAll()).array();
        reply->deleteLater();

        const QString targetVer = extractUpstreamVersion(m_newVersion);
        QJsonObject matched;
        QJsonObject fallback;
        for (const auto &val : releases) {
            const QJsonObject rel = val.toObject();
            if (fallback.isEmpty()) fallback = rel;
            const QString tag = rel.value(QStringLiteral("tag_name")).toString();
            QString normTag = tag;
            if (normTag.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) normTag = normTag.mid(1);
            if (!targetVer.isEmpty() && (normTag == targetVer || tag == targetVer || normTag.contains(targetVer))) {
                matched = rel;
                m_releaseMatchedVersion = true;
                break;
            }
        }

        const QJsonObject chosen = matched.isEmpty() ? fallback : matched;
        if (chosen.isEmpty()) {
            if (m_source == QStringLiteral("Arch") || m_source == QStringLiteral("CachyOS")) {
                fetchArchPackagingCommits();
                return;
            }
            m_releaseNoteStatus = QStringLiteral("No GitLab releases published on %1.").arg(host);
        } else {
            m_releaseTag = chosen.value(QStringLiteral("tag_name")).toString();
            m_releaseTitle = chosen.value(QStringLiteral("name")).toString().trimmed();
            if (m_releaseTitle.isEmpty()) m_releaseTitle = m_releaseTag;
            m_releaseUrl = chosen.value(QStringLiteral("_links")).toObject().value(QStringLiteral("self")).toString();
            const QString published = chosen.value(QStringLiteral("released_at")).toString();
            if (!published.isEmpty()) {
                const QDateTime dt = QDateTime::fromString(published, Qt::ISODate);
                if (dt.isValid()) {
                    m_releaseDateText = dt.date().toString(QStringLiteral("MMM d, yyyy"));
                }
            }
            m_releaseNotes = formatMarkdownNotes(chosen.value(QStringLiteral("description")).toString());
            if (m_releaseNotes.isEmpty()) {
                m_releaseNoteStatus = QStringLiteral("This GitLab release doesn't include written release notes.");
            } else {
                m_releaseNoteStatus = m_releaseMatchedVersion
                    ? QStringLiteral("Matched GitLab release notes for %1").arg(m_releaseTag)
                    : QStringLiteral("Latest GitLab release (%1)").arg(m_releaseTag);
            }
        }

        emit stateChanged();
    });
}

void PackageDetailService::fetchArchPackagingCommits()
{
    m_loadingNotes = true;
    m_releaseNoteStatus = QStringLiteral("Checking Arch packaging history…");
    const int reqId = m_requestId;

    const QString project = QStringLiteral("archlinux/packaging/packages/%1").arg(m_name);
    const QString encoded = QString::fromLatin1(QUrl::toPercentEncoding(project));
    const QUrl apiUrl(QStringLiteral("https://gitlab.archlinux.org/api/v4/projects/%1/repository/commits?per_page=6").arg(encoded));
    QNetworkRequest req(apiUrl);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Patchwing/0.1.1"));
    req.setTransferTimeout(6000);

    m_notesReply = m_nam.get(req);
    connect(m_notesReply, &QNetworkReply::finished, this, [this, reqId]() {
        if (reqId != m_requestId || !m_notesReply) {
            return;
        }
        QNetworkReply *reply = m_notesReply;
        m_notesReply = nullptr;
        m_loadingNotes = false;

        if (reply->error() != QNetworkReply::NoError) {
            reply->deleteLater();
            m_releaseNoteStatus = QStringLiteral("No automatic changelog found for this package. Use the upstream link below to check release notes.");
            emit stateChanged();
            return;
        }

        const QJsonArray commits = QJsonDocument::fromJson(reply->readAll()).array();
        reply->deleteLater();

        QStringList bullets;
        for (const auto &val : commits) {
            const QJsonObject c = val.toObject();
            const QString title = c.value(QStringLiteral("title")).toString().trimmed();
            const QString date = c.value(QStringLiteral("committed_date")).toString().left(10);
            if (title.isEmpty()) continue;
            bullets << (date.isEmpty()
                ? QStringLiteral("- %1").arg(title)
                : QStringLiteral("- **%1** — %2").arg(date, title));
        }

        if (bullets.isEmpty()) {
            m_releaseNoteStatus = QStringLiteral("No automatic changelog found for this package. Use the upstream link below to check release notes.");
        } else {
            m_releaseUrl = QStringLiteral("https://gitlab.archlinux.org/archlinux/packaging/packages/%1/-/commits/main").arg(m_name);
            m_releaseNotes = bullets.join(QLatin1Char('\n'));
            m_releaseNoteStatus = QStringLiteral("Recent Arch packaging updates (upstream changelog isn't on GitHub/GitLab releases):");
        }
        emit stateChanged();
    });
}
