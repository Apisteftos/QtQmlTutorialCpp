# Shared QML module "Tutorial.Ui": theme, button, card, label and a small
# C++ helper for starting an app and for automatic tests.
set(ui_qml_files Theme.qml AppButton.qml AppLabel.qml Card.qml)

foreach(file IN LISTS ui_qml_files)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${file})
endforeach()
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(tutorial_ui
    STATIC
    URI Tutorial.Ui
    VERSION 1.0
    SOURCES app_support.cpp app_support.hpp
    QML_FILES ${ui_qml_files})

target_include_directories(tutorial_ui PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(tutorial_ui PUBLIC Qt6::Quick Qt6::QuickControls2)
tutorial_warnings(tutorial_ui)
