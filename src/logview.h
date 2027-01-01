#pragma once

#include <QWidget>

#include <functional>

class QCheckBox;
class EmptyState;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSplitter;
class QTreeWidget;

struct LogEntry {
    enum Severity { Normal, Warning, Error };

    QString id;
    QString date;
    QString title;
    QString state;
    Severity severity = Normal;
    std::function<QString()> text;  // called when it is shown
};

// A list of logs with the text of the selected one
class LogView : public QWidget
{
    Q_OBJECT

public:
    // With severities: one can hide everything without problems
    explicit LogView(bool severities, QWidget *parent = nullptr);

    // Keeps the selection, if it is still there
    void setEntries(const QList<LogEntry> &entries, const QString &nothing);
    void setStatus(const QString &text);
    void selectNewest();

private:
    void filter();
    void showSelected();

    QList<LogEntry> m_entries;
    QString m_nothing;
    QString m_shown;  // the id of the entry with the text
    QLineEdit *m_input;
    QCheckBox *m_problems;
    QTreeWidget *m_list;
    QPlainTextEdit *m_text;
    QLabel *m_status;
    EmptyState *m_empty;
    QSplitter *m_splitter;
    QPushButton *m_copy;
};
