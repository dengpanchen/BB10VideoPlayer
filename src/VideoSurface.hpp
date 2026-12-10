#ifndef BB10VIDEOPLAYER_VIDEOSURFACE_HPP
#define BB10VIDEOPLAYER_VIDEOSURFACE_HPP

#include <QObject>
#include <QString>

#include <screen/screen.h>

class VideoSurface : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString windowId READ windowId CONSTANT)
    Q_PROPERTY(QString windowGroup READ windowGroup CONSTANT)
    Q_PROPERTY(int width READ width CONSTANT)
    Q_PROPERTY(int height READ height CONSTANT)

public:
    explicit VideoSurface(QObject *parent = 0);
    virtual ~VideoSurface();

    bool create(const QString &group,
                const QString &id,
                int x,
                int y,
                int width,
                int height);

    QString windowId() const;
    QString windowGroup() const;
    int width() const;
    int height() const;

private:
    screen_context_t m_context;
    screen_window_t m_window;
    QString m_windowId;
    QString m_windowGroup;
    int m_width;
    int m_height;
};

#endif
