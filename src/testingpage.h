#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QWidget>

class QLabel;
class QPushButton;
class QTreeWidget;

// The entries of package.accept_keywords (testing branch of Gentoo) or package.use (USE
// flags), by category, to remove those that are no longer needed. The flags can be changed too.
class TestingPage : public QWidget
{
    Q_OBJECT

public:
    enum Kind { Testing, UseFlags };
    explicit TestingPage(Kind kind, QWidget *parent = nullptr);

    void reload();
    void setBusy(bool busy);

signals:
    // Without polkit the terminal has to ask for the password
    void commandRequested(const QStringList &arguments);
    void editRequested(const QString &name, bool installed);

private:
    void showEntries(const QJsonArray &entries);
    void updateButtons();
    void selectUninstalled();
    void confirmRemoval();
    void edit();
    QString editableName() const;
    void remove(const QStringList &names);
    QStringList selectedNames(bool onlyInUse = false) const;

    QString command() const { return m_kind == Testing ? QStringLiteral("testing") : QStringLiteral("use"); }

    const Kind m_kind;
    Altpkg m_altpkg;
    RootCommand m_command;
    QJsonArray m_entries;
    QTreeWidget *m_list;
    QLabel *m_status;
    QPushButton *m_select;
    QPushButton *m_edit;  // only for USE flags
    QPushButton *m_remove;
    bool m_busy = false;
    bool m_failed = false;  // and the status tells why
};
