#include "PlayerWorker.hpp"

#include <QByteArray>
#include <QDebug>
#include <QRegExp>
#include <QUrl>
#include <QStringList>

#include <errno.h>
#include <string.h>
#include <sys/stat.h>

static int parseDurationValue(const QString &value)
{
    QString v = value.trimmed();
    if (v.isEmpty()) {
        return 0;
    }

    if (v.contains(':')) {
        QStringList parts = v.split(':');
        int hours = 0;
        int minutes = 0;
        double seconds = 0.0;

        if (parts.size() >= 3) {
            hours = parts.at(parts.size() - 3).toInt();
            minutes = parts.at(parts.size() - 2).toInt();
            seconds = parts.at(parts.size() - 1).toDouble();
        } else if (parts.size() == 2) {
            minutes = parts.at(0).toInt();
            seconds = parts.at(1).toDouble();
        }

        return hours * 3600000 + minutes * 60000 + (int) (seconds * 1000.0 + 0.5);
    }

    return v.toInt();
}

PlayerWorker::PlayerWorker(QObject *parent)
    : QObject(parent)
    , m_connection(0)
    , m_context(0)
    , m_videoOutput(-1)
    , m_audioOutput(-1)
    , m_positionMs(0)
    , m_durationMs(0)
    , m_subtitleDelayMs(0)
    , m_volumePercent(80)
    , m_speedPermille(1000)
    , m_subtitleEnabled(true)
    , m_paused(false)
    , m_initialized(false)
    , m_timer(0)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(250);
    connect(m_timer, SIGNAL(timeout()), this, SLOT(pollEvents()));
}

PlayerWorker::~PlayerWorker()
{
    shutdown();
}

void PlayerWorker::initialize(const QString &windowId,
                              const QString &windowGroup,
                              int width,
                              int height)
{
    if (m_initialized) {
        emit initialized(true, "Already initialized");
        return;
    }

    m_connection = mmr_connect(NULL);
    if (!m_connection) {
        emit initialized(false, QString("mmr_connect failed: %1").arg(strerror(errno)));
        return;
    }

    m_context = mmr_context_create(m_connection,
                                   "BB10VideoPlayerContext",
                                   0,
                                   S_IRWXU | S_IRWXG | S_IRWXO);
    if (!m_context) {
        emit initialized(false, QString("mmr_context_create failed: %1").arg(strerror(errno)));
        return;
    }

    const QString outputUrl = QString("screen:?winid=%1&wingrp=%2")
            .arg(windowId)
            .arg(windowGroup);
    const QByteArray outputBytes = outputUrl.toAscii();

    m_videoOutput = mmr_output_attach(m_context, outputBytes.constData(), "video");
    if (m_videoOutput == -1) {
        emit initialized(false, "Failed to attach video output");
        return;
    }

    m_audioOutput = mmr_output_attach(m_context, "audio:default", "audio");
    if (m_audioOutput == -1) {
        emit initialized(false, "Failed to attach audio output");
        return;
    }

    setVolume(m_volumePercent);

    strm_dict_t *params = strm_dict_new();
    if (params) {
        const QByteArray w = QByteArray::number(qMax(1, width));
        const QByteArray h = QByteArray::number(qMax(1, height));
        strm_dict_set(params, "video_dest_x", "0");
        strm_dict_set(params, "video_dest_y", "0");
        strm_dict_set(params, "video_dest_w", w.constData());
        strm_dict_set(params, "video_dest_h", h.constData());
        mmr_output_parameters(m_context, m_videoOutput, params);
        params = 0;
    }

    m_initialized = true;
    m_timer->start();
    emit initialized(true, "Player ready");
}

void PlayerWorker::play(const QString &path, int resumeMs)
{
    if (!m_initialized || !m_context) {
        emit errorOccurred("Player is not ready");
        return;
    }

    stopInternal(false);

    m_currentPath = path;
    m_positionMs = 0;
    m_durationMs = 0;
    m_paused = false;
    m_speedPermille = 1000;
    m_subtitlePath = SubtitleParser::findForVideo(path);
    m_subtitleCodec = "UTF-8";
    m_cues = SubtitleParser::parseFile(m_subtitlePath, m_subtitleCodec);

    const QByteArray inputUrl = QUrl::fromLocalFile(path).toEncoded();
    if (mmr_input_attach(m_context, inputUrl.constData(), "track") != 0) {
        emit errorOccurred(QString("Cannot open %1").arg(path));
        emit stateChanged("stopped");
        return;
    }

    if (mmr_play(m_context) != 0) {
        emit errorOccurred("mmr_play failed");
        emit stateChanged("stopped");
        return;
    }

    if (resumeMs > 0) {
        const QByteArray position = QByteArray::number(resumeMs);
        mmr_seek(m_context, position.constData());
    }

    mmr_speed_set(m_context, 1000);
    emit stateChanged("playing");
    updateSubtitle();
}

void PlayerWorker::togglePause()
{
    if (!m_initialized || !m_context) {
        return;
    }

    if (m_paused) {
        mmr_speed_set(m_context, m_speedPermille);
        m_paused = false;
        emit stateChanged("playing");
    } else {
        mmr_speed_set(m_context, 0);
        m_paused = true;
        emit stateChanged("paused");
    }
}

void PlayerWorker::pause()
{
    if (!m_initialized || !m_context || m_paused) {
        return;
    }

    mmr_speed_set(m_context, 0);
    m_paused = true;
    emit stateChanged("paused");
}

void PlayerWorker::stop()
{
    stopInternal(true);
}

void PlayerWorker::stopInternal(bool notify)
{
    if (m_context) {
        mmr_stop(m_context);
        mmr_input_detach(m_context);
    }

    m_positionMs = 0;
    m_paused = false;
    m_cues.clear();
    emit subtitleChanged(QString());

    if (notify) {
        emit stateChanged("stopped");
    }
}

void PlayerWorker::seek(int positionMs)
{
    if (!m_initialized || !m_context) {
        return;
    }

    const QByteArray position = QByteArray::number(qMax(0, positionMs));
    if (mmr_seek(m_context, position.constData()) != 0) {
        emit errorOccurred("Seek failed");
    }
}

void PlayerWorker::skip(int deltaMs)
{
    seek(m_positionMs + deltaMs);
}

void PlayerWorker::setSubtitleEnabled(bool enabled)
{
    m_subtitleEnabled = enabled;
    updateSubtitle();
}

void PlayerWorker::setSubtitleDelay(int delayMs)
{
    m_subtitleDelayMs = delayMs;
    updateSubtitle();
}

void PlayerWorker::setSubtitleFile(const QString &path, const QString &codecName)
{
    m_subtitlePath = path;
    m_subtitleCodec = codecName.isEmpty() ? QString("UTF-8") : codecName;
    m_cues = SubtitleParser::parseFile(m_subtitlePath, m_subtitleCodec);
    updateSubtitle();
}

void PlayerWorker::setVolume(int percent)
{
    m_volumePercent = percent;
    if (percent < 0) {
        m_volumePercent = 0;
    }
    if (percent > 100) {
        m_volumePercent = 100;
    }

    if (!m_context || m_audioOutput == -1) {
        return;
    }

    strm_dict_t *params = strm_dict_new();
    if (!params) {
        return;
    }

    const QByteArray value = QByteArray::number(m_volumePercent);
    strm_dict_set(params, "volume", value.constData());
    strm_dict_set(params, "audio_type", "multimedia");
    mmr_output_parameters(m_context, m_audioOutput, params);
}

void PlayerWorker::setSpeed(int permille)
{
    m_speedPermille = permille;
    if (m_speedPermille < 250) {
        m_speedPermille = 250;
    }
    if (m_speedPermille > 2000) {
        m_speedPermille = 2000;
    }

    if (!m_context) {
        return;
    }

    if (!m_paused) {
        mmr_speed_set(m_context, m_speedPermille);
    }
}

void PlayerWorker::updateSubtitle()
{
    if (!m_subtitleEnabled) {
        emit subtitleChanged(QString());
        return;
    }

    emit subtitleChanged(SubtitleParser::currentText(m_cues, m_positionMs, m_subtitleDelayMs));
}

void PlayerWorker::pollEvents()
{
    if (!m_context) {
        return;
    }

    while (true) {
        const mmr_event_t *event = mmr_event_get(m_context);
        if (!event || event->type == MMR_EVENT_NONE) {
            break;
        }

        if (event->type == MMR_EVENT_STATUS) {
            if (event->pos_str) {
                m_positionMs = QString(event->pos_str).toInt();
            }
            emit positionChanged(m_positionMs, m_durationMs);
            updateSubtitle();
        } else if (event->type == MMR_EVENT_METADATA && event->data) {
            const char *duration = strm_dict_find_value(event->data, "md_title_duration");
            if (duration) {
                m_durationMs = parseDurationValue(QString(duration));
                emit positionChanged(m_positionMs, m_durationMs);
            }

            QStringList audioTracks;
            QStringList subtitleTracks;
            for (unsigned int i = 0; i < 16; ++i) {
                strm_dict_t *track = mmr_metadata_split(event->data, "audio", i);
                if (!track) {
                    break;
                }
                const char *lang = strm_dict_find_value(track, "lang");
                const char *fourcc = strm_dict_find_value(track, "fourcc");
                QString label = QString("Audio %1").arg(i + 1);
                if (lang && *lang) {
                    label += QString(" %1").arg(lang);
                }
                if (fourcc && *fourcc) {
                    label += QString(" (%1)").arg(fourcc);
                }
                audioTracks << label;
                strm_dict_destroy(track);
            }

            for (unsigned int i = 0; i < 16; ++i) {
                strm_dict_t *track = mmr_metadata_split(event->data, "subpicture", i);
                if (!track) {
                    break;
                }
                const char *lang = strm_dict_find_value(track, "lang");
                QString label = QString("Subtitle %1").arg(i + 1);
                if (lang && *lang) {
                    label += QString(" %1").arg(lang);
                }
                subtitleTracks << label;
                strm_dict_destroy(track);
            }

            emit tracksChanged(audioTracks, subtitleTracks);
        } else if (event->type == MMR_EVENT_STATE) {
            if (event->state == MMR_STATE_PLAYING) {
                m_paused = (event->speed == 0);
                emit stateChanged(m_paused ? "paused" : "playing");
            } else if (event->state == MMR_STATE_STOPPED) {
                emit stateChanged("stopped");
            }
        } else if (event->type == MMR_EVENT_ERROR) {
            emit stateChanged("ended");
        }
    }
}

void PlayerWorker::shutdown()
{
    if (m_timer) {
        m_timer->stop();
    }

    if (m_context) {
        mmr_stop(m_context);
        mmr_input_detach(m_context);
        if (m_audioOutput != -1) {
            mmr_output_detach(m_context, m_audioOutput);
            m_audioOutput = -1;
        }
        if (m_videoOutput != -1) {
            mmr_output_detach(m_context, m_videoOutput);
            m_videoOutput = -1;
        }
        mmr_context_destroy(m_context);
        m_context = 0;
    }

    if (m_connection) {
        mmr_disconnect(m_connection);
        m_connection = 0;
    }

    m_initialized = false;
}
