#include "systemwatcher.h"

#include <QDir>
#include <QFile>

using namespace Qt::StringLiterals;

// What the package managers change. Only some of them exist on a system.
static const QStringList Paths = {
    u"/var/db/pkg"_s, u"/var/cache/eix"_s, u"/var/cache/eix/portage.eix"_s,  // Gentoo
    u"/var/lib/dpkg"_s, u"/var/lib/apt/lists"_s,                             // Debian
    u"/var/lib/pacman/local"_s, u"/var/lib/pacman/sync"_s,                   // Arch
};

static bool isPackageManagerRunning(const QString &root)
{
    static const QByteArrayList names = {"emerge", "ebuild", "eix-update", "apt", "apt-get", "dpkg", "pacman"};
    const QDir proc(root + "/proc"_L1);
    const QStringList processes = proc.entryList({u"[1-9]*"_s}, QDir::Dirs);
    for (const QString &process : processes) {
        QFile file(proc.filePath(process + "/comm"_L1));
        if (file.open(QIODevice::ReadOnly) && names.contains(file.readAll().trimmed())) return true;
    }
    return false;
}

SystemWatcher::SystemWatcher(QObject *parent)
    : QObject(parent), m_root(qEnvironmentVariable("ALTPKG_ROOT"))  // altpkg uses it for its tests too
{
    bool known = false;
    const int interval = qEnvironmentVariableIntValue("ALTPKG_GUI_WATCH_INTERVAL", &known);
    m_timer.setInterval(known ? interval : 3000);
    connect(&m_timer, &QTimer::timeout, this, &SystemWatcher::check);
    const auto notice = [this] {
        if (m_enabled) m_timer.start();
    };
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, notice);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, notice);
    watch();
}

void SystemWatcher::setEnabled(bool enabled)
{
    m_enabled = enabled;
    if (enabled) {
        watch();
    } else {
        m_timer.stop();
    }
}

// A file that is replaced by a new one has to be added again
void SystemWatcher::watch()
{
    const QStringList watched = m_watcher.directories() + m_watcher.files();
    for (const QString &path : Paths) {
        if (!watched.contains(m_root + path) && QFile::exists(m_root + path)) m_watcher.addPath(m_root + path);
    }
}

void SystemWatcher::check()
{
    if (!isPackageManagerRunning(m_root)) flush();
}

void SystemWatcher::flush()
{
    if (!m_timer.isActive()) return;
    m_timer.stop();
    watch();
    emit changed();
}
