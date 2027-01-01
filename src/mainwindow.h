#pragma once

#include "altpkg.h"
#include "instance.h"

#include <QMainWindow>
#include <QPointer>
#include <QTimer>

class CleaningPage;
class DetailsPane;
class HistoryPage;
class LogsPage;
class NewsPage;
class PackageWindow;
class OverlayPage;
class PackagePage;
class QAction;
class QLabel;
class QProcess;
class QPushButton;
class QStackedWidget;
class SideBar;
class SideButton;
class QueueBar;
class SecurityPage;
class SettingsPage;
class SystemWatcher;
class TerminalWindow;
class TestingInstaller;
class TestingPage;
class TrayIcon;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Also if it is only an icon in the tray now
    void present();

protected:
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    // nullptr for the pages without packages
    PackagePage *currentPackages() const;
    void reloadCurrent();
    void reloadAll();
    void reloadEntries();
    void focusCurrent();
    void setBusy(bool busy);
    void showCheckedCount();
    void showQueue();
    void detectDistribution();
    void confirmRemoval(const QString &name);
    int addPage(QWidget *page, const QString &name, const QString &title, const QString &icon);
    void showPage(QWidget *page);
    PackagePage *createUpdatesPage();
    QueueBar *createQueue();
    SideButton *createMenu();
    void setUpWindow(QWidget *window, const QString &name, const QString &title, QSize size);
    void openWindow(QWidget *window);
    void showChecking(bool checking);
    void showDetails();
    void showUpdatable();
    struct Reminder {
        QWidget *bar;
        QLabel *text;
        QPushButton *button;
    };
    Reminder createReminder(const QString &name, const QString &icon, const QColor &color, const QString &buttonName,
                            const QString &buttonText);
    QWidget *createConfigBar();
    QWidget *createNewsBar();
    void checkConfig();
    QWidget *createSecurityBar();
    void checkNews();
    void checkSecurity();
    void openNews();
    void applySettings();
    void applyTraySettings();
    void showTrayUpdates();
    bool confirmInterrupt();
    void quit();

    SideBar *m_tabs;  // in the same order as the pages
    QStackedWidget *m_pages;
    DetailsPane *m_details;
    CleaningPage *m_cleaning;
    TestingPage *m_accepted;  // only on Gentoo
    TestingPage *m_useFlags;  // only on Gentoo
    OverlayPage *m_overlays;   // a window of its own
    SettingsPage *m_settings;  // a window of its own
    NewsPage *m_news;          // a window of its own
    SecurityPage *m_security;  // a window of its own
    HistoryPage *m_history;    // a window of its own
    LogsPage *m_logs;          // a window of its own
    PackageWindow *m_more;     // a window of its own
    bool m_showHeld = true;
    TerminalWindow *m_terminal;
    TestingInstaller *m_testing;
    QAction *m_check;
    QAction *m_sync;
    QAction *m_openOverlays;
    QAction *m_openNews;
    QAction *m_openSecurity;
    QAction *m_openHistory;
    QPushButton *m_upgrade;
    QPushButton *m_upgradeChecked;
    QueueBar *m_queue;  // what is checked on the pages of installed packages and of the search
    PackagePage *m_installed;
    PackagePage *m_search;
    PackagePage *m_updates;
    SystemWatcher *m_watcher;
    Altpkg m_config;  // looks for configuration files that wait for a review
    Reminder m_configReminder;
    Reminder m_newsReminder;
    Reminder m_securityReminder;
    QPointer<QProcess> m_distribution;
    TrayIcon *m_tray = nullptr;  // only if the settings say so
    Instance m_instance;
    QTimer m_recheck;  // looks for updates while there is an icon in the tray
    bool m_gentoo = false;
    bool m_busy = false;
    bool m_checking = false;
};
