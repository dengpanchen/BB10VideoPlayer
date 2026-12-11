import bb.cascades 1.3

Page {
    id: root

    Container {
        id: mainContainer
        background: Color.Black
        layout: AbsoluteLayout {}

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

        // Touch gestures over the video: tap toggles controls, horizontal swipe seeks,
        // vertical swipe changes volume.
        Container {
            id: gestureLayer
            visible: app.hasVideo
            background: Color.Transparent
            layoutProperties: AbsoluteLayoutProperties {
                positionX: 0
                positionY: 0
            }
            preferredWidth: ui.px(1440)
            preferredHeight: ui.px(1440)

            property real startX: 0
            property real startY: 0

            onTouch: {
                if (event.isDown()) {
                    startX = event.windowX
                    startY = event.windowY
                } else if (event.isUp()) {
                    var dx = event.windowX - startX
                    var dy = event.windowY - startY
                    if (Math.abs(dx) > 120 && Math.abs(dx) > Math.abs(dy)) {
                        app.skip(dx > 0 ? 10000 : -10000)
                    } else if (Math.abs(dy) > 120) {
                        app.setVolume(app.volume + (dy < 0 ? 5 : -5))
                    } else {
                        app.toggleControls()
                    }
                }
            }
        }

        Container {
            id: topBar
            visible: app.controlsVisible
            background: Color.Black
            opacity: 0.74
            layoutProperties: AbsoluteLayoutProperties {
                positionX: 0
                positionY: 0
            }
            preferredWidth: ui.px(1440)
            preferredHeight: ui.px(92)
            layout: StackLayout {
                orientation: LayoutOrientation.LeftToRight
            }

            Label {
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

            Button {
                text: "List"
                preferredWidth: 110
                onClicked: app.togglePlaylist()
            }
            Button {
                text: "Browse"
                preferredWidth: 130
                onClicked: browserPanel.browserVisible = !browserPanel.browserVisible
            }
            Button {
                text: "Hide"
                preferredWidth: 110
                onClicked: app.toggleControls()
            }
        }

        Container {
            id: osdBox
            visible: app.osd.length > 0
            background: Color.Black
            opacity: 0.8
            layoutProperties: AbsoluteLayoutProperties {
                positionX: ui.px(40)
                positionY: ui.px(110)
            }
            preferredWidth: ui.px(1360)
            preferredHeight: ui.px(68)
            layout: StackLayout {
                orientation: LayoutOrientation.LeftToRight
            }
            Label {
                text: app.osd
                verticalAlignment: VerticalAlignment.Center
                leftMargin: 22
                rightMargin: 22
                textStyle {
                    base: SystemDefaults.TextStyles.BodyText
                    color: Color.White
                }
            }
        }

        Container {
            id: subtitleBox
            visible: app.subtitle.length > 0
            background: Color.Black
            opacity: 0.58
            layoutProperties: AbsoluteLayoutProperties {
                positionX: ui.px(80)
                positionY: ui.px(990)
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

        Container {
            id: bottomBar
            visible: app.controlsVisible
            background: Color.Black
            opacity: 0.82
            layoutProperties: AbsoluteLayoutProperties {
                positionX: 0
                positionY: ui.px(1190)
            }
            preferredWidth: ui.px(1440)
            preferredHeight: ui.px(250)
            layout: StackLayout {
                orientation: LayoutOrientation.TopToBottom
            }
            topPadding: 10
            bottomPadding: 10
            leftPadding: 18
            rightPadding: 18

            Container {
                layout: StackLayout {
                    orientation: LayoutOrientation.LeftToRight
                }
                preferredHeight: 64
                Button { text: "Prev"; preferredWidth: 100; onClicked: app.previous() }
                Button {
                    text: app.state === "playing" ? "Pause" : "Play"
                    preferredWidth: 120
                    onClicked: app.togglePlayback()
                }
                Button { text: "Next"; preferredWidth: 100; onClicked: app.next() }
                Button { text: "-10s"; preferredWidth: 90; onClicked: app.skip(-10000) }
                Button { text: "+10s"; preferredWidth: 90; onClicked: app.skip(10000) }
                Button {
                    text: app.repeatMode === 0 ? "Repeat" : (app.repeatMode === 1 ? "One" : "All")
                    preferredWidth: 100
                    onClicked: app.cycleRepeat()
                }
                Button { text: "Quit"; preferredWidth: 90; onClicked: app.quit() }
            }

            Container {
                layout: StackLayout {
                    orientation: LayoutOrientation.LeftToRight
                }
                preferredHeight: 56
                Label {
                    text: app.library.formatTime(app.position)
                    preferredWidth: 100
                    verticalAlignment: VerticalAlignment.Center
                    textStyle { base: SystemDefaults.TextStyles.BodyText; color: Color.White }
                }
                Slider {
                    id: seekSlider
                    fromValue: 0
                    toValue: app.duration > 0 ? app.duration : 1
                    value: app.position
                    verticalAlignment: VerticalAlignment.Center
                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                    onImmediateValueChanged: {
                        app.setSeeking(true)
                        app.seek(immediateValue)
                    }
                    onTouch: {
                        if (event.isUp()) {
                            app.setSeeking(false)
                        }
                    }
                }
                Label {
                    text: app.library.formatTime(app.duration)
                    preferredWidth: 100
                    verticalAlignment: VerticalAlignment.Center
                    textStyle { base: SystemDefaults.TextStyles.BodyText; color: Color.White }
                }
            }

            Container {
                layout: StackLayout {
                    orientation: LayoutOrientation.LeftToRight
                }
                preferredHeight: 56
                Button { text: "Vol -"; preferredWidth: 90; onClicked: app.setVolume(app.volume - 5) }
                Label {
                    text: "Vol " + app.volume + "%"
                    preferredWidth: 120
                    verticalAlignment: VerticalAlignment.Center
                    textStyle { base: SystemDefaults.TextStyles.BodyText; color: Color.White }
                }
                Button { text: "Vol +"; preferredWidth: 90; onClicked: app.setVolume(app.volume + 5) }
                Button { text: "Mute"; preferredWidth: 90; onClicked: app.toggleMute() }
                Button {
                    text: "Speed " + (app.playbackRate / 1000).toFixed(1) + "x"
                    preferredWidth: 130
                    onClicked: app.cyclePlaybackRate()
                }
                Button { text: "A"; preferredWidth: 70; onClicked: app.setLoopA() }
                Button { text: "B"; preferredWidth: 70; onClicked: app.setLoopB() }
                Button { text: "Clear"; preferredWidth: 90; onClicked: app.clearLoop() }
            }

            Container {
                layout: StackLayout {
                    orientation: LayoutOrientation.LeftToRight
                }
                preferredHeight: 56
                Button {
                    text: app.subtitlesEnabled ? "Sub On" : "Sub Off"
                    preferredWidth: 110
                    onClicked: app.toggleSubtitles()
                }
                Button { text: "Sub -"; preferredWidth: 90; onClicked: app.adjustSubtitleDelay(-500) }
                Button { text: "Sub +"; preferredWidth: 90; onClicked: app.adjustSubtitleDelay(500) }
                Button {
                    text: "SubFile " + (app.subtitleFileIndex + 1) + "/" + app.subtitleFiles.length
                    preferredWidth: 160
                    onClicked: app.cycleSubtitleFile()
                }
                Button {
                    text: "Enc " + app.subtitleEncoding
                    preferredWidth: 150
                    onClicked: app.cycleSubtitleEncoding()
                }
                Label {
                    text: "Tracks A:" + app.audioTracks.length + " S:" + app.subtitleTracks.length
                    verticalAlignment: VerticalAlignment.Center
                    textStyle { base: SystemDefaults.TextStyles.SmallText; color: Color.LightGray }
                }
            }
        }

        Container {
            id: playlistPanel
            visible: app.playlistVisible
            background: Color.Black
            opacity: 0.95
            layoutProperties: AbsoluteLayoutProperties {
                positionX: ui.px(880)
                positionY: ui.px(110)
            }
            preferredWidth: ui.px(540)
            preferredHeight: ui.px(1040)
            layout: StackLayout {
                orientation: LayoutOrientation.TopToBottom
            }
            topPadding: 12
            bottomPadding: 12
            leftPadding: 12
            rightPadding: 12

            Label {
                text: "Playlist"
                textStyle { base: SystemDefaults.TextStyles.TitleText; color: Color.White }
            }
            TextField {
                id: filterField
                hintText: "Search"
                onTextChanged: app.library.setFilter(text)
            }
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                Button { text: "Add"; preferredWidth: 100; onClicked: app.library.addPath(app.currentPath) }
                Button { text: "Del"; preferredWidth: 100; onClicked: app.library.removeAt(playlistView.selectedIndex) }
                Button { text: "Up"; preferredWidth: 90; onClicked: app.library.moveItem(playlistView.selectedIndex, playlistView.selectedIndex - 1) }
                Button { text: "Down"; preferredWidth: 100; onClicked: app.library.moveItem(playlistView.selectedIndex, playlistView.selectedIndex + 1) }
                Button { text: "Close"; preferredWidth: 110; onClicked: app.togglePlaylist() }
            }
            ListView {
                id: playlistView
                property int selectedIndex: -1
                dataModel: app.library.model
                layoutProperties: StackLayoutProperties { spaceQuota: 1 }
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
                    selectedIndex = indexPath[0]
                    app.playAt(indexPath[0])
                }
            }
        }

        Container {
            id: browserPanel
            visible: browserVisible
            background: Color.Black
            opacity: 0.95
            layoutProperties: AbsoluteLayoutProperties {
                positionX: ui.px(20)
                positionY: ui.px(110)
            }
            preferredWidth: ui.px(840)
            preferredHeight: ui.px(1040)
            layout: StackLayout {
                orientation: LayoutOrientation.TopToBottom
            }
            topPadding: 12
            bottomPadding: 12
            leftPadding: 12
            rightPadding: 12

            property bool browserVisible: false

            Label {
                text: "Browse: " + app.library.currentDir
                multiline: true
                textStyle { base: SystemDefaults.TextStyles.BodyText; color: Color.White }
            }
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                Button { text: "Up"; preferredWidth: 100; onClicked: app.library.browseUp() }
                Button { text: "Refresh"; preferredWidth: 130; onClicked: app.library.browse(app.library.currentDir) }
                Button { text: "Add"; preferredWidth: 100; onClicked: app.library.addPath(app.library.browserPathAt(browserView.selectedIndex)) }
                Button { text: "Close"; preferredWidth: 110; onClicked: browserPanel.browserVisible = false }
            }
            ListView {
                id: browserView
                property int selectedIndex: -1
                dataModel: app.library.browserModel
                layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                listItemComponents: [
                    ListItemComponent {
                        type: "item"
                        StandardListItem {
                            title: ListItemData.title
                            description: ListItemData.isDir ? "Folder" : "Video"
                        }
                    }
                ]
                onTriggered: {
                    selectedIndex = indexPath[0]
                    var p = app.library.browserPathAt(indexPath[0])
                    if (app.library.browserIsDirectory(indexPath[0])) {
                        app.library.browse(p)
                    } else {
                        app.library.addPath(p)
                        app.playPath(p)
                        browserPanel.browserVisible = false
                    }
                }
            }
        }
    }

    attachedObjects: [
        UIConfig {
            id: ui
        },
        ActionItem {
            title: "Play/Pause"
            shortcut: Shortcut { key: Key.Space }
            onTriggered: app.togglePlayback()
        },
        ActionItem {
            title: "Previous"
            shortcut: Shortcut { key: Key.P }
            onTriggered: app.previous()
        },
        ActionItem {
            title: "Next"
            shortcut: Shortcut { key: Key.N }
            onTriggered: app.next()
        },
        ActionItem {
            title: "Back 10 seconds"
            shortcut: Shortcut { key: Key.B }
            onTriggered: app.skip(-10000)
        },
        ActionItem {
            title: "Forward 10 seconds"
            shortcut: Shortcut { key: Key.F }
            onTriggered: app.skip(10000)
        },
        ActionItem {
            title: "Toggle subtitles"
            shortcut: Shortcut { key: Key.S }
            onTriggered: app.toggleSubtitles()
        },
        ActionItem {
            title: "Subtitle delay down"
            shortcut: Shortcut { key: Key.D }
            onTriggered: app.adjustSubtitleDelay(-500)
        },
        ActionItem {
            title: "Subtitle delay up"
            shortcut: Shortcut { key: Key.E }
            onTriggered: app.adjustSubtitleDelay(500)
        },
        ActionItem {
            title: "Playlist"
            shortcut: Shortcut { key: Key.L }
            onTriggered: app.togglePlaylist()
        },
        ActionItem {
            title: "Refresh library"
            shortcut: Shortcut { key: Key.R }
            onTriggered: app.refreshLibrary()
        },
        ActionItem {
            title: "Repeat mode"
            shortcut: Shortcut { key: Key.V }
            onTriggered: app.cycleRepeat()
        },
        ActionItem {
            title: "Loop A"
            shortcut: Shortcut { key: Key.A }
            onTriggered: app.setLoopA()
        },
        ActionItem {
            title: "Loop B"
            shortcut: Shortcut { key: Key.C }
            onTriggered: app.setLoopB()
        },
        ActionItem {
            title: "Toggle controls"
            shortcut: Shortcut { key: Key.X }
            onTriggered: app.toggleControls()
        },
        ActionItem {
            title: "Browser"
            shortcut: Shortcut { key: Key.I }
            onTriggered: browserPanel.browserVisible = !browserPanel.browserVisible
        },
        ActionItem {
            title: "Browse up"
            shortcut: Shortcut { key: Key.U }
            onTriggered: app.library.browseUp()
        },
        ActionItem {
            title: "Mute"
            shortcut: Shortcut { key: Key.M }
            onTriggered: app.toggleMute()
        },
        ActionItem {
            title: "Speed"
            shortcut: Shortcut { key: Key.Z }
            onTriggered: app.cyclePlaybackRate()
        },
        ActionItem {
            title: "Subtitle file"
            shortcut: Shortcut { key: Key.G }
            onTriggered: app.cycleSubtitleFile()
        },
        ActionItem {
            title: "Subtitle encoding"
            shortcut: Shortcut { key: Key.T }
            onTriggered: app.cycleSubtitleEncoding()
        }
    ]
}
