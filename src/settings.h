#pragma once

#include <QJsonArray>
#include <QObject>

// The settings in /etc/altpkg. altpkg reads and writes the files, so that there is
// only one place that knows them; names of settings of this program start with "gui.".
class Settings : public QObject
{
    Q_OBJECT

public:
    static Settings &instance();

    // Runs altpkg and waits for it, which takes a few milliseconds
    void load();
    // Empty if altpkg does not know any settings
    const QJsonArray &entries() const { return m_entries; }
    // Warnings about wrong lines in the files
    QString problems() const { return m_problems; }

    static QString value(const QString &name, const QString &fallback = {});
    static bool isOn(const QString &name, bool fallback);

signals:
    void changed();

private:
    QJsonArray m_entries;
    QString m_problems;
};
