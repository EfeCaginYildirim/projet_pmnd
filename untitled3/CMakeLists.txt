cmake_minimum_required(VERSION 3.20)
project(untitled3 C)

set(CMAKE_C_STANDARD 99)

find_package(SDL2 CONFIG REQUIRED)

add_executable(untitled3 main.c
        main.c)

target_link_libraries(untitled3 PRIVATE SDL2::SDL2 SDL2::SDL2main)



