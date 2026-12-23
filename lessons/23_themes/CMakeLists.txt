tutorial_lesson(
    URI Lesson23
    CORE_SOURCES core/color.hpp core/themes.cpp core/themes.hpp
    BACKEND_SOURCES backend/theme_manager.cpp backend/theme_manager.hpp
    QML_FILES qml/Main.qml qml/PreviewPane.qml
    CORE_TESTS tests/themes_test.cpp
    BACKEND_TESTS tests/theme_manager_test.cpp
    QML_TEST_DIR tests)
