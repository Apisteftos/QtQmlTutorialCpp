tutorial_lesson(
    URI Lesson21
    CORE_SOURCES core/http_message.cpp core/http_message.hpp
    BACKEND_SOURCES
        backend/book_api.cpp backend/book_api.hpp
        backend/rest_view_model.cpp backend/rest_view_model.hpp
        backend/stub_server.cpp backend/stub_server.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/http_message_test.cpp
    BACKEND_TESTS tests/rest_test.cpp
    QML_TEST_DIR tests
    LINK_LIBRARIES Qt6::Network)
