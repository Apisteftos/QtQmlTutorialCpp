cmake_minimum_required(VERSION 3.21)

project(QtQmlTutorialCpp
    VERSION 1.0.0
    DESCRIPTION "Qt Quick tutorial with C++23 and QML"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_SANITIZER_DEMOS "Build the deliberately broken programs of lesson 18" OFF)
option(TUTORIAL_WERROR "Treat compiler warnings as errors" OFF)
set(TUTORIAL_SANITIZER "none" CACHE STRING "Sanitizer for the whole build: none, address or thread")
set_property(CACHE TUTORIAL_SANITIZER PROPERTY STRINGS none address thread)

if(TUTORIAL_SANITIZER STREQUAL "address")
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
elseif(TUTORIAL_SANITIZER STREQUAL "thread")
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
elseif(NOT TUTORIAL_SANITIZER STREQUAL "none")
    message(FATAL_ERROR "TUTORIAL_SANITIZER must be none, address or thread")
endif()

# Qt is found once, here. Pass its location with -DCMAKE_PREFIX_PATH=...
find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core Gui Qml Quick QuickControls2 QuickTest Test Network Sql Concurrent LinguistTools)
if(NOT Qt6_VERSION VERSION_EQUAL "6.8.3")
    message(FATAL_ERROR "This tutorial needs Qt 6.8.3, found ${Qt6_VERSION}")
endif()
message(STATUS "Using Qt ${Qt6_VERSION}")

qt_standard_project_setup(REQUIRES 6.8)

# All QML modules are collected here, so tools such as qmllint find them.
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")

find_package(Threads REQUIRED)
enable_testing()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(TutorialLesson)

add_subdirectory(common)

# Every folder in lessons/ with a CMakeLists.txt is a lesson.
file(GLOB lesson_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/lessons/*/CMakeLists.txt")
list(SORT lesson_files)
foreach(lesson_file IN LISTS lesson_files)
    get_filename_component(lesson_dir "${lesson_file}" DIRECTORY)
    add_subdirectory("${lesson_dir}")
endforeach()

# The Debian package of the dashboard (lesson 22). It only adds install rules
# and CPack settings. Nothing is packaged unless you run cpack.
include(PackageDashboard)
