// SPDX-License-Identifier: GPL-3.0-or-later
#include "ConfigManager.h"
#include "MaintenanceService.h"
#include "NewsService.h"
#include "PackageService.h"
#include "PtyRunner.h"
#include "SvgIconProvider.h"
#include "ThemeBridge.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Patchwing"));
    app.setApplicationDisplayName(QStringLiteral("Patchwing System Updater"));
    app.setOrganizationName(QStringLiteral("Patchwing"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setDesktopFileName(QStringLiteral("org.patchwing.updater"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Patchwing/assets/patchwing-logo.svg")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    ConfigManager configManager;
    ThemeBridge themeBridge;
    themeBridge.setAppearanceMode(configManager.savedAppearanceMode());
    QObject::connect(&themeBridge, &ThemeBridge::appearanceModeChanged, &configManager, [&]() {
        configManager.setSavedAppearanceMode(themeBridge.appearanceMode());
    });

    PackageService packageService(&configManager);
    NewsService newsService(&configManager);
    MaintenanceService maintenanceService(&configManager);
    PtyRunner ptyRunner(&configManager);

    // Refresh relevant models automatically after any PTY job finishes cleanly.
    QObject::connect(&ptyRunner, &PtyRunner::jobCompleted, &app, [&](const QString &kind, bool ok) {
        if (!ok) {
            return;
        }
        if (kind == QStringLiteral("upgrade")) {
            packageService.refresh();
            maintenanceService.refresh();
            newsService.refresh();
        } else if (kind == QStringLiteral("orphans") || kind == QStringLiteral("cache") ||
                   kind == QStringLiteral("flatpak") || kind == QStringLiteral("configs")) {
            maintenanceService.refresh();
        } else if (kind == QStringLiteral("services")) {
            maintenanceService.refresh();
        }
    });

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("svgicon"), new SvgIconProvider());
    auto *ctx = engine.rootContext();
    ctx->setContextProperty(QStringLiteral("themeBridge"), &themeBridge);
    ctx->setContextProperty(QStringLiteral("configManager"), &configManager);
    ctx->setContextProperty(QStringLiteral("packageService"), &packageService);
    ctx->setContextProperty(QStringLiteral("newsService"), &newsService);
    ctx->setContextProperty(QStringLiteral("maintenanceService"), &maintenanceService);
    ctx->setContextProperty(QStringLiteral("ptyRunner"), &ptyRunner);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
    );

    engine.loadFromModule(QStringLiteral("Patchwing"), QStringLiteral("Main"));

    // Kick off initial safe, read-only system discovery.
    packageService.refresh();
    newsService.refresh();
    maintenanceService.refresh();

    return app.exec();
}
