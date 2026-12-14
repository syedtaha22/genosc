cmake_minimum_required(VERSION 3.20)
project(genosc VERSION 0.7.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(genosc src/main.cpp)
target_compile_options(genosc PRIVATE -Wall -Wextra -Wpedantic)

