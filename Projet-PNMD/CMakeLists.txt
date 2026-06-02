cmake_minimum_required(VERSION 3.20)
project(Projet-PMND C)

set(CMAKE_C_STANDARD 99)

# Recherche des packages pour l'affichage graphique
find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_ttf REQUIRED CONFIG)

# Liste exacte et propre de nos fichiers sources actuels
add_executable(Projet-PMND 
        main.c
        Traitement.c
        Traitement.h
        Serie.c
        Serie.h
        display-2.c
        display-2.h
        display-3.c
        display-3.h
)

# Liaison avec les bibliothèques (SDL2, Textes et Maths avec 'm')
target_link_libraries(Projet-PMND PRIVATE SDL2::SDL2 SDL2::SDL2main SDL2_ttf::SDL2_ttf m)