
cmake_minimum_required(VERSION 3.16)

project(
    SIEVE
    VERSION 0.1.0
    DESCRIPTION "Extensible Git Repository Security Scanner"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(sieve
    src/cli/main.cpp
)

target_include_directories(sieve PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(sieve PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()
