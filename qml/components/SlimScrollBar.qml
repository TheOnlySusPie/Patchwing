// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import Patchwing

ScrollBar {
    id: control

    policy: ScrollBar.AsNeeded
    orientation: Qt.Vertical
    hoverEnabled: true
    implicitWidth: 8
    leftPadding: 1
    rightPadding: 1
    topPadding: 4
    bottomPadding: 4
    minimumSize: 0.08
    z: 10
    visible: control.policy !== ScrollBar.AlwaysOff && control.size < 1.0

    background: null

    contentItem: Item {
        implicitWidth: 6
        implicitHeight: 6

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: control.hovered || control.pressed ? 6 : 4
            radius: width / 2
            color: control.pressed
                ? Theme.accentPrimary
                : (control.hovered ? Theme.textSecondary : Theme.textTertiary)
            opacity: control.pressed
                ? 0.95
                : (control.hovered ? 0.78 : (control.active ? 0.52 : 0.28))

            Behavior on width { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
            Behavior on opacity { NumberAnimation { duration: 150 } }
            Behavior on color { ColorAnimation { duration: 120 } }
        }
    }
}
