// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

ColumnLayout {
    id: root

    signal navigate(int pageIndex)

    spacing: 16

    // Summary header
    RowLayout {
        Layout.fillWidth: true
        spacing: 20

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                text: "Review updates"
                Layout.fillWidth: true
                font.pixelSize: 28
                font.weight: Font.Bold
                font.letterSpacing: -0.6
                color: Theme.textPrimary
            }

            Text {
                Layout.fillWidth: true
                text: {
                    if (packageService.checking) return "Checking repositories for updates…"
                    var parts = []
                    parts.push(packageService.totalCount + (packageService.totalCount === 1 ? " package" : " packages"))
                    if (packageService.totalDownloadText.length > 0) parts.push(packageService.totalDownloadText + " to download")
                    if (packageService.importantCount > 0) {
                        parts.push(packageService.importantCount + (packageService.importantCount === 1 ? " important update" : " important updates"))
                    }
                    return parts.join("  ·  ")
                }
                font.pixelSize: 14
                color: Theme.textSecondary
            }
        }

        Item { Layout.fillWidth: true }

        PillButton {
            Layout.alignment: Qt.AlignVCenter
            text: ptyRunner.running ? "View progress" : "Start update"
            variant: "primary"
            enabled: ptyRunner.running || (!packageService.checking && packageService.totalCount > 0)
            onClicked: {
                if (ptyRunner.running) {
                    root.navigate(7)
                } else {
                    ptyRunner.startFullUpgrade(packageService.includeAurDevel, packageService.totalCount, packageService.aurPackageNames())
                    root.navigate(7)
                }
            }
        }
    }

    InlineAlert {
        visible: newsService.unreadCount > 0
        iconName: "news"
        tone: "accent"
        message: newsService.unreadCount === 1
            ? "1 news post since your last update"
            : newsService.unreadCount + " news posts since your last update"
        actionText: "Read news"
        onActionClicked: root.navigate(2)
    }

    // Source filters + AUR devel toggle
    RowLayout {
        Layout.fillWidth: true
        spacing: 7

        Repeater {
            model: ["All", "CachyOS", "Arch", "AUR", "Flatpak", "Important"]

            PillButton {
                text: modelData
                variant: "chip"
                active: packageService.sourceFilter === modelData
                onClicked: packageService.sourceFilter = modelData
            }
        }

        Item { Layout.fillWidth: true }

        RowLayout {
            visible: !configManager.noAur
            spacing: 10

            Text {
                text: "Include AUR dev packages"
                font.pixelSize: 13
                color: Theme.textSecondary
            }

            ToggleSwitch {
                checked: packageService.includeAurDevel
                onToggled: function(val) { packageService.includeAurDevel = val }
            }
        }
    }

    // Scrollable updates list (no pagination — smooth scrolling for rolling updates)
    ListView {
        id: listView
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.rightMargin: -18
        clip: true
        spacing: 10
        model: packageService

        ScrollBar.vertical: SlimScrollBar {
            parent: listView
            x: listView.width - width
            y: 0
            height: listView.height
        }

        delegate: PackageRow {
            width: Math.max(0, listView.width - 18)
            name: model.name
            description: model.description
            oldVersion: model.oldVersion
            newVersion: model.newVersion
            source: model.source
            iconName: model.iconName
            iconTone: model.iconTone
            downloadSizeText: model.downloadSizeText
            important: model.important
            showVersions: !configManager.noVersion
            onClicked: {
                packageDetailService.openPackage(
                    model.name, model.source, model.repoName,
                    model.oldVersion, model.newVersion,
                    model.description, model.appId,
                    model.important, model.iconName, model.iconTone
                )
            }
        }

        footer: Item {
            width: Math.max(0, listView.width - 18)
            height: 36

            Text {
                visible: packageService.filteredCount > 0
                anchors.verticalCenter: parent.verticalCenter
                text: "Showing " + packageService.filteredCount + " of " + packageService.totalCount + " packages"
                font.pixelSize: 13
                color: Theme.textTertiary
            }
        }
    }

    EmptyState {
        visible: !packageService.checking && packageService.filteredCount === 0
        iconName: packageService.totalCount === 0 ? "check" : "search"
        iconTone: packageService.totalCount === 0 ? "positive" : "info"
        title: packageService.totalCount === 0 ? "Everything is up to date" : "No matching updates"
        subtitle: packageService.totalCount === 0
            ? "No pending updates were found across your enabled package sources."
            : "Try clearing the search query or selecting a different source filter."
    }
}
