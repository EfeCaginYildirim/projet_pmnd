/**
 * @file display2.h
 * @brief Fonctions d'affichage et de conversion pour l'oscilloscope.
 */

#ifndef UNTITLED3_DISPLAY_H
#define UNTITLED3_DISPLAY_H

/** Taille totale du buffer circulaire */
#define TAILLE_BUFFER 1000000

/** Position de déclenchement dans le buffer */
#define BUFFER_TRIGGER 1160

/** Pourcentage d'échantillons affichés avant le point de trigger */
#define POURCENTAGE_AVANT 0.20

/**
 * @brief Fonction principale pour initialiser et lancer l'affichage SDL.
 * @return 0 en cas de succès, -1 en cas d'erreur.
 */
int display2();

/**
 * @brief Convertit une valeur brute de l'ADC en tension (Volts).
 * @param raw Valeur brute (0-4095).
 * @return Valeur en Volts.
 */
double adc_to_volts(int raw);

#endif //UNTITLED3_DISPLAY_H