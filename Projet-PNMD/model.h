/**
 * @file model.h
 * @brief Définitions et structures de données pour le modèle de l'oscilloscope.
 */

#ifndef MODEL_H
#define MODEL_H

#include <SDL_ttf.h>
#include "display2.h"

/**
 * @brief Bases de temps disponibles (secondes par division).
 */
extern const double TIME_BASES[];

/** @brief Nombre de bases de temps disponibles. */
#define N_TIME_BASES 21

/**
 * @brief Échelles Y disponibles (Volts par division).
 */
extern const double VOLT_SCALES[];

/** @brief Nombre d'échelles Y disponibles. */
#define N_VOLT_SCALES 9

/** @brief Nombre de divisions horizontales sur la grille. */
#define NDIV_X   10

/** @brief Nombre de divisions verticales sur la grille. */
#define NDIV_Y    8

/** @brief Largeur par défaut de la fenêtre SDL. */
#define WIDTH  1280

/** @brief Hauteur par défaut de la fenêtre SDL. */
#define HEIGHT  720

// Références vers le buffer partagé défini dans main.c
extern  int   g_buffer[];
extern  long  g_write_index;
extern double g_sample_rate;
extern int    g_trigger_mode;
extern int    trig[];
extern double seuil;
extern long   trigger_index;
extern int    trigger;
extern int    fullscreen;

/**
 * @brief État complet de l'oscilloscope.
 */
typedef struct {
    // Paramètres d'affichage
    int    tb_index;          /**< Indice de la base de temps courante. */
    int    vs_index;          /**< Indice de l'échelle de tension courante. */
    int    paused;            /**< Flag indiquant si l'affichage est en pause. */

    // Curseurs différentiels
    int    diff_mode;         /**< Mode curseurs différentiels actif (1) ou non (0). */
    int    cur1_x;            /**< Position X du curseur 1. */
    int    cur2_x;            /**< Position X du curseur 2. */
    int    cur1_dragging;     /**< Flag indiquant si le curseur 1 est en cours de déplacement. */
    int    cur2_dragging;     /**< Flag indiquant si le curseur 2 est en cours de déplacement. */

    // Snapshot local
    int   *snap;              /**< Tampon local des échantillons pour le rendu. */
    int    snap_count;        /**< Nombre d'échantillons dans le snapshot. */
    long   snap_write_index;  /**< Index d'écriture lors de la copie du snapshot. */

    // Seuil éditable
    char   seuil_str[16];     /**< Chaîne contenant la valeur du seuil en cours d'édition. */
    int    seuil_editing;     /**< Flag indiquant si l'utilisateur édite le seuil. */

    // Grandeurs dérivées (recalculées chaque frame)
    double secs_per_div;      /**< Secondes par division (d'après tb_index). */
    double total_secs;        /**< Temps total visible sur l'écran (secs_per_div * NDIV_X). */
    int    samples_needed;    /**< Nombre d'échantillons nécessaires pour couvrir l'écran. */

    // Géométrie de la zone de tracé
    int    ox;                /**< Coordonnée X de l'origine du tracé. */
    int    oy;                /**< Coordonnée Y de l'origine du tracé. */
    int    plot_w;            /**< Largeur de la zone de tracé. */
    int    plot_h;            /**< Hauteur de la zone de tracé. */
    int    plot_top;          /**< Coordonnée Y du haut de la zone de tracé. */
    SDL_Rect seuil_box;       /**< Zone cliquable pour l'édition du seuil. */

    // running flag
    int    running;           /**< Flag principal de la boucle d'exécution. */
} OscModel;

/**
 * @brief Conversion d'une valeur brute de l'ADC en tension.
 * @param raw Valeur brute (0-4095 pour STM32 12 bits).
 * @return Valeur en Volts (0-3.3V).
 */
double adc_to_volts(int raw);

/**
 * @brief Formate une durée de manière lisible (ms, µs, etc.).
 * @param out Buffer de sortie.
 * @param sz Taille du buffer de sortie.
 * @param secs_per_div Valeur en secondes.
 */
void format_timebase(char *out, size_t sz, double secs_per_div);

/**
 * @brief Initialise le modèle de l'oscilloscope avec ses valeurs par défaut.
 * @param m Pointeur vers le modèle.
 */
void model_init(OscModel *m);

/**
 * @brief Met à jour la géométrie du tracé en fonction de la taille de la fenêtre.
 * @param m Pointeur vers le modèle.
 * @param width Largeur de la fenêtre SDL.
 * @param height Hauteur de la fenêtre SDL.
 */
void model_update_geometry(OscModel *m, int width, int height);

/**
 * @brief Met à jour le snapshot local à partir du buffer global partagé.
 * @param m Pointeur vers le modèle.
 */
void model_update_snapshot(OscModel *m);

/**
 * @brief Met à jour les grandeurs temporelles (secs_per_div, etc.) selon la configuration.
 * @param m Pointeur vers le modèle.
 */
void model_update_timings(OscModel *m);

/**
 * @brief Libère les ressources (mémoire dynamique) associées au modèle.
 * @param m Pointeur vers le modèle.
 */
void model_free(OscModel *m);

#endif // MODEL_H
