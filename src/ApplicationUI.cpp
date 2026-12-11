#include "ApplicationUI.hpp"

#include "MediaLibrary.hpp"
#include "PlayerWorker.hpp"
#include "VideoSurface.hpp"

#include <bb/cascades/AbsoluteLayoutProperties>
#include <bb/cascades/Application>
#include <bb/cascades/ForeignWindowControl>
#include <bb/cascades/Page>
#include <bb/cascades/QmlDocument>
#include <bb/cascades/Window>

using namespace bb::cascades;

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QThread>

#include <math.h>

ApplicationUI::ApplicationUI(QObject *parent)
    : QObject(parent)
    , m_library(0)
    , m_worker(0)
    , m_thread(0)
    , m_surface(0)
    , m_page(0)
    , m_position(0)
    , m_duration(0)
    , m_currentIndex(-1)
    , m_lastSavedPosition(0)
    , m_subtitleDelay(0)
    , m_volume(80)
    , m_volumeBeforeMute(80)
    , m_playbackRate(1000)
    , m_repeatMode(0)
    , m_loopA(0)
    , m_loopB(0)
    , m_subtitleFileIndex(0)
    , m_hasVideo(false)
    , m_seeking(false)
    , m_playlistVisible(false)
    , m_controlsVisible(true)
    , m_subtitlesEnabled(true)
    , m_osdTimer(0)
{
    m_library = new MediaLibrary(this);
    m_surface = new VideoSurface(this);

    m_worker = new PlayerWorker();
    m_thread = new QThread(this);
    m_worker->moveToThread(m_thread);

    setupConnections();
    m_thread->start();

    m_osdTimer = new QTimer(this);
    m_osdTimer->setSingleShot(true);
    m_osdTimer->setInterval(2600);
    connect(m_osdTimer, SIGNAL(timeout()), this, SLOT(clearOsd()));

    m_subtitleEncodings << "UTF-8" << "GB18030" << "GBK" << "Big5";

    QmlDocument *qml = QmlDocument::create("asset:///main.qml").parent(this);
    if (qml->hasErrors()) {
        qDebug() << "QML errors:" << qml->errors();
        return;
    }

    qml->setContextProperty("app", this);
    m_page = qml->createRootObject<Page>();
    if (!m_page) {
        qDebug() << "Failed to create QML page";
        return;
    }

    bb::cascades::Application::instance()->setScene(m_page);

    bb::cascades::ForeignWindowControl *surfaceControl =
            m_page->findChild<bb::cascades::ForeignWindowControl*>("videoSurface");

    if (!surfaceControl) {
        showOsd("Video surface not found");
        return;
    }

    const QString group = bb::cascades::Application::instance()->mainWindow()->groupId();
    const QString id = "BB10VideoPlayerSurface";

    // 0 size tells VideoSurface to query the physical display size itself.
    if (m_surface->create(group, id, 0, 0, 0, 0)) {
        // Bind the native screen window to the QML ForeignWindowControl.
        // Without these calls the control shows nothing and the surface stays
        // invisible behind the Cascades scene, which appears as a black screen.
        surfaceControl->setWindowGroup(group);
        surfaceControl->setWindowId(id);
        surfaceControl->setUpdated(true);

        // Let ForeignWindowControl keep the native window geometry in sync
        // with the control's layout (size/position changes on rotate etc.).
        surfaceControl->bindProperties();

        emit initPlayerRequest(id, group,
                               m_surface->width(),
                               m_surface->height());
    } else {
        showOsd("Failed to create video window");
    }
}

ApplicationUI::~ApplicationUI()
{
    emit shutdownRequest();
    if (m_thread) {
        m_thread->quit();
        m_thread->wait(3000);
    }
}

void ApplicationUI::setupConnections()
{
    connect(this, SIGNAL(initPlayerRequest(QString,QString,int,int)),
            m_worker, SLOT(initialize(QString,QString,int,int)), Qt::QueuedConnection);
    connect(this, SIGNAL(playRequest(QString,int)),
            m_worker, SLOT(play(QString,int)), Qt::QueuedConnection);
    connect(this, SIGNAL(togglePauseRequest()),
            m_worker, SLOT(togglePause()), Qt::QueuedConnection);
    connect(this, SIGNAL(pauseRequest()),
            m_worker, SLOT(pause()), Qt::QueuedConnection);
    connect(this, SIGNAL(stopRequest()),
            m_worker, SLOT(stop()), Qt::QueuedConnection);
    connect(this, SIGNAL(seekRequest(int)),
            m_worker, SLOT(seek(int)), Qt::QueuedConnection);
    connect(this, SIGNAL(skipRequest(int)),
            m_worker, SLOT(skip(int)), Qt::QueuedConnection);
    connect(this, SIGNAL(subtitlesRequest(bool)),
            m_worker, SLOT(setSubtitleEnabled(bool)), Qt::QueuedConnection);
    connect(this, SIGNAL(subtitleDelayRequest(int)),
            m_worker, SLOT(setSubtitleDelay(int)), Qt::QueuedConnection);
    connect(this, SIGNAL(subtitleFileRequest(QString,QString)),
            m_worker, SLOT(setSubtitleFile(QString,QString)), Qt::QueuedConnection);
    connect(this, SIGNAL(volumeRequest(int)),
            m_worker, SLOT(setVolume(int)), Qt::QueuedConnection);
    connect(this, SIGNAL(speedRequest(int)),
            m_worker, SLOT(setSpeed(int)), Qt::QueuedConnection);
    connect(this, SIGNAL(shutdownRequest()),
            m_worker, SLOT(shutdown()), Qt::QueuedConnection);

    connect(m_worker, SIGNAL(initialized(bool,QString)),
            this, SLOT(onInitialized(bool,QString)));
    connect(m_worker, SIGNAL(positionChanged(int,int)),
            this, SLOT(onPlayerPositionChanged(int,int)));
    connect(m_worker, SIGNAL(stateChanged(QString)),
            this, SLOT(onPlayerStateChanged(QString)));
    connect(m_worker, SIGNAL(subtitleChanged(QString)),
            this, SLOT(onPlayerSubtitleChanged(QString)));
    connect(m_worker, SIGNAL(tracksChanged(QStringList,QStringList)),
            this, SLOT(onTracksChanged(QStringList,QStringList)));
    connect(m_worker, SIGNAL(errorOccurred(QString)),
            this, SLOT(onPlayerError(QString)));
}

MediaLibrary* ApplicationUI::library() const
{
    return m_library;
}

QString ApplicationUI::title() const
{
    return m_title;
}

QString ApplicationUI::currentPath() const
{
    return m_currentPath;
}

QString ApplicationUI::state() const
{
    return m_state;
}

QString ApplicationUI::subtitle() const
{
    return m_subtitle;
}

QString ApplicationUI::osd() const
{
    return m_osd;
}

int ApplicationUI::position() const
{
    return m_position;
}

int ApplicationUI::duration() const
{
    return m_duration;
}

bool ApplicationUI::hasVideo() const
{
    return m_hasVideo;
}

bool ApplicationUI::seeking() const
{
    return m_seeking;
}

bool ApplicationUI::playlistVisible() const
{
    return m_playlistVisible;
}

bool ApplicationUI::subtitlesEnabled() const
{
    return m_subtitlesEnabled;
}

int ApplicationUI::subtitleDelay() const
{
    return m_subtitleDelay;
}

bool ApplicationUI::controlsVisible() const
{
    return m_controlsVisible;
}

int ApplicationUI::volume() const
{
    return m_volume;
}

int ApplicationUI::playbackRate() const
{
    return m_playbackRate;
}

int ApplicationUI::repeatMode() const
{
    return m_repeatMode;
}

int ApplicationUI::loopA() const
{
    return m_loopA;
}

int ApplicationUI::loopB() const
{
    return m_loopB;
}

bool ApplicationUI::loopActive() const
{
    return m_loopB > m_loopA && m_loopA >= 0;
}

QStringList ApplicationUI::subtitleFiles() const
{
    return m_subtitleFiles;
}

int ApplicationUI::subtitleFileIndex() const
{
    return m_subtitleFileIndex;
}

QString ApplicationUI::subtitleEncoding() const
{
    return m_subtitleEncoding;
}

QStringList ApplicationUI::audioTracks() const
{
    return m_audioTracks;
}

QStringList ApplicationUI::subtitleTracks() const
{
    return m_subtitleTracks;
}

void ApplicationUI::formatTitle()
{
    QString next;
    if (m_currentPath.isEmpty()) {
        next = "BB10 Video Player";
    } else {
        next = QFileInfo(m_currentPath).completeBaseName();
    }

    if (next != m_title) {
        m_title = next;
        emit titleChanged(m_title);
    }
}

void ApplicationUI::playAt(int index)
{
    const QString path = m_library->pathAt(index);
    if (path.isEmpty()) {
        showOsd("No video at this position");
        return;
    }

    saveCurrentProgress(false);

    m_currentIndex = index;
    m_currentPath = path;
    m_position = 0;
    m_duration = m_library->durationAt(index);
    m_lastSavedPosition = 0;
    m_subtitleDelay = 0;
    m_loopA = 0;
    m_loopB = 0;

    m_subtitleFiles = SubtitleParser::findAllForVideo(path);
    m_subtitleFileIndex = m_subtitleFiles.isEmpty() ? -1 : 0;
    m_subtitleEncoding = "UTF-8";

    emit loopChanged();
    emit subtitlesChanged();
    emit subtitleFilesChanged();

    int resume = m_library->resumeAt(index);
    if (m_duration > 0 && resume >= m_duration - 5000) {
        resume = 0;
    }

    formatTitle();
    emit positionChanged(m_position, m_duration);
    emit subtitlesChanged();
    emit playRequest(path, resume);
    applySubtitleFile();

    if (resume > 0) {
        showOsd(QString("Continue from %1").arg(m_library->formatTime(resume)));
    } else {
        showOsd("Playing: " + m_title);
    }
}

void ApplicationUI::playPath(const QString &path)
{
    const int count = m_library->count();
    for (int i = 0; i < count; ++i) {
        if (m_library->pathAt(i) == path) {
            playAt(i);
            return;
        }
    }

    showOsd("Video is not in the library");
}

void ApplicationUI::togglePlayback()
{
    if (m_currentPath.isEmpty()) {
        showOsd("Select a video first");
        return;
    }
    emit togglePauseRequest();
}

void ApplicationUI::pause()
{
    emit pauseRequest();
}

void ApplicationUI::stop()
{
    saveCurrentProgress(false);
    emit stopRequest();
}

void ApplicationUI::next()
{
    const int count = m_library->count();
    if (count <= 0) {
        return;
    }
    int index = m_currentIndex + 1;
    if (index >= count) {
        if (m_repeatMode == 0) {
            stop();
            return;
        }
        index = 0;
    }
    playAt(index);
}

void ApplicationUI::previous()
{
    const int count = m_library->count();
    if (count <= 0) {
        return;
    }
    int index = m_currentIndex - 1;
    if (index < 0) {
        index = count - 1;
    }
    playAt(index);
}

void ApplicationUI::seek(int positionMs)
{
    if (positionMs < 0) {
        return;
    }
    emit seekRequest(positionMs);
}

void ApplicationUI::skip(int deltaMs)
{
    emit skipRequest(deltaMs);
}

void ApplicationUI::setVolume(int percent)
{
    m_volume = percent;
    if (m_volume < 0) {
        m_volume = 0;
    }
    if (m_volume > 100) {
        m_volume = 100;
    }
    if (m_volume > 0) {
        m_volumeBeforeMute = m_volume;
    }
    emit playbackChanged();
    emit volumeRequest(m_volume);
}

void ApplicationUI::toggleMute()
{
    if (m_volume > 0) {
        m_volumeBeforeMute = m_volume;
        setVolume(0);
        showOsd("Muted");
    } else {
        setVolume(m_volumeBeforeMute > 0 ? m_volumeBeforeMute : 80);
        showOsd(QString("Volume %1%").arg(m_volume));
    }
}

void ApplicationUI::setPlaybackRate(int permille)
{
    m_playbackRate = permille;
    if (m_playbackRate < 500) {
        m_playbackRate = 500;
    }
    if (m_playbackRate > 2000) {
        m_playbackRate = 2000;
    }
    emit playbackChanged();
    emit speedRequest(m_playbackRate);
    showOsd(QString("Speed %1x").arg((double) m_playbackRate / 1000.0, 0, 'f', 1));
}

void ApplicationUI::cyclePlaybackRate()
{
    const int rates[] = { 500, 750, 1000, 1500, 2000 };
    int next = 1000;
    for (int i = 0; i < 5; ++i) {
        if (rates[i] > m_playbackRate) {
            next = rates[i];
            break;
        }
    }
    setPlaybackRate(next);
}

void ApplicationUI::cycleRepeat()
{
    m_repeatMode = (m_repeatMode + 1) % 3;
    emit playbackChanged();
    if (m_repeatMode == 0) {
        showOsd("Repeat off");
    } else if (m_repeatMode == 1) {
        showOsd("Repeat one");
    } else {
        showOsd("Repeat all");
    }
}

void ApplicationUI::setLoopA()
{
    m_loopA = m_position;
    if (m_loopB <= m_loopA) {
        m_loopB = 0;
    }
    emit loopChanged();
    showOsd(QString("A point %1").arg(m_library->formatTime(m_loopA)));
}

void ApplicationUI::setLoopB()
{
    m_loopB = m_position;
    emit loopChanged();
    if (loopActive()) {
        showOsd(QString("A-B loop %1 - %2")
                .arg(m_library->formatTime(m_loopA))
                .arg(m_library->formatTime(m_loopB)));
    } else {
        showOsd("B point must be after A");
    }
}

void ApplicationUI::clearLoop()
{
    m_loopA = 0;
    m_loopB = 0;
    emit loopChanged();
    showOsd("A-B loop cleared");
}

void ApplicationUI::applySubtitleFile()
{
    if (m_subtitleFileIndex < 0 || m_subtitleFileIndex >= m_subtitleFiles.size()) {
        emit subtitleFileRequest(QString(), m_subtitleEncoding);
        return;
    }
    emit subtitleFileRequest(m_subtitleFiles.at(m_subtitleFileIndex), m_subtitleEncoding);
}

void ApplicationUI::cycleSubtitleFile()
{
    if (m_subtitleFiles.isEmpty()) {
        showOsd("No external subtitle found");
        return;
    }
    m_subtitleFileIndex = (m_subtitleFileIndex + 1) % m_subtitleFiles.size();
    emit subtitleFilesChanged();
    applySubtitleFile();
    showOsd(QFileInfo(m_subtitleFiles.at(m_subtitleFileIndex)).fileName());
}

void ApplicationUI::setSubtitleFileIndex(int index)
{
    if (index < 0 || index >= m_subtitleFiles.size()) {
        return;
    }
    m_subtitleFileIndex = index;
    emit subtitleFilesChanged();
    applySubtitleFile();
}

void ApplicationUI::cycleSubtitleEncoding()
{
    if (m_subtitleEncodings.isEmpty()) {
        return;
    }
    int index = m_subtitleEncodings.indexOf(m_subtitleEncoding);
    index = (index + 1) % m_subtitleEncodings.size();
    m_subtitleEncoding = m_subtitleEncodings.at(index);
    emit subtitleFilesChanged();
    applySubtitleFile();
    showOsd("Subtitle encoding: " + m_subtitleEncoding);
}

void ApplicationUI::toggleSubtitles()
{
    m_subtitlesEnabled = !m_subtitlesEnabled;
    emit subtitlesChanged();
    emit subtitlesRequest(m_subtitlesEnabled);
    showOsd(m_subtitlesEnabled ? "Subtitles on" : "Subtitles off");
}

void ApplicationUI::adjustSubtitleDelay(int deltaMs)
{
    m_subtitleDelay += deltaMs;
    if (m_subtitleDelay > 60000) {
        m_subtitleDelay = 60000;
    }
    if (m_subtitleDelay < -60000) {
        m_subtitleDelay = -60000;
    }

    emit subtitlesChanged();
    emit subtitleDelayRequest(m_subtitleDelay);

    if (m_subtitleDelay == 0) {
        showOsd("Subtitle delay: 0 ms");
    } else {
        showOsd(QString("Subtitle delay: %1 ms").arg(m_subtitleDelay));
    }
}

void ApplicationUI::refreshLibrary()
{
    m_library->refresh();
    showOsd(QString("%1 videos found").arg(m_library->count()));
}

void ApplicationUI::togglePlaylist()
{
    setPlaylistVisible(!m_playlistVisible);
}

void ApplicationUI::toggleControls()
{
    setControlsVisible(!m_controlsVisible);
}

void ApplicationUI::setControlsVisible(bool visible)
{
    if (m_controlsVisible != visible) {
        m_controlsVisible = visible;
        emit controlsChanged(m_controlsVisible);
    }
}

void ApplicationUI::setSeeking(bool value)
{
    if (m_seeking != value) {
        m_seeking = value;
        emit seekingChanged(m_seeking);
    }
}

void ApplicationUI::setPlaylistVisible(bool visible)
{
    if (m_playlistVisible != visible) {
        m_playlistVisible = visible;
        emit playlistVisibleChanged(m_playlistVisible);
    }
}

void ApplicationUI::showOsd(const QString &text)
{
    m_osd = text;
    emit osdChanged(m_osd);
    m_osdTimer->start();
}

void ApplicationUI::clearOsd()
{
    m_osd.clear();
    emit osdChanged(m_osd);
}

void ApplicationUI::saveCurrentProgress(bool completed)
{
    if (m_currentPath.isEmpty()) {
        return;
    }

    const int position = completed ? m_duration : m_position;
    if (position <= 0) {
        return;
    }

    m_library->setProgress(m_currentPath, completed ? 0 : position, m_duration);
    m_lastSavedPosition = position;
}

void ApplicationUI::quit()
{
    saveCurrentProgress(false);
    emit shutdownRequest();
    QCoreApplication::quit();
}

void ApplicationUI::onInitialized(bool success, const QString &message)
{
    if (success) {
        showOsd(message);
    } else {
        showOsd("Player error: " + message);
    }
}

void ApplicationUI::onPlayerPositionChanged(int position, int duration)
{
    if (m_seeking) {
        return;
    }

    m_position = position;
    if (duration > 0) {
        m_duration = duration;
    }
    emit positionChanged(m_position, m_duration);

    if (loopActive() && m_position >= m_loopB) {
        emit seekRequest(m_loopA);
        return;
    }

    if (!m_currentPath.isEmpty() && m_position > 0 &&
            fabs((double) (m_position - m_lastSavedPosition)) > 5000.0) {
        saveCurrentProgress(false);
    }
}

void ApplicationUI::onPlayerStateChanged(const QString &newState)
{
    m_state = newState;
    m_hasVideo = (newState == "playing" || newState == "paused");
    emit stateChanged(m_state);

    if (newState == "ended") {
        if (m_repeatMode == 1) {
            emit seekRequest(0);
            showOsd("Repeat one");
        } else {
            saveCurrentProgress(true);
            next();
        }
    } else if (newState == "stopped") {
        saveCurrentProgress(false);
    }
}

void ApplicationUI::onPlayerSubtitleChanged(const QString &text)
{
    if (m_subtitle != text) {
        m_subtitle = text;
        emit subtitleChanged(m_subtitle);
    }
}

void ApplicationUI::onTracksChanged(const QStringList &audioTracks,
                                    const QStringList &subtitleTracks)
{
    m_audioTracks = audioTracks;
    m_subtitleTracks = subtitleTracks;
    emit tracksChanged();
}

void ApplicationUI::onPlayerError(const QString &message)
{
    showOsd(message);
}
