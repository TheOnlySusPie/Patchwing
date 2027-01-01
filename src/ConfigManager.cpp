// SPDX-License-Identifier: GPL-3.0-or-later
#include "ConfigManager.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#include <QUrl>

ConfigManager::ConfigManager(QObject *parent)
    : QObject(parent)
{
    loadUiPrefs();
    reload();
}

void ConfigManager::loadUiPrefs()
{
    QSettings settings(QStringLiteral("Patchwing"), QStringLiteral("Patchwing"));
    m_alwaysShowTerminal = settings.value(QStringLiteral("ui/alwaysShowTerminal"), false).toBool();
    m_showConfigsPage = settings.value(QStringLiteral("ui/showConfigsPage"), true).toBool();
    m_trayEnabled = settings.value(QStringLiteral("ui/trayEnabled"), true).toBool();
    m_closeToTray = settings.value(QStringLiteral("ui/closeToTray"), true).toBool();
    m_trayCheckIntervalMinutes = qMax(0, settings.value(QStringLiteral("ui/trayCheckIntervalMinutes"), 60).toInt());
    m_savedAppearanceMode = settings.value(QStringLiteral("ui/appearanceMode"), QStringLiteral("system")).toString();
}

QString ConfigManager::detectDefaultAurHelper() const
{
    for (const QString &candidate : {QStringLiteral("paru"), QStringLiteral("yay"), QStringLiteral("pikaur")}) {
        if (!QStandardPaths::findExecutable(candidate).isEmpty()) {
            return candidate;
        }
    }
    return QString();
}

QString ConfigManager::detectDefaultPrivilegeCmd() const
{
    for (const QString &candidate : {QStringLiteral("sudo"), QStringLiteral("sudo-rs"), QStringLiteral("doas"), QStringLiteral("run0")}) {
        if (!QStandardPaths::findExecutable(candidate).isEmpty()) {
            return candidate;
        }
    }
    return QStringLiteral("pkexec");
}

void ConfigManager::applyDefaults()
{
    m_noColor = false;
    m_noVersion = false;
    m_noAur = false;
    m_noFlatpak = false;
    m_noNotification = false;
    m_noAlhpCheck = false;
    m_hideCachedPackagesList = false;
    m_showTrayWhenRelevant = false;
    m_colorblindMode = false;

    m_newsNum = 5;
    m_newsTimeout = 10;
    m_updateCheckTimeout = 30;
    m_keepOldPackages = 3;
    m_keepUninstalledPackages = 0;
    m_trayUpdatesPerPage = 0;
    m_trayIconStyle = QStringLiteral("blue");
    m_diffProg.clear();
    m_aurHelper.clear();
    m_privilegeCommand.clear();

    m_highlightPackagesUpdates = {
        QStringLiteral("linux-cachyos"),
        QStringLiteral("linux-cachyos-bore"),
        QStringLiteral("linux-cachyos-bmq"),
        QStringLiteral("linux-cachyos-deckify"),
        QStringLiteral("linux-cachyos-eevdf"),
        QStringLiteral("linux-cachyos-lts"),
        QStringLiteral("linux-cachyos-hardened"),
        QStringLiteral("linux-cachyos-rc"),
        QStringLiteral("linux-cachyos-server"),
        QStringLiteral("linux-cachyos-rt-bore"),
        QStringLiteral("systemd"),
    };
}

void ConfigManager::reload()
{
    const QString xdgConfig = qEnvironmentVariable("XDG_CONFIG_HOME", QDir::homePath() + QStringLiteral("/.config"));
    m_configPath = xdgConfig + QStringLiteral("/arch-update/arch-update.conf");

    applyDefaults();

    QFile file(m_configPath);
    m_configExists = file.exists();
    if (m_configExists && file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString rawLine = in.readLine().trimmed();
            if (rawLine.isEmpty() || rawLine.startsWith(QLatin1Char('#'))) {
                continue;
            }

            const int eqIdx = rawLine.indexOf(QLatin1Char('='));
            if (eqIdx < 0) {
                if (rawLine == QStringLiteral("NoColor")) m_noColor = true;
                else if (rawLine == QStringLiteral("NoVersion")) m_noVersion = true;
                else if (rawLine == QStringLiteral("NoAUR")) m_noAur = true;
                else if (rawLine == QStringLiteral("NoFlatpak")) m_noFlatpak = true;
                else if (rawLine == QStringLiteral("NoNotification")) m_noNotification = true;
                else if (rawLine == QStringLiteral("NoALHPCheck")) m_noAlhpCheck = true;
                else if (rawLine == QStringLiteral("HideCachedPackagesList")) m_hideCachedPackagesList = true;
                else if (rawLine == QStringLiteral("ShowTrayWhenRelevant")) m_showTrayWhenRelevant = true;
                else if (rawLine == QStringLiteral("ColorblindMode")) m_colorblindMode = true;
                continue;
            }

            const QString key = rawLine.left(eqIdx).trimmed();
            const QString val = rawLine.mid(eqIdx + 1).trimmed();

            bool ok = false;
            if (key == QStringLiteral("NewsNum")) {
                const int n = val.toInt(&ok);
                if (ok && n >= 1) m_newsNum = n;
            } else if (key == QStringLiteral("NewsTimeout")) {
                const int n = val.toInt(&ok);
                if (ok && n >= 0) m_newsTimeout = n;
            } else if (key == QStringLiteral("UpdateCheckTimeout")) {
                const int n = val.toInt(&ok);
                if (ok && n >= 0) m_updateCheckTimeout = n;
            } else if (key == QStringLiteral("KeepOldPackages")) {
                const int n = val.toInt(&ok);
                if (ok && n >= 0) m_keepOldPackages = n;
            } else if (key == QStringLiteral("KeepUninstalledPackages")) {
                const int n = val.toInt(&ok);
                if (ok && n >= 0) m_keepUninstalledPackages = n;
            } else if (key == QStringLiteral("TrayUpdatesPerPage")) {
                const int n = val.toInt(&ok);
                if (ok && n >= 0) m_trayUpdatesPerPage = n;
            } else if (key == QStringLiteral("AURHelper")) {
                if (val == QStringLiteral("paru") || val == QStringLiteral("yay") || val == QStringLiteral("pikaur")) {
                    m_aurHelper = val;
                }
            } else if (key == QStringLiteral("PrivilegeElevationCommand")) {
                if (val == QStringLiteral("sudo") || val == QStringLiteral("sudo-rs") ||
                    val == QStringLiteral("doas") || val == QStringLiteral("run0")) {
                    m_privilegeCommand = val;
                }
            } else if (key == QStringLiteral("DiffProg")) {
                m_diffProg = val;
            } else if (key == QStringLiteral("TrayIconStyle")) {
                if (val == QStringLiteral("blue") || val == QStringLiteral("light") || val == QStringLiteral("dark")) {
                    m_trayIconStyle = val;
                }
            } else if (key == QStringLiteral("HighlightPackagesUpdates")) {
                m_highlightPackagesUpdates = val.split(QLatin1Char(' '), Qt::SkipEmptyParts);
            }
        }
    }

    if (m_aurHelper.isEmpty()) m_aurHelper = detectDefaultAurHelper();
    if (m_privilegeCommand.isEmpty()) m_privilegeCommand = detectDefaultPrivilegeCmd();
    if (m_diffProg.isEmpty()) {
        if (!QStandardPaths::findExecutable(QStringLiteral("vimdiff")).isEmpty()) {
            m_diffProg = QStringLiteral("vimdiff");
        } else if (!QStandardPaths::findExecutable(QStringLiteral("nvim")).isEmpty()) {
            m_diffProg = QStringLiteral("nvim -d");
        } else {
            m_diffProg = QStringLiteral("diff -u");
        }
    }

    m_dirty = false;
    m_saveMessage.clear();
    loadLastUpdateRun();
    emit dirtyChanged();
    emit saveStatusChanged();
    emit configLoaded();
}

bool ConfigManager::save()
{
    const QFileInfo fi(m_configPath);
    QDir().mkpath(fi.absolutePath());

    // Keep a one-time backup before overwriting an existing arch-update.conf.
    const QString bakPath = m_configPath + QStringLiteral(".patchwing.bak");
    if (fi.exists() && !QFileInfo::exists(bakPath)) {
        QFile::copy(m_configPath, bakPath);
    }

    QSaveFile file(m_configPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_saveSucceeded = false;
        m_saveMessage = QStringLiteral("Could not open %1 for writing: %2").arg(m_configPath, file.errorString());
        emit saveStatusChanged();
        return false;
    }

    QTextStream out(&file);
    out << "# arch-update.conf (written by Patchwing System Updater)\n";
    out << "# See arch-update.conf(5) for full option descriptions.\n\n";

    auto writeFlag = [&out](const char *flag, bool enabled) {
        if (enabled) {
            out << flag << "\n";
        } else {
            out << "#" << flag << "\n";
        }
    };

    writeFlag("NoColor", m_noColor);
    writeFlag("NoVersion", m_noVersion);
    writeFlag("NoAUR", m_noAur);
    writeFlag("NoFlatpak", m_noFlatpak);
    writeFlag("NoNotification", m_noNotification);
    writeFlag("NoALHPCheck", m_noAlhpCheck);
    writeFlag("HideCachedPackagesList", m_hideCachedPackagesList);
    writeFlag("ShowTrayWhenRelevant", m_showTrayWhenRelevant);
    writeFlag("ColorblindMode", m_colorblindMode);
    out << "\n";

    out << "NewsNum = " << qMax(1, m_newsNum) << "\n";
    out << "NewsTimeout = " << qMax(0, m_newsTimeout) << "\n";
    out << "UpdateCheckTimeout = " << qMax(0, m_updateCheckTimeout) << "\n";
    out << "KeepOldPackages = " << qMax(0, m_keepOldPackages) << "\n";
    out << "KeepUninstalledPackages = " << qMax(0, m_keepUninstalledPackages) << "\n";
    out << "TrayUpdatesPerPage = " << qMax(0, m_trayUpdatesPerPage) << "\n";
    out << "TrayIconStyle = " << m_trayIconStyle << "\n";
    if (!m_aurHelper.isEmpty()) {
        out << "AURHelper = " << m_aurHelper << "\n";
    }
    if (!m_privilegeCommand.isEmpty() && m_privilegeCommand != QStringLiteral("pkexec")) {
        out << "PrivilegeElevationCommand = " << m_privilegeCommand << "\n";
    }
    if (!m_diffProg.isEmpty()) {
        out << "DiffProg = " << m_diffProg << "\n";
    }
    out << "HighlightPackagesUpdates = " << m_highlightPackagesUpdates.join(QLatin1Char(' ')) << "\n";

    if (!file.commit()) {
        m_saveSucceeded = false;
        m_saveMessage = QStringLiteral("Failed to save %1: %2").arg(m_configPath, file.errorString());
        emit saveStatusChanged();
        return false;
    }

    m_configExists = true;
    m_dirty = false;
    m_saveSucceeded = true;
    m_saveMessage = QStringLiteral("Settings saved to arch-update.conf");
    emit dirtyChanged();
    emit saveStatusChanged();
    emit configLoaded();
    return true;
}

void ConfigManager::resetDefaults()
{
    applyDefaults();
    m_aurHelper = detectDefaultAurHelper();
    m_privilegeCommand = detectDefaultPrivilegeCmd();
    if (m_diffProg.isEmpty()) {
        m_diffProg = !QStandardPaths::findExecutable(QStringLiteral("vimdiff")).isEmpty()
            ? QStringLiteral("vimdiff")
            : QStringLiteral("diff -u");
    }
    m_dirty = true;
    emit dirtyChanged();
    emit configLoaded();
}

void ConfigManager::openConfigFile() const
{
    const QFileInfo fi(m_configPath);
    if (fi.exists()) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_configPath));
    } else {
        QDesktopServices::openUrl(QUrl::fromLocalFile(fi.absolutePath()));
    }
}

void ConfigManager::recordUpdateCompletedToday()
{
    const QString xdgState = qEnvironmentVariable("XDG_STATE_HOME", QDir::homePath() + QStringLiteral("/.local/state"));
    const QString dirPath = xdgState + QStringLiteral("/arch-update");
    QDir().mkpath(dirPath);

    QSaveFile file(dirPath + QStringLiteral("/last_update_run"));
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        const QDate today = QDate::currentDate();
        file.write(today.toString(QStringLiteral("yyyy-MM-dd")).toUtf8() + "\n");
        if (file.commit()) {
            m_lastUpdateRunDate = today;
            emit configLoaded();
        }
    }
}

void ConfigManager::loadLastUpdateRun()
{
    m_lastUpdateRunDate = QDate();
    const QString xdgState = qEnvironmentVariable("XDG_STATE_HOME", QDir::homePath() + QStringLiteral("/.local/state"));
    QFile file(xdgState + QStringLiteral("/arch-update/last_update_run"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString text = QString::fromUtf8(file.readAll()).trimmed();
        m_lastUpdateRunDate = QDate::fromString(text, QStringLiteral("yyyy-MM-dd"));
    }
}

QString ConfigManager::lastUpdateRunText() const
{
    if (!m_lastUpdateRunDate.isValid()) {
        return QStringLiteral("No record yet");
    }
    return m_lastUpdateRunDate.toString(QStringLiteral("MMM d, yyyy"));
}

QString ConfigManager::highlightPackagesString() const
{
    return m_highlightPackagesUpdates.join(QStringLiteral(" "));
}

bool ConfigManager::isHighlightedPackage(const QString &pkgName) const
{
    return m_highlightPackagesUpdates.contains(pkgName);
}

void ConfigManager::markDirty()
{
    if (!m_dirty) {
        m_dirty = true;
        emit dirtyChanged();
    }
    if (!m_saveMessage.isEmpty()) {
        m_saveMessage.clear();
        emit saveStatusChanged();
    }
    emit configLoaded();
}

void ConfigManager::setNoColor(bool v) { if (m_noColor != v) { m_noColor = v; markDirty(); } }
void ConfigManager::setNoVersion(bool v) { if (m_noVersion != v) { m_noVersion = v; markDirty(); } }
void ConfigManager::setNoAur(bool v) { if (m_noAur != v) { m_noAur = v; markDirty(); } }
void ConfigManager::setNoFlatpak(bool v) { if (m_noFlatpak != v) { m_noFlatpak = v; markDirty(); } }
void ConfigManager::setNoNotification(bool v) { if (m_noNotification != v) { m_noNotification = v; markDirty(); } }
void ConfigManager::setNoAlhpCheck(bool v) { if (m_noAlhpCheck != v) { m_noAlhpCheck = v; markDirty(); } }
void ConfigManager::setHideCachedPackagesList(bool v) { if (m_hideCachedPackagesList != v) { m_hideCachedPackagesList = v; markDirty(); } }
void ConfigManager::setShowTrayWhenRelevant(bool v) { if (m_showTrayWhenRelevant != v) { m_showTrayWhenRelevant = v; markDirty(); } }
void ConfigManager::setColorblindMode(bool v) { if (m_colorblindMode != v) { m_colorblindMode = v; markDirty(); } }

void ConfigManager::setNewsNum(int v) { v = qMax(1, v); if (m_newsNum != v) { m_newsNum = v; markDirty(); } }
void ConfigManager::setNewsTimeout(int v) { v = qMax(0, v); if (m_newsTimeout != v) { m_newsTimeout = v; markDirty(); } }
void ConfigManager::setUpdateCheckTimeout(int v) { v = qMax(0, v); if (m_updateCheckTimeout != v) { m_updateCheckTimeout = v; markDirty(); } }
void ConfigManager::setKeepOldPackages(int v) { v = qMax(0, v); if (m_keepOldPackages != v) { m_keepOldPackages = v; markDirty(); } }
void ConfigManager::setKeepUninstalledPackages(int v) { v = qMax(0, v); if (m_keepUninstalledPackages != v) { m_keepUninstalledPackages = v; markDirty(); } }
void ConfigManager::setTrayUpdatesPerPage(int v) { v = qMax(0, v); if (m_trayUpdatesPerPage != v) { m_trayUpdatesPerPage = v; markDirty(); } }

void ConfigManager::setAurHelper(const QString &v) { if (m_aurHelper != v) { m_aurHelper = v; markDirty(); } }
void ConfigManager::setPrivilegeCommand(const QString &v) { if (m_privilegeCommand != v) { m_privilegeCommand = v; markDirty(); } }
void ConfigManager::setDiffProg(const QString &v) { if (m_diffProg != v.trimmed()) { m_diffProg = v.trimmed(); markDirty(); } }
void ConfigManager::setTrayIconStyle(const QString &v) { if (m_trayIconStyle != v) { m_trayIconStyle = v; markDirty(); } }
void ConfigManager::setHighlightPackagesString(const QString &v)
{
    const QStringList list = v.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (m_highlightPackagesUpdates != list) {
        m_highlightPackagesUpdates = list;
        markDirty();
    }
}

void ConfigManager::setAlwaysShowTerminal(bool value)
{
    if (m_alwaysShowTerminal == value) return;
    m_alwaysShowTerminal = value;
    QSettings(QStringLiteral("Patchwing"), QStringLiteral("Patchwing")).setValue(QStringLiteral("ui/alwaysShowTerminal"), value);
    emit uiPrefChanged();
}

void ConfigManager::setShowConfigsPage(bool value)
{
    if (m_showConfigsPage == value) return;
    m_showConfigsPage = value;
    QSettings(QStringLiteral("Patchwing"), QStringLiteral("Patchwing")).setValue(QStringLiteral("ui/showConfigsPage"), value);
    emit uiPrefChanged();
}

void ConfigManager::setTrayEnabled(bool value)
{
    if (m_trayEnabled == value) return;
    m_trayEnabled = value;
    QSettings(QStringLiteral("Patchwing"), QStringLiteral("Patchwing")).setValue(QStringLiteral("ui/trayEnabled"), value);
    emit uiPrefChanged();
}

void ConfigManager::setCloseToTray(bool value)
{
    if (m_closeToTray == value) return;
    m_closeToTray = value;
    QSettings(QStringLiteral("Patchwing"), QStringLiteral("Patchwing")).setValue(QStringLiteral("ui/closeToTray"), value);
    emit uiPrefChanged();
}

void ConfigManager::setTrayCheckIntervalMinutes(int minutes)
{
    const int clamped = qBound(0, minutes, 1440);
    if (m_trayCheckIntervalMinutes == clamped) return;
    m_trayCheckIntervalMinutes = clamped;
    QSettings(QStringLiteral("Patchwing"), QStringLiteral("Patchwing")).setValue(QStringLiteral("ui/trayCheckIntervalMinutes"), clamped);
    emit uiPrefChanged();
}

void ConfigManager::setSavedAppearanceMode(const QString &mode)
{
    if (m_savedAppearanceMode == mode) return;
    m_savedAppearanceMode = mode;
    QSettings(QStringLiteral("Patchwing"), QStringLiteral("Patchwing")).setValue(QStringLiteral("ui/appearanceMode"), mode);
    emit uiPrefChanged();
}
