#ifndef MODEL_H
#define MODEL_H

#include <SDL_ttf.h>
#include "display2.h"

// Bases de temps disponibles (secondes par division)
extern const double TIME_BASES[];
#define N_TIME_BASES 21

// Échelles Y disponibles (Volts par division)
extern const double VOLT_SCALES[];
#define N_VOLT_SCALES 9

#define NDIV_X   10
#define NDIV_Y    8
#define WIDTH  1280
#define HEIGHT  720

// Références vers le buffer partagé défini dans main.c
extern  int   g_buffer[];
extern  long  g_write_index;
extern double         g_sample_rate;
extern int            g_trigger_mode;
extern int            trig[];
extern double         seuil;
extern long           trigger_index;
extern int            trigger;
extern int            fullscreen;

// État complet de l'oscilloscope
typedef struct {
    // Paramètres d'affichage
    int    tb_index;
    int    vs_index;
    int    paused;

    // Curseurs différentiels
    int    diff_mode;
    int    cur1_x;
    int    cur2_x;
    int    cur1_dragging;
    int    cur2_dragging;

    // Snapshot local
    int   *snap;
    int    snap_count;
    long   snap_write_index;

    // Seuil éditable
    char   seuil_str[16];
    int    seuil_editing;

    // Grandeurs dérivées (recalculées chaque frame)
    double secs_per_div;
    double total_secs;
    int    samples_needed;

    // Géométrie de la zone de tracé
    int    ox;
    int    oy;
    int    plot_w;
    int    plot_h;
    int    plot_top;
    SDL_Rect seuil_box;

    // running flag
    int    running;
} OscModel;

// Conversion ADC → Volts (STM32 12 bits, 3.3V)
double adc_to_volts(int raw);

// Formate une durée lisiblement
void format_timebase(char *out, size_t sz, double secs_per_div);

// Initialise le modèle avec les valeurs par défaut
void model_init(OscModel *m);

// Met à jour la géométrie en fonction de la taille de la fenêtre
void model_update_geometry(OscModel *m, int width, int height);

// Met à jour le snapshot depuis le buffer partagé
void model_update_snapshot(OscModel *m);

// Met à jour les grandeurs dérivées (secs_per_div, total_secs, samples_needed)
void model_update_timings(OscModel *m);

// Libère les ressources allouées
void model_free(OscModel *m);

#endif // MODEL_H
