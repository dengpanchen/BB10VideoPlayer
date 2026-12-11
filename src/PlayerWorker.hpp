#ifndef BB10VIDEOPLAYER_PLAYERWORKER_HPP
#define BB10VIDEOPLAYER_PLAYERWORKER_HPP

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <mm/renderer.h>
#include <mm/renderer/events.h>
#include <sys/strm.h>

#include "SubtitleParser.hpp"

class PlayerWorker : public QObject
{
    Q_OBJECT

public:
    explicit PlayerWorker(QObject *parent = 0);
    virtual ~PlayerWorker();

public slots:
    void initialize(const QString &windowId,
                    const QString &windowGroup,
                    int width,
                    int height);
    void play(const QString &path, int resumeMs);
    void togglePause();
    void pause();
    void stop();
    void seek(int positionMs);
    void skip(int deltaMs);
    void setSubtitleEnabled(bool enabled);
    void setSubtitleDelay(int delayMs);
    void setSubtitleFile(const QString &path, const QString &codecName);
    void setVolume(int percent);
    void setSpeed(int permille);
    void pollEvents();
    void shutdown();

signals:
    void initialized(bool success, const QString &message);
    void positionChanged(int position, int duration);
    void stateChanged(const QString &state);
    void subtitleChanged(const QString &text);
    void tracksChanged(const QStringList &audioTracks, const QStringList &subtitleTracks);
    void errorOccurred(const QString &message);

private:
    void stopInternal(bool notify);
    void updateSubtitle();

    mmr_connection_t *m_connection;
    mmr_context_t *m_context;
    int m_videoOutput;
    int m_audioOutput;
    int m_positionMs;
    int m_durationMs;
    int m_subtitleDelayMs;
    int m_volumePercent;
    int m_speedPermille;
    bool m_subtitleEnabled;
    bool m_paused;
    bool m_initialized;
    QString m_currentPath;
    QString m_subtitlePath;
    QString m_subtitleCodec;
    QList<SubtitleCue> m_cues;
    QTimer *m_timer;
};

#endif
