#include "testinginstaller.h"

#include "plandialog.h"

#include <QMessageBox>
#include <QPushButton>

using namespace Qt::StringLiterals;

TestingInstaller::TestingInstaller(QWidget *window) : QObject(window), m_window(window)
{
    connect(&m_altpkg, &Altpkg::finished, this, &TestingInstaller::confirm);
    connect(&m_altpkg, &Altpkg::failed, this,
            [this](const QString &message) {
                if (!m_isTesting && Altpkg::flagConflict(message).isEmpty()) return install();  // the terminal shows what is wrong
                fail(tr("%1 cannot be installed.").arg(names()), message);
            });
    connect(&m_plan, &Altpkg::finished, this, [this](const QJsonArray &installs) {
        if (installs.isEmpty()) return runQueue(false);
        showPlan(installs);
    });
    // The terminal shows what is wrong, and asks
    connect(&m_plan, &Altpkg::failed, this, [this] { runQueue(false); });
    connect(&m_command, &RootCommand::finished, this, [this](bool success, const QString &reason) {
        if (success) {
            install();
        } else {
            fail(tr("Nothing was added or installed."), reason);
        }
    });
}

void TestingInstaller::start(const QStringList &packages, bool testing)
{
    m_isQueue = m_isRebuild = false;
    m_packages = packages;
    m_isTesting = testing;
    emit busyChanged(true);
    m_altpkg.query({u"use"_s}, packages);
}

void TestingInstaller::startRebuild(const QString &package)
{
    start({package}, false);
    m_isRebuild = true;
}

void TestingInstaller::startQueue(const QStringList &packages, bool testing, const QStringList &removals)
{
    if (!packages.isEmpty()) start(packages, testing);
    m_isQueue = true;
    m_isRebuild = false;
    m_packages = packages;
    m_removals = removals;
    if (packages.isEmpty()) {
        emit busyChanged(true);
        showPlan({});
    }
}

QString TestingInstaller::title(bool needsTesting) const
{
    if (m_packages.size() > 1) {
        return (needsTesting ? tr("Testing packages are needed, which are less tested than stable ones and may have bugs, to "
                                  "install: %1")
                             : tr("Other USE flags are needed to install: %1"))
            .arg(names());
    }
    return (m_isTesting    ? tr("%1 is a testing package. It is less tested than stable ones and may have bugs.")
            : needsTesting ? tr("%1 needs testing packages. They are less tested than stable ones and may have bugs.")
                           : tr("%1 needs other USE flags."))
        .arg(names());
}

void TestingInstaller::confirm(const QJsonArray &needed)
{
    QStringList command{u"use"_s, u"apply"_s}, keywords, flags, rebuilds;
    for (const QJsonValue &package : needed) {
        const QString name = package["name"_L1].toString();
        const QString repository = package["repository"_L1].toString();
        const QString atom = repository.isEmpty() ? name : name + "::"_L1 + repository;
        if (const QString keyword = package["keyword"_L1].toString(); !keyword.isEmpty()) {
            keywords.append(name + u' ' + keyword);
            command << u"--testing"_s << atom;
        }
        if (const QString use = package["use"_L1].toString(); !use.isEmpty()) {
            flags.append(name + u' ' + use);
            command << u"--use"_s << atom << use.split(u' ', Qt::SkipEmptyParts);
        }
        if (package["rebuild"_L1].toBool()) {
            rebuilds.append((package["source"_L1].toString() == "binary"_L1 ? tr("%1 (binary package)")
                                                                            : tr("%1 (built from source)"))
                                .arg(name));
        }
    }
    if (keywords.isEmpty() && flags.isEmpty()) return install();

    QStringList parts;
    if (!keywords.isEmpty()) {
        parts.append(tr("This will be added to package.accept_keywords:\n\n%1\n\nLater testing versions will be "
                        "accepted too. You find these entries in the tab Testing, where you can remove them after "
                        "uninstalling the package.")
                         .arg(keywords.join(u'\n')));
    }
    if (!flags.isEmpty()) {
        parts.append(tr("These USE flags will be set in package.use:\n\n%1\n\nYou find them in the tab USE flags.")
                         .arg(flags.join(u'\n')));
    }
    if (!rebuilds.isEmpty()) {
        constexpr int shown = 10;
        QString list = rebuilds.mid(0, shown).join(u'\n');
        if (rebuilds.size() > shown) list += u'\n' + tr("and %1 more").arg(rebuilds.size() - shown);
        parts.append(tr("These installed packages will be installed again:\n\n%1").arg(list));
    }
    auto *box = new QMessageBox(QMessageBox::Warning, keywords.isEmpty() ? tr("USE flags") : tr("Testing package"),
                                title(!keywords.isEmpty()), QMessageBox::Cancel, m_window);
    box->setObjectName("testingDialog"_L1);
    box->setTextFormat(Qt::PlainText);
    box->setInformativeText(parts.join("\n\n"_L1));
    box->setAttribute(Qt::WA_DeleteOnClose);
    auto *add = box->addButton(tr("Add and install…"), QMessageBox::AcceptRole);
    box->setDefaultButton(QMessageBox::Cancel);
    connect(box, &QDialog::finished, this, [this, box, add, command] {
        if (box->clickedButton() != add) {
            emit busyChanged(false);
        } else if (RootCommand::isAvailable()) {
            m_command.run(command);
        } else {
            // Without polkit the terminal asks for everything. The package can be
            // installed after that.
            emit busyChanged(false);
            emit commandsRequested({QStringList{u"use"_s} + m_packages});
        }
    });
    box->open();
}

void TestingInstaller::fail(const QString &text, const QString &reason)
{
    emit busyChanged(false);
    const QString conflict = Altpkg::flagConflict(reason);
    auto *box = new QMessageBox(QMessageBox::Warning, conflict.isEmpty() ? tr("Testing branch") : tr("USE flags"), text, QMessageBox::Close, m_window);
    box->setObjectName("testingError"_L1);
    box->setTextFormat(Qt::PlainText);
    box->setInformativeText(conflict.isEmpty() ? reason : conflict);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}

void TestingInstaller::install()
{
    if (m_isQueue) return m_plan.query({u"install"_s}, QStringList{u"--pretend"_s} + m_packages);
    emit busyChanged(false);
    if (m_isRebuild) {
        emit commandsRequested({QStringList{u"install"_s, u"--oneshot"_s} + m_packages + QStringList{u"--"_s, u"--binpkg-respect-use=y"_s}});
        return;
    }
    emit commandsRequested({QStringList{u"install"_s} + m_packages});
}

void TestingInstaller::showPlan(const QJsonArray &installs)
{
    auto *dialog = new PlanDialog(installs, m_packages, m_removals, m_window);
    connect(dialog, &QDialog::accepted, this, [this] { runQueue(true); });
    connect(dialog, &QDialog::rejected, this, [this] { emit busyChanged(false); });
    dialog->open();
}

// The installation is first, so that nothing is removed if it fails. confirmed: emerge
// does not have to ask again.
void TestingInstaller::runQueue(bool confirmed)
{
    QList<QStringList> commands;
    if (!m_packages.isEmpty()) {
        commands.append({u"install"_s});
        if (confirmed) commands.last().append(u"--yes"_s);
        commands.last().append(m_packages);
    }
    if (!m_removals.isEmpty()) {
        commands.append(QStringList{u"remove"_s} + m_removals);
        // Not --yes: altpkg still has to ask about the entries of the removed packages
        if (confirmed) commands.last() << u"--"_s << u"--ask=n"_s;
    }
    emit busyChanged(false);
    emit commandsRequested(commands);
}
