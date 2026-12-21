#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <QObject>
#include <QtQml/qqml.h>
#include<QMediaPlayer>
#include <QAudioOutput>
#include <QTimer>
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
                   getCurrentPlaylistIndex NOTIFY currentPlaylistIndexChanged)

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
    Q_PROPERTY(QStringList radioCategories READ
                getRadioCategories NOTIFY radioStationsChanged)
    Q_PROPERTY(QString currentRadioCategory READ
                getCurrentRadioCategory NOTIFY currentRadioCategoryChanged)
    //Podcast
    Q_PROPERTY(bool isPodcastMode READ getPodcastMode NOTIFY podcastModeChanged)
    Q_PROPERTY(QString currentPodcastName READ
                getCurrentPodcastName NOTIFY currentEpisodeChanged)
    Q_PROPERTY(QString currentEpisodeTitle READ
                getCurrentEpisodeTitle NOTIFY currentEpisodeChanged)
    // unique per episode (titles can repeat): used to highlight it in lists
    Q_PROPERTY(QString currentEpisodeUrl READ
                getCurrentEpisodeUrl NOTIFY currentEpisodeChanged)
    // whether next()/previous() can move anywhere (QML dims the buttons if not)
    Q_PROPERTY(bool canGoNext READ canGoNext NOTIFY navigationChanged)
    Q_PROPERTY(bool canGoPrevious READ canGoPrevious NOTIFY navigationChanged)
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
    QStringList getRadioCategories() const;
    QString getCurrentRadioCategory() const;
    //podcast
    bool getPodcastMode() const;
    QString getCurrentPodcastName() const;
    QString getCurrentEpisodeTitle() const;
    QString getCurrentEpisodeUrl() const;
    //navigation
    bool canGoNext() const;
    bool canGoPrevious() const;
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
    Q_INVOKABLE QString formatTime(qint64 ms) const;

    //radio
    Q_INVOKABLE void playRadioStation(int radio_station_index);
    Q_INVOKABLE void addRadioStation(const QString &name,const QString& url);
    // stations of one category; each map also carries "index",
    // its position in radioStations, to pass to playRadioStation()
    Q_INVOKABLE QVariantList stationsInCategory(const QString &category) const;

    //podcast: 'episodes' is PodcastManager.episodes, so next/previous
    // can move through the same list
    Q_INVOKABLE void playPodcastEpisode(const QVariantList &episodes,
                                        int episode_index,
                                        const QString &podcast_name);


signals:
    void playingStateChanged();
    void positionChanged();
    void durationChanged();
    void muteStateChanged();
    void volumeChanged();
    void playlistChanged();
    void currentPlaylistIndexChanged();
    void metaDataChanged();
    void errorOccurred();

    void radioModeChanged();
    void radioStationsChanged();
    void currentRadioStationNameChanged();
    void radioReconnectingStateChanged();
    void currentRadioStationCountryChanged();
    void currentRadioCategoryChanged();
    void podcastModeChanged();
    void currentEpisodeChanged();
    void navigationChanged();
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
    QString m_currentRadioCategory;

    //podcast
    bool m_isPodcastMode=false;
    QVariantList m_podcastEpisodes;
    int m_currentEpisodeIndex=-1;
    QString m_currentPodcastName;
    QString m_currentEpisodeTitle;
    QString m_currentEpisodeUrl;

    void setSource(const QUrl &audioSource);
    QString localFileTitle() const;
    void clearMediaMetaData();

    void previousRadio();
    void nextRadio();
    int findStationInCategory(int from, int step) const;

    void nextEpisode();
    void previousEpisode();
    void setPodcastMode(bool podcast_mode);

    //radio auto-reconnect
    static constexpr int kMaxReconnectAttempts=5;
    static constexpr int kReconnectDelayMs=3000;
    QTimer* m_reconnectTimer;
    int m_reconnectAttempts=0;
    void scheduleRadioReconnect();
    void resetRadioReconnect();
    void setRadioReconnectingState(bool reconnecting);
};

#endif // AUDIOPLAYER_H
