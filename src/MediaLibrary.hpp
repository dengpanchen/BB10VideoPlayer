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
    Q_PROPERTY(int count READ count NOTIFY libraryChanged)

public:
    explicit MediaLibrary(QObject *parent = 0);

    bb::cascades::DataModel* model() const;
    int count() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QString pathAt(int index) const;
    Q_INVOKABLE int resumeAt(int index) const;
    Q_INVOKABLE int durationAt(int index) const;
    Q_INVOKABLE int progressOf(const QString &path) const;
    Q_INVOKABLE void setProgress(const QString &path, int position, int duration);
    Q_INVOKABLE void saveCurrentPlaylist();
    Q_INVOKABLE QString formatTime(int milliseconds) const;

signals:
    void libraryChanged(int count);

private:
    QString dataDir() const;
    QString progressFile() const;
    QString playlistFile() const;
    void loadProgress();
    void saveProgress();
    void loadPlaylistOrScan();
    void rebuildModel();
    static QString encodePath(const QString &path);
    static QString decodePath(const QString &encoded);
    static QString formatTimeStatic(int milliseconds);

    bb::cascades::DataModel *m_model;
    QStringList m_paths;
    QVariantList m_rows;
    QHash<QString, int> m_progress;
    QHash<QString, int> m_durations;
};

#endif
