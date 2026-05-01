#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>
#include "Serie.h"
#include "display-2.h" //  On importe le Musicien Peintre !

// Attention : Doit être la même taille que dans display2.c (j'ai mis 10024)
#define TAILLE_BUFFER 10024

// ====================================================================
// LE COFFRE-FORT (Variables globales partagées)
// ====================================================================
pthread_mutex_t cadenas = PTHREAD_MUTEX_INITIALIZER; 
pthread_cond_t beeper1  = PTHREAD_COND_INITIALIZER; 
// Plus besoin du beeper2 ! L'écran graphique ne s'endort jamais.

int buffer[TAILLE_BUFFER];
int nb_elements = 0;
int position_ecriture = 0; // <-- Sorti des fonctions !
int position_lecture = 0;  // <-- Sorti des fonctions !


int programme_en_cours = 1; // Le flag global

// ====================================================================
// LE PRODUCTEUR (STM32)
// ====================================================================
void *acquisition_stm32(void *arg) {
    
    while(programme_en_cours) {
        // On lit le port USB (le tuyau)
        int valeur = lire_valeur_serie();
        printf("valeur_lue par stm32 : %d\n",valeur);

        // Si pas de donnée (-1), on attend une microseconde et on recommence
        // Mais il faudra changer le temps  quand on va peut-^tre enlever la  pause niveau microcontrolleur !
        if (valeur == -1) {
            usleep(1000);
            continue;
        }

        // On a une donnée ! On verrouille le cadenas.
        pthread_mutex_lock(&cadenas);

        // Si le buffer est plein, on s'endort en attendant que la SDL fasse de la place
        while (nb_elements == TAILLE_BUFFER) {
            pthread_cond_wait(&beeper1, &cadenas);
        }

        // On écrit dans le buffer
        buffer[position_ecriture] = valeur;
        position_ecriture = (position_ecriture + 1) % TAILLE_BUFFER;
        nb_elements++;
        
        // On rend les clés du cadenas
        pthread_mutex_unlock(&cadenas);
        
        // La cadence est gérée par la vitesse de la STM32
    }
    return NULL;
}
/*
//TEST SIMPLE DE FONCTIONS
void *acquisition_stm32(void *arg) {
    int i = 0;
    while(programme_en_cours) {
        pthread_mutex_lock(&cadenas);
        if (nb_elements < TAILLE_BUFFER) {
            // ON SIMULE UNE SYNCHRO PARFAITE (Sinusoïde 12 bits)
            buffer[position_ecriture] = 2048 + (int)(1000.0 * sin(i++ * 0.1));
            position_ecriture = (position_ecriture + 1) % TAILLE_BUFFER;
            nb_elements++;
        }
        pthread_mutex_unlock(&cadenas);
        usleep(5000); // 200 Hz
    }
    return NULL;
}
*/
// ====================================================================
// PROGRAMME PRINCIPAL (Le Chef d'Orchestre)
// ====================================================================
int main() {
    pthread_t thread_stm32, thread_pc;

    printf("=== Lancement de l'Oscilloscope Multithread ===\n");

    // 1. Initialisation : ouverture du port série 
    if (init_liaison_serie() != 0) {
        printf("Erreur : Impossible d'ouvrir le port USB.\n");
        return 1;
    }

    // ---> LE DÉTAIL MAGIQUE EST ICI <---
    printf("Réveil de la STM32 (Envoi de la commande 'c')...\n");
    envoyer_commande_serie('c');
    usleep(100000); // On attend 0.1s pour laisser le temps à la STM32 de démarrer

    // 2. Lancement des deux cœurs de l'application
    pthread_create(&thread_stm32, NULL, acquisition_stm32, NULL);
    
    // NOUVEAU : On lance la fonction qui est rangée dans display2.c !
    pthread_create(&thread_pc, NULL, affichage_pc, NULL);

    // 3. Ils tournent à l'infini, on attend
    pthread_join(thread_stm32, NULL);
    pthread_join(thread_pc, NULL); // Finit quand tu fermes la fenêtre SDL

    // 4. Nettoyage final
    fermer_liaison_serie();
    printf("Programme terminé proprement.\n");

    return 0;
}