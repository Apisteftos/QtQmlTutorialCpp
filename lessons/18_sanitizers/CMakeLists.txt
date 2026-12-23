tutorial_lesson(
    URI Lesson18
    BACKEND_SOURCES backend/build_info.cpp backend/build_info.hpp
    QML_FILES qml/Main.qml
    BACKEND_TESTS tests/build_info_test.cpp
    QML_TEST_DIR tests)

# ---------------------------------------------------------------------------
# The broken programs. They contain real bugs, so they are never part of a
# normal build, a release or a package. Switch them on for a sanitizer build:
#
#   cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON     (the asan/ programs)
#   cmake --preset tsan -DBUILD_SANITIZER_DEMOS=ON     (the tsan/ programs)
#
# AddressSanitizer and ThreadSanitizer can not work in the same program, so each
# has its own build folder, and each build contains only its own demos.
# ---------------------------------------------------------------------------
if(BUILD_SANITIZER_DEMOS)
    if(CMAKE_BUILD_TYPE MATCHES "^(Release|MinSizeRel)$")
        message(FATAL_ERROR "BUILD_SANITIZER_DEMOS builds programs with bugs. Not in a release.")
    endif()
    if(TUTORIAL_SANITIZER STREQUAL "address")
        set(demo_group asan)
    elseif(TUTORIAL_SANITIZER STREQUAL "thread")
        set(demo_group tsan)
    else()
        message(FATAL_ERROR
            "BUILD_SANITIZER_DEMOS needs a sanitizer build: use the asan or the tsan preset.")
    endif()
    message(STATUS "Lesson 18: building the ${demo_group} demos (broken and fixed)")

    # name, regular expression that the report of the broken version must match
    function(sanitizer_demo problem report)
        foreach(kind IN ITEMS broken fixed)
            set(target demo_${problem}_${kind})
            add_executable(${target} ${demo_group}/${problem}/${problem}_${kind}.cpp)
            # Plain code, no optimization: the report should point at the bug, not at the optimizer.
            target_compile_options(${target} PRIVATE -O0 -g)
            target_link_libraries(${target} PRIVATE Threads::Threads)
            if(problem STREQUAL "dangling_qobject")
                target_link_libraries(${target} PRIVATE Qt6::Core)
            endif()
            tutorial_warnings(${target})
            set_target_properties(${target} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/sanitizer_demos")
        endforeach()

        # The broken version must produce the report. The fixed one must be clean and exit with 0.
        add_test(NAME 18_${problem}_broken COMMAND demo_${problem}_broken)
        set_tests_properties(18_${problem}_broken PROPERTIES
            LABELS sanitizer PASS_REGULAR_EXPRESSION "${report}")
        add_test(NAME 18_${problem}_fixed COMMAND demo_${problem}_fixed)
        set_tests_properties(18_${problem}_fixed PROPERTIES
            LABELS sanitizer FAIL_REGULAR_EXPRESSION "Sanitizer")
    endfunction()

    if(demo_group STREQUAL "asan")
        sanitizer_demo(heap_buffer_overflow "ERROR: AddressSanitizer: heap-buffer-overflow")
    endif()
    if(demo_group STREQUAL "asan")
        sanitizer_demo(use_after_free "ERROR: AddressSanitizer: heap-use-after-free")
    endif()
    if(demo_group STREQUAL "asan")
        sanitizer_demo(use_after_scope "ERROR: AddressSanitizer: stack-use-after-scope")
    endif()
    if(demo_group STREQUAL "asan")
        sanitizer_demo(memory_leak "ERROR: LeakSanitizer: detected memory leaks")
    endif()
    if(demo_group STREQUAL "asan")
        sanitizer_demo(dangling_qobject "ERROR: AddressSanitizer: heap-use-after-free")
    endif()
    if(demo_group STREQUAL "tsan")
        sanitizer_demo(data_race "WARNING: ThreadSanitizer: data race")
    endif()
    if(demo_group STREQUAL "tsan")
        sanitizer_demo(lock_order_inversion "WARNING: ThreadSanitizer: lock-order-inversion")
    endif()
endif()

target_compile_definitions(lesson_18_sanitizers_qml PRIVATE
    TUTORIAL_SANITIZER_DEMOS=$<BOOL:${BUILD_SANITIZER_DEMOS}>)
