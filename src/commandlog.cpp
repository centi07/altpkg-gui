#include "commandlog.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

static constexpr int KeptFiles = 50;
static constexpr auto TimeFormat = "yyyyMMdd-HHmmss-zzz"_L1;

static QString directory()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/commands"_L1;
}

void CommandLog::save(const QString &command, int code, const QString &output)
{
    const QDir dir(directory());
    if (!dir.mkpath(u"."_s)) return;
    const QString name = QDateTime::currentDateTime().toString(TimeFormat) + u'_' + QString::number(code) + ".log"_L1;
    QSaveFile file(dir.filePath(name));
    if (!file.open(QIODevice::WriteOnly)) return;
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    file.write((command + u'\n' + plainText(output)).toUtf8());
    file.commit();
    const QStringList files = dir.entryList({u"*_*.log"_s}, QDir::Files, QDir::Name);
    for (qsizetype i = 0; i < files.size() - KeptFiles; i++) QFile::remove(dir.filePath(files.at(i)));
}

QList<CommandLog::Entry> CommandLog::entries()
{
    QList<Entry> entries;
    const QDir dir(directory());
    const QStringList files = dir.entryList({u"*_*.log"_s}, QDir::Files, QDir::Name | QDir::Reversed);
    for (const QString &name : files) {
        bool known = false;
        const int code = name.section(u'_', 1).chopped(4).toInt(&known);
        const QDateTime time = QDateTime::fromString(name.section(u'_', 0, 0), TimeFormat);
        QFile file(dir.filePath(name));
        if (!known || !time.isValid() || !file.open(QIODevice::ReadOnly)) continue;
        entries.append({file.fileName(), time, code, QString::fromUtf8(file.readLine()).trimmed()});
    }
    return entries;
}

QString CommandLog::read(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return file.errorString();
    file.readLine();  // the command
    return QString::fromUtf8(file.readAll());
}

QString CommandLog::plainText(const QString &output)
{
    static const QRegularExpression escapes(
        u"\\x1b(?:\\[[0-?]*[ -/]*[@-~]|\\][^\\x07\\x1b]*(?:\\x07|\\x1b\\\\)|[()*+].|[^\\[\\]()*+])"_s);
    QString text = output;
    text.remove(escapes);
    QString plain;
    plain.reserve(text.size());
    qsizetype start = 0;  // of the line
    for (qsizetype i = 0; i < text.size(); i++) {
        const QChar c = text.at(i);
        if (c == u'\n') {
            plain += c;
            start = plain.size();
        } else if (c == u'\r') {
            if (i + 1 < text.size() && text.at(i + 1) != u'\n' && text.at(i + 1) != u'\r') plain.truncate(start);
        } else if (c == u'\b') {
            if (plain.size() > start) plain.chop(1);
        } else if (c == u'\t' || c >= u' ') {
            plain += c;
        }
    }
    return plain;
}

int CommandLog::errorLine(const QString &text)
{
    static const QRegularExpression cause(
        u"(?:^|[\\s:])(?:fatal )?error(?:\\[E\\d+\\])?:|undefined reference to|^FAILED: |\\*\\*\\* .*Error \\d+|^CMake Error|^Traceback "_s,
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression report(u"ERROR: \\S+ failed \\("_s);
    // The compiler says it shortly before the ebuild fails. Much earlier it may be harmless.
    constexpr int distance = 400;
    const QList<QStringView> lines = QStringView(text).split(u'\n');
    int end = -1;
    for (int i = 0; i < lines.size() && end < 0; i++) {
        if (report.matchView(lines.at(i)).hasMatch()) end = i;
    }
    const int last = end < 0 ? int(lines.size()) : end;
    for (int i = qMax(0, last - distance); i < last; i++) {
        if (cause.matchView(lines.at(i)).hasMatch()) return i;
    }
    return end;
}
