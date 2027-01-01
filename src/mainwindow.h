#pragma once

#include "altpkg.h"

#include <QMainWindow>
#include <QPointer>

class CleaningPage;
class DetailsPane;
class NewsPage;
class OverlayPage;
class PackagePage;
class QAction;
class QLabel;
class QProcess;
class QPushButton;
class QStackedWidget;
class QTabBar;
class QToolButton;
class SettingsPage;
class SystemWatcher;
class TerminalWindow;
class TestingInstaller;
class TestingPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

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
    void showInstallBar();
    void detectDistribution();
    void confirmRemoval(const QString &name);
    int addPage(QWidget *page, const QString &name, const QString &title);
    void showPage(QWidget *page);
    PackagePage *createUpdatesPage();
    QWidget *createInstallBar();
    QToolButton *createMenu();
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
    Reminder createReminder(const QString &name, const QString &buttonName, const QString &buttonText);
    QWidget *createConfigBar();
    QWidget *createNewsBar();
    void checkConfig();
    void checkNews();
    void openNews();
    void applySettings();

    QTabBar *m_tabs;  // in the same order as the pages
    QStackedWidget *m_pages;
    DetailsPane *m_details;
    CleaningPage *m_cleaning;
    TestingPage *m_accepted;  // only on Gentoo
    TestingPage *m_useFlags;  // only on Gentoo
    OverlayPage *m_overlays;   // a window of its own
    SettingsPage *m_settings;  // a window of its own
    NewsPage *m_news;          // a window of its own
    bool m_showHeld = true;
    TerminalWindow *m_terminal;
    TestingInstaller *m_testing;
    QAction *m_check;
    QAction *m_sync;
    QAction *m_openOverlays;
    QAction *m_openNews;
    QPushButton *m_upgrade;
    QPushButton *m_upgradeChecked;
    QWidget *m_installBar;  // what is checked on the search page
    QLabel *m_installNames;
    QPushButton *m_installChecked;
    QPushButton *m_uncheck;
    PackagePage *m_installed;
    PackagePage *m_search;
    PackagePage *m_updates;
    SystemWatcher *m_watcher;
    Altpkg m_config;  // looks for configuration files that wait for a review
    Reminder m_configReminder;
    Reminder m_newsReminder;
    QPointer<QProcess> m_distribution;
    bool m_gentoo = false;
    bool m_busy = false;
    bool m_checking = false;
};
