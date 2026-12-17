cmake_minimum_required(VERSION 3.20)
project(genosc VERSION 0.7.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(genosc 
    src/main.cpp
    src/lexer/dfa.cpp
    src/lexer/scanner.cpp
    src/lexer/token.cpp
    src/parser/parser.cpp
    src/parser/ast.cpp
    src/sema/sema.cpp
)
target_include_directories(genosc PRIVATE include)
target_compile_options(genosc PRIVATE -Wall -Wextra -Wpedantic)

