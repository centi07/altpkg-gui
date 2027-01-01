# altpkg-gui

A graphical window for [altpkg](https://github.com/centi07/altpkg): browse and
search packages on Gentoo, Debian/Ubuntu and Arch Linux.

This is an early version.

- **Installed**: all installed packages, filtered as you type
- **Search**: packages from the repositories
- **Updates**: packages with a newer version; update everything or only the
  packages you check. Look again in the package lists you have, or synchronize
  the repositories first.
  Newer versions that are held back are gray, on Gentoo with the packages that
  hold them back.
- a reminder when new versions of configuration files wait for a review, with
  `dispatch-conf` on Gentoo and `pacdiff` on Arch
- **Overlays** (Gentoo): enable, disable, remove, sync and add overlays
- **Cleaning**: delete files and packages that are no longer needed
- where a package comes from: a binary package or source on Gentoo, pacman or the
  AUR on Arch
- versions, repository, description and homepage of the selected package
- **Install**, **Update** and **Remove** the selected package

The settings are on their own page and in two text files: `/etc/altpkg/gui/gui.conf`
for this program and `/etc/altpkg/altpkg.conf` for altpkg. Saving them asks for the
password in the usual dialog of the desktop, which needs polkit.

Everything else that changes the system runs `altpkg` in a terminal window.
There `sudo` asks for the password, and the package manager shows its plan and
asks its questions, like in any other terminal. `Ctrl+C` stops it, `Ctrl+Shift+C`
and `Ctrl+Shift+V` copy and paste.

`Ctrl+F` goes to the text field, `F5` loads the list again. The lists also notice
when you install, remove or sync something in another terminal.

## Build

Needs Qt 6.4 or newer (with Linguist tools),
[QTermWidget](https://github.com/lxqt/qtermwidget) 2 for Qt 6, CMake, and
[altpkg](https://github.com/centi07/altpkg/releases) 1.8.0 or newer. On Gentoo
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
