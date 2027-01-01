// SPDX-License-Identifier: GPL-3.0-or-later
#include "ConfigManager.h"
#include "MaintenanceService.h"
#include "NewsService.h"
#include "PackageDetailService.h"
#include "PackageService.h"
#include "PtyRunner.h"
#include "SvgIconProvider.h"
#include "SystemTrayController.h"
#include "ThemeBridge.h"

#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Patchwing"));
    app.setApplicationDisplayName(QStringLiteral("Patchwing System Updater"));
    app.setOrganizationName(QStringLiteral("Patchwing"));
    app.setApplicationVersion(QStringLiteral("0.1.1"));
    app.setDesktopFileName(QStringLiteral("org.patchwing.updater"));
    QIcon appIcon;
    appIcon.addFile(QStringLiteral(":/qt/qml/Patchwing/packaging/org.patchwing.updater.png"), QSize(256, 256));
    appIcon.addFile(QStringLiteral(":/qt/qml/Patchwing/assets/patchwing-logo.svg"));
    app.setWindowIcon(appIcon);

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    ConfigManager configManager;
    ThemeBridge themeBridge;
    themeBridge.setAppearanceMode(configManager.savedAppearanceMode());
    QObject::connect(&themeBridge, &ThemeBridge::appearanceModeChanged, &configManager, [&]() {
        configManager.setSavedAppearanceMode(themeBridge.appearanceMode());
    });

    PackageService packageService(&configManager);
    PackageDetailService packageDetailService;
    NewsService newsService(&configManager);
    MaintenanceService maintenanceService(&configManager);
    PtyRunner ptyRunner(&configManager);
    SystemTrayController systemTray(&configManager, &packageService, &maintenanceService, &ptyRunner, &themeBridge);

    if (systemTray.available()) {
        app.setQuitOnLastWindowClosed(false);
    }

    QObject::connect(&ptyRunner, &PtyRunner::jobCompleted, &app, [&](const QString &kind, bool ok) {
        if (!ok) {
            return;
        }
        if (kind == QStringLiteral("upgrade")) {
            packageService.refresh();
            maintenanceService.refresh();
            newsService.refresh();
        } else if (kind == QStringLiteral("orphans") || kind == QStringLiteral("cache") ||
                   kind == QStringLiteral("flatpak") || kind == QStringLiteral("configs") ||
                   kind == QStringLiteral("services")) {
            maintenanceService.refresh();
        }
    });

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("svgicon"), new SvgIconProvider());
    auto *ctx = engine.rootContext();
    ctx->setContextProperty(QStringLiteral("themeBridge"), &themeBridge);
    ctx->setContextProperty(QStringLiteral("configManager"), &configManager);
    ctx->setContextProperty(QStringLiteral("packageService"), &packageService);
    ctx->setContextProperty(QStringLiteral("packageDetailService"), &packageDetailService);
    ctx->setContextProperty(QStringLiteral("newsService"), &newsService);
    ctx->setContextProperty(QStringLiteral("maintenanceService"), &maintenanceService);
    ctx->setContextProperty(QStringLiteral("ptyRunner"), &ptyRunner);
    ctx->setContextProperty(QStringLiteral("systemTray"), &systemTray);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
    );

    engine.loadFromModule(QStringLiteral("Patchwing"), QStringLiteral("Main"));

    QQuickWindow *mainWindow = nullptr;
    if (!engine.rootObjects().isEmpty()) {
        mainWindow = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    }

    auto showAndRaise = [mainWindow]() {
        if (!mainWindow) return;
        mainWindow->show();
        mainWindow->raise();
        mainWindow->requestActivate();
    };

    QObject::connect(&systemTray, &SystemTrayController::showWindowRequested, &app, showAndRaise);
    QObject::connect(&systemTray, &SystemTrayController::toggleWindowRequested, &app, [mainWindow, showAndRaise]() {
        if (!mainWindow) return;
        if (mainWindow->isVisible() && mainWindow->isActive()) {
            mainWindow->hide();
        } else {
            showAndRaise();
        }
    });
    QObject::connect(&systemTray, &SystemTrayController::openUpdatesRequested, &app, [mainWindow, showAndRaise, &ptyRunner]() {
        showAndRaise();
        if (mainWindow) {
            mainWindow->setProperty("currentPage", (ptyRunner.running() || ptyRunner.finished()) ? 7 : 1);
        }
    });
    QObject::connect(&systemTray, &SystemTrayController::checkUpdatesRequested, &app, [&]() {
        packageService.refresh();
        newsService.refresh();
        maintenanceService.refresh();
    });

    packageService.refresh();
    newsService.refresh();
    maintenanceService.refresh();

    return app.exec();
}
