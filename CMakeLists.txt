cmake_minimum_required(VERSION 3.16)
project(hackrf_capture LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_path(HACKRF_INCLUDE_DIR hackrf.h REQUIRED)
find_library(HACKRF_LIBRARY hackrf REQUIRED)

add_executable(hackrf_capture main.cpp)
target_include_directories(hackrf_capture PRIVATE ${HACKRF_INCLUDE_DIR})
target_link_libraries(hackrf_capture PRIVATE ${HACKRF_LIBRARY})
