// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Patchwing

ColumnLayout {
    id: root

    signal navigate(int pageIndex)

    spacing: 16

    RowLayout {
        Layout.fillWidth: true
        spacing: 16

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                text: "News"
                font.pixelSize: 28
                font.weight: Font.Bold
                font.letterSpacing: -0.6
                color: Theme.textPrimary
            }

            Text {
                text: {
                    if (newsService.loading) return "Fetching latest Arch Linux announcements…"
                    if (newsService.hasError) return newsService.errorMessage
                    if (newsService.unreadCount > 0) {
                        return newsService.unreadCount + (newsService.unreadCount === 1 ? " unread post since your last update" : " unread posts since your last update")
                    }
                    return "Showing latest " + newsService.totalCount + " Arch Linux announcements"
                }
                font.pixelSize: 14
                color: Theme.textSecondary
            }
        }

        Item { Layout.fillWidth: true }

        PillButton {
            visible: newsService.unreadCount > 0
            Layout.alignment: Qt.AlignVCenter
            text: "Mark all as read"
            variant: "secondary"
            heightPx: 36
            onClicked: newsService.markAllRead()
        }
    }

    ListView {
        id: newsList
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.rightMargin: -18
        clip: true
        spacing: 12
        model: newsService

        ScrollBar.vertical: SlimScrollBar {
            parent: newsList
            x: newsList.width - width
            y: 0
            height: newsList.height
        }

        delegate: Rectangle {
            id: card
            property bool expanded: false

            width: Math.max(0, newsList.width - 18)
            implicitHeight: col.implicitHeight + 32
            radius: Theme.cardRadius
            color: cardHover.containsMouse ? Theme.bgSurfaceRaised : Theme.bgSurface
            border.width: Theme.isDark ? 0 : 1
            border.color: Theme.borderSubtle

            Behavior on color { ColorAnimation { duration: 120 } }

            MouseArea {
                id: cardHover
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.NoButton
            }

            ColumnLayout {
                id: col
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 18
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Rectangle {
                        visible: model.unread
                        width: 8
                        height: 8
                        radius: 4
                        color: Theme.accentPrimary
                    }

                    Text {
                        text: model.dateText
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        color: Theme.textTertiary
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        visible: model.unread
                        text: "Unread"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        color: Theme.accentPrimary
                    }
                }

                Text {
                    text: model.title
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    text: card.expanded ? model.body : model.summary
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    lineHeight: 1.3
                    font.pixelSize: 13
                    color: Theme.textSecondary
                }

                RowLayout {
                    spacing: 10
                    Layout.topMargin: 2

                    PillButton {
                        text: card.expanded ? "Show less" : "Read more"
                        variant: "subtle"
                        onClicked: {
                            card.expanded = !card.expanded
                            newsService.markRead(index)
                        }
                    }

                    PillButton {
                        visible: model.link.length > 0
                        text: "Open in browser"
                        variant: "chip"
                        onClicked: {
                            newsService.markRead(index)
                            Qt.openUrlExternally(model.link)
                        }
                    }
                }
            }
        }
    }

    EmptyState {
        visible: !newsService.loading && newsService.totalCount === 0
        iconName: newsService.hasError ? "info" : "check"
        iconTone: newsService.hasError ? "warning" : "positive"
        title: newsService.hasError ? "News unavailable" : "No news items"
        subtitle: newsService.hasError ? newsService.errorMessage : "You're all caught up on Arch Linux announcements."
    }

    RowLayout {
        Layout.fillWidth: true

        Text {
            text: "You can return to these posts at any time."
            Layout.fillWidth: true
            font.pixelSize: 13
            color: Theme.textTertiary
        }

        PillButton {
            text: "Continue to updates"
            variant: "primary"
            onClicked: root.navigate(1)
        }
    }
}
