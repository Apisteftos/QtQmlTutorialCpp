tutorial_lesson(
    URI Lesson16
    CORE_SOURCES core/prime_search.cpp core/prime_search.hpp
    BACKEND_SOURCES backend/prime_view_model.cpp backend/prime_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/prime_search_test.cpp
    BACKEND_TESTS tests/prime_view_model_test.cpp
    QML_TEST_DIR tests)
