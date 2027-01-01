#pragma once

#include <QStringList>
#include "panel.h"

class QLabel;
class QListWidget;
class QPushButton;
class QToolButton;

// The line at the bottom of the window with the packages that wait to be installed or
// removed, and the buttons that do it or forget them
class QueueBar : public Panel
{
    Q_OBJECT

public:
    explicit QueueBar(QWidget *parent = nullptr);

    bool isEmpty() const { return m_installs.isEmpty() && m_removals.isEmpty(); }

    void setPackages(const QStringList &installs, const QStringList &removals);
    void setBusy(bool busy);
    // While altpkg looks for the dependencies
    void setChecking(bool checking);

signals:
    void applied();
    void cancelled();
    // Only this package is taken out of the queue
    void unqueued(const QString &name);

private:
    void update();

    QToolButton *m_toggle;
    QLabel *m_text;
    QListWidget *m_list;
    QPushButton *m_cancel;
    QPushButton *m_apply;
    QStringList m_installs;
    QStringList m_removals;
    bool m_busy = false;
    bool m_checking = false;
};
