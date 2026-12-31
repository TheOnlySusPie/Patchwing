// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Patchwing

Rectangle {
    id: root

    property string label: "Arch"
    property string tone: "" // optional override

    readonly property string resolvedTone: {
        if (tone.length > 0) return tone
        switch (label) {
        case "CachyOS":   return "teal"
        case "Arch":      return "info"
        case "AUR":       return "warning"
        case "Flatpak":   return "cyan"
        case "Important": return "warning"
        case "Running":   return "positive"
        case ".pacnew":   return "info"
        case ".pacsave":  return "warning"
        default:          return "info"
        }
    }

    height: 22
    implicitWidth: badgeText.implicitWidth + 18
    radius: Theme.pillRadius
    color: Theme.toneTint(resolvedTone)

    Text {
        id: badgeText
        anchors.centerIn: parent
        text: root.label
        font.pixelSize: 12
        font.weight: Font.DemiBold
        color: Theme.toneColor(root.resolvedTone)
    }
}
