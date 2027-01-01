// SPDX-License-Identifier: GPL-3.0-or-later
#include "SystemTrayController.h"

#include "ConfigManager.h"
#include "MaintenanceService.h"
#include "PackageService.h"
#include "PtyRunner.h"
#include "ThemeBridge.h"

#include <QApplication>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

SystemTrayController::SystemTrayController(ConfigManager *config,
                                           PackageService *packages,
                                           MaintenanceService *maintenance,
                                           PtyRunner *pty,
                                           ThemeBridge *theme,
                                           QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_packages(packages)
    , m_maintenance(maintenance)
    , m_pty(pty)
    , m_theme(theme)
{
    m_available = QSystemTrayIcon::isSystemTrayAvailable();

    m_menu = new QMenu();
    m_statusAction = m_menu->addAction(QStringLiteral("Patchwing — Checking…"));
    m_statusAction->setEnabled(false);
    m_menu->addSeparator();
    m_openAction = m_menu->addAction(QStringLiteral("Open Patchwing"));
    m_updatesAction = m_menu->addAction(QStringLiteral("Review updates"));
    m_checkAction = m_menu->addAction(QStringLiteral("Check for updates"));
    m_menu->addSeparator();
    m_quitAction = m_menu->addAction(QStringLiteral("Quit Patchwing"));

    connect(m_openAction, &QAction::triggered, this, &SystemTrayController::showWindowRequested);
    connect(m_updatesAction, &QAction::triggered, this, &SystemTrayController::openUpdatesRequested);
    connect(m_checkAction, &QAction::triggered, this, &SystemTrayController::checkUpdatesRequested);
    connect(m_quitAction, &QAction::triggered, this, &SystemTrayController::quitApplication);

    if (m_available) {
        m_tray = new QSystemTrayIcon(this);
        m_tray->setContextMenu(m_menu);
        connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::MiddleClick) {
                emit toggleWindowRequested();
            }
        });
        connect(m_tray, &QSystemTrayIcon::messageClicked, this, &SystemTrayController::openUpdatesRequested);
    }

    if (m_packages) {
        connect(m_packages, &PackageService::stateChanged, this, [this]() {
            update();
            maybeNotify();
        });
    }
    if (m_maintenance) {
        connect(m_maintenance, &MaintenanceService::stateChanged, this, &SystemTrayController::update);
    }
    if (m_config) {
        connect(m_config, &ConfigManager::configLoaded, this, &SystemTrayController::update);
        connect(m_config, &ConfigManager::uiPrefChanged, this, [this]() {
            configureTimer();
            update();
        });
    }
    if (m_theme) {
        connect(m_theme, &ThemeBridge::themeChanged, this, &SystemTrayController::update);
    }

    connect(&m_autoCheckTimer, &QTimer::timeout, this, [this]() {
        if (m_pty && m_pty->running()) {
            return;
        }
        emit checkUpdatesRequested();
    });

    configureTimer();
    update();
}

SystemTrayController::~SystemTrayController()
{
    m_autoCheckTimer.stop();
    if (m_tray) {
        m_tray->hide();
    }
    delete m_menu;
}

void SystemTrayController::configureTimer()
{
    const int mins = m_config ? m_config->trayCheckIntervalMinutes() : 60;
    if (mins <= 0) {
        m_autoCheckTimer.stop();
        return;
    }
    m_autoCheckTimer.setInterval(mins * 60 * 1000);
    m_autoCheckTimer.start();
}

void SystemTrayController::quitApplication()
{
    m_forceQuit = true;
    if (m_tray) {
        m_tray->hide();
    }
    if (qApp) {
        qApp->quit();
    }
}

QIcon SystemTrayController::buildIcon(TrayState state) const
{
    const QString style = m_config ? m_config->trayIconStyle() : QStringLiteral("blue");
    const QColor dotColor = (state == TrayState::Attention)
        ? QColor(QStringLiteral("#FAB387"))
        : (state == TrayState::Checking)
            ? QColor(QStringLiteral("#89DCEB"))
            : ((m_theme && m_theme->accentPrimary().isValid())
                ? m_theme->accentPrimary()
                : QColor(QStringLiteral("#CBA6F7")));

    QSvgRenderer renderer(QStringLiteral(":/qt/qml/Patchwing/assets/patchwing-logo.svg"));
    QImage fallbackImg(QStringLiteral(":/qt/qml/Patchwing/packaging/org.patchwing.updater.png"));

    QIcon icon;
    for (const int size : {16, 22, 24, 32, 48, 64, 128}) {
        QImage img(size, size, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter painter(&img);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const qreal pad = qMax(1.0, size * 0.06);
        const QSizeF box(size - pad * 2.0, size - pad * 2.0);
        if (renderer.isValid()) {
            const QSize defSize = renderer.defaultSize();
            const QSizeF scaled = defSize.isEmpty() ? box : QSizeF(defSize).scaled(box, Qt::KeepAspectRatio);
            const QRectF target((size - scaled.width()) * 0.5,
                                (size - scaled.height()) * 0.5,
                                scaled.width(), scaled.height());
            renderer.render(&painter, target);
        } else if (!fallbackImg.isNull()) {
            const QSizeF scaled = QSizeF(fallbackImg.size()).scaled(box, Qt::KeepAspectRatio);
            const QRectF target((size - scaled.width()) * 0.5,
                                (size - scaled.height()) * 0.5,
                                scaled.width(), scaled.height());
            painter.drawImage(target, fallbackImg);
        }

        if (style == QStringLiteral("light")) {
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(img.rect(), QColor(QStringLiteral("#F4F6FB")));
            painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        } else if (style == QStringLiteral("dark")) {
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(img.rect(), QColor(QStringLiteral("#1F2430")));
            painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        }

        if (state != TrayState::UpToDate) {
            const qreal outerR = size * 0.22;
            const qreal innerR = size * 0.16;
            const QPointF center(size - outerR - qMax(0.5, size * 0.02),
                                 size - outerR - qMax(0.5, size * 0.02));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0, 0, 0, 185));
            painter.drawEllipse(center, outerR, outerR);
            painter.setBrush(dotColor);
            painter.drawEllipse(center, innerR, innerR);
        }

        painter.end();
        icon.addPixmap(QPixmap::fromImage(img));
    }

    return icon;
}

void SystemTrayController::update()
{
    m_available = QSystemTrayIcon::isSystemTrayAvailable();
    if (!m_tray || !m_available) {
        emit stateChanged();
        return;
    }

    const bool checking = m_packages && m_packages->checking();
    const int count = m_packages ? m_packages->totalCount() : 0;
    const int important = m_packages ? m_packages->importantCount() : 0;
    const bool reboot = m_maintenance && m_maintenance->rebootRequired();
    const bool hasRelevant = count > 0 || reboot;

    TrayState state = TrayState::UpToDate;
    QString statusText;

    if (checking) {
        state = TrayState::Checking;
        statusText = QStringLiteral("Checking for updates…");
    } else if (reboot) {
        state = TrayState::Attention;
        statusText = count > 0
            ? QStringLiteral("Reboot recommended · %1 update%2 pending").arg(count).arg(count == 1 ? QString() : QStringLiteral("s"))
            : QStringLiteral("Reboot recommended to apply kernel update");
    } else if (count > 0) {
        state = important > 0 ? TrayState::Attention : TrayState::UpdatesAvailable;
        statusText = QStringLiteral("%1 update%2 available").arg(count).arg(count == 1 ? QString() : QStringLiteral("s"));
        if (important > 0) {
            statusText += QStringLiteral(" (%1 important)").arg(important);
        }
    } else {
        state = TrayState::UpToDate;
        statusText = QStringLiteral("System is up to date");
    }

    const QString style = m_config ? m_config->trayIconStyle() : QStringLiteral("blue");
    const QString accentKey = (m_theme && m_theme->accentPrimary().isValid())
        ? m_theme->accentPrimary().name()
        : QStringLiteral("#cba6f7");
    const QString iconKey = QStringLiteral("%1|%2|%3").arg(static_cast<int>(state)).arg(style, accentKey);
    if (iconKey != m_currentIconKey) {
        m_currentIconKey = iconKey;
        m_currentIcon = buildIcon(state);
        m_tray->setIcon(m_currentIcon);
    }

    m_tray->setToolTip(QStringLiteral("Patchwing — %1").arg(statusText));
    m_statusAction->setText(statusText);
    m_checkAction->setEnabled(!checking && !(m_pty && m_pty->running()));

    const bool enabled = !m_config || m_config->trayEnabled();
    const bool onlyRelevant = m_config && m_config->showTrayWhenRelevant();
    const bool shouldShow = enabled && (!onlyRelevant || hasRelevant || checking);
    if (m_tray->isVisible() != shouldShow) {
        m_tray->setVisible(shouldShow);
    }

    emit stateChanged();
}

void SystemTrayController::maybeNotify()
{
    if (!m_tray || !m_available || !m_packages || m_packages->checking()) {
        return;
    }
    const int count = m_packages->totalCount();
    if (count <= 0) {
        m_lastNotifiedCount = 0;
        return;
    }
    if (m_config && (m_config->noNotification() || !m_config->trayEnabled())) {
        m_lastNotifiedCount = count;
        return;
    }
    // Notify only when new updates appear relative to the previous check (matches cachy-update).
    if (count > m_lastNotifiedCount) {
        const QString title = QStringLiteral("Patchwing — %1 update%2 available")
            .arg(count)
            .arg(count == 1 ? QString() : QStringLiteral("s"));
        const QString body = m_packages->summaryText();
        if (!m_currentIcon.isNull()) {
            m_tray->showMessage(title, body, m_currentIcon, 6000);
        } else {
            m_tray->showMessage(title, body, QSystemTrayIcon::Information, 6000);
        }
    }
    m_lastNotifiedCount = count;
}
