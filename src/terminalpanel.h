#pragma once

#include <QTemporaryDir>
#include <QWidget>

class QLabel;
class QTermWidget;
class QToolButton;
class QVBoxLayout;

// Runs one altpkg command at a time in a real terminal, where the package
// manager and sudo can ask their questions. Hidden until the first command.
class TerminalPanel : public QWidget
{
    Q_OBJECT

public:
    explicit TerminalPanel(QWidget *parent = nullptr);
    ~TerminalPanel() override;

    void run(const QStringList &arguments);
    bool isRunning() const { return m_running; }

signals:
    void started();
    void finished(bool success);

private:
    void commandFinished();

    QTemporaryDir m_directory;
    QVBoxLayout *m_layout;
    QLabel *m_status;
    QToolButton *m_close;
    QTermWidget *m_terminal = nullptr;
    QString m_command;
    bool m_running = false;
};
