cmake_minimum_required(VERSION 3.20)
project(Projet-PMND C)

set(CMAKE_C_STANDARD 99)

# Recherche des packages pour l'affichage graphique
find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_ttf REQUIRED CONFIG)

# Liste exacte et propre de nos fichiers sources actuels
add_executable(Projet-PMND 
        main.c
        Serie.c
        Serie.h
        controller.c
        controller.h
        model.c
        model.h
        view.c
        view.h
        display2.c
        display2.h
        port_detection.c
        port_detection.h

)

# Liaison avec les bibliothèques (SDL2, Textes et Maths avec 'm')
target_link_libraries(Projet-PMND PRIVATE SDL2::SDL2 SDL2::SDL2main SDL2_ttf::SDL2_ttf m)