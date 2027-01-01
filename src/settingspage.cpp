#include "settingspage.h"

#include "altpkg.h"
#include "settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QJsonObject>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QSpinBox>
#include <QStandardPaths>
#include <QVBoxLayout>

#include <unistd.h>

using namespace Qt::StringLiterals;

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent), m_content(new QWidget), m_status(new QLabel), m_defaults(new QPushButton(tr("&Defaults"))),
      m_revert(new QPushButton(tr("Re&vert"))), m_save(new QPushButton(QIcon::fromTheme(u"document-save"_s), tr("Sa&ve…")))
{
    m_status->setObjectName("status"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_defaults->setObjectName("defaultSettings"_L1);
    m_defaults->setToolTip(tr("Fills in the defaults. They are not saved yet."));
    m_revert->setObjectName("revertSettings"_L1);
    m_revert->setToolTip(tr("Discards changes that are not saved"));
    m_save->setObjectName("saveSettings"_L1);
    m_save->setToolTip(tr("Writes the files in /etc/altpkg and asks for the password"));

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(m_content);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_status, 1);
    buttons->addWidget(m_defaults);
    buttons->addWidget(m_revert);
    buttons->addWidget(m_save);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(scroll, 1);
    layout->addLayout(buttons);

    createFields();
    showValues();
    connect(m_defaults, &QPushButton::clicked, this, &SettingsPage::showDefaults);
    connect(m_revert, &QPushButton::clicked, this, &SettingsPage::showValues);
    connect(m_save, &QPushButton::clicked, this, &SettingsPage::save);
    connect(&Settings::instance(), &Settings::changed, this, &SettingsPage::showValues);
}

SettingsPage::~SettingsPage()
{
    if (!m_process) return;
    // Let it finish: the password dialog may still be open
    m_process->disconnect(this);
    m_process->setParent(nullptr);
    connect(m_process, &QProcess::finished, m_process, &QObject::deleteLater);
}

void SettingsPage::createFields()
{
    auto *layout = new QVBoxLayout(m_content);
    const auto section = [layout](const QString &title) {
        auto *box = new QGroupBox(title);
        auto *form = new QFormLayout(box);
        layout->addWidget(box);
        return form;
    };
    const auto add = [this](QFormLayout *form, const QString &name, const QString &label, QWidget *widget,
                            const QString &toolTip = {}, const QString &distribution = {}) {
        widget->setObjectName(name);
        widget->setToolTip(toolTip);
        if (label.isEmpty()) {
            form->addRow(widget);
        } else {
            form->addRow(label, widget);
        }
        m_fields.insert(name, {widget, form, distribution});
    };
    const auto check = [this](const QString &text) {
        auto *box = new QCheckBox(text);
        connect(box, &QCheckBox::toggled, this, &SettingsPage::updateButtons);
        return box;
    };
    const auto choice = [this](const QList<std::pair<QString, QString>> &choices) {
        auto *box = new QComboBox;
        for (const auto &[value, text] : choices) box->addItem(text, value);
        box->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        connect(box, &QComboBox::currentIndexChanged, this, &SettingsPage::updateButtons);
        return box;
    };
    const auto number = [this](const QString &special = {}) {
        auto *box = new QSpinBox;
        box->setSpecialValueText(special);
        box->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        connect(box, &QSpinBox::valueChanged, this, &SettingsPage::updateButtons);
        return box;
    };

    auto *gui = section(tr("This program"));
    add(gui, u"gui.start_page"_s, tr("Page at the start:"),
        choice({{u"installed"_s, tr("Installed")}, {u"search"_s, tr("Search")}, {u"updates"_s, tr("Updates")},
                {u"cleaning"_s, tr("Cleaning")}}));
    add(gui, u"gui.language"_s, tr("Language:"),
        choice({{u"auto"_s, tr("As in the system")}, {u"en"_s, u"English"_s}, {u"pl"_s, u"Polski"_s}}));
    add(gui, u"gui.terminal_font_size"_s, tr("Text size in the terminal:"), number(tr("As in the system")));
    add(gui, u"gui.check_on_start"_s, {}, check(tr("Check for updates at the start")));
    add(gui, u"gui.watch_changes"_s, {}, check(tr("Load the lists again when packages change outside of this program")));
    add(gui, u"gui.show_held"_s, {}, check(tr("Show updates that are held back")));
    add(gui, u"gui.config_reminder"_s, {}, check(tr("Remind of configuration files to review")));
    add(gui, u"gui.close_terminal"_s, {}, check(tr("Close the terminal window when a command has succeeded")));

    auto *altpkg = section(tr("Package management, also in the terminal"));
    add(altpkg, u"packages"_s, tr("Packages:"),
        choice({{u"auto"_s, tr("As Portage is set up")}, {u"binary"_s, tr("Prefer binary packages")},
                {u"source"_s, tr("Always compile")}}),
        {}, u"gentoo"_s);
    add(altpkg, u"root_command"_s, tr("Get root rights with:"),
        choice({{u"auto"_s, tr("sudo or doas, whichever is installed")}, {u"sudo"_s, u"sudo"_s}, {u"doas"_s, u"doas"_s}}));
    add(altpkg, u"keep_kernels"_s, tr("Kernels to keep:"), number(),
        tr("How many of the newest kernels stay when old ones are deleted. The running one always stays."), u"gentoo"_s);
    add(altpkg, u"cache_hours"_s, tr("Hours to keep the list of updates:"), number(tr("Do not keep")),
        tr("Only if nothing changes. Otherwise the list is made again right away."), u"gentoo"_s);
    add(altpkg, u"clean_kernels"_s, {}, check(tr("Cleaning also deletes old kernels")), {}, u"gentoo"_s);
    add(altpkg, u"aur"_s, {}, check(tr("Use yay for packages from the AUR")), {}, u"arch"_s);
    layout->addStretch();
}

void SettingsPage::setDistribution(const QString &distribution)
{
    m_distribution = distribution;
    for (const Field &field : std::as_const(m_fields)) {
        if (!field.distribution.isEmpty()) field.form->setRowVisible(field.widget, field.distribution == distribution);
    }
}

// Closing the window discards what was not saved, and somebody may have edited the
// files meanwhile. Spontaneous is only the end of being minimized.
void SettingsPage::showEvent(QShowEvent *event)
{
    if (!event->spontaneous() && !m_process) {
        Settings::instance().load();
        showValues();
    }
    QWidget::showEvent(event);
}

QString SettingsPage::value(const QString &name) const
{
    QWidget *widget = m_fields.value(name).widget;
    if (auto *box = qobject_cast<QCheckBox *>(widget)) return box->isChecked() ? u"yes"_s : u"no"_s;
    if (auto *box = qobject_cast<QComboBox *>(widget)) return box->currentData().toString();
    if (auto *box = qobject_cast<QSpinBox *>(widget)) return QString::number(box->value());
    return {};
}

void SettingsPage::setValue(const QString &name, const QString &value)
{
    QWidget *widget = m_fields.value(name).widget;
    if (auto *box = qobject_cast<QCheckBox *>(widget)) box->setChecked(value == "yes"_L1);
    if (auto *box = qobject_cast<QComboBox *>(widget)) box->setCurrentIndex(box->findData(value));
    if (auto *box = qobject_cast<QSpinBox *>(widget)) box->setValue(value.toInt());
}

void SettingsPage::showValues()
{
    const QJsonArray &entries = Settings::instance().entries();
    for (const QJsonValue &entry : entries) {
        const QString name = entry["name"_L1].toString();
        if (auto *box = qobject_cast<QSpinBox *>(m_fields.value(name).widget)) {
            box->setRange(entry["min"_L1].toInt(), entry["max"_L1].toInt());
        }
        setValue(name, entry["value"_L1].toString());
    }
    m_content->setEnabled(!entries.isEmpty());
    m_defaults->setEnabled(!entries.isEmpty());
    m_status->setText(entries.isEmpty() ? tr("Cannot read the settings. This needs altpkg 1.8.0 or newer.")
                                        : Settings::instance().problems());
    updateButtons();
}

void SettingsPage::showDefaults()
{
    for (const QJsonValue &entry : Settings::instance().entries()) {
        setValue(entry["name"_L1].toString(), entry["default"_L1].toString());
    }
}

QStringList SettingsPage::changes() const
{
    QStringList changes;
    for (const QJsonValue &entry : Settings::instance().entries()) {
        const QString name = entry["name"_L1].toString();
        if (!m_fields.contains(name)) continue;
        const QString now = value(name);
        // Empty: altpkg knows a choice that this program does not
        if (!now.isEmpty() && now != entry["value"_L1].toString()) changes.append(name + u'=' + now);
    }
    return changes;
}

void SettingsPage::updateButtons()
{
    const bool changed = !m_process && !changes().isEmpty();
    m_save->setEnabled(changed);
    m_revert->setEnabled(changed);
}

void SettingsPage::save()
{
    const QStringList arguments = changes();
    if (arguments.isEmpty() || m_process) return;
    const QString pkexec = QStandardPaths::findExecutable(u"pkexec"_s);
    const bool root = geteuid() == 0;
    if (pkexec.isEmpty() && !root) {
        emit commandRequested(QStringList{u"settings"_s, u"set"_s} + arguments);
        return;
    }
    // pkexec needs the whole path
    QString altpkg = Altpkg::program();
    altpkg = altpkg.contains(u'/') ? QFileInfo(altpkg).absoluteFilePath() : QStandardPaths::findExecutable(altpkg);
    const QStringList command = QStringList{altpkg, u"settings"_s, u"apply"_s} + arguments;

    m_process = new QProcess(this);
    connect(m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        saved(status == QProcess::NormalExit ? code : -1,
              QString::fromLocal8Bit(m_process->readAllStandardError()).trimmed());
    });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) saved(-1, m_process->errorString());
    });
    m_process->setStandardInputFile(QProcess::nullDevice());
    m_content->setEnabled(false);
    m_defaults->setEnabled(false);
    m_status->setText(tr("Saving…"));
    updateButtons();
    if (root) {
        m_process->start(command.first(), command.mid(1));
    } else {
        m_process->start(pkexec, command);
    }
}

void SettingsPage::saved(int code, const QString &errors)
{
    m_process->deleteLater();
    m_process = nullptr;
    m_content->setEnabled(true);
    m_defaults->setEnabled(true);
    if (code == 0) {
        Settings::instance().load();
        showValues();
        if (m_status->text().isEmpty()) {
            m_status->setText(tr("Saved. The page, the language and the check at the start change with the next start."));
        }
        return;
    }
    // Keep the changes, so that one can try again. pkexec uses these two codes.
    updateButtons();
    if (code == 126) {
        m_status->setText(tr("Not saved: no password was given."));
    } else if (code == 127) {
        m_status->setText(tr("Not saved: no permission."));
    } else {
        m_status->setText(tr("Not saved: %1").arg(errors.isEmpty() ? tr("unknown error") : errors));
    }
}
