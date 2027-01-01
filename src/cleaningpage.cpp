#include "cleaningpage.h"

#include "settings.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

CleaningPage::CleaningPage(QWidget *parent)
    : QWidget(parent), m_kernels(new QCheckBox),
      m_clean(new QPushButton(tr("&Clean files…"))), m_purge(new QPushButton(tr("&Remove unneeded packages…")))
{
    m_kernels->setObjectName("kernels"_L1);
    m_kernels->hide();
    applySettings();
    m_clean->setObjectName("clean"_L1);
    m_purge->setObjectName("purge"_L1);

    auto *layout = new QVBoxLayout(this);
    const auto section = [layout](const QString &title, const QString &text, const QList<QWidget *> &widgets) {
        auto *box = new QGroupBox(title);
        auto *content = new QVBoxLayout(box);
        auto *label = new QLabel(text);
        label->setWordWrap(true);
        content->addWidget(label);
        for (QWidget *widget : widgets) content->addWidget(widget, 0, Qt::AlignLeft);
        layout->addWidget(box);
    };
    section(tr("Downloaded files"),
            tr("Deletes downloaded packages and sources that are no longer needed, and files left over from "
               "building. Shows a list and asks before deleting."),
            {m_kernels, m_clean});
    section(tr("Unneeded packages"),
            tr("Removes packages that were installed as dependencies and that nothing needs any more. Check the "
               "list before you agree."),
            {m_purge});
    layout->addStretch();

    connect(m_clean, &QPushButton::clicked, this, [this] {
        QStringList command{u"clean"_s};
        if (m_kernels->isChecked()) {
            command.append(u"--kernels"_s);
        } else if (!m_kernels->isHidden() && Settings::isOn(u"clean_kernels"_s, false)) {
            command.append(u"--no-kernels"_s);
        }
        emit commandRequested(command);
    });
    connect(m_purge, &QPushButton::clicked, this, [this] { emit commandRequested({u"purge"_s}); });
}

void CleaningPage::setBusy(bool busy)
{
    m_clean->setEnabled(!busy);
    m_purge->setEnabled(!busy);
}

void CleaningPage::showKernels(bool visible)
{
    m_kernels->setVisible(visible);
    applySettings();
}

void CleaningPage::applySettings()
{
    m_kernels->setText(tr("Also old &kernels (kept: the running one and this many of the newest: %1)")
                           .arg(Settings::value(u"keep_kernels"_s, u"2"_s)));
    m_kernels->setChecked(!m_kernels->isHidden() && Settings::isOn(u"clean_kernels"_s, false));
}
