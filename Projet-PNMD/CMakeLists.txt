cmake_minimum_required(VERSION 3.20)
project(Projet-PMND C)

set(CMAKE_C_STANDARD 99)

find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_ttf REQUIRED CONFIG)


add_executable(Projet-PMND main.c
        main.c
        display.c
        display.h
        Traitement.c
        Traitement.h
        Serie.c
        Serie.h
        display-2.c
        display-2.h
        serie-linux.h
        serie-linux.c)

target_link_libraries(Projet-PMND PRIVATE SDL2::SDL2 SDL2::SDL2main SDL2_ttf::SDL2_ttf m)




