import QtQuick
import QtQuick.Layouts
import audio_player_live

// Clickable SVG icon. sourceSize follows the displayed size,
// so the SVG is re-rendered sharp at every window size.
Image {
    id: iconButton
    signal clicked()

    property real size: Theme.buttonSize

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
