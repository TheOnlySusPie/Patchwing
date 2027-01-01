// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

Item {
    id: root

    signal navigate(int pageIndex)

    ScrollView {
        id: scrollView
        anchors.fill: parent
        anchors.rightMargin: -18
        rightPadding: 18
        contentWidth: availableWidth
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: SlimScrollBar {
            parent: scrollView
            x: scrollView.width - width
            y: scrollView.topPadding
            height: scrollView.availableHeight
        }

        readonly property bool isCompact: availableWidth < 740
        readonly property int gridCols: isCompact ? 2 : 3

        ColumnLayout {
            width: scrollView.availableWidth
            spacing: Theme.sectionGap

        HeroBanner {
            mode: {
                if (packageService.checking) return "checking"
                if (maintenanceService.rebootRequired) return "reboot"
                if (packageService.totalCount > 0) return "ready"
                return "upToDate"
            }
            headline: {
                if (packageService.checking) return "Checking for updates"
                if (maintenanceService.rebootRequired) return "Restart recommended"
                if (packageService.totalCount > 0) return "System updates ready"
                return "Your system is up to date"
            }
            subtitle: {
                if (packageService.checking) return "Scanning CachyOS, Arch, AUR, and Flatpak sources…"
                if (maintenanceService.rebootRequired) return "Finish applying your kernel update by restarting when ready."
                return packageService.summaryText
            }
            actionText: {
                if (packageService.checking) return "Checking…"
                if (maintenanceService.rebootRequired) return "Restart options"
                if (packageService.totalCount > 0) return "Review & update"
                return "Check again"
            }
            actionEnabled: !packageService.checking
            onActionClicked: {
                if (maintenanceService.rebootRequired) {
                    root.navigate(5)
                } else if (packageService.totalCount > 0) {
                    root.navigate(1)
                } else {
                    packageService.refresh()
                    newsService.refresh()
                    maintenanceService.refresh()
                }
            }
        }

        // Dynamic inline alert strip matching Figma priority
        InlineAlert {
            visible: packageService.hasError || newsService.unreadCount > 0
            iconName: packageService.hasError ? "info" : "news"
            tone: packageService.hasError ? "error" : "accent"
            message: {
                if (packageService.hasError) return packageService.errorMessage
                return newsService.unreadCount === 1
                    ? "1 news post since your last update"
                    : newsService.unreadCount + " news posts since your last update"
            }
            actionText: packageService.hasError ? "Retry" : "Read news"
            onActionClicked: {
                if (packageService.hasError) {
                    packageService.refresh()
                } else {
                    root.navigate(2)
                }
            }
        }

        // Important updates section
        ColumnLayout {
            visible: packageService.topImportantCards.length > 0
            Layout.fillWidth: true
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Important updates"
                    Layout.fillWidth: true
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                    font.letterSpacing: -0.35
                    color: Theme.textPrimary
                }

                PillButton {
                    text: "Show all " + packageService.importantCount
                    variant: "subtle"
                    onClicked: {
                        packageService.sourceFilter = "Important"
                        root.navigate(1)
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: scrollView.gridCols
                columnSpacing: Theme.gridGap
                rowSpacing: Theme.gridGap

                Repeater {
                    model: packageService.topImportantCards.slice(0, scrollView.gridCols)

                    PackageCard {
                        Layout.fillWidth: true
                        name: modelData.name
                        description: modelData.description
                        source: modelData.source
                        iconName: modelData.iconName
                        iconTone: modelData.iconTone
                        important: modelData.important
                        onClicked: {
                            packageDetailService.openPackage(
                                modelData.name, modelData.source, modelData.repoName || "",
                                modelData.oldVersion || "", modelData.newVersion || "",
                                modelData.description || "", modelData.appId || "",
                                modelData.important || false, modelData.iconName || "package",
                                modelData.iconTone || "info"
                            )
                        }
                    }
                }
            }
        }

        // Pending updates section
        ColumnLayout {
            visible: packageService.topPendingCards.length > 0
            Layout.fillWidth: true
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Pending updates"
                    Layout.fillWidth: true
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                    font.letterSpacing: -0.35
                    color: Theme.textPrimary
                }

                PillButton {
                    text: "Show all " + packageService.totalCount
                    variant: "subtle"
                    onClicked: {
                        packageService.sourceFilter = "All"
                        root.navigate(1)
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: scrollView.gridCols
                columnSpacing: Theme.gridGap
                rowSpacing: Theme.gridGap

                Repeater {
                    model: packageService.topPendingCards.slice(0, scrollView.gridCols)

                    PackageCard {
                        Layout.fillWidth: true
                        name: modelData.name
                        description: modelData.description
                        source: modelData.source
                        iconName: modelData.iconName
                        iconTone: modelData.iconTone
                        important: modelData.important
                        onClicked: {
                            packageDetailService.openPackage(
                                modelData.name, modelData.source, modelData.repoName || "",
                                modelData.oldVersion || "", modelData.newVersion || "",
                                modelData.description || "", modelData.appId || "",
                                modelData.important || false, modelData.iconName || "package",
                                modelData.iconTone || "info"
                            )
                        }
                    }
                }
            }
        }

        EmptyState {
            visible: !packageService.checking && packageService.totalCount === 0 && !packageService.hasError
            iconName: "check"
            iconTone: "positive"
            title: "No pending updates"
            subtitle: "All configured repositories, AUR, and Flatpak sources are current."
        }

        // System health & maintenance
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "System health & maintenance"
                Layout.fillWidth: true
                font.pixelSize: 19
                font.weight: Font.DemiBold
                font.letterSpacing: -0.35
                color: Theme.textPrimary
            }

            GridLayout {
                Layout.fillWidth: true
                columns: scrollView.gridCols
                columnSpacing: Theme.gridGap
                rowSpacing: Theme.gridGap

                HealthCard {
                    Layout.fillWidth: true
                    iconName: "box"
                    iconTone: maintenanceService.orphanCount > 0 ? "info" : "positive"
                    title: "Unused packages"
                    subtitle: maintenanceService.orphanCount > 0
                        ? (maintenanceService.orphanCount + (maintenanceService.orphanCount === 1 ? " item · " : " items · ") + maintenanceService.orphanSizeText)
                        : "Clean — none found"
                    onClicked: root.navigate(3)
                }

                HealthCard {
                    Layout.fillWidth: true
                    iconName: "drive"
                    iconTone: maintenanceService.cacheBytes > 0 ? "teal" : "positive"
                    title: "Package cache"
                    subtitle: maintenanceService.cacheBytes > 0
                        ? maintenanceService.cacheSizeText + " can be freed"
                        : "No old packages"
                    onClicked: root.navigate(3)
                }

                HealthCard {
                    Layout.fillWidth: true
                    iconName: "activity"
                    iconTone: maintenanceService.rebootRequired ? "warning" : "positive"
                    title: "Services & reboot"
                    subtitle: maintenanceService.servicesSummaryText
                    onClicked: root.navigate(5)
                }
            }
        }

        // Bottom breathing room
        Item { height: 8 }
    }
    }
}
