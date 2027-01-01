#include "mainwindow.h"
#include "settings.h"

#include <QApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(u"altpkg-gui"_s);
    QApplication::setApplicationDisplayName(u"AltPkg"_s);
    QApplication::setApplicationVersion(QStringLiteral(VERSION));
    QApplication::setDesktopFileName(u"altpkg-gui"_s);
    QApplication::setWindowIcon(QIcon::fromTheme(u"system-software-install"_s));

    Settings::instance().load();
    const QString language = Settings::value(u"gui.language"_s, u"auto"_s);
    const QLocale locale = language == "auto"_L1 ? QLocale() : QLocale(language);
    QTranslator qt, own;
    if (qt.load(locale, u"qtbase"_s, u"_"_s, QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        QApplication::installTranslator(&qt);
    }
    if (own.load(locale, u"altpkg-gui"_s, u"_"_s, u":/i18n"_s)) QApplication::installTranslator(&own);

    MainWindow window;
    window.show();
    return QApplication::exec();
}
