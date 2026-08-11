#include "audioplayer.h"
#include <QDebug>
#include <QLoggingCategory>
#include <QMediaMetaData>
#include <QDir>
Q_DECLARE_LOGGING_CATEGORY(mediaPlayer)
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

    //Error Hnadling
    connect(m_mediaPlayer,&QMediaPlayer::errorOccurred,this,
            [this](QMediaPlayer::Error err){
                if(err!=QMediaPlayer::NoError){
                    m_errorString=m_mediaPlayer->errorString();
                    qCWarning(mediaPlayer)<<"Playback Error: "<<m_errorString;
                    emit errorOccurred();
                }
            });

    //metaData
    connect(m_mediaPlayer,&QMediaPlayer::metaDataChanged,this,
            [this](){
                QMediaMetaData metaData=m_mediaPlayer->metaData();
                m_audioTitle=metaData.stringValue(QMediaMetaData::Title);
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
                    next();
                }});

    m_radioStations = {
        QVariantMap{
            {"name", "Quran Radio Cairo"},
            {"country", "🇪🇬 Egypt"},
            {"url", "http://n12.radiojar.com/8s5u5tpdtwzuv"},
        },
        QVariantMap{
            {"name", "Saudi Quran Radio"},
            {"country", "🇸🇦 Saudi Arabia"},
            {"url", "http://live.mp3quran.net:8008/"}
        },
        QVariantMap{
            {"name", "Quran Radio Nablus"},
            {"country", "🇵🇸 Palestine"},
            {"url", "http://www.quran-radio.org:8002/"}
        },
        QVariantMap{
            {"name", "Quran Radio"},
            {"country", "🇸🇦 Saudi Arabia"},
            {"url", "http://live.mp3quran.net:8002/"}
        }
    };
    emit radioStationsChanged();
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
    m_mediaPlayer->stop();
}

void AudioPlayer::next()
{

    if(m_isRadioMode==true){
        nextRadio() ;
        return;
    }

    if(m_playlist.isEmpty()){
        qCWarning(mediaPlayer)<<"PlayList is Empty";
        m_errorString=QString("PlayList is Empty");
        emit errorOccurred();
        return;
    }
    m_currentPlaylistIndex=(m_currentPlaylistIndex+1)%m_playlist.size();
    emit CurrentPlaylistIndexChanged();
    setSource(m_playlist[m_currentPlaylistIndex]);
    m_mediaPlayer->play();
    qCInfo(mediaPlayer)<<"Playing local file: "<<m_playlist[m_currentPlaylistIndex];
}

void AudioPlayer::previous()
{

    if(m_isRadioMode==true){
        previousRadio() ;
        return;
    }
    if(m_playlist.isEmpty()){
        qCWarning(mediaPlayer)<<"PlayList is Empty";
        m_errorString=QString("PlayList is Empty");
        emit errorOccurred();
        return;
    }
    m_currentPlaylistIndex=
        (m_currentPlaylistIndex-1+m_playlist.size())%m_playlist.size();
    emit CurrentPlaylistIndexChanged();
    setSource(m_playlist[m_currentPlaylistIndex]);
    m_mediaPlayer->play();
    qCInfo(mediaPlayer)<<"Playing local file: "<<m_playlist[m_currentPlaylistIndex];
}

void AudioPlayer::loadFolder(const QString &folder_path)
{

    m_isRadioMode=false;
    m_currentStationName.clear();
    emit radioModeChanged();
    emit currentRadioStationNameChanged();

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

    QStringList filters={"*.mp3","*.wav","*.m4a"};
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

    m_playlist=audioSrcPaths;
    m_currentPlaylistIndex=0;
    m_errorString.clear();
    emit playlistChanged();
    emit CurrentPlaylistIndexChanged();

    setSource(m_playlist[0]);
    qCInfo(mediaPlayer) <<"Loaded "
                        <<m_playlist.size()
                        <<" audio files"
                        <<localFolderPath;
}

QString AudioPlayer::formatTime(qint64 ms)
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

void AudioPlayer::setSource(const QString audioSource)
{
    m_mediaPlayer->stop();
    m_mediaPlayer->setSource(QUrl(audioSource));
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
    if(radio_station_index<0 ||radio_station_index>m_radioStations.size()){
        qCWarning(mediaPlayer)<<"Invaild radio dtation index";
        return;
    }
    const QVariantMap station=m_radioStations[radio_station_index].toMap();
    m_isRadioMode=true;
    m_currentStationIndex=radio_station_index;
    m_currentStationName=station.value("name").toString();
    m_currentRadioStationCountry=station.value("country").toString();

    clearMediaMetaData();
    QString radioSrc=station.value("url").toString();
    setSource(radioSrc);
    emit radioModeChanged();
    emit currentRadioStationNameChanged();

    m_mediaPlayer->play();

    qCInfo(mediaPlayer)<<"Tunning to station: "<<m_currentStationName;
}
void AudioPlayer::addRadioStation(const QString &name,const QString& url){

}
void AudioPlayer::previousRadio(){
    if(m_radioStations.isEmpty()){
        qCWarning(mediaPlayer)<<"No stations Availabe";
        return;
    }
    if(m_isRadioMode==false){
        qCWarning(mediaPlayer)<<"No Radio Mode, u are in Media mode";
        return;
    }

    m_currentStationIndex=
        (m_currentStationIndex-1+m_radioStations.size())%m_radioStations.size();

    playRadioStation(m_currentStationIndex);

}
void AudioPlayer::nextRadio(){
    if(m_radioStations.isEmpty()){
        qCWarning(mediaPlayer)<<"No stations Availabe";
        return;
    }
    if(m_isRadioMode==false){
        qCWarning(mediaPlayer)<<"No Radio Mode, u are in Media mode";
        return;
    }

    m_currentStationIndex=
        (m_currentStationIndex+1)%m_radioStations.size();

    playRadioStation(m_currentStationIndex);

}
void AudioPlayer::clearMediaMetaData(){
    m_audioTitle.clear();
    m_audioAuthor.clear();
    m_audioAlbum.clear();
    m_audioType.clear();
    emit QMediaMetaData();
}

