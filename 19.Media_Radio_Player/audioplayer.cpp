#include "audioplayer.h"
#include <QLoggingCategory>
#include <QMediaMetaData>
#include <QDir>
#include <QFileInfo>
Q_LOGGING_CATEGORY(mediaPlayer,"app.mediaPlayer")

AudioPlayer::AudioPlayer(QObject *parent): QObject{parent}
{
    m_mediaPlayer=new QMediaPlayer(this);
    m_audioOutput=new QAudioOutput(this);
    m_mediaPlayer->setAudioOutput(m_audioOutput);
    m_audioOutput->setVolume(0.5);

    //Connect QtMediaPlayer/QtAudioOut signals with my own class's signals
    connect(m_mediaPlayer,&QMediaPlayer::positionChanged,
            this,&AudioPlayer::positionChanged);
    connect(m_mediaPlayer,&QMediaPlayer::durationChanged,
            this,&AudioPlayer::durationChanged);
    connect(m_mediaPlayer,&QMediaPlayer::playingChanged,
            this, &AudioPlayer::playingStateChanged);
    connect(m_audioOutput,&QAudioOutput::mutedChanged,
            this,&AudioPlayer::muteStateChanged);
    connect(m_audioOutput,&QAudioOutput::volumeChanged,
            this,&AudioPlayer::volumeChanged);

    // Next/Previous availability depends on the mode and the position in
    // the current list: re-check it whenever one of those changes.
    for(auto signal:{&AudioPlayer::radioModeChanged,&AudioPlayer::podcastModeChanged,
                       &AudioPlayer::currentEpisodeChanged,&AudioPlayer::playlistChanged}){
        connect(this,signal,this,&AudioPlayer::navigationChanged);
    }

    //Radio auto-reconnect timer
    m_reconnectTimer=new QTimer(this);
    m_reconnectTimer->setSingleShot(true);
    m_reconnectTimer->setInterval(kReconnectDelayMs);
    connect(m_reconnectTimer,&QTimer::timeout,this,[this](){
        if(!m_isRadioMode || m_currentStationIndex<0){
            return;
        }
        const QVariantMap station=m_radioStations[m_currentStationIndex].toMap();
        qCInfo(mediaPlayer)<<"Reconnect attempt"<<m_reconnectAttempts
                            <<"of"<<kMaxReconnectAttempts
                            <<"to station:"<<m_currentStationName;
        setSource(QUrl(station.value("url").toString()));
        m_mediaPlayer->play();
    });

    //Error Handling
    connect(m_mediaPlayer,&QMediaPlayer::errorOccurred,this,
            [this](QMediaPlayer::Error err){
                if(err==QMediaPlayer::NoError){
                    return;
                }
                // a radio stream that drops is retried silently;
                // the user only sees an error if all retries fail
                if(m_isRadioMode && (err==QMediaPlayer::NetworkError ||
                                     err==QMediaPlayer::ResourceError)){
                    qCWarning(mediaPlayer)<<"Radio stream error:"
                                           <<m_mediaPlayer->errorString();
                    scheduleRadioReconnect();
                    return;
                }
                m_errorString=m_mediaPlayer->errorString();
                qCWarning(mediaPlayer)<<"Playback Error: "<<m_errorString;
                emit errorOccurred();
            });

    //metaData
    connect(m_mediaPlayer,&QMediaPlayer::metaDataChanged,this,
            [this](){
                QMediaMetaData metaData=m_mediaPlayer->metaData();
                m_audioTitle=metaData.stringValue(QMediaMetaData::Title);
                // many files (e.g. converted from video) have no tags at all:
                // show the file name instead of an empty title
                if(m_audioTitle.isEmpty()){
                    m_audioTitle=localFileTitle();
                }
                m_audioAuthor=metaData.stringValue(QMediaMetaData::ContributingArtist);
                m_audioAlbum=metaData.stringValue(QMediaMetaData::AlbumTitle);
                m_audioType=metaData.stringValue(QMediaMetaData::Genre);
                emit metaDataChanged();
                qCDebug(mediaPlayer)<<"Title  : "<<m_audioTitle
                                     <<"Author: "<<m_audioAuthor
                                     <<"Album : "<<m_audioAlbum
                                     <<"Genre : "<<m_audioType;

            });

    connect(m_mediaPlayer,&QMediaPlayer::mediaStatusChanged,this,
            [this](QMediaPlayer::MediaStatus status){
                if(status==QMediaPlayer::EndOfMedia){
                    if(m_isRadioMode){
                        // a live stream should never end: it dropped
                        qCWarning(mediaPlayer)<<"Radio stream ended unexpectedly";
                        scheduleRadioReconnect();
                    }else if(m_isPodcastMode){
                        // an episode is finished: stop, don't jump to another one
                        qCInfo(mediaPlayer)<<"Episode finished:"<<m_currentEpisodeTitle;
                    }else{
                        next();
                    }
                }else if(status==QMediaPlayer::BufferedMedia && m_isRadioMode
                           && m_radioReconnecting){
                    qCInfo(mediaPlayer)<<"Reconnected to station:"<<m_currentStationName;
                    resetRadioReconnect();
                }});

    // category is shown as a tab in the station picker.
    // Tabs appear in the order a category first shows up here.
    m_radioStations = {
        // ---- Quran ----
        QVariantMap{
            {"name", "Quran Radio Cairo"},
            {"country", "🇪🇬 Egypt"},
            {"category", "Quran"},
            {"url", "http://n12.radiojar.com/8s5u5tpdtwzuv"}
        },
        QVariantMap{
            {"name", "Saudi Quran Radio"},
            {"country", "🇸🇦 Saudi Arabia"},
            {"category", "Quran"},
            {"url", "http://live.mp3quran.net:8008/"}
        },
        QVariantMap{
            {"name", "Quran Radio Nablus"},
            {"country", "🇵🇸 Palestine"},
            {"category", "Quran"},
            {"url", "http://www.quran-radio.org:8002/"}
        },
        QVariantMap{
            {"name", "Quran Radio"},
            {"country", "🇸🇦 Saudi Arabia"},
            {"category", "Quran"},
            {"url", "http://live.mp3quran.net:8002/"}
        },
        // ---- News ----
        QVariantMap{
            {"name", "Al Jazeera Arabic"},
            {"country", "🇶🇦 Qatar"},
            {"category", "News"},
            {"url", "https://live-hls-audio-web-aja.getaj.net/VOICE-AJA/index.m3u8"}
        },
        QVariantMap{
            {"name", "BBC Arabic"},
            {"country", "🇬🇧 United Kingdom"},
            {"category", "News"},
            {"url", "https://stream.live.vc.bbcmedia.co.uk/bbc_arabic_radio"}
        },
        QVariantMap{
            {"name", "Monte Carlo Doualiya"},
            {"country", "🇫🇷 France"},
            {"category", "News"},
            {"url", "https://montecarlodoualiya128k.ice.infomaniak.ch/mc-doualiya.mp3"}
        },
        QVariantMap{
            {"name", "BBC World Service"},
            {"country", "🇬🇧 United Kingdom"},
            {"category", "News"},
            {"url", "https://stream.live.vc.bbcmedia.co.uk/bbc_world_service"}
        },
        QVariantMap{
            {"name", "NPR News"},
            {"country", "🇺🇸 United States"},
            {"category", "News"},
            {"url", "https://npr-ice.streamguys1.com/live.mp3"}
        }
    };
}

bool AudioPlayer::getPlayingState() const
{
    return m_mediaPlayer->isPlaying();
}

qint64 AudioPlayer::getPosition() const
{
    return m_mediaPlayer->position();
}

qint64 AudioPlayer::getDuration() const
{
    return m_mediaPlayer->duration();
}

bool AudioPlayer::getMuteState() const
{
    return m_audioOutput->isMuted();
}

float AudioPlayer::getVolume() const
{
    return m_audioOutput->volume();
}

QStringList AudioPlayer::getPlaylist() const
{
    return m_playlist;
}

int AudioPlayer::getCurrentPlaylistIndex() const
{
    return m_currentPlaylistIndex;
}

QString AudioPlayer::getAudioTitle() const
{
    return m_audioTitle;
}

QString AudioPlayer::getAudioAuthor() const
{
    return m_audioAuthor;
}

QString AudioPlayer::getAudioAlbum() const
{
    return m_audioAlbum;
}

QString AudioPlayer::getAudioType() const
{
    return m_audioType;
}

QString AudioPlayer::getErrorString() const
{
    return m_errorString;
}


void AudioPlayer::setPosition(qint64 position_ms)
{
    if(position_ms<0 || position_ms>getDuration()){
        qCWarning(mediaPlayer)<<"InvalidPosition: "
                               <<position_ms
                               <<" Duration: "<<getDuration();
        return;
    }
    m_mediaPlayer->setPosition(position_ms);
}

void AudioPlayer::setMuteState(bool mute_state)
{
    m_audioOutput->setMuted(mute_state);
}

void AudioPlayer::setVolume(float volume_level)
{
    m_audioOutput->setVolume(qBound(0.0f,volume_level,1.0f));
}

void AudioPlayer::playPause()
{
    if(getPlayingState()){
        m_mediaPlayer->pause();
    }else{
        m_mediaPlayer->play();
    }
}

void AudioPlayer::stop()
{
    resetRadioReconnect();
    m_mediaPlayer->stop();
}

void AudioPlayer::next()
{
    if(m_isRadioMode){
        nextRadio();
        return;
    }
    if(m_isPodcastMode){
        nextEpisode();
        return;
    }
    if(m_playlist.isEmpty()){
        qCWarning(mediaPlayer)<<"next(): PlayList is Empty";
        m_errorString=QString("PlayList is Empty");
        emit errorOccurred();
        return;
    }
    const int oldIndex=m_currentPlaylistIndex;
    // after the last track, wrap to the first
    m_currentPlaylistIndex=(m_currentPlaylistIndex+1)%m_playlist.size();
    emit currentPlaylistIndexChanged();
    qCInfo(mediaPlayer)<<"next(): track"<<oldIndex<<"->"<<m_currentPlaylistIndex
                        <<m_playlist[m_currentPlaylistIndex];
    setSource(QUrl::fromLocalFile(m_playlist[m_currentPlaylistIndex]));
    m_mediaPlayer->play();
}

void AudioPlayer::previous()
{
    if(m_isRadioMode){
        previousRadio();
        return;
    }
    if(m_isPodcastMode){
        previousEpisode();
        return;
    }
    if(m_playlist.isEmpty()){
        qCWarning(mediaPlayer)<<"previous(): PlayList is Empty";
        m_errorString=QString("PlayList is Empty");
        emit errorOccurred();
        return;
    }
    const int oldIndex=m_currentPlaylistIndex;
    // before the first track, wrap to the last
    m_currentPlaylistIndex=
        (m_currentPlaylistIndex-1+m_playlist.size())%m_playlist.size();
    emit currentPlaylistIndexChanged();
    qCInfo(mediaPlayer)<<"previous(): track"<<oldIndex<<"->"<<m_currentPlaylistIndex
                        <<m_playlist[m_currentPlaylistIndex];
    setSource(QUrl::fromLocalFile(m_playlist[m_currentPlaylistIndex]));
    m_mediaPlayer->play();
}

void AudioPlayer::loadFolder(const QString &folder_path)
{
    qCDebug(mediaPlayer)<<"InComing UI Folder Path: "<<folder_path;
    QUrl url(folder_path);
    qCDebug(mediaPlayer)<<"QUrl of folder path "<<url;
    QString localFolderPath=url.toLocalFile();
    qCDebug(mediaPlayer)<<"localFolderPath: "<<localFolderPath;

    QDir dir(localFolderPath);
    qCDebug(mediaPlayer)<<"QDir: "<<dir;

    if(!dir.exists()){
        m_errorString=QString("Folder does not exist: %1")
        .arg(localFolderPath);
        qCWarning(mediaPlayer)<<m_errorString;
        emit errorOccurred();
        return;
    }

    QStringList filters={"*.mp3","*.wav","*.m4a","*.aac","*.ogg","*.opus","*.flac"};
    QFileInfoList filteredFiles=dir.entryInfoList(filters,QDir::Files);

    if(filteredFiles.isEmpty()){
        m_errorString=QString("No Audio Files found in: %1")
        .arg(localFolderPath);
        qCWarning(mediaPlayer)<<m_errorString;
        emit errorOccurred();
        return;
    }

    QStringList audioSrcPaths;
    for(auto &file:filteredFiles){
        audioSrcPaths<<file.absoluteFilePath();
    }

    // leave radio mode only once the folder is known to be valid
    resetRadioReconnect();
    setPodcastMode(false);
    m_isRadioMode=false;
    m_currentStationIndex=-1;
    m_currentStationName.clear();
    m_currentRadioStationCountry.clear();
    emit radioModeChanged();
    emit currentRadioStationNameChanged();
    emit currentRadioStationCountryChanged();

    m_playlist=audioSrcPaths;
    m_currentPlaylistIndex=0;
    m_errorString.clear();
    emit errorOccurred();
    emit playlistChanged();
    emit currentPlaylistIndexChanged();

    setSource(QUrl::fromLocalFile(m_playlist[0]));
    qCInfo(mediaPlayer) <<"Loaded "
                        <<m_playlist.size()
                        <<" audio files"
                        <<localFolderPath;
}

QString AudioPlayer::formatTime(qint64 ms) const
{
    // convert ms: 98898985545457 to HH:MM:SS 01:44:
    if(ms<0){
        return "00:00";
    }
    int total_seconds=ms/1000;
    int hrs= total_seconds/3600;
    int min= (total_seconds%3600)/60;
    int seconds =total_seconds%60;

    //1. 44:33  MM:SS
    //2. 05:22:10 HH:MM:SS
    // 00:00:00
    if(hrs>0){
        return QString("%1:%2:%3")
        .arg(hrs,2,10,QChar('0'))
            .arg(min,2,10,QChar('0'))
            .arg(seconds,2,10,QChar('0'));
    }else{
        return QString("%1:%2")
        .arg(min,2,10,QChar('0'))
            .arg(seconds,2,10,QChar('0'));
    }
}

void AudioPlayer::setSource(const QUrl &audioSource)
{
    m_mediaPlayer->stop();
    m_mediaPlayer->setSource(audioSource);
}

//radio


bool AudioPlayer::getRadioMode() const
{
    return m_isRadioMode;
}
QVariantList AudioPlayer::getRadioStations()const
{
    return m_radioStations;
}
QString AudioPlayer::getCurrentRadioStationName()const
{
    return m_currentStationName;
}
bool AudioPlayer::getRadioReconnectingState()const
{
    return m_radioReconnecting;
}

QString AudioPlayer::getCurrentStationCountry() const{
    return m_currentRadioStationCountry;
}

void AudioPlayer::playRadioStation(int radio_station_index){
    if(radio_station_index<0 ||radio_station_index>=m_radioStations.size()){
        qCWarning(mediaPlayer)<<"Invalid radio station index:"<<radio_station_index;
        return;
    }
    const QVariantMap station=m_radioStations[radio_station_index].toMap();
    // the user picked a station: start fresh, cancel any pending retry
    resetRadioReconnect();
    setPodcastMode(false);
    m_isRadioMode=true;
    m_currentStationIndex=radio_station_index;
    m_currentStationName=station.value("name").toString();
    m_currentRadioStationCountry=station.value("country").toString();
    m_currentRadioCategory=station.value("category").toString();

    clearMediaMetaData();
    setSource(QUrl(station.value("url").toString()));
    emit radioModeChanged();
    emit currentRadioStationNameChanged();
    emit currentRadioStationCountryChanged();
    emit currentRadioCategoryChanged();

    m_mediaPlayer->play();

    qCInfo(mediaPlayer)<<"Tuning to station: "<<m_currentStationName;
}
void AudioPlayer::addRadioStation(const QString &name,const QString& url){

}
void AudioPlayer::previousRadio(){
    if(m_radioStations.isEmpty()){
        qCWarning(mediaPlayer)<<"No stations available";
        return;
    }
    // stay inside the current category (Quran -> Quran, News -> News)
    const int prevIndex=findStationInCategory(m_currentStationIndex,-1);
    qCInfo(mediaPlayer)<<"previousRadio(): station"<<m_currentStationIndex
                        <<"->"<<prevIndex<<"in"<<m_currentRadioCategory;
    playRadioStation(prevIndex);
}

void AudioPlayer::nextRadio(){
    if(m_radioStations.isEmpty()){
        qCWarning(mediaPlayer)<<"No stations available";
        return;
    }
    // stay inside the current category (Quran -> Quran, News -> News)
    const int nextIndex=findStationInCategory(m_currentStationIndex,+1);
    qCInfo(mediaPlayer)<<"nextRadio(): station"<<m_currentStationIndex
                        <<"->"<<nextIndex<<"in"<<m_currentRadioCategory;
    playRadioStation(nextIndex);
}

// Walk from 'from' in direction 'step' (+1/-1), wrapping around, and return
// the first station with the current category. If it is the only station
// of its category, 'from' itself is returned.
int AudioPlayer::findStationInCategory(int from, int step) const{
    const int size=m_radioStations.size();
    for(int i=1;i<=size;++i){
        const int candidate=((from+step*i)%size+size)%size;
        const QString category=
            m_radioStations[candidate].toMap().value("category").toString();
        if(category==m_currentRadioCategory){
            return candidate;
        }
    }
    return from;
}

QStringList AudioPlayer::getRadioCategories() const{
    QStringList categories;
    for(const QVariant &station:m_radioStations){
        const QString category=station.toMap().value("category").toString();
        if(!categories.contains(category)){
            categories<<category;
        }
    }
    return categories;
}

QString AudioPlayer::getCurrentRadioCategory() const{
    return m_currentRadioCategory;
}

QVariantList AudioPlayer::stationsInCategory(const QString &category) const{
    QVariantList result;
    for(int i=0;i<m_radioStations.size();++i){
        QVariantMap station=m_radioStations[i].toMap();
        if(station.value("category").toString()==category){
            station.insert("index",i);
            result<<station;
        }
    }
    return result;
}

void AudioPlayer::clearMediaMetaData(){
    m_audioTitle.clear();
    m_audioAuthor.clear();
    m_audioAlbum.clear();
    m_audioType.clear();
    emit metaDataChanged();
}


void AudioPlayer::scheduleRadioReconnect(){
    if(!m_isRadioMode || m_reconnectTimer->isActive()){
        return; // not radio, or a retry is already pending
    }
    if(m_reconnectAttempts>=kMaxReconnectAttempts){
        qCWarning(mediaPlayer)<<"Giving up on station:"<<m_currentStationName;
        resetRadioReconnect();
        m_errorString=QString("Could not reconnect to %1").arg(m_currentStationName);
        emit errorOccurred();
        return;
    }
    ++m_reconnectAttempts;
    setRadioReconnectingState(true);
    qCInfo(mediaPlayer)<<"Reconnecting in"<<kReconnectDelayMs<<"ms";
    m_reconnectTimer->start();
}

void AudioPlayer::resetRadioReconnect(){
    m_reconnectTimer->stop();
    m_reconnectAttempts=0;
    setRadioReconnectingState(false);
}

void AudioPlayer::setRadioReconnectingState(bool reconnecting){
    if(m_radioReconnecting==reconnecting){
        return;
    }
    m_radioReconnecting=reconnecting;
    emit radioReconnectingStateChanged();
}

//podcast
bool AudioPlayer::getPodcastMode() const{
    return m_isPodcastMode;
}

QString AudioPlayer::getCurrentPodcastName() const{
    return m_currentPodcastName;
}

QString AudioPlayer::getCurrentEpisodeTitle() const{
    return m_currentEpisodeTitle;
}

QString AudioPlayer::getCurrentEpisodeUrl() const{
    return m_currentEpisodeUrl;
}

void AudioPlayer::playPodcastEpisode(const QVariantList &episodes,
                                     int episode_index,
                                     const QString &podcast_name){
    if(episode_index<0 || episode_index>=episodes.size()){
        qCWarning(mediaPlayer)<<"Invalid episode index:"<<episode_index;
        return;
    }
    const QVariantMap episode=episodes[episode_index].toMap();

    // leave radio mode (a podcast is not live: it can be seeked)
    if(m_isRadioMode){
        resetRadioReconnect();
        m_isRadioMode=false;
        m_currentStationIndex=-1;
        m_currentStationName.clear();
        m_currentRadioStationCountry.clear();
        emit radioModeChanged();
        emit currentRadioStationNameChanged();
        emit currentRadioStationCountryChanged();
    }

    m_podcastEpisodes=episodes;
    m_currentEpisodeIndex=episode_index;
    m_currentPodcastName=podcast_name;
    m_currentEpisodeTitle=episode.value("title").toString();
    m_currentEpisodeUrl=episode.value("url").toString();
    setPodcastMode(true);
    emit currentEpisodeChanged();

    clearMediaMetaData();
    setSource(QUrl(m_currentEpisodeUrl));
    m_mediaPlayer->play();
    qCInfo(mediaPlayer)<<"Playing episode"<<episode_index<<"of"<<podcast_name
                        <<":"<<m_currentEpisodeTitle;
}

// episodes are listed newest first, so "next" is the older one below
void AudioPlayer::nextEpisode(){
    if(m_podcastEpisodes.isEmpty()){
        qCWarning(mediaPlayer)<<"nextEpisode(): no episodes";
        return;
    }
    if(m_currentEpisodeIndex+1>=m_podcastEpisodes.size()){
        qCInfo(mediaPlayer)<<"nextEpisode(): already at the oldest loaded episode";
        return;
    }
    qCInfo(mediaPlayer)<<"nextEpisode(): episode"<<m_currentEpisodeIndex
                        <<"->"<<m_currentEpisodeIndex+1;
    playPodcastEpisode(m_podcastEpisodes,m_currentEpisodeIndex+1,m_currentPodcastName);
}

// "previous" is the newer episode above
void AudioPlayer::previousEpisode(){
    if(m_podcastEpisodes.isEmpty()){
        qCWarning(mediaPlayer)<<"previousEpisode(): no episodes";
        return;
    }
    if(m_currentEpisodeIndex<=0){
        qCInfo(mediaPlayer)<<"previousEpisode(): already at the newest episode";
        return;
    }
    qCInfo(mediaPlayer)<<"previousEpisode(): episode"<<m_currentEpisodeIndex
                        <<"->"<<m_currentEpisodeIndex-1;
    playPodcastEpisode(m_podcastEpisodes,m_currentEpisodeIndex-1,m_currentPodcastName);
}

void AudioPlayer::setPodcastMode(bool podcast_mode){
    if(m_isPodcastMode==podcast_mode){
        return;
    }
    m_isPodcastMode=podcast_mode;
    if(!podcast_mode){
        m_podcastEpisodes.clear();
        m_currentEpisodeIndex=-1;
        m_currentPodcastName.clear();
        m_currentEpisodeTitle.clear();
        m_currentEpisodeUrl.clear();
        emit currentEpisodeChanged();
    }
    emit podcastModeChanged();
}

// File name without folder and extension, for local files without a Title tag.
// Empty in radio/podcast mode (they have their own title).
QString AudioPlayer::localFileTitle() const{
    if(m_isRadioMode || m_isPodcastMode ||
        m_currentPlaylistIndex<0 || m_currentPlaylistIndex>=m_playlist.size()){
        return QString();
    }
    return QFileInfo(m_playlist[m_currentPlaylistIndex]).completeBaseName();
}

// Local playlists and radio categories wrap around, so they can always move
// while they have items. Podcast episodes stop at both ends of the list.
bool AudioPlayer::canGoNext() const{
    if(m_isRadioMode){
        return !m_radioStations.isEmpty();
    }
    if(m_isPodcastMode){
        return m_currentEpisodeIndex+1<m_podcastEpisodes.size();
    }
    return !m_playlist.isEmpty();
}

bool AudioPlayer::canGoPrevious() const{
    if(m_isRadioMode){
        return !m_radioStations.isEmpty();
    }
    if(m_isPodcastMode){
        return m_currentEpisodeIndex>0;
    }
    return !m_playlist.isEmpty();
}
