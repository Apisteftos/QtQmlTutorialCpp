# Guide

## Setup

You need Qt 6.8.3 for desktop Linux, GCC 15, CMake 3.21 or newer and Ninja.

```bash
sudo apt install build-essential cmake ninja-build xvfb imagemagick
```

Install Qt 6.8.3 with the Qt online installer. Qt is found through `CMAKE_PREFIX_PATH`,
which points to the compiler folder of the installation, for example
`<Qt folder>/6.8.3/gcc_64`. The repository never stores this path. Set it once in your shell:

```bash
export CMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
```

CMake prints `Using Qt 6.8.3`. With any other version the configure step stops.

If you want a private place for local settings, use `CMakeUserPresets.json`. Git ignores it.

## Build

Four presets exist: `debug`, `release`, `asan` and `tsan`. Each builds in `build/<preset>`.

```bash
cmake --preset debug
cmake --build --preset debug
```

Build one lesson only:

```bash
cmake --build --preset debug --target lesson_09_cpp_qml_bridge
```

The programs are written to `build/<preset>/bin`.

## Run

```bash
./build/debug/bin/lesson_01_first_window
```

Two environment variables help in automatic runs. They are optional:

| Variable | Effect |
| --- | --- |
| `TUTORIAL_QUIT_AFTER_MS=800` | Quits the app after 800 ms. |
| `TUTORIAL_SCREENSHOT=out.png` | Saves the first window to a PNG file and quits. |

## Test

```bash
ctest --preset debug
```

The test presets set `QT_QPA_PLATFORM=offscreen`, so no display is needed. A lesson has up
to four kinds of test:

| Kind | Tool | For |
| --- | --- | --- |
| core | plain C++ program | logic in `core/`, no Qt |
| backend | Qt Test | `QObject` classes in `backend/` |
| QML | Qt Quick Test | the QML files |
| smoke | the app itself | starts, loads without messages, quits |

Run everything the way the repository does before a commit:

```bash
scripts/test_all.sh
```

It makes a clean build, runs all tests, runs `qmllint`, checks that the source in the md
files matches the files, and starts every app under Xvfb.

Run the sanitizers:

```bash
cmake --preset asan && cmake --build --preset asan && ctest --preset asan
cmake --preset tsan && cmake --build --preset tsan && ctest --preset tsan -L core
```

The broken programs of lesson 18 are built only when you ask for them, and only with a
sanitizer. They are never built in a release build or put in a package:

```bash
cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON && cmake --build --preset asan && ctest --preset asan -R "^18_"
cmake --preset tsan -DBUILD_SANITIZER_DEMOS=ON && cmake --build --preset tsan && ctest --preset tsan -R "^18_"
```

ThreadSanitizer is run on the core tests only (`-L core`). Qt itself is not built with
sanitizers, and a whole Qt app under ThreadSanitizer reports data races inside Qt (for example
in the `QDBusConnection` thread). These are not bugs of the lessons and are not hidden with
suppressions, so the app tests are not run with this preset.

A test of a broken program passes when the sanitizer reports the expected problem. A test of
the fixed program passes when the output has no sanitizer report.

## Update the source in an md file

Every `*_example.md` shows the full source of its lesson. After you change a file, run:

```bash
scripts/check_md_sources.sh --update
```

Without `--update` the script only checks, and `test_all.sh` runs this check.

## Debug

- Start an app from Qt Creator or from `gdb` using the `debug` preset.
- Set `QT_LOGGING_RULES="qt.qml.binding.removal.info=true"` to see why a binding was removed.
- Lesson 15 explains logging categories, the QML debugger and the QML profiler.

## Screenshots

```bash
scripts/take_screenshots.sh
```

The script starts every app under Xvfb. Each app saves its own window, so no desktop,
user name or path is in the image. The metadata is removed afterwards. Lessons 6, 19 and 22
draw with the scene graph, which the software renderer of Qt Quick cannot show. They use the
normal renderer on the software OpenGL of Mesa.

## Package

`scripts/package_deb.sh` builds the Debian package of the dashboard (lesson 22) and checks
it. See [PACKAGING.md](PACKAGING.md).

## Add a lesson

```bash
scripts/new_lesson.sh 24 my_topic
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

The script creates `lessons/23_my_topic` with a `CMakeLists.txt`, a `main.cpp`, a QML file,
a Qt Quick test and an md file. The root `CMakeLists.txt` adds every folder in `lessons/`
that contains a `CMakeLists.txt`, so nothing else has to change.

In the lesson's `CMakeLists.txt`, `tutorial_lesson` is the only call you need. Its options:

| Option | Meaning |
| --- | --- |
| `URI` | Name of the QML module, for example `Lesson23` |
| `CORE_SOURCES` | Plain C++23 files without Qt |
| `BACKEND_SOURCES` | `QObject` classes exposed to QML |
| `QML_FILES` | The QML files |
| `CORE_TESTS`, `BACKEND_TESTS` | Test programs |
| `QML_TEST_DIR` | Folder with `tst_*.qml` files |
| `LINK_LIBRARIES` | More libraries, for example `Qt6::Sql` |

Lessons must not depend on each other. Code that several lessons need goes into `common/`.

## Before you commit

```bash
scripts/check_public.sh
```

The script looks for e-mail addresses, IP addresses other than `127.0.0.1`, home paths,
the current user and host name, tokens and passwords in the files, the history and the
image metadata.
