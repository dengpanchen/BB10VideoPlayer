APP_NAME = BB10VideoPlayer
TEMPLATE = app
TARGET = BB10VideoPlayer

CONFIG += qt warn_on cascades10
CONFIG -= app_bundle

QT += core

INCLUDEPATH += $$PWD/src

LIBS += -lscreen
LIBS += -lmmrndclient
LIBS += -lstrm

SOURCES += \
    $$PWD/src/main.cpp \
    $$PWD/src/ApplicationUI.cpp \
    $$PWD/src/VideoSurface.cpp \
    $$PWD/src/MediaLibrary.cpp \
    $$PWD/src/SubtitleParser.cpp \
    $$PWD/src/PlayerWorker.cpp

HEADERS += \
    $$PWD/src/ApplicationUI.hpp \
    $$PWD/src/VideoSurface.hpp \
    $$PWD/src/MediaLibrary.hpp \
    $$PWD/src/SubtitleParser.hpp \
    $$PWD/src/PlayerWorker.hpp
