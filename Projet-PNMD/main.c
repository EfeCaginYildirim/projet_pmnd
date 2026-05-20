#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>
#include "Serie.h"
#include "display-2.h"


#define TAILLE_BUFFER 1000000 // 1 million pour être large

// ====================================================================
// LE COFFRE-FORT (Variables globales)
// ====================================================================
pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER; 

int  g_buffer[TAILLE_BUFFER];
long g_write_index = 0;   // L'index ABSOLU (il ne revient jamais à 0)
int  g_running = 1;

double g_sample_rate = 1000.0;       // Fréquence en Hz

// ====================================================================
// THREAD 1 : L'ACQUISITION (Priorité : Vitesse)
// ====================================================================
void *acquisition_stm32(void *arg) {
    while(g_running) {
        int valeur = lire_valeur_serie();

        if (valeur != -1) {
            pthread_mutex_lock(&g_mutex);
            // On utilise le modulo uniquement au moment d'écrire dans le tableau
            g_buffer[g_write_index % TAILLE_BUFFER] = valeur;
            g_write_index++; 
            pthread_mutex_unlock(&g_mutex);
        } else {
            usleep(100); // Petit repos si rien sur l'USB
        }
    }
    return NULL;
}

// ====================================================================
// THREAD 2 : LE LOGGER CSV (Priorité : Sécurité des données)
// ====================================================================
void *thread_csv(void *arg) {
    FILE *f = fopen("mesures_energie.csv", "w");
    if (!f) return NULL;
    fprintf(f, "Index;Valeur\n");

    long csv_index = 0; // Mon index personnel (où j'en suis dans l'écriture)

    while(g_running) {
        // On vérifie si l'acquisition a pris de l'avance
        if (csv_index < g_write_index) {
            
            // On récupère la valeur (on n'a même pas besoin de mutex ici 
            // car l'acquisition n'écrit jamais là où on lit !)
            int val = g_buffer[csv_index % TAILLE_BUFFER];
            
            fprintf(f, "%ld;%d\n", csv_index, val);
            csv_index++;

            // On vide le cache disque toutes les 1000 lignes
            if (csv_index % 1000 == 0) fflush(f);
        } else {
            usleep(10000); // On attend 10ms si on a rattrapé l'acquisition
        }
    }
    fclose(f);
    return NULL;
}

// ====================================================================
// PROGRAMME PRINCIPAL
// ====================================================================
int main() {
    pthread_t th_acq, th_csv, th_display;

    if (init_liaison_serie() != 0) return 1;
    envoyer_commande_serie('c');

    // On lance les 3 ouvriers
    pthread_create(&th_acq, NULL, acquisition_stm32, NULL);
    pthread_create(&th_csv, NULL, thread_csv, NULL);
    
    // Pour l'affichage, on peut soit créer un thread, soit l'appeler en direct
    // Pour l'instant la boucle display() de Enzo , donc on l'appelle à la fin , il suffira si on veut après de le mettre en declaration thhread 
    display(); 

    g_running = 0;
    pthread_join(th_acq, NULL);
    pthread_join(th_csv, NULL);

    fermer_liaison_serie();
    return 0;
}