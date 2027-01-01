#pragma once

#include <QMainWindow>

class CleaningPage;
class DetailsPane;
class OverlayPage;
class PackagePage;
class QPushButton;
class QTabWidget;
class TerminalWindow;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    // nullptr for the pages without packages
    PackagePage *currentPackages() const;
    void reloadCurrent();
    void focusCurrent();
    void setBusy(bool busy);
    void showCheckedCount();
    void detectDistribution();
    void confirmRemoval(const QString &name);
    PackagePage *createUpdatesPage();
    void showDetails();

    QTabWidget *m_tabs;
    DetailsPane *m_details;
    OverlayPage *m_overlays;
    CleaningPage *m_cleaning;
    TerminalWindow *m_terminal;
    QPushButton *m_check;
    QPushButton *m_upgrade;
    QPushButton *m_upgradeChecked;
    PackagePage *m_updates;
    bool m_busy = false;
};
