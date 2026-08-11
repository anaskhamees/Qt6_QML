#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <QObject>
#include <QtQml/qqml.h>
#include<QMediaPlayer>
#include <QAudioOutput>
class AudioPlayer : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    //1. Core properties
    Q_PROPERTY(bool playing READ getPlayingState NOTIFY playingStateChanged FINAL)
    Q_PROPERTY(qint64 position READ getPosition WRITE
                   setPosition NOTIFY positionChanged FINAL)
    Q_PROPERTY(qint64 duration READ getDuration NOTIFY durationChanged FINAL)

    //2. Audio Control Properties
    Q_PROPERTY(bool muted READ getMuteState WRITE
                   setMuteState NOTIFY muteStateChanged FINAL)
    Q_PROPERTY(float volume READ getVolume WRITE
                   setVolume NOTIFY volumeChanged FINAL)

    //3.Local PlayList
    Q_PROPERTY(QStringList playlist  READ getPlaylist NOTIFY playlistChanged)
    Q_PROPERTY(int currentPlaylistIndex READ
                   getCurrentPlaylistIndex NOTIFY CurrentPlaylistIndexChanged)

    //4.Audio MetaData
    Q_PROPERTY(QString audioTitle  READ  getAudioTitle  NOTIFY metaDataChanged)
    Q_PROPERTY(QString audioAuthor READ  getAudioAuthor NOTIFY metaDataChanged)
    Q_PROPERTY(QString audioAlbum  READ  getAudioAlbum  NOTIFY metaDataChanged)
    Q_PROPERTY(QString audioType   READ  getAudioType   NOTIFY metaDataChanged)
    Q_PROPERTY(QString errorString READ  getErrorString NOTIFY errorOccurred)

    //Radio
    Q_PROPERTY(bool isRadioMode READ getRadioMode NOTIFY radioModeChanged)
    Q_PROPERTY(QVariantList radioStations READ
                   getRadioStations NOTIFY radioStationsChanged)

    Q_PROPERTY(QString currentRadioStationName READ
                getCurrentRadioStationName NOTIFY currentRadioStationNameChanged)

    Q_PROPERTY(QString currentRadioStationCountry READ getCurrentStationCountry
                NOTIFY currentRadioStationCountryChanged)
    Q_PROPERTY(bool radioReconnecting READ
                getRadioReconnectingState NOTIFY radioReconnectingStateChanged)



public:
    explicit AudioPlayer(QObject *parent = nullptr);

/*============ Getters =============*/
    //Core
    bool   getPlayingState()const;
    qint64 getPosition()const;
    qint64 getDuration()const;
    //audio control
    bool   getMuteState()const;
    float  getVolume()const;
    //playlist
    QStringList getPlaylist()const;
    int getCurrentPlaylistIndex()const;
    //metadata
    QString getAudioTitle()const;
    QString getAudioAuthor()const;
    QString getAudioAlbum()const;
    QString getAudioType()const;
    QString getErrorString()const;

    //radio
    bool getRadioMode() const;
    QVariantList getRadioStations()  const;
    QString getCurrentRadioStationName() const;
    bool getRadioReconnectingState() const;
    QString getCurrentStationCountry() const;
/*=============== Setters ===============*/
    void setPosition(qint64 position_ms);
    void setMuteState(bool mute_state);
    void setVolume(float volume_level);
/*=============== Control Methods ===============*/
    Q_INVOKABLE void playPause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void loadFolder(const QString&folder_path);
    Q_INVOKABLE QString formatTime(qint64 ms);

    //radio
    Q_INVOKABLE void playRadioStation(int radio_station_index);
    Q_INVOKABLE void addRadioStation(const QString &name,const QString& url);


signals:
    void playingStateChanged();
    void positionChanged();
    void durationChanged();
    void muteStateChanged();
    void volumeChanged();
    void playlistChanged();
    void CurrentPlaylistIndexChanged();
    void metaDataChanged();
    void errorOccurred();

    void radioModeChanged();
    void radioStationsChanged();
    void currentRadioStationNameChanged();
    void radioReconnectingStateChanged();
    void currentRadioStationCountryChanged();
private:
    QMediaPlayer* m_mediaPlayer;
    QAudioOutput* m_audioOutput;
    //playlist
    QStringList m_playlist;
    int m_currentPlaylistIndex=-1;
    //metaData
    QString m_audioTitle,m_audioAuthor,m_audioAlbum,m_audioType;
    QString m_errorString;

    //radio
    bool m_isRadioMode=false;
    // list of data {"string" , url , int}
    QVariantList m_radioStations;
    QString m_currentStationName;
    int m_currentStationIndex=-1;
    bool m_radioReconnecting=false;
    QString m_currentRadioStationCountry;

    void setSource(const QString audioSource);
    void clearMediaMetaData();

     void previousRadio();
     void nextRadio();
};

#endif // AUDIOPLAYER_H
