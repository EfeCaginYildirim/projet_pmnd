/**
 * @file model_test.h
 * @brief Version de model.h adaptée aux tests (stubs SDL inclus à la place des vraies librairies).
 */

#ifndef MODEL_TEST_H
#define MODEL_TEST_H

#include "stubs.h"
#include <stddef.h>


extern const double TIME_BASES[];
#define N_TIME_BASES 21


extern const double VOLT_SCALES[];
#define N_VOLT_SCALES 9


#define NDIV_X 10
#define NDIV_Y  8


#define WIDTH  1280
#define HEIGHT  720

/**
 * @brief 
 */
typedef struct {
    int    tb_index;
    int    vs_index;
    int    paused;

    int    diff_mode;
    int    cur1_x;
    int    cur2_x;
    int    cur1_dragging;
    int    cur2_dragging;

    int   *snap;
    int    snap_count;
    long   snap_write_index;

    char   seuil_str[16];
    int    seuil_editing;

    double secs_per_div;
    double total_secs;
    int    samples_needed;

    int    ox;
    int    oy;
    int    plot_w;
    int    plot_h;
    int    plot_top;
    SDL_Rect seuil_box;

    int    running;
} OscModel;

double adc_to_volts(int raw);
void   format_timebase(char *out, size_t sz, double secs_per_div);
void   model_init(OscModel *m);
void   model_update_geometry(OscModel *m, int width, int height);
void   model_update_snapshot(OscModel *m);
void   model_update_timings(OscModel *m);
void   model_free(OscModel *m);

#endif /* MODEL_TEST_H */
