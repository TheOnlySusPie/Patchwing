// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property string iconName: "check"
    property string iconTone: "positive"
    property string title: ""
    property string subtitle: ""

    Layout.fillWidth: true
    implicitHeight: 74
    radius: Theme.cardRadius
    color: Theme.bgSurface
    border.width: Theme.isDark ? 0 : 1
    border.color: Theme.borderSubtle

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        spacing: 14

        Rectangle {
            Layout.preferredWidth: 38
            Layout.preferredHeight: 38
            radius: 19
            color: Theme.toneTint(root.iconTone)

            ThemedIcon {
                anchors.centerIn: parent
                source: Theme.iconUrl(root.iconName)
                iconSize: 20
                color: Theme.toneColor(root.iconTone)
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                text: root.title
                Layout.fillWidth: true
                font.pixelSize: 15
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
    }
}
