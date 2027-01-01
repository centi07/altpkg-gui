#include "testinginstaller.h"

#include <QMessageBox>
#include <QPushButton>

using namespace Qt::StringLiterals;

TestingInstaller::TestingInstaller(QWidget *window) : QObject(window), m_window(window)
{
    connect(&m_altpkg, &Altpkg::finished, this, &TestingInstaller::confirm);
    connect(&m_altpkg, &Altpkg::failed, this,
            [this](const QString &message) { fail(tr("%1 cannot be installed.").arg(m_package), message); });
    connect(&m_command, &RootCommand::finished, this, [this](bool success, const QString &reason) {
        if (success) {
            install();
        } else {
            fail(tr("Nothing was added or installed."), reason);
        }
    });
}

void TestingInstaller::start(const QString &package)
{
    m_package = package;
    emit busyChanged(true);
    m_altpkg.query({u"testing"_s}, {package});
}

void TestingInstaller::confirm(const QJsonArray &needed)
{
    if (needed.isEmpty()) return install();  // accepted meanwhile
    QStringList names, lines;
    for (const QJsonValue &package : needed) {
        names.append(package["name"_L1].toString());
        lines.append(names.last() + u' ' + package["keyword"_L1].toString());
    }
    auto *box = new QMessageBox(QMessageBox::Warning, tr("Testing package"),
                                tr("%1 is a testing package. It is less tested than stable ones and may have bugs.")
                                    .arg(m_package),
                                QMessageBox::Cancel, m_window);
    box->setObjectName("testingDialog"_L1);
    box->setTextFormat(Qt::PlainText);
    box->setInformativeText(tr("This will be added to package.accept_keywords:\n\n%1\n\nLater testing versions will be accepted too. You find these entries in the tab Testing, "
                               "where you can remove them after uninstalling the package.")
                                .arg(lines.join(u'\n')));
    box->setAttribute(Qt::WA_DeleteOnClose);
    auto *add = box->addButton(tr("Add and install…"), QMessageBox::AcceptRole);
    box->setDefaultButton(QMessageBox::Cancel);
    connect(box, &QDialog::finished, this, [this, box, add, names] {
        if (box->clickedButton() != add) {
            emit busyChanged(false);
        } else if (RootCommand::isAvailable()) {
            m_command.run(QStringList{u"testing"_s, u"apply"_s} + names);
        } else {
            // Without polkit the terminal asks for everything. The package can be
            // installed after that.
            emit busyChanged(false);
            emit commandRequested({u"testing"_s, m_package});
        }
    });
    box->open();
}

void TestingInstaller::fail(const QString &text, const QString &reason)
{
    emit busyChanged(false);
    auto *box = new QMessageBox(QMessageBox::Warning, tr("Testing branch"), text, QMessageBox::Close, m_window);
    box->setObjectName("testingError"_L1);
    box->setTextFormat(Qt::PlainText);
    box->setInformativeText(reason);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}

void TestingInstaller::install()
{
    emit busyChanged(false);
    emit commandRequested({u"install"_s, m_package});
}
