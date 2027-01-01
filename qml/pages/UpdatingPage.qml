// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

Item {
    id: root

    signal navigate(int pageIndex)

    property bool drawerExpanded: configManager.alwaysShowTerminal

    Connections {
        target: ptyRunner
        function onInputChanged() {
            if (ptyRunner.needsInput) {
                root.drawerExpanded = true
            }
        }
        function onStateChanged() {
            if (ptyRunner.finished && !ptyRunner.succeeded) {
                root.drawerExpanded = true
            }
        }
    }

    ScrollView {
        id: updatingScroll
        anchors.fill: parent
        anchors.rightMargin: -18
        rightPadding: 18
        contentWidth: availableWidth
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: SlimScrollBar {
            parent: updatingScroll
            x: updatingScroll.width - width
            y: updatingScroll.topPadding
            height: updatingScroll.availableHeight
        }

        ColumnLayout {
            width: updatingScroll.availableWidth
            spacing: 18

            // Heading
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Text {
                    text: {
                        if (ptyRunner.finished && ptyRunner.succeeded) {
                            return ptyRunner.jobKind === "upgrade" ? "Update complete" : ptyRunner.jobTitle
                        }
                        if (ptyRunner.finished && !ptyRunner.succeeded) {
                            return "Action stopped"
                        }
                        return ptyRunner.jobTitle.length > 0 ? ptyRunner.jobTitle : "Updating your system"
                    }
                    font.pixelSize: 28
                    font.weight: Font.Bold
                    font.letterSpacing: -0.6
                    color: Theme.textPrimary
                }

                Text {
                    text: {
                        if (ptyRunner.finished && ptyRunner.succeeded) {
                            return ptyRunner.jobKind === "upgrade"
                                ? "Your system packages finished updating cleanly."
                                : "Completed in " + ptyRunner.elapsedText + "."
                        }
                        if (ptyRunner.finished && !ptyRunner.succeeded) {
                            return ptyRunner.errorSummary
                        }
                        return "Keep this window open until the operation finishes."
                    }
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.pixelSize: 14
                    color: Theme.textSecondary
                }
            }

            StepProgress {
                visible: ptyRunner.jobKind === "upgrade"
                currentStep: ptyRunner.finished && ptyRunner.succeeded ? 3 : 2
            }

            // Main status / progress card
            Rectangle {
                id: progressCard
                Layout.fillWidth: true
                implicitHeight: cardCol.implicitHeight + 44
                radius: Theme.cardRadius
                color: Theme.bgSurface
                border.width: Theme.isDark ? 0 : 1
                border.color: Theme.borderSubtle

                readonly property string stateTone: {
                    if (ptyRunner.finished && ptyRunner.succeeded) return "positive"
                    if (ptyRunner.finished && !ptyRunner.succeeded) return "error"
                    if (ptyRunner.needsInput) return "warning"
                    return "accent"
                }

                ColumnLayout {
                    id: cardCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 22
                    spacing: 16

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 14

                        Rectangle {
                            Layout.preferredWidth: 44
                            Layout.preferredHeight: 44
                            radius: 12
                            color: Theme.toneTint(progressCard.stateTone)

                            ThemedIcon {
                                anchors.centerIn: parent
                                iconSize: 22
                                source: Theme.iconUrl(
                                    ptyRunner.finished && ptyRunner.succeeded ? "check"
                                    : (ptyRunner.finished && !ptyRunner.succeeded ? "info"
                                    : (ptyRunner.needsInput ? "info" : "download"))
                                )
                                color: Theme.toneColor(progressCard.stateTone)
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Text {
                                text: ptyRunner.needsInput ? ptyRunner.inputTitle : ptyRunner.currentAction
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                font.pixelSize: 18
                                font.weight: Font.Bold
                                color: Theme.textPrimary
                            }

                            Text {
                                text: ptyRunner.statusDetail
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                font.pixelSize: 13
                                color: Theme.textSecondary
                            }
                        }

                        Text {
                            text: ptyRunner.percent + "%"
                            font.pixelSize: 20
                            font.weight: Font.Bold
                            color: Theme.toneColor(progressCard.stateTone)
                        }
                    }

                    // Progress track
                    Rectangle {
                        Layout.fillWidth: true
                        height: 8
                        radius: 4
                        color: Theme.bgSurfaceRaised
                        clip: true

                        Rectangle {
                            height: parent.height
                            radius: 4
                            width: Math.max(0, Math.min(parent.width, parent.width * ptyRunner.progress))
                            color: Theme.toneColor(progressCard.stateTone)

                            Behavior on width { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                        }
                    }

                    // Inline warning note when input needed
                    RowLayout {
                        visible: ptyRunner.needsInput
                        Layout.fillWidth: true
                        spacing: 8

                        ThemedIcon {
                            source: Theme.iconUrl("info")
                            iconSize: 16
                            color: Theme.statusWarning
                        }

                        Text {
                            text: ptyRunner.inputDescription
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            font.pixelSize: 13
                            color: Theme.textSecondary
                        }
                    }

                    // Footer metadata + buttons
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: ptyRunner.running
                                ? "Elapsed: " + ptyRunner.elapsedText
                                : (ptyRunner.succeeded
                                    ? "Finished in " + ptyRunner.elapsedText
                                    : "Stopped after " + ptyRunner.elapsedText)
                            Layout.fillWidth: true
                            font.pixelSize: 13
                            color: Theme.textTertiary
                        }

                        PillButton {
                            visible: ptyRunner.running
                            text: "Cancel"
                            variant: "secondary"
                            heightPx: 36
                            onClicked: ptyRunner.sendCancel()
                        }

                        PillButton {
                            visible: ptyRunner.finished
                            text: ptyRunner.succeeded ? "Finish" : "Back"
                            variant: ptyRunner.succeeded && ptyRunner.jobKind !== "upgrade" ? "primary" : "secondary"
                            heightPx: 36
                            onClicked: {
                                ptyRunner.reset()
                                root.navigate(ptyRunner.jobKind === "cleanup" || ptyRunner.jobKind === "orphans" || ptyRunner.jobKind === "cache" ? 3
                                    : (ptyRunner.jobKind === "services" ? 5 : 0))
                            }
                        }

                        PillButton {
                            visible: ptyRunner.finished && ptyRunner.succeeded && ptyRunner.jobKind === "upgrade"
                            text: "Continue to cleanup"
                            variant: "primary"
                            heightPx: 36
                            onClicked: {
                                ptyRunner.reset()
                                root.navigate(3)
                            }
                        }
                    }
                }
            }

            // Collapsible technical details / embedded terminal log
            TerminalDrawer {
                expanded: root.drawerExpanded
                onToggleRequested: root.drawerExpanded = !root.drawerExpanded
                logText: ptyRunner.terminalLog
                lineCount: ptyRunner.logLineCount
                needsInput: ptyRunner.needsInput
                inputKind: ptyRunner.inputKind
                inputDescription: ptyRunner.inputDescription
                inputPromptLine: ptyRunner.inputPromptLine
                inputPackage: ptyRunner.inputPackage
                inputDeclineLabel: ptyRunner.inputDeclineLabel
                hasPkgbuild: ptyRunner.hasAnyPkgbuild()

                onSendReply: function(text) { ptyRunner.sendInput(text) }
                onSendPassword: function(pw) { ptyRunner.sendPassword(pw) }
                onCancelRequested: ptyRunner.sendCancel()
                onOpenPkgbuildViewer: {
                    var pkgs = ptyRunner.inputPackages
                    if ((!pkgs || pkgs.length === 0) && ptyRunner.inputPackage.length > 0) {
                        pkgs = [ptyRunner.inputPackage]
                    }
                    pkgbuildModal.packages = pkgs
                    pkgbuildModal.activeIndex = 0
                    pkgbuildModal.viewMode = "pkgbuild"
                    pkgbuildModal.declineLabel = ptyRunner.inputDeclineLabel.length > 0 ? ptyRunner.inputDeclineLabel : "Skip package"
                    var firstPkg = (pkgs && pkgs.length > 0) ? pkgs[0] : ptyRunner.inputPackage
                    pkgbuildModal.content = ptyRunner.readPkgbuild(firstPkg)
                    pkgbuildModal.diffContent = ptyRunner.readPkgbuildDiff(firstPkg)
                    pkgbuildModal.open = true
                }
            }

            // What happens next (during active upgrade)
            ColumnLayout {
                visible: ptyRunner.running && !ptyRunner.needsInput && ptyRunner.jobKind === "upgrade"
                Layout.fillWidth: true
                spacing: 12
                Layout.topMargin: 4

                Text {
                    text: "What happens next?"
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                RowLayout {
                    spacing: 12

                    Rectangle {
                        Layout.preferredWidth: 36
                        Layout.preferredHeight: 36
                        radius: 10
                        color: Theme.bgSurface

                        ThemedIcon {
                            anchors.centerIn: parent
                            source: Theme.iconUrl("brush")
                            iconSize: 18
                            color: Theme.textSecondary
                        }
                    }

                    ColumnLayout {
                        spacing: 1
                        Text { text: "Optional cleanup"; font.pixelSize: 14; font.weight: Font.DemiBold; color: Theme.textPrimary }
                        Text { text: "Remove unused dependencies and free up disk space."; font.pixelSize: 13; color: Theme.textSecondary }
                    }
                }

                RowLayout {
                    spacing: 12

                    Rectangle {
                        Layout.preferredWidth: 36
                        Layout.preferredHeight: 36
                        radius: 10
                        color: Theme.bgSurface

                        ThemedIcon {
                            anchors.centerIn: parent
                            source: Theme.iconUrl("power")
                            iconSize: 18
                            color: Theme.textSecondary
                        }
                    }

                    ColumnLayout {
                        spacing: 1
                        Text { text: "Restart check"; font.pixelSize: 14; font.weight: Font.DemiBold; color: Theme.textPrimary }
                        Text { text: "Check whether the new kernel or any background services need a restart."; font.pixelSize: 13; color: Theme.textSecondary }
                    }
                }
            }

            // Reboot reminder on completion if needed
            InlineAlert {
                visible: ptyRunner.finished && ptyRunner.succeeded && maintenanceService.rebootRequired
                iconName: "power"
                tone: "warning"
                message: "Restart to finish installing the new kernel."
                actionText: "Restart options"
                onActionClicked: {
                    ptyRunner.reset()
                    root.navigate(5)
                }
            }

            Item { height: 8 }
        }
    }

    PkgbuildModal {
        id: pkgbuildModal
        onLoadRequested: function(pkgName) {
            pkgbuildModal.content = ptyRunner.readPkgbuild(pkgName)
            pkgbuildModal.diffContent = ptyRunner.readPkgbuildDiff(pkgName)
        }
        onContinueBuild: ptyRunner.sendInput("y")
        onDeclinePackage: ptyRunner.sendInput("n")
        onAbortUpdate: ptyRunner.sendCancel()
    }
}
