#pragma once

#include "altpkg.h"

#include <QMainWindow>
#include <QPointer>

class CleaningPage;
class DetailsPane;
class OverlayPage;
class PackagePage;
class QLabel;
class QProcess;
class QPushButton;
class QToolButton;
class SettingsPage;
class SystemWatcher;
class QTabWidget;
class TerminalWindow;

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
    void focusCurrent();
    void setBusy(bool busy);
    void showCheckedCount();
    void detectDistribution();
    void confirmRemoval(const QString &name);
    PackagePage *createUpdatesPage();
    QToolButton *addUpdateAction(const QString &name, const QIcon &icon, const QString &text);
    void showChecking(bool checking);
    void showDetails();
    void showUpdatable();
    QWidget *createConfigBar();
    void checkConfig();
    void applySettings();

    QTabWidget *m_tabs;
    DetailsPane *m_details;
    QWidget *m_side;  // the details and above them the actions for updates
    QWidget *m_updateActions;
    OverlayPage *m_overlays;
    CleaningPage *m_cleaning;
    SettingsPage *m_settings;
    bool m_showHeld = true;
    TerminalWindow *m_terminal;
    QToolButton *m_check;
    QToolButton *m_sync;
    QPushButton *m_upgrade;
    QPushButton *m_upgradeChecked;
    PackagePage *m_installed;
    PackagePage *m_search;
    PackagePage *m_updates;
    SystemWatcher *m_watcher;
    Altpkg m_config;  // looks for configuration files that wait for a review
    QWidget *m_configBar;
    QLabel *m_configText;
    QPushButton *m_review;
    QPointer<QProcess> m_distribution;
    bool m_busy = false;
    bool m_checking = false;
};
