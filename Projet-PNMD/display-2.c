
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h> // <-- Ajout pour les threads
#include <time.h>

#include "Traitement.h"
#include "Serie.h"
#include "display-2.h"

// =====================================================
// VARIABLES PARTAGÉES (Importées depuis ton main.c via 'extern')
// =====================================================
extern pthread_mutex_t cadenas;
extern pthread_cond_t beeper1;
extern int buffer[];
extern int position_lecture;
extern int nb_elements;
#define TAILLE_BUFFER 10024 // Doit être la même taille que dans main.c

#define WIDTH 1280
#define HEIGHT 720
#define MAX_POINTS 50000

// =====================================================
// LA FONCTION DU THREAD ÉCRAN
// =====================================================
//Renommage de display en affichage_pc

void *affichage_pc(void *arg) {
  srand((unsigned int)time(NULL));

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    printf("Erreur SDL_Init : %s\n", SDL_GetError());
    return NULL; // Return NULL pour un thread
  }
  TTF_Init();

  // Gestion des polices selon l'OS (Ajout de la compatibilité Linux)
#ifdef __APPLE__
  TTF_Font *font = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", 11);
#elif defined(__linux__)
  // Chemin classique sur Ubuntu/Debian. Pense à faire : sudo apt install fonts-dejavu
  TTF_Font *font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 11);
#else
  TTF_Font *font = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 11);
#endif

  if (!font) {
    printf("Erreur TTF_OpenFont: %s\n", TTF_GetError());
  }

  SDL_Window *window =
      SDL_CreateWindow("ADC - Oscilloscope Multithread",
                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                       WIDTH, HEIGHT, 0);

  SDL_Renderer *renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

  double times[MAX_POINTS];
  double filtered_values[MAX_POINTS];
  int num_points = 0;

  double zoomX = 200.0;
  double zoomY = 100.0;
  double t = 0.0;
  double sample_dt = 0.005;

  int originX = 70;
  int originY = HEIGHT / 2;
  int plotRight = WIDTH - 30;

  int running = 1;

  while (running) {
    // 1. ÉVÉNEMENTS (Croix rouge, Molette de la souris)
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) running = 0;
      if (event.type == SDL_MOUSEWHEEL) {
        if (SDL_GetModState() & KMOD_SHIFT) {
          if (event.wheel.y > 0) zoomX *= 1.15; else zoomX *= 0.85;
          if (zoomX < 10.0) zoomX = 10.0;
          if (zoomX > 5000.0) zoomX = 5000.0;
        } else {
          if (event.wheel.y > 0) zoomY *= 1.15; else zoomY *= 0.85;
          if (zoomY < 5.0) zoomY = 5.0;
          if (zoomY > 2000.0) zoomY = 2000.0;
        }
      }
    }

    // ==============================================
    // 2. RÉCUPÉRATION SÉCURISÉE DES DONNÉES (Le Lock)
    // ==============================================
    pthread_mutex_lock(&cadenas); // 🔒 ON BLOQUE LE BUFFER

    // On lit ce qui est disponible (jusqu'à 100 points max par image pour garder les 60 FPS)
    int points_lus_ce_tour = 0;
    while (nb_elements > 0 && points_lus_ce_tour < 100 && num_points < MAX_POINTS) {
        
        // On récupère la vraie valeur depuis le buffer partagé de main.c
        int valeur_brute = buffer[position_lecture];
        position_lecture = (position_lecture + 1) % TAILLE_BUFFER;
        nb_elements--;
        points_lus_ce_tour++; 

        // On convertit en tension et on filtre avec la fonction de correspindant
        // il faut juste décommenter la ligne suivant  pour avoir la courbe lissée e
        double raw = (double)valeur_brute * 3.3 / 4095.0;
        //double filtered = moyenne_glissante(raw); //LIGNE À DECOMMENTER POUR AVOIR LA COURBE LISSÉE

        // On sauvegarde pour l'affichage
        times[num_points] = t;
        filtered_values[num_points] = raw ;//filtered;
        //filtered_values[num_points] = filtered;//LIGNE À DECOMMENTER POUR AVOIR LA COURBE LISSÉE
        num_points++;
        t += sample_dt;
    }

    // On prévient le producteur (STM32) qu'on a fait de la place
    pthread_cond_signal(&beeper1);
    
    pthread_mutex_unlock(&cadenas); // 🔓 ON DÉBLOQUE LE BUFFER


    // ==============================================
    // 3. CALCUL DE LA VUE ET RENDU (Peinture SDL)
    // ==============================================
    double latest_time = (num_points > 0) ? times[num_points - 1] : 0;
    double visible_seconds = (plotRight - originX) / zoomX;
    double view_start = latest_time - visible_seconds;
    if (view_start < 0) view_start = 0;

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawLine(renderer, originX, originY, plotRight, originY);
    SDL_RenderDrawLine(renderer, originX, 10, originX, HEIGHT - 10);

    if (font) {
      SDL_Color black = {0, 0, 0, 255};
      double y_step = 1.0;
      if (zoomY < 20) y_step = 5.0; else if (zoomY < 50) y_step = 2.0; else if (zoomY > 300) y_step = 0.5;

      for (double v = -10; v <= 10; v += y_step) {
        int py = originY - (int)(v * zoomY);
        if (py < 10 || py > HEIGHT - 10) continue;
        SDL_RenderDrawLine(renderer, originX - 5, py, originX + 5, py);

        char label[16]; snprintf(label, sizeof(label), "%.1f", v);
        SDL_Surface *surf = TTF_RenderText_Solid(font, label, black);
        if (surf) {
          SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
          SDL_Rect rect = {originX - 45, py - 7, 38, 14};
          SDL_RenderCopy(renderer, tex, NULL, &rect);
          SDL_DestroyTexture(tex); SDL_FreeSurface(surf);
        }
      }

      double x_step = 1.0;
      if (zoomX > 500) x_step = 0.5; else if (zoomX > 200) x_step = 1.0; else if (zoomX > 50) x_step = 2.0; else x_step = 5.0;
      double first_t = ceil(view_start / x_step) * x_step;
      for (double tv = first_t; tv <= latest_time; tv += x_step) {
        int px = originX + (int)((tv - view_start) * zoomX);
        if (px < originX || px > plotRight) continue;
        SDL_RenderDrawLine(renderer, px, originY - 5, px, originY + 5);

        char label[16]; snprintf(label, sizeof(label), "%.1fs", tv);
        SDL_Surface *surf = TTF_RenderText_Solid(font, label, black);
        if (surf) {
          SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
          SDL_Rect rect = {px - 15, originY + 8, 35, 14};
          SDL_RenderCopy(renderer, tex, NULL, &rect);
          SDL_DestroyTexture(tex); SDL_FreeSurface(surf);
        }
      }
    }

    int first_visible = 0;
    for (int i = 0; i < num_points; i++) {
      if (times[i] >= view_start) { first_visible = (i > 0) ? i - 1 : 0; break; }
    }

    SDL_SetRenderDrawColor(renderer, 220, 30, 30, 255);
    for (int i = first_visible + 1; i < num_points; i++) {
      int x1 = originX + (int)((times[i - 1] - view_start) * zoomX);
      int y1 = originY - (int)(filtered_values[i - 1] * zoomY);
      int x2 = originX + (int)((times[i] - view_start) * zoomX);
      int y2 = originY - (int)(filtered_values[i] * zoomY);

      if (x2 < originX) continue;
      if (x1 > plotRight) break;

      SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
      SDL_RenderDrawLine(renderer, x1, y1 - 1, x2, y2 - 1);
      SDL_RenderDrawLine(renderer, x1, y1 + 1, x2, y2 + 1);
    }

    if (font) {
      SDL_Color red = {220, 30, 30, 255};
      SDL_Color dark = {60, 60, 60, 255};
      SDL_Surface *s2 = TTF_RenderText_Solid(font, "--- Moyenne glissante", red);
      if (s2) {
        SDL_Texture *t2 = SDL_CreateTextureFromSurface(renderer, s2);
        SDL_Rect r2 = {plotRight - 180, 35, 160, 16};
        SDL_RenderCopy(renderer, t2, NULL, &r2);
        SDL_DestroyTexture(t2); SDL_FreeSurface(s2);
      }
      char zoom_info[64]; snprintf(zoom_info, sizeof(zoom_info), "Zoom X:%.0f  Y:%.0f", zoomX, zoomY);
      SDL_Surface *s3 = TTF_RenderText_Solid(font, zoom_info, dark);
      if (s3) {
        SDL_Texture *t3 = SDL_CreateTextureFromSurface(renderer, s3);
        SDL_Rect r3 = {plotRight - 180, 55, 160, 16};
        SDL_RenderCopy(renderer, t3, NULL, &r3);
        SDL_DestroyTexture(t3); SDL_FreeSurface(s3);
      }
    }

    int mx, my;
    SDL_GetMouseState(&mx, &my);
    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
    SDL_RenderDrawLine(renderer, mx - 15, my, mx + 15, my);
    SDL_RenderDrawLine(renderer, mx, my - 15, mx, my + 15);

    if (font && mx >= originX && mx <= plotRight) {
      double cursor_time = view_start + (mx - originX) / zoomX;
      double cursor_val = (originY - my) / zoomY;
      char coord[48]; snprintf(coord, sizeof(coord), "t=%.2fs  v=%.2f", cursor_time, cursor_val);
      SDL_Color dark = {60, 60, 60, 255};
      SDL_Surface *cs = TTF_RenderText_Solid(font, coord, dark);
      if (cs) {
        SDL_Texture *ct = SDL_CreateTextureFromSurface(renderer, cs);
        SDL_Rect cr = {mx + 10, my - 20, 140, 14};
        SDL_RenderCopy(renderer, ct, NULL, &cr);
        SDL_DestroyTexture(ct); SDL_FreeSurface(cs);
      }
    }

    SDL_RenderPresent(renderer);
    SDL_Delay(16);  // ~60 FPS
  }

  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  TTF_Quit();
  SDL_Quit();
  
  return NULL; // Fin du thread
}