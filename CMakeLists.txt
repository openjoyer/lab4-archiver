cmake_minimum_required(VERSION 3.20)
project(HamArc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

set(SOURCES
    src/archive/archive_manager.cpp
    src/hamming/hamming.cpp
    src/io/file_writer.cpp
    src/io/file_reader.cpp
    src/parser/argparser.cpp
)

add_library(HamArc_lib STATIC ${SOURCES})
target_include_directories(HamArc_lib PUBLIC include)

add_executable(hamarc bin/main.cpp)
target_link_libraries(hamarc PRIVATE HamArc_lib)

enable_testing()
add_subdirectory(tests)