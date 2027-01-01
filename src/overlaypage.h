#pragma once

#include "altpkg.h"

#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QToolButton;
class QTreeWidget;

// Gentoo overlays: lists them and requests altpkg commands that change them
class OverlayPage : public QWidget
{
    Q_OBJECT

public:
    explicit OverlayPage(QWidget *parent = nullptr);

    void reload();
    void focusInput();
    void setBusy(bool busy);

signals:
    void commandRequested(const QStringList &arguments);

private:
    void showOverlays(const QJsonArray &overlays);
    void filter();
    void updateButtons();
    void showPackages();
    void disableOrRemove(bool remove);
    void showAddDialog();

    Altpkg m_altpkg;
    QLineEdit *m_input;
    QCheckBox *m_onlyEnabled;
    QTreeWidget *m_list;
    QLabel *m_status;
    QLabel *m_packagesTitle;
    QListWidget *m_packages;
    QToolButton *m_enable;
    QToolButton *m_disable;
    QToolButton *m_remove;
    QToolButton *m_sync;
    QToolButton *m_add;
    bool m_busy = false;
};
