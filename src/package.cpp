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
        package.testing = object["testing"_L1].toString();
        package.category = object["category"_L1].toString();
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

QList<PackageCategory> packageCategories()
{
    return {
        {u"internet"_s, QCoreApplication::translate("Package", "Internet"), u"applications-internet"_s},
        {u"multimedia"_s, QCoreApplication::translate("Package", "Sound and video"), u"applications-multimedia"_s},
        {u"graphics"_s, QCoreApplication::translate("Package", "Graphics"), u"applications-graphics"_s},
        {u"office"_s, QCoreApplication::translate("Package", "Office and text"), u"applications-office"_s},
        {u"games"_s, QCoreApplication::translate("Package", "Games"), u"applications-games"_s},
        {u"development"_s, QCoreApplication::translate("Package", "Programming and editors"), u"applications-development"_s},
        {u"science"_s, QCoreApplication::translate("Package", "Science and education"), u"applications-science"_s},
        {u"desktop"_s, QCoreApplication::translate("Package", "Desktop and appearance"), u"preferences-desktop"_s},
        {u"system"_s, QCoreApplication::translate("Package", "System and tools"), u"applications-system"_s},
        {u"network"_s, QCoreApplication::translate("Package", "Network and servers"), u"network-server"_s},
        {u"libraries"_s, QCoreApplication::translate("Package", "Libraries and modules"), u"package-x-generic"_s},
        {u"other"_s, QCoreApplication::translate("Package", "Other"), u"applications-other"_s},
    };
}
