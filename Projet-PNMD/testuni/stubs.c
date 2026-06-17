#include "stubs.h"

int    g_buffer[TAILLE_BUFFER] = {0};
long   g_write_index   = 0;
double g_sample_rate   = 10000.0;
int    g_trigger_mode  = 0;
int    trig[2]         = {0, 0};
double seuil           = 2.0;
long   trigger_index   = 0;
int    trigger         = 0;
int    fullscreen      = 0;
