#pragma once

#include <QDateTime>
#include <QList>

// The output of the last commands from the terminal window, in files of the user
namespace CommandLog {

enum : int { Interrupted = -1 };

struct Entry {
    QString path;
    QDateTime time;
    int code;  // or Interrupted
    QString command;
};

void save(const QString &command, int code, const QString &output);
QList<Entry> entries();  // the newest first
QString read(const QString &path);

// Without colors, movements of the cursor and what a line had before it was overwritten
QString plainText(const QString &output);
// The line that most likely tells why a build or command failed, or -1
int errorLine(const QString &text);

}
