//
// Created by enzoa on 30/03/2026.
//

#include "Traitement.h"
#include "display.h"
#include <SDL.h>
#include <math.h>
#include <stdio.h>
#include <SDL_ttf.h>
#include <time.h>

#define VALEUR 50

double buffer[VALEUR];
int index = 0;
int count = 0;
double sum = 0;

double moyenne_glissante(double new_value) {

    if (count < VALEUR) {
        // phase de remplissage
        buffer[index] = new_value;
        sum += new_value;

        index = (index + 1) % VALEUR;
        count++;

        return sum / count;
    } else {
        sum -= buffer[index];
        buffer[index] = new_value;
        sum += new_value;

        index = (index + 1) % VALEUR;

        return sum / VALEUR;
    }
}