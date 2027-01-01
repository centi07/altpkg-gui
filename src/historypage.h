#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QWidget>

class QLabel;
class QLineEdit;
class QTreeWidget;

// What emerge installed and removed, and how long it took. Its log is only for root and the
// group portage, so this may ask for the password.
class HistoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void reload();
    // Only this one, instead of a filter
    void setPackage(const QString &name);

private:
    void showHistory(const QJsonArray &history);
    void filter();

    Altpkg m_altpkg;
    RootCommand m_command;
    QString m_package;
    QString m_asked;  // the package that the running command is for
    QLineEdit *m_input;
    QTreeWidget *m_list;
    QLabel *m_status;
};
