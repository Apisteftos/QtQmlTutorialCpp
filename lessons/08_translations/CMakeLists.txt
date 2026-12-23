tutorial_lesson(
    URI Lesson08
    BACKEND_SOURCES backend/language_manager.cpp backend/language_manager.hpp
    QML_FILES qml/Main.qml
    TS_FILES translations/lesson08_en.ts translations/lesson08_de.ts translations/lesson08_el.ts
    BACKEND_TESTS tests/language_manager_test.cpp
    QML_TEST_DIR tests)
