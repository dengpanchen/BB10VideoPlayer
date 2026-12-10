import bb.cascades 1.3

Page {
    id: root

    Container {
        id: mainContainer
        background: Color.Black
        layout: AbsoluteLayout {}

        // Native mm-renderer video window. Cascades punches a hole here so
        // every QML control below stays on top of the video.
        ForeignWindowControl {
            id: videoSurface
            objectName: "videoSurface"
            visible: app.hasVideo
            layoutProperties: AbsoluteLayoutProperties {
                positionX: 0
                positionY: 0
            }
            preferredWidth: ui.px(1440)
            preferredHeight: ui.px(1440)
        }

        // Top status bar
        Container {
            id: topBar
            background: Color.Black
            opacity: 0.72
            layoutProperties: AbsoluteLayoutProperties {
                positionX: 0
                positionY: 0
            }
            preferredWidth: ui.px(1440)
            preferredHeight: ui.px(96)
            layout: StackLayout {
                orientation: LayoutOrientation.LeftToRight
            }

            Label {
                id: titleLabel
                text: app.title
                verticalAlignment: VerticalAlignment.Center
                layoutProperties: StackLayoutProperties {
                    spaceQuota: 1
                }
                textStyle {
                    base: SystemDefaults.TextStyles.TitleText
                    color: Color.White
                }
            }

            Label {
                text: app.library.count + " videos"
                verticalAlignment: VerticalAlignment.Center
                rightMargin: 18
                textStyle {
                    base: SystemDefaults.TextStyles.BodyText
                    color: Color.LightGray
                }
            }

            Button {
                text: "List"
                preferredWidth: 110
                verticalAlignment: VerticalAlignment.Center
                onClicked: app.togglePlaylist()
            }
        }

        // Short-lived OSD message
        Container {
            id: osdBox
            visible: app.osd.length > 0
            background: Color.Black
            opacity: 0.78
            layoutProperties: AbsoluteLayoutProperties {
                positionX: ui.px(40)
                positionY: ui.px(120)
            }
            preferredWidth: ui.px(1360)
            preferredHeight: ui.px(72)
            layout: StackLayout {
                orientation: LayoutOrientation.LeftToRight
            }

            Label {
                text: app.osd
                verticalAlignment: VerticalAlignment.Center
                leftMargin: 24
                rightMargin: 24
                textStyle {
                    base: SystemDefaults.TextStyles.BodyText
                    color: Color.White
                }
            }
        }

        // External subtitle overlay
        Container {
            id: subtitleBox
            visible: app.subtitle.length > 0
            background: Color.Black
            opacity: 0.58
            layoutProperties: AbsoluteLayoutProperties {
                positionX: ui.px(80)
                positionY: ui.px(1030)
            }
            preferredWidth: ui.px(1280)
            layout: StackLayout {
                orientation: LayoutOrientation.TopToBottom
            }
            topPadding: 16
            bottomPadding: 16
            leftPadding: 24
            rightPadding: 24

            Label {
                id: subtitleLabel
                text: app.subtitle
                multiline: true
                horizontalAlignment: HorizontalAlignment.Center
                textStyle {
                    base: SystemDefaults.TextStyles.BodyText
                    color: Color.White
                    fontSize: FontSize.Large
                }
            }
        }

        // Bottom controls
        Container {
            id: bottomBar
            background: Color.Black
            opacity: 0.78
            layoutProperties: AbsoluteLayoutProperties {
                positionX: 0
                positionY: ui.px(1260)
            }
            preferredWidth: ui.px(1440)
            preferredHeight: ui.px(180)
            layout: StackLayout {
                orientation: LayoutOrientation.TopToBottom
            }
            topPadding: 12
            bottomPadding: 12
            leftPadding: 20
            rightPadding: 20

            Container {
                layout: StackLayout {
                    orientation: LayoutOrientation.LeftToRight
                }
                preferredHeight: 76

                Button {
                    text: "Prev"
                    preferredWidth: 120
                    onClicked: app.previous()
                }
                Button {
                    text: app.state === "playing" ? "Pause" : "Play"
                    preferredWidth: 140
                    onClicked: app.togglePlayback()
                }
                Button {
                    text: "Next"
                    preferredWidth: 120
                    onClicked: app.next()
                }
                Button {
                    text: "-10s"
                    preferredWidth: 110
                    onClicked: app.skip(-10000)
                }
                Button {
                    text: "+10s"
                    preferredWidth: 110
                    onClicked: app.skip(10000)
                }
                Button {
                    text: app.subtitlesEnabled ? "Sub On" : "Sub Off"
                    preferredWidth: 140
                    onClicked: app.toggleSubtitles()
                }
                Button {
                    text: "Quit"
                    preferredWidth: 110
                    onClicked: app.quit()
                }
            }

            Container {
                layout: StackLayout {
                    orientation: LayoutOrientation.LeftToRight
                }
                preferredHeight: 70
                topMargin: 8

                Label {
                    text: app.library.formatTime(app.position)
                    verticalAlignment: VerticalAlignment.Center
                    preferredWidth: 110
                    textStyle {
                        base: SystemDefaults.TextStyles.BodyText
                        color: Color.White
                    }
                }

                ProgressIndicator {
                    id: progress
                    fromValue: 0
                    toValue: app.duration > 0 ? app.duration : 1
                    value: app.position
                    verticalAlignment: VerticalAlignment.Center
                    layoutProperties: StackLayoutProperties {
                        spaceQuota: 1
                    }
                }

                Label {
                    text: app.library.formatTime(app.duration)
                    verticalAlignment: VerticalAlignment.Center
                    preferredWidth: 110
                    textStyle {
                        base: SystemDefaults.TextStyles.BodyText
                        color: Color.White
                    }
                }
            }
        }

        // Playlist drawer
        Container {
            id: playlistPanel
            visible: app.playlistVisible
            background: Color.Black
            opacity: 0.94
            layoutProperties: AbsoluteLayoutProperties {
                positionX: ui.px(900)
                positionY: ui.px(100)
            }
            preferredWidth: ui.px(520)
            preferredHeight: ui.px(1140)
            layout: StackLayout {
                orientation: LayoutOrientation.TopToBottom
            }
            topPadding: 14
            bottomPadding: 14
            leftPadding: 14
            rightPadding: 14

            Container {
                layout: StackLayout {
                    orientation: LayoutOrientation.LeftToRight
                }
                preferredHeight: 80

                Label {
                    text: "Playlist"
                    verticalAlignment: VerticalAlignment.Center
                    layoutProperties: StackLayoutProperties {
                        spaceQuota: 1
                    }
                    textStyle {
                        base: SystemDefaults.TextStyles.TitleText
                        color: Color.White
                    }
                }

                Button {
                    text: "Refresh"
                    preferredWidth: 150
                    onClicked: app.refreshLibrary()
                }

                Button {
                    text: "Close"
                    preferredWidth: 120
                    onClicked: app.togglePlaylist()
                }
            }

            ListView {
                id: playlistView
                dataModel: app.library.model
                layoutProperties: StackLayoutProperties {
                    spaceQuota: 1
                }

                listItemComponents: [
                    ListItemComponent {
                        type: "item"
                        StandardListItem {
                            title: ListItemData.title
                            description: ListItemData.resume !== ""
                                    ? "Resume " + ListItemData.resume
                                    : (ListItemData.duration !== "" ? ListItemData.duration : "")
                        }
                    }
                ]

                onTriggered: {
                    app.playAt(indexPath[0])
                    app.togglePlaylist()
                }
            }
        }
    }

    attachedObjects: [
        ActionItem {
            title: "Play/Pause"
            shortcut: Shortcut {
                key: Key.Space
            }
            onTriggered: app.togglePlayback()
        },
        ActionItem {
            title: "Previous"
            shortcut: Shortcut {
                key: Key.P
            }
            onTriggered: app.previous()
        },
        ActionItem {
            title: "Next"
            shortcut: Shortcut {
                key: Key.N
            }
            onTriggered: app.next()
        },
        ActionItem {
            title: "Back 10 seconds"
            shortcut: Shortcut {
                key: Key.B
            }
            onTriggered: app.skip(-10000)
        },
        ActionItem {
            title: "Forward 10 seconds"
            shortcut: Shortcut {
                key: Key.F
            }
            onTriggered: app.skip(10000)
        },
        ActionItem {
            title: "Toggle subtitles"
            shortcut: Shortcut {
                key: Key.S
            }
            onTriggered: app.toggleSubtitles()
        },
        ActionItem {
            title: "Subtitle delay down"
            shortcut: Shortcut {
                key: Key.D
            }
            onTriggered: app.adjustSubtitleDelay(-500)
        },
        ActionItem {
            title: "Subtitle delay up"
            shortcut: Shortcut {
                key: Key.E
            }
            onTriggered: app.adjustSubtitleDelay(500)
        },
        ActionItem {
            title: "Playlist"
            shortcut: Shortcut {
                key: Key.L
            }
            onTriggered: app.togglePlaylist()
        },
        ActionItem {
            title: "Refresh library"
            shortcut: Shortcut {
                key: Key.R
            }
            onTriggered: app.refreshLibrary()
        }
    ]
}
