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

private:
    void showHistory(const QJsonArray &history);
    void filter();

    Altpkg m_altpkg;
    RootCommand m_command;
    QLineEdit *m_input;
    QTreeWidget *m_list;
    QLabel *m_status;
};
