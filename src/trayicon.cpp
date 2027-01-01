#include "trayicon.h"

#include <QAction>
#include <QMenu>

using namespace Qt::StringLiterals;

TrayIcon::TrayIcon(QObject *parent) : QObject(parent), m_menu(new QMenu)
{
    setObjectName("trayIcon"_L1);
    m_menu->setObjectName("trayMenu"_L1);
    const auto add = [this](const QString &icon, const QString &text, void (TrayIcon::*signal)()) {
        auto *action = m_menu->addAction(QIcon::fromTheme(icon), text);
        connect(action, &QAction::triggered, this, signal);
        return action;
    };
    add(u"system-software-install"_s, tr("&Open AltPkg"), &TrayIcon::openRequested);
    m_menu->addSeparator();
    m_check = add(u"view-refresh"_s, tr("&Check for updates"), &TrayIcon::checkRequested);
    m_sync = add(u"folder-sync"_s, tr("S&ynchronize repositories"), &TrayIcon::syncRequested);
    m_menu->addSeparator();
    add(u"application-exit"_s, tr("&Quit"), &TrayIcon::quitRequested);

    m_icon.setContextMenu(m_menu);
    connect(&m_icon, &QSystemTrayIcon::messageClicked, this, &TrayIcon::updatesRequested);
    connect(&m_icon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) emit openRequested();
    });
    setUpdates({}, true);
    m_icon.show();
}

TrayIcon::~TrayIcon()
{
    delete m_menu;
}

bool TrayIcon::isAvailable()
{
    // The tests have no desktop
    return qEnvironmentVariableIsSet("ALTPKG_GUI_TRAY") || QSystemTrayIcon::isSystemTrayAvailable();
}

void TrayIcon::setUpdates(const QStringList &updates, bool quiet)
{
    const bool some = !updates.isEmpty();
    const QString text = some ? tr("Updates available: %1").arg(updates.size()) : tr("No updates");
    m_icon.setIcon(QIcon::fromTheme(some ? u"system-software-update"_s : u"system-software-install"_s,
                                    QIcon::fromTheme(u"system-software-install"_s)));
    m_icon.setToolTip(u"AltPkg\n"_s + text);
    bool news = false;
    for (const QString &update : updates) news |= !m_known.contains(update);
    // An empty list may also be an error, after which the same updates come again
    if (some) m_known = updates;
    if (!news || quiet) return;
    constexpr int shown = 5;
    QString list = updates.mid(0, shown).join(u'\n');
    if (updates.size() > shown) list += u'\n' + tr("and %1 more").arg(updates.size() - shown);
    m_icon.showMessage(text, list, m_icon.icon());
    emit notified(text + u'\n' + list);
}

void TrayIcon::setBusy(bool busy)
{
    m_check->setEnabled(!busy);
    m_sync->setEnabled(!busy);
}
