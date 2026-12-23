tutorial_lesson(
    URI Lesson09
    CORE_SOURCES core/sensor.cpp core/sensor.hpp
    BACKEND_SOURCES backend/sensor_view_model.cpp backend/sensor_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/sensor_test.cpp
    BACKEND_TESTS tests/sensor_view_model_test.cpp
    QML_TEST_DIR tests)
