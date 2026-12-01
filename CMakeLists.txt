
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

# Core library
add_library(sieve_core STATIC
    src/models/File.cpp
    src/models/SecurityFinding.cpp
    src/models/Repository.cpp
    src/models/ScanResult.cpp

    src/core/ScanEngine.cpp

    src/git/GitManager.cpp

    src/scanners/PasswordScanner.cpp
    src/scanners/SecretScanner.cpp
    src/scanners/ConfigScanner.cpp
    src/scanners/EntropyScanner.cpp
)

target_include_directories(sieve_core PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

# CLI application
add_executable(sieve
    src/cli/main.cpp
)

target_link_libraries(sieve PRIVATE
    sieve_core
)

# GUI application
option(SIEVE_BUILD_GUI "Build SIEVE desktop GUI" OFF)

if(SIEVE_BUILD_GUI)

    find_package(Qt6 REQUIRED COMPONENTS
        Widgets
        Concurrent
    )

    add_executable(sieve_gui
        src/gui/main.cpp
        src/gui/MainWindow.cpp
    )

    target_link_libraries(sieve_gui PRIVATE
        sieve_core
        Qt6::Widgets
        Qt6::Concurrent
    )

endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")

    target_compile_options(sieve_core PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    target_compile_options(sieve PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

endif()
