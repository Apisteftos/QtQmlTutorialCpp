tutorial_lesson(
    URI Lesson17
    CORE_SOURCES core/prime_count.cpp core/prime_count.hpp
    BACKEND_SOURCES backend/count_view_model.cpp backend/count_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/prime_count_test.cpp
    BACKEND_TESTS tests/count_view_model_test.cpp
    LINK_LIBRARIES Qt6::Concurrent
    QML_TEST_DIR tests)
