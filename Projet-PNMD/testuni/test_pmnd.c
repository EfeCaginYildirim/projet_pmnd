/**
 * @file test_pmnd.c
 * @brief Tests unitaires CMocka pour le projet PMND (oscilloscope).
 *
 * Fonctions testees :
 *   - adc_to_volts()
 *   - format_timebase()
 *   - model_init()
 *   - model_update_geometry()
 *   - model_update_timings()
 *   - model_update_snapshot()
 *   - model_free()
 *   - detecter_port_auto()
 */

#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "model_test.h"
#include "port_detection.h"



/** Initialise un OscModel proprement alloué (fixture). */
static int setup_model(void **state) {
    OscModel *m = malloc(sizeof(OscModel));
    if (!m) return -1;
    model_init(m);
    *state = m;
    return 0;
}

/** Libere le modele (fixture). */
static int teardown_model(void **state) {
    OscModel *m = *state;
    model_free(m);
    free(m);
    return 0;
}

//Test adc

static void test_adc_to_volts_zero(void **state) {
    (void)state;
    assert_float_equal(adc_to_volts(0), 0.0, 1e-9);
}

static void test_adc_to_volts_max(void **state) {
    (void)state;
    assert_float_equal(adc_to_volts(4095), 3.3, 1e-9);
}


static void test_adc_to_volts_mid(void **state) {
    (void)state;
    double v = adc_to_volts(2047);
    assert_true(fabs(v - 1.65) < 0.005);
}

static void test_adc_to_volts_monotone(void **state) {
    (void)state;
    for (int i = 1; i <= 4095; i++) {
        assert_true(adc_to_volts(i) > adc_to_volts(i - 1));
    }
}

// Test foramt de la base

static void test_format_timebase_microseconds(void **state) {
    (void)state;
    char buf[32];
    format_timebase(buf, sizeof(buf), 0.000001);
    assert_string_equal(buf, "1 µs/div");
}

static void test_format_timebase_milliseconds(void **state) {
    (void)state;
    char buf[32];
    format_timebase(buf, sizeof(buf), 0.001);
    assert_string_equal(buf, "1 ms/div");
}

static void test_format_timebase_seconds(void **state) {
    (void)state;
    char buf[32];
    format_timebase(buf, sizeof(buf), 1.0);
    assert_string_equal(buf, "1 s/div");
}

static void test_format_timebase_500ms(void **state) {
    (void)state;
    char buf[32];
    format_timebase(buf, sizeof(buf), 0.5);
    assert_string_equal(buf, "500 ms/div");
}

static void test_format_timebase_200us(void **state) {
    (void)state;
    char buf[32];
    format_timebase(buf, sizeof(buf), 0.0002);
    assert_string_equal(buf, "200 µs/div");
}

//Test du modele
static void test_model_init_tb_index(void **state) {
    OscModel *m = *state;
    assert_int_equal(m->tb_index, 9);
}

static void test_model_init_vs_index(void **state) {
    OscModel *m = *state;
    assert_int_equal(m->vs_index, 6);
}

static void test_model_init_flags(void **state) {
    OscModel *m = *state;
    assert_int_equal(m->paused,   0);
    assert_int_equal(m->running,  1);
}

static void test_model_init_diff_mode(void **state) {
    OscModel *m = *state;
    assert_int_equal(m->diff_mode,  0);
    assert_int_equal(m->cur1_x,    -1);
    assert_int_equal(m->cur2_x,    -1);
}

static void test_model_init_snap_allocated(void **state) {
    OscModel *m = *state;
    assert_non_null(m->snap);
}

static void test_model_init_snap_count_zero(void **state) {
    OscModel *m = *state;
    assert_int_equal(m->snap_count, 0);
}


static void test_model_init_seuil_str(void **state) {
    OscModel *m = *state;
    assert_string_equal(m->seuil_str, "2.00");
}


static void test_model_init_seuil_editing(void **state) {
    OscModel *m = *state;
    assert_int_equal(m->seuil_editing, 0);
}

//Tests de la geometrie du modele update


static void test_geometry_ox(void **state) {
    OscModel *m = *state;
    model_update_geometry(m, 1280, 720);
    assert_int_equal(m->ox, 80);
}

static void test_geometry_oy_center(void **state) {
    OscModel *m = *state;
    model_update_geometry(m, 1280, 720);
    assert_int_equal(m->oy, 360); /* 720 / 2 */
}

static void test_geometry_plot_w(void **state) {
    OscModel *m = *state;
    model_update_geometry(m, 1280, 720);
    assert_int_equal(m->plot_w, 1280 - 80 - 40); /* 1160 */
}

static void test_geometry_plot_h(void **state) {
    OscModel *m = *state;
    model_update_geometry(m, 1280, 720);
    assert_int_equal(m->plot_h, 720 - 80); /* 640 */
}

static void test_geometry_plot_top(void **state) {
    OscModel *m = *state;
    model_update_geometry(m, 1280, 720);
    int expected_top = m->oy - m->plot_h / 2;
    assert_int_equal(m->plot_top, expected_top);
}

/** Vérification avec une fenêtre de taille différente (800×600). */
static void test_geometry_different_size(void **state) {
    OscModel *m = *state;
    model_update_geometry(m, 800, 600);
    assert_int_equal(m->ox,     80);
    assert_int_equal(m->oy,    300);   /* 600/2 */
    assert_int_equal(m->plot_w, 680);  /* 800-80-40 */
    assert_int_equal(m->plot_h, 520);  /* 600-80 */
}


 //Tests : model_update_timings()
 

/*
  En mode libre (g_trigger_mode=0), secs_per_div = TIME_BASES[tb_index].
  Avec tb_index=9 → 0,001 s/div.
 */
static void test_timings_free_mode(void **state) {
    OscModel *m = *state;
    g_trigger_mode = 0;
    g_sample_rate  = 10000.0;
    model_update_timings(m);
    assert_float_equal(m->secs_per_div, TIME_BASES[9], 1e-12);
    assert_float_equal(m->total_secs,   TIME_BASES[9] * NDIV_X, 1e-9);
}

static void test_timings_samples_needed(void **state) {
    OscModel *m = *state;
    g_trigger_mode = 0;
    g_sample_rate  = 10000.0;  /* 10 kHz */
    m->tb_index    = 9;         /* 1 ms/div → 10 ms total → 100 samples */
    model_update_timings(m);
    int expected = (int)(TIME_BASES[9] * NDIV_X * 10000.0);
    assert_int_equal(m->samples_needed, expected);
}

static void test_timings_samples_min(void **state) {
    OscModel *m = *state;
    g_trigger_mode = 0;
    g_sample_rate  = 1.0;      /* Taux très bas → < 2 samples */
    m->tb_index    = 0;        /* 1 µs/div */
    model_update_timings(m);
    assert_true(m->samples_needed >= 2);
}

static void test_timings_samples_max(void **state) {
    OscModel *m = *state;
    g_trigger_mode = 0;
    g_sample_rate  = 1e9;      /* Taux très élevé → overflow possible */
    m->tb_index    = N_TIME_BASES - 1;  /* 5 s/div */
    model_update_timings(m);
    assert_true(m->samples_needed <= TAILLE_BUFFER);
}

//Test du snapchot
/** En mode pause snap_count ne change pas*/
static void test_snapshot_paused_no_change(void **state) {
    OscModel *m = *state;
    g_trigger_mode = 0;
    g_sample_rate  = 10000.0;
    model_update_timings(m);

    m->paused    = 1;
    m->snap_count = 42;  /* valeur sentinelle */
    model_update_snapshot(m);
    assert_int_equal(m->snap_count, 42);
}

/*En mode normal snap_count = samples_needed*/
static void test_snapshot_count_equals_samples_needed(void **state) {
    OscModel *m = *state;
    g_trigger_mode = 0;
    g_sample_rate  = 10000.0;
    model_update_timings(m);

    m->paused = 0;
    model_update_snapshot(m);
    assert_int_equal(m->snap_count, m->samples_needed);
}

/* Les valeurs du snapshot proviennent bien du buffer global */
static void test_snapshot_values_from_buffer(void **state) {
    OscModel *m = *state;
    g_trigger_mode = 0;
    g_sample_rate  = 10000.0;
    m->tb_index    = 9;
    model_update_timings(m);

    /* Remplir le buffer global avec des valeurs connues */
    for (int i = 0; i < TAILLE_BUFFER; i++)
        g_buffer[i] = i % 4096;
    g_write_index = 200;

    m->paused = 0;
    model_update_snapshot(m);

    /* Le dernier échantillon dans le snap doit être g_buffer[(200-1) % TAILLE_BUFFER] */
    int last = m->snap[m->snap_count - 1];
    assert_int_equal(last, g_buffer[199 % TAILLE_BUFFER]);
}

/** Quand wi < samples_needed =>les indices négatifs donnent 0 */
static void test_snapshot_negative_index_gives_zero(void **state) {
    OscModel *m = *state;
    g_trigger_mode  = 0;
    g_sample_rate   = 10000.0;
    m->tb_index     = 9;
    model_update_timings(m);

    g_write_index = 0;  /* Aucune donnée disponible */
    m->paused     = 0;
    model_update_snapshot(m);

    /* Tous les échantillons doivent être 0 */
    for (int i = 0; i < m->snap_count; i++)
        assert_int_equal(m->snap[i], 0);
}

//test du detecteur de port

/** Sans matériel, detecter_port_auto() retourne NULL. */
static void test_detecter_port_auto_no_hw(void **state) {
    (void)state;
    char *port = detecter_port_auto();
    /* En CI / sandbox sans STM32 connectée, aucun port ne doit être trouvé. */
    assert_null(port);
}





int main(void) {
    const struct CMUnitTest tests[] = {
        /* adc_to_volts */
        cmocka_unit_test(test_adc_to_volts_zero),
        cmocka_unit_test(test_adc_to_volts_max),
        cmocka_unit_test(test_adc_to_volts_mid),
        cmocka_unit_test(test_adc_to_volts_monotone),

        /* format_timebase */
        cmocka_unit_test(test_format_timebase_microseconds),
        cmocka_unit_test(test_format_timebase_milliseconds),
        cmocka_unit_test(test_format_timebase_seconds),
        cmocka_unit_test(test_format_timebase_500ms),
        cmocka_unit_test(test_format_timebase_200us),

        /* model_init */
        cmocka_unit_test_setup_teardown(test_model_init_tb_index,       setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_model_init_vs_index,       setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_model_init_flags,          setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_model_init_diff_mode,      setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_model_init_snap_allocated, setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_model_init_snap_count_zero,setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_model_init_seuil_str,      setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_model_init_seuil_editing,  setup_model, teardown_model),

        /* model_update_geometry */
        cmocka_unit_test_setup_teardown(test_geometry_ox,               setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_geometry_oy_center,        setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_geometry_plot_w,           setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_geometry_plot_h,           setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_geometry_plot_top,         setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_geometry_different_size,   setup_model, teardown_model),

        /* model_update_timings */
        cmocka_unit_test_setup_teardown(test_timings_free_mode,         setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_timings_samples_needed,    setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_timings_samples_min,       setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_timings_samples_max,       setup_model, teardown_model),

        /* model_update_snapshot */
        cmocka_unit_test_setup_teardown(test_snapshot_paused_no_change,         setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_snapshot_count_equals_samples_needed, setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_snapshot_values_from_buffer,        setup_model, teardown_model),
        cmocka_unit_test_setup_teardown(test_snapshot_negative_index_gives_zero, setup_model, teardown_model),

        /* detecter_port_auto */
        cmocka_unit_test(test_detecter_port_auto_no_hw),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
