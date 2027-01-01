// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

class QNetworkReply;
class QProcess;

class PackageDetailService : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool open READ open NOTIFY stateChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool loadingNotes READ loadingNotes NOTIFY stateChanged)

    Q_PROPERTY(QString name READ name NOTIFY stateChanged)
    Q_PROPERTY(QString source READ source NOTIFY stateChanged)
    Q_PROPERTY(QString repoName READ repoName NOTIFY stateChanged)
    Q_PROPERTY(QString appId READ appId NOTIFY stateChanged)
    Q_PROPERTY(QString oldVersion READ oldVersion NOTIFY stateChanged)
    Q_PROPERTY(QString newVersion READ newVersion NOTIFY stateChanged)
    Q_PROPERTY(QString iconName READ iconName NOTIFY stateChanged)
    Q_PROPERTY(QString iconTone READ iconTone NOTIFY stateChanged)
    Q_PROPERTY(bool important READ important NOTIFY stateChanged)

    Q_PROPERTY(QString description READ description NOTIFY stateChanged)
    Q_PROPERTY(QString upstreamUrl READ upstreamUrl NOTIFY stateChanged)
    Q_PROPERTY(QString packagePageUrl READ packagePageUrl NOTIFY stateChanged)
    Q_PROPERTY(QString licensesText READ licensesText NOTIFY stateChanged)
    Q_PROPERTY(QString packager READ packager NOTIFY stateChanged)
    Q_PROPERTY(QString buildDateText READ buildDateText NOTIFY stateChanged)
    Q_PROPERTY(QString downloadSizeText READ downloadSizeText NOTIFY stateChanged)
    Q_PROPERTY(QString installedSizeText READ installedSizeText NOTIFY stateChanged)
    Q_PROPERTY(QString sizeDeltaText READ sizeDeltaText NOTIFY stateChanged)
    Q_PROPERTY(QStringList depends READ depends NOTIFY stateChanged)
    Q_PROPERTY(int optDependsCount READ optDependsCount NOTIFY stateChanged)

    // AUR-specific extras
    Q_PROPERTY(int aurVotes READ aurVotes NOTIFY stateChanged)
    Q_PROPERTY(bool aurOutOfDate READ aurOutOfDate NOTIFY stateChanged)

    // Release notes (fetched live from GitHub Releases when upstream is on GitHub)
    Q_PROPERTY(bool hasReleaseNotes READ hasReleaseNotes NOTIFY stateChanged)
    Q_PROPERTY(bool releaseMatchedVersion READ releaseMatchedVersion NOTIFY stateChanged)
    Q_PROPERTY(QString releaseTitle READ releaseTitle NOTIFY stateChanged)
    Q_PROPERTY(QString releaseTag READ releaseTag NOTIFY stateChanged)
    Q_PROPERTY(QString releaseDateText READ releaseDateText NOTIFY stateChanged)
    Q_PROPERTY(QString releaseUrl READ releaseUrl NOTIFY stateChanged)
    Q_PROPERTY(QString releaseNotes READ releaseNotes NOTIFY stateChanged)
    Q_PROPERTY(QString releaseNoteStatus READ releaseNoteStatus NOTIFY stateChanged)

public:
    explicit PackageDetailService(QObject *parent = nullptr);
    ~PackageDetailService() override;

    bool open() const { return m_open; }
    bool loading() const { return m_loading; }
    bool loadingNotes() const { return m_loadingNotes; }

    QString name() const { return m_name; }
    QString source() const { return m_source; }
    QString repoName() const { return m_repoName; }
    QString appId() const { return m_appId; }
    QString oldVersion() const { return m_oldVersion; }
    QString newVersion() const { return m_newVersion; }
    QString iconName() const { return m_iconName; }
    QString iconTone() const { return m_iconTone; }
    bool important() const { return m_important; }

    QString description() const { return m_description; }
    QString upstreamUrl() const { return m_upstreamUrl; }
    QString packagePageUrl() const { return m_packagePageUrl; }
    QString licensesText() const { return m_licensesText; }
    QString packager() const { return m_packager; }
    QString buildDateText() const { return m_buildDateText; }
    QString downloadSizeText() const { return m_downloadSizeText; }
    QString installedSizeText() const { return m_installedSizeText; }
    QString sizeDeltaText() const { return m_sizeDeltaText; }
    QStringList depends() const { return m_depends; }
    int optDependsCount() const { return m_optDependsCount; }

    int aurVotes() const { return m_aurVotes; }
    bool aurOutOfDate() const { return m_aurOutOfDate; }

    bool hasReleaseNotes() const { return !m_releaseNotes.isEmpty(); }
    bool releaseMatchedVersion() const { return m_releaseMatchedVersion; }
    QString releaseTitle() const { return m_releaseTitle; }
    QString releaseTag() const { return m_releaseTag; }
    QString releaseDateText() const { return m_releaseDateText; }
    QString releaseUrl() const { return m_releaseUrl; }
    QString releaseNotes() const { return m_releaseNotes; }
    QString releaseNoteStatus() const { return m_releaseNoteStatus; }

    Q_INVOKABLE void openPackage(const QString &name,
                                 const QString &source,
                                 const QString &repoName,
                                 const QString &oldVersion,
                                 const QString &newVersion,
                                 const QString &description,
                                 const QString &appId,
                                 bool important,
                                 const QString &iconName,
                                 const QString &iconTone);
    Q_INVOKABLE void close();

signals:
    void stateChanged();

private:
    void cancelPending();
    void loadFromAlpm();
    void loadFromAurRpc();
    void loadFromFlatpak();
    void fetchReleaseNotes(const QString &url);
    void fetchGitHubReleaseNotes(const QString &slug);
    void fetchGitLabReleaseNotes(const QString &host, const QString &projectPath);
    void fetchArchPackagingCommits();
    static QString extractUpstreamVersion(const QString &pkgver);
    static QString formatMarkdownNotes(const QString &md);
    static QString parseGitHubRepo(const QString &url);
    static bool parseGitLabRepo(const QString &url, QString &hostOut, QString &projectPathOut);

    QNetworkAccessManager m_nam;
    QPointer<QNetworkReply> m_aurReply;
    QPointer<QNetworkReply> m_notesReply;
    QPointer<QProcess> m_flatpakProc;
    int m_requestId = 0;

    bool m_open = false;
    bool m_loading = false;
    bool m_loadingNotes = false;

    QString m_name;
    QString m_source;
    QString m_repoName;
    QString m_appId;
    QString m_oldVersion;
    QString m_newVersion;
    QString m_iconName;
    QString m_iconTone;
    bool m_important = false;

    QString m_description;
    QString m_upstreamUrl;
    QString m_packagePageUrl;
    QString m_licensesText;
    QString m_packager;
    QString m_buildDateText;
    QString m_downloadSizeText;
    QString m_installedSizeText;
    QString m_sizeDeltaText;
    QStringList m_depends;
    int m_optDependsCount = 0;

    int m_aurVotes = 0;
    bool m_aurOutOfDate = false;

    bool m_releaseMatchedVersion = false;
    QString m_releaseTitle;
    QString m_releaseTag;
    QString m_releaseDateText;
    QString m_releaseUrl;
    QString m_releaseNotes;
    QString m_releaseNoteStatus;
};
