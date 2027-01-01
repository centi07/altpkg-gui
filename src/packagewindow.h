#pragma once

#include "altpkg.h"

#include <QSortFilterProxyModel>
#include <QStringListModel>
#include <QWidget>

class FlagsPage;
class HistoryPage;
class QLabel;
class QLineEdit;
class QTabWidget;
class QTreeWidget;

// More about one package: its USE flags and files, what needs it, and its history. Each tab loads when it
// is opened.
class PackageWindow : public QWidget
{
    Q_OBJECT

public:
    explicit PackageWindow(QWidget *parent = nullptr);

    void setPackage(const QString &name, bool installed);
    void showFlags(const QString &name, bool installed);
    void reload();
    // Packages have changed. The history stays, because it may need the password.
    void refresh();
    void setBusy(bool busy);

signals:
    void commandsRequested(const QList<QStringList> &commands);
    void installRequested(const QString &name);
    void flagsSaved();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void load();
    void showFiles(const QJsonArray &versions);
    void showFileCount();

    QString m_package;
    Altpkg m_contents;
    Altpkg m_dependents;
    QStringListModel m_paths;
    QSortFilterProxyModel m_filter;
    QString m_size;
    bool m_loaded[4] = {};  // the tabs
    QTabWidget *m_tabs;
    FlagsPage *m_flags;
    QLineEdit *m_input;
    QLabel *m_fileStatus;
    QTreeWidget *m_needed;
    QLabel *m_neededStatus;
    HistoryPage *m_history;
};
