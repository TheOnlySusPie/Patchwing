// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Item {
    id: root

    property string title: ""
    property string description: ""
    property bool showDivider: true
    default property alias control: controlSlot.data

    Layout.fillWidth: true
    implicitHeight: description.length > 0 ? 64 : 52

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        spacing: 16

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                text: root.title
                Layout.fillWidth: true
                font.pixelSize: 14
                font.weight: Font.Medium
                color: Theme.textPrimary
            }

            Text {
                visible: root.description.length > 0
                text: root.description
                Layout.fillWidth: true
                elide: Text.ElideRight
                font.pixelSize: 13
                color: Theme.textSecondary
            }
        }

        RowLayout {
            id: controlSlot
            spacing: 8
        }
    }

    Rectangle {
        visible: root.showDivider
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        height: 1
        color: Theme.borderSubtle
        opacity: 0.65
    }
}
