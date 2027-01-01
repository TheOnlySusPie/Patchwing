// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

ColumnLayout {
    id: root

    property int activeTab: 0 // 0=General, 1=Display, 2=Maintenance

    spacing: 16

    RowLayout {
        Layout.fillWidth: true

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                text: "Settings"
                font.pixelSize: 28
                font.weight: Font.Bold
                font.letterSpacing: -0.6
                color: Theme.textPrimary
            }

            Text {
                text: configManager.configExists
                    ? configManager.configPath
                    : "Using default settings (saving creates " + configManager.configPath + ")"
                font.pixelSize: 13
                color: Theme.textSecondary
            }
        }

        Item { Layout.fillWidth: true }

        PillButton {
            Layout.alignment: Qt.AlignVCenter
            text: "Open config file"
            variant: "secondary"
            heightPx: 36
            onClicked: configManager.openConfigFile()
        }
    }

    // Tab pills matching Figma
    RowLayout {
        spacing: 8

        Repeater {
            model: ["General", "Display & notifications", "Maintenance & advanced"]

            PillButton {
                text: modelData
                variant: "chip"
                active: root.activeTab === index
                onClicked: root.activeTab = index
            }
        }
    }

    ScrollView {
        id: settingsScroll
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.rightMargin: -18
        rightPadding: 18
        contentWidth: availableWidth
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: SlimScrollBar {
            parent: settingsScroll
            x: settingsScroll.width - width
            y: settingsScroll.topPadding
            height: settingsScroll.availableHeight
        }

        ColumnLayout {
            width: settingsScroll.availableWidth
            spacing: 16

            // TAB 0 — General
            ColumnLayout {
                visible: root.activeTab === 0
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Update sources"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: srcCol.implicitHeight
                    radius: Theme.cardRadius
                    color: Theme.bgSurface
                    border.width: Theme.isDark ? 0 : 1
                    border.color: Theme.borderSubtle

                    ColumnLayout {
                        id: srcCol
                        width: parent.width
                        spacing: 0

                        SettingsRow {
                            title: "Enable AUR support"
                            description: "Maps to NoAUR in arch-update.conf"
                            ToggleSwitch {
                                checked: !configManager.noAur
                                onToggled: function(v) { configManager.noAur = !v }
                            }
                        }
                        SettingsRow {
                            title: "AUR helper"
                            description: "Helper used for AUR queries and upgrades"
                            RowLayout {
                                spacing: 6
                                Repeater {
                                    model: ["paru", "yay", "pikaur"]
                                    PillButton {
                                        text: modelData
                                        variant: "chip"
                                        active: configManager.aurHelper === modelData
                                        onClicked: configManager.aurHelper = modelData
                                    }
                                }
                            }
                        }
                        SettingsRow {
                            title: "Enable Flatpak support"
                            description: "Maps to NoFlatpak in arch-update.conf"
                            ToggleSwitch {
                                checked: !configManager.noFlatpak
                                onToggled: function(v) { configManager.noFlatpak = !v }
                            }
                        }
                        SettingsRow {
                            title: "Check ALHP repositories"
                            description: "Maps to NoALHPCheck in arch-update.conf"
                            showDivider: false
                            ToggleSwitch {
                                checked: !configManager.noAlhpCheck
                                onToggled: function(v) { configManager.noAlhpCheck = !v }
                            }
                        }
                    }
                }

                Text {
                    text: "Appearance & updates"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                    Layout.topMargin: 6
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: appCol.implicitHeight
                    radius: Theme.cardRadius
                    color: Theme.bgSurface
                    border.width: Theme.isDark ? 0 : 1
                    border.color: Theme.borderSubtle

                    ColumnLayout {
                        id: appCol
                        width: parent.width
                        spacing: 0

                        SettingsRow {
                            title: "Appearance"
                            description: "Active theme source: " + Theme.activeSource

                            RowLayout {
                                spacing: 6
                                Repeater {
                                    model: [
                                        { id: "system", label: "Follow system" },
                                        { id: "dark",   label: "Dark" },
                                        { id: "light",  label: "Light" }
                                    ]
                                    PillButton {
                                        text: modelData.label
                                        variant: "chip"
                                        active: themeBridge.appearanceMode === modelData.id
                                        onClicked: themeBridge.appearanceMode = modelData.id
                                    }
                                }
                            }
                        }
                        SettingsRow {
                            title: "Always expand terminal output during updates"
                            description: "Saved in Patchwing UI preferences"
                            ToggleSwitch {
                                checked: configManager.alwaysShowTerminal
                                onToggled: function(v) { configManager.alwaysShowTerminal = v }
                            }
                        }
                        SettingsRow {
                            title: "Show Config files (.pacnew) in sidebar"
                            description: "Optional power-user view (disabled by default in CachyOS)"
                            ToggleSwitch {
                                checked: configManager.showConfigsPage
                                onToggled: function(v) { configManager.showConfigsPage = v }
                            }
                        }
                        SettingsRow {
                            title: "Update check timeout"
                            description: "Maps to UpdateCheckTimeout"
                            showDivider: false
                            StepperControl {
                                value: configManager.updateCheckTimeout
                                suffix: "s"
                                minValue: 5
                                maxValue: 300
                                onValueEdited: function(v) { configManager.updateCheckTimeout = v }
                            }
                        }
                    }
                }
            }

            // TAB 1 — Display & notifications
            ColumnLayout {
                visible: root.activeTab === 1
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Display"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: dispCol.implicitHeight
                    radius: Theme.cardRadius
                    color: Theme.bgSurface
                    border.width: Theme.isDark ? 0 : 1
                    border.color: Theme.borderSubtle

                    ColumnLayout {
                        id: dispCol
                        width: parent.width
                        spacing: 0

                        SettingsRow {
                            title: "Show version transitions"
                            description: "Maps to NoVersion in arch-update.conf"
                            ToggleSwitch {
                                checked: !configManager.noVersion
                                onToggled: function(v) { configManager.noVersion = !v }
                            }
                        }
                        SettingsRow {
                            title: "Highlighted packages"
                            description: "Space-separated packages tagged as Important"
                            Rectangle {
                                Layout.preferredWidth: 280
                                height: 32
                                radius: 8
                                color: Theme.bgCanvas
                                border.width: 1
                                border.color: hlInput.activeFocus ? Theme.accentPrimary : Theme.borderSubtle

                                TextInput {
                                    id: hlInput
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    verticalAlignment: TextInput.AlignVCenter
                                    font.family: Theme.monoFamily
                                    font.pixelSize: 12
                                    color: Theme.textPrimary
                                    clip: true
                                    selectByMouse: true
                                    text: configManager.highlightPackagesText
                                    onEditingFinished: configManager.highlightPackagesText = text
                                }
                            }
                        }
                        SettingsRow {
                            title: "Colorblind mode"
                            description: "Maps to ColorblindMode"
                            showDivider: false
                            ToggleSwitch {
                                checked: configManager.colorblindMode
                                onToggled: function(v) { configManager.colorblindMode = v }
                            }
                        }
                    }
                }

                Text {
                    text: "Notifications & system tray"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                    Layout.topMargin: 6
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: notifCol.implicitHeight
                    radius: Theme.cardRadius
                    color: Theme.bgSurface
                    border.width: Theme.isDark ? 0 : 1
                    border.color: Theme.borderSubtle

                    ColumnLayout {
                        id: notifCol
                        width: parent.width
                        spacing: 0

                        SettingsRow {
                            title: "Show tray icon"
                            description: systemTray.available
                                ? "Display Patchwing status icon in your panel (updates, important, reboot)"
                                : "No system tray detected in this desktop session"
                            ToggleSwitch {
                                checked: configManager.trayEnabled
                                enabled: systemTray.available
                                onToggled: function(v) { configManager.trayEnabled = v }
                            }
                        }
                        SettingsRow {
                            title: "Keep running in tray when closed"
                            description: "Hide the window to the panel instead of quitting"
                            ToggleSwitch {
                                checked: configManager.closeToTray
                                enabled: systemTray.available && configManager.trayEnabled
                                onToggled: function(v) { configManager.closeToTray = v }
                            }
                        }
                        SettingsRow {
                            title: "Background check interval"
                            description: "Minutes between automatic tray update checks (0 disables)"
                            StepperControl {
                                value: configManager.trayCheckIntervalMinutes
                                suffix: "min"
                                minValue: 0
                                maxValue: 1440
                                onValueEdited: function(v) { configManager.trayCheckIntervalMinutes = v }
                            }
                        }
                        SettingsRow {
                            title: "Desktop notifications"
                            description: "Maps to NoNotification"
                            ToggleSwitch {
                                checked: !configManager.noNotification
                                onToggled: function(v) { configManager.noNotification = !v }
                            }
                        }
                        SettingsRow {
                            title: "Tray icon style"
                            description: "Maps to TrayIconStyle"
                            RowLayout {
                                spacing: 6
                                Repeater {
                                    model: ["blue", "light", "dark"]
                                    PillButton {
                                        text: modelData
                                        variant: "chip"
                                        active: configManager.trayIconStyle === modelData
                                        onClicked: configManager.trayIconStyle = modelData
                                    }
                                }
                            }
                        }
                        SettingsRow {
                            title: "Show tray icon only when updates are available"
                            description: "Maps to ShowTrayWhenRelevant"
                            showDivider: false
                            ToggleSwitch {
                                checked: configManager.showTrayWhenRelevant
                                onToggled: function(v) { configManager.showTrayWhenRelevant = v }
                            }
                        }
                    }
                }
            }

            // TAB 2 — Maintenance & advanced
            ColumnLayout {
                visible: root.activeTab === 2
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Package cache"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: maintCacheCol.implicitHeight
                    radius: Theme.cardRadius
                    color: Theme.bgSurface
                    border.width: Theme.isDark ? 0 : 1
                    border.color: Theme.borderSubtle

                    ColumnLayout {
                        id: maintCacheCol
                        width: parent.width
                        spacing: 0

                        SettingsRow {
                            title: "Old versions to keep per installed package"
                            description: "Maps to KeepOldPackages"
                            StepperControl {
                                value: configManager.keepOldPackages
                                minValue: 0
                                maxValue: 20
                                onValueEdited: function(v) { configManager.keepOldPackages = v }
                            }
                        }
                        SettingsRow {
                            title: "Versions to keep for uninstalled packages"
                            description: "Maps to KeepUninstalledPackages"
                            StepperControl {
                                value: configManager.keepUninstalledPackages
                                minValue: 0
                                maxValue: 10
                                onValueEdited: function(v) { configManager.keepUninstalledPackages = v }
                            }
                        }
                        SettingsRow {
                            title: "Hide cached packages list"
                            description: "Maps to HideCachedPackagesList"
                            showDivider: false
                            ToggleSwitch {
                                checked: configManager.hideCachedPackagesList
                                onToggled: function(v) { configManager.hideCachedPackagesList = v }
                            }
                        }
                    }
                }

                Text {
                    text: "Advanced"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                    Layout.topMargin: 6
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: advCol.implicitHeight
                    radius: Theme.cardRadius
                    color: Theme.bgSurface
                    border.width: Theme.isDark ? 0 : 1
                    border.color: Theme.borderSubtle

                    ColumnLayout {
                        id: advCol
                        width: parent.width
                        spacing: 0

                        SettingsRow {
                            title: "Diff program"
                            description: "Used for comparing .pacnew config files (DiffProg)"
                            Rectangle {
                                Layout.preferredWidth: 200
                                height: 32
                                radius: 8
                                color: Theme.bgCanvas
                                border.width: 1
                                border.color: diffInput.activeFocus ? Theme.accentPrimary : Theme.borderSubtle

                                TextInput {
                                    id: diffInput
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    verticalAlignment: TextInput.AlignVCenter
                                    font.family: Theme.monoFamily
                                    font.pixelSize: 12
                                    color: Theme.textPrimary
                                    selectByMouse: true
                                    text: configManager.diffProg
                                    onEditingFinished: configManager.diffProg = text
                                }
                            }
                        }
                        SettingsRow {
                            title: "Privilege command"
                            description: "sudo uses --sudoloop (one prompt per update); pkexec uses native Polkit/biometric dialogs"
                            RowLayout {
                                spacing: 6
                                Repeater {
                                    model: ["sudo", "sudo-rs", "doas", "run0", "pkexec"]
                                    PillButton {
                                        text: modelData
                                        variant: "chip"
                                        active: configManager.privilegeCommand === modelData
                                        onClicked: configManager.privilegeCommand = modelData
                                    }
                                }
                            }
                        }
                        SettingsRow {
                            title: "News items to show"
                            description: "Maps to NewsNum"
                            StepperControl {
                                value: configManager.newsNum
                                minValue: 1
                                maxValue: 30
                                onValueEdited: function(v) { configManager.newsNum = v }
                            }
                        }
                        SettingsRow {
                            title: "News timeout"
                            description: "Maps to NewsTimeout"
                            showDivider: false
                            StepperControl {
                                value: configManager.newsTimeout
                                suffix: "s"
                                minValue: 1
                                maxValue: 120
                                onValueEdited: function(v) { configManager.newsTimeout = v }
                            }
                        }
                    }
                }
            }

            // About / legal disclaimer
            Text {
                text: "Patchwing is an unofficial, community-built updater GUI licensed under GPL-3.0-or-later. Not affiliated with CachyOS.  ·  Last recorded update: " + configManager.lastUpdateRunText
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                font.pixelSize: 12
                color: Theme.textTertiary
                Layout.topMargin: 4
            }

            Item { height: 8 }
        }
    }

    // Bottom action bar (matches Figma Settings footer!)
    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        Text {
            text: configManager.saveMessage.length > 0
                ? configManager.saveMessage
                : (configManager.dirty ? "Unsaved changes to arch-update.conf" : configManager.configPath)
            Layout.fillWidth: true
            elide: Text.ElideMiddle
            font.pixelSize: 13
            color: configManager.saveMessage.length > 0
                ? (configManager.saveSucceeded ? Theme.statusPositive : Theme.statusError)
                : (configManager.dirty ? Theme.statusWarning : Theme.textTertiary)
        }

        PillButton {
            text: "Restore defaults"
            variant: "secondary"
            heightPx: 36
            onClicked: configManager.resetDefaults()
        }

        PillButton {
            text: "Save changes"
            variant: "primary"
            heightPx: 36
            enabled: configManager.dirty
            onClicked: {
                if (configManager.save()) {
                    packageService.refresh()
                    newsService.refresh()
                    maintenanceService.refresh()
                }
            }
        }
    }
}
