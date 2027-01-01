#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QWidget>

class QLabel;
class QPushButton;
class QTextBrowser;
class QTreeWidget;

// The news of Gentoo that matter on this system, to read them and mark them as read
class NewsPage : public QWidget
{
    Q_OBJECT

public:
    explicit NewsPage(QWidget *parent = nullptr);

    void reload();
    void setBusy(bool busy);

signals:
    void loaded(int unread);
    // Without polkit the terminal has to ask for the password
    void commandRequested(const QStringList &arguments);

private:
    void showNews(const QJsonArray &news);
    void showSelected();
    void updateButtons();
    void mark(const QStringList &names);
    int unreadCount() const;

    Altpkg m_altpkg;
    RootCommand m_command;
    QJsonArray m_news;
    QTreeWidget *m_list;
    QTextBrowser *m_text;
    QLabel *m_status;
    QPushButton *m_mark;
    QPushButton *m_markAll;
    bool m_busy = false;
    bool m_failed = false;  // and the status tells why
};
