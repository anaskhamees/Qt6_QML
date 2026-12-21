import QtQuick
import QtQuick.Layouts
import audio_player_live

// Where to play from: a local folder, the radio, or a podcast.
// It only asks; Main.qml decides what each request opens.
RowLayout {
    id: sources

    signal openFolder()
    signal openRadio()
    signal openPodcasts()

    spacing: Theme.dp(16)

    IconButton {
        source: Theme.icon("folder")
        onClicked: sources.openFolder()
    }
    IconButton {
        source: Theme.icon("radio")
        onClicked: sources.openRadio()
    }
    IconButton {
        source: Theme.icon("podcast")
        onClicked: sources.openPodcasts()
    }
}
