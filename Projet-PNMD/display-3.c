#include <SDL.h>
#include <SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "display-3.h"
#include "Traitement.h"
#include "pthread.h"

// Références vers le buffer partagé défini dans main.c
extern volatile int  g_buffer[];
extern volatile long g_write_index;
extern pthread_mutex_t g_mutex;
extern double g_sample_rate;
extern int g_stop_acquisition ;
extern int trig[] ;
extern double seuil ;
extern long trigger_index ;
extern int trigger ;

int fullscreen = 0 ;

#define TAILLE_BUFFER 1000000
#define BUFFER_TRIGGER 11400
#define POURCENTAGE_AVANT 0.20 

#define WIDTH  1280
#define HEIGHT  720
#define NDIV_X   10   // divisions horizontales
#define NDIV_Y    8   // divisions verticales

// Bases de temps disponibles (secondes par division)
static const double TIME_BASES[] = {
    0.000001,  // 1 µs/div
    0.000002,  // 2 µs/div
    0.000005,  // 5 µs/div
    0.000010,  // 10 µs/div
    0.000020,
    0.000050,
    0.000100,  // 100 µs/div
    0.000200,
    0.000500,
    0.001000,  // 1 ms/div
    0.002000,
    0.005000,
    0.010000,  // 10 ms/div
    0.020000,
    0.050000,
    0.100000,  // 100 ms/div
    0.200000,
    0.500000,
    1.000000,  // 1 s/div
    2.000000,
    5.000000

};
#define N_TIME_BASES (int)(sizeof(TIME_BASES) / sizeof(TIME_BASES[0]))

// Échelles Y disponibles (Volts par division)
static const double VOLT_SCALES[] = {
    0.01, 0.02, 0.05,
    0.1,  0.2,  0.5,
    1.0,  2.0,  5.0
};
#define N_VOLT_SCALES (int)(sizeof(VOLT_SCALES) / sizeof(VOLT_SCALES[0]))



// Conversion ADC → Volts (STM32 12 bits, 3.3V)
 double adc_to_volts(int raw) { // inline pour ne pas faire d'appel de fonction a chaque fois
    return raw * 3.3 / 4095.0  ;
}

// Formate une durée lisiblement : "2 ms/div", "500 µs/div"…
// transforme la valeurs pour qu'elle soit plus lisible, fais la conversion en s , ms et µs
static void format_timebase(char *out, size_t sz, double secs_per_div) {
    if (secs_per_div >= 1.0)
        snprintf(out, sz, "%.0f s/div", secs_per_div);
    else if (secs_per_div >= 0.001)
        snprintf(out, sz, "%.0f ms/div", secs_per_div * 1000.0);
    else
        snprintf(out, sz, "%.0f µs/div", secs_per_div * 1e6);
}


int display2() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("Erreur SDL_Init : %s\n", SDL_GetError());
        return 1;
    }
    TTF_Init();

    // Filtrage linéaire pour les textures
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

#ifdef __APPLE__
    TTF_Font *font = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", 11);
#else
    TTF_Font *font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 11);
#endif
    if (!font)
        printf("Avertissement TTF_OpenFont: %s\n", TTF_GetError());

    SDL_Window *window = SDL_CreateWindow(
        "Oscilloscope numérique (scroll = base de temps, Shift+scroll = Volts/div , f11 fullscreen)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIDTH, HEIGHT, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    //SDL_RenderSetLogicalSize(renderer, WIDTH, HEIGHT);

    

    // ── Paramètres oscilloscope ────────────────────────────────
    int tb_index = 9;               // base de temps initiale : 1 ms/div
    int vs_index = 6;               // échelle Y initiale     : 1 V/div    les valeurs sont choisis dans les 2 tableau definit au dessus
    int paused   = 0;

    // Curseurs différentiels
    int diff_mode = 0;
    int cur1_x    = -1;
    int cur2_x    = -1;
    int cur1_dragging = 0;          // Statut de glissement du curseur 1
    int cur2_dragging = 0;          // Statut de glissement du curseur 2

    // Snapshot local (copié hors mutex pour le rendu)
    int *snap = malloc(sizeof(int) * TAILLE_BUFFER);              // au plus 1 pixel = 1 sample affiché
    int   snap_count = 0;                                         // on cree un deuxieme buffer qui contiendra uniquement les données a affiché
    long  snap_write_index = 0;                                   //la ou nous somme dans le buffer de copie
    
    
    int running = 1;
    int test = 0 ;
    //gestion du trigger modifiable
    char seuil_str[16] = "2.00";
    int seuil_editing = 0;  // 1 si le champ est actif

// Le rectangle de l'encadré
    
   
    
    
    while (running) {

        int width, height ;
    SDL_GetWindowSize(window , &width, &height) ;
    // ── Zone de tracé ──────────────────────────────────────────
    int ox = 80;                    // origine X (marge gauche)
    int oy = height / 2;            // origine Y (milieu écran)
    int plot_w = width - ox - 40;   // largeur utile
    int plot_h = height - 80;       // hauteur utile
    int plot_top = oy - plot_h / 2;
    SDL_Rect seuil_box = {ox + 300, 10, 80, 20};
        
    

        // 1. ÉVÉNEMENTS SDL
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;

            if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_SPACE) paused = !paused;
                if (ev.key.keysym.sym == SDLK_s)     running = 0;
                
                // Flèches gauche/droite : base de temps
                if (ev.key.keysym.sym == SDLK_LEFT) {
                    if (tb_index > 0) 
                      tb_index--;                                                   // augmenter ou diminuer tb(time base ) et vs(volt scale), permet de changer la base de temps
                }
                if (ev.key.keysym.sym == SDLK_RIGHT) {
                    if (tb_index < N_TIME_BASES - 1) 
                      tb_index++;
                }
                // Flèches haut/bas : échelle Y
                if (ev.key.keysym.sym == SDLK_UP) {
                    if (vs_index > 0) 
                      vs_index--;
                }
                if (ev.key.keysym.sym == SDLK_DOWN) {
                    if (vs_index < N_VOLT_SCALES - 1) 
                      vs_index++;
                }
                if (ev.key.keysym.sym == SDLK_k){
                    g_stop_acquisition = 0 ;
                    trigger =0 ;
                    trigger_index =0 ;
                }
                if (ev.key.keysym.sym ==SDLK_F11) {
                    fullscreen = !fullscreen;
                    if(fullscreen) SDL_SetWindowFullscreen (window , SDL_WINDOW_FULLSCREEN_DESKTOP);
                    if(!fullscreen) SDL_SetWindowFullscreen(window, 0);
                }
                
                
                // M : activer / désactiver les curseurs différentiels
                if (ev.key.keysym.sym == SDLK_m) {
                    diff_mode = !diff_mode;
                    if (!diff_mode) { 
                        cur1_x = -1; 
                        cur2_x = -1; 
                        cur1_dragging = 0;
                        cur2_dragging = 0;
                    } else {
                        cur1_x = ox + plot_w / 3;
                        cur2_x = ox + (2 * plot_w) / 3;
                    }
                }
            }

            if (ev.type == SDL_MOUSEWHEEL ) {                                         //evenement SDL pour le changement de la base de temps
                if (SDL_GetModState() & KMOD_SHIFT) {
                    // Shift + molette → échelle Y
                    if (ev.wheel.y > 0 && vs_index > 0)               
                      vs_index--;
                    if (ev.wheel.y < 0 && vs_index < N_VOLT_SCALES-1) 
                      vs_index++;
                } else if (!g_stop_acquisition){
                    // Molette seule → base de temps
                    if (ev.wheel.y > 0 && tb_index > 0)               
                      tb_index--;
                    if (ev.wheel.y < 0 && tb_index < N_TIME_BASES-1)  
                      tb_index++;
                }
            }
            if (ev.type == SDL_MOUSEBUTTONDOWN) {
            int mx = ev.button.x;
            int my = ev.button.y;

                if (mx >= seuil_box.x && mx <= seuil_box.x + seuil_box.w &&
                    my >= seuil_box.y && my <= seuil_box.y + seuil_box.h) {
                        seuil_editing = 1;
                        SDL_StartTextInput();
                        seuil_str[0] = '\0';
                } else {
                    seuil_editing = 0;
                    SDL_StopTextInput();

                if (diff_mode && ev.button.button == SDL_BUTTON_LEFT) {
                    if (my >= plot_top && my <= plot_top + plot_h) {
                        if (abs(mx - cur1_x) <= 10) {
                            cur1_dragging = 1;
                        } else if (abs(mx - cur2_x) <= 10) {
                            cur2_dragging = 1;
                        }
                    }
                }
                }
            }
            if (seuil_editing) {
                if (ev.type == SDL_TEXTINPUT) {
                    if (strlen(seuil_str) < 15)
                        strncat(seuil_str, ev.text.text, 1);
                }
                if (ev.type == SDL_KEYDOWN) {
                    if (ev.key.keysym.sym == SDLK_BACKSPACE && strlen(seuil_str) > 0)
                        seuil_str[strlen(seuil_str) - 1] = '\0';
                    if (ev.key.keysym.sym == SDLK_RETURN) {
                        seuil = atof(seuil_str);
                        seuil_editing = 0;
                        SDL_StopTextInput();
                    }
                }
            }





          // GESTION DU DRAG & DROP DES CURSEURS
        if (diff_mode) {
                if (ev.type == SDL_MOUSEBUTTONUP) {
                    if (ev.button.button == SDL_BUTTON_LEFT) {
                        cur1_dragging = 0;
                        cur2_dragging = 0;
                    }
                }

            if (ev.type == SDL_MOUSEMOTION) {
                int mx = ev.motion.x;
        
                if (mx < ox + 1)
                    mx = ox + 1;
                if (mx > ox + plot_w - 2)
                    mx = ox + plot_w - 2;

                if (cur1_dragging) {
                    cur1_x = mx;
                }else if (cur2_dragging) {
                    cur2_x = mx;
                }
            }
        }

    }
        
    
        // 2. SNAPSHOT DU BUFFER (copie du buffer partagé)
        // On calcule combien de samples correspondent à l'écran entier
        static long last_count = 0;
        static Uint32 last_time = 0;

        Uint32 now = SDL_GetTicks();
        
        /*if((now - last_time >= 1000) && test ==0) {

            long diff = g_write_index - last_count;

            g_sample_rate = diff;

            last_count = g_write_index;
            last_time = now;
            test =1 ;
        }*/
        g_sample_rate=50000;
        double secs_per_div;
        double total_secs;
        int    samples_needed;
        if(!g_stop_acquisition){
        secs_per_div   = TIME_BASES[tb_index];           // base de temps definit plus haut
        total_secs     = secs_per_div * NDIV_X;          // durée totale visible , nombre de division horizontale * la base de temps
        samples_needed = (int)(total_secs * g_sample_rate); //definit le nombre de valeur dont on va avoir besoin
        //triger 
        }
        if(g_stop_acquisition){
            total_secs= BUFFER_TRIGGER / g_sample_rate ;
            secs_per_div = total_secs/NDIV_X ;
        }
        if (samples_needed < 2)             
            samples_needed = 2;
        if (samples_needed > TAILLE_BUFFER) 
            samples_needed = TAILLE_BUFFER;

        if (!paused) {

            //pthread_mutex_lock(&g_mutex);                      // permet de proteger les données le temps de la capture
            long wi = g_write_index; 
                                     // la ou nous somme actuellement dans l'acquisition
            // Copie des `samples_needed` derniers samples
            snap_count = 0;
            for (int i = 0; i < samples_needed; i++) {
                long idx = wi - samples_needed + i;           // on part de l'etat actuelle et on prends les valeurs dont en besoin derriere
                if (idx < 0) {
                    snap[snap_count] = 0;
                    snap_count++;
                } else {
                    snap[snap_count] = g_buffer[idx % TAILLE_BUFFER]; // buffer circulaire oblige pour retourner au debut en cas de besoin
                    snap_count++;
                }
            }
            //pthread_mutex_unlock(&g_mutex);
        }   
        
        

        // 3. RENDU
        SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);   // couleur de fond gris
        SDL_RenderClear(renderer);

        double volts_per_div  = VOLT_SCALES[vs_index];            // parametre de la fenetre d'affichage
        double pixels_per_div = (double)plot_h / NDIV_Y;          // nombre de pixel par division
        double pixels_per_volt = pixels_per_div / volts_per_div;  //

        // Grille
        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);      // grille vertical
        for (int d = 0; d <= NDIV_X; d++) {
            int px = ox + d * plot_w / NDIV_X;
            SDL_RenderDrawLine(renderer, px, plot_top, px, plot_top + plot_h);
        }
        for (int d = 0; d <= NDIV_Y; d++) {                     // grille horizontale
            int py = plot_top + d * plot_h / NDIV_Y;
            SDL_RenderDrawLine(renderer, ox, py, ox + plot_w, py);
        }

        // Axes principaux
        SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
        SDL_RenderDrawLine(renderer, ox, oy, ox + plot_w, oy);   // axe 0V
        SDL_RenderDrawLine(renderer, ox, plot_top, ox, plot_top + plot_h);

        // Graduations + étiquettes
        if (font) {
            SDL_Color blanc = {200, 200, 200, 255};
            SDL_Color rouge = {220, 80, 80, 255};

            // Y
            for (int d = -NDIV_Y / 2; d <= NDIV_Y / 2; d++) {
                int py = oy - (int)(d * pixels_per_div);
                SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
                SDL_RenderDrawLine(renderer, ox - 4, py, ox + 4, py);
                char lbl[16];                                                  // numero de la graduation
                snprintf(lbl, sizeof(lbl), "%.2fV", d * volts_per_div);
                SDL_Surface *s = TTF_RenderUTF8_Blended(font, lbl, blanc);     //crée la surface pour le numero de la graduation
                if (s) {
                    SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
                    SDL_Rect r = {ox - 58, py - 7, 52, 14};
                    SDL_RenderCopy(renderer, t, NULL, &r);
                    SDL_DestroyTexture(t);
                    SDL_FreeSurface(s);
                }
            }

            // X (divisions temps)
            for (int d = 0; d <= NDIV_X; d++) {
                int px = ox + d * plot_w / NDIV_X;
                double t_val = d * secs_per_div;                            // affiche des valeurs dans les bonnes unité
                char lbl[16]; 
                if (t_val >= 1.0)        
                  snprintf(lbl, sizeof(lbl), "%.1fs",  t_val);
                else if (t_val >= 0.001) 
                  snprintf(lbl, sizeof(lbl), "%.1fms", t_val * 1000.0);
                else                     
                  snprintf(lbl, sizeof(lbl), "%.0fµs", t_val * 1e6);
                SDL_Surface *s = TTF_RenderUTF8_Blended(font, lbl, blanc);
                if (s) {
                    SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
                    SDL_Rect r = {px - 15, plot_top + plot_h + 5, 40, 14};
                    SDL_RenderCopy(renderer, t, NULL, &r);
                    SDL_DestroyTexture(t);
                    SDL_FreeSurface(s);
                }
            }

            // Information sur les bases  
            char tb_str[32], vs_str[32];
            format_timebase(tb_str, sizeof(tb_str), secs_per_div);
            snprintf(vs_str, sizeof(vs_str), "%.2f V/div", volts_per_div);

            // Base de temps
            SDL_Surface *s1 = TTF_RenderUTF8_Blended(font, tb_str, rouge);
            if (s1) {
                SDL_Texture *t1 = SDL_CreateTextureFromSurface(renderer, s1);
                SDL_Rect r1 = {ox + 10, 8, 130, 16};
                SDL_RenderCopy(renderer, t1, NULL, &r1);
                SDL_DestroyTexture(t1);
                SDL_FreeSurface(s1);
            }
            // Échelle Y
            SDL_Surface *s2 = TTF_RenderUTF8_Blended(font, vs_str, rouge);
            if (s2) {
                SDL_Texture *t2 = SDL_CreateTextureFromSurface(renderer, s2);
                SDL_Rect r2 = {ox + 160, 8, 100, 16};
                SDL_RenderCopy(renderer, t2, NULL, &r2);
                SDL_DestroyTexture(t2);
                SDL_FreeSurface(s2);
            }
            // PAUSE
            if (paused) {
                SDL_Color yellow = {255, 200, 0, 255};
                SDL_Surface *sp = TTF_RenderUTF8_Blended(font, "[ PAUSE ]", yellow);
                if (sp) {
                    SDL_Texture *tp = SDL_CreateTextureFromSurface(renderer, sp);
                    SDL_Rect rp = {width / 2 - 30, 8, 80, 16};
                    SDL_RenderCopy(renderer, tp, NULL, &rp); // Corrigé : tp à la place de rp
                    SDL_DestroyTexture(tp);
                    SDL_FreeSurface(sp);
                }
            }
            // TRIGGER
            if (g_stop_acquisition) {
                SDL_Color yellow = {255, 200, 0, 255};
                SDL_Surface *sp = TTF_RenderUTF8_Blended(font, "[ TRIGGER ]", yellow);
                if (sp) {
                    SDL_Texture *tp = SDL_CreateTextureFromSurface(renderer, sp);
                    SDL_Rect rp = {width/ 2 - 30, 8, 80, 16};
                    SDL_RenderCopy(renderer, tp, NULL, &rp); // Corrigé : tp à la place de rp
                    SDL_DestroyTexture(tp);
                    SDL_FreeSurface(sp);
                }
            }
            
            // Samples affichés   nombre de valeurs affichée
            char info[48];
            snprintf(info, sizeof(info), "%d samples | SR: %.0f Hz",
                     snap_count, g_sample_rate);
            SDL_Surface *si = TTF_RenderUTF8_Blended(font, info, blanc);
            if (si) {
                SDL_Texture *ti = SDL_CreateTextureFromSurface(renderer, si);
                SDL_Rect ri = {width - 260, 8, 240, 16};
                SDL_RenderCopy(renderer, ti, NULL, &ri);
                SDL_DestroyTexture(ti);
                SDL_FreeSurface(si);
            }
        }

        // ── Tracé du signal ──────────────────────────────────────
        // On mappe snap_count samples sur plot_w pixels
        SDL_SetRenderDrawColor(renderer, 50, 220, 50, 255);  // vert oscilloscope
        if(!g_stop_acquisition){
        if (snap_count >= 2) {

            
            for (int px = 0; px < plot_w - 1; px++) {
                // Index dans snap proportionnel à px        on prends la partie entiere pour avoir l'index dans le buffer de la snapshot
                int i1 = (int)((double) px      / (plot_w - 1) * (snap_count - 1));       // pour l'instant on va prendre des point a intervalle regulier proportionnellement
                int i2 = (int)((double)(px + 1) / (plot_w - 1) * (snap_count - 1));       // on pourra plus tard changer la methode d'approche
                if (i2 >= snap_count) 
                    i2 = snap_count - 1;
                    
                double v1;
                double v2;
                if(snap_count > plot_w) {  
                double max = snap[i1];
                double min = snap[i1];
                for(int i=i1 ; i<i2 ; i++ ){
                    if(snap[i]>max)
                        max=snap[i];
                    if(snap[i]<min) 
                        min = snap[i];
                }
                v1 = adc_to_volts(max);
                v2 = adc_to_volts(min);
                }else{
                    v1 = adc_to_volts(snap[i1]);
                    v2 = adc_to_volts(snap[i2]);

                }
                
                int y1 = oy - (int)(v1 * pixels_per_volt);    // conversions des valeurs en position sur la fenetre SDL
                int y2 = oy - (int)(v2 * pixels_per_volt);

                // limite dans la zone de tracé
                if (y1 < plot_top) 
                    y1 = plot_top;
                if (y1 > plot_top + plot_h) 
                    y1 = plot_top + plot_h;
                if (y2 < plot_top) 
                    y2 = plot_top;
                if (y2 > plot_top + plot_h) 
                    y2 = plot_top + plot_h;
                if(snap_count > plot_w) {
                SDL_RenderDrawLine(renderer,                  // on incremente simple px pour le tracer comme on a deja definit le nombre de pixel a affiché
                    ox + px,     y1,                            
                    ox + px , y2);
                } else{
                SDL_RenderDrawLine(renderer , ox+ px , y1 , ox +px +1 , y2);
            }}

        }}
        if(g_stop_acquisition){
           // pthread_mutex_lock(&g_mutex);
            for (int px = 0; px < plot_w - 1; px++) {
                // Index dans snap proportionnel à px        on prends la partie entiere pour avoir l'index dans le buffer de la snapshot
                int i1 = (int)((double) px      * (BUFFER_TRIGGER -1)) / (plot_w - 1) ;       // pour l'instant on va prendre des point a intervalle regulier proportionnellement
                int i2 = (int)((double)(px + 1)  * (BUFFER_TRIGGER -1))/ (plot_w - 1);       // on pourra plus tard changer la methode d'approche
                if (i2 >= BUFFER_TRIGGER) 
                    i2 = BUFFER_TRIGGER - 1;
                    
                double v1;
                double v2;
                if(BUFFER_TRIGGER > plot_w) {  
                double max = trig[i1];
                double min = trig[i1];
                for(int i=i1 ; i<i2 ; i++ ){
                    if(trig[i]>max)
                        max=trig[i];
                    if(trig[i]<min) 
                        min = trig[i];
                }
                v1 = adc_to_volts(max);
                v2 = adc_to_volts(min);
                }else{
                    v1 = adc_to_volts(trig[i1]);
                    v2 = adc_to_volts(trig[i2]);

                }
                
                int y1 = oy - (int)(v1 * pixels_per_volt);    // conversions des valeurs en position sur la fenetre SDL
                int y2 = oy - (int)(v2 * pixels_per_volt);
                int trigger_index = (int)(POURCENTAGE_AVANT * BUFFER_TRIGGER);

                int trigger_px = (trigger_index * (plot_w - 1))/ (BUFFER_TRIGGER - 1);

                // limite dans la zone de tracé
                if (y1 < plot_top) 
                    y1 = plot_top;
                if (y1 > plot_top + plot_h) 
                    y1 = plot_top + plot_h;
                if (y2 < plot_top) 
                    y2 = plot_top;
                if (y2 > plot_top + plot_h) 
                    y2 = plot_top + plot_h;

                SDL_SetRenderDrawColor(renderer, 55 , 200 , 55 , 200);
                if(px == trigger_px){
                    SDL_SetRenderDrawColor(renderer, 200 , 55 , 55 , 200);
                    int tx = ox + px;  // position x du trigger
                    int ty = oy;               // haut de la zone de tracé

                    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255); // jaune

                  for(int i = 0; i < 10; i++) {
                    SDL_RenderDrawLine(
                    renderer,
                    tx - i,
                    ty + i,
                    tx + i,
                    ty + i
                    );
}               
                }
                
                if(BUFFER_TRIGGER > plot_w) {
                SDL_RenderDrawLine(renderer,                  // on incremente simple px pour le tracer comme on a deja definit le nombre de pixel a affiché
                    ox + px,     y1,                            
                    ox + px , y2);

        } else{
                SDL_RenderDrawLine(renderer , ox+ px , y1 , ox +px +1 , y2);
        
        }}
    
    //
    // pthread_mutex_unlock(&g_mutex);
}

        // ── Curseurs différentiels ─────────────────────────────
        if (diff_mode) {
            SDL_Color jaune = {255, 220, 0, 255};
            SDL_Color cyan  = {0, 220, 255, 255};

            // Curseur 1 (jaune)
            if (cur1_x >= ox && cur1_x <= ox + plot_w) {
                SDL_SetRenderDrawColor(renderer, 255, 220, 0, 255);
                SDL_RenderDrawLine(renderer, cur1_x, plot_top, cur1_x, plot_top + plot_h);
                if (font) {
                    SDL_Surface *s = TTF_RenderUTF8_Blended(font, "1", jaune);
                    if (s) {
                        SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
                        SDL_Rect r = {cur1_x + 3, plot_top + 2, 10, 14};
                        SDL_RenderCopy(renderer, t, NULL, &r);
                        SDL_DestroyTexture(t);
                        SDL_FreeSurface(s);
                    }
                }
            }
            // Curseur 2 (cyan)
            if (cur2_x >= ox && cur2_x <= ox + plot_w) {
                SDL_SetRenderDrawColor(renderer, 0, 220, 255, 255);
                SDL_RenderDrawLine(renderer, cur2_x, plot_top, cur2_x, plot_top + plot_h);
                if (font) {
                    SDL_Surface *s = TTF_RenderUTF8_Blended(font, "2", cyan);
                    if (s) {
                        SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
                        SDL_Rect r = {cur2_x + 3, plot_top + 2, 10, 14};
                        SDL_RenderCopy(renderer, t, NULL, &r);
                        SDL_DestroyTexture(t);
                        SDL_FreeSurface(s);
                    }
                }
            }

            // Calcul du Delta t, Delta V et de la fréquence f
            if (font && cur1_x != -1 && cur2_x != -1) {
                // Calcul du temps absolu pour chaque curseur
                double t1 = (double)(cur1_x - ox) / plot_w * total_secs;
                double t2 = (double)(cur2_x - ox) / plot_w * total_secs;
                double dt = t2 - t1; // Reste mathématiquement correct (positif si cur2 à droite)
                double adt = fabs(dt);
                double v1 ,v2 ;

                // calcul correct des indices dans le tableau snap correspondant AU PIXEL AFFICHÉ
                // Puisque le signal est tracé en associant chaque pixel 'px' à un index dans snap :
                int px1 = cur1_x - ox;
                int px2 = cur2_x - ox;

              int i1, i2;
            if (g_stop_acquisition) {
                i1 = (int)((double)px1 / (plot_w - 1) * (BUFFER_TRIGGER - 1));
                i2 = (int)((double)px2 / (plot_w - 1) * (BUFFER_TRIGGER - 1));
            if (i1 < 0) 
                i1 = 0;
            if (i1 >= BUFFER_TRIGGER) 
                i1 = BUFFER_TRIGGER - 1;
            if (i2 < 0) 
                i2 = 0;
            if (i2 >= BUFFER_TRIGGER) 
                i2 = BUFFER_TRIGGER - 1;
            v1 = adc_to_volts(trig[i1]);
            v2 = adc_to_volts(trig[i2]);
        } else {
            i1 = (int)((double)px1 / (plot_w - 1) * (snap_count - 1));
            i2 = (int)((double)px2 / (plot_w - 1) * (snap_count - 1));
        if (i1 < 0) 
            i1 = 0;
        if (snap_count > 0 && i1 >= snap_count) 
            i1 = snap_count - 1;
        if (i2 < 0) 
            i2 = 0;
        if (snap_count > 0 && i2 >= snap_count) 
            i2 = snap_count - 1;
        v1 = adc_to_volts(snap[i1]);
        v2 = adc_to_volts(snap[i2]);
}
                double dv = v2 - v1;

                char dt_str[32], dv_str[32], f_str[32];
                
                // Affichage du Delta t avec le bon signe
                if (adt >= 1.0)        
                    snprintf(dt_str, sizeof(dt_str), "Δt=%.3fs",  dt);
                else if (adt >= 0.001) 
                    snprintf(dt_str, sizeof(dt_str), "Δt=%.2fms", dt * 1000.0);
                else                   
                    snprintf(dt_str, sizeof(dt_str), "Δt=%.1fµs", dt * 1e6);

                snprintf(dv_str, sizeof(dv_str), "ΔV=%.3fV", dv);

                // Calcul de la fréquence sur la valeur absolue de Delta t
                if (adt > 1e-9) { // Sécurité à 1 nanoseconde près
                    double f = 1.0 / adt;
                    if (f >= 1e6)      
                        snprintf(f_str, sizeof(f_str), "f=%.2fMHz", f / 1e6);
                    else if (f >= 1e3) 
                        snprintf(f_str, sizeof(f_str), "f=%.2fkHz", f / 1e3);
                    else               
                        snprintf(f_str, sizeof(f_str), "f=%.3fHz",  f);
                } else {
                    snprintf(f_str, sizeof(f_str), "f=---");
                }

                char info[128];
                snprintf(info, sizeof(info), "%s   %s  %s ", dt_str, dv_str , f_str);
                
                SDL_Color cyan_panel = {0, 255, 255, 255};
                SDL_Surface *sd = TTF_RenderUTF8_Blended(font, info, cyan_panel);
                if (sd) {
                    SDL_Texture *td = SDL_CreateTextureFromSurface(renderer, sd);
                    SDL_Rect rd = {ox + 10, 35, sd->w, sd->h};
                    SDL_RenderCopy(renderer, td, NULL, &rd);
                    SDL_DestroyTexture(td);
                    SDL_FreeSurface(sd);
                }
            }        }

        // Curseur de souris dynamique
        int mx, my;
        SDL_GetMouseState(&mx, &my);
        SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
        SDL_RenderDrawLine(renderer, ox, my, ox + plot_w, my);             
        SDL_RenderDrawLine(renderer, mx, plot_top, mx, plot_top + plot_h);

        if (font && mx >= ox && mx <= ox + plot_w) {
            double cur_t = (double)(mx - ox) / plot_w * total_secs;     // valeur des curseurs (conversion)
            double cur_v = (double)(oy - my) / pixels_per_volt;
            char coord[64];
            if (cur_t >= 0.001)
                snprintf(coord, sizeof(coord), "t=%.2fms  v=%.3fV", cur_t * 1000.0, cur_v);
            else
                snprintf(coord, sizeof(coord), "t=%.1fµs  v=%.3fV", cur_t * 1e6, cur_v);
                
            SDL_Color gris = {200, 200, 200, 255};
            SDL_Surface *cs = TTF_RenderUTF8_Blended(font, coord, gris);
            if (cs) {
                SDL_Texture *ct = SDL_CreateTextureFromSurface(renderer, cs);
                SDL_Rect r = {mx + 12, my - 18, cs->w, cs->h}; // Corrigé : cs->w et cs->h pour éviter les distorsions
                SDL_RenderCopy(renderer, ct, NULL, &r);
                SDL_DestroyTexture(ct);
                SDL_FreeSurface(cs);
            }
        }
        // Fond de la boîte (rouge si actif, gris sinon)
    SDL_SetRenderDrawColor(renderer, seuil_editing ? 80 : 40, 40, 40, 255);
    SDL_RenderFillRect(renderer, &seuil_box);
    SDL_SetRenderDrawColor(renderer, seuil_editing ? 220 : 100, 100, 100, 255);
    SDL_RenderDrawRect(renderer, &seuil_box);

// Texte affiché
    char seuil_label[32];
    SDL_Color gris = {200, 200, 200, 255};
    snprintf(seuil_label, sizeof(seuil_label), "S:%.2f", seuil_editing ? atof(seuil_str) : seuil);
    SDL_Surface *su = TTF_RenderUTF8_Blended(font , seuil_label, gris);
    if(su){
        SDL_Texture *s = SDL_CreateTextureFromSurface(renderer, su);
                SDL_Rect r = {seuil_box.x + 4, seuil_box.y + 3, su->w, su->h}; // Corrigé : cs->w et cs->h pour éviter les distorsions
                SDL_RenderCopy(renderer, s, NULL, &r);
                SDL_DestroyTexture(s);
                SDL_FreeSurface(su);

    }
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    free(snap);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}