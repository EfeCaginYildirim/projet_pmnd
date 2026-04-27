#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>

#define TAILLE_BUFFER 10024

pthread_mutex_t cadenas = PTHREAD_MUTEX_INITIALIZER; 
pthread_cond_t beeper1  = PTHREAD_COND_INITIALIZER; // Pour réveiller la STM32
pthread_cond_t beeper2  = PTHREAD_COND_INITIALIZER; // Pour réveiller le PC

int buffer[TAILLE_BUFFER];
int nb_elements = 0;

// LE PRODUCTEUR (STM32) 
void *acquisition_stm32(void *arg) {
    int position_ecriture = 0;
    
    while(1) {
        pthread_mutex_lock(&cadenas);

        while (nb_elements == TAILLE_BUFFER) {
            pthread_cond_wait(&beeper1, &cadenas);
        }

        buffer[position_ecriture] = rand() % 100;
        position_ecriture = (position_ecriture + 1) % TAILLE_BUFFER;
        nb_elements++;
        
        pthread_cond_signal(&beeper2);
        pthread_mutex_unlock(&cadenas);
        
        usleep(10000); // 10 ms pourra être mucroseconde
    }
    return NULL;
}

// LE CONSOMMATEUR (PC / SDL) 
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

//  PROGRAMME PRINCIPAL 
int main() {
    pthread_t thread_stm32, thread_pc;

    printf("=== Lancement du Moteur de l'Oscilloscope ===\n\n");

    // Lancement des deux cœurs de ton application
    pthread_create(&thread_stm32, NULL, acquisition_stm32, NULL);
    pthread_create(&thread_pc, NULL, affichage_pc, NULL);

    // Ils tournent à l'infini, on attend
    pthread_join(thread_stm32, NULL);
    pthread_join(thread_pc, NULL);

    return 0;
}