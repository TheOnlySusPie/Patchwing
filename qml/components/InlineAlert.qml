// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property string iconName: "news"
    property string message: ""
    property string actionText: ""
    property string tone: "accent" // "accent", "warning", "error", "info"

    signal actionClicked()

    Layout.fillWidth: true
    implicitHeight: 54
    radius: Theme.alertRadius
    color: tone === "accent" ? Theme.accentTint : Theme.toneTint(tone)
    border.width: Theme.isDark ? 0 : 1
    border.color: Theme.borderSubtle

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 14
        spacing: 12

        ThemedIcon {
            source: Theme.iconUrl(root.iconName)
            iconSize: 20
            color: tone === "accent" ? Theme.accentPrimary : Theme.toneColor(tone)
            Layout.preferredWidth: 20
            Layout.preferredHeight: 20
        }

        Text {
            text: root.message
            Layout.fillWidth: true
            elide: Text.ElideRight
            font.pixelSize: 14
            font.weight: Font.Medium
            color: Theme.textPrimary
        }

        PillButton {
            visible: root.actionText.length > 0
            text: root.actionText
            variant: "subtle"
            onClicked: root.actionClicked()
        }
    }
}
