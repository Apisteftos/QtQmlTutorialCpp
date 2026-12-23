tutorial_lesson(
    URI Lesson10
    CORE_SOURCES core/library.cpp core/library.hpp
    BACKEND_SOURCES backend/book_model.cpp backend/book_model.hpp
                    backend/book_proxy_model.cpp backend/book_proxy_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/library_test.cpp
    BACKEND_TESTS tests/book_model_test.cpp
    QML_TEST_DIR tests)
