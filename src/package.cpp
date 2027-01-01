#include "package.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

std::optional<QList<Package>> parsePackages(const QByteArray &json)
{
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (!document.isArray()) return std::nullopt;

    QList<Package> packages;
    const QJsonArray array = document.array();
    packages.reserve(array.size());
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        Package package;
        package.name = object["name"_L1].toString();
        if (package.name.isEmpty()) return std::nullopt;
        for (const QJsonValue &version : object["installed"_L1].toArray()) {
            package.installed.append(version.toString());
        }
        package.available = object["available"_L1].toString();
        package.repository = object["repository"_L1].toString();
        package.homepage = object["homepage"_L1].toString();
        package.description = object["description"_L1].toString();
        packages.append(package);
    }
    return packages;
}
