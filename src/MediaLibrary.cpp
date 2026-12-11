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
    , m_browserModel(0)
{
    bb::cascades::ArrayDataModel *model = new bb::cascades::ArrayDataModel(this);
    m_model = model;

    bb::cascades::ArrayDataModel *browser = new bb::cascades::ArrayDataModel(this);
    m_browserModel = browser;

    QDir dir(dataDir());
    if (!dir.exists()) {
        dir.mkpath(dataDir());
    }

    loadProgress();
    loadPlaylistOrScan();
    browse(defaultDir());
}

bb::cascades::DataModel* MediaLibrary::model() const
{
    return m_model;
}

bb::cascades::DataModel* MediaLibrary::browserModel() const
{
    return m_browserModel;
}

int MediaLibrary::count() const
{
    return m_visiblePaths.size();
}

QString MediaLibrary::currentDir() const
{
    return m_currentDir;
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

QString MediaLibrary::defaultDir() const
{
    const QStringList candidates;
    QStringList roots = candidates;
    roots << "/accounts/1000/shared/videos"
          << "/accounts/1000/shared/video"
          << "/accounts/1000/shared/movies"
          << "/accounts/1000/shared/Downloads"
          << "/accounts/1000/shared/downloads"
          << "/accounts/1000/shared";

    foreach (const QString &root, roots) {
        if (QDir(root).exists()) {
            return root;
        }
    }
    return "/accounts/1000/shared";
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

    m_visiblePaths = m_paths;
    rebuildModel();
}

void MediaLibrary::rebuildModel()
{
    m_rows.clear();

    foreach (const QString &path, m_visiblePaths) {
        const QFileInfo info(path);
        const int resume = m_progress.value(path, 0);
        const int duration = m_durations.value(path, 0);

        QVariantMap row;
        row["path"] = path;
        row["title"] = info.completeBaseName();
        row["resume"] = resume > 0 ? formatTimeStatic(resume) : QString();
        row["duration"] = duration > 0 ? formatTimeStatic(duration) : QString();
        m_rows << row;
    }

    bb::cascades::ArrayDataModel *model = qobject_cast<bb::cascades::ArrayDataModel*>(m_model);
    if (model) {
        model->clear();
        model->append(m_rows);
    }

    emit libraryChanged(m_visiblePaths.size());
}

void MediaLibrary::rebuildBrowserModel()
{
    m_browserRows.clear();

    for (int i = 0; i < m_browserPaths.size(); ++i) {
        const QString path = m_browserPaths.at(i);
        const QFileInfo info(path);
        QVariantMap row;
        row["title"] = info.fileName();
        row["path"] = path;
        row["isDir"] = m_browserIsDir.at(i);
        m_browserRows << row;
    }

    bb::cascades::ArrayDataModel *model = qobject_cast<bb::cascades::ArrayDataModel*>(m_browserModel);
    if (model) {
        model->clear();
        model->append(m_browserRows);
    }

    emit browserChanged(m_currentDir);
}

void MediaLibrary::browse(const QString &path)
{
    QString target = path;
    if (target.isEmpty() || !QDir(target).exists()) {
        target = defaultDir();
    }

    m_currentDir = QDir(target).absolutePath();
    m_browserPaths.clear();
    m_browserIsDir.clear();

    const QDir dir(m_currentDir);
    const QStringList dirs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    foreach (const QString &name, dirs) {
        m_browserPaths << dir.absoluteFilePath(name);
        m_browserIsDir << true;
    }

    QStringList nameFilters;
    nameFilters << "*.mp4" << "*.mkv" << "*.avi" << "*.mov" << "*.m4v"
                << "*.ts" << "*.m2ts" << "*.webm" << "*.wmv" << "*.flv"
                << "*.mpg" << "*.mpeg" << "*.3gp" << "*.mts";
    const QStringList files = dir.entryList(nameFilters, QDir::Files, QDir::Name);
    foreach (const QString &name, files) {
        m_browserPaths << dir.absoluteFilePath(name);
        m_browserIsDir << false;
    }

    rebuildBrowserModel();
}

void MediaLibrary::browseUp()
{
    // QDir::parentPath() is Qt 5 only; QFileInfo::absolutePath() is the Qt 4.8 equivalent.
    const QString parent = QFileInfo(m_currentDir).absolutePath();
    browse(parent.isEmpty() || parent == m_currentDir ? defaultDir() : parent);
}

QString MediaLibrary::browserPathAt(int index) const
{
    if (index < 0 || index >= m_browserPaths.size()) {
        return QString();
    }
    return m_browserPaths.at(index);
}

bool MediaLibrary::browserIsDirectory(int index) const
{
    if (index < 0 || index >= m_browserIsDir.size()) {
        return false;
    }
    return m_browserIsDir.at(index);
}

void MediaLibrary::setFilter(const QString &text)
{
    m_filter = text.trimmed().toLower();
    m_visiblePaths.clear();

    foreach (const QString &path, m_paths) {
        if (m_filter.isEmpty() || QFileInfo(path).fileName().toLower().contains(m_filter)) {
            m_visiblePaths << path;
        }
    }

    rebuildModel();
}

void MediaLibrary::addPath(const QString &path)
{
    if (path.isEmpty() || m_paths.contains(path)) {
        return;
    }

    m_paths << path;
    saveCurrentPlaylist();
    setFilter(m_filter);
}

void MediaLibrary::removeAt(int index)
{
    if (index < 0 || index >= m_visiblePaths.size()) {
        return;
    }

    const QString path = m_visiblePaths.at(index);
    const int realIndex = m_paths.indexOf(path);
    if (realIndex >= 0) {
        m_paths.removeAt(realIndex);
    }
    saveCurrentPlaylist();
    setFilter(m_filter);
}

void MediaLibrary::moveItem(int from, int to)
{
    if (from < 0 || from >= m_visiblePaths.size() ||
            to < 0 || to >= m_visiblePaths.size() || from == to) {
        return;
    }

    const int realFrom = m_paths.indexOf(m_visiblePaths.at(from));
    const int realTo = m_paths.indexOf(m_visiblePaths.at(to));
    if (realFrom < 0 || realTo < 0) {
        return;
    }

    m_paths.swap(realFrom, realTo);
    saveCurrentPlaylist();
    setFilter(m_filter);
}

void MediaLibrary::refresh()
{
    loadProgress();
    loadPlaylistOrScan();
    browse(m_currentDir);
}

QString MediaLibrary::pathAt(int index) const
{
    if (index < 0 || index >= m_visiblePaths.size()) {
        return QString();
    }
    return m_visiblePaths.at(index);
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
