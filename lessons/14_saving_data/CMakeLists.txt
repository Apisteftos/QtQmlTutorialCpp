tutorial_lesson(
    URI Lesson14
    CORE_SOURCES core/note.cpp core/note.hpp
    BACKEND_SOURCES backend/json_store.cpp backend/json_store.hpp
                    backend/sqlite_store.cpp backend/sqlite_store.hpp
                    backend/preferences.cpp backend/preferences.hpp
                    backend/notes_view_model.cpp backend/notes_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/note_test.cpp
    BACKEND_TESTS tests/json_store_test.cpp tests/sqlite_store_test.cpp
                  tests/preferences_test.cpp tests/notes_view_model_test.cpp
    LINK_LIBRARIES Qt6::Sql
    QML_TEST_DIR tests)

# The app and the tests never write to the real data folder.
foreach(test IN ITEMS 14_saving_data_smoke 14_saving_data_qml_test)
    set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT "TUTORIAL_DATA_DIR=:temporary:")
endforeach()
