#pragma once

#include <QObject>
#include <QStringList>

class QProcess;

// Runs altpkg as root without a terminal. Polkit asks for the password in the dialog
// of the desktop.
class RootCommand : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    ~RootCommand() override;

    // Without polkit the terminal has to ask for the password
    static bool isAvailable();
    bool isRunning() const { return m_process; }
    // direct: no root needed
    void run(const QStringList &arguments, bool direct = false);
    // Of the last command
    const QByteArray &output() const { return m_output; }
    const QString &errors() const { return m_errors; }

signals:
    // The reason is empty after a success
    void finished(bool success, const QString &reason);

private:
    void end(int code, const QString &errors);

    QProcess *m_process = nullptr;
    QByteArray m_output;
    QString m_errors;
};
