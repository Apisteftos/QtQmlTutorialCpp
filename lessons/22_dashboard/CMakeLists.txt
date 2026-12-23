tutorial_lesson(
    URI Lesson22
    CORE_SOURCES
        core/alarm.hpp
        core/report.cpp core/report.hpp
        core/sensor_source.cpp core/sensor_source.hpp
    BACKEND_SOURCES
        backend/dashboard_view_model.cpp backend/dashboard_view_model.hpp
        backend/sensor_model.cpp backend/sensor_model.hpp
        backend/sparkline.cpp backend/sparkline.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/dashboard_core_test.cpp
    BACKEND_TESTS tests/dashboard_test.cpp
    QML_TEST_DIR tests
    LINK_LIBRARIES Qt6::Concurrent)
