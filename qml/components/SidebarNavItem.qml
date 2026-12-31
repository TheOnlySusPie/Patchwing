// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property string text: ""
    property string iconName: "home"
    property bool active: false
    property int badgeCount: 0
    property bool accentBadge: false
    property bool attentionDot: false

    signal clicked()

    Layout.fillWidth: true
    height: 46
    radius: Theme.navRadius
    color: root.active
        ? Theme.bgNavActive
        : (mouse.containsMouse ? Qt.rgba(Theme.textPrimary.r, Theme.textPrimary.g, Theme.textPrimary.b, 0.06) : "transparent")

    Behavior on color { ColorAnimation { duration: 120 } }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: root.attentionDot ? 18 : 12
        spacing: 12

        ThemedIcon {
            source: Theme.iconUrl(root.iconName)
            iconSize: 20
            color: root.active ? Theme.accentPrimary : Theme.textSecondary
            Layout.preferredWidth: 20
            Layout.preferredHeight: 20
        }

        Text {
            text: root.text
            Layout.fillWidth: true
            elide: Text.ElideRight
            font.pixelSize: 15
            font.weight: root.active ? Font.DemiBold : Font.Medium
            color: root.active ? Theme.accentPrimary : Theme.textPrimary
        }

        Rectangle {
            visible: root.badgeCount > 0
            height: 21
            implicitWidth: Math.max(24, countText.implicitWidth + 14)
            radius: Theme.pillRadius
            color: root.accentBadge ? Theme.accentPrimary : Theme.bgSurfaceRaised

            Text {
                id: countText
                anchors.centerIn: parent
                text: String(root.badgeCount)
                font.pixelSize: 12
                font.weight: Font.DemiBold
                color: root.accentBadge ? Theme.accentOnPrimary : Theme.textPrimary
            }
        }

        Rectangle {
            visible: root.attentionDot && root.badgeCount === 0
            width: 8
            height: 8
            radius: 4
            color: Theme.statusWarning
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
