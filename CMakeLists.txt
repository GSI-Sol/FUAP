cmake_minimum_required(VERSION 3.20)

project(FUAP VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
    )
endif()

# Core functionality
add_library(fuap_core STATIC
    src/renamer.c
)

target_include_directories(fuap_core PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

# Main application
add_executable(fuap
    src/main.c
)

target_link_libraries(fuap PRIVATE fuap_core)

# Testing
include(CTest)

if(BUILD_TESTING)
    add_executable(test_renamer
        tests/test_renamer.c
    )

    target_link_libraries(test_renamer PRIVATE fuap_core)

    add_test(
        NAME renamer_tests
        COMMAND test_renamer
    )
endif()