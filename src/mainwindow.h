#pragma once

#include <QMainWindow>

class DetailsPane;
class PackagePage;
class QPushButton;
class QTabWidget;
class TerminalPanel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    PackagePage *currentPage() const;
    void confirmRemoval(const QString &name);
    PackagePage *createUpdatesPage();
    void showDetails();

    QTabWidget *m_tabs;
    DetailsPane *m_details;
    TerminalPanel *m_terminal;
    QPushButton *m_check;
    QPushButton *m_upgrade;
};
