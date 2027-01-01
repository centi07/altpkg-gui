#pragma once

#include "rootcommand.h"

#include <QHash>
#include <QWidget>

class QFormLayout;
class QLabel;
class QPushButton;

// Changes the settings in /etc/altpkg. Saving needs root, so it asks for the
// password in the dialog of the desktop (polkit).
class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);

    // Hides what has no effect on this distribution: "gentoo", "debian" or "arch"
    void setDistribution(const QString &distribution);

signals:
    // Without polkit the terminal has to ask for the password
    void commandRequested(const QStringList &arguments);

protected:
    void showEvent(QShowEvent *event) override;

private:
    struct Field {
        QWidget *widget;
        QFormLayout *form;
        QString distribution;
    };

    void createFields();
    void showValues();
    void showDefaults();
    void save();
    void saved(bool success, const QString &reason);
    void updateButtons();
    void setValue(const QString &name, const QString &value);
    QString value(const QString &name) const;
    QStringList changes() const;  // as name=value

    QHash<QString, Field> m_fields;
    QString m_distribution;
    QWidget *m_content;
    QLabel *m_status;
    QPushButton *m_defaults;
    QPushButton *m_revert;
    QPushButton *m_save;
    RootCommand m_command;
};
