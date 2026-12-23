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

All user interfaces use QML. No Qt Widgets, no third-party libraries, and only Qt modules
that are available under the LGPLv3.

## Screenshots

| Lesson | Screenshot |
| --- | --- |
| 01 First window | <img src="docs/screenshots/01_first_window.png" width="420" alt="First window"> |
| 02 Properties and bindings | <img src="docs/screenshots/02_properties_and_bindings.png" width="420" alt="Properties and bindings"> |
| 03 Layouts and controls | <img src="docs/screenshots/03_layouts_and_controls.png" width="420" alt="Layouts and controls"> |
| 04 Navigation and dialogs | <img src="docs/screenshots/04_navigation_and_dialogs.png" width="420" alt="Navigation and dialogs"> |
| 05 States and animations | <img src="docs/screenshots/05_states_and_animations.png" width="420" alt="States and animations"> |
| 06 Custom drawing | <img src="docs/screenshots/06_custom_drawing.png" width="420" alt="Custom drawing"> |
| 07 Keyboard and accessibility | <img src="docs/screenshots/07_keyboard_and_accessibility.png" width="420" alt="Keyboard and accessibility"> |
| 08 Translations | <img src="docs/screenshots/08_translations.png" width="420" alt="Translations"> |
| 09 The C++ / QML bridge | <img src="docs/screenshots/09_cpp_qml_bridge.png" width="420" alt="The C++ / QML bridge"> |
| 10 Models and views | <img src="docs/screenshots/10_models_and_views.png" width="420" alt="Models and views"> |
| 11 MVC and MVVM | <img src="docs/screenshots/11_mvc_and_mvvm.png" width="420" alt="MVC and MVVM"> |
| 12 QML modules and components | <img src="docs/screenshots/12_qml_modules_and_components.png" width="420" alt="QML modules and components"> |
| 13 Plugins | <img src="docs/screenshots/13_plugins.png" width="420" alt="Plugins"> |
| 14 Saving data | <img src="docs/screenshots/14_saving_data.png" width="420" alt="Saving data"> |
| 15 Logging and debugging | <img src="docs/screenshots/15_logging_and_debugging.png" width="420" alt="Logging and debugging"> |
| 16 Threads and stop tokens | <img src="docs/screenshots/16_threads_and_stop_tokens.png" width="420" alt="Threads and stop tokens"> |
| 17 Async tasks | <img src="docs/screenshots/17_async_tasks.png" width="420" alt="Async tasks"> |
| 18 Sanitizers | <img src="docs/screenshots/18_sanitizers.png" width="420" alt="Sanitizers"> |
| 19 Real-time chart | <img src="docs/screenshots/19_realtime_chart.png" width="420" alt="Real-time chart"> |
| 20 Local networking | <img src="docs/screenshots/20_local_networking.png" width="420" alt="Local networking"> |
| 21 REST client | <img src="docs/screenshots/21_rest_client.png" width="420" alt="REST client"> |
| 22 Dashboard app | <img src="docs/screenshots/22_dashboard.png" width="420" alt="Dashboard app"> |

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

Lesson 19 and lesson 22 run threads in soft real time on a desktop system. They measure what
they lose and promise nothing more.

## Package

The dashboard of lesson 22 can be built as a Debian package that carries the Qt 6.8.3
libraries it needs. See [docs/PACKAGING.md](docs/PACKAGING.md).

## Add a lesson

```bash
scripts/new_lesson.sh 23 my_topic
```

This creates a lesson that builds and passes a test. Run CMake again and the lesson is part
of the build. See [docs/GUIDE.md](docs/GUIDE.md).

## License

The code and text of this repository are licensed under the [MIT License](LICENSE).

Qt has its own licenses. The MIT license covers only the code in this repository, not Qt.
This tutorial uses only Qt modules available under the LGPLv3. If you distribute a program
built with Qt, you must follow the Qt license terms. See <https://www.qt.io/licensing/>.
