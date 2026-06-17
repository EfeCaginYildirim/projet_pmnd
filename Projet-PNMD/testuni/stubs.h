#ifndef STUBS_H
#define STUBS_H

#include <stddef.h>

#define TAILLE_BUFFER   1000000
#define BUFFER_TRIGGER  1160
#define POURCENTAGE_AVANT 0.20
int display2(void);
double adc_to_volts(int raw);

typedef struct { int x, y, w, h; } SDL_Rect;
typedef void SDL_Window;

extern int    g_buffer[];
extern long   g_write_index;
extern double g_sample_rate;
extern int    g_trigger_mode;
extern int    trig[];
extern double seuil;
extern long   trigger_index;
extern int    trigger;
extern int    fullscreen;

#endif /* STUBS_H */
