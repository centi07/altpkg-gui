#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QWidget>

class QLabel;
class QPushButton;
class QTreeWidget;

// What package.accept_keywords accepts from the testing branch of Gentoo, by category,
// to remove entries that are no longer needed
class TestingPage : public QWidget
{
    Q_OBJECT

public:
    explicit TestingPage(QWidget *parent = nullptr);

    void reload();
    void setBusy(bool busy);

signals:
    // Without polkit the terminal has to ask for the password
    void commandRequested(const QStringList &arguments);

private:
    void showEntries(const QJsonArray &entries);
    void updateButtons();
    void selectUninstalled();
    void confirmRemoval();
    void remove(const QStringList &names);
    QStringList selectedNames(bool onlyInUse = false) const;

    Altpkg m_altpkg;
    RootCommand m_command;
    QJsonArray m_entries;
    QTreeWidget *m_list;
    QLabel *m_status;
    QPushButton *m_select;
    QPushButton *m_remove;
    bool m_busy = false;
    bool m_failed = false;  // and the status tells why
};
