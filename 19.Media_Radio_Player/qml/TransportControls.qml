import QtQuick
import QtQuick.Layouts
import audio_player_live

// Prev, Play/Pause, Stop, Next.
// Prev/Next are dimmed when the player cannot move (first/last episode).
RowLayout {
    id: transport

    required property AudioPlayer player

    spacing: Theme.dp(12)

    IconButton {
        source: Theme.icon("prev")
        enabled: transport.player.canGoPrevious
        onClicked: transport.player.previous()
    }
    IconButton {
        source: Theme.icon(transport.player.playing ? "pause" : "play")
        onClicked: transport.player.playPause()
    }
    IconButton {
        source: Theme.icon("stop")
        onClicked: transport.player.stop()
    }
    IconButton {
        source: Theme.icon("next")
        enabled: transport.player.canGoNext
        onClicked: transport.player.next()
    }
}
