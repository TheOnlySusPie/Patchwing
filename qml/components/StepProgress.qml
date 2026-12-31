// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

RowLayout {
    id: root

    property int currentStep: 2 // 1..4; pass 5 when all done

    readonly property var steps: [
        { num: 1, label: "News" },
        { num: 2, label: "Download & install" },
        { num: 3, label: "Cleanup" },
        { num: 4, label: "Reboot check" }
    ]

    Layout.fillWidth: true
    spacing: 12

    Repeater {
        model: root.steps

        RowLayout {
            Layout.fillWidth: index < root.steps.length - 1
            spacing: 10

            readonly property bool isDone: modelData.num < root.currentStep
            readonly property bool isActive: modelData.num === root.currentStep

            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: 14
                color: isDone
                    ? Theme.tintPositive
                    : (isActive ? Theme.accentPrimary : Theme.bgSurfaceRaised)
                border.width: (!isDone && !isActive) ? 1 : 0
                border.color: Theme.borderSubtle

                ThemedIcon {
                    visible: isDone
                    anchors.centerIn: parent
                    source: Theme.iconUrl("check")
                    iconSize: 14
                    color: Theme.statusPositive
                }

                Text {
                    visible: !isDone
                    anchors.centerIn: parent
                    text: String(modelData.num)
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: isActive ? Theme.accentOnPrimary : Theme.textSecondary
                }
            }

            Text {
                text: modelData.label
                font.pixelSize: 13
                font.weight: isActive ? Font.DemiBold : Font.Medium
                color: isDone
                    ? Theme.statusPositive
                    : (isActive ? Theme.textPrimary : Theme.textTertiary)
            }

            Rectangle {
                visible: index < root.steps.length - 1
                Layout.fillWidth: true
                Layout.minimumWidth: 18
                height: 2
                radius: 1
                color: modelData.num < root.currentStep ? Theme.accentPrimary : Theme.borderSubtle
                opacity: modelData.num < root.currentStep ? 0.85 : 0.7
            }
        }
    }
}
