#pragma once

#include "altpkg.h"
#include "package.h"

#include <QPushButton>
#include <QWidget>

class QFormLayout;
class QLabel;
class QMenu;

// Shows everything known about one package
class DetailsPane : public QWidget
{
    Q_OBJECT

public:
    explicit DetailsPane(QWidget *parent = nullptr);

    void setPackage(const Package *package);
    // No new operations while one is running
    void setBusy(bool busy);
    // While altpkg looks for what an installation needs
    void setChecking(bool checking);
    // Whether the package is in the list of updates
    void setUpdatable(bool updatable);
    // Not on every distribution
    void showMore(bool possible) { m_more->setVisible(possible); }
    // What the buttons do, and to copy the name
    void addActions(QMenu *menu);

signals:
    void installRequested(const QString &name);
    void testingRequested(const QString &name);
    void updateRequested(const QString &name);
    void removeRequested(const QString &name);
    void moreRequested(const QString &name, bool installed);

private:
    void show(const Package &package);
    void updateButtons();
    QLabel *addField(QFormLayout *form, const QString &label, const QString &name);

    Altpkg m_altpkg;
    Package m_package;
    QWidget *m_content;
    QLabel *m_hint;
    QLabel *m_icon;
    QLabel *m_category;
    QLabel *m_name;
    QLabel *m_description;
    QLabel *m_installed;
    QLabel *m_available;
    QLabel *m_repository;
    QLabel *m_homepage;
    QLabel *m_heldBy;
    QFormLayout *m_form;
    QPushButton *m_install;
    QPushButton *m_update;
    QPushButton *m_remove;
    QPushButton *m_more;
    bool m_checking = false;
    bool m_busy = false;
    bool m_updatable = false;
};
