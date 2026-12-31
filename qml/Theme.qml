// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

QtObject {
    id: theme

    // Dynamic semantic colors backed by ThemeBridge (KF6::ColorScheme / QPalette)
    readonly property bool isDark: themeBridge.isDark
    readonly property string activeSource: themeBridge.activeSource

    readonly property color bgSidebar: themeBridge.bgSidebar
    readonly property color bgCanvas: themeBridge.bgCanvas
    readonly property color bgSurface: themeBridge.bgSurface
    readonly property color bgSurfaceRaised: themeBridge.bgSurfaceRaised
    readonly property color bgNavActive: themeBridge.bgNavActive
    readonly property color borderSubtle: themeBridge.borderSubtle

    readonly property color accentPrimary: themeBridge.accentPrimary
    readonly property color accentOnPrimary: themeBridge.accentOnPrimary
    readonly property color accentTint: themeBridge.accentTint

    readonly property color heroStart: themeBridge.heroStart
    readonly property color heroMiddle: themeBridge.heroMiddle
    readonly property color heroEnd: themeBridge.heroEnd
    readonly property color heroLines: themeBridge.heroLines
    readonly property color heroTitle: themeBridge.heroTitle
    readonly property color heroBody: themeBridge.heroBody

    readonly property color heroWarnStart: themeBridge.heroWarnStart
    readonly property color heroWarnMiddle: themeBridge.heroWarnMiddle
    readonly property color heroWarnEnd: themeBridge.heroWarnEnd

    readonly property color textPrimary: themeBridge.textPrimary
    readonly property color textSecondary: themeBridge.textSecondary
    readonly property color textTertiary: themeBridge.textTertiary

    readonly property color statusPositive: themeBridge.statusPositive
    readonly property color statusWarning: themeBridge.statusWarning
    readonly property color statusError: themeBridge.statusError
    readonly property color statusInfo: themeBridge.statusInfo
    readonly property color statusTeal: themeBridge.statusTeal
    readonly property color statusCyan: themeBridge.statusCyan

    readonly property color tintPositive: themeBridge.tintPositive
    readonly property color tintWarning: themeBridge.tintWarning
    readonly property color tintError: themeBridge.tintError
    readonly property color tintInfo: themeBridge.tintInfo
    readonly property color tintTeal: themeBridge.tintTeal
    readonly property color tintCyan: themeBridge.tintCyan

    readonly property color terminalBg: themeBridge.terminalBg
    readonly property color terminalText: themeBridge.terminalText

    // Geometry & spacing tokens matching Figma Variables
    readonly property int sidebarWidth: 228
    readonly property int contentPadX: 28
    readonly property int contentPadY: 22
    readonly property int sectionGap: 18
    readonly property int gridGap: 14

    readonly property int heroRadius: 18
    readonly property int cardRadius: 13
    readonly property int alertRadius: 12
    readonly property int navRadius: 10
    readonly property int pillRadius: 999

    readonly property string monoFamily: "JetBrains Mono"

    function toneColor(tone) {
        switch (tone) {
        case "teal":     return statusTeal
        case "info":     return statusInfo
        case "positive": return statusPositive
        case "warning":  return statusWarning
        case "error":    return statusError
        case "cyan":     return statusCyan
        case "accent":   return accentPrimary
        default:         return textSecondary
        }
    }

    function toneTint(tone) {
        switch (tone) {
        case "teal":     return tintTeal
        case "info":     return tintInfo
        case "positive": return tintPositive
        case "warning":  return tintWarning
        case "error":    return tintError
        case "cyan":     return tintCyan
        case "accent":   return accentTint
        default:         return bgSurfaceRaised
        }
    }

    function iconUrl(name) {
        return "qrc:/qt/qml/Patchwing/assets/icons/" + name + ".svg"
    }
}
