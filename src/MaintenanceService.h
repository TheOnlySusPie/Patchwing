// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class ConfigManager;

class MaintenanceService : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool checking READ checking NOTIFY stateChanged)

    Q_PROPERTY(QVariantList orphans READ orphans NOTIFY stateChanged)
    Q_PROPERTY(int orphanCount READ orphanCount NOTIFY stateChanged)
    Q_PROPERTY(qint64 orphanTotalBytes READ orphanTotalBytes NOTIFY stateChanged)
    Q_PROPERTY(QString orphanSizeText READ orphanSizeText NOTIFY stateChanged)

    Q_PROPERTY(qint64 cacheBytes READ cacheBytes NOTIFY stateChanged)
    Q_PROPERTY(QString cacheSizeText READ cacheSizeText NOTIFY stateChanged)
    Q_PROPERTY(int cachePackageCount READ cachePackageCount NOTIFY stateChanged)

    Q_PROPERTY(int cleanupBadgeCount READ cleanupBadgeCount NOTIFY stateChanged)

    Q_PROPERTY(bool rebootRequired READ rebootRequired NOTIFY stateChanged)
    Q_PROPERTY(QString runningKernel READ runningKernel NOTIFY stateChanged)

    Q_PROPERTY(QVariantList configFiles READ configFiles NOTIFY stateChanged)
    Q_PROPERTY(int configFileCount READ configFileCount NOTIFY stateChanged)

    Q_PROPERTY(QVariantList servicesList READ servicesList NOTIFY stateChanged)
    Q_PROPERTY(int serviceCount READ serviceCount NOTIFY stateChanged)
    Q_PROPERTY(bool servicesScanned READ servicesScanned NOTIFY stateChanged)
    Q_PROPERTY(bool servicesScanning READ servicesScanning NOTIFY stateChanged)
    Q_PROPERTY(QString servicesScanError READ servicesScanError NOTIFY stateChanged)

    Q_PROPERTY(bool checkservicesInstalled READ checkservicesInstalled NOTIFY stateChanged)
    Q_PROPERTY(bool snapperInstalled READ snapperInstalled NOTIFY stateChanged)
    Q_PROPERTY(bool flatpakInstalled READ flatpakInstalled NOTIFY stateChanged)
    Q_PROPERTY(QString servicesSummaryText READ servicesSummaryText NOTIFY stateChanged)
    Q_PROPERTY(QString lastActionNotice READ lastActionNotice NOTIFY noticeChanged)

public:
    explicit MaintenanceService(ConfigManager *config, QObject *parent = nullptr);
    ~MaintenanceService() override;

    bool checking() const { return m_checking; }

    QVariantList orphans() const { return m_orphans; }
    int orphanCount() const { return m_orphans.size(); }
    qint64 orphanTotalBytes() const { return m_orphanTotalBytes; }
    QString orphanSizeText() const;

    qint64 cacheBytes() const { return m_cacheBytes; }
    QString cacheSizeText() const;
    int cachePackageCount() const { return m_cachePackageCount; }

    int cleanupBadgeCount() const;

    bool rebootRequired() const { return m_rebootRequired; }
    QString runningKernel() const { return m_runningKernel; }

    QVariantList configFiles() const { return m_configFiles; }
    int configFileCount() const { return m_configFiles.size(); }

    QVariantList servicesList() const { return m_servicesList; }
    int serviceCount() const { return m_servicesList.size(); }
    bool servicesScanned() const { return m_servicesScanned; }
    bool servicesScanning() const { return m_servicesScanning; }
    QString servicesScanError() const { return m_servicesScanError; }

    bool checkservicesInstalled() const { return m_checkservicesInstalled; }
    bool snapperInstalled() const { return m_snapperInstalled; }
    bool flatpakInstalled() const { return m_flatpakInstalled; }
    QString servicesSummaryText() const;
    QString lastActionNotice() const { return m_lastActionNotice; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void scanServicesWithElevation();
    Q_INVOKABLE void openConfigDiff(const QString &basePath, const QString &fullPath);
    Q_INVOKABLE void openConfigFolder();
    Q_INVOKABLE void requestReboot();

signals:
    void stateChanged();
    void noticeChanged();

private:
    void checkKernelReboot();
    void checkOrphans();
    void checkCache();
    void checkPacnewFiles();
    void finishCheck();
    static QString describeService(const QString &unit);
    static QString serviceIconName(const QString &unit);
    static QString serviceIconTone(const QString &unit);
    static QString findTerminalEmulator();

    ConfigManager *m_config = nullptr;
    bool m_checking = false;
    int m_inFlight = 0;

    QVariantList m_orphans;
    qint64 m_orphanTotalBytes = 0;

    qint64 m_cacheBytes = 0;
    int m_cachePackageCount = 0;

    bool m_rebootRequired = false;
    QString m_runningKernel;

    QVariantList m_configFiles;

    QVariantList m_servicesList;
    bool m_servicesScanned = false;
    bool m_servicesScanning = false;
    QString m_servicesScanError;

    bool m_checkservicesInstalled = false;
    bool m_snapperInstalled = false;
    bool m_flatpakInstalled = false;
    QString m_lastActionNotice;
};
