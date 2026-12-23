# The reusable components are their own QML module with its own name and a
# qmldir file (made by CMake). The lesson module imports it like any other module.
set(component_files
    qml/components/Colors.qml
    qml/components/Badge.qml
    qml/components/Counter.qml
    qml/components/Panel.qml)

foreach(file IN LISTS component_files)
    get_filename_component(file_name "${file}" NAME)
    set_source_files_properties("${file}" PROPERTIES QT_RESOURCE_ALIAS "${file_name}")
endforeach()
set_source_files_properties(qml/components/Colors.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(lesson_12_components
    STATIC
    URI Lesson12.Components
    VERSION 1.0
    DEPENDENCIES QtQuick
    QML_FILES ${component_files})
target_link_libraries(lesson_12_components PUBLIC Qt6::Quick)

tutorial_lesson(
    URI Lesson12
    QML_FILES qml/Main.qml qml/Details.qml
    LINK_LIBRARIES lesson_12_components lesson_12_componentsplugin
    QML_TEST_DIR tests)
