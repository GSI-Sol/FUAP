cmake_minimum_required(VERSION 3.20)

project(FUAP
    VERSION 0.1.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(fuap
    src/main.c
)

target_include_directories(fuap PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)