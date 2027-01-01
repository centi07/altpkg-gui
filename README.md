# altpkg-gui

A graphical window for [altpkg](https://github.com/centi07/altpkg): browse and
search packages on Gentoo, Debian/Ubuntu and Arch Linux.

This is an early version. It only shows packages and never changes the system;
installing, removing and upgrading will come later.

- **Installed**: all installed packages, filtered as you type
- **Search**: packages from the repositories
- versions, repository, description and homepage of the selected package

`Ctrl+F` goes to the text field, `F5` loads the list again.

## Build

Needs Qt 6.4 or newer (with Linguist tools), CMake, and
[altpkg](https://github.com/centi07/altpkg/releases) 1.2.0 or newer. On Gentoo
altpkg also needs `app-portage/eix`.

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
