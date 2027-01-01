#pragma once

#include <QDialog>
#include <QJsonArray>
#include <QStringList>

// Shows everything that the queue would install, with the dependencies, and remove. It is
// done once this is accepted.
class PlanDialog : public QDialog
{
    Q_OBJECT

public:
    // installs: what altpkg would install, of which only the wanted packages were chosen
    PlanDialog(const QJsonArray &installs, const QStringList &wanted, const QStringList &removals, QWidget *parent);
};
