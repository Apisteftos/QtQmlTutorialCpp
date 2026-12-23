tutorial_lesson(
    URI Lesson19
    CORE_SOURCES core/history.hpp core/sample_producer.cpp core/sample_producer.hpp
    BACKEND_SOURCES
        backend/line_chart.cpp backend/line_chart.hpp
        backend/signal_view_model.cpp backend/signal_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/sample_producer_test.cpp
    BACKEND_TESTS tests/signal_view_model_test.cpp
    QML_TEST_DIR tests)
