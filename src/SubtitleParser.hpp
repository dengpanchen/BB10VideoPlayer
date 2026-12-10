#ifndef BB10VIDEOPLAYER_SUBTITLEPARSER_HPP
#define BB10VIDEOPLAYER_SUBTITLEPARSER_HPP

#include <QList>
#include <QString>

struct SubtitleCue
{
    int startMs;
    int endMs;
    QString text;

    SubtitleCue() : startMs(0), endMs(0) {}
    SubtitleCue(int s, int e, const QString &t) : startMs(s), endMs(e), text(t) {}
};

class SubtitleParser
{
public:
    static QString findForVideo(const QString &videoPath);
    static QList<SubtitleCue> parseFile(const QString &subtitlePath);
    static QString currentText(const QList<SubtitleCue> &cues, int positionMs, int delayMs);

private:
    static int parseTimestamp(const QString &value);
    static QList<SubtitleCue> parseSrt(const QString &content);
    static QList<SubtitleCue> parseAss(const QString &content);
    static QString cleanText(QString text);
};

#endif
