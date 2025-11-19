include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/releases/download/v1.16.0/googletest-1.16.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    FIND_PACKAGE_ARGS NAMES GTest
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

set(RESOURCES_DIR "${CMAKE_SOURCE_DIR}/tests/resources")

add_executable(test_hamming test_hamming.cpp)
target_link_libraries(test_hamming
    PRIVATE
        HamArc_lib
        GTest::gtest
        GTest::gtest_main
)
gtest_discover_tests(test_hamming)

add_executable(test_io test_io.cpp)
target_link_libraries(test_io
    PRIVATE
        HamArc_lib
        GTest::gtest
        GTest::gtest_main
)
gtest_discover_tests(test_io)

add_executable(test_archive_basic test_archive_basic.cpp)
target_link_libraries(test_archive_basic
    PRIVATE
        HamArc_lib
        GTest::gtest
        GTest::gtest_main
)
gtest_discover_tests(test_archive_basic)

add_executable(test_archive_advanced test_archive_advanced.cpp)
target_link_libraries(test_archive_advanced
    PRIVATE
        HamArc_lib
        GTest::gtest
        GTest::gtest_main
)
gtest_discover_tests(test_archive_advanced)

add_executable(test_integration test_integration.cpp)
target_link_libraries(test_integration
    PRIVATE
        HamArc_lib
        GTest::gtest
        GTest::gtest_main
)
gtest_discover_tests(test_integration)

add_executable(hamarc_tests test_archiver.cpp)
target_link_libraries(hamarc_tests
    PRIVATE
        GTest::gtest
        GTest::gtest_main
)
target_compile_definitions(hamarc_tests
    PRIVATE
        RESOURCES_DIR="${RESOURCES_DIR}"
        HAMARC_EXE_PATH="$<TARGET_FILE:hamarc>"
)
add_dependencies(hamarc_tests hamarc)
gtest_discover_tests(hamarc_tests)