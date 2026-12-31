// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property string mode: "ready" // "ready", "upToDate", "reboot", "checking"
    property string headline: ""
    property string subtitle: ""
    property string actionText: ""
    property bool actionEnabled: true

    signal actionClicked()

    readonly property bool isWarn: mode === "reboot"

    Layout.fillWidth: true
    implicitHeight: 176
    radius: Theme.heroRadius
    clip: true

    gradient: Gradient {
        orientation: Gradient.Horizontal
        GradientStop { position: 0.0; color: root.isWarn ? Theme.heroWarnStart : Theme.heroStart }
        GradientStop { position: 0.5; color: root.isWarn ? Theme.heroWarnMiddle : Theme.heroMiddle }
        GradientStop { position: 1.0; color: root.isWarn ? Theme.heroWarnEnd : Theme.heroEnd }
    }

    // Subtle contour wave overlay tinted dynamically to match OS accent.
    ThemedIcon {
        source: "qrc:/qt/qml/Patchwing/assets/signal-contours.svg"
        width: 600
        height: 263
        anchors.right: parent.right
        anchors.rightMargin: -28
        anchors.top: parent.top
        anchors.topMargin: 16
        color: Theme.heroLines
        opacity: Theme.isDark ? 0.42 : 0.34
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 28
        anchors.rightMargin: root.width < 660 ? 28 : 56
        spacing: 16

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 16

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 5

                Text {
                    text: root.headline
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.pixelSize: 30
                    font.weight: Font.Bold
                    font.letterSpacing: -0.7
                    color: Theme.heroTitle
                }

                Text {
                    text: root.subtitle
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    font.pixelSize: 14
                    color: Theme.heroBody
                }
            }

            PillButton {
                visible: root.actionText.length > 0
                text: root.actionText
                enabled: root.actionEnabled
                variant: root.isWarn ? "warning" : (root.mode === "upToDate" ? "secondary" : "primary")
                onClicked: root.actionClicked()
            }
        }

        // Subtle backing circle only on warning/amber banners so the warm wing stays crisp.
        Item {
            Layout.preferredWidth: root.width < 660 ? 104 : 135
            Layout.preferredHeight: root.width < 660 ? 104 : 135
            Layout.alignment: Qt.AlignVCenter

            Rectangle {
                visible: root.isWarn
                anchors.fill: parent
                anchors.margins: -6
                radius: width / 2
                color: Qt.rgba(0.09, 0.09, 0.14, Theme.isDark ? 0.24 : 0.10)
            }

            Image {
                anchors.fill: parent
                source: "qrc:/qt/qml/Patchwing/assets/patchwing-logo.svg"
                sourceSize: Qt.size(270, 270)
                fillMode: Image.PreserveAspectFit
                smooth: true
            }
        }
    }
}
