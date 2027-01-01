#pragma once

#include <QHash>
#include <QWidget>

class QFormLayout;
class QLabel;
class QProcess;
class QPushButton;

// Changes the settings in /etc/altpkg. Saving needs root, so it asks for the
// password in the dialog of the desktop (polkit).
class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
    ~SettingsPage() override;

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
    void saved(int code, const QString &errors);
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
    QProcess *m_process = nullptr;
};
