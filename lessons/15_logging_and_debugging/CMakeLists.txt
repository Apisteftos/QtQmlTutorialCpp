tutorial_lesson(
    URI Lesson15
    BACKEND_SOURCES backend/log_center.cpp backend/log_center.hpp
                    backend/processor.cpp backend/processor.hpp
    QML_FILES qml/Main.qml
    BACKEND_TESTS tests/logging_test.cpp
    QML_TEST_DIR tests)

# QT_QML_DEBUG lets the QML debugger and the QML profiler connect. It only has
# an effect when the program is started with -qmljsdebugger=..., so it is
# limited to debug builds here.
target_compile_definitions(lesson_15_logging_and_debugging PRIVATE
    $<$<CONFIG:Debug>:QT_QML_DEBUG>)
