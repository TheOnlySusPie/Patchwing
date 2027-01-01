// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

Rectangle {
    id: root

    property bool expanded: false
    property string logText: ""
    property int lineCount: 0
    property bool needsInput: false
    property string inputKind: ""
    property string inputDescription: ""
    property string inputPromptLine: ""
    property string inputPackage: ""
    property string inputDeclineLabel: "Skip"
    property bool hasPkgbuild: false

    property bool copiedRecently: false

    signal sendReply(string text)
    signal sendPassword(string password)
    signal openPkgbuildViewer()
    signal cancelRequested()
    signal toggleRequested()

    Layout.fillWidth: true
    implicitHeight: header.height + (expanded ? body.implicitHeight + 14 : 0)
    radius: Theme.cardRadius
    color: Theme.bgSurface
    border.width: 1
    border.color: needsInput
        ? Qt.rgba(Theme.statusWarning.r, Theme.statusWarning.g, Theme.statusWarning.b, 0.45)
        : Theme.borderSubtle

    Behavior on border.color { ColorAnimation { duration: 150 } }

    Timer {
        id: copiedTimer
        interval: 1500
        onTriggered: root.copiedRecently = false
    }

    onNeedsInputChanged: {
        if (needsInput) {
            if (inputKind === "password") {
                pwInput.forceActiveFocus()
            } else if (inputKind === "generic") {
                replyInput.forceActiveFocus()
            }
        }
    }

    // Drawer header
    Item {
        id: header
        width: parent.width
        height: 48

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            spacing: 10

            ThemedIcon {
                source: Theme.iconUrl("terminal")
                iconSize: 18
                color: root.needsInput ? Theme.statusWarning : Theme.accentPrimary
                Layout.preferredWidth: 18
                Layout.preferredHeight: 18
            }

            Text {
                text: root.expanded ? "Technical details" : "Show technical details"
                font.pixelSize: 14
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Rectangle {
                visible: root.lineCount > 0
                height: 20
                implicitWidth: lineBadgeText.implicitWidth + 14
                radius: Theme.pillRadius
                color: Theme.bgSurfaceRaised

                Text {
                    id: lineBadgeText
                    anchors.centerIn: parent
                    text: root.lineCount === 1 ? "1 line" : (root.lineCount + " lines")
                    font.pixelSize: 11
                    font.weight: Font.Medium
                    color: Theme.textSecondary
                }
            }

            Item { Layout.fillWidth: true }

            PillButton {
                visible: root.expanded && root.logText.length > 0
                text: root.copiedRecently ? "Copied" : "Copy log"
                variant: "chip"
                heightPx: 26
                horizontalPadding: 11
                fontSize: 11
                onClicked: {
                    logArea.selectAll()
                    logArea.copy()
                    logArea.deselect()
                    root.copiedRecently = true
                    copiedTimer.restart()
                }
            }

            ThemedIcon {
                source: Theme.iconUrl("chevron-down")
                iconSize: 16
                color: Theme.textSecondary
                Layout.preferredWidth: 16
                Layout.preferredHeight: 16
                rotation: root.expanded ? 180 : 0
                Behavior on rotation { NumberAnimation { duration: 150 } }
            }
        }

        // Only toggle header on left/center clicks so Copy log stays clickable.
        MouseArea {
            anchors.fill: parent
            anchors.rightMargin: root.expanded && root.logText.length > 0 ? 110 : 0
            cursorShape: Qt.PointingHandCursor
            onClicked: root.toggleRequested()
        }
    }

    // Drawer body (inset rounded terminal box + clean prompt card)
    ColumnLayout {
        id: body
        visible: root.expanded
        anchors.top: header.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        spacing: 12

        // Inset rounded terminal viewport sized cleanly to content (84px..280px)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(280, Math.max(84, root.lineCount * 17 + 30))
            radius: 10
            color: Theme.terminalBg
            border.width: 1
            border.color: Theme.isDark ? Qt.rgba(1, 1, 1, 0.05) : Theme.borderSubtle
            clip: true

            ScrollView {
                id: logScroll
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 4
                anchors.topMargin: 12
                anchors.bottomMargin: 12
                rightPadding: 14
                clip: true
                contentWidth: availableWidth

                ScrollBar.vertical: SlimScrollBar {
                    parent: logScroll
                    x: logScroll.width - width
                    y: logScroll.topPadding
                    height: logScroll.availableHeight
                }

                TextArea {
                    id: logArea
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.WrapAnywhere
                    text: root.logText.length > 0 ? root.logText : "Waiting for output…"
                    font.family: Theme.monoFamily
                    font.pixelSize: 12
                    color: Theme.terminalText
                    background: null
                    padding: 0
                    onTextChanged: {
                        Qt.callLater(function() {
                            if (logScroll.ScrollBar.vertical) {
                                logScroll.ScrollBar.vertical.position = Math.max(0.0, 1.0 - logScroll.ScrollBar.vertical.size)
                            }
                        })
                    }
                }
            }
        }

        // Interactive prompt strip (inset rounded card matching Figma tone)
        Rectangle {
            visible: root.needsInput
            Layout.fillWidth: true
            implicitHeight: promptCol.implicitHeight + 24
            radius: 10
            color: Theme.tintWarning
            border.width: 1
            border.color: Qt.rgba(Theme.statusWarning.r, Theme.statusWarning.g, Theme.statusWarning.b, 0.30)

            ColumnLayout {
                id: promptCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    ThemedIcon {
                        source: Theme.iconUrl(root.inputKind === "password" ? "shield" : "info")
                        iconSize: 16
                        color: Theme.statusWarning
                        Layout.preferredWidth: 16
                        Layout.preferredHeight: 16
                    }

                    Text {
                        text: root.inputKind === "pkgbuild"
                            ? (root.inputPackage.length > 0
                                ? "Review build instructions (PKGBUILD) for " + root.inputPackage + " before compiling."
                                : "Review the AUR build instructions (PKGBUILD) before compiling.")
                            : root.inputPromptLine
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        color: Theme.textPrimary
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    // Masked password field
                    Rectangle {
                        visible: root.inputKind === "password"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        radius: 8
                        color: Theme.bgCanvas
                        border.width: 1
                        border.color: pwInput.activeFocus ? Theme.accentPrimary : Theme.borderSubtle

                        TextInput {
                            id: pwInput
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            verticalAlignment: TextInput.AlignVCenter
                            echoMode: TextInput.Password
                            font.pixelSize: 13
                            color: Theme.textPrimary
                            onAccepted: {
                                root.sendPassword(text)
                                text = ""
                            }

                            Text {
                                anchors.fill: parent
                                visible: !pwInput.text
                                text: "Enter password…"
                                font.pixelSize: 13
                                color: Theme.textTertiary
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }

                    // Free-form reply field
                    Rectangle {
                        visible: root.inputKind === "generic"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        radius: 8
                        color: Theme.bgCanvas
                        border.width: 1
                        border.color: replyInput.activeFocus ? Theme.accentPrimary : Theme.borderSubtle

                        TextInput {
                            id: replyInput
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            verticalAlignment: TextInput.AlignVCenter
                            font.family: Theme.monoFamily
                            font.pixelSize: 13
                            color: Theme.textPrimary
                            onAccepted: {
                                root.sendReply(text)
                                text = ""
                            }

                            Text {
                                anchors.fill: parent
                                visible: !replyInput.text
                                text: "Type response (or press Enter for default)…"
                                font.pixelSize: 13
                                color: Theme.textTertiary
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }

                    // Spacer when no text input is shown
                    Item {
                        visible: root.inputKind !== "password" && root.inputKind !== "generic"
                        Layout.fillWidth: true
                    }

                    // Action buttons
                    PillButton {
                        visible: root.inputKind === "pkgbuild"
                        text: root.inputDeclineLabel
                        variant: "secondary"
                        heightPx: 36
                        onClicked: root.sendReply("n")
                    }
                    PillButton {
                        visible: root.inputKind === "pkgbuild"
                        text: "Review PKGBUILD"
                        variant: "primary"
                        heightPx: 36
                        onClicked: {
                            if (root.hasPkgbuild) {
                                root.openPkgbuildViewer()
                            } else {
                                root.sendReply("y")
                            }
                        }
                    }

                    PillButton {
                        visible: root.inputKind === "confirm_yn" || root.inputKind === "confirm_ny"
                        text: root.inputKind === "confirm_yn" ? "No" : "Skip"
                        variant: "secondary"
                        heightPx: 36
                        onClicked: root.sendReply("n")
                    }
                    PillButton {
                        visible: root.inputKind === "confirm_yn" || root.inputKind === "confirm_ny"
                        text: root.inputKind === "confirm_yn" ? "Yes" : "Confirm"
                        variant: "primary"
                        heightPx: 36
                        onClicked: root.sendReply("y")
                    }

                    PillButton {
                        visible: root.inputKind === "password"
                        text: "Cancel"
                        variant: "secondary"
                        heightPx: 36
                        onClicked: {
                            pwInput.text = ""
                            root.cancelRequested()
                        }
                    }
                    PillButton {
                        visible: root.inputKind === "password"
                        text: "Authorize"
                        variant: "primary"
                        heightPx: 36
                        onClicked: {
                            root.sendPassword(pwInput.text)
                            pwInput.text = ""
                        }
                    }

                    PillButton {
                        visible: root.inputKind === "generic"
                        text: "Abort"
                        variant: "secondary"
                        heightPx: 36
                        onClicked: root.cancelRequested()
                    }
                    PillButton {
                        visible: root.inputKind === "generic"
                        text: "Send"
                        variant: "primary"
                        heightPx: 36
                        onClicked: {
                            root.sendReply(replyInput.text)
                            replyInput.text = ""
                        }
                    }
                }
            }
        }
    }
}
