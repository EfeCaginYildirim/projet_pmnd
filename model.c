#include <stdlib.h>
#include <stdio.h>
#include <string.h>
/**
 * @file model.c
 * @brief Implémentation du modèle de l'oscilloscope et de ses mises à jour.
 */

#include "model.h"

// Bases de temps disponibles (secondes par division)
const double TIME_BASES[] = {
    0.000001,
    0.000002,
    0.000005,
    0.000010,
    0.000020,
    0.000050,
    0.000100,
    0.000200,
    0.000500,
    0.001000,
    0.002000,
    0.005000,
    0.010000,
    0.020000,
    0.050000,
    0.100000,
    0.200000,
    0.500000,
    1.000000,
    2.000000,
    5.000000
};

// Échelles Y disponibles (Volts par division)
const double VOLT_SCALES[] = {
    0.01, 0.02, 0.05,
    0.1,  0.2,  0.5,
    1.0,  2.0,  5.0
};

double adc_to_volts(int raw) {
    return raw * 3.3 / 4095.0;
}

void format_timebase(char *out, size_t sz, double secs_per_div) {
    if (secs_per_div >= 1.0)
        snprintf(out, sz, "%.0f s/div", secs_per_div);
    else if (secs_per_div >= 0.001)
        snprintf(out, sz, "%.0f ms/div", secs_per_div * 1000.0);
    else
        snprintf(out, sz, "%.0f µs/div", secs_per_div * 1e6);
}

void model_init(OscModel *m) {
    m->tb_index       = 9;   // 1 ms/div
    m->vs_index       = 6;   // 1 V/div
    m->paused         = 0;
    m->diff_mode      = 0;
    m->cur1_x         = -1;
    m->cur2_x         = -1;
    m->cur1_dragging  = 0;
    m->cur2_dragging  = 0;
    m->snap           = malloc(sizeof(int) * TAILLE_BUFFER);
    m->snap_count     = 0;
    m->snap_write_index = 0;
    strncpy(m->seuil_str, "2.00", sizeof(m->seuil_str));
    m->seuil_editing  = 0;
    m->running        = 1;

    // Géométrie initialisée à zéro, sera mise à jour à chaque frame
    m->ox = 0; m->oy = 0;
    m->plot_w = 0; m->plot_h = 0; m->plot_top = 0;
}

void model_update_geometry(OscModel *m, int width, int height) {
    m->ox       = 80;
    m->oy       = height / 2;
    m->plot_w   = width - m->ox - 40;
    m->plot_h   = height - 80;
    m->plot_top = m->oy - m->plot_h / 2;
    SDL_Rect box = {m->ox + 300, 10, 80, 20};
    m->seuil_box = box;
}

void model_update_timings(OscModel *m) {
    if (!g_trigger_mode) {
        m->secs_per_div   = TIME_BASES[m->tb_index];
        m->total_secs     = m->secs_per_div * NDIV_X;
        m->samples_needed = (int)(m->total_secs * g_sample_rate);
    } else {
        m->total_secs     = BUFFER_TRIGGER / g_sample_rate;
        m->secs_per_div   = m->total_secs / NDIV_X;
    }

    if (m->samples_needed < 2)             
        m->samples_needed = 2;
    if (m->samples_needed > TAILLE_BUFFER) 
        m->samples_needed = TAILLE_BUFFER;
}

void model_update_snapshot(OscModel *m) {
    if (m->paused) return;

    long wi = g_write_index;
    m->snap_count = 0;
    for (int i = 0; i < m->samples_needed; i++) {
        long idx = wi - m->samples_needed + i;
        if (idx < 0) {
            m->snap[m->snap_count] = 0;
        } else {
            m->snap[m->snap_count] = g_buffer[idx % TAILLE_BUFFER];
        }
        m->snap_count++;
    }
}

void model_free(OscModel *m) {
    free(m->snap);
}
