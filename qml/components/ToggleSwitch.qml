// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Patchwing

Item {
    id: root

    property bool checked: false

    signal toggled(bool checked)

    implicitWidth: 38
    implicitHeight: 22
    opacity: enabled ? 1.0 : 0.45

    Rectangle {
        anchors.fill: parent
        radius: 11
        color: root.checked ? Theme.accentPrimary : Theme.bgSurfaceRaised
        border.width: root.checked ? 0 : 1
        border.color: Theme.borderSubtle

        Behavior on color { ColorAnimation { duration: 140 } }

        Rectangle {
            width: 16
            height: 16
            radius: 8
            y: 3
            x: root.checked ? parent.width - width - 3 : 3
            color: root.checked ? Theme.accentOnPrimary : Theme.textSecondary

            Behavior on x { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.enabled
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.toggled(!root.checked)
    }
}
