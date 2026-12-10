#include "MediaLibrary.hpp"

#include <bb/cascades/ArrayDataModel>
#include <bb/cascades/DataModel>

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QTextStream>
#include <QUrl>
#include <QVariantMap>

MediaLibrary::MediaLibrary(QObject *parent)
    : QObject(parent)
    , m_model(0)
{
    bb::cascades::ArrayDataModel *model = new bb::cascades::ArrayDataModel(this);
    m_model = model;

    QDir dir(dataDir());
    if (!dir.exists()) {
        dir.mkpath(dataDir());
    }

    loadProgress();
    loadPlaylistOrScan();
}

bb::cascades::DataModel* MediaLibrary::model() const
{
    return m_model;
}

int MediaLibrary::count() const
{
    return m_paths.size();
}

QString MediaLibrary::dataDir() const
{
    return "/accounts/1000/appdata/testDev_bb10videoplayer/data";
}

QString MediaLibrary::progressFile() const
{
    return dataDir() + "/progress.tsv";
}

QString MediaLibrary::playlistFile() const
{
    return dataDir() + "/playlist.tsv";
}

QString MediaLibrary::encodePath(const QString &path)
{
    return QString::fromUtf8(QUrl::fromLocalFile(path).toEncoded().constData());
}

QString MediaLibrary::decodePath(const QString &encoded)
{
    if (encoded.startsWith("file:")) {
        return QUrl::fromEncoded(encoded.toUtf8()).toLocalFile();
    }
    return QUrl::fromPercentEncoding(encoded.toUtf8());
}

void MediaLibrary::loadProgress()
{
    QFile file(progressFile());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    stream.setCodec("UTF-8");

    while (!stream.atEnd()) {
        const QStringList fields = stream.readLine().split('\t');
        if (fields.size() < 3) {
            continue;
        }
        const QString path = decodePath(fields.at(0));
        m_progress[path] = qMax(0, fields.at(1).toInt());
        m_durations[path] = qMax(0, fields.at(2).toInt());
    }
    file.close();
}

void MediaLibrary::saveProgress()
{
    QFile file(progressFile());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    stream.setCodec("UTF-8");

    QHash<QString, int>::const_iterator it = m_progress.constBegin();
    while (it != m_progress.constEnd()) {
        stream << encodePath(it.key()) << "\t" << it.value() << "\t"
               << m_durations.value(it.key(), 0) << "\n";
        ++it;
    }
    file.close();
}

void MediaLibrary::loadPlaylistOrScan()
{
    m_paths.clear();

    QFile file(playlistFile());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream.setCodec("UTF-8");
        while (!stream.atEnd()) {
            const QString line = stream.readLine().trimmed();
            if (line.isEmpty()) {
                continue;
            }
            const QString path = decodePath(line);
            if (QFile::exists(path)) {
                m_paths << path;
            }
        }
        file.close();
    }

    if (m_paths.isEmpty()) {
        QStringList nameFilters;
        nameFilters << "*.mp4" << "*.mkv" << "*.avi" << "*.mov" << "*.m4v"
                    << "*.ts" << "*.m2ts" << "*.webm" << "*.wmv" << "*.flv"
                    << "*.mpg" << "*.mpeg" << "*.3gp" << "*.mts";

        QStringList roots;
        roots << "/accounts/1000/shared/videos"
              << "/accounts/1000/shared/video"
              << "/accounts/1000/shared/movies"
              << "/accounts/1000/shared/Downloads"
              << "/accounts/1000/shared/downloads"
              << "/accounts/1000/shared/misc"
              << "/accounts/1000/shared/books"
              << "/accounts/1000/shared";

        QSet<QString> seen;
        foreach (const QString &root, roots) {
            if (!QDir(root).exists()) {
                continue;
            }

            const bool recursive = (root != "/accounts/1000/shared");
            QDirIterator it(root,
                            nameFilters,
                            QDir::Files,
                            recursive ? QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags);

            while (it.hasNext() && m_paths.size() < 3000) {
                const QString path = it.next();
                if (seen.contains(path)) {
                    continue;
                }
                seen.insert(path);
                m_paths << path;
            }
        }

        saveCurrentPlaylist();
    }

    rebuildModel();
}

void MediaLibrary::rebuildModel()
{
    m_rows.clear();

    foreach (const QString &path, m_paths) {
        const QFileInfo info(path);
        const int resume = m_progress.value(path, 0);
        const int duration = m_durations.value(path, 0);

        QVariantMap row;
        row["path"] = path;
        row["title"] = info.completeBaseName();
        row["resume"] = resume > 0 ? formatTime(resume) : QString();
        row["duration"] = duration > 0 ? formatTime(duration) : QString();
        m_rows << row;
    }

    bb::cascades::ArrayDataModel *model = qobject_cast<bb::cascades::ArrayDataModel*>(m_model);
    if (model) {
        model->clear();
        model->append(m_rows);
    }

    emit libraryChanged(m_paths.size());
}

void MediaLibrary::refresh()
{
    loadProgress();
    loadPlaylistOrScan();
}

QString MediaLibrary::pathAt(int index) const
{
    if (index < 0 || index >= m_paths.size()) {
        return QString();
    }
    return m_paths.at(index);
}

int MediaLibrary::resumeAt(int index) const
{
    const QString path = pathAt(index);
    if (path.isEmpty()) {
        return 0;
    }
    return m_progress.value(path, 0);
}

int MediaLibrary::durationAt(int index) const
{
    const QString path = pathAt(index);
    if (path.isEmpty()) {
        return 0;
    }
    return m_durations.value(path, 0);
}

int MediaLibrary::progressOf(const QString &path) const
{
    return m_progress.value(path, 0);
}

void MediaLibrary::setProgress(const QString &path, int position, int duration)
{
    if (path.isEmpty()) {
        return;
    }

    m_progress[path] = qMax(0, position);
    if (duration > 0) {
        m_durations[path] = duration;
    }
    saveProgress();
    rebuildModel();
}

void MediaLibrary::saveCurrentPlaylist()
{
    QFile file(playlistFile());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    stream.setCodec("UTF-8");
    foreach (const QString &path, m_paths) {
        stream << encodePath(path) << "\n";
    }
    file.close();
}

QString MediaLibrary::formatTime(int milliseconds) const
{
    return formatTimeStatic(milliseconds);
}

QString MediaLibrary::formatTimeStatic(int milliseconds)
{
    if (milliseconds <= 0) {
        return "00:00";
    }

    const int totalSeconds = milliseconds / 1000;
    const int hours = totalSeconds / 3600;
    const int minutes = (totalSeconds % 3600) / 60;
    const int seconds = totalSeconds % 60;

    if (hours > 0) {
        return QString("%1:%2:%3")
                .arg(hours, 2, 10, QChar('0'))
                .arg(minutes, 2, 10, QChar('0'))
                .arg(seconds, 2, 10, QChar('0'));
    }

    return QString("%1:%2")
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
}
