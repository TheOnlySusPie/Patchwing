// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

Item {
    id: root

    signal navigate(int pageIndex)

    property bool confirmReboot: false
    property var selectedServices: ({})
    property string lastServicesKey: ""

    function syncServicesSelection() {
        var names = []
        for (var i = 0; i < maintenanceService.servicesList.length; ++i) {
            names.push(maintenanceService.servicesList[i].name)
        }
        var key = names.join("|")
        if (key === lastServicesKey) {
            return
        }
        lastServicesKey = key
        var next = {}
        for (var j = 0; j < names.length; ++j) {
            // Avoid pre-selecting NetworkManager since it interrupts active connections.
            next[names[j]] = (names[j] !== "NetworkManager.service")
        }
        selectedServices = next
    }

    function setAllServices(checked) {
        var next = {}
        for (var i = 0; i < maintenanceService.servicesList.length; ++i) {
            next[maintenanceService.servicesList[i].name] = checked
        }
        selectedServices = next
    }

    function allServicesSelected() {
        if (maintenanceService.serviceCount === 0) return false
        for (var i = 0; i < maintenanceService.servicesList.length; ++i) {
            if (selectedServices[maintenanceService.servicesList[i].name] !== true) {
                return false
            }
        }
        return true
    }

    function selectedList() {
        var out = []
        for (var i = 0; i < maintenanceService.servicesList.length; ++i) {
            var name = maintenanceService.servicesList[i].name
            if (selectedServices[name] === true) {
                out.push(name)
            }
        }
        return out
    }

    function toggleService(name) {
        var next = Object.assign({}, selectedServices)
        next[name] = !next[name]
        selectedServices = next
    }

    Connections {
        target: maintenanceService
        function onStateChanged() { root.syncServicesSelection() }
    }
    Component.onCompleted: syncServicesSelection()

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
            spacing: 18

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                text: "Services & reboot"
                font.pixelSize: 28
                font.weight: Font.Bold
                font.letterSpacing: -0.6
                color: Theme.textPrimary
            }

            Text {
                text: "Check whether your kernel or background services need a restart after updating."
                font.pixelSize: 14
                color: Theme.textSecondary
            }
        }

        // Kernel reboot card
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: rebootRow.implicitHeight + 40
            radius: Theme.heroRadius
            color: maintenanceService.rebootRequired ? Theme.tintWarning : Theme.tintPositive
            border.width: 1
            border.color: maintenanceService.rebootRequired
                ? Qt.rgba(Theme.statusWarning.r, Theme.statusWarning.g, Theme.statusWarning.b, 0.25)
                : Qt.rgba(Theme.statusPositive.r, Theme.statusPositive.g, Theme.statusPositive.b, 0.22)

            RowLayout {
                id: rebootRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 22
                spacing: 18

                Rectangle {
                    Layout.preferredWidth: 46
                    Layout.preferredHeight: 46
                    radius: 13
                    color: Theme.bgCanvas

                    ThemedIcon {
                        anchors.centerIn: parent
                        source: Theme.iconUrl(maintenanceService.rebootRequired ? "power" : "check")
                        iconSize: 24
                        color: maintenanceService.rebootRequired ? Theme.statusWarning : Theme.statusPositive
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Text {
                        text: root.confirmReboot
                            ? "Reboot this computer now?"
                            : (maintenanceService.rebootRequired
                                ? "Restart required to use the new kernel"
                                : "No reboot required")
                        font.pixelSize: 18
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }

                    Text {
                        text: root.confirmReboot
                            ? "Make sure all open documents and work are saved before confirming."
                            : (maintenanceService.rebootRequired
                                ? "Running kernel " + maintenanceService.runningKernel + " was replaced on disk. Save your work before restarting."
                                : "Your running kernel (" + maintenanceService.runningKernel + ") matches the installed kernel modules.")
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        font.pixelSize: 13
                        color: Theme.textSecondary
                    }
                }

                RowLayout {
                    visible: maintenanceService.rebootRequired
                    spacing: 10

                    PillButton {
                        text: root.confirmReboot ? "Cancel" : "Restart later"
                        variant: "secondary"
                        onClicked: {
                            if (root.confirmReboot) root.confirmReboot = false
                            else root.navigate(0)
                        }
                    }
                    PillButton {
                        text: root.confirmReboot ? "Confirm reboot" : "Restart now"
                        variant: "warning"
                        onClicked: {
                            if (!root.confirmReboot) {
                                root.confirmReboot = true
                            } else {
                                maintenanceService.requestReboot()
                            }
                        }
                    }
                }
            }
        }

        // Background services section
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10

            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: "Background services"
                    Layout.fillWidth: true
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                PillButton {
                    visible: maintenanceService.servicesScanned && maintenanceService.serviceCount > 0
                    text: root.allServicesSelected() ? "Deselect all" : "Select all"
                    variant: "chip"
                    heightPx: 34
                    onClicked: root.setAllServices(!root.allServicesSelected())
                }

                PillButton {
                    visible: maintenanceService.checkservicesInstalled
                    text: maintenanceService.servicesScanning ? "Scanning…" : (maintenanceService.servicesScanned ? "Scan again" : "Scan running services")
                    variant: "secondary"
                    heightPx: 34
                    enabled: !maintenanceService.servicesScanning && !ptyRunner.running
                    onClicked: maintenanceService.scanServicesWithElevation()
                }
            }

            InlineAlert {
                visible: maintenanceService.servicesScanError.length > 0
                iconName: "info"
                tone: "warning"
                message: maintenanceService.servicesScanError
            }

            EmptyState {
                visible: !maintenanceService.checkservicesInstalled
                iconName: "info"
                iconTone: "warning"
                title: "checkservices utility not installed"
                subtitle: "Install checkservices (optional) to detect background services using older libraries after an upgrade."
            }

            EmptyState {
                visible: maintenanceService.checkservicesInstalled && !maintenanceService.servicesScanned && !maintenanceService.servicesScanning
                iconName: "shield"
                iconTone: "info"
                title: "Scan requires administrator permission"
                subtitle: "Click 'Scan running services' above to check for outdated daemons (uses Polkit prompt)."
            }

            EmptyState {
                visible: maintenanceService.servicesScanned && maintenanceService.serviceCount === 0
                iconName: "check"
                iconTone: "positive"
                title: "All background services look current"
                subtitle: "No running services were flagged as needing a post-upgrade restart."
            }

            Rectangle {
                visible: maintenanceService.servicesScanned && maintenanceService.serviceCount > 0
                Layout.fillWidth: true
                implicitHeight: svcCol.implicitHeight + 16
                radius: Theme.cardRadius
                color: Theme.bgSurface
                border.width: Theme.isDark ? 0 : 1
                border.color: Theme.borderSubtle

                ColumnLayout {
                    id: svcCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 8
                    spacing: 0

                    Repeater {
                        model: maintenanceService.servicesList

                        Item {
                            Layout.fillWidth: true
                            implicitHeight: 68
                            readonly property bool isChecked: root.selectedServices[modelData.name] === true

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 14
                                spacing: 14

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

                                Rectangle {
                                    Layout.preferredWidth: 38
                                    Layout.preferredHeight: 38
                                    radius: 10
                                    color: Theme.toneTint(modelData.iconTone || "info")

                                    ThemedIcon {
                                        anchors.centerIn: parent
                                        source: Theme.iconUrl(modelData.iconName || "activity")
                                        iconSize: 18
                                        color: Theme.toneColor(modelData.iconTone || "info")
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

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
                                }

                                SourceBadge { label: modelData.status }
                            }

                            Rectangle {
                                visible: index < maintenanceService.serviceCount - 1
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                height: 1
                                color: Theme.borderSubtle
                                opacity: 0.65
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.toggleService(modelData.name)
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 12
                        readonly property var chosen: root.selectedList()

                        Text {
                            text: parent.chosen.length + " of " + maintenanceService.serviceCount + " selected"
                            Layout.fillWidth: true
                            font.pixelSize: 13
                            color: Theme.textTertiary
                        }

                        PillButton {
                            text: root.allServicesSelected() ? "Deselect all" : "Select all"
                            variant: "subtle"
                            heightPx: 32
                            onClicked: root.setAllServices(!root.allServicesSelected())
                        }

                        PillButton {
                            text: "Restart selected"
                            variant: "primary"
                            heightPx: 36
                            enabled: !ptyRunner.running && parent.chosen.length > 0
                            onClicked: {
                                ptyRunner.startRestartServices(parent.chosen)
                                root.navigate(7)
                            }
                        }
                    }
                }
            }
        }

        // Bonus detected tool card: Snapper
        EmptyState {
            visible: maintenanceService.snapperInstalled
            iconName: "clock"
            iconTone: "teal"
            title: "Snapper detected on this system"
            subtitle: "Pre-update Btrfs snapshot status & reminders are planned for Phase 3."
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
                text: "Restarting your computer also restarts all background services."
                Layout.fillWidth: true
                font.pixelSize: 13
                color: Theme.textTertiary
            }

            PillButton {
                text: "Finish"
                variant: "primary"
                onClicked: root.navigate(0)
            }
        }
    }
    }
}
