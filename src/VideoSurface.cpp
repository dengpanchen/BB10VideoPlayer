#include "VideoSurface.hpp"

#include <QByteArray>

VideoSurface::VideoSurface(QObject *parent)
    : QObject(parent)
    , m_context(0)
    , m_window(0)
    , m_width(0)
    , m_height(0)
{
}

VideoSurface::~VideoSurface()
{
    if (m_window) {
        screen_destroy_window(m_window);
        m_window = 0;
    }
    if (m_context) {
        screen_destroy_context(m_context);
        m_context = 0;
    }
}

bool VideoSurface::create(const QString &group,
                          const QString &id,
                          int x,
                          int y,
                          int width,
                          int height)
{
    m_windowGroup = group;
    m_windowId = id;

    QByteArray groupBytes = group.toAscii();
    QByteArray idBytes = id.toAscii();

    if (screen_create_context(&m_context, SCREEN_APPLICATION_CONTEXT) != 0) {
        return false;
    }

    if (width <= 0 || height <= 0) {
        int displayCount = 0;
        screen_display_t displays[4] = { 0, 0, 0, 0 };
        int displaySize[2] = { 0, 0 };

        if (screen_get_context_property_iv(m_context,
                                           SCREEN_PROPERTY_DISPLAY_COUNT,
                                           &displayCount) == 0 && displayCount > 0) {
            if (displayCount > 4) {
                displayCount = 4;
            }
            if (screen_get_context_property_pv(m_context,
                                               SCREEN_PROPERTY_DISPLAYS,
                                               (void**) displays) == 0) {
                screen_get_display_property_iv(displays[0],
                                               SCREEN_PROPERTY_SIZE,
                                               displaySize);
                width = displaySize[0];
                height = displaySize[1];
            }
        }
    }

    if (width <= 0 || height <= 0) {
        return false;
    }

    m_width = width;
    m_height = height;

    if (screen_create_window_type(&m_window, m_context, SCREEN_CHILD_WINDOW) != 0) {
        return false;
    }

    if (screen_join_window_group(m_window, groupBytes.constData()) != 0) {
        return false;
    }

    if (screen_set_window_property_cv(m_window,
                                      SCREEN_PROPERTY_ID_STRING,
                                      idBytes.length(),
                                      idBytes.constData()) != 0) {
        return false;
    }

    int usage = SCREEN_USAGE_NATIVE;
    if (screen_set_window_property_iv(m_window, SCREEN_PROPERTY_USAGE, &usage) != 0) {
        return false;
    }

    int size[2];
    size[0] = width;
    size[1] = height;
    if (screen_set_window_property_iv(m_window, SCREEN_PROPERTY_BUFFER_SIZE, size) != 0) {
        return false;
    }
    if (screen_set_window_property_iv(m_window, SCREEN_PROPERTY_SOURCE_SIZE, size) != 0) {
        return false;
    }

    // Cascades ForeignWindowControl requires the native window to be behind
    // the main Cascades window so QML controls can be drawn over the video.
    int zorder = -5;
    if (screen_set_window_property_iv(m_window, SCREEN_PROPERTY_ZORDER, &zorder) != 0) {
        return false;
    }

    int position[2];
    position[0] = x;
    position[1] = y;
    if (screen_set_window_property_iv(m_window, SCREEN_PROPERTY_POSITION, position) != 0) {
        return false;
    }

    if (screen_create_window_buffers(m_window, 1) != 0) {
        return false;
    }

    return true;
}

QString VideoSurface::windowId() const
{
    return m_windowId;
}

QString VideoSurface::windowGroup() const
{
    return m_windowGroup;
}

int VideoSurface::width() const
{
    return m_width;
}

int VideoSurface::height() const
{
    return m_height;
}
