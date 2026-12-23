# QtQmlTutorialCpp

A tutorial for Qt Quick applications written with C++23 and QML. You start with a first
window and end with a concurrent, real-time dashboard. Each lesson teaches one idea with a
short program, a test and a text that explains it.

## What you learn

- Writing user interfaces in QML: bindings, layouts, controls, states and animations.
- Drawing your own items, handling the keyboard, accessibility and translations.
- Connecting C++ and QML with `QML_ELEMENT`, and structuring an app with MVC and MVVM.
- Models and views, plugins, saving data, logging and debugging.
- Threads with `std::jthread` and stop tokens, async tasks, and finding bugs with
  AddressSanitizer and ThreadSanitizer.
- A real-time chart fed by a producer thread, local networking and a REST client.
- Themes: 15 color themes (Light, Dark, Violet, Green, Dracula and more) that switch at run time.

All user interfaces use QML. No Qt Widgets, no third-party libraries, and only Qt modules
that are available under the LGPLv3.

## Screenshots

![All lessons](docs/screenshots/overview.png)

Every lesson also has its own screenshot in `docs/screenshots`.

## Requirements

- Ubuntu (other Linux systems should work)
- Qt 6.8.3 with the modules Qt Quick, Qt Quick Controls, Qt Quick Test, Qt Test, Qt Network,
  Qt SQL, Qt Concurrent and Qt Linguist Tools. The build stops with an error for any other Qt
  version.
- GCC 15 or another compiler with C++23 support (`std::print`)
- CMake 3.21 or newer and Ninja
- For the scripts: `xvfb` and `imagemagick`

## Quick start

```bash
git clone <repository-url>
cd QtQmlTutorialCpp
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug
ctest --preset debug
./build/debug/bin/lesson_01_first_window
```

`CMAKE_PREFIX_PATH` is the folder of your Qt installation. It is never stored in the
repository. See [docs/GUIDE.md](docs/GUIDE.md) for setup, debugging and the scripts, and
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the layers and the rules between them.

## Lessons

Every lesson has a text file named `<topic>_example.md` that shows the goal, a screenshot,
how to run it, the explanation, the full source and a reference. Lessons do not depend on each
other, so you can read them in any order. Code that several lessons share is in `common/`.

| No. | Topic | Text |
| --- | --- | --- |
| 01 | First window | [first_window_example.md](lessons/01_first_window/first_window_example.md) |
| 02 | Properties and bindings | [properties_and_bindings_example.md](lessons/02_properties_and_bindings/properties_and_bindings_example.md) |
| 03 | Layouts and controls | [layouts_and_controls_example.md](lessons/03_layouts_and_controls/layouts_and_controls_example.md) |
| 04 | Navigation and dialogs | [navigation_and_dialogs_example.md](lessons/04_navigation_and_dialogs/navigation_and_dialogs_example.md) |
| 05 | States and animations | [states_and_animations_example.md](lessons/05_states_and_animations/states_and_animations_example.md) |
| 06 | Custom drawing | [custom_drawing_example.md](lessons/06_custom_drawing/custom_drawing_example.md) |
| 07 | Keyboard and accessibility | [keyboard_and_accessibility_example.md](lessons/07_keyboard_and_accessibility/keyboard_and_accessibility_example.md) |
| 08 | Translations | [translations_example.md](lessons/08_translations/translations_example.md) |
| 09 | The C++ / QML bridge | [cpp_qml_bridge_example.md](lessons/09_cpp_qml_bridge/cpp_qml_bridge_example.md) |
| 10 | Models and views | [models_and_views_example.md](lessons/10_models_and_views/models_and_views_example.md) |
| 11 | MVC and MVVM | [mvc_and_mvvm_example.md](lessons/11_mvc_and_mvvm/mvc_and_mvvm_example.md) |
| 12 | QML modules and components | [qml_modules_and_components_example.md](lessons/12_qml_modules_and_components/qml_modules_and_components_example.md) |
| 13 | Plugins | [plugins_example.md](lessons/13_plugins/plugins_example.md) |
| 14 | Saving data | [saving_data_example.md](lessons/14_saving_data/saving_data_example.md) |
| 15 | Logging and debugging | [logging_and_debugging_example.md](lessons/15_logging_and_debugging/logging_and_debugging_example.md) |
| 16 | Threads and stop tokens | [threads_and_stop_tokens_example.md](lessons/16_threads_and_stop_tokens/threads_and_stop_tokens_example.md) |
| 17 | Async tasks | [async_tasks_example.md](lessons/17_async_tasks/async_tasks_example.md) |
| 18 | Sanitizers | [sanitizers_example.md](lessons/18_sanitizers/sanitizers_example.md) |
| 19 | Real-time chart | [realtime_chart_example.md](lessons/19_realtime_chart/realtime_chart_example.md) |
| 20 | Local networking | [local_networking_example.md](lessons/20_local_networking/local_networking_example.md) |
| 21 | REST client | [rest_client_example.md](lessons/21_rest_client/rest_client_example.md) |
| 22 | Dashboard app | [dashboard_example.md](lessons/22_dashboard/dashboard_example.md) |
| 23 | Themes | [themes_example.md](lessons/23_themes/themes_example.md) |

Lesson 19 and lesson 22 run threads in soft real time on a desktop system. They measure what
they lose and promise nothing more.

## Package

The dashboard of lesson 22 can be built as a Debian package that carries the Qt 6.8.3
libraries it needs. See [docs/PACKAGING.md](docs/PACKAGING.md).

## Add a lesson

```bash
scripts/new_lesson.sh 24 my_topic
```

This creates a lesson that builds and passes a test. Run CMake again and the lesson is part
of the build. See [docs/GUIDE.md](docs/GUIDE.md).

## License

The code and text of this repository are licensed under the [MIT License](LICENSE).

Qt has its own licenses. The MIT license covers only the code in this repository, not Qt.
This tutorial uses only Qt modules available under the LGPLv3. If you distribute a program
built with Qt, you must follow the Qt license terms. See <https://www.qt.io/licensing/>.
