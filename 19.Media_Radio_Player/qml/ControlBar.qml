import QtQuick
import audio_player_live

// Bottom row in three groups: sources on the left, playback in the middle,
// volume on the right. The groups are anchored, not chained, so the row can
// never grow wider than the window.
Item {
    id: controlBar

    required property AudioPlayer player

    // passed up from SourceButtons; Main.qml opens the right dialog
    signal openFolder()
    signal openRadio()
    signal openPodcasts()

    // playback buttons sit a little left of centre, leaving the
    // volume slider more room (the source buttons need less)
    readonly property real transportShift: Theme.dp(40)
    // empty space between the playback buttons and the mute icon
    readonly property real volumeGap: Theme.dp(40)
    // free space right of the playback buttons, minus that gap
    readonly property real volumeWidth:
        (width - transport.width) / 2 + transportShift - volumeGap

    implicitHeight: Theme.buttonSize

    SourceButtons {
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        onOpenFolder: controlBar.openFolder()
        onOpenRadio: controlBar.openRadio()
        onOpenPodcasts: controlBar.openPodcasts()
    }

    TransportControls {
        id: transport
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: -controlBar.transportShift
        player: controlBar.player
    }

    // takes the free space on the right, up to a limit
    VolumeControl {
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(controlBar.volumeWidth, Theme.dp(360))
        player: controlBar.player
    }
}
