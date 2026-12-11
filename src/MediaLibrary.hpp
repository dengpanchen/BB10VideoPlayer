#ifndef BB10VIDEOPLAYER_MEDIALIBRARY_HPP
#define BB10VIDEOPLAYER_MEDIALIBRARY_HPP

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace bb {
namespace cascades {
class DataModel;
}
}

class MediaLibrary : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bb::cascades::DataModel* model READ model CONSTANT)
    Q_PROPERTY(bb::cascades::DataModel* browserModel READ browserModel CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY libraryChanged)
    Q_PROPERTY(QString currentDir READ currentDir NOTIFY browserChanged)

public:
    explicit MediaLibrary(QObject *parent = 0);

    bb::cascades::DataModel* model() const;
    bb::cascades::DataModel* browserModel() const;
    int count() const;
    QString currentDir() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QString pathAt(int index) const;
    Q_INVOKABLE int resumeAt(int index) const;
    Q_INVOKABLE int durationAt(int index) const;
    Q_INVOKABLE int progressOf(const QString &path) const;
    Q_INVOKABLE void setProgress(const QString &path, int position, int duration);
    Q_INVOKABLE void saveCurrentPlaylist();
    Q_INVOKABLE QString formatTime(int milliseconds) const;

    Q_INVOKABLE void setFilter(const QString &text);
    Q_INVOKABLE void addPath(const QString &path);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void moveItem(int from, int to);

    Q_INVOKABLE void browse(const QString &path);
    Q_INVOKABLE void browseUp();
    Q_INVOKABLE QString browserPathAt(int index) const;
    Q_INVOKABLE bool browserIsDirectory(int index) const;

signals:
    void libraryChanged(int count);
    void browserChanged(const QString &path);

private:
    QString dataDir() const;
    QString progressFile() const;
    QString playlistFile() const;
    QString defaultDir() const;
    void loadProgress();
    void saveProgress();
    void loadPlaylistOrScan();
    void rebuildModel();
    void rebuildBrowserModel();
    static QString encodePath(const QString &path);
    static QString decodePath(const QString &encoded);
    static QString formatTimeStatic(int milliseconds);

    bb::cascades::DataModel *m_model;
    bb::cascades::DataModel *m_browserModel;
    QStringList m_paths;
    QStringList m_visiblePaths;
    QStringList m_browserPaths;
    QList<bool> m_browserIsDir;
    QVariantList m_rows;
    QVariantList m_browserRows;
    QHash<QString, int> m_progress;
    QHash<QString, int> m_durations;
    QString m_filter;
    QString m_currentDir;
};

#endif
