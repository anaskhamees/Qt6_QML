# Media, Radio & Podcast Player — Qt 6 / QML

A step-by-step guide to building a desktop audio player with **Qt 6**, **QML** and a **C++ backend**.
Each step adds one feature on top of the previous one, so you can build the app yourself in the same order.

| Feature | What you learn |
|---|---|
| Local playlist from a folder | `QMediaPlayer`, `QAudioOutput`, `QDir`, `FolderDialog` |
| Progress, volume, mute | `Q_PROPERTY` with `WRITE`, `Slider`, `Binding` |
| Track metadata | `QMediaMetaData` |
| Sharp icons at any size | SVG + `sourceSize`, inline QML `component` |
| UI that scales with the window | one scale factor + a `dp()` helper |
| Internet radio with categories | `QVariantList` / `QVariantMap` models, `TabBar` |
| Auto-reconnect for dropped streams | `QTimer`, media status handling |
| Podcasts from RSS feeds | `QNetworkAccessManager`, `QXmlStreamReader` |
| Error banner | `Connections`, `Timer` |
| Splitting the UI into files | `required property`, signals, singletons |

---

## Requirements

- **Qt 6.8 or newer** (tested with Qt 6.12.1, desktop GCC 64-bit)
- Qt modules: **Quick**, **Multimedia**, **Network**, **Svg**
- CMake 3.16+
- An internet connection for radio and podcasts

## Build and run

From Qt Creator: open `CMakeLists.txt`, then **Build → Run**.

From a terminal:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=~/Qt/6.12.1/gcc_64
cmake --build build -j
./build/appaudio_player_live
```

## Project structure

```
19.Media_Radio_Player/
├── CMakeLists.txt        build script, QML module, icons
├── main.cpp              starts the QML engine
├── Main.qml              the window: creates the backends, puts the pieces together
├── qml/
│   ├── Theme.qml             singleton: scale factor, sizes, colours, icon paths
│   ├── IconButton.qml        clickable SVG icon
│   ├── NowPlaying.qml        app icon + title / author / genre
│   ├── ProgressRow.qml       elapsed time, seek slider, remaining time or LIVE
│   ├── ControlBar.qml        bottom row: places the three groups below
│   ├── SourceButtons.qml     folder, radio, podcast buttons
│   ├── TransportControls.qml Prev, Play/Pause, Stop, Next
│   ├── VolumeControl.qml     mute, volume slider, percentage
│   ├── StationPopup.qml      radio picker with category tabs
│   ├── PodcastPopup.qml      podcast list, then episode list
│   └── ErrorBanner.qml       red banner with auto-hide timer
├── audioplayer.h/.cpp    playback: local files, radio, podcast episodes
├── podcastmanager.h/.cpp downloads RSS feeds and lists episodes
└── icons/*.svg           UI icons
```

Steps 1–13 build the whole UI in `Main.qml`, which is the quickest way to get something on screen. Step 14 then splits it into the files above.

The C++ side is split by responsibility:

- **`AudioPlayer`** plays audio. It knows about three modes: local playlist, radio, podcast.
- **`PodcastManager`** only talks to the network and reads RSS. It never plays anything.

QML connects the two: it asks `PodcastManager` for episodes and hands the chosen one to `AudioPlayer`.

---

## Step 1 — Create the project

Create a **Qt Quick Application** (CMake) in Qt Creator, then shape `CMakeLists.txt` like this:

```cmake
find_package(Qt6 REQUIRED COMPONENTS Quick Multimedia Network Svg)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appaudio_player_live main.cpp)

# RESOURCES needs a list of files, not a folder: let CMake collect the icons.
# CONFIGURE_DEPENDS re-checks the folder on every build.
file(GLOB ICON_FILES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} icons/*.svg)

qt_add_qml_module(appaudio_player_live
    URI audio_player_live
    QML_FILES Main.qml
    SOURCES   audioplayer.h audioplayer.cpp
              podcastmanager.h podcastmanager.cpp
    RESOURCES ${ICON_FILES}
)

target_link_libraries(appaudio_player_live
    PRIVATE Qt6::Quick Qt6::Multimedia Qt6::Network Qt6::Svg)
```

Why each module:

- **Multimedia**: `QMediaPlayer` and `QAudioOutput`.
- **Network**: downloading podcast feeds.
- **Svg**: lets `Image` load `.svg` files. Linking it also makes sure the SVG plugin is deployed with the app.

`main.cpp` loads `Main.qml` from the module:

```cpp
QQmlApplicationEngine engine;
engine.loadFromModule("audio_player_live", "Main");
```

Because the sources are listed under `qt_add_qml_module`, any class marked `QML_ELEMENT` is available in QML after `import audio_player_live`. No `qmlRegisterType` call is needed.

---

## Step 2 — The `AudioPlayer` backend

`AudioPlayer` wraps a `QMediaPlayer` and a `QAudioOutput`, and exposes their state as properties:

```cpp
class AudioPlayer : public QObject
{
    Q_OBJECT
    QML_ELEMENT   // usable in QML as: AudioPlayer { }

    Q_PROPERTY(bool   playing  READ getPlayingState NOTIFY playingStateChanged FINAL)
    Q_PROPERTY(qint64 position READ getPosition WRITE setPosition NOTIFY positionChanged FINAL)
    Q_PROPERTY(qint64 duration READ getDuration NOTIFY durationChanged FINAL)
    Q_PROPERTY(bool   muted    READ getMuteState WRITE setMuteState NOTIFY muteStateChanged FINAL)
    Q_PROPERTY(float  volume   READ getVolume WRITE setVolume NOTIFY volumeChanged FINAL)
    ...
public:
    Q_INVOKABLE void playPause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    ...
};
```

In the constructor, forward Qt's signals to your own. Then QML bindings update automatically:

```cpp
m_mediaPlayer = new QMediaPlayer(this);
m_audioOutput = new QAudioOutput(this);
m_mediaPlayer->setAudioOutput(m_audioOutput);

connect(m_mediaPlayer, &QMediaPlayer::positionChanged, this, &AudioPlayer::positionChanged);
connect(m_mediaPlayer, &QMediaPlayer::durationChanged, this, &AudioPlayer::durationChanged);
connect(m_mediaPlayer, &QMediaPlayer::playingChanged,  this, &AudioPlayer::playingStateChanged);
connect(m_audioOutput, &QAudioOutput::mutedChanged,    this, &AudioPlayer::muteStateChanged);
connect(m_audioOutput, &QAudioOutput::volumeChanged,   this, &AudioPlayer::volumeChanged);
```

Use it in QML:

```qml
import audio_player_live

Window {
    AudioPlayer { id: mediaPlayer }
}
```

> **Rule of thumb:** every `Q_PROPERTY` needs a `NOTIFY` signal that is really emitted whenever the value changes. If it is never emitted, the QML side silently shows stale data.

---

## Step 3 — Play a folder of audio files

A `FolderDialog` gives you a folder URL. The backend lists the audio files in it:

```qml
FolderDialog {
    id: folderDialogId
    onAccepted: mediaPlayer.loadFolder(selectedFolder)
}
```

```cpp
void AudioPlayer::loadFolder(const QString &folder_path)
{
    QDir dir(QUrl(folder_path).toLocalFile());
    if (!dir.exists()) { /* report an error, return */ }

    const QFileInfoList files = dir.entryInfoList(
        {"*.mp3", "*.wav", "*.m4a", "*.aac", "*.ogg", "*.opus", "*.flac"}, QDir::Files);
    if (files.isEmpty()) { /* report an error, return */ }

    // Switch modes only now that the folder is known to be valid.
    ...
    m_playlist = /* absolute paths of files */;
    m_currentPlaylistIndex = 0;
    setSource(QUrl::fromLocalFile(m_playlist[0]));
}
```

> **Pitfall:** never build a local file URL with `QUrl(path)`. A file named `Track #1.mp3` breaks, because `#` starts a URL fragment. Always use `QUrl::fromLocalFile(path)`.

`next()` and `previous()` are kept as **separate functions**, each with its own log line. That makes it easy to trace which one ran:

```cpp
void AudioPlayer::next()
{
    ...
    const int oldIndex = m_currentPlaylistIndex;
    // after the last track, wrap to the first
    m_currentPlaylistIndex = (m_currentPlaylistIndex + 1) % m_playlist.size();
    emit currentPlaylistIndexChanged();
    qCInfo(mediaPlayer) << "next(): track" << oldIndex << "->" << m_currentPlaylistIndex;
    setSource(QUrl::fromLocalFile(m_playlist[m_currentPlaylistIndex]));
    m_mediaPlayer->play();
}
```

When a track ends, move on automatically:

```cpp
connect(m_mediaPlayer, &QMediaPlayer::mediaStatusChanged, this,
        [this](QMediaPlayer::MediaStatus status) {
            if (status == QMediaPlayer::EndOfMedia)
                next();
        });
```

---

## Step 4 — Progress slider and time labels

`formatTime()` turns milliseconds into `MM:SS` or `HH:MM:SS`. Mark it `const` because it changes nothing:

```cpp
Q_INVOKABLE QString formatTime(qint64 ms) const;
```

A naive slider (`value: mediaPlayer.position`) fights the user. While you drag, playback keeps moving the handle back. The fix is to follow playback **only while the slider is not pressed**, and to seek once when it is released:

```qml
Slider {
    id: audioProgressId
    from: 0
    to: mediaPlayer.duration

    Binding on value {
        when: !audioProgressId.pressed
        value: mediaPlayer.position
        restoreMode: Binding.RestoreNone
    }
    onPressedChanged: if (!pressed) mediaPlayer.position = value   // mouse
    onMoved:          if (!pressed) mediaPlayer.position = value   // keyboard arrows
}
```

The time labels also show the dragged position, so the user sees where they will land:

```qml
text: mediaPlayer.formatTime(audioProgressId.pressed ? audioProgressId.value
                                                     : mediaPlayer.position)
```

---

## Step 5 — Volume and mute

Both are writable properties, so QML can assign them directly:

```qml
Slider {
    from: 0; to: 1
    value: mediaPlayer.volume
    onMoved: mediaPlayer.volume = value
}

IconButton {
    source: mediaPlayer.muted || mediaPlayer.volume === 0 ? "icons/mute.svg" : "icons/unmute.svg"
    onClicked: mediaPlayer.muted = !mediaPlayer.muted
}
```

Clamp the value in C++ so bad input never reaches the audio output:

```cpp
void AudioPlayer::setVolume(float volume_level)
{
    m_audioOutput->setVolume(qBound(0.0f, volume_level, 1.0f));
}
```

---

## Step 6 — Track metadata

`QMediaPlayer` emits `metaDataChanged` once it has read a file's tags:

```cpp
connect(m_mediaPlayer, &QMediaPlayer::metaDataChanged, this, [this]() {
    const QMediaMetaData metaData = m_mediaPlayer->metaData();
    m_audioTitle  = metaData.stringValue(QMediaMetaData::Title);
    m_audioAuthor = metaData.stringValue(QMediaMetaData::ContributingArtist);
    m_audioAlbum  = metaData.stringValue(QMediaMetaData::AlbumTitle);
    m_audioType   = metaData.stringValue(QMediaMetaData::Genre);

    // Many files (e.g. converted from video) have no tags at all:
    // show the file name instead of an empty title.
    if (m_audioTitle.isEmpty())
        m_audioTitle = localFileTitle();   // QFileInfo(path).completeBaseName()

    emit metaDataChanged();
});
```

> **Check your files:** `ffprobe -show_entries format_tags file.mp3` shows which tags a file really has. If it lists only `encoder=Lavf...`, the file has no title or artist.

> **Pitfall:** `emit` is an empty macro. `emit QMediaMetaData();` compiles, but it only creates and discards an object; no signal is sent. Always emit **your signal**: `emit metaDataChanged();`.

---

## Step 7 — SVG icons that stay sharp

PNG icons look blurry or jagged when scaled. SVG icons are redrawn at any size, **if** you tell `Image` the size to render at with `sourceSize`.

A reusable clickable icon, declared once at the top of `Main.qml`:

```qml
component IconButton: Image {
    id: iconButton
    signal clicked()
    property real size: root.buttonSize
    Layout.preferredWidth: size
    Layout.preferredHeight: size
    sourceSize.width: size     // re-render the SVG at the displayed size
    sourceSize.height: size
    fillMode: Image.PreserveAspectFit
    scale: mouse.pressed ? 0.9 : 1.0
    MouseArea {
        id: mouse
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: iconButton.clicked()
    }
}
```

Use it with a path relative to `Main.qml`; the icons live in the same QML module:

```qml
IconButton { source: "icons/play.svg"; onClicked: mediaPlayer.playPause() }
```

> Step 14 moves `IconButton` into its own file, `qml/IconButton.qml`.

---

## Step 8 — A UI that scales with the window

Design everything for one reference size (800×480), then multiply by a scale factor:

```qml
Window {
    id: root
    width: 800; height: 480
    minimumWidth: 480; minimumHeight: 320

    readonly property real scaleFactor: Math.min(width / 800, height / 480)
    function dp(value) { return Math.round(value * scaleFactor) }

    readonly property real iconSize:   dp(160)
    readonly property real buttonSize: dp(48)
}
```

Then use `root.dp()` for every font size, margin, spacing and icon size:

```qml
Text { font.pixelSize: root.dp(20) }
RowLayout { spacing: root.dp(25) }
```

`Math.min` of both directions keeps everything inside the window, whether it is resized wide or tall.

> Step 14 moves the scale factor and `dp()` into a shared `Theme` singleton, so every file can use `Theme.dp(20)`.

---

## Step 9 — Internet radio

Stations are a `QVariantList` of `QVariantMap`. QML reads that as a JavaScript array of objects:

```cpp
m_radioStations = {
    QVariantMap{
        {"name", "Quran Radio Cairo"},
        {"country", "🇪🇬 Egypt"},
        {"category", "Quran"},
        {"url", "http://n12.radiojar.com/8s5u5tpdtwzuv"}
    },
    ...
};
```

Playing a station switches the player into **radio mode**:

```cpp
void AudioPlayer::playRadioStation(int radio_station_index)
{
    if (radio_station_index < 0 || radio_station_index >= m_radioStations.size())
        return;   // note >=, not >: index == size is already out of range
    ...
    m_isRadioMode = true;
    setSource(QUrl(station.value("url").toString()));
    emit radioModeChanged();
    ...
    m_mediaPlayer->play();
}
```

In QML, a live stream has no length, so radio mode hides the remaining time and shows a **LIVE** label instead:

```qml
Text {
    text: qsTr("● LIVE ")
    visible: mediaPlayer.isRadioMode
}
```

---

## Step 10 — Radio categories (tabs)

Every station has a `category`. Two helpers build the tabs and their lists:

```cpp
// unique categories, in the order they first appear
Q_PROPERTY(QStringList radioCategories READ getRadioCategories NOTIFY radioStationsChanged)

// stations of one category; each map also carries "index",
// its position in the full list, to pass to playRadioStation()
Q_INVOKABLE QVariantList stationsInCategory(const QString &category) const;
```

The `index` field matters: the filtered list has its own positions, but `playRadioStation()` needs the station's position in the **full** list.

The picker is a `Popup` with a `TabBar`:

```qml
TabBar {
    id: categoryTabs
    Repeater {
        model: mediaPlayer.radioCategories
        delegate: TabButton { required property string modelData; text: modelData }
    }
}

ListView {
    model: mediaPlayer.stationsInCategory(
               mediaPlayer.radioCategories[categoryTabs.currentIndex] ?? "")
    delegate: ItemDelegate {
        required property var modelData
        text: modelData.name + "  ·  " + modelData.country
        onClicked: mediaPlayer.playRadioStation(modelData.index)
    }
}
```

Next and Previous stay inside the current category: Quran goes to Quran, News to News. `findStationInCategory(from, step)` walks the list in either direction and wraps around.

---

## Step 11 — Auto-reconnect when a stream drops

A live stream should never end. If it does, or a network error occurs, retry the **same** station instead of skipping to the next one:

```cpp
static constexpr int kMaxReconnectAttempts = 5;
static constexpr int kReconnectDelayMs     = 3000;
QTimer *m_reconnectTimer;   // single-shot
```

```cpp
void AudioPlayer::scheduleRadioReconnect()
{
    if (!m_isRadioMode || m_reconnectTimer->isActive())
        return;                                   // not radio, or already waiting
    if (m_reconnectAttempts >= kMaxReconnectAttempts) {
        resetRadioReconnect();
        m_errorString = QString("Could not reconnect to %1").arg(m_currentStationName);
        emit errorOccurred();                     // only now does the user see an error
        return;
    }
    ++m_reconnectAttempts;
    setRadioReconnectingState(true);
    m_reconnectTimer->start();                    // timeout -> setSource(url) + play()
}
```

Retries are triggered by `EndOfMedia` or a network error in radio mode. Reaching `BufferedMedia` again means the stream is back. Choosing a station, pressing Stop or loading a folder cancels pending retries.

The UI shows the state:

```qml
text: mediaPlayer.radioReconnecting ? qsTr("⟳ Reconnecting…") : qsTr("● LIVE ")
color: mediaPlayer.radioReconnecting ? "orange" : "cyan"
```

---

## Step 12 — Show errors to the user

Both backends expose an `errorString` and an `errorOccurred()` signal. A banner at the bottom of the window shows the message for 5 seconds:

```qml
property string errorMessage: ""
function showError(message) {
    root.errorMessage = message
    errorBanner.visible = message !== ""     // empty string = error cleared
    if (errorBanner.visible) errorHideTimer.restart()
}

Connections {
    target: mediaPlayer
    function onErrorOccurred() { root.showError(mediaPlayer.errorString) }
}
Connections {
    target: podcastManager
    function onErrorOccurred() { root.showError(podcastManager.errorString) }
}
Timer { id: errorHideTimer; interval: 5000; onTriggered: errorBanner.visible = false }
```

---

## Step 13 — Podcasts

Podcasts are not live streams. A podcast is an **RSS feed**: an XML file that lists episodes, each with an audio link in an `<enclosure>` tag:

```xml
<item>
  <title>Episode title</title>
  <pubDate>Thu, 17 Dec 2026 05:50:00 +0000</pubDate>
  <itunes:duration>30:20</itunes:duration>
  <enclosure url="https://.../episode.mp3" type="audio/mpeg"/>
</item>
```

### 13.1 `PodcastManager`: download and read the feed

```cpp
class PodcastManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList podcasts READ getPodcasts CONSTANT FINAL)
    Q_PROPERTY(QVariantList episodes READ getEpisodes NOTIFY episodesChanged FINAL)
    Q_PROPERTY(bool loading READ getLoadingState NOTIFY loadingStateChanged FINAL)
    ...
public:
    Q_INVOKABLE void loadEpisodes(int podcast_index);
    Q_INVOKABLE void clearEpisodes();   // back to the podcast list
};
```

Downloading uses `QNetworkAccessManager`. Keep a `QPointer` to the request in flight, so a new choice can cancel the old one:

```cpp
m_network->setTransferTimeout(kTimeoutMs);
...
if (m_reply) { m_reply->disconnect(this); m_reply->abort(); m_reply->deleteLater(); }
m_reply = m_network->get(QNetworkRequest(feedUrl));
connect(m_reply, &QNetworkReply::finished, this, [this, reply = m_reply.data()]() {
    onFeedDownloaded(reply);
});
```

Parsing uses `QXmlStreamReader`, reading only the tags we need:

```cpp
while (!reader.atEnd() && episodes.size() < kMaxEpisodes) {
    reader.readNext();
    if (reader.isStartElement()) {
        const auto tag = reader.qualifiedName();
        if (tag == u"item")            { inItem = true; episode.clear(); }
        else if (!inItem)              { continue; }
        else if (tag == u"title")      { episode["title"] = reader.readElementText(...); }
        else if (tag == u"enclosure")  { episode["url"] = reader.attributes().value("url").toString(); }
        ...
    } else if (reader.isEndElement() && reader.qualifiedName() == u"item") {
        inItem = false;
        if (!episode.value("url").toString().isEmpty()) episodes << episode;
    }
}
```

> **Pitfall:** some feeds write dates as `Sun, 05 Apr 2026 03:00:50 GMT`. That is valid RFC 2822, but `QDateTime::fromString(..., Qt::RFC2822Date)` only accepts `+0000`. Replace the trailing ` GMT` before parsing.

> **Pitfall:** set `loading` to `false` **after** emitting `episodesChanged`. Otherwise the spinner stops before the list is filled.

### 13.2 `AudioPlayer`: podcast mode

QML passes the whole episode list, so Next and Previous can move through it:

```cpp
Q_INVOKABLE void playPodcastEpisode(const QVariantList &episodes,
                                    int episode_index,
                                    const QString &podcast_name);
```

Podcast mode behaves differently from the other two modes:

| | Local | Radio | Podcast |
|---|---|---|---|
| Slider / seeking | yes | no (live) | yes |
| At the end | next track (wraps) | reconnect | stop |
| Next / Previous | next / previous file | station in same category | older / newer episode (no wrap) |

### 13.3 Next and Previous buttons that know the limits

Local playlists and radio categories wrap around, but episodes stop at both ends of the list. Instead of a button that silently does nothing, the backend says whether a move is possible:

```cpp
Q_PROPERTY(bool canGoNext     READ canGoNext     NOTIFY navigationChanged)
Q_PROPERTY(bool canGoPrevious READ canGoPrevious NOTIFY navigationChanged)

bool AudioPlayer::canGoNext() const
{
    if (m_isRadioMode)   return !m_radioStations.isEmpty();
    if (m_isPodcastMode) return m_currentEpisodeIndex + 1 < m_podcastEpisodes.size();
    return !m_playlist.isEmpty();
}
```

The answer changes whenever the mode or the position changes, so `navigationChanged` is forwarded from those signals in the constructor:

```cpp
for (auto signal : {&AudioPlayer::radioModeChanged, &AudioPlayer::podcastModeChanged,
                    &AudioPlayer::currentEpisodeChanged, &AudioPlayer::playlistChanged})
    connect(this, signal, this, &AudioPlayer::navigationChanged);
```

In QML, a disabled `IconButton` is dimmed, and its `MouseArea` stops reacting because `enabled` is inherited:

```qml
component IconButton: Image {
    ...
    opacity: enabled ? 1.0 : 0.35
}

IconButton { source: "icons/next.svg"; enabled: mediaPlayer.canGoNext; onClicked: mediaPlayer.next() }
```

### 13.4 A separate button and popup for podcasts

Radio is live; podcasts are on-demand. They behave differently, so they get their own button (`icons/podcast.svg`, a microphone) and their own popup. The radio popup then only shows stations. Each popup does one job.

```qml
IconButton { source: "icons/radio.svg";   onClicked: stationPopup_id.open() }
IconButton { source: "icons/podcast.svg"; onClicked: podcastPopup_id.open() }
```

The podcast popup shows the podcast list first. Clicking a podcast loads its episodes, with a ‹ back button and a `BusyIndicator` in the header:

```qml
Popup {
    id: podcastPopup_id
    readonly property bool showingEpisodes: podcastManager.currentPodcastIndex >= 0

    ColumnLayout {
        anchors.fill: parent
        RowLayout {                        // header
            ToolButton { visible: podcastPopup_id.showingEpisodes; text: "‹"
                         onClicked: podcastManager.clearEpisodes() }
            Label      { text: podcastPopup_id.showingEpisodes ?
                                   podcastManager.currentPodcastName : qsTr("Podcasts") }
            BusyIndicator { visible: podcastManager.loading; running: visible }
        }
        ListView {                         // podcasts
            visible: !podcastPopup_id.showingEpisodes
            model: podcastManager.podcasts
            delegate: ItemDelegate {
                required property var modelData
                required property int index
                onClicked: podcastManager.loadEpisodes(index)
                // two lines: name, then "category · author"
            }
        }
        ListView {                         // episodes of the chosen podcast
            visible: podcastPopup_id.showingEpisodes
            model: podcastManager.episodes
            delegate: ItemDelegate {
                required property var modelData
                required property int index
                highlighted: mediaPlayer.isPodcastMode &&
                             mediaPlayer.currentEpisodeUrl === modelData.url
                onClicked: mediaPlayer.playPodcastEpisode(podcastManager.episodes, index,
                                                          podcastManager.currentPodcastName)
            }
        }
    }
}
```

> **Tip:** highlight the playing episode by its **URL**, not its title. Titles can repeat (daily news shows often reuse them); audio URLs are unique.

> **Tip:** show the podcast name and its category on **separate lines**. Mixing Arabic and English in one line makes the text direction jump around.

---

## Step 14 — Split the UI into components

By now `Main.qml` holds the window, two popups, three rows of controls and the error banner: about 550 lines. Each piece moves to its own file in `qml/`, and `Main.qml` becomes a short table of contents:

```qml
Window {
    AudioPlayer    { id: mediaPlayer }
    PodcastManager { id: podcastManager }

    ColumnLayout {
        NowPlaying  { player: mediaPlayer }
        ProgressRow { player: mediaPlayer }
        ControlBar  {
            player: mediaPlayer
            onOpenFolder:   folderDialog.open()
            onOpenRadio:    stationPopup.open()
            onOpenPodcasts: podcastPopup.open()
        }
    }
    StationPopup { id: stationPopup; player: mediaPlayer }
    PodcastPopup { id: podcastPopup; player: mediaPlayer; podcasts: podcastManager }
    ErrorBanner  { id: errorBanner }
}
```

Four rules keep the pieces independent.

### 14.1 Pass the backends in

A component must not reach for `mediaPlayer`, an id that only exists in `Main.qml`. It declares what it needs instead:

```qml
// qml/TransportControls.qml
RowLayout {
    id: transport
    required property AudioPlayer player

    IconButton {
        source: Theme.icon(transport.player.playing ? "pause" : "play")
        onClicked: transport.player.playPause()
    }
    ...
}
```

`required` means QML refuses to create the component without it, and qmllint can check every use of `player` against the `AudioPlayer` type.

### 14.2 Signals up, properties down

Data flows **down** as properties (`player`). Requests flow **up** as signals. `SourceButtons` does not open the radio popup, because it doesn't own it. It only asks:

```qml
// qml/SourceButtons.qml
RowLayout {
    id: sources
    signal openRadio()
    IconButton { source: Theme.icon("radio"); onClicked: sources.openRadio() }
}
```

`ControlBar` passes the signal on, and `Main.qml`, which owns the popups, decides what happens: `onOpenRadio: stationPopup.open()`.

### 14.3 A singleton for shared values

Sizes and colours are needed everywhere. Passing them into every file would be noisy, so they live in one shared object:

```qml
// qml/Theme.qml
pragma Singleton
import QtQuick

QtObject {
    property real scaleFactor: 1
    function dp(value) { return Math.round(value * scaleFactor) }
    function icon(name) { return Qt.resolvedUrl("../icons/" + name + ".svg") }

    readonly property real buttonSize: dp(48)
    readonly property color background: "#0f172a"
    ...
}
```

Mark it as a singleton in CMake, **before** `qt_add_qml_module`:

```cmake
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
```

`Main.qml` keeps the scale factor in sync with the window:

```qml
Binding {
    target: Theme
    property: "scaleFactor"
    value: Math.min(root.width / 800, root.height / 480)
}
```

### 14.4 Build icon paths in one place

A relative path such as `"icons/play.svg"` is resolved from **the file that uses it**. From `qml/TransportControls.qml` it would point to `qml/icons/play.svg`, which does not exist. `Theme.icon("play")` uses `Qt.resolvedUrl`, which resolves relative to `Theme.qml` itself, so it works from any file.

### Registering the files

Every file goes under `QML_FILES`. A file's name is its type name, so `qml/ControlBar.qml` is used as `ControlBar { }`:

```cmake
qt_add_qml_module(appaudio_player_live
    URI audio_player_live
    QML_FILES
        Main.qml
        qml/Theme.qml
        qml/IconButton.qml
        qml/ControlBar.qml
        ...
```

Files in `qml/` add `import audio_player_live` to see the C++ types (`AudioPlayer`, `PodcastManager`), `Theme` and each other.

> **Check that nothing changed:** take screenshots at a few window sizes before and after a refactor like this, and compare them. For this split, every screenshot came out byte-for-byte identical.

---

## Adding your own stations and podcasts

**Radio station:** add one entry to `m_radioStations` in `audioplayer.cpp`. A new `category` value automatically gets its own tab.

```cpp
QVariantMap{
    {"name", "My Station"},
    {"country", "🇪🇬 Egypt"},
    {"category", "Quran"},
    {"url", "https://example.com/stream.mp3"}
},
```

**Podcast:** add one entry to `m_podcasts` in `podcastmanager.cpp`. Any public RSS feed with audio enclosures works. Apple Podcasts search can tell you a podcast's feed URL (the `feedUrl` field):

```
https://itunes.apple.com/search?media=podcast&term=<name>
```

```cpp
QVariantMap{
    {"name", "Podcast name"},
    {"category", "💻 Technology"},
    {"author", "Publisher"},
    {"feedUrl", "https://example.com/feed.rss"}
},
```

Check that the feed and its audio links open before adding them; some hosts refuse downloads from apps.

---

## Debugging

Each class has its own logging category:

| Category | Class |
|---|---|
| `app.mediaPlayer` | `AudioPlayer` |
| `app.podcast` | `PodcastManager` |

Turn on debug output for both:

```bash
QT_LOGGING_RULES="app.*.debug=true" ./build/appaudio_player_live
```

The log shows every mode change, every next/previous move (`next(): track 2 -> 3`), each reconnect attempt and each feed download.

Lint the QML with:

```bash
cmake --build build --target all_qmllint
```

> Add `pragma ComponentBehavior: Bound` at the top of each QML file that has delegates, and declare delegate data as `required property`. qmllint then checks that delegates use only the data they declare.

---

## Lessons learned

Bugs found while building this app, worth remembering for any Qt project:

1. **Off-by-one in bounds checks:** `index > size()` lets `index == size()` through. Use `>=`.
2. **`emit` is not magic:** `emit SomeType();` compiles but sends nothing.
3. **Local files need `QUrl::fromLocalFile`:** `#` and `?` in file names break `QUrl(path)`.
4. **Every property needs its NOTIFY emitted:** otherwise QML keeps showing old values, sometimes only by luck.
5. **Validate before switching state:** `loadFolder` must check the folder *before* leaving radio mode.
6. **Don't bind a slider to a value the user is dragging:** use `Binding { when: !pressed }`.
7. **Retry live streams, report only final failures:** users should not see every network hiccup.
8. **SVG needs `sourceSize`:** without it the SVG is rendered once and then scaled like a bitmap.
