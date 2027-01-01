// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

ApplicationWindow {
    id: win

    visible: true
    width: 1200
    height: 800
    minimumWidth: 920
    minimumHeight: 620
    title: "Patchwing System Updater"
    color: Theme.bgCanvas

    // 0 Overview, 1 Updates, 2 News, 3 Cleanup, 4 Configs, 5 Services, 6 Settings, 7 Updating
    property int currentPage: 0
    readonly property bool isJobView: currentPage === 7
    readonly property bool showSearchBar: currentPage === 0 || currentPage === 1

    onClosing: function(close) {
        if (ptyRunner.running) {
            close.accepted = false
            win.currentPage = 7
            return
        }
        if (!systemTray.forceQuit && systemTray.available && configManager.trayEnabled && configManager.closeToTray) {
            close.accepted = false
            win.hide()
        } else {
            systemTray.quitApplication()
        }
    }

    Connections {
        target: ptyRunner
        function onStateChanged() {
            if (ptyRunner.running && win.currentPage !== 7) {
                win.currentPage = 7
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Fixed left sidebar
        Rectangle {
            Layout.preferredWidth: Theme.sidebarWidth
            Layout.fillHeight: true
            color: Theme.bgSidebar

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                anchors.topMargin: 26
                anchors.bottomMargin: 24
                spacing: 34

                // Brand block — Patchwing origami swift mark
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    spacing: 12

                    Image {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        source: "qrc:/qt/qml/Patchwing/assets/patchwing-logo.svg"
                        sourceSize: Qt.size(80, 80)
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    ColumnLayout {
                        spacing: 1

                        Text {
                            text: "Patchwing"
                            font.pixelSize: 19
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                        }

                        Text {
                            text: "System Updater"
                            font.pixelSize: 13
                            font.weight: Font.Medium
                            color: Theme.textSecondary
                        }
                    }
                }

                // Main navigation
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 6

                    SidebarNavItem {
                        text: "Overview"
                        iconName: "home"
                        active: win.currentPage === 0
                        onClicked: win.currentPage = 0
                    }

                    SidebarNavItem {
                        text: "Updates"
                        iconName: "download"
                        active: win.currentPage === 1 || win.currentPage === 7
                        badgeCount: packageService.totalCount
                        accentBadge: true
                        onClicked: win.currentPage = (ptyRunner.running || ptyRunner.finished) ? 7 : 1
                    }

                    SidebarNavItem {
                        text: "News"
                        iconName: "news"
                        active: win.currentPage === 2
                        badgeCount: newsService.unreadCount
                        onClicked: win.currentPage = 2
                    }

                    SidebarNavItem {
                        text: "Cleanup"
                        iconName: "brush"
                        active: win.currentPage === 3
                        badgeCount: maintenanceService.cleanupBadgeCount
                        onClicked: win.currentPage = 3
                    }

                    SidebarNavItem {
                        visible: configManager.showConfigsPage
                        text: "Configs"
                        iconName: "files"
                        active: win.currentPage === 4
                        badgeCount: maintenanceService.configFileCount
                        onClicked: win.currentPage = 4
                    }

                    SidebarNavItem {
                        text: "Services"
                        iconName: "activity"
                        active: win.currentPage === 5
                        attentionDot: maintenanceService.rebootRequired
                        onClicked: win.currentPage = 5
                    }

                    Item { Layout.fillHeight: true }
                }

                // Pinned bottom Settings + version
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: Theme.borderSubtle
                        opacity: 0.7
                    }

                    SidebarNavItem {
                        text: "Settings"
                        iconName: "settings"
                        active: win.currentPage === 6
                        onClicked: win.currentPage = 6
                    }

                    Text {
                        Layout.leftMargin: 14
                        text: "Version 0.1.1"
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        color: Theme.textTertiary
                    }
                }
            }
        }

        // Main workspace
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.contentPadX
                anchors.rightMargin: Theme.contentPadX
                anchors.topMargin: Theme.contentPadY
                anchors.bottomMargin: Theme.contentPadY
                spacing: 22

                // Top toolbar (contextual search pill only on Overview & Updates)
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 40
                    spacing: 14

                    Rectangle {
                        visible: win.showSearchBar
                        Layout.preferredWidth: Math.min(430, Math.max(240, win.width - 520))
                        Layout.preferredHeight: 40
                        radius: Theme.pillRadius
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: searchInput.activeFocus ? Theme.accentPrimary : Theme.borderSubtle

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            anchors.rightMargin: 14
                            spacing: 10

                            ThemedIcon {
                                source: Theme.iconUrl("search")
                                iconSize: 18
                                color: Theme.textSecondary
                            }

                            TextInput {
                                id: searchInput
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignVCenter
                                font.pixelSize: 14
                                color: Theme.textPrimary
                                clip: true
                                selectByMouse: true
                                text: packageService.searchQuery
                                onTextChanged: packageService.searchQuery = text

                                Text {
                                    anchors.fill: parent
                                    visible: !searchInput.text
                                    text: "Filter packages or search updates…"
                                    font.pixelSize: 14
                                    color: Theme.textSecondary
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: ptyRunner.running ? "Update in progress" : packageService.lastCheckedText
                        font.pixelSize: 13
                        color: ptyRunner.running ? Theme.accentPrimary : Theme.textSecondary
                    }

                    Rectangle {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        radius: 20
                        color: refreshMouse.containsMouse ? Theme.bgSurfaceRaised : Theme.bgSurface
                        border.width: Theme.isDark ? 0 : 1
                        border.color: Theme.borderSubtle
                        opacity: (packageService.checking || ptyRunner.running) ? 0.55 : 1.0

                        Behavior on color { ColorAnimation { duration: 120 } }

                        ThemedIcon {
                            id: refreshGlyph
                            anchors.centerIn: parent
                            source: Theme.iconUrl("refresh")
                            iconSize: 18
                            color: packageService.checking ? Theme.accentPrimary : Theme.textPrimary

                            RotationAnimator on rotation {
                                from: 0
                                to: 360
                                duration: 900
                                loops: Animation.Infinite
                                running: packageService.checking
                            }
                        }

                        MouseArea {
                            id: refreshMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            enabled: !packageService.checking && !ptyRunner.running
                            onClicked: {
                                packageService.refresh()
                                newsService.refresh()
                                maintenanceService.refresh()
                            }
                        }
                    }
                }

                // Active page stack
                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: win.currentPage

                    OverviewPage { onNavigate: function(idx) { win.currentPage = idx } }
                    UpdatesPage  { onNavigate: function(idx) { win.currentPage = idx } }
                    NewsPage     { onNavigate: function(idx) { win.currentPage = idx } }
                    CleanupPage  { onNavigate: function(idx) { win.currentPage = idx } }
                    ConfigsPage  { onNavigate: function(idx) { win.currentPage = idx } }
                    ServicesPage { onNavigate: function(idx) { win.currentPage = idx } }
                    SettingsPage {}
                    UpdatingPage { onNavigate: function(idx) { win.currentPage = idx } }
                }
            }
        }
    }

    PackageDetailModal {
        onOpenPkgbuildRequested: function(pkgName) {
            detailPkgbuildModal.packages = [pkgName]
            detailPkgbuildModal.activeIndex = 0
            detailPkgbuildModal.viewMode = "pkgbuild"
            detailPkgbuildModal.declineLabel = "Close"
            detailPkgbuildModal.content = ptyRunner.readPkgbuild(pkgName)
            detailPkgbuildModal.diffContent = ptyRunner.readPkgbuildDiff(pkgName)
            detailPkgbuildModal.open = true
        }
    }

    PkgbuildModal {
        id: detailPkgbuildModal
        onContinueBuild: detailPkgbuildModal.open = false
        onDeclinePackage: detailPkgbuildModal.open = false
        onAbortUpdate: detailPkgbuildModal.open = false
    }
}
