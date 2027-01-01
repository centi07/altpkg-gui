#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QObject>

class QWidget;

// Installs packages on Gentoo that may need versions of the testing branch or other USE
// flags: asks altpkg what has to be changed for it, shows that, changes it, and then
// requests the installation. Does the same for the whole queue.
class TestingInstaller : public QObject
{
    Q_OBJECT

public:
    explicit TestingInstaller(QWidget *window);

    // testing: one has no stable version. For the others emerge explains any problem itself.
    void start(const QStringList &packages, bool testing);
    // The same for an installed package after its USE flags were changed
    void startRebuild(const QString &package);
    // The same for the queue. Also shows all dependencies and asks, and then removes the
    // other packages. Either list may be empty.
    void startQueue(const QStringList &packages, bool testing, const QStringList &removals);

signals:
    // From the start until it is cancelled, fails or requests the installation
    void busyChanged(bool busy);
    // One after the other, until one fails
    void commandsRequested(const QList<QStringList> &commands);

private:
    void confirm(const QJsonArray &needed);
    void fail(const QString &text, const QString &reason);
    void install();
    void showPlan(const QJsonArray &installs);
    void runQueue(bool confirmed);

    QWidget *m_window;
    Altpkg m_altpkg;
    Altpkg m_plan;  // asks what would be installed
    RootCommand m_command;
    QString names() const { return m_packages.join(QStringLiteral(", ")); }
    QString title(bool needsTesting) const;

    QStringList m_packages;
    QStringList m_removals;
    bool m_isTesting = false;
    bool m_isQueue = false;
    bool m_isRebuild = false;
};
