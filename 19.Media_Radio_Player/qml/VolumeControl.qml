import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import audio_player_live

// mute button + volume slider + percentage
RowLayout {
    id: volumeControl

    required property AudioPlayer player

    spacing: Theme.dp(8)

    IconButton {
        size: Theme.muteIconSize
        source: Theme.icon(volumeControl.player.muted || volumeControl.player.volume === 0
                           ? "mute" : "unmute")
        onClicked: volumeControl.player.muted = !volumeControl.player.muted
    }

    Slider {
        Layout.fillWidth: true
        from: 0
        to: 1
        value: volumeControl.player.volume
        onMoved: volumeControl.player.volume = value
    }

    Text {
        // fixed width, so the slider does not jump between 5 % and 100 %
        Layout.preferredWidth: Theme.dp(44)   // room for "100 %"
        text: Math.round(volumeControl.player.volume * 100) + " %"
        font.pixelSize: Theme.dp(14)
        color: Theme.text
    }
}
