// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

ColumnLayout {
    id: root

    signal navigate(int pageIndex)

    property string pendingRemovePath: ""

    spacing: 16

    RowLayout {
        Layout.fillWidth: true

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                text: "Config files"
                font.pixelSize: 28
                font.weight: Font.Bold
                font.letterSpacing: -0.6
                color: Theme.textPrimary
            }

            Text {
                text: maintenanceService.configFileCount === 0
                    ? "No .pacnew or .pacsave files need attention right now."
                    : maintenanceService.configFileCount + " configuration change(s) to review"
                font.pixelSize: 14
                color: Theme.textSecondary
            }
        }

        Item { Layout.fillWidth: true }

        PillButton {
            Layout.alignment: Qt.AlignVCenter
            text: "Open /etc folder"
            variant: "secondary"
            heightPx: 36
            onClicked: maintenanceService.openConfigFolder()
        }
    }

    InlineAlert {
        iconName: "shield"
        tone: "accent"
        message: "Your custom settings were kept safe — packages save new defaults as .pacnew files instead of overwriting yours."
    }

    ListView {
        id: list
        visible: maintenanceService.configFileCount > 0
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.rightMargin: -18
        clip: true
        spacing: 12
        model: maintenanceService.configFiles

        ScrollBar.vertical: SlimScrollBar {
            parent: list
            x: list.width - width
            y: 0
            height: list.height
        }

        delegate: Rectangle {
            width: Math.max(0, list.width - 18)
            implicitHeight: col.implicitHeight + 32
            radius: Theme.cardRadius
            color: Theme.bgSurface
            border.width: Theme.isDark ? 0 : 1
            border.color: Theme.borderSubtle

            ColumnLayout {
                id: col
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 18
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    ThemedIcon {
                        source: Theme.iconUrl("files")
                        iconSize: 20
                        color: Theme.accentPrimary
                    }

                    Text {
                        text: modelData.path
                        font.family: Theme.monoFamily
                        font.pixelSize: 14
                        font.weight: Font.Medium
                        color: Theme.textPrimary
                    }

                    SourceBadge { label: modelData.kind }

                    Item { Layout.fillWidth: true }
                }

                Text {
                    text: modelData.kind === ".pacnew"
                        ? "The updated package includes a new default configuration. Your current settings are still active."
                        : "Your previous configuration was saved when the package was removed. You can reuse it or remove the backup."
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.pixelSize: 13
                    color: Theme.textSecondary
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    spacing: 8

                    Text {
                        visible: root.pendingRemovePath === modelData.fullPath
                        text: "Remove " + modelData.fullPath + "?"
                        font.pixelSize: 13
                        color: Theme.statusWarning
                    }

                    Item { Layout.fillWidth: true }

                    PillButton {
                        text: "View diff"
                        variant: "secondary"
                        heightPx: 36
                        onClicked: maintenanceService.openConfigDiff(modelData.path, modelData.fullPath)
                    }
                    PillButton {
                        text: root.pendingRemovePath === modelData.fullPath ? "Cancel" : (modelData.kind === ".pacnew" ? "Keep mine" : "Remove backup")
                        variant: "secondary"
                        heightPx: 36
                        onClicked: {
                            if (root.pendingRemovePath === modelData.fullPath) {
                                root.pendingRemovePath = ""
                            } else {
                                root.pendingRemovePath = modelData.fullPath
                            }
                        }
                    }
                    PillButton {
                        visible: root.pendingRemovePath === modelData.fullPath
                        text: "Confirm delete"
                        variant: "warning"
                        heightPx: 36
                        enabled: !ptyRunner.running
                        onClicked: {
                            var target = modelData.fullPath
                            root.pendingRemovePath = ""
                            ptyRunner.startKeepCurrentConfig(target)
                            root.navigate(7)
                        }
                    }
                }
            }
        }
    }

    EmptyState {
        visible: maintenanceService.configFileCount === 0
        iconName: "check"
        iconTone: "positive"
        title: "All config files are up to date"
        subtitle: "No pending .pacnew or .pacsave files were detected by pacdiff."
    }

    Item { Layout.fillHeight: maintenanceService.configFileCount === 0 }

    RowLayout {
        Layout.fillWidth: true

        ThemedIcon {
            source: Theme.iconUrl("info")
            iconSize: 16
            color: Theme.textTertiary
        }

        Text {
            text: "Reviewing these changes is optional."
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
