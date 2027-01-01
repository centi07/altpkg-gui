#include "package.h"

#include <QCoreApplication>
#include <QJsonObject>

using namespace Qt::StringLiterals;

QList<Package> parsePackages(const QJsonArray &array)
{
    QList<Package> packages;
    packages.reserve(array.size());
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        Package package;
        package.name = object["name"_L1].toString();
        if (package.name.isEmpty()) continue;
        for (const QJsonValue &version : object["installed"_L1].toArray()) {
            package.installed.append(version.toString());
        }
        package.installedFrom = object["installed_from"_L1].toString();
        package.availableFrom = object["available_from"_L1].toString();
        package.available = object["available"_L1].toString();
        package.repository = object["repository"_L1].toString();
        package.homepage = object["homepage"_L1].toString();
        package.description = object["description"_L1].toString();
        package.held = object["held"_L1].toBool();
        for (const QJsonValue &name : object["held_by"_L1].toArray()) package.heldBy.append(name.toString());
        packages.append(package);
    }
    return packages;
}

QString originName(const QString &origin)
{
    if (origin == "binary"_L1) return QCoreApplication::translate("Package", "Binary");
    if (origin == "source"_L1) return QCoreApplication::translate("Package", "Source");
    if (origin == "aur"_L1) return u"AUR"_s;
    return origin;
}
