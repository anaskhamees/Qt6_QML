pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import audio_player_live

// Radio picker: one tab per category (Quran, News, ...),
// the list shows only the stations of the selected tab.
Popup {
    id: popup

    required property AudioPlayer player

    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(Math.max(Theme.dp(480), 280), Overlay.overlay.width - Theme.dp(20))
    height: Math.min(Math.max(Theme.dp(400), 240), Overlay.overlay.height - Theme.dp(20))
    padding: 0
    Material.theme: Material.Dark
    Material.background: Theme.popupBackground

    // open on the tab of the station that is playing
    onAboutToShow: {
        const i = player.radioCategories.indexOf(player.currentRadioCategory)
        categoryTabs.currentIndex = i >= 0 ? i : 0
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TabBar {
            id: categoryTabs
            Layout.fillWidth: true
            Repeater {
                model: popup.player.radioCategories
                delegate: TabButton {
                    required property string modelData
                    text: modelData
                    font.pixelSize: Theme.listFontSize
                }
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollIndicator.vertical: ScrollIndicator {}
            model: popup.player.stationsInCategory(
                       popup.player.radioCategories[categoryTabs.currentIndex] ?? "")
            delegate: ItemDelegate {
                required property var modelData
                readonly property bool isPlaying:
                    popup.player.isRadioMode &&
                    popup.player.currentRadioStationName === modelData.name
                width: ListView.view.width
                highlighted: isPlaying
                font.pixelSize: Theme.listFontSize
                text: (isPlaying ? "● " : "") + modelData.name
                      + "  ·  " + modelData.country
                onClicked: {
                    popup.player.playRadioStation(modelData.index)
                    popup.close()
                }
            }
        }
    }
}
