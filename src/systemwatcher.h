#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>

// Notices when packages or package lists are changed by another program, for
// example in a terminal. It waits until the package manager has finished, as
// every installed package is a change.
class SystemWatcher : public QObject
{
    Q_OBJECT

public:
    explicit SystemWatcher(QObject *parent = nullptr);

    void setEnabled(bool enabled);
    // Reports a change now instead of waiting any longer
    void flush();
    // Forgets a change, because everything is loaded again anyway
    void clear() { m_timer.stop(); }

signals:
    void changed();

private:
    void watch();
    void check();

    const QString m_root;
    bool m_enabled = true;
    QFileSystemWatcher m_watcher;
    QTimer m_timer;  // active while there is a change to report
};
