



#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <SDL2/SDL_ttf.h>
#include "display.h"
#include "Serie.h"
#include "display-2.h"
#include "serie-linux.h"
#include <pthread.h>
#include "time.h"
#include <unistd.h>
#include <stdlib.h>
#include <unistd.h>

#define WIDTH 1920
#define HEIGHT 1080
#define N 500
#define TAILLE_BUFFER 10024

pthread_mutex_t cadenas = PTHREAD_MUTEX_INITIALIZER; 
pthread_cond_t beeper1  = PTHREAD_COND_INITIALIZER; // Pour réveiller la STM32
pthread_cond_t beeper2  = PTHREAD_COND_INITIALIZER; // Pour réveiller le PC

int buffer[TAILLE_BUFFER];
int nb_elements = 0;

// LE PRODUCTEUR (STM32) 
void *acquisition_stm32(void *arg) {
    int position_ecriture = 0;
    init_liaison_serie() ;
    
    while(1) {
        pthread_mutex_lock(&cadenas);

        while (nb_elements == TAILLE_BUFFER) {
            pthread_cond_wait(&beeper1, &cadenas);
        }

        buffer[position_ecriture] = lecture_liaison_serie() ;
        position_ecriture = (position_ecriture + 1) % TAILLE_BUFFER;
        nb_elements++;
        
        pthread_cond_signal(&beeper2);
        pthread_mutex_unlock(&cadenas);
        
        usleep(1); // 10 ms pourra être mucroseconde
    }
    return NULL;
}
void *affichage_pc(void *arg) {
    int position_lecture = 0;
    int valeur_lue = 0;
    
    while(1) {
        pthread_mutex_lock(&cadenas);

        while (nb_elements == 0) {
            pthread_cond_wait(&beeper2, &cadenas);
        }

        valeur_lue = buffer[position_lecture];
        position_lecture = (position_lecture + 1) % TAILLE_BUFFER;
        nb_elements--;
        
        pthread_cond_signal(&beeper1);
        pthread_mutex_unlock(&cadenas);
        
        // Hors de la zone critique : on prend le temps d'afficher
        printf("[SDL] Valeur lue : %d mV (Elements en attente : %d)\n", valeur_lue, nb_elements); // à remplacer par la fonction d'affichage ...
        usleep(16000); // 16 ms (60 FPS)
    }
    return NULL;
}



int main(int argc, char *argv[]) {
    display(); // display-2.c entry point
    return 0 ;
}