#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

// One package from the output of altpkg --json. Unknown values are empty.
struct Package {
    QString name;
    QStringList installed;
    QString available;
    QString repository;
    QString homepage;
    QString description;
};

// Returns nothing if the text is not an array of packages
std::optional<QList<Package>> parsePackages(const QByteArray &json);
