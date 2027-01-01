#pragma once

#include <QJsonArray>
#include <QList>
#include <QString>
#include <QStringList>

// One package from the output of altpkg --json. Unknown values are empty.
struct Package {
    QString name;
    QStringList installed;
    QString installedFrom;  // "binary", "source", "pacman" or "aur"
    QString available;
    QString availableFrom;
    QString repository;
    QString homepage;
    QString description;
    bool held = false;   // there is a newer version, but it cannot be installed now
    QStringList heldBy;  // packages that need the old one, if known
};

QList<Package> parsePackages(const QJsonArray &array);

// Text for installedFrom and availableFrom
QString originName(const QString &origin);
