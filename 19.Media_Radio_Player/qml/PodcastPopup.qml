pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import audio_player_live

// Podcast picker: podcast list -> episode list -> play.
// PodcastManager loads the episodes, AudioPlayer plays the chosen one.
Popup {
    id: popup

    required property AudioPlayer player
    required property PodcastManager podcasts

    readonly property bool showingEpisodes: podcasts.currentPodcastIndex >= 0

    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(Math.max(Theme.dp(480), 280), Overlay.overlay.width - Theme.dp(20))
    height: Math.min(Math.max(Theme.dp(400), 240), Overlay.overlay.height - Theme.dp(20))
    padding: 0
    Material.theme: Material.Dark
    Material.background: Theme.popupBackground

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // header: title on the podcast list, back button on the episode list
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.dp(48)
            ToolButton {
                visible: popup.showingEpisodes
                text: "‹"
                font.pixelSize: Theme.listFontSize * 1.5
                onClicked: popup.podcasts.clearEpisodes()
            }
            Label {
                Layout.fillWidth: true
                Layout.leftMargin: popup.showingEpisodes ? 0 : Theme.dp(16)
                text: popup.showingEpisodes ? popup.podcasts.currentPodcastName
                                            : qsTr("Podcasts")
                font.bold: true
                font.pixelSize: Theme.listFontSize
                elide: Text.ElideRight
            }
            BusyIndicator {
                Layout.preferredWidth: Theme.dp(32)
                Layout.preferredHeight: Theme.dp(32)
                visible: popup.podcasts.loading
                running: visible
            }
        }

        // list of podcasts: name on top, category and publisher below
        // (separate lines, so Arabic and English do not mix in one line)
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !popup.showingEpisodes
            clip: true
            model: popup.podcasts.podcasts
            ScrollIndicator.vertical: ScrollIndicator {}
            delegate: ItemDelegate {
                id: podcastDelegate
                required property var modelData
                required property int index
                width: ListView.view.width
                highlighted: popup.player.isPodcastMode &&
                             popup.player.currentPodcastName === modelData.name
                contentItem: ColumnLayout {
                    spacing: Theme.dp(2)
                    Label {
                        Layout.fillWidth: true
                        text: podcastDelegate.modelData.name
                        horizontalAlignment: Theme.alignFor(podcastDelegate.modelData.name)
                        font.pixelSize: Theme.listFontSize
                        elide: Text.ElideRight
                    }
                    Label {
                        Layout.fillWidth: true
                        text: podcastDelegate.modelData.category
                              + "  ·  " + podcastDelegate.modelData.author
                        // same side as the name: Arabic names right, English left
                        horizontalAlignment: Theme.alignFor(podcastDelegate.modelData.name)
                        font.pixelSize: Theme.listFontSize * 0.8
                        opacity: 0.7
                        elide: Text.ElideRight
                    }
                }
                onClicked: popup.podcasts.loadEpisodes(index)
            }
        }

        // episodes of the selected podcast, newest first
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: popup.showingEpisodes
            clip: true
            model: popup.podcasts.episodes
            ScrollIndicator.vertical: ScrollIndicator {}
            delegate: ItemDelegate {
                id: episodeDelegate
                required property var modelData
                required property int index
                // match by URL: titles can repeat, audio URLs are unique
                readonly property bool isPlaying:
                    popup.player.isPodcastMode &&
                    popup.player.currentEpisodeUrl === modelData.url
                width: ListView.view.width
                highlighted: isPlaying
                contentItem: ColumnLayout {
                    spacing: Theme.dp(2)
                    Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Theme.alignFor(episodeDelegate.modelData.title)
                        text: (episodeDelegate.isPlaying ? "● " : "")
                              + episodeDelegate.modelData.title
                        font.pixelSize: Theme.listFontSize
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                    Label {
                        Layout.fillWidth: true
                        text: [episodeDelegate.modelData.date,
                               episodeDelegate.modelData.duration]
                              .filter(t => t).join("  ·  ")
                        horizontalAlignment: Theme.alignFor(episodeDelegate.modelData.title)
                        font.pixelSize: Theme.listFontSize * 0.8
                        opacity: 0.7
                    }
                }
                onClicked: {
                    popup.player.playPodcastEpisode(popup.podcasts.episodes, index,
                                                    popup.podcasts.currentPodcastName)
                    popup.close()
                }
            }
        }
    }
}
