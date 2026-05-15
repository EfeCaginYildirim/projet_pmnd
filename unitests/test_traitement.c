#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <math.h>
#include <stdio.h>

#include "../Traitement.h"

extern double buffer_moyenne[];
extern int    indx;
extern int    count;
extern double sum;

#define VALEUR 50   
static int setup(void **state) {  /*setup avant chaque test*/
    for (int i = 0; i < VALEUR; i++) buffer_moyenne[i] = 0.0;
    indx  = 0;
    count = 0;
    sum   = 0.0;
    (void)state;
    return 0;
}


static void test_premiere_valeur(void **state) {
    (void)state;
    double res = moyenne_glissante(10.0);
    assert_float_equal(res, 10.0, 1e-9);
}


static void test_deux_valeurs(void **state) {
    (void)state;
    moyenne_glissante(10.0);
    double res = moyenne_glissante(20.0);
    assert_float_equal(res, 15.0, 1e-9);
}


static void test_valeur_nulle(void **state) {
    (void)state;
    double res = moyenne_glissante(0.0);
    assert_float_equal(res, 0.0, 1e-9);
}


static void test_valeur_negative(void **state) {
    (void)state;
    moyenne_glissante(10.0);
    double res = moyenne_glissante(-10.0);
    assert_float_equal(res, 0.0, 1e-9);
}

static void test_phase_remplissage(void **state) {
    (void)state;
    double res = 0.0;
    for (int i = 1; i <= 10; i++) {
        res = moyenne_glissante((double)i);
    }
    assert_float_equal(res, 5.5, 1e-9);
}

static void test_buffer_plein_valeurs_identiques(void **state) {
    (void)state;
    for (int i = 0; i < VALEUR; i++) {
        moyenne_glissante(7.0);
    }
    double res = moyenne_glissante(7.0);
    assert_float_equal(res, 7.0, 1e-9);
}

static void test_glissement_fenetre(void **state) {
    (void)state;
    for (int i = 0; i < VALEUR; i++) {
        moyenne_glissante(100.0);
    }
    
    double res = 0.0;
    for (int i = 0; i < VALEUR; i++) {
        res = moyenne_glissante(0.0);
    }
    assert_float_equal(res, 0.0, 1e-9);
}

static void test_moyenne_bornee(void **state) {
    (void)state;
    double res = 0.0;
    for (int i = 0; i < VALEUR * 2; i++) {
        res = moyenne_glissante(42.0);
    }
    assert_float_equal(res, 42.0, 1e-6);
}

static void test_grande_valeur(void **state) {
    (void)state;
    double res = moyenne_glissante(1e10);
    assert_float_equal(res, 1e10, 1e-3);
}

static void test_count_stable_apres_remplissage(void **state) {
    (void)state;
    for (int i = 0; i < VALEUR + 10; i++) {
        moyenne_glissante(5.0);
    }
    assert_int_equal(count, VALEUR);
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test_setup(test_premiere_valeur,               setup),
        cmocka_unit_test_setup(test_deux_valeurs,                  setup),
        cmocka_unit_test_setup(test_valeur_nulle,                  setup),
        cmocka_unit_test_setup(test_valeur_negative,               setup),
        cmocka_unit_test_setup(test_phase_remplissage,             setup),
        cmocka_unit_test_setup(test_buffer_plein_valeurs_identiques, setup),
        cmocka_unit_test_setup(test_glissement_fenetre,            setup),
        cmocka_unit_test_setup(test_moyenne_bornee,                setup),
        cmocka_unit_test_setup(test_grande_valeur,                 setup),
        cmocka_unit_test_setup(test_count_stable_apres_remplissage, setup),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}