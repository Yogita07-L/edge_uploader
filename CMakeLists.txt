cmake_minimum_required(VERSION 3.16)

project(edge_uploader)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(
    edge_uploader
    src/main.cpp
    src/file_watcher.cpp
    src/uploader.cpp
)

target_include_directories(edge_uploader
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

find_package(CURL REQUIRED)
target_link_libraries(edge_uploader CURL::libcurl)