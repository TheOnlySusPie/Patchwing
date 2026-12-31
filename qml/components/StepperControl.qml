// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property int value: 0
    property string suffix: ""
    property bool editable: true
    property int minValue: 0
    property int maxValue: 999

    signal valueEdited(int newValue)

    height: 30
    implicitWidth: row.implicitWidth + 16
    radius: Theme.pillRadius
    color: Theme.bgSurfaceRaised
    border.width: 1
    border.color: Theme.borderSubtle

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 8

        Item {
            visible: root.editable
            implicitWidth: 20
            implicitHeight: 20
            opacity: root.value > root.minValue ? 1.0 : 0.35

            Text {
                anchors.centerIn: parent
                text: "−"
                font.pixelSize: 15
                color: decMouse.containsMouse ? Theme.accentPrimary : Theme.textSecondary
            }
            MouseArea {
                id: decMouse
                anchors.fill: parent
                hoverEnabled: true
                enabled: root.value > root.minValue
                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: root.valueEdited(Math.max(root.minValue, root.value - 1))
            }
        }

        Text {
            text: String(root.value) + (root.suffix.length > 0 ? " " + root.suffix : "")
            font.pixelSize: 13
            font.weight: Font.Medium
            color: Theme.textPrimary
        }

        Item {
            visible: root.editable
            implicitWidth: 20
            implicitHeight: 20
            opacity: root.value < root.maxValue ? 1.0 : 0.35

            Text {
                anchors.centerIn: parent
                text: "+"
                font.pixelSize: 15
                color: incMouse.containsMouse ? Theme.accentPrimary : Theme.textSecondary
            }
            MouseArea {
                id: incMouse
                anchors.fill: parent
                hoverEnabled: true
                enabled: root.value < root.maxValue
                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: root.valueEdited(Math.min(root.maxValue, root.value + 1))
            }
        }
    }
}
