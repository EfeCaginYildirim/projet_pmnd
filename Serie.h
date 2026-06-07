/**
 * @file Serie.h
 * @brief Gestion de la communication série.
 * @author enzoa
 * @date 31/03/2026
 */

#ifndef UNTITLED3_SERIE_H
#define UNTITLED3_SERIE_H

/**
 * @brief Ouvre et configure la liaison série.
 * @param port Le nom du port série (ex: "COM3" ou "/dev/ttyACM0").
 * @return 0 en cas de succès, -1 en cas d'erreur.
 */
int init_liaison_serie(const char *port);

/**
 * @brief Lit une valeur depuis la liaison série.
 * @return La valeur lue (entier), ou une valeur d'erreur en cas d'échec.
 */
int lire_valeur_serie();

/**
 * @brief Ferme proprement le port série.
 */
void fermer_liaison_serie();

/**
 * @brief Envoie une commande (un caractère) à la STM32.
 * @param cmd Le caractère de commande (ex: 'c' pour démarrer).
 */
void envoyer_commande_serie(char cmd);

#endif //UNTITLED3_SERIE_H