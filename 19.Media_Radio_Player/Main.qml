import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Dialogs
import audio_player_live

// The window: creates the two backends and puts the pieces together.
// Each piece lives in its own file in qml/:
//   NowPlaying, ProgressRow, ControlBar   the three rows of the window
//   StationPopup, PodcastPopup            the pickers
//   ErrorBanner                           errors from both backends
//   Theme                                 sizes, colours, icon paths
Window {
    id: root
    width: 800
    height: 480
    minimumWidth: 480
    minimumHeight: 320
    visible: true
    title: qsTr("Audio Player")
    color: Theme.background
    Material.accent: Theme.accent

    // keep the shared scale factor in sync with the window size
    Binding {
        target: Theme
        property: "scaleFactor"
        value: Math.min(root.width / 800, root.height / 480)
    }

    // ---- backends (C++) ----
    AudioPlayer {
        id: mediaPlayer
    }
    PodcastManager {
        // downloads podcast feeds (AudioPlayer plays them)
        id: podcastManager
    }

    // ---- window content ----
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.dp(10)

        Text {
            text: qsTr("Media Player")
            font.bold: true
            font.pixelSize: Theme.dp(30)
            color: Theme.text
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.dp(5)
        }

        NowPlaying {
            Layout.alignment: Qt.AlignHCenter
            player: mediaPlayer
        }

        ProgressRow {
            Layout.leftMargin: Theme.dp(20)
            Layout.rightMargin: Theme.dp(20)
            player: mediaPlayer
        }

        ControlBar {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.dp(20)
            Layout.rightMargin: Theme.dp(20)
            Layout.preferredHeight: Theme.buttonSize
            player: mediaPlayer
            onOpenFolder: folderDialog.open()
            onOpenRadio: stationPopup.open()
            onOpenPodcasts: podcastPopup.open()
        }
    }

    // ---- dialogs and popups ----
    FolderDialog {
        id: folderDialog
        onAccepted: mediaPlayer.loadFolder(selectedFolder)
    }
    StationPopup {
        id: stationPopup
        player: mediaPlayer
    }
    PodcastPopup {
        id: podcastPopup
        player: mediaPlayer
        podcasts: podcastManager
    }

    // ---- errors from both backends ----
    ErrorBanner {
        id: errorBanner
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: Theme.dp(10)
    }
    Connections {
        target: mediaPlayer
        function onErrorOccurred() { errorBanner.show(mediaPlayer.errorString) }
    }
    Connections {
        target: podcastManager
        function onErrorOccurred() { errorBanner.show(podcastManager.errorString) }
    }
}
