// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QAction>
#include <QIcon>
#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>
#include <QTimer>

class ConfigManager;
class MaintenanceService;
class PackageService;
class PtyRunner;
class ThemeBridge;

class SystemTrayController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool available READ available NOTIFY stateChanged)
    Q_PROPERTY(bool visible READ visible NOTIFY stateChanged)
    Q_PROPERTY(bool forceQuit READ forceQuit CONSTANT)

public:
    explicit SystemTrayController(ConfigManager *config,
                                  PackageService *packages,
                                  MaintenanceService *maintenance,
                                  PtyRunner *pty,
                                  ThemeBridge *theme,
                                  QObject *parent = nullptr);
    ~SystemTrayController() override;

    bool available() const { return m_available; }
    bool visible() const { return m_tray && m_tray->isVisible(); }
    bool forceQuit() const { return m_forceQuit; }

    Q_INVOKABLE void update();
    Q_INVOKABLE void quitApplication();

signals:
    void stateChanged();
    void toggleWindowRequested();
    void showWindowRequested();
    void openUpdatesRequested();
    void checkUpdatesRequested();

private:
    enum class TrayState {
        UpToDate,
        UpdatesAvailable,
        Attention, // important updates or reboot required
        Checking
    };

    QIcon buildIcon(TrayState state) const;
    void configureTimer();
    void maybeNotify();

    ConfigManager *m_config = nullptr;
    PackageService *m_packages = nullptr;
    MaintenanceService *m_maintenance = nullptr;
    PtyRunner *m_pty = nullptr;
    ThemeBridge *m_theme = nullptr;

    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_menu = nullptr;
    QAction *m_statusAction = nullptr;
    QAction *m_openAction = nullptr;
    QAction *m_updatesAction = nullptr;
    QAction *m_checkAction = nullptr;
    QAction *m_quitAction = nullptr;

    QTimer m_autoCheckTimer;
    QIcon m_currentIcon;
    QString m_currentIconKey;
    bool m_available = false;
    bool m_forceQuit = false;
    int m_lastNotifiedCount = -1;
};
