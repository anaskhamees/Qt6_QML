import QtQuick
import QtQuick.Controls

ApplicationWindow {

    visible: true
    width: 400
    height: 300

    Column {

        anchors.centerIn: parent
        spacing: 20

        Text {

            text: "Progress = " + backend.progress
            font.pixelSize: 25
        }

        ProgressBar {

            width: 250

            from: 0
            to: 10

            value: backend.progress
        }
    }
}
