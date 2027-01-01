#pragma once

#include <QObject>
#include <QStringList>
#include <QSystemTrayIcon>

class QAction;
class QMenu;

// The icon in the system tray, which tells about new updates
class TrayIcon : public QObject
{
    Q_OBJECT

public:
    explicit TrayIcon(QObject *parent = nullptr);
    ~TrayIcon() override;

    // Whether the desktop shows such icons now
    static bool isAvailable();
    // Each of them is a name with its version. Tells about them if some are new and quiet is
    // not set.
    void setUpdates(const QStringList &updates, bool quiet);
    void setBusy(bool busy);

signals:
    void openRequested();
    void updatesRequested();
    void checkRequested();
    void syncRequested();
    void quitRequested();
    void notified(const QString &text);

private:
    QMenu *m_menu;
    QSystemTrayIcon m_icon;
    QAction *m_check;
    QAction *m_sync;
    QStringList m_known;
};
