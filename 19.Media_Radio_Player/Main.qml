pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Dialogs
import audio_player_live
Window {
    id:root
    width: 800
    height: 480
    minimumWidth: 480
    minimumHeight: 320
    visible: true
    title: qsTr("Audio Player")
    color: "#0f172a"
    Material.accent: "cyan"

    // Everything is designed for 800x480 and scaled by this factor,
    // so the UI grows/shrinks with the window in both directions.
    readonly property real scaleFactor: Math.min(width / 800, height / 480)
    function dp(value) { return Math.round(value * scaleFactor) }

    //Size Constants
    readonly property real iconSize    : dp(160)
    readonly property real buttonSize  : dp(48)
    readonly property real muteIconSize: dp(32)
    readonly property real listFontSize: Math.max(dp(16), 12)

    // Clickable SVG icon. sourceSize follows the displayed size,
    // so the SVG is re-rendered sharp at every window size.
    component IconButton: Image {
        id: iconButton
        signal clicked()
        property real size: root.buttonSize
        Layout.preferredWidth: size
        Layout.preferredHeight: size
        sourceSize.width: size
        sourceSize.height: size
        fillMode: Image.PreserveAspectFit
        scale: mouse.pressed ? 0.9 : 1.0
        opacity: enabled ? 1.0 : 0.35   // disabled buttons are dimmed
        MouseArea {
            id: mouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: iconButton.clicked()
        }
    }

    AudioPlayer{
        //BackEnd Class
        id:mediaPlayer
    }

    FolderDialog{
        id:folderDialogId
        onAccepted: {
            mediaPlayer.loadFolder(selectedFolder)
        }
    }

    // Station picker: one tab per radio category (Quran, News, ...).
    Popup{
        id:stationPopup_id
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(Math.max(root.dp(480), 280), root.width - root.dp(20))
        height: Math.min(Math.max(root.dp(400), 240), root.height - root.dp(20))
        padding: 0
        Material.theme: Material.Dark
        Material.background: "#1e293b"

        // open on the tab of the station that is playing
        onAboutToShow: {
            const i = mediaPlayer.radioCategories.indexOf(mediaPlayer.currentRadioCategory)
            categoryTabs.currentIndex = i >= 0 ? i : 0
        }

        ColumnLayout{
            anchors.fill: parent
            spacing: 0

            TabBar{
                id: categoryTabs
                Layout.fillWidth: true
                Repeater{
                    model: mediaPlayer.radioCategories
                    delegate: TabButton{
                        required property string modelData
                        text: modelData
                        font.pixelSize: root.listFontSize
                    }
                }
            }

            ListView{
                id: stationList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: mediaPlayer.stationsInCategory(
                           mediaPlayer.radioCategories[categoryTabs.currentIndex] ?? "")
                delegate: ItemDelegate{
                    required property var modelData
                    readonly property bool isPlaying:
                        mediaPlayer.isRadioMode &&
                        mediaPlayer.currentRadioStationName === modelData.name
                    width: ListView.view.width
                    highlighted: isPlaying
                    font.pixelSize: root.listFontSize
                    text: (isPlaying ? "● " : "") + modelData.name
                          + "  ·  " + modelData.country
                    onClicked: {
                        mediaPlayer.playRadioStation(modelData.index)
                        stationPopup_id.close()
                    }
                }
            }
        }
    }

    PodcastManager{
        //BackEnd Class: downloads podcast feeds (AudioPlayer plays them)
        id: podcastManager
    }

    // Podcast picker: podcast list -> episode list -> play.
    Popup{
        id: podcastPopup_id
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(Math.max(root.dp(480), 280), root.width - root.dp(20))
        height: Math.min(Math.max(root.dp(400), 240), root.height - root.dp(20))
        padding: 0
        Material.theme: Material.Dark
        Material.background: "#1e293b"

        readonly property bool showingEpisodes: podcastManager.currentPodcastIndex >= 0

        ColumnLayout{
            anchors.fill: parent
            spacing: 0

            // header: title on the podcast list, back button on the episode list
            RowLayout{
                Layout.fillWidth: true
                Layout.preferredHeight: root.dp(48)
                ToolButton{
                    visible: podcastPopup_id.showingEpisodes
                    text: "‹"
                    font.pixelSize: root.listFontSize * 1.5
                    onClicked: podcastManager.clearEpisodes()
                }
                Label{
                    Layout.fillWidth: true
                    Layout.leftMargin: podcastPopup_id.showingEpisodes ? 0 : root.dp(16)
                    text: podcastPopup_id.showingEpisodes ?
                              podcastManager.currentPodcastName : qsTr("Podcasts")
                    font.bold: true
                    font.pixelSize: root.listFontSize
                    elide: Text.ElideRight
                }
                BusyIndicator{
                    Layout.preferredWidth: root.dp(32)
                    Layout.preferredHeight: root.dp(32)
                    visible: podcastManager.loading
                    running: visible
                }
            }

            // list of podcasts: name on top, category and publisher below
            ListView{
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: !podcastPopup_id.showingEpisodes
                clip: true
                model: podcastManager.podcasts
                delegate: ItemDelegate{
                    id: podcastDelegate
                    required property var modelData
                    required property int index
                    width: ListView.view.width
                    highlighted: mediaPlayer.isPodcastMode &&
                                 mediaPlayer.currentPodcastName === modelData.name
                    contentItem: ColumnLayout{
                        spacing: root.dp(2)
                        Label{
                            Layout.fillWidth: true
                            text: podcastDelegate.modelData.name
                            font.pixelSize: root.listFontSize
                            elide: Text.ElideRight
                        }
                        Label{
                            Layout.fillWidth: true
                            text: podcastDelegate.modelData.category
                                  + "  ·  " + podcastDelegate.modelData.author
                            font.pixelSize: root.listFontSize * 0.8
                            opacity: 0.7
                            elide: Text.ElideRight
                        }
                    }
                    onClicked: podcastManager.loadEpisodes(index)
                }
            }

            // episodes of the selected podcast, newest first
            ListView{
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: podcastPopup_id.showingEpisodes
                clip: true
                model: podcastManager.episodes
                delegate: ItemDelegate{
                    id: episodeDelegate
                    required property var modelData
                    required property int index
                    readonly property bool isPlaying:
                        mediaPlayer.isPodcastMode &&
                        mediaPlayer.currentEpisodeUrl === modelData.url
                    width: ListView.view.width
                    highlighted: isPlaying
                    contentItem: ColumnLayout{
                        spacing: root.dp(2)
                        Label{
                            Layout.fillWidth: true
                            text: (episodeDelegate.isPlaying ? "● " : "")
                                  + episodeDelegate.modelData.title
                            font.pixelSize: root.listFontSize
                            wrapMode: Text.Wrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                        }
                        Label{
                            Layout.fillWidth: true
                            text: [episodeDelegate.modelData.date,
                                   episodeDelegate.modelData.duration]
                                  .filter(t => t).join("  ·  ")
                            font.pixelSize: root.listFontSize * 0.8
                            opacity: 0.7
                        }
                    }
                    onClicked: {
                        mediaPlayer.playPodcastEpisode(podcastManager.episodes,
                                                       index,
                                                       podcastManager.currentPodcastName)
                        podcastPopup_id.close()
                    }
                }
            }
        }
    }

    //Big Container for all UI elements
    /* App Title
      * App Icon + Audio MetaData
      * duration +audio slider+ remaining
      * audio src selection + media controls + mute + volume
      **/

    ColumnLayout{
        id:bigContainer
        anchors.fill: parent
        anchors.margins: root.dp(10)
        Text{
            id:appTitle
            text: qsTr("Media Player")
            font.bold: true
            font.pixelSize: root.dp(30)
            color: "white"
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: root.dp(5)
        }

        // App icon + audio meta data
        RowLayout{
            id:appIconMetaData
            Layout.alignment: Qt.AlignHCenter
            spacing: root.dp(16)
            // icon image
            Image {
                id: appIcon
                source: "icons/audio.svg"
                Layout.preferredWidth: root.iconSize
                Layout.preferredHeight: root.iconSize
                sourceSize.width: root.iconSize
                sourceSize.height: root.iconSize
            }
            //audio meta data
            ColumnLayout{
                id:audioMetaData
                Layout.maximumWidth: root.width * 0.5
                Text {
                    id: audioTitleId
                    Layout.fillWidth: true
                    text:mediaPlayer.isRadioMode   ? mediaPlayer.currentRadioStationName :
                         mediaPlayer.isPodcastMode ? mediaPlayer.currentEpisodeTitle :
                                                     mediaPlayer.audioTitle
                    font.bold: true
                    font.pixelSize: root.dp(20)
                    wrapMode:Text.Wrap
                    color: "white"
                }
                Text {
                    id: audioAuthorId
                    Layout.fillWidth: true
                    text: mediaPlayer.isRadioMode   ? mediaPlayer.currentRadioStationCountry :
                          mediaPlayer.isPodcastMode ? mediaPlayer.currentPodcastName :
                                                      mediaPlayer.audioAuthor
                    font.pixelSize: root.dp(18)
                    wrapMode:Text.Wrap
                    color: "white"
                }
                Text {
                    id: audioTypeId
                    Layout.fillWidth: true
                    text: mediaPlayer.audioType
                    font.pixelSize: root.dp(18)
                    wrapMode:Text.Wrap
                    color: "white"
                    visible: !mediaPlayer.isRadioMode
                }
            }
        }

        //elapsedTime + audio slider + remaining time
        RowLayout{
            id:durationAudioSlider
            Layout.rightMargin: root.dp(20)
            Layout.leftMargin: root.dp(20)

            Text {
                id: elapsedTimeId
                // while dragging, preview the time under the handle
                text: mediaPlayer.formatTime(audioProgressId.pressed ?
                                                 audioProgressId.value :
                                                 mediaPlayer.position)
                font.pixelSize: root.dp(15)
                color: "white"
            }

            Slider{
                id:audioProgressId
                enabled: !mediaPlayer.isRadioMode
                Layout.fillWidth: true
                from:0
                to:mediaPlayer.duration
                // follow playback only while the user is not dragging,
                // so the handle does not jump back under the finger
                Binding on value {
                    when: !audioProgressId.pressed
                    value: mediaPlayer.position
                    restoreMode: Binding.RestoreNone
                }
                // seek once, when the handle is released
                onPressedChanged: {
                    if(!pressed){
                        mediaPlayer.position=value
                    }
                }
                // keyboard arrows move without pressing: seek right away
                onMoved: {
                    if(!pressed){
                        mediaPlayer.position=value
                    }
                }
            }
            Text {
                id: remainingTimeId
                text: mediaPlayer.formatTime
                      (mediaPlayer.duration-(audioProgressId.pressed ?
                                                 audioProgressId.value :
                                                 mediaPlayer.position))
                font.pixelSize: root.dp(15)
                color: "white"
                visible: !mediaPlayer.isRadioMode
            }

            Text {
                id: radio_liveId
                text: mediaPlayer.radioReconnecting ?
                          qsTr("⟳ Reconnecting…") : qsTr("● LIVE ")
                color: mediaPlayer.radioReconnecting ? "orange" : "cyan"
                font.bold: true
                font.pixelSize: root.dp(15)
                visible: mediaPlayer.isRadioMode
            }
        }
        // Bottom row in three groups: sources on the left, playback in the middle,
        // volume on the right. The groups are anchored, not chained, so the
        // row can never grow wider than the window.
        Item{
            id:controlBtnsId
            Layout.fillWidth: true
            Layout.leftMargin: root.dp(20)
            Layout.rightMargin: root.dp(20)
            Layout.preferredHeight: root.buttonSize
            // playback buttons sit a little left of centre, leaving the
            // volume slider more room (the source buttons need less)
            readonly property real transportShift: root.dp(40)
            // empty space between the playback buttons and the mute icon
            readonly property real volumeGap: root.dp(40)
            // free space right of the playback buttons, minus that gap
            readonly property real volumeWidth:
                (width - transportRow.width) / 2 + transportShift - volumeGap

            //audio sources
            RowLayout{
                id: sourceRow
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                spacing: root.dp(16)
                IconButton {
                    id: folderSelector
                    source: "icons/folder.svg"
                    onClicked: folderDialogId.open()
                }
                IconButton {
                    id: radioSrcId
                    source: "icons/radio.svg"
                    onClicked: stationPopup_id.open()
                }
                IconButton {
                    id: podcastSrcId
                    source: "icons/podcast.svg"
                    onClicked: podcastPopup_id.open()
                }
            }

            //media controls
            RowLayout{
                id: transportRow
                anchors.centerIn: parent
                anchors.horizontalCenterOffset: -controlBtnsId.transportShift
                spacing: root.dp(12)
                IconButton {
                    id: prevBtnId
                    source: "icons/prev.svg"
                    enabled: mediaPlayer.canGoPrevious
                    onClicked: mediaPlayer.previous()
                }
                IconButton {
                    id: playPauseBtnId
                    source: mediaPlayer.playing ?
                              "icons/pause.svg"
                            : "icons/play.svg"
                    onClicked: mediaPlayer.playPause()
                }
                IconButton {
                    id: stopBtnId
                    source: "icons/stop.svg"
                    onClicked: mediaPlayer.stop()
                }
                IconButton {
                    id: nextBtnId
                    source: "icons/next.svg"
                    enabled: mediaPlayer.canGoNext
                    onClicked: mediaPlayer.next()
                }
            }

            //mute + volume: takes the free space on the right, up to a limit
            RowLayout{
                id:volumeControlId
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(controlBtnsId.volumeWidth, root.dp(360))
                spacing: root.dp(8)

                IconButton {
                    id: muteBtnId
                    size: root.muteIconSize
                    source:
                        mediaPlayer.muted||mediaPlayer.volume===0?
                        "icons/mute.svg":
                        "icons/unmute.svg"
                    onClicked: mediaPlayer.muted=!mediaPlayer.muted
                }
                Slider{
                    id:volumeBar
                    Layout.fillWidth: true
                    from:0
                    to:1
                    value:mediaPlayer.volume
                    onMoved: {
                        mediaPlayer.volume=value
                    }
                }
                Text {
                    id: volumeLevelId
                    // fixed width, so the slider does not jump between 5 % and 100 %
                    Layout.preferredWidth: root.dp(44)   // room for "100 %"
                    text: Math.round(mediaPlayer.volume *100) +" %"
                    font.pixelSize: root.dp(14)
                    color: "white"
                }
            }
        }
    }

    // Error banner: shown on every backend error, hides after a few seconds
    // or when clicked. Empty errorString means "error cleared".
    property string errorMessage: ""
    function showError(message) {
        root.errorMessage = message
        errorBanner.visible = message !== ""
        if (errorBanner.visible)
            errorHideTimer.restart()
    }
    Connections {
        target: mediaPlayer
        function onErrorOccurred() { root.showError(mediaPlayer.errorString) }
    }
    Connections {
        target: podcastManager
        function onErrorOccurred() { root.showError(podcastManager.errorString) }
    }
    Timer {
        id: errorHideTimer
        interval: 5000
        onTriggered: errorBanner.visible = false
    }
    Rectangle {
        id: errorBanner
        visible: false
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: root.dp(10)
        width: Math.min(errorText.implicitWidth + root.dp(32), parent.width - root.dp(20))
        height: errorText.implicitHeight + root.dp(16)
        radius: root.dp(8)
        color: "#b91c1c"
        Text {
            id: errorText
            anchors.fill: parent
            anchors.margins: root.dp(8)
            text: "⚠ " + root.errorMessage
            color: "white"
            font.pixelSize: root.dp(15)
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        MouseArea {
            anchors.fill: parent
            onClicked: errorBanner.visible = false
        }
    }
}
