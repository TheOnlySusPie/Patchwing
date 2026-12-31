// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property string name: ""
    property string description: ""
    property string source: "Arch"
    property string iconName: "package"
    property string iconTone: "info"
    property bool important: false

    signal clicked()

    implicitHeight: 104
    radius: Theme.cardRadius
    color: mouse.containsMouse ? Theme.bgSurfaceRaised : Theme.bgSurface
    border.width: Theme.isDark ? 0 : 1
    border.color: Theme.borderSubtle

    Behavior on color { ColorAnimation { duration: 120 } }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 13

        Rectangle {
            Layout.preferredWidth: 42
            Layout.preferredHeight: 42
            Layout.alignment: Qt.AlignTop
            radius: 12
            color: Theme.toneTint(root.iconTone)

            ThemedIcon {
                anchors.centerIn: parent
                source: Theme.iconUrl(root.iconName)
                iconSize: 24
                color: Theme.toneColor(root.iconTone)
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            spacing: 7

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: root.name
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    text: root.description
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    color: Theme.textSecondary
                }
            }

            RowLayout {
                spacing: 6

                SourceBadge { label: root.source }
                SourceBadge { visible: root.important; label: "Important" }
            }
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
