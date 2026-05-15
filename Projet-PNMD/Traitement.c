//
// Created by enzoa on 30/03/2026.
//

#include "Traitement.h"
//#include "display.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

#define VALEUR 50

double bufferTraitement[VALEUR];
int indx = 0;
int count = 0;
double sum = 0;

double moyenne_glissante(double new_value) {

  if (count < VALEUR) {
    // phase de remplissage
    bufferTraitement[indx] = new_value;
    sum += new_value;

    indx = (indx + 1) % VALEUR;
    count++;

    return sum / count;
  } else {
    sum -= bufferTraitement[indx];
    bufferTraitement[indx] = new_value;
    sum += new_value;

    indx = (indx + 1) % VALEUR;

    return sum / VALEUR;
  }
}