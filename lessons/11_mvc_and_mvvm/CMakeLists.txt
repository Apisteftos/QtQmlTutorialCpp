tutorial_lesson(
    URI Lesson11
    CORE_SOURCES core/task_list.cpp core/task_list.hpp
    BACKEND_SOURCES backend/task_model.cpp backend/task_model.hpp
                    backend/task_controller.cpp backend/task_controller.hpp
                    backend/task_view_model.cpp backend/task_view_model.hpp
    QML_FILES qml/Main.qml qml/MvcView.qml qml/MvvmView.qml
    CORE_TESTS tests/task_list_test.cpp
    BACKEND_TESTS tests/mvc_test.cpp tests/mvvm_test.cpp
    QML_TEST_DIR tests)
