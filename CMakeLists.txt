cmake_minimum_required(VERSION 3.14)
project(json-config-manager VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_library(configmanager
    src/config_manager.cpp
)
target_include_directories(configmanager PUBLIC include)
add_executable(demo src/main.cpp)
target_link_libraries(demo PRIVATE configmanager)
find_package(Threads REQUIRED)
target_link_libraries(configmanager PUBLIC Threads::Threads)
file(COPY config DESTINATION ${CMAKE_BINARY_DIR})
