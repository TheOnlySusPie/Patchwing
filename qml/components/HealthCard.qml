// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property string iconName: "box"
    property string iconTone: "info"

    signal clicked()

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
        spacing: 12

        ThemedIcon {
            source: Theme.iconUrl(root.iconName)
            iconSize: 22
            color: Theme.toneColor(root.iconTone)
            Layout.preferredWidth: 22
            Layout.preferredHeight: 22
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                text: root.title
                Layout.fillWidth: true
                elide: Text.ElideRight
                font.pixelSize: 14
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Text {
                text: root.subtitle
                Layout.fillWidth: true
                elide: Text.ElideRight
                font.pixelSize: 13
                color: Theme.textSecondary
            }
        }

        ThemedIcon {
            source: Theme.iconUrl("chevron-right")
            iconSize: 16
            color: Theme.textTertiary
            Layout.preferredWidth: 16
            Layout.preferredHeight: 16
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
