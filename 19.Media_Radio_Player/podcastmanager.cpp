#include "podcastmanager.h"
#include <QLoggingCategory>
#include <QXmlStreamReader>
#include <QNetworkRequest>
#include <QDateTime>
#include <QLocale>
Q_LOGGING_CATEGORY(podcast,"app.podcast")

PodcastManager::PodcastManager(QObject *parent): QObject{parent}
{
    m_network=new QNetworkAccessManager(this);
    m_network->setTransferTimeout(kTimeoutMs);

    // Add a podcast here: any public RSS feed with audio <enclosure>s works.
    m_podcasts = {
        // ---- Islamic ----
        QVariantMap{
            {"name", "الشيخ أمجد سمير"},
            {"category", "🕌 Islamic"},
            {"author", "Amgad Samir"},
            {"feedUrl", "https://anchor.fm/s/105b13b94/podcast/rss"}
        },
        // ---- Self-development ----
        QVariantMap{
            {"name", "ياسر الحزيمي"},
            {"category", "🌱 Self-development"},
            {"author", "Yasser Al-Hazimi"},
            {"feedUrl", "https://feeds.acast.com/public/shows/6b05e094e451f8103c9d5868"}
        },
        // ---- Science ----
        QVariantMap{
            {"name", "الدحيح"},
            {"category", "🔬 Science"},
            {"author", "El Daheeh"},
            {"feedUrl", "https://feeds.simplecast.com/97g_Tzxn"}
        },
        // ---- Talk ----
        QVariantMap{
            {"name", "فنجان"},
            {"category", "🎙 Talk"},
            {"author", "Thmanyah"},
            {"feedUrl", "https://files.hosting.thmanyah.com/podcasts/89/1713955813943-768/rss-feed.rss"}
        },
        // ---- Sports ----
        QVariantMap{
            {"name", "مرتدة"},
            {"category", "⚽ Sports"},
            {"author", "Thmanyah"},
            {"feedUrl", "https://files.hosting.thmanyah.com/podcasts/82/1713788770433-974/rss-feed.rss"}
        },
        QVariantMap{
            {"name", "أثير الكرة"},
            {"category", "⚽ Sports"},
            {"author", "Sky News Arabia"},
            {"feedUrl", "https://www.spreaker.com/show/4564494/episodes/feed"}
        },
        QVariantMap{
            {"name", "Football Daily"},
            {"category", "⚽ Sports"},
            {"author", "BBC Radio 5 Live"},
            {"feedUrl", "https://podcasts.files.bbci.co.uk/p02nrsln.rss"}
        },
        // ---- Technology ----
        QVariantMap{
            {"name", "ذكاء مش اصطناعي"},
            {"category", "💻 Technology"},
            {"author", "Al Mashhad"},
            {"feedUrl", "https://media.podeo.co/rss/MzIzMDI"}
        },
        QVariantMap{
            {"name", "The Vergecast"},
            {"category", "💻 Technology"},
            {"author", "The Verge"},
            {"feedUrl", "https://feeds.megaphone.fm/vergecast"}
        },
        // ---- Economics ----
        QVariantMap{
            {"name", "Planet Money"},
            {"category", "📈 Economics"},
            {"author", "NPR"},
            {"feedUrl", "https://feeds.npr.org/510289/podcast.xml"}
        }
    };
}

QVariantList PodcastManager::getPodcasts() const
{
    return m_podcasts;
}

QVariantList PodcastManager::getEpisodes() const
{
    return m_episodes;
}

int PodcastManager::getCurrentPodcastIndex() const
{
    return m_currentPodcastIndex;
}

QString PodcastManager::getCurrentPodcastName() const
{
    if(m_currentPodcastIndex<0){
        return QString();
    }
    return m_podcasts[m_currentPodcastIndex].toMap().value("name").toString();
}

bool PodcastManager::getLoadingState() const
{
    return m_loading;
}

QString PodcastManager::getErrorString() const
{
    return m_errorString;
}

void PodcastManager::loadEpisodes(int podcast_index)
{
    if(podcast_index<0 || podcast_index>=m_podcasts.size()){
        qCWarning(podcast)<<"Invalid podcast index:"<<podcast_index;
        return;
    }
    // only one feed at a time: drop a request that is still running
    if(m_reply){
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
    }

    m_currentPodcastIndex=podcast_index;
    m_episodes.clear();
    emit episodesChanged();

    const QUrl feedUrl(m_podcasts[podcast_index].toMap().value("feedUrl").toString());
    QNetworkRequest request(feedUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader, "AudioPlayer/0.1");

    qCInfo(podcast)<<"Downloading feed:"<<getCurrentPodcastName()<<feedUrl;
    setLoadingState(true);
    m_reply=m_network->get(request);
    QNetworkReply *reply=m_reply;
    connect(reply,&QNetworkReply::finished,this,[this,reply](){
        onFeedDownloaded(reply);
    });
}

void PodcastManager::clearEpisodes()
{
    if(m_reply){
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
    }
    setLoadingState(false);
    m_currentPodcastIndex=-1;
    m_episodes.clear();
    emit episodesChanged();
}

void PodcastManager::onFeedDownloaded(QNetworkReply *reply)
{
    reply->deleteLater();

    if(reply->error()!=QNetworkReply::NoError){
        m_errorString=QString("Could not load %1: %2")
                            .arg(getCurrentPodcastName(),reply->errorString());
        qCWarning(podcast)<<m_errorString;
        setLoadingState(false);
        emit errorOccurred();
        return;
    }

    QString parseError;
    m_episodes=parseFeed(reply->readAll(),&parseError);
    if(!parseError.isEmpty()){
        m_errorString=QString("Invalid feed for %1: %2")
                            .arg(getCurrentPodcastName(),parseError);
        qCWarning(podcast)<<m_errorString;
        emit errorOccurred();
    }else if(m_episodes.isEmpty()){
        m_errorString=QString("No episodes found in %1").arg(getCurrentPodcastName());
        qCWarning(podcast)<<m_errorString;
        emit errorOccurred();
    }
    qCInfo(podcast)<<"Loaded"<<m_episodes.size()<<"episodes of"<<getCurrentPodcastName();
    emit episodesChanged();
    // last, so "not loading" always means the list is final
    setLoadingState(false);
}

// RSS layout we care about:
//   <item>
//     <title>..</title> <pubDate>..</pubDate> <itunes:duration>..</itunes:duration>
//     <enclosure url="https://...mp3" type="audio/mpeg"/>
//   </item>
QVariantList PodcastManager::parseFeed(const QByteArray &xml, QString *error) const
{
    QVariantList episodes;
    QXmlStreamReader reader(xml);
    QVariantMap episode;
    bool inItem=false;

    while(!reader.atEnd() && episodes.size()<kMaxEpisodes){
        reader.readNext();
        if(reader.isStartElement()){
            const auto tag=reader.qualifiedName();
            if(tag==u"item"){
                inItem=true;
                episode.clear();
            }else if(!inItem){
                continue;   // channel-level tags are not needed
            }else if(tag==u"title"){
                episode["title"]=reader.readElementText(
                    QXmlStreamReader::IncludeChildElements).trimmed();
            }else if(tag==u"pubDate"){
                QString pubDate=reader.readElementText().trimmed();
                // "... GMT" is valid RFC 2822 but Qt only parses "+0000"
                if(pubDate.endsWith(u" GMT") || pubDate.endsWith(u" UTC")){
                    pubDate=pubDate.left(pubDate.size()-4)+u" +0000";
                }
                const QDateTime date=QDateTime::fromString(pubDate,Qt::RFC2822Date);
                episode["date"]=date.isValid() ?
                    QLocale().toString(date.date(),QLocale::ShortFormat) : QString();
            }else if(tag==u"itunes:duration"){
                episode["duration"]=formatDuration(reader.readElementText());
            }else if(tag==u"enclosure"){
                const auto type=reader.attributes().value("type");
                // some feeds also attach images or video: keep audio only
                if(type.isEmpty() || type.startsWith(u"audio")){
                    episode["url"]=reader.attributes().value("url").toString();
                }
            }
        }else if(reader.isEndElement() && reader.qualifiedName()==u"item"){
            inItem=false;
            if(!episode.value("url").toString().isEmpty()){
                episodes<<episode;
            }
        }
    }
    if(reader.hasError() && episodes.isEmpty()){
        *error=reader.errorString();
    }
    return episodes;
}

// itunes:duration is either seconds ("1820") or clock time ("30:20", "1:02:10")
QString PodcastManager::formatDuration(const QString &itunesDuration)
{
    const QString text=itunesDuration.trimmed();
    if(text.isEmpty() || text.contains(':')){
        return text;
    }
    bool ok=false;
    const int total=text.toInt(&ok);
    if(!ok){
        return text;
    }
    const int hrs=total/3600, min=(total%3600)/60, sec=total%60;
    return hrs>0 ? QString("%1:%2:%3").arg(hrs).arg(min,2,10,QChar('0'))
                                       .arg(sec,2,10,QChar('0'))
                 : QString("%1:%2").arg(min).arg(sec,2,10,QChar('0'));
}

void PodcastManager::setLoadingState(bool loading)
{
    if(m_loading==loading){
        return;
    }
    m_loading=loading;
    emit loadingStateChanged();
}
