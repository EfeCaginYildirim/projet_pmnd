#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "serie-linux.h"
#include "display-2.h"

#define TAILLE_BUFFER 1000000  // ~1 million de samples → large marge pour avoir le temps de lire ou meme d'ecrire dans le csv
#define SAMPLE_RATE_HZ 1000    // 1000 Hz = 1 ms entre chaque sample , depend de la vitesse du microcontroleur
                               // À ajuster selon ta STM32 réelle

// ─────────────────────────────────────────────
// Buffer circulaire SANS consommation
// Le producteur écrit, le lecteur lit en absolu pour l'instant
// ─────────────────────────────────────────────
volatile int  g_buffer[TAILLE_BUFFER];
volatile long g_write_index = 0;   // index absolu (ne revient jamais à 0)

pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

double g_sample_rate = SAMPLE_RATE_HZ;  // modifiable à chaud si besoin

// ─── Producteur : acquisition série ───
void *acquisition_stm32(void *arg) {
    init_liaison_serie();

    while (1) {
        int val = lecture_liaison_serie();

        pthread_mutex_lock(&g_mutex);
        g_buffer[g_write_index % TAILLE_BUFFER] = val;
        g_write_index++;
        pthread_mutex_unlock(&g_mutex);

        // Pas de usleep(1) — laisse la STM32 cadencer via la liaison série
        // Si tu veux cadencer côté PC : usleep(1000000 / SAMPLE_RATE_HZ);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    pthread_t thread_acq;
    pthread_create(&thread_acq, NULL, acquisition_stm32, NULL);
    pthread_detach(thread_acq);

    display();   // boucle principale SDL dans display-2.c
    return 0;
}
