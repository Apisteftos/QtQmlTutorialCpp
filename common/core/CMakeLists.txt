# Plain C++23 helpers. No Qt. Include them as "common/core/<name>.hpp".
add_library(tutorial_core INTERFACE)
target_include_directories(tutorial_core INTERFACE "${CMAKE_SOURCE_DIR}")
target_compile_features(tutorial_core INTERFACE cxx_std_23)
target_link_libraries(tutorial_core INTERFACE Threads::Threads)

tutorial_add_core_test(core_ring_buffer_test tests/ring_buffer_test.cpp tutorial_core)
tutorial_add_core_test(core_worker_test tests/worker_test.cpp tutorial_core)
tutorial_add_core_test(core_stats_test tests/stats_test.cpp tutorial_core)
