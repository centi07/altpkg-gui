#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QObject>

class QWidget;

// Installs a package that is only in the testing branch of Gentoo: asks altpkg what has
// to be accepted for it, shows that, adds it, and then requests the installation.
class TestingInstaller : public QObject
{
    Q_OBJECT

public:
    explicit TestingInstaller(QWidget *window);

    void start(const QString &package);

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
};
