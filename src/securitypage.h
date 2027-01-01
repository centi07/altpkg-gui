#pragma once

#include "altpkg.h"

#include <QWidget>

class EmptyState;
class QLabel;
class QPushButton;
class QSplitter;
class QTextBrowser;
class QTreeWidget;

// The security advisories of Gentoo for installed packages, to install the versions that fix them
class SecurityPage : public QWidget
{
    Q_OBJECT

public:
    explicit SecurityPage(QWidget *parent = nullptr);

    void reload();
    void cancel();
    void setBusy(bool busy);

signals:
    void loaded(int packages);  // how many are affected
    void commandRequested(const QStringList &arguments);

private:
    void showAdvisories(const QJsonArray &advisories);
    void showSelected();
    void setStatus(const QString &text);
    QStringList fixes() const;

    Altpkg m_altpkg;
    QJsonArray m_advisories;
    QTreeWidget *m_list;
    QTextBrowser *m_text;
    QLabel *m_status;
    EmptyState *m_empty;
    QSplitter *m_splitter;
    QPushButton *m_update;
    bool m_busy = false;
};
