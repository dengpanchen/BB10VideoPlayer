#include "SubtitleParser.hpp"

#include <QtAlgorithms>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegExp>
#include <QStringList>
#include <QTextStream>

static bool cueLessThan(const SubtitleCue &a, const SubtitleCue &b)
{
    return a.startMs < b.startMs;
}

QString SubtitleParser::findForVideo(const QString &videoPath)
{
    const QStringList files = findAllForVideo(videoPath);
    return files.isEmpty() ? QString() : files.first();
}

QStringList SubtitleParser::findAllForVideo(const QString &videoPath)
{
    const QFileInfo videoInfo(videoPath);
    const QString dir = videoInfo.absolutePath();
    const QString base = videoInfo.completeBaseName();

    QStringList result;
    QStringList names;

    names << (base + ".zh-CN.srt")
          << (base + ".zh.srt")
          << (base + ".chs.srt")
          << (base + ".sc.srt")
          << (base + ".srt")
          << (base + ".ass")
          << (base + ".ssa")
          << (base + ".vtt");

    foreach (const QString &name, names) {
        const QString path = dir + "/" + name;
        if (QFile::exists(path) && !result.contains(path)) {
            result << path;
        }
    }

    QStringList exts;
    exts << "srt" << "ass" << "ssa" << "vtt";
    const QStringList entries = QDir(dir).entryList(QDir::Files, QDir::Name);
    foreach (const QString &entry, entries) {
        const QFileInfo info(dir + "/" + entry);
        if (!info.completeBaseName().startsWith(base, Qt::CaseInsensitive)) {
            continue;
        }
        if (exts.contains(info.suffix().toLower()) && !result.contains(info.absoluteFilePath())) {
            result << info.absoluteFilePath();
        }
    }

    return result;
}

QList<SubtitleCue> SubtitleParser::parseFile(const QString &subtitlePath,
                                             const QString &codecName)
{
    QList<SubtitleCue> cues;
    if (subtitlePath.isEmpty()) {
        return cues;
    }

    QFile file(subtitlePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return cues;
    }

    QTextStream stream(&file);
    stream.setCodec(codecName.toAscii().constData());
    const QString content = stream.readAll();
    file.close();

    const QString suffix = QFileInfo(subtitlePath).suffix().toLower();
    if (suffix == "ass" || suffix == "ssa") {
        cues = parseAss(content);
    } else {
        cues = parseSrt(content);
    }

    qSort(cues.begin(), cues.end(), cueLessThan);

    return cues;
}

QString SubtitleParser::currentText(const QList<SubtitleCue> &cues, int positionMs, int delayMs)
{
    const int adjusted = positionMs - delayMs;
    for (int i = 0; i < cues.size(); ++i) {
        const SubtitleCue &cue = cues.at(i);
        if (adjusted >= cue.startMs && adjusted <= cue.endMs) {
            return cue.text;
        }
        if (cue.startMs > adjusted) {
            break;
        }
    }
    return QString();
}

int SubtitleParser::parseTimestamp(const QString &value)
{
    QString t = value.trimmed();
    t.replace(',', '.');

    const QStringList parts = t.split(':');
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
    } else {
        seconds = t.toDouble();
    }

    return hours * 3600000 + minutes * 60000 + (int) (seconds * 1000.0 + 0.5);
}

QString SubtitleParser::cleanText(QString text)
{
    text.replace(QRegExp("\\{[^}]*\\}"), "");
    text.replace(QRegExp("<[^>]*>"), "");
    text.replace("\\N", "\n");
    text.replace("\\n", "\n");
    text.replace("\\h", " ");
    return text.trimmed();
}

QList<SubtitleCue> SubtitleParser::parseSrt(const QString &content)
{
    QList<SubtitleCue> cues;
    const QStringList lines = content.split(QRegExp("\\r?\\n"));

    for (int i = 0; i < lines.size(); ++i) {
        const QString line = lines.at(i);
        if (!line.contains("-->")) {
            continue;
        }

        const QStringList times = line.split("-->");
        if (times.size() < 2) {
            continue;
        }

        const int start = parseTimestamp(times.at(0));
        const int end = parseTimestamp(times.at(1));
        QStringList textLines;
        ++i;

        while (i < lines.size() && !lines.at(i).trimmed().isEmpty()) {
            const QString candidate = lines.at(i).trimmed();
            if (candidate.contains("-->")) {
                --i;
                break;
            }
            textLines << candidate;
            ++i;
        }

        const QString text = cleanText(textLines.join("\n"));
        if (!text.isEmpty() && end > start) {
            cues.append(SubtitleCue(start, end, text));
        }
    }

    return cues;
}

QList<SubtitleCue> SubtitleParser::parseAss(const QString &content)
{
    QList<SubtitleCue> cues;
    const QStringList lines = content.split(QRegExp("\\r?\\n"));

    foreach (const QString &raw, lines) {
        if (!raw.startsWith("Dialogue:", Qt::CaseInsensitive)) {
            continue;
        }

        const QStringList fields = raw.split(',');
        if (fields.size() < 10) {
            continue;
        }

        const int start = parseTimestamp(fields.at(1));
        const int end = parseTimestamp(fields.at(2));
        const QString text = cleanText(QStringList(fields.mid(9)).join(","));
        if (!text.isEmpty() && end > start) {
            cues.append(SubtitleCue(start, end, text));
        }
    }

    return cues;
}
