import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import audio_player_live

// elapsed time + seek slider + remaining time (or LIVE for radio)
RowLayout {
    id: progressRow

    required property AudioPlayer player

    // while dragging, the labels preview the time under the handle
    readonly property real shownPosition: seekSlider.pressed ? seekSlider.value
                                                             : player.position

    Text {
        text: progressRow.player.formatTime(progressRow.shownPosition)
        font.pixelSize: Theme.dp(15)
        color: Theme.text
    }

    Slider {
        id: seekSlider
        enabled: !progressRow.player.isRadioMode
        Layout.fillWidth: true
        from: 0
        to: progressRow.player.duration
        // follow playback only while the user is not dragging,
        // so the handle does not jump back under the finger
        Binding on value {
            when: !seekSlider.pressed
            value: progressRow.player.position
            restoreMode: Binding.RestoreNone
        }
        // seek once, when the handle is released
        onPressedChanged: {
            if (!pressed)
                progressRow.player.position = value
        }
        // keyboard arrows move without pressing: seek right away
        onMoved: {
            if (!pressed)
                progressRow.player.position = value
        }
    }

    Text {
        text: progressRow.player.formatTime(progressRow.player.duration
                                            - progressRow.shownPosition)
        font.pixelSize: Theme.dp(15)
        color: Theme.text
        visible: !progressRow.player.isRadioMode
    }

    Text {
        text: progressRow.player.radioReconnecting ? qsTr("⟳ Reconnecting…")
                                                   : qsTr("● LIVE ")
        color: progressRow.player.radioReconnecting ? Theme.warning : Theme.accent
        font.bold: true
        font.pixelSize: Theme.dp(15)
        visible: progressRow.player.isRadioMode
    }
}
