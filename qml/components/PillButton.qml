// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Patchwing

Item {
    id: root

    property string text: ""
    property string variant: "primary" // "primary", "secondary", "warning", "subtle", "chip"
    property bool active: false
    property int heightPx: variant === "subtle" || variant === "chip" ? 30 : 40
    property int horizontalPadding: variant === "subtle" || variant === "chip" ? 14 : 20
    property int fontSize: variant === "subtle" || variant === "chip" ? 12 : 14

    signal clicked()

    implicitHeight: heightPx
    implicitWidth: Math.max(heightPx, label.implicitWidth + horizontalPadding * 2)
    opacity: enabled ? 1.0 : 0.48

    Rectangle {
        id: bg
        anchors.fill: parent
        radius: Theme.pillRadius
        border.width: (variant === "secondary" && !mouse.containsMouse) ? 1 : 0
        border.color: Theme.borderSubtle
        color: {
            if (variant === "primary" || (variant === "chip" && active)) {
                return mouse.pressed ? Qt.darker(Theme.accentPrimary, 1.12)
                     : mouse.containsMouse ? Qt.lighter(Theme.accentPrimary, 1.06)
                     : Theme.accentPrimary
            }
            if (variant === "warning") {
                return mouse.pressed ? Qt.darker(Theme.statusWarning, 1.12)
                     : mouse.containsMouse ? Qt.lighter(Theme.statusWarning, 1.06)
                     : Theme.statusWarning
            }
            if (variant === "subtle") {
                return mouse.pressed ? Theme.bgNavActive
                     : mouse.containsMouse ? Theme.bgSurfaceRaised
                     : Theme.bgSurface
            }
            if (variant === "chip") {
                return mouse.containsMouse ? Theme.bgSurfaceRaised : Theme.bgSurface
            }
            return mouse.pressed ? Theme.bgNavActive
                 : mouse.containsMouse ? Theme.bgSurfaceRaised
                 : Theme.bgSurface
        }

        Behavior on color { ColorAnimation { duration: 120 } }
    }

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        font.pixelSize: root.fontSize
        font.weight: Font.DemiBold
        color: {
            if (variant === "primary" || (variant === "chip" && active)) return Theme.accentOnPrimary
            if (variant === "warning") return "#181825"
            if (variant === "subtle") return Theme.accentPrimary
            return Theme.textPrimary
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: root.enabled
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
}
