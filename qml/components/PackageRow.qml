// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property string name: ""
    property string description: ""
    property string oldVersion: ""
    property string newVersion: ""
    property string source: "Arch"
    property string iconName: "package"
    property string iconTone: "info"
    property string downloadSizeText: ""
    property bool important: false
    property bool showVersions: true

    signal clicked()

    Layout.fillWidth: true
    implicitHeight: 68
    radius: Theme.cardRadius
    color: mouse.containsMouse ? Theme.bgSurfaceRaised : Theme.bgSurface
    border.width: Theme.isDark ? 0 : 1
    border.color: Theme.borderSubtle

    Behavior on color { ColorAnimation { duration: 120 } }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 14

        Rectangle {
            Layout.preferredWidth: 40
            Layout.preferredHeight: 40
            radius: 11
            color: Theme.toneTint(root.iconTone)

            ThemedIcon {
                anchors.centerIn: parent
                source: Theme.iconUrl(root.iconName)
                iconSize: 22
                color: Theme.toneColor(root.iconTone)
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                text: root.name
                Layout.fillWidth: true
                elide: Text.ElideRight
                font.pixelSize: 15
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Text {
                text: root.description
                Layout.fillWidth: true
                elide: Text.ElideRight
                font.pixelSize: 13
                color: Theme.textSecondary
            }
        }

        RowLayout {
            visible: root.showVersions && root.newVersion.length > 0
            spacing: 6

            Text {
                visible: root.oldVersion.length > 0
                text: root.oldVersion
                font.family: Theme.monoFamily
                font.pixelSize: 12
                color: Theme.textTertiary
            }

            Text {
                visible: root.oldVersion.length > 0
                text: "→"
                font.pixelSize: 12
                color: Theme.textTertiary
            }

            Text {
                text: root.newVersion
                font.family: Theme.monoFamily
                font.pixelSize: 12
                font.weight: Font.Medium
                color: Theme.textPrimary
            }
        }

        Text {
            visible: root.downloadSizeText.length > 0
            text: root.downloadSizeText
            Layout.preferredWidth: 62
            horizontalAlignment: Text.AlignRight
            font.pixelSize: 12
            color: Theme.textTertiary
        }

        RowLayout {
            spacing: 6
            Layout.alignment: Qt.AlignVCenter

            SourceBadge { label: root.source }
            SourceBadge { visible: root.important; label: "Important" }
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
