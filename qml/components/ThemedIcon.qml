// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Patchwing

Item {
    id: root

    property url source: ""
    property color color: Theme.textPrimary
    property int iconSize: 20

    readonly property string iconName: {
        var s = String(root.source)
        var slash = s.lastIndexOf("/")
        var base = slash >= 0 ? s.substring(slash + 1) : s
        var q = base.indexOf("?")
        if (q >= 0) base = base.substring(0, q)
        return base.endsWith(".svg") ? base.substring(0, base.length - 4) : base
    }

    readonly property string colorHex: String(root.color).replace("#", "")

    implicitWidth: iconSize
    implicitHeight: iconSize

    Image {
        anchors.fill: parent
        source: root.iconName.length > 0
            ? ("image://svgicon/" + root.iconName + "/" + root.colorHex)
            : ""
        sourceSize: Qt.size(Math.max(root.iconSize, Math.ceil(root.width)) * 2,
                            Math.max(root.iconSize, Math.ceil(root.height)) * 2)
        fillMode: Image.PreserveAspectFit
        smooth: true
        cache: true
    }
}
