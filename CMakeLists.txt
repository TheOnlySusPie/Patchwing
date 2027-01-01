cmake_minimum_required(VERSION 3.22)

project(Patchwing
    VERSION 0.1.1
    DESCRIPTION "Community-built visual system updater GUI for Arch/CachyOS"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Qml
    Quick
    QuickControls2
    Svg
    Network
)

find_package(KF6ColorScheme QUIET)
find_package(KF6Config QUIET)

find_package(PkgConfig REQUIRED)
pkg_check_modules(ALPM REQUIRED IMPORTED_TARGET libalpm)

qt_standard_project_setup(REQUIRES 6.5)

if(COMMAND qt_policy)
    qt_policy(SET QTP0004 OLD)
endif()

qt_add_executable(patchwing
    src/main.cpp
    src/HostEnv.h
    src/HostEnv.cpp
    src/ThemeBridge.h
    src/ThemeBridge.cpp
    src/ConfigManager.h
    src/ConfigManager.cpp
    src/PackageService.h
    src/PackageService.cpp
    src/PackageDetailService.h
    src/PackageDetailService.cpp
    src/NewsService.h
    src/NewsService.cpp
    src/MaintenanceService.h
    src/MaintenanceService.cpp
    src/PtyRunner.h
    src/PtyRunner.cpp
    src/SvgIconProvider.h
    src/SvgIconProvider.cpp
    src/SystemTrayController.h
    src/SystemTrayController.cpp
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(patchwing
    URI Patchwing
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/components/ThemedIcon.qml
        qml/components/PillButton.qml
        qml/components/SourceBadge.qml
        qml/components/SidebarNavItem.qml
        qml/components/HeroBanner.qml
        qml/components/InlineAlert.qml
        qml/components/PackageCard.qml
        qml/components/PackageRow.qml
        qml/components/HealthCard.qml
        qml/components/EmptyState.qml
        qml/components/SettingsRow.qml
        qml/components/ToggleSwitch.qml
        qml/components/StepperControl.qml
        qml/components/StepProgress.qml
        qml/components/TerminalDrawer.qml
        qml/components/PkgbuildModal.qml
        qml/components/PackageDetailModal.qml
        qml/components/SlimScrollBar.qml
        qml/pages/OverviewPage.qml
        qml/pages/UpdatesPage.qml
        qml/pages/UpdatingPage.qml
        qml/pages/NewsPage.qml
        qml/pages/CleanupPage.qml
        qml/pages/ConfigsPage.qml
        qml/pages/ServicesPage.qml
        qml/pages/SettingsPage.qml
    RESOURCES
        assets/patchwing-logo.svg
        assets/signal-contours.svg
        packaging/org.patchwing.updater.png
        assets/icons/activity.svg
        assets/icons/archive.svg
        assets/icons/box.svg
        assets/icons/brush.svg
        assets/icons/check.svg
        assets/icons/chevron-down.svg
        assets/icons/chevron-right.svg
        assets/icons/clock.svg
        assets/icons/cpu.svg
        assets/icons/download.svg
        assets/icons/drive.svg
        assets/icons/files.svg
        assets/icons/gear.svg
        assets/icons/globe.svg
        assets/icons/gpu.svg
        assets/icons/home.svg
        assets/icons/info.svg
        assets/icons/news.svg
        assets/icons/package.svg
        assets/icons/power.svg
        assets/icons/refresh.svg
        assets/icons/search.svg
        assets/icons/settings.svg
        assets/icons/shield.svg
        assets/icons/terminal.svg
        assets/icons/wifi.svg
)

target_compile_options(patchwing PRIVATE
    -Wall
    -Wextra
)

target_link_libraries(patchwing PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Svg
    Qt6::Network
    PkgConfig::ALPM
)

if(KF6ColorScheme_FOUND AND KF6Config_FOUND)
    message(STATUS "Building with KF6::ColorScheme live KDE Plasma palette integration")
    target_compile_definitions(patchwing PRIVATE HAVE_KF6_COLORSCHEME=1)
    target_link_libraries(patchwing PRIVATE
        KF6::ColorScheme
        KF6::ConfigCore
    )
else()
    message(STATUS "KF6ColorScheme not found; using QPalette system theme fallback")
endif()

include(GNUInstallDirs)
install(TARGETS patchwing
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES packaging/org.patchwing.updater.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(FILES packaging/org.patchwing.updater.appdata.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo
)
install(FILES assets/patchwing-logo.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    RENAME org.patchwing.updater.svg
)
install(FILES packaging/org.patchwing.updater.png
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
)
