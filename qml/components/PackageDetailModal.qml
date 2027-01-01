// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

Item {
    id: root

    signal openPkgbuildRequested(string pkgName)

    visible: packageDetailService.open
    anchors.fill: parent
    z: 95

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.58)

        MouseArea {
            anchors.fill: parent
            onClicked: packageDetailService.close()
        }
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(780, parent.width - 72)
        height: Math.min(640, parent.height - 64)
        radius: Theme.heroRadius
        color: Theme.bgSurface
        border.width: 1
        border.color: Theme.borderSubtle

        // Capture clicks inside card so backdrop MouseArea doesn't dismiss it.
        MouseArea {
            anchors.fill: parent
            onClicked: {}
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            // Header
            RowLayout {
                Layout.fillWidth: true
                spacing: 14

                Rectangle {
                    Layout.preferredWidth: 46
                    Layout.preferredHeight: 46
                    radius: 13
                    color: Theme.toneTint(packageDetailService.iconTone)

                    ThemedIcon {
                        anchors.centerIn: parent
                        source: Theme.iconUrl(packageDetailService.iconName)
                        iconSize: 24
                        color: Theme.toneColor(packageDetailService.iconTone)
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            text: packageDetailService.name
                            font.pixelSize: 20
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                            elide: Text.ElideRight
                        }

                        SourceBadge { label: packageDetailService.source }
                        SourceBadge { visible: packageDetailService.important; label: "Important" }
                        SourceBadge { visible: packageDetailService.aurOutOfDate; label: "Flagged out of date"; tone: "error" }

                        Item { Layout.fillWidth: true }
                    }

                    RowLayout {
                        spacing: 8

                        Text {
                            visible: packageDetailService.oldVersion.length > 0
                            text: packageDetailService.oldVersion
                            font.family: Theme.monoFamily
                            font.pixelSize: 12
                            color: Theme.textTertiary
                        }
                        Text {
                            visible: packageDetailService.oldVersion.length > 0 && packageDetailService.newVersion.length > 0
                            text: "→"
                            font.pixelSize: 12
                            color: Theme.textTertiary
                        }
                        Text {
                            visible: packageDetailService.newVersion.length > 0
                            text: packageDetailService.newVersion
                            font.family: Theme.monoFamily
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                            color: Theme.accentPrimary
                        }
                        Text {
                            visible: packageDetailService.sizeDeltaText.length > 0
                            text: "·  Size change: " + packageDetailService.sizeDeltaText
                            font.pixelSize: 12
                            color: Theme.textSecondary
                        }
                    }
                }

                PillButton {
                    text: "Close"
                    variant: "secondary"
                    heightPx: 32
                    onClicked: packageDetailService.close()
                }
            }

            // Scrollable body
            ScrollView {
                id: detailScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.rightMargin: -16
                rightPadding: 16
                contentWidth: availableWidth
                clip: true
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                ScrollBar.vertical: SlimScrollBar {
                    parent: detailScroll
                    x: detailScroll.width - width
                    y: detailScroll.topPadding
                    height: detailScroll.availableHeight
                }

                ColumnLayout {
                    width: detailScroll.availableWidth
                    spacing: 14

                    // Summary description
                    Text {
                        text: packageDetailService.description
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        font.pixelSize: 14
                        color: Theme.textPrimary
                    }

                    // What's new / GitHub release notes card
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: notesCol.implicitHeight + 28
                        radius: Theme.cardRadius
                        color: Theme.bgCanvas
                        border.width: 1
                        border.color: Theme.borderSubtle

                        ColumnLayout {
                            id: notesCol
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 14
                            spacing: 8

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                ThemedIcon {
                                    source: Theme.iconUrl("news")
                                    iconSize: 16
                                    color: Theme.accentPrimary
                                    Layout.preferredWidth: 16
                                    Layout.preferredHeight: 16
                                }

                                Text {
                                    text: "What's new"
                                    font.pixelSize: 14
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }

                                SourceBadge {
                                    visible: packageDetailService.releaseTag.length > 0
                                    label: packageDetailService.releaseTag
                                    tone: packageDetailService.releaseMatchedVersion ? "positive" : "info"
                                }

                                Text {
                                    visible: packageDetailService.releaseDateText.length > 0
                                    text: packageDetailService.releaseDateText
                                    font.pixelSize: 12
                                    color: Theme.textTertiary
                                }

                                Item { Layout.fillWidth: true }

                                PillButton {
                                    visible: packageDetailService.releaseUrl.length > 0
                                    text: "Open release"
                                    variant: "chip"
                                    heightPx: 26
                                    horizontalPadding: 10
                                    fontSize: 11
                                    onClicked: Qt.openUrlExternally(packageDetailService.releaseUrl)
                                }
                            }

                            Text {
                                visible: packageDetailService.releaseNoteStatus.length > 0
                                text: packageDetailService.releaseNoteStatus
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                font.pixelSize: 12
                                color: Theme.textSecondary
                            }

                            Text {
                                visible: packageDetailService.hasReleaseNotes
                                text: packageDetailService.releaseNotes
                                textFormat: Text.MarkdownText
                                linkColor: Theme.accentPrimary
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                font.pixelSize: 13
                                color: Theme.textPrimary
                                onLinkActivated: function(link) { Qt.openUrlExternally(link) }
                            }
                        }
                    }

                    // Metadata grid
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 16
                        rowSpacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Repository"; font.pixelSize: 12; color: Theme.textTertiary }
                            Text {
                                text: packageDetailService.repoName.length > 0 ? packageDetailService.repoName : packageDetailService.source
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: Theme.textPrimary
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "License"; font.pixelSize: 12; color: Theme.textTertiary }
                            Text {
                                text: packageDetailService.licensesText.length > 0 ? packageDetailService.licensesText : "—"
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: Theme.textPrimary
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Download / Installed size"; font.pixelSize: 12; color: Theme.textTertiary }
                            Text {
                                text: {
                                    var dl = packageDetailService.downloadSizeText
                                    var ins = packageDetailService.installedSizeText
                                    if (dl && ins) return dl + "  /  " + ins
                                    if (dl) return dl
                                    if (ins) return ins
                                    return "—"
                                }
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: Theme.textPrimary
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Packaged / Updated"; font.pixelSize: 12; color: Theme.textTertiary }
                            Text {
                                text: packageDetailService.buildDateText.length > 0 ? packageDetailService.buildDateText : "—"
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: Theme.textPrimary
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: packageDetailService.source === "AUR" ? "Maintainer" : "Packager"; font.pixelSize: 12; color: Theme.textTertiary }
                            Text {
                                text: packageDetailService.packager.length > 0 ? packageDetailService.packager : "—"
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: Theme.textPrimary
                            }
                        }

                        ColumnLayout {
                            visible: packageDetailService.source === "AUR" && packageDetailService.aurVotes > 0
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "AUR votes"; font.pixelSize: 12; color: Theme.textTertiary }
                            Text {
                                text: String(packageDetailService.aurVotes)
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: Theme.textPrimary
                            }
                        }
                    }

                    // Dependencies preview
                    ColumnLayout {
                        visible: packageDetailService.depends && packageDetailService.depends.length > 0
                        Layout.fillWidth: true
                        spacing: 6

                        Text {
                            text: "Dependencies (" + packageDetailService.depends.length +
                                  (packageDetailService.optDependsCount > 0 ? " · +" + packageDetailService.optDependsCount + " optional)" : ")")
                            font.pixelSize: 12
                            color: Theme.textTertiary
                        }

                        Flow {
                            Layout.fillWidth: true
                            spacing: 6

                            Repeater {
                                model: packageDetailService.depends.slice(0, 14)

                                Rectangle {
                                    height: 22
                                    implicitWidth: depTxt.implicitWidth + 14
                                    radius: Theme.pillRadius
                                    color: Theme.bgSurfaceRaised

                                    Text {
                                        id: depTxt
                                        anchors.centerIn: parent
                                        text: modelData
                                        font.family: Theme.monoFamily
                                        font.pixelSize: 11
                                        color: Theme.textSecondary
                                    }
                                }
                            }

                            Rectangle {
                                visible: packageDetailService.depends.length > 14
                                height: 22
                                implicitWidth: moreTxt.implicitWidth + 14
                                radius: Theme.pillRadius
                                color: Theme.bgSurfaceRaised

                                Text {
                                    id: moreTxt
                                    anchors.centerIn: parent
                                    text: "+" + (packageDetailService.depends.length - 14) + " more"
                                    font.pixelSize: 11
                                    color: Theme.textTertiary
                                }
                            }
                        }
                    }

                    Item { height: 4 }
                }
            }

            // Action footer
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    visible: packageDetailService.loading || packageDetailService.loadingNotes
                    text: packageDetailService.loading ? "Loading package details…" : "Fetching release notes…"
                    font.pixelSize: 12
                    color: Theme.textTertiary
                }

                Item { Layout.fillWidth: true }

                PillButton {
                    visible: packageDetailService.source === "AUR" && ptyRunner.hasPkgbuild(packageDetailService.name)
                    text: "View PKGBUILD"
                    variant: "secondary"
                    heightPx: 36
                    onClicked: root.openPkgbuildRequested(packageDetailService.name)
                }

                PillButton {
                    visible: packageDetailService.packagePageUrl.length > 0
                    text: "Package page"
                    variant: "secondary"
                    heightPx: 36
                    onClicked: Qt.openUrlExternally(packageDetailService.packagePageUrl)
                }

                PillButton {
                    visible: packageDetailService.upstreamUrl.length > 0
                    text: "Open upstream"
                    variant: "primary"
                    heightPx: 36
                    onClicked: Qt.openUrlExternally(packageDetailService.upstreamUrl)
                }
            }
        }
    }
}
