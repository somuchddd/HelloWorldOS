cmake_minimum_required(VERSION 3.16)

project(temperature_monitor C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(monitor
    src/main.c
    src/serial.c
    src/logger.c
)

add_executable(simulator
    simulator/simulator.c
    src/serial.c
)

# Путь к заголовочным файлам
target_include_directories(monitor PRIVATE include)
target_include_directories(simulator PRIVATE include)

# Математическая библиотека для Linux
if(UNIX)
    target_link_libraries(simulator PRIVATE m)
endif()
