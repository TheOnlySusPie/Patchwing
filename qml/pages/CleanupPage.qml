// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

Item {
    id: root

    signal navigate(int pageIndex)

    property var selectedOrphans: ({})

    function resetSelection() {
        var next = {}
        for (var i = 0; i < maintenanceService.orphans.length; ++i) {
            next[maintenanceService.orphans[i].name] = true
        }
        selectedOrphans = next
    }

    function selectedList() {
        var out = []
        for (var i = 0; i < maintenanceService.orphans.length; ++i) {
            var name = maintenanceService.orphans[i].name
            if (selectedOrphans[name] !== false) {
                out.push(name)
            }
        }
        return out
    }

    function selectedBytes() {
        var sum = 0
        for (var i = 0; i < maintenanceService.orphans.length; ++i) {
            var o = maintenanceService.orphans[i]
            if (selectedOrphans[o.name] !== false) {
                sum += o.sizeBytes
            }
        }
        return sum
    }

    function toggleOrphan(name) {
        var next = Object.assign({}, selectedOrphans)
        next[name] = (next[name] === false) ? true : false
        selectedOrphans = next
    }

    function setAllOrphans(checked) {
        var next = {}
        for (var i = 0; i < maintenanceService.orphans.length; ++i) {
            next[maintenanceService.orphans[i].name] = checked
        }
        selectedOrphans = next
    }

    function allOrphansSelected() {
        if (maintenanceService.orphanCount === 0) return false
        for (var i = 0; i < maintenanceService.orphans.length; ++i) {
            if (selectedOrphans[maintenanceService.orphans[i].name] === false) {
                return false
            }
        }
        return true
    }

    Connections {
        target: maintenanceService
        function onStateChanged() { root.resetSelection() }
    }
    Component.onCompleted: resetSelection()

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

        ColumnLayout {
            width: scrollView.availableWidth
            spacing: 16

        RowLayout {
            Layout.fillWidth: true

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Text {
                    text: "Cleanup"
                    font.pixelSize: 28
                    font.weight: Font.Bold
                    font.letterSpacing: -0.6
                    color: Theme.textPrimary
                }

                Text {
                    text: {
                        var total = maintenanceService.orphanTotalBytes + maintenanceService.cacheBytes
                        return total > 0
                            ? "Free up to " + packageService.formatBytes(total) + " without removing any of your apps."
                            : "Everything looks tidy right now."
                    }
                    font.pixelSize: 14
                    color: Theme.textSecondary
                }
            }

            Item { Layout.fillWidth: true }

            PillButton {
                Layout.alignment: Qt.AlignVCenter
                text: "Skip cleanup"
                variant: "secondary"
                onClicked: root.navigate(5)
            }
        }

        // Orphan packages card
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: orphanCol.implicitHeight + 36
            radius: Theme.cardRadius
            color: Theme.bgSurface
            border.width: Theme.isDark ? 0 : 1
            border.color: Theme.borderSubtle

            ColumnLayout {
                id: orphanCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 18
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14

                    Rectangle {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        radius: 11
                        color: maintenanceService.orphanCount > 0 ? Theme.tintInfo : Theme.tintPositive

                        ThemedIcon {
                            anchors.centerIn: parent
                            source: Theme.iconUrl(maintenanceService.orphanCount > 0 ? "box" : "check")
                            iconSize: 21
                            color: maintenanceService.orphanCount > 0 ? Theme.statusInfo : Theme.statusPositive
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: maintenanceService.orphanCount > 0 ? "Orphan packages" : "No orphan packages"
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }

                        Text {
                            text: maintenanceService.orphanCount > 0
                                ? "These dependencies are no longer needed by any installed package."
                                : "All installed dependencies are still required by your apps."
                            font.pixelSize: 13
                            color: Theme.textSecondary
                        }
                    }

                    Text {
                        visible: maintenanceService.orphanCount > 0
                        text: maintenanceService.orphanSizeText
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                        color: Theme.statusInfo
                    }
                }

                Rectangle {
                    visible: maintenanceService.orphanCount > 0
                    Layout.fillWidth: true
                    height: 1
                    color: Theme.borderSubtle
                    opacity: 0.65
                }

                Repeater {
                    model: maintenanceService.orphans

                    Item {
                        Layout.fillWidth: true
                        implicitHeight: 32
                        readonly property bool isChecked: root.selectedOrphans[modelData.name] !== false

                        RowLayout {
                            anchors.fill: parent
                            spacing: 12

                            Rectangle {
                                width: 18
                                height: 18
                                radius: 5
                                color: isChecked ? Theme.accentPrimary : "transparent"
                                border.width: isChecked ? 0 : 1.5
                                border.color: Theme.textTertiary

                                ThemedIcon {
                                    visible: isChecked
                                    anchors.centerIn: parent
                                    source: Theme.iconUrl("check")
                                    iconSize: 12
                                    color: Theme.accentOnPrimary
                                }
                            }

                            Text {
                                text: modelData.name
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }

                            Text {
                                text: modelData.description
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                font.pixelSize: 13
                                color: Theme.textSecondary
                            }

                            Text {
                                text: modelData.sizeText
                                font.pixelSize: 13
                                color: Theme.textTertiary
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.toggleOrphan(modelData.name)
                        }
                    }
                }

                RowLayout {
                    visible: maintenanceService.orphanCount > 0
                    Layout.fillWidth: true
                    Layout.topMargin: 4

                    readonly property var chosen: root.selectedList()

                    Text {
                        text: parent.chosen.length + " selected · " + packageService.formatBytes(root.selectedBytes())
                        Layout.fillWidth: true
                        font.pixelSize: 13
                        color: Theme.textTertiary
                    }

                    PillButton {
                        text: root.allOrphansSelected() ? "Deselect all" : "Select all"
                        variant: "subtle"
                        heightPx: 32
                        onClicked: root.setAllOrphans(!root.allOrphansSelected())
                    }

                    PillButton {
                        text: "Remove selected"
                        variant: "secondary"
                        heightPx: 36
                        enabled: !ptyRunner.running && parent.chosen.length > 0
                        onClicked: {
                            ptyRunner.startRemoveOrphans(parent.chosen)
                            root.navigate(7)
                        }
                    }
                }
            }
        }

        // Flatpak unused runtimes card
        Rectangle {
            visible: !configManager.noFlatpak && maintenanceService.flatpakInstalled
            Layout.fillWidth: true
            implicitHeight: fpRow.implicitHeight + 36
            radius: Theme.cardRadius
            color: Theme.bgSurface
            border.width: Theme.isDark ? 0 : 1
            border.color: Theme.borderSubtle

            RowLayout {
                id: fpRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 18
                spacing: 14

                Rectangle {
                    Layout.preferredWidth: 40
                    Layout.preferredHeight: 40
                    radius: 11
                    color: Theme.tintCyan

                    ThemedIcon {
                        anchors.centerIn: parent
                        source: Theme.iconUrl("archive")
                        iconSize: 20
                        color: Theme.statusCyan
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: "Unused Flatpak runtimes"
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }
                    Text {
                        text: "Checks for leftover Flatpak runtimes and asks for confirmation before removing them."
                        font.pixelSize: 13
                        color: Theme.textSecondary
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                PillButton {
                    text: "Check & clean"
                    variant: "secondary"
                    heightPx: 36
                    enabled: !ptyRunner.running
                    onClicked: {
                        ptyRunner.startCleanUnusedFlatpaks()
                        root.navigate(7)
                    }
                }
            }
        }

        // Package cache card
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: cacheCol.implicitHeight + 36
            radius: Theme.cardRadius
            color: Theme.bgSurface
            border.width: Theme.isDark ? 0 : 1
            border.color: Theme.borderSubtle

            ColumnLayout {
                id: cacheCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 18
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14

                    Rectangle {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        radius: 11
                        color: maintenanceService.cacheBytes > 0 ? Theme.tintTeal : Theme.tintPositive

                        ThemedIcon {
                            anchors.centerIn: parent
                            source: Theme.iconUrl(maintenanceService.cacheBytes > 0 ? "archive" : "check")
                            iconSize: 21
                            color: maintenanceService.cacheBytes > 0 ? Theme.statusTeal : Theme.statusPositive
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: maintenanceService.cacheBytes > 0 ? "Old package cache" : "Package cache is tidy"
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }

                        Text {
                            text: "Remove older downloads while keeping the last " + configManager.keepOldPackages + " versions of each installed package."
                            font.pixelSize: 13
                            color: Theme.textSecondary
                        }
                    }

                    Text {
                        visible: maintenanceService.cacheBytes > 0
                        text: maintenanceService.cacheSizeText
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                        color: Theme.statusTeal
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    ThemedIcon {
                        source: Theme.iconUrl("shield")
                        iconSize: 16
                        color: Theme.statusPositive
                    }

                    Text {
                        text: "Installed packages and personal data are not affected."
                        Layout.fillWidth: true
                        font.pixelSize: 13
                        color: Theme.textSecondary
                    }

                    PillButton {
                        text: "Clean cache"
                        variant: "secondary"
                        heightPx: 36
                        enabled: !ptyRunner.running && maintenanceService.cacheBytes > 0
                        onClicked: {
                            ptyRunner.startCleanCache(configManager.keepOldPackages, configManager.keepUninstalledPackages)
                            root.navigate(7)
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 8

            ThemedIcon {
                source: Theme.iconUrl("info")
                iconSize: 16
                color: Theme.textTertiary
            }

            Text {
                text: "Cleanup is optional. You can come back to it later."
                Layout.fillWidth: true
                font.pixelSize: 13
                color: Theme.textTertiary
            }

            PillButton {
                text: "Continue to reboot check"
                variant: "primary"
                onClicked: root.navigate(5)
            }
        }

        Item { height: 8 }
    }
    }
}
