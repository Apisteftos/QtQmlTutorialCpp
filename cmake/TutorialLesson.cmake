include_guard(GLOBAL)

# Compiler warnings for every target of this repository.
function(tutorial_warnings target)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(TUTORIAL_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

# Environment that lets Qt programs run without a display.
set(TUTORIAL_HEADLESS_ENV
    "QT_QPA_PLATFORM=offscreen"
    "QT_QUICK_BACKEND=software"
    "QT_QUICK_CONTROLS_STYLE=Basic")

# A Qt-free test program run by CTest.
function(tutorial_add_core_test test_name source)
    add_executable(${test_name} ${source})
    target_link_libraries(${test_name} PRIVATE ${ARGN})
    tutorial_warnings(${test_name})
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES LABELS core)
endfunction()

# Declares one lesson. Call it from lessons/NN_topic/CMakeLists.txt.
#
#   URI              QML module name, for example Lesson01
#   CORE_SOURCES     plain C++23 files, no Qt (static library)
#   BACKEND_SOURCES  QObject classes for QML (part of the QML module)
#   QML_FILES        QML files, all stored at the root of the module
#   TS_FILES         Qt Linguist translation files (compiled into the module)
#   CORE_TESTS       Qt-free test programs
#   BACKEND_TESTS    Qt Test programs
#   QML_TEST_DIR     folder with tst_*.qml files for Qt Quick Test
#   LINK_LIBRARIES   extra libraries, for example Qt6::Sql
#
# Targets: lesson_<dir> (the app), lesson_<dir>_qml (the module) and
# lesson_<dir>_core (the plain C++ library, if there is one).
function(tutorial_lesson)
    cmake_parse_arguments(PARSE_ARGV 0 L ""
        "URI;QML_TEST_DIR"
        "CORE_SOURCES;BACKEND_SOURCES;QML_FILES;TS_FILES;CORE_TESTS;BACKEND_TESTS;LINK_LIBRARIES")

    get_filename_component(dir "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
    set(app lesson_${dir})
    set(module ${app}_qml)
    set(core ${app}_core)
    set(libs "")

    if(L_CORE_SOURCES)
        add_library(${core} STATIC ${L_CORE_SOURCES})
        target_include_directories(${core} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(${core} PUBLIC tutorial_core)
        tutorial_warnings(${core})
        list(APPEND libs ${core})
    endif()

    # Every QML file is stored at the module root, so Main.qml is just "Main".
    foreach(file IN LISTS L_QML_FILES)
        get_filename_component(file_name "${file}" NAME)
        set_source_files_properties("${file}" PROPERTIES QT_RESOURCE_ALIAS "${file_name}")
    endforeach()

    qt_add_qml_module(${module}
        STATIC
        URI ${L_URI}
        VERSION 1.0
        DEPENDENCIES QtQuick
        SOURCES ${L_BACKEND_SOURCES}
        QML_FILES ${L_QML_FILES})
    # The generated registration code includes headers by their file name only,
    # so the backend folder must be on the include path too.
    target_include_directories(${module}
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
        PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/backend")
    target_link_libraries(${module} PUBLIC Qt6::Quick ${libs} ${L_LINK_LIBRARIES})
    tutorial_warnings(${module})

    if(L_TS_FILES)
        qt_add_translations(${module} TS_FILES ${L_TS_FILES} RESOURCE_PREFIX /i18n)
    endif()

    set(qml_libs ${module} ${module}plugin tutorial_ui tutorial_uiplugin)

    qt_add_executable(${app} main.cpp)
    target_link_libraries(${app} PRIVATE ${qml_libs})
    set_target_properties(${app} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    tutorial_warnings(${app})

    # The app must start, load its QML without messages and exit by itself.
    add_test(NAME ${dir}_smoke COMMAND ${app})
    set_tests_properties(${dir}_smoke PROPERTIES
        LABELS smoke
        ENVIRONMENT "${TUTORIAL_HEADLESS_ENV};TUTORIAL_QUIT_AFTER_MS=600"
        FAIL_REGULAR_EXPRESSION "[Ww]arning;[Ee]rror;[Cc]annot;[Uu]nable;[Ff]ailed")

    foreach(source IN LISTS L_CORE_TESTS)
        get_filename_component(test_base "${source}" NAME_WE)
        tutorial_add_core_test(${dir}_${test_base} "${source}" ${core})
    endforeach()

    foreach(source IN LISTS L_BACKEND_TESTS)
        get_filename_component(test_base "${source}" NAME_WE)
        qt_add_executable(${dir}_${test_base} "${source}")
        target_link_libraries(${dir}_${test_base} PRIVATE Qt6::Test ${module} ${libs})
        tutorial_warnings(${dir}_${test_base})
        add_test(NAME ${dir}_${test_base} COMMAND ${dir}_${test_base})
        set_tests_properties(${dir}_${test_base} PROPERTIES
            LABELS backend ENVIRONMENT "${TUTORIAL_HEADLESS_ENV}")
    endforeach()

    if(L_QML_TEST_DIR)
        set(qml_test ${dir}_qml_test)
        qt_add_executable(${qml_test} "${CMAKE_SOURCE_DIR}/cmake/quick_test_main.cpp")
        target_compile_definitions(${qml_test} PRIVATE
            QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/${L_QML_TEST_DIR}")
        target_link_libraries(${qml_test} PRIVATE Qt6::QuickTest ${qml_libs})
        add_test(NAME ${qml_test} COMMAND ${qml_test})
        set_tests_properties(${qml_test} PROPERTIES
            LABELS qml ENVIRONMENT "${TUTORIAL_HEADLESS_ENV}")
    endif()
endfunction()
