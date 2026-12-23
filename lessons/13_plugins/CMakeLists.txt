tutorial_lesson(
    URI Lesson13
    BACKEND_SOURCES backend/plugin_manager.cpp backend/plugin_manager.hpp
    QML_FILES qml/Main.qml
    BACKEND_TESTS tests/plugin_manager_test.cpp
    QML_TEST_DIR tests)

# The plugins are separate shared libraries. They are written to one folder
# that the program searches. The host knows only the interface.
set(plugin_dir "${CMAKE_BINARY_DIR}/plugins/lesson13")

foreach(plugin IN ITEMS uppercase reverse)
    set(target lesson_13_${plugin}_plugin)
    qt_add_plugin(${target})
    target_sources(${target} PRIVATE
        plugins/${plugin}/${plugin}_filter.cpp plugins/${plugin}/${plugin}_filter.hpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${target} PRIVATE Qt6::Core)
    tutorial_warnings(${target})
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME ${plugin}_filter
        LIBRARY_OUTPUT_DIRECTORY "${plugin_dir}")
    set(plugin_targets ${plugin_targets} ${target})
endforeach()

# Build the plugins together with everything that uses them.
foreach(target IN ITEMS lesson_13_plugins 13_plugins_plugin_manager_test 13_plugins_qml_test)
    add_dependencies(${target} ${plugin_targets})
endforeach()
foreach(test IN ITEMS 13_plugins_smoke 13_plugins_plugin_manager_test 13_plugins_qml_test)
    set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT "TUTORIAL_PLUGIN_DIR=${plugin_dir}")
endforeach()
