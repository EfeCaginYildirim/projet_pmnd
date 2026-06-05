//
// Créé par enzoa le 31/03/2026.
//

#ifndef UNTITLED3_SERIE_H
#define UNTITLED3_SERIE_H

int init_liaison_serie(const char *port); // Ouvre et configure (à appeler dans le main)
int lire_valeur_serie();  // Lit une valeur (à appeler dans ton thread STM32)
void fermer_liaison_serie(); // Ferme le port proprement

// Envoie un caractère à la STM32 (ex: 'c' pour démarrer)
void envoyer_commande_serie(char cmd);

#endif //UNTITLED3_SERIE_H