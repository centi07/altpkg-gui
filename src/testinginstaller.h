#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QObject>

class QWidget;

// Installs a package on Gentoo that may need versions of the testing branch or other USE
// flags: asks altpkg what has to be changed for it, shows that, changes it, and then
// requests the installation.
class TestingInstaller : public QObject
{
    Q_OBJECT

public:
    explicit TestingInstaller(QWidget *window);

    // testing: it has no stable version. For the others emerge explains any problem itself.
    void start(const QString &package, bool testing);

signals:
    // From the start until it is cancelled, fails or requests the installation
    void busyChanged(bool busy);
    void commandRequested(const QStringList &arguments);

private:
    void confirm(const QJsonArray &needed);
    void fail(const QString &text, const QString &reason);
    void install();

    QWidget *m_window;
    Altpkg m_altpkg;
    RootCommand m_command;
    QString m_package;
    bool m_isTesting = false;
};
