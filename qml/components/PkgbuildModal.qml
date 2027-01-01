// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

Item {
    id: root

    property bool open: false
    property var packages: []
    property int activeIndex: 0
    property string viewMode: "pkgbuild" // "pkgbuild" | "diff"
    property string declineLabel: "Skip package"
    property string content: ""
    property string diffContent: ""

    readonly property string activePackage: (packages && packages.length > activeIndex)
        ? packages[activeIndex]
        : ""

    signal loadRequested(string pkgName)
    signal continueBuild()
    signal declinePackage()
    signal abortUpdate()

    visible: open
    anchors.fill: parent
    z: 100

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.60)

        MouseArea {
            anchors.fill: parent
            onClicked: {} // backdrop captures clicks
        }
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(860, parent.width - 72)
        height: Math.min(650, parent.height - 72)
        radius: Theme.heroRadius
        color: Theme.bgSurface
        border.width: 1
        border.color: Theme.borderSubtle

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 22
            spacing: 14

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Rectangle {
                    Layout.preferredWidth: 40
                    Layout.preferredHeight: 40
                    radius: 11
                    color: Theme.tintWarning

                    ThemedIcon {
                        anchors.centerIn: parent
                        source: Theme.iconUrl("files")
                        iconSize: 20
                        color: Theme.statusWarning
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: root.activePackage.length > 0
                            ? "PKGBUILD — " + root.activePackage
                            : "PKGBUILD review"
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font.pixelSize: 17
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }

                    Text {
                        text: "Read-only preview of the AUR build script before anything compiles."
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font.pixelSize: 13
                        color: Theme.textSecondary
                    }
                }

                PillButton {
                    text: "Close"
                    variant: "secondary"
                    heightPx: 32
                    onClicked: root.open = false
                }
            }

            // Package switcher (when >1 AUR package) + PKGBUILD / Diff toggle
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                RowLayout {
                    visible: root.packages && root.packages.length > 1
                    spacing: 6

                    Repeater {
                        model: root.packages
                        PillButton {
                            text: modelData
                            variant: "chip"
                            active: root.activeIndex === index
                            onClicked: {
                                root.activeIndex = index
                                root.loadRequested(modelData)
                            }
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                PillButton {
                    visible: root.diffContent.length > 0
                    text: "PKGBUILD"
                    variant: "chip"
                    active: root.viewMode === "pkgbuild"
                    onClicked: root.viewMode = "pkgbuild"
                }
                PillButton {
                    visible: root.diffContent.length > 0
                    text: "Recent changes"
                    variant: "chip"
                    active: root.viewMode === "diff"
                    onClicked: root.viewMode = "diff"
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 12
                color: Theme.terminalBg
                border.width: 1
                border.color: Theme.borderSubtle
                clip: true

                ScrollView {
                    id: pkgbuildScroll
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 4
                    anchors.topMargin: 14
                    anchors.bottomMargin: 14
                    rightPadding: 14
                    clip: true
                    contentWidth: availableWidth

                    ScrollBar.vertical: SlimScrollBar {
                        parent: pkgbuildScroll
                        x: pkgbuildScroll.width - width
                        y: pkgbuildScroll.topPadding
                        height: pkgbuildScroll.availableHeight
                    }

                    TextArea {
                        readOnly: true
                        selectByMouse: true
                        wrapMode: TextEdit.NoWrap
                        text: {
                            var body = root.viewMode === "diff" && root.diffContent.length > 0
                                ? root.diffContent
                                : root.content
                            return body.length > 0
                                ? body
                                : "Could not locate a cached PKGBUILD file locally."
                        }
                        font.family: Theme.monoFamily
                        font.pixelSize: 12
                        color: Theme.terminalText
                        background: null
                        padding: 0
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                PillButton {
                    text: "Abort update"
                    variant: "secondary"
                    onClicked: {
                        root.open = false
                        root.abortUpdate()
                    }
                }

                Item { Layout.fillWidth: true }

                PillButton {
                    text: root.declineLabel
                    variant: "secondary"
                    onClicked: {
                        root.open = false
                        root.declinePackage()
                    }
                }

                PillButton {
                    text: "Looks safe — continue"
                    variant: "primary"
                    onClicked: {
                        root.open = false
                        root.continueBuild()
                    }
                }
            }
        }
    }
}
