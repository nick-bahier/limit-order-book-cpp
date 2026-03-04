cmake_minimum_required(VERSION 3.20)
project(FINAL_CPP_PROJECT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_executable(final_cpp_project
    src/main.cpp
    src/order_book.cpp
    src/matching_engine.cpp
)

target_include_directories(final_cpp_project PRIVATE include)

add_executable(order_book_tests
    tests/basic_tests.cpp
    src/order_book.cpp
    src/matching_engine.cpp
)

target_include_directories(order_book_tests PRIVATE include)

add_executable(order_book_benchmark
    benchmark/benchmark.cpp
    src/order_book.cpp
    src/matching_engine.cpp
)

target_include_directories(order_book_benchmark PRIVATE include)
