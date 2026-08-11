import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Dialogs
import audio_player_live
Window {
    id:root
    width: 800
    height: 480
    visible: true
    title: qsTr("Audio Player")
    color: "#0f172a"
    Material.accent: "cyan"

    //Size Constants
    readonly property real iconSize  : root.width*0.2
    readonly property real buttonSize: root.width*0.06
    readonly property real muteIconSize: root.width*0.039

    AudioPlayer{
        //BackEnd Class
        id:mediaPlayer
    }

    //Big Container for all UI elements
    /* App Title
      * App Icon + Audio MetaData
      * duration +audio slider+ remaining
      * audio src selection + media controls + mute + volume
      **/

    ColumnLayout{
        id:bigContainer
        anchors.fill: parent
        Text{
            id:appTitle
            text: qsTr("Media Player")
            font.bold: true
            font.pixelSize: 30
            color: "white"
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 15
        }

        // App icon + audio meta data
        RowLayout{
            id:appIconMetaData
            Layout.alignment: Qt.AlignHCenter
            // icon image
            Image {
                id: appIcon
                source: "qrc:/icons/audio.png"
                Layout.preferredWidth: root.iconSize
                Layout.preferredHeight: Layout.preferredWidth
            }
            //audio meta data
            ColumnLayout{
                id:audioMetaData
                Text {
                    id: audioTitleId
                    text:mediaPlayer.isRadioMode ?
                            mediaPlayer.currentRadioStationName:
                            mediaPlayer.audioTitle
                    font.bold: true
                    font.pixelSize: 20
                    wrapMode:Text.Wrap
                    color: "white"
                }
                Text {
                    id: audioAuthorId
                    text: mediaPlayer.isRadioMode ?
                            mediaPlayer.currentRadioStationCountry:
                            mediaPlayer.audioAuthor
                    font.bold: false
                    font.pixelSize: 18
                    wrapMode:Text.Wrap
                    color: "white"
                    //visible: !mediaPlayer.isRadioMode
                }
                Text {
                    id: audioTypeId
                    text: mediaPlayer.audioType
                    font.bold: false
                    font.pixelSize: 18
                    wrapMode:Text.Wrap
                    color: "white"
                    visible: !mediaPlayer.isRadioMode
                }
            }
        }

        //elapsedTime + audio slider + remaining time
        RowLayout{
            id:durationAudioSlider
            Layout.rightMargin: 20
            Layout.leftMargin: 20

            Text {
                id: elapsedTimeId
                text: mediaPlayer.formatTime((mediaPlayer.position))
                font.pixelSize: 15
                color: "white"
                //visible: !mediaPlayer.isRadioMode
            }

            Slider{
                id:audioProgressId
                enabled: !mediaPlayer.isRadioMode
                Layout.fillWidth: true
                from:0
                to:mediaPlayer.duration
                value:mediaPlayer.position
                onMoved: {
                    mediaPlayer.position=value
                }
            }
            Text {
                id: remainingTimeId
                text: mediaPlayer.formatTime
                      (mediaPlayer.duration-mediaPlayer.position)
                font.pixelSize: 15
                color: "white"
                visible: !mediaPlayer.isRadioMode
            }

            Text {
                id: radio_liveId
                text: qsTr("● LIVE ")
                color: "cyan"
                font.bold: true
                font.pixelSize: 15
                visible: mediaPlayer.isRadioMode
            }
        }
        //audio src+ media buttons+volume
        RowLayout{
            id:controlBtnsId
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
            spacing: 25
            FolderDialog{
                id:folderDialogId
                onAccepted: {
                    mediaPlayer.loadFolder(selectedFolder)
                }
            }
            //audio sources
            Image {
                id: folderSelector
                Layout.preferredWidth:root.buttonSize
                Layout.preferredHeight: Layout.preferredWidth
                Layout.leftMargin: 20
                source: "qrc:/icons/folder.png"
                MouseArea{
                    anchors.fill: parent
                    onClicked: {
                        folderDialogId.open()
                    }
                }
            }
            Image {
                id: radioSrcId
                Layout.preferredWidth:root.buttonSize
                Layout.preferredHeight: Layout.preferredWidth
                source: "qrc:/icons/radio.png"
                MouseArea{
                    anchors.fill: parent
                    onClicked: {
                        stationPopup_id.open()
                    }
                }
            }

            Popup{
                id:stationPopup_id
                modal: true
                anchors.centerIn: Overlay.overlay
                width: 320
                height: 300
                ListView{
                    anchors.fill: parent
                    model: mediaPlayer.radioStations
                    delegate: ItemDelegate{
                        width: parent.width
                        text:modelData.name +" - "+modelData.country
                        onClicked: {
                            mediaPlayer.playRadioStation(index)
                            stationPopup_id.close()
                        }
                    }
                }
            }

            //just spacer
            Item {
                id: spacer1
                implicitWidth: 20
            }
            Image {
                id: prevBtnId
                Layout.preferredWidth:root.buttonSize
                Layout.preferredHeight: Layout.preferredWidth
                source: "qrc:/icons/prev.png"
                MouseArea{
                    id:prevBtn
                    anchors.fill: parent
                    onClicked: {
                        mediaPlayer.previous()
                    }
                }
            }
            Image {
                id: playPauseBtnId
                Layout.preferredWidth:root.buttonSize
                Layout.preferredHeight: Layout.preferredWidth
                source: mediaPlayer.playing ?
                          "qrc:/icons/pause.png"
                        : "qrc:/icons/play.png"
                MouseArea{
                    id:playPauseBtn
                    anchors.fill: parent
                    onClicked: {
                        mediaPlayer.playPause()
                    }
                }
            }
            Image {
                id: stopBtnId
                Layout.preferredWidth:root.buttonSize
                Layout.preferredHeight: Layout.preferredWidth
                source: "qrc:/icons/stop.png"
                MouseArea{
                    id:stopBtn
                    anchors.fill: parent
                    onClicked: {
                        mediaPlayer.stop()
                    }
                }
            }
            Image {
                id: nextBtnId
                Layout.preferredWidth:root.buttonSize
                Layout.preferredHeight: Layout.preferredWidth
                source: "qrc:/icons/next.png"
                MouseArea{
                    id:nextBtn
                    anchors.fill: parent
                    onClicked: {
                        mediaPlayer.next()
                    }
                }
            }
            Item {
                id: spacer2
                implicitWidth: 20
            }
            RowLayout{
                id:volumeControlId
                Layout.fillWidth: true
                Layout.leftMargin: 10
                Layout.rightMargin: 10

                Image {
                    id: muteBtnId
                    Layout.preferredWidth:root.muteIconSize
                    Layout.preferredHeight: Layout.preferredWidth
                    source:
                        mediaPlayer.muted||mediaPlayer.volume===0?
                        "qrc:/icons/mute.png":
                        "qrc:/icons/unmute.png"
                    MouseArea{
                        id:muteBtn
                        anchors.fill: parent
                        onClicked: {
                            mediaPlayer.muted=!mediaPlayer.muted
                        }
                    }
                }
                Slider{
                    id:volumeBar
                    Layout.fillWidth: true
                    Layout.minimumWidth: 100
                    Layout.maximumWidth: 400
                    from:0
                    to:1
                    value:mediaPlayer.volume
                    onMoved: {
                        mediaPlayer.volume=value
                    }
                }
                Text {
                    id: volumeLevelId
                    text: Math.round(mediaPlayer.volume *100) +" %"
                    font.pixelSize: 14
                    color: "white"
                }
            }
        }
    }
}
