find_package(GTest CONFIG REQUIRED)

set(TEST_SOURCES
    test_bar.cpp
    test_broker.cpp
    test_stats.cpp
    test_thread_pool.cpp
)

add_executable(backtest_tests ${TEST_SOURCES})

target_include_directories(backtest_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/strategies
)

target_link_libraries(backtest_tests PRIVATE
    backtest_core
    GTest::gtest
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(backtest_tests)

# -----------------------------------------------------------------------
# ベンチマーク用実行ファイル（DISABLED_テストとして実行）
# -----------------------------------------------------------------------
add_executable(backtest_perf test_perf.cpp)

target_include_directories(backtest_perf PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/strategies
)

target_link_libraries(backtest_perf PRIVATE
    backtest_core
    GTest::gtest
    GTest::gtest_main
)
