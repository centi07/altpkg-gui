# altpkg-gui

A graphical window for [altpkg](https://github.com/centi07/altpkg): browse and
search packages on Gentoo, Debian/Ubuntu and Arch Linux.

**Development focuses on Gentoo for now.** Support for Debian/Ubuntu and Arch is on hold:
it stays as it is, but gets few tests on real systems and no new features until Gentoo
is finished.

- **Installed**: all installed packages, filtered as you type. On Gentoo you can check
  several packages to remove them together.
- **Search**: packages from the repositories. On Gentoo you can check several packages,
  also in different searches, to install them together, or to remove those that are
  installed.
- **Queue** (Gentoo): the packages you checked on these two pages wait at the bottom of the
  window. **Apply** shows everything that would be installed, with the dependencies, and
  what would be removed, and asks once for all of it. **Cancel** empties the queue.
- **Updates**: packages with a newer version; update everything or only the
  packages you check.
  Newer versions that are held back are gray, on Gentoo with the packages that
  hold them back.
- The color of a check box shows what it does: green installs, blue updates and red
  removes a package. It is darker until you check the box or select the package.
- **Categories** (Gentoo and Debian): only games, internet and so on, also to browse
  everything in the repositories
- a reminder of unread news of Gentoo, with a window to read them
- a warning if installed packages have known security problems (Gentoo), with a window that
  tells what they are and installs the versions that fix them. It uses `glsa-check`.
- a reminder when new versions of configuration files wait for a review, with
  `dispatch-conf` on Gentoo and `pacdiff` on Arch
- **Cleaning**: delete files and packages that are no longer needed
- where a package comes from: a binary package or source on Gentoo, pacman or the
  AUR on Arch
- versions, repository, description and homepage of the selected package
- **Install**, **Update** and **Remove** the selected package, also with a right click on it in
  the list, where you can copy its name too
- **More** (Gentoo): a window with all USE flags of the selected package and what they do. You
  can turn them on and off, and go back to the default. Before anything is written to
  `package.use`, emerge has to say whether the package can be installed with them. It can be
  built again right away. The window also has the files of the selected package and their size, the
  installed packages that need it, and its history with the times to compile it. What needs it
  comes from `app-portage/gentoolkit`, and the history may ask for the password.
- packages that need versions of the testing branch of Gentoo or other USE flags: shows
  what has to be added to `package.accept_keywords` and `package.use` and what is installed
  again because of it, adds it and installs them
- **Testing** and **USE flags** (Gentoo): these entries by category, to remove them after
  uninstalling a package. Removing a package also asks about them. **Change flags** or a double
  click opens all USE flags of a package, to turn them on and off.

**Menu** at the bottom of the side bar has the rest:

- **Check for updates** looks again in the package lists you have
- **Synchronize repositories** downloads new lists first
- **Overlays** (Gentoo): a window to enable, disable, remove, sync and add overlays. It
  shows when each was last synced and what is installed from it, and warns before you disable
  or remove one that installed packages came from.
- **History** (Gentoo): a window with everything that was installed and removed, and how long
  it took. The log of emerge is only for root and the group `portage`, so it asks for the
  password.
- **Logs**: a window with the output of the last 50 commands that ran in the terminal window.
  On Gentoo also with the messages that packages gave when they were installed, and with the
  logs of failed builds, which may need the password. The line that most likely tells what
  went wrong is marked. **Show error** in the terminal window opens it after a failure.
- **Security** (Gentoo): the window with known security problems of installed packages
- **News of Gentoo**: a window with the news that matter on your system
- **Settings**: a window for the settings of this program and of altpkg

With **Stay in the system tray** in the settings, the program starts with the session as an
icon, looks for updates every few hours and tells about new ones. Closing the window only
hides it then; **Quit** in the menu of the icon ends it. It looks in the package lists you
have: new versions appear after the repositories are synchronized.

The output of the commands is in `~/.local/share/altpkg-gui/commands`, only for you to read.

The settings are also in two text files: `/etc/altpkg/gui/gui.conf`
for this program and `/etc/altpkg/altpkg.conf` for altpkg. Saving them asks for the
password in the usual dialog of the desktop, which needs polkit.

Marking news as read and changing testing versions and USE flags ask in the same way. Everything else that changes the system runs `altpkg` in a terminal window.
There `sudo` asks for the password, and the package manager shows its plan and
asks its questions, like in any other terminal. `Ctrl+C` stops it, `Ctrl+Shift+C`
and `Ctrl+Shift+V` copy and paste.

`Ctrl+F` goes to the text field, `F5` loads the list again. The lists also notice
when you install, remove or sync something in another terminal.

## Installation

On Gentoo it is in the overlay [gentoo-centi07](https://github.com/centi07/gentoo-centi07),
together with altpkg:

```sh
sudo emerge --ask --noreplace app-eselect/eselect-repository dev-vcs/git
sudo eselect repository add gentoo-centi07 git https://github.com/centi07/gentoo-centi07.git
sudo emaint sync -r gentoo-centi07
sudo emerge --ask app-portage/altpkg-gui
```

This installs the stable version. For the newest one, accept the testing branch first:

```sh
echo 'app-portage/altpkg ~amd64' | sudo tee -a /etc/portage/package.accept_keywords/altpkg
echo 'app-portage/altpkg-gui ~amd64' | sudo tee -a /etc/portage/package.accept_keywords/altpkg
```

New versions then come with `altpkg update` and `altpkg upgrade`, like for any other package.
On other distributions, build it from source.

## Build

Needs Qt 6.4 or newer (with Linguist tools),
[QTermWidget](https://github.com/lxqt/qtermwidget) 2 for Qt 6, CMake, and
[altpkg](https://github.com/centi07/altpkg/releases) 1.10.10 or newer. On Gentoo
altpkg also needs `app-portage/eix`.

| Distribution | Packages |
|---|---|
| Gentoo | `dev-qt/qtbase dev-qt/qttools x11-libs/qtermwidget` |
| Debian | `qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libqtermwidget-dev libutf8proc-dev` |
| Arch | `qt6-base qt6-tools qtermwidget` |

```sh
cmake -B build -G Ninja
cmake --build build
./build/altpkg-gui
```

To use an altpkg that is not installed, give its path:

```sh
ALTPKG=../altpkg/altpkg ./build/altpkg-gui
```

`sudo cmake --install build` installs the program and its menu entry.

## Development

`ctest --test-dir build` runs the tests. They use a fake altpkg and no display.

Translations are in `translations/`. Update them after changing texts:

```sh
lupdate src -ts translations/altpkg-gui_pl.ts
```

## License

[MIT](LICENSE)
