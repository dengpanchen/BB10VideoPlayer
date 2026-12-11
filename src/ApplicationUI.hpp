#ifndef BB10VIDEOPLAYER_APPLICATIONUI_HPP
#define BB10VIDEOPLAYER_APPLICATIONUI_HPP

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

class QThread;
class PlayerWorker;
class MediaLibrary;
class VideoSurface;

namespace bb {
namespace cascades {
class Page;
}
}

class ApplicationUI : public QObject
{
    Q_OBJECT

    Q_PROPERTY(MediaLibrary* library READ library CONSTANT)
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY titleChanged)
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString subtitle READ subtitle NOTIFY subtitleChanged)
    Q_PROPERTY(QString osd READ osd NOTIFY osdChanged)
    Q_PROPERTY(int position READ position NOTIFY positionChanged)
    Q_PROPERTY(int duration READ duration NOTIFY positionChanged)
    Q_PROPERTY(bool hasVideo READ hasVideo NOTIFY stateChanged)
    Q_PROPERTY(bool seeking READ seeking WRITE setSeeking NOTIFY seekingChanged)
    Q_PROPERTY(bool playlistVisible READ playlistVisible WRITE setPlaylistVisible NOTIFY playlistVisibleChanged)
    Q_PROPERTY(bool controlsVisible READ controlsVisible WRITE setControlsVisible NOTIFY controlsChanged)
    Q_PROPERTY(bool subtitlesEnabled READ subtitlesEnabled NOTIFY subtitlesChanged)
    Q_PROPERTY(int subtitleDelay READ subtitleDelay NOTIFY subtitlesChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY playbackChanged)
    Q_PROPERTY(int playbackRate READ playbackRate WRITE setPlaybackRate NOTIFY playbackChanged)
    Q_PROPERTY(int repeatMode READ repeatMode NOTIFY playbackChanged)
    Q_PROPERTY(int loopA READ loopA NOTIFY loopChanged)
    Q_PROPERTY(int loopB READ loopB NOTIFY loopChanged)
    Q_PROPERTY(bool loopActive READ loopActive NOTIFY loopChanged)
    Q_PROPERTY(QStringList subtitleFiles READ subtitleFiles NOTIFY subtitleFilesChanged)
    Q_PROPERTY(int subtitleFileIndex READ subtitleFileIndex WRITE setSubtitleFileIndex NOTIFY subtitleFilesChanged)
    Q_PROPERTY(QString subtitleEncoding READ subtitleEncoding NOTIFY subtitleFilesChanged)
    Q_PROPERTY(QStringList audioTracks READ audioTracks NOTIFY tracksChanged)
    Q_PROPERTY(QStringList subtitleTracks READ subtitleTracks NOTIFY tracksChanged)

public:
    explicit ApplicationUI(QObject *parent = 0);
    virtual ~ApplicationUI();

    MediaLibrary* library() const;
    QString title() const;
    QString currentPath() const;
    QString state() const;
    QString subtitle() const;
    QString osd() const;
    int position() const;
    int duration() const;
    bool hasVideo() const;
    bool seeking() const;
    bool playlistVisible() const;
    bool controlsVisible() const;
    bool subtitlesEnabled() const;
    int subtitleDelay() const;
    int volume() const;
    int playbackRate() const;
    int repeatMode() const;
    int loopA() const;
    int loopB() const;
    bool loopActive() const;
    QStringList subtitleFiles() const;
    int subtitleFileIndex() const;
    QString subtitleEncoding() const;
    QStringList audioTracks() const;
    QStringList subtitleTracks() const;

    Q_INVOKABLE void playAt(int index);
    Q_INVOKABLE void playPath(const QString &path);
    Q_INVOKABLE void togglePlayback();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(int positionMs);
    Q_INVOKABLE void skip(int deltaMs);
    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void setPlaybackRate(int permille);
    Q_INVOKABLE void cyclePlaybackRate();
    Q_INVOKABLE void cycleRepeat();
    Q_INVOKABLE void setLoopA();
    Q_INVOKABLE void setLoopB();
    Q_INVOKABLE void clearLoop();
    Q_INVOKABLE void toggleSubtitles();
    Q_INVOKABLE void adjustSubtitleDelay(int deltaMs);
    Q_INVOKABLE void cycleSubtitleFile();
    Q_INVOKABLE void setSubtitleFileIndex(int index);
    Q_INVOKABLE void cycleSubtitleEncoding();
    Q_INVOKABLE void refreshLibrary();
    Q_INVOKABLE void togglePlaylist();
    Q_INVOKABLE void toggleControls();
    Q_INVOKABLE void setSeeking(bool seeking);
    Q_INVOKABLE void setPlaylistVisible(bool visible);
    Q_INVOKABLE void setControlsVisible(bool visible);
    Q_INVOKABLE void showOsd(const QString &text);
    Q_INVOKABLE void quit();

signals:
    void initPlayerRequest(const QString &windowId,
                           const QString &windowGroup,
                           int width,
                           int height);
    void playRequest(const QString &path, int resumeMs);
    void togglePauseRequest();
    void pauseRequest();
    void stopRequest();
    void seekRequest(int positionMs);
    void skipRequest(int deltaMs);
    void subtitlesRequest(bool enabled);
    void subtitleDelayRequest(int delayMs);
    void subtitleFileRequest(const QString &path, const QString &encoding);
    void volumeRequest(int percent);
    void speedRequest(int permille);
    void shutdownRequest();

    void titleChanged(const QString &title);
    void stateChanged(const QString &state);
    void subtitleChanged(const QString &text);
    void osdChanged(const QString &osd);
    void positionChanged(int position, int duration);
    void seekingChanged(bool seeking);
    void playlistVisibleChanged(bool visible);
    void controlsChanged(bool visible);
    void subtitlesChanged();
    void playbackChanged();
    void loopChanged();
    void subtitleFilesChanged();
    void tracksChanged();

public slots:
    void onInitialized(bool success, const QString &message);
    void onPlayerPositionChanged(int position, int duration);
    void onPlayerStateChanged(const QString &state);
    void onPlayerSubtitleChanged(const QString &text);
    void onTracksChanged(const QStringList &audioTracks, const QStringList &subtitleTracks);
    void onPlayerError(const QString &message);
    void clearOsd();

private:
    void setupConnections();
    void saveCurrentProgress(bool completed);
    void formatTitle();
    void applySubtitleFile();

    MediaLibrary *m_library;
    PlayerWorker *m_worker;
    QThread *m_thread;
    VideoSurface *m_surface;
    bb::cascades::Page *m_page;

    QString m_title;
    QString m_state;
    QString m_subtitle;
    QString m_osd;
    int m_position;
    int m_duration;
    int m_currentIndex;
    int m_lastSavedPosition;
    int m_subtitleDelay;
    int m_volume;
    int m_volumeBeforeMute;
    int m_playbackRate;
    int m_repeatMode;
    int m_loopA;
    int m_loopB;
    int m_subtitleFileIndex;
    bool m_hasVideo;
    bool m_seeking;
    bool m_playlistVisible;
    bool m_controlsVisible;
    bool m_subtitlesEnabled;
    QStringList m_subtitleFiles;
    QStringList m_subtitleEncodings;
    QStringList m_audioTracks;
    QStringList m_subtitleTracks;
    QString m_subtitleEncoding;
    QString m_currentPath;
    QTimer *m_osdTimer;
};

#endif
