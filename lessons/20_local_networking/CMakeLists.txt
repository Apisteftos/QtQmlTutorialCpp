tutorial_lesson(
    URI Lesson20
    CORE_SOURCES core/line_framer.cpp core/line_framer.hpp
    BACKEND_SOURCES
        backend/line_client.cpp backend/line_client.hpp
        backend/line_server.cpp backend/line_server.hpp
        backend/network_view_model.cpp backend/network_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/line_framer_test.cpp
    BACKEND_TESTS tests/network_test.cpp
    QML_TEST_DIR tests
    LINK_LIBRARIES Qt6::Network)
