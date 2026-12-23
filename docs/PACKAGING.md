# Packaging the dashboard

The dashboard of lesson 22 can be built as a Debian package (`.deb`) for Ubuntu and Debian on x86-64.
The package contains the app **and the Qt 6.8.3 libraries it needs**, so Qt does not have to be installed on the computer that runs it.

## Build and check the package

```bash
CMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64 scripts/package_deb.sh
```

The script builds the dashboard in release mode, runs CPack, and then checks the result in a clean folder:

- the package contains the license files and the notice about Qt,
- no path of the Qt installation of the builder is inside the package,
- the program takes every Qt library from the package, not from the system or from the builder's Qt,
- the program starts with an empty environment under Xvfb, loads its QML without a message and ends by itself.

The package is written to `build/package/`. It is never added to git (`*.deb` is in `.gitignore`).

You can also run the steps yourself:

```bash
cmake --preset release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset release --target lesson_22_dashboard
cpack --config build/release/CPackConfig.cmake -G DEB
```

Install it with `sudo apt install ./qtqml-tutorial-dashboard_1.0.0_amd64.deb`. The program is then
`/opt/qtqml-tutorial-dashboard/bin/lesson_22_dashboard`.

## How it works

`cmake/PackageDashboard.cmake` has everything:

1. `install(TARGETS ...)` installs the program. Its run path is `$ORIGIN/../lib`, so it finds the Qt libraries next to it.
2. `qt_generate_deploy_qml_app_script()` creates a script that runs at install time. It scans the QML files of the app
   for the Qt QML modules they import, and copies these modules, the Qt libraries, the plugins (for example the xcb platform plugin)
   and a `qt.conf` into the install folder. This is the deployment command of Qt itself.
3. The test modules of Qt are removed again, because the app does not need them.
4. The license files are installed under `share/doc/qtqml-tutorial-dashboard/`.
5. CPack settings: name, version, the packages of the *system* that Qt still needs (the X11 and xcb libraries, OpenGL, fontconfig and a few more), and the install folder `/opt/qtqml-tutorial-dashboard`.

The list of system packages is written by hand. It was made by looking at which libraries outside of the package the bundled Qt libraries and plugins need
(`ldd`, then `dpkg -S`). If you change what is deployed, check the list again.

## Qt and its license

Qt is under its own licenses. This repository's MIT license covers only the code of this repository.
The Qt modules used here are available under the LGPLv3, and the package follows these rules:

- Qt is used as **shared libraries** and is not modified. A user can replace the libraries in `lib/` with a compatible build of Qt.
- The package carries `LICENSE.LGPL-3` and `LICENSE.GPL-3` (copied from `/usr/share/common-licenses` of the build computer), `LICENSE.MIT`, a `copyright` file
  and `THIRD_PARTY_NOTICES.txt`. The last one says which Qt modules are inside and where the source code of Qt 6.8.3 is. It also lists the third-party code that is inside the Qt libraries (HarfBuzz, libpng, PCRE2, libjpeg-turbo, libtiff, libwebp and more) and ICU, with the copyright notice and the license text of each. The notices were taken from the Qt 6.8.3 source code (the files `qt_attribution.json`) and checked against the libraries in the package. Code that Qt takes from the system, such as FreeType and zlib, is not in the package and is not listed.
- No module that is only under the GPL or a commercial license is used. Charts are drawn with our own Qt Quick item.

This is the work of a developer and not legal advice. Anyone who publishes a package should read the license texts and the
[Qt licensing page](https://www.qt.io/licensing/) and decide for their own case.

## Limits

- The package is built and checked on one computer (Ubuntu, x86-64). It is not tested on other releases or on other architectures.
- `dpkg-deb` and Xvfb checks were done. Installing the package with `apt` needs root and was not done by the script.
- `lintian` is not run. A package under `/opt` does not follow the Debian folder rules fully.
- The package is large (about 34 MB), mostly because of the ICU data that Qt needs.
