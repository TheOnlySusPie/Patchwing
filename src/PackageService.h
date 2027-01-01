// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVector>

class ConfigManager;

struct PackageUpdate {
    QString name;
    QString description;
    QString oldVersion;
    QString newVersion;
    QString source;      // "CachyOS", "Arch", "AUR", "Flatpak"
    QString repoName;
    QString appId;       // Flatpak application ID (e.g. moe.sable.next.electron.Nightly)
    QString iconName;    // "cpu", "gear", "gpu", "globe", "terminal", "box", "package"
    QString iconTone;    // "teal", "info", "positive", "warning", "cyan", "accent"
    qint64 downloadSize = 0;
    bool important = false;
};

class PackageService : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(bool checking READ checking NOTIFY stateChanged)
    Q_PROPERTY(bool hasError READ hasError NOTIFY stateChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY stateChanged)
    Q_PROPERTY(QString lastCheckedText READ lastCheckedText NOTIFY lastCheckedChanged)

    Q_PROPERTY(int totalCount READ totalCount NOTIFY stateChanged)
    Q_PROPERTY(int importantCount READ importantCount NOTIFY stateChanged)
    Q_PROPERTY(int filteredCount READ filteredCount NOTIFY stateChanged)
    Q_PROPERTY(QString totalDownloadText READ totalDownloadText NOTIFY stateChanged)
    Q_PROPERTY(QString summaryText READ summaryText NOTIFY stateChanged)

    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filterChanged)
    Q_PROPERTY(QString sourceFilter READ sourceFilter WRITE setSourceFilter NOTIFY filterChanged)
    Q_PROPERTY(bool includeAurDevel READ includeAurDevel WRITE setIncludeAurDevel NOTIFY filterChanged)

    Q_PROPERTY(QVariantList topImportantCards READ topImportantCards NOTIFY stateChanged)
    Q_PROPERTY(QVariantList topPendingCards READ topPendingCards NOTIFY stateChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        DescriptionRole,
        OldVersionRole,
        NewVersionRole,
        SourceRole,
        RepoNameRole,
        AppIdRole,
        IconNameRole,
        IconToneRole,
        DownloadSizeRole,
        DownloadSizeTextRole,
        ImportantRole,
    };

    explicit PackageService(ConfigManager *config, QObject *parent = nullptr);
    ~PackageService() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool checking() const { return m_checking; }
    bool hasError() const { return m_hasError; }
    QString errorMessage() const { return m_errorMessage; }
    QString lastCheckedText() const;

    int totalCount() const { return m_allUpdates.size(); }
    int importantCount() const { return m_importantCount; }
    int filteredCount() const { return m_filtered.size(); }
    QString totalDownloadText() const;
    QString summaryText() const;

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &query);

    QString sourceFilter() const { return m_sourceFilter; }
    void setSourceFilter(const QString &source);

    bool includeAurDevel() const { return m_includeAurDevel; }
    void setIncludeAurDevel(bool include);

    QVariantList topImportantCards() const;
    QVariantList topPendingCards() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QStringList aurPackageNames() const;
    Q_INVOKABLE static QString formatBytes(qint64 bytes);

signals:
    void stateChanged();
    void filterChanged();
    void lastCheckedChanged();

private:
    void startOfficialCheck();
    void startAurCheck();
    void startFlatpakCheck();
    void finishRefresh();
    void enrichWithAlpm(QVector<PackageUpdate> &updates);
    void applyFilter();
    void assignIcon(PackageUpdate &pkg) const;
    QVariantMap toCardMap(const PackageUpdate &pkg) const;

    ConfigManager *m_config = nullptr;
    QVector<PackageUpdate> m_allUpdates;
    QVector<PackageUpdate> m_filtered;
    QVector<PackageUpdate> m_pendingBatch;

    bool m_checking = false;
    bool m_hasError = false;
    QString m_errorMessage;
    QStringList m_errors;
    QDateTime m_lastChecked;
    int m_importantCount = 0;
    qint64 m_totalDownloadBytes = 0;
    int m_inFlightChecks = 0;

    QString m_searchQuery;
    QString m_sourceFilter = QStringLiteral("All");
    bool m_includeAurDevel = false;

    QTimer m_clockTimer;
};
