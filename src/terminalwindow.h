#pragma once

#include <QTemporaryDir>
#include <QWidget>

class QLabel;
class QTermWidget;
class QPushButton;
class QVBoxLayout;

// Runs one altpkg command at a time in a real terminal, where the package
// manager and sudo can ask their questions. Opens with the first command.
class TerminalWindow : public QWidget
{
    Q_OBJECT

public:
    explicit TerminalWindow(QWidget *parent = nullptr);
    ~TerminalWindow() override;

    void run(const QStringList &arguments) { runAll({arguments}); }
    // One after the other, until one fails
    void runAll(const QList<QStringList> &commands);
    bool isRunning() const { return m_running; }

signals:
    void started();
    void finished(bool success);
    // Somebody wants to see why the last command has failed
    void errorRequested();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void commandFinished();
    // Shows which package emerge installs or removes now
    void readOutput(const QString &text);

    QTemporaryDir m_directory;
    QVBoxLayout *m_layout;
    QLabel *m_status;
    QPushButton *m_showError;
    QPushButton *m_close;
    QTermWidget *m_terminal = nullptr;
    QString m_command;  // without the options that only altpkg-gui needs
    QString m_line;     // the last one of the output, until it ends
    QString m_output;   // the last part of everything
    bool m_running = false;
};
