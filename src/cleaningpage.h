#pragma once

#include <QWidget>

class QCheckBox;
class QPushButton;

// Requests the altpkg commands that free disk space
class CleaningPage : public QWidget
{
    Q_OBJECT

public:
    explicit CleaningPage(QWidget *parent = nullptr);

    void setBusy(bool busy);
    // Only Gentoo can clean old kernels
    void showKernels(bool visible);
    void applySettings();

signals:
    void commandRequested(const QStringList &arguments);

private:
    QCheckBox *m_kernels;
    QPushButton *m_clean;
    QPushButton *m_purge;
};
