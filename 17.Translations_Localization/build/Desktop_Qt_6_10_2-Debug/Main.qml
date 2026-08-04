import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 500
    height: 400
    visible: true

    title: qsTr("Hello World")

    Column {
        anchors.centerIn: parent
        spacing: 15

        Text {
            text: qsTr("Welcome")
            font.pixelSize: 26
        }

        Label {
            text: qsTr("Username")
        }

        TextField {
            placeholderText: qsTr("Username")
        }

        Label {
            text: qsTr("Password")
        }

        TextField {
            echoMode: TextInput.Password
            placeholderText: qsTr("Password")
        }

        Button {
            text: qsTr("Login")
        }

        Button {
            text: qsTr("Settings")
        }

        Button {
            text: qsTr("Exit")
        }
    }
}
