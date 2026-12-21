import QtQuick
import QtQuick.Layouts
import audio_player_live

// App icon + what is playing. Each mode fills the lines differently:
//   local file: title / artist / genre
//   radio:      station / country
//   podcast:    episode / podcast name / genre
RowLayout {
    id: nowPlaying

    required property AudioPlayer player

    spacing: Theme.dp(16)

    Image {
        source: Theme.icon("audio")
        Layout.preferredWidth: Theme.iconSize
        Layout.preferredHeight: Theme.iconSize
        sourceSize.width: Theme.iconSize
        sourceSize.height: Theme.iconSize
    }

    ColumnLayout {
        Layout.maximumWidth: nowPlaying.Window.width * 0.5
        Text {
            Layout.fillWidth: true
            text: nowPlaying.player.isRadioMode   ? nowPlaying.player.currentRadioStationName :
                  nowPlaying.player.isPodcastMode ? nowPlaying.player.currentEpisodeTitle :
                                                    nowPlaying.player.audioTitle
            font.bold: true
            font.pixelSize: Theme.dp(20)
            wrapMode: Text.Wrap
            color: Theme.text
        }
        Text {
            Layout.fillWidth: true
            text: nowPlaying.player.isRadioMode   ? nowPlaying.player.currentRadioStationCountry :
                  nowPlaying.player.isPodcastMode ? nowPlaying.player.currentPodcastName :
                                                    nowPlaying.player.audioAuthor
            font.pixelSize: Theme.dp(18)
            wrapMode: Text.Wrap
            color: Theme.text
        }
        Text {
            Layout.fillWidth: true
            text: nowPlaying.player.audioType
            font.pixelSize: Theme.dp(18)
            wrapMode: Text.Wrap
            color: Theme.text
            visible: !nowPlaying.player.isRadioMode
        }
    }
}
