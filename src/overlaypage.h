#pragma once

#include "altpkg.h"

#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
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
    void disableOrRemove(const QString &action);
    void confirmRemoval();
    void showAddDialog();

    Altpkg m_altpkg;
    QLineEdit *m_input;
    QCheckBox *m_onlyEnabled;
    QTreeWidget *m_list;
    QLabel *m_status;
    QPushButton *m_enable;
    QPushButton *m_disable;
    QPushButton *m_remove;
    QPushButton *m_sync;
    QPushButton *m_add;
    bool m_busy = false;
};
