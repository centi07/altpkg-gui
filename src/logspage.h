#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QWidget>

class LogView;
class QTabWidget;

// What the last commands printed, the messages of ebuilds, and the logs of failed builds
class LogsPage : public QWidget
{
    Q_OBJECT

public:
    explicit LogsPage(QWidget *parent = nullptr);

    // Only the commands are not from Portage
    void showPortage(bool visible);
    void reload();
    // The newest command, at the line with the error
    void showLastCommand();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void showCommands();
    void showMessages(const QJsonArray &packages);
    void buildsFinished(bool success, const QString &reason);

    Altpkg m_altpkg;
    RootCommand m_command;
    bool m_asRoot = false;  // whether that is how it runs now
    QTabWidget *m_tabs;
    LogView *m_commands;
    LogView *m_messages;
    LogView *m_builds;
};
