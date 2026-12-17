#ifndef PODCASTMANAGER_H
#define PODCASTMANAGER_H

#include <QObject>
#include <QPointer>
#include <QtQml/qqml.h>
#include <QNetworkAccessManager>
#include <QNetworkReply>

// Downloads a podcast RSS feed and turns its <item>s into a list of
// episodes for QML. It does not play anything: AudioPlayer does that.
class PodcastManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // fixed list of podcasts: {name, category, author, feedUrl}
    Q_PROPERTY(QVariantList podcasts READ getPodcasts CONSTANT FINAL)
    // episodes of the loaded podcast: {title, url, date, duration}, newest first
    Q_PROPERTY(QVariantList episodes READ getEpisodes NOTIFY episodesChanged FINAL)
    Q_PROPERTY(int currentPodcastIndex READ
                   getCurrentPodcastIndex NOTIFY episodesChanged FINAL)
    Q_PROPERTY(QString currentPodcastName READ
                   getCurrentPodcastName NOTIFY episodesChanged FINAL)
    Q_PROPERTY(bool loading READ getLoadingState NOTIFY loadingStateChanged FINAL)
    Q_PROPERTY(QString errorString READ getErrorString NOTIFY errorOccurred FINAL)

public:
    explicit PodcastManager(QObject *parent = nullptr);

/*============ Getters =============*/
    QVariantList getPodcasts() const;
    QVariantList getEpisodes() const;
    int getCurrentPodcastIndex() const;
    QString getCurrentPodcastName() const;
    bool getLoadingState() const;
    QString getErrorString() const;

/*=============== Control Methods ===============*/
    Q_INVOKABLE void loadEpisodes(int podcast_index);
    // go back from the episode list to the podcast list
    Q_INVOKABLE void clearEpisodes();

signals:
    void episodesChanged();
    void loadingStateChanged();
    void errorOccurred();

private:
    static constexpr int kMaxEpisodes=30;
    static constexpr int kTimeoutMs=15000;

    QNetworkAccessManager* m_network;
    QPointer<QNetworkReply> m_reply;   // the request in flight, if any

    QVariantList m_podcasts;
    QVariantList m_episodes;
    int m_currentPodcastIndex=-1;
    bool m_loading=false;
    QString m_errorString;

    void onFeedDownloaded(QNetworkReply *reply);
    QVariantList parseFeed(const QByteArray &xml, QString *error) const;
    static QString formatDuration(const QString &itunesDuration);
    void setLoadingState(bool loading);
};

#endif // PODCASTMANAGER_H
