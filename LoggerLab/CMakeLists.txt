cmake_minimum_required(VERSION 3.16)

project(LoggerLab C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Библиотека процессов
add_library(ProcessLibrary STATIC ProcessLibrary/src/process.c)

target_include_directories(ProcessLibrary PUBLIC ProcessLibrary/include)

# Основная программа
add_executable(LoggerLab
    src/main.c
    src/logger.c
    src/timer.c
    src/counter.c
    src/shared_memory.c
)

target_include_directories(LoggerLab PRIVATE include)

target_link_libraries(LoggerLab PRIVATE ProcessLibrary)

if(NOT WIN32)
    find_package(Threads REQUIRED)
    target_link_libraries(LoggerLab PRIVATE Threads::Threads)
endif()
