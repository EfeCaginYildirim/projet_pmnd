cmake_minimum_required(VERSION 3.20)
project(untitled3 C)

set(CMAKE_C_STANDARD 99)

find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_ttf CONFIG REQUIRED)

add_executable(untitled3 main.c
        main.c
        display.c
        display.h
        Traitement.c
        Traitement.h
        Serie.c
        Serie.h)

target_link_libraries(untitled3 PRIVATE SDL2::SDL2 SDL2::SDL2main SDL2_ttf::SDL2_ttf)



