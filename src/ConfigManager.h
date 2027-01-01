// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDate>
#include <QObject>
#include <QString>
#include <QStringList>

class ConfigManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString configPath READ configPath NOTIFY configLoaded)
    Q_PROPERTY(bool configExists READ configExists NOTIFY configLoaded)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(QString saveMessage READ saveMessage NOTIFY saveStatusChanged)
    Q_PROPERTY(bool saveSucceeded READ saveSucceeded NOTIFY saveStatusChanged)

    Q_PROPERTY(bool noColor READ noColor WRITE setNoColor NOTIFY configLoaded)
    Q_PROPERTY(bool noVersion READ noVersion WRITE setNoVersion NOTIFY configLoaded)
    Q_PROPERTY(bool noAur READ noAur WRITE setNoAur NOTIFY configLoaded)
    Q_PROPERTY(bool noFlatpak READ noFlatpak WRITE setNoFlatpak NOTIFY configLoaded)
    Q_PROPERTY(bool noNotification READ noNotification WRITE setNoNotification NOTIFY configLoaded)
    Q_PROPERTY(bool noAlhpCheck READ noAlhpCheck WRITE setNoAlhpCheck NOTIFY configLoaded)
    Q_PROPERTY(bool hideCachedPackagesList READ hideCachedPackagesList WRITE setHideCachedPackagesList NOTIFY configLoaded)
    Q_PROPERTY(bool showTrayWhenRelevant READ showTrayWhenRelevant WRITE setShowTrayWhenRelevant NOTIFY configLoaded)
    Q_PROPERTY(bool colorblindMode READ colorblindMode WRITE setColorblindMode NOTIFY configLoaded)

    Q_PROPERTY(int newsNum READ newsNum WRITE setNewsNum NOTIFY configLoaded)
    Q_PROPERTY(int newsTimeout READ newsTimeout WRITE setNewsTimeout NOTIFY configLoaded)
    Q_PROPERTY(int updateCheckTimeout READ updateCheckTimeout WRITE setUpdateCheckTimeout NOTIFY configLoaded)
    Q_PROPERTY(int keepOldPackages READ keepOldPackages WRITE setKeepOldPackages NOTIFY configLoaded)
    Q_PROPERTY(int keepUninstalledPackages READ keepUninstalledPackages WRITE setKeepUninstalledPackages NOTIFY configLoaded)
    Q_PROPERTY(int trayUpdatesPerPage READ trayUpdatesPerPage WRITE setTrayUpdatesPerPage NOTIFY configLoaded)

    Q_PROPERTY(QString aurHelper READ aurHelper WRITE setAurHelper NOTIFY configLoaded)
    Q_PROPERTY(QString privilegeCommand READ privilegeCommand WRITE setPrivilegeCommand NOTIFY configLoaded)
    Q_PROPERTY(QString diffProg READ diffProg WRITE setDiffProg NOTIFY configLoaded)
    Q_PROPERTY(QString trayIconStyle READ trayIconStyle WRITE setTrayIconStyle NOTIFY configLoaded)
    Q_PROPERTY(QStringList highlightPackagesUpdates READ highlightPackagesUpdates NOTIFY configLoaded)
    Q_PROPERTY(QString highlightPackagesText READ highlightPackagesString WRITE setHighlightPackagesString NOTIFY configLoaded)
    Q_PROPERTY(QString lastUpdateRunText READ lastUpdateRunText NOTIFY configLoaded)

    // Patchwing UI preferences persisted via QSettings
    Q_PROPERTY(bool alwaysShowTerminal READ alwaysShowTerminal WRITE setAlwaysShowTerminal NOTIFY uiPrefChanged)
    Q_PROPERTY(bool showConfigsPage READ showConfigsPage WRITE setShowConfigsPage NOTIFY uiPrefChanged)
    Q_PROPERTY(bool trayEnabled READ trayEnabled WRITE setTrayEnabled NOTIFY uiPrefChanged)
    Q_PROPERTY(bool closeToTray READ closeToTray WRITE setCloseToTray NOTIFY uiPrefChanged)
    Q_PROPERTY(int trayCheckIntervalMinutes READ trayCheckIntervalMinutes WRITE setTrayCheckIntervalMinutes NOTIFY uiPrefChanged)
    Q_PROPERTY(QString savedAppearanceMode READ savedAppearanceMode WRITE setSavedAppearanceMode NOTIFY uiPrefChanged)

public:
    explicit ConfigManager(QObject *parent = nullptr);

    Q_INVOKABLE void reload();
    Q_INVOKABLE bool save();
    Q_INVOKABLE void resetDefaults();
    Q_INVOKABLE void openConfigFile() const;
    Q_INVOKABLE void recordUpdateCompletedToday();
    Q_INVOKABLE QString highlightPackagesString() const;
    Q_INVOKABLE bool isHighlightedPackage(const QString &pkgName) const;

    QString configPath() const { return m_configPath; }
    bool configExists() const { return m_configExists; }
    bool dirty() const { return m_dirty; }
    QString saveMessage() const { return m_saveMessage; }
    bool saveSucceeded() const { return m_saveSucceeded; }

    bool noColor() const { return m_noColor; }
    void setNoColor(bool v);
    bool noVersion() const { return m_noVersion; }
    void setNoVersion(bool v);
    bool noAur() const { return m_noAur; }
    void setNoAur(bool v);
    bool noFlatpak() const { return m_noFlatpak; }
    void setNoFlatpak(bool v);
    bool noNotification() const { return m_noNotification; }
    void setNoNotification(bool v);
    bool noAlhpCheck() const { return m_noAlhpCheck; }
    void setNoAlhpCheck(bool v);
    bool hideCachedPackagesList() const { return m_hideCachedPackagesList; }
    void setHideCachedPackagesList(bool v);
    bool showTrayWhenRelevant() const { return m_showTrayWhenRelevant; }
    void setShowTrayWhenRelevant(bool v);
    bool colorblindMode() const { return m_colorblindMode; }
    void setColorblindMode(bool v);

    int newsNum() const { return m_newsNum; }
    void setNewsNum(int v);
    int newsTimeout() const { return m_newsTimeout; }
    void setNewsTimeout(int v);
    int updateCheckTimeout() const { return m_updateCheckTimeout; }
    void setUpdateCheckTimeout(int v);
    int keepOldPackages() const { return m_keepOldPackages; }
    void setKeepOldPackages(int v);
    int keepUninstalledPackages() const { return m_keepUninstalledPackages; }
    void setKeepUninstalledPackages(int v);
    int trayUpdatesPerPage() const { return m_trayUpdatesPerPage; }
    void setTrayUpdatesPerPage(int v);

    QString aurHelper() const { return m_aurHelper; }
    void setAurHelper(const QString &v);
    QString privilegeCommand() const { return m_privilegeCommand; }
    void setPrivilegeCommand(const QString &v);
    QString diffProg() const { return m_diffProg; }
    void setDiffProg(const QString &v);
    QString trayIconStyle() const { return m_trayIconStyle; }
    void setTrayIconStyle(const QString &v);
    QStringList highlightPackagesUpdates() const { return m_highlightPackagesUpdates; }
    void setHighlightPackagesString(const QString &v);
    QDate lastUpdateRunDate() const { return m_lastUpdateRunDate; }
    QString lastUpdateRunText() const;

    bool alwaysShowTerminal() const { return m_alwaysShowTerminal; }
    void setAlwaysShowTerminal(bool value);
    bool showConfigsPage() const { return m_showConfigsPage; }
    void setShowConfigsPage(bool value);
    bool trayEnabled() const { return m_trayEnabled; }
    void setTrayEnabled(bool value);
    bool closeToTray() const { return m_closeToTray; }
    void setCloseToTray(bool value);
    int trayCheckIntervalMinutes() const { return m_trayCheckIntervalMinutes; }
    void setTrayCheckIntervalMinutes(int minutes);
    QString savedAppearanceMode() const { return m_savedAppearanceMode; }
    void setSavedAppearanceMode(const QString &mode);

signals:
    void configLoaded();
    void dirtyChanged();
    void saveStatusChanged();
    void uiPrefChanged();

private:
    QString detectDefaultAurHelper() const;
    QString detectDefaultPrivilegeCmd() const;
    void loadLastUpdateRun();
    void loadUiPrefs();
    void markDirty();
    void applyDefaults();

    QString m_configPath;
    bool m_configExists = false;
    bool m_dirty = false;
    QString m_saveMessage;
    bool m_saveSucceeded = false;

    bool m_noColor = false;
    bool m_noVersion = false;
    bool m_noAur = false;
    bool m_noFlatpak = false;
    bool m_noNotification = false;
    bool m_noAlhpCheck = false;
    bool m_hideCachedPackagesList = false;
    bool m_showTrayWhenRelevant = false;
    bool m_colorblindMode = false;

    int m_newsNum = 5;
    int m_newsTimeout = 10;
    int m_updateCheckTimeout = 30;
    int m_keepOldPackages = 3;
    int m_keepUninstalledPackages = 0;
    int m_trayUpdatesPerPage = 0;

    QString m_aurHelper;
    QString m_privilegeCommand;
    QString m_diffProg;
    QString m_trayIconStyle = QStringLiteral("blue");
    QStringList m_highlightPackagesUpdates;
    QDate m_lastUpdateRunDate;

    bool m_alwaysShowTerminal = false;
    bool m_showConfigsPage = true;
    bool m_trayEnabled = true;
    bool m_closeToTray = true;
    int m_trayCheckIntervalMinutes = 60;
    QString m_savedAppearanceMode = QStringLiteral("system");
};
