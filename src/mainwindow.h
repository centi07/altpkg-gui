#pragma once

#include <QMainWindow>

class DetailsPane;
class PackagePage;
class QTabWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    PackagePage *currentPage() const;
    void showDetails();

    QTabWidget *m_tabs;
    DetailsPane *m_details;
};
