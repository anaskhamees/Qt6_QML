import QtQuick
import audio_player_live

// Red banner at the bottom of the window. Call show(message):
// a message shows it for 5 seconds, an empty message hides it.
// Clicking it hides it too.
Rectangle {
    id: banner

    function show(message) {
        errorText.text = "⚠ " + message
        banner.visible = message !== ""
        if (banner.visible)
            hideTimer.restart()
    }

    visible: false
    width: Math.min(errorText.implicitWidth + Theme.dp(32), parent.width - Theme.dp(20))
    height: errorText.implicitHeight + Theme.dp(16)
    radius: Theme.dp(8)
    color: Theme.error

    Text {
        id: errorText
        anchors.fill: parent
        anchors.margins: Theme.dp(8)
        color: Theme.text
        font.pixelSize: Theme.dp(15)
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    Timer {
        id: hideTimer
        interval: 5000
        onTriggered: banner.visible = false
    }

    MouseArea {
        anchors.fill: parent
        onClicked: banner.visible = false
    }
}
