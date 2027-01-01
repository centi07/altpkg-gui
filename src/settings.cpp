#include "settings.h"

#include "altpkg.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

using namespace Qt::StringLiterals;

Settings &Settings::instance()
{
    static Settings settings;
    return settings;
}

void Settings::load()
{
    QProcess process;
    process.setStandardInputFile(QProcess::nullDevice());
    process.start(Altpkg::program(), {u"settings"_s, u"--json"_s});
    const bool finished = process.waitForFinished(5000);
    const QJsonArray entries =
        finished ? QJsonDocument::fromJson(process.readAllStandardOutput()).array() : QJsonArray();
    m_problems = entries.isEmpty() ? QString() : QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
    if (entries == m_entries) return;
    m_entries = entries;
    emit changed();
}

QString Settings::value(const QString &name, const QString &fallback)
{
    for (const QJsonValue &entry : instance().m_entries) {
        if (entry["name"_L1].toString() == name) return entry["value"_L1].toString(fallback);
    }
    return fallback;
}

bool Settings::isOn(const QString &name, bool fallback)
{
    return value(name, fallback ? u"yes"_s : u"no"_s) == "yes"_L1;
}
