

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "Traitement.h"
#include "time.h"
#include "serie-linux.h"
#include "display-2.h"

#define WIDTH 1280
#define HEIGHT 720
#define MAX_POINTS 50000


int display() {
  srand((unsigned int)time(NULL));

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    printf("Erreur SDL_Init : %s\n", SDL_GetError());
    return 1;
  }
  TTF_Init();

#ifdef __APPLE__
  TTF_Font *font = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", 11);
#else
  TTF_Font *font = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 11);
#endif

  if (!font) {
    printf("Erreur TTF_OpenFont: %s\n", TTF_GetError());
  }

  SDL_Window *window =
      SDL_CreateWindow("ADC - Moyenne Glissante (scroll=zoom, shift+scroll=zoom X)",
                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                       WIDTH, HEIGHT, 0);

  SDL_Renderer *renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

  // =====================================================
  // Buffers de données — stockent TOUT l'historique
  // times[i]           = horodatage en secondes
  // raw_values[i]      = signal brut (sinusoïde + bruit)
  // filtered_values[i] = sortie de moyenne_glissante()
  // =====================================================
  double times[MAX_POINTS];
  double filtered_values[MAX_POINTS];
  int num_points = 0;

  // =====================================================
  // Paramètres de zoom (modifiables avec la molette)
  // zoomX = pixels par seconde sur l'axe X
  // zoomY = pixels par unité sur l'axe Y
  // =====================================================
  double zoomX = 200.0;   // 200 pixels = 1 seconde
  double zoomY = 100.0;   // 100 pixels = 1 unité

  // Paramètres temporels
  double t = 0.0;
  double sample_dt = 0.005;    // intervalle d'échantillonnage (5ms)
  int samples_per_frame = 1;   // combien de points par frame de rendu

  // Zone de tracé
  int originX = 70;            // marge gauche (pour les graduations)
  int originY = HEIGHT / 2;    // axe horizontal au milieu
  int plotRight = WIDTH - 30;  // marge droite

  int running = 1;
  int paused = 0;
  init_liaison_serie();

  while (running) {
    // ==============================================
    // 1. ÉVÉNEMENTS — gestion du zoom et de la sortie
    // ==============================================
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        running = 0;
      }
      if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDLK_SPACE) {
          paused = !paused;
        }
        if (event.key.keysym.sym == SDLK_s) {
          running = 0;
        }
      }
      // Zoom avec la molette de la souris
      if (event.type == SDL_MOUSEWHEEL) {
        // Shift enfoncé → zoom X (axe du temps)
        // Sinon       → zoom Y (amplitude)
        if (SDL_GetModState() & KMOD_SHIFT) {
          // Zoom X : changer combien de secondes sont visibles
          if (event.wheel.y > 0)
            zoomX *= 1.15;  // scroll up   = zoom in (plus de détails)
          else
            zoomX *= 0.85;  // scroll down = zoom out (vue plus large)
          // Limiter le zoom
          if (zoomX < 10.0) zoomX = 10.0;
          if (zoomX > 5000.0) zoomX = 5000.0;
        } else {
          // Zoom Y : changer l'échelle de l'amplitude
          if (event.wheel.y > 0)
            zoomY *= 1.15;
          else
            zoomY *= 0.85;
          if (zoomY < 5.0) zoomY = 5.0;
          if (zoomY > 2000.0) zoomY = 2000.0;
        }
      }
    }

    // ==============================================
    // 2. GÉNÉRATION DE DONNÉES
    //    Chaque frame, on ajoute `samples_per_frame`
    //    nouveaux points au buffer
    // ==============================================

    if (!paused) {
      for (int s = 0; s < samples_per_frame && num_points < MAX_POINTS; s++) {
        // Signal brut : sinusoïde + bruit aléatoire
        double noise = ((rand() % 100) - 50) / 50.0;  // bruit ±1
       // double raw = 2.0 * sin(2.0 * M_PI * 0.5 * t) + noise * 0.3;
        double raw = (double)lecture_liaison_serie()*3.3/4095 ;

        // Filtrage par moyenne glissante
        double filtered = moyenne_glissante(raw);

        times[num_points] = t;
        filtered_values[num_points] = filtered;
        num_points++;

        t += sample_dt;
      }
    }

    // ==============================================
    // 3. CALCUL DE LA VUE VISIBLE
    //    Le graphe suit automatiquement les dernières
    //    données (comme un oscilloscope)
    // ==============================================
    double latest_time = (num_points > 0) ? times[num_points - 1] : 0;
    double visible_seconds = (plotRight - originX) / zoomX;
    double view_start = latest_time - visible_seconds;
    if (view_start < 0) view_start = 0;

    // ==============================================
    // 4. RENDU — effacer et redessiner
    // ==============================================
    // Fond blanc
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);

    // --- Calculer un pas de graduation adapté au zoom ---
    double y_step = 1.0;
    if (zoomY < 20) y_step = 5.0;
    else if (zoomY < 50) y_step = 2.0;
    else if (zoomY > 300) y_step = 0.5;

    double x_step = 1.0;
    if (zoomX > 500) x_step = 0.5;
    else if (zoomX > 200) x_step = 1.0;
    else if (zoomX > 50) x_step = 2.0;
    else x_step = 5.0;

    // --- Grilles de fond ---
    SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
    for (double v = -10; v <= 10; v += y_step) {
      int py = originY - (int)(v * zoomY);
      if (py < 10 || py > HEIGHT - 10) continue;
      SDL_RenderDrawLine(renderer, originX, py, plotRight, py);
    }
    double first_t = ceil(view_start / x_step) * x_step;
    for (double tv = first_t; tv <= view_start + visible_seconds; tv += x_step) {
      int px = originX + (int)((tv - view_start) * zoomX);
      if (px < originX || px > plotRight) continue;
      SDL_RenderDrawLine(renderer, px, 10, px, HEIGHT - 10);
    }

    // --- Axes ---
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    // Axe X (horizontal, au milieu)
    SDL_RenderDrawLine(renderer, originX, originY, plotRight, originY);
    // Axe Y (vertical, à gauche)
    SDL_RenderDrawLine(renderer, originX, 10, originX, HEIGHT - 10);

    // --- Graduations Y et X ---
    if (font) {
      SDL_Color black = {0, 0, 0, 255};

      // Y
      for (double v = -10; v <= 10; v += y_step) {
        int py = originY - (int)(v * zoomY);
        if (py < 10 || py > HEIGHT - 10) continue;

        // Trait de graduation
        SDL_RenderDrawLine(renderer, originX - 5, py, originX + 5, py);

        // Texte
        char label[16];
        snprintf(label, sizeof(label), "%.1fV", v); // ajouté : V
        SDL_Surface *surf = TTF_RenderText_Solid(font, label, black);
        if (surf) {
          SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
          SDL_Rect rect = {originX - 45, py - 7, 38, 14};
          SDL_RenderCopy(renderer, tex, NULL, &rect);
          SDL_DestroyTexture(tex);
          SDL_FreeSurface(surf);
        }
      }

      // X
      for (double tv = first_t; tv <= view_start + visible_seconds; tv += x_step) {
        int px = originX + (int)((tv - view_start) * zoomX);
        if (px < originX || px > plotRight) continue;

        SDL_RenderDrawLine(renderer, px, originY - 5, px, originY + 5);

        char label[16];
        snprintf(label, sizeof(label), "%.1fs", tv);
        SDL_Surface *surf = TTF_RenderText_Solid(font, label, black);
        if (surf) {
          SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
          SDL_Rect rect = {px - 15, originY + 8, 35, 14};
          SDL_RenderCopy(renderer, tex, NULL, &rect);
          SDL_DestroyTexture(tex);
          SDL_FreeSurface(surf);
        }
      }
    }

    // --- Trouver le premier point visible ---
    int first_visible = 0;
    for (int i = 0; i < num_points; i++) {
      if (times[i] >= view_start) {
        first_visible = (i > 0) ? i - 1 : 0;
        break;
      }
    }


    // --- Signal filtré — moyenne glissante (rouge, épais) ---
    SDL_SetRenderDrawColor(renderer, 220, 30, 30, 255);
    for (int i = first_visible + 1; i < num_points; i++) {
      int x1 = originX + (int)((times[i - 1] - view_start) * zoomX);
      int y1 = originY - (int)(filtered_values[i - 1] * zoomY);
      int x2 = originX + (int)((times[i] - view_start) * zoomX);
      int y2 = originY - (int)(filtered_values[i] * zoomY);

      if (x2 < originX) continue;
      if (x1 > plotRight) break;

      // Dessiner 3 lignes décalées pour simuler une ligne épaisse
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
        SDL_DestroyTexture(t2);
        SDL_FreeSurface(s2);
      }

      // Zoom info
      char zoom_info[64];
      snprintf(zoom_info, sizeof(zoom_info), "Zoom X:%.0f  Y:%.0f", zoomX, zoomY);
      SDL_Surface *s3 = TTF_RenderText_Solid(font, zoom_info, dark);
      if (s3) {
        SDL_Texture *t3 = SDL_CreateTextureFromSurface(renderer, s3);
        SDL_Rect r3 = {plotRight - 180, 55, 160, 16};
        SDL_RenderCopy(renderer, t3, NULL, &r3);
        SDL_DestroyTexture(t3);
        SDL_FreeSurface(s3);
      }
    }

    // --- Crosshair souris ---
    int mx, my;
    SDL_GetMouseState(&mx, &my);
    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
    SDL_RenderDrawLine(renderer, mx - 15, my, mx + 15, my);
    SDL_RenderDrawLine(renderer, mx, my - 15, mx, my + 15);

    // Afficher les coordonnées sous le curseur
    if (font && mx >= originX && mx <= plotRight) {
      double cursor_time = view_start + (mx - originX) / zoomX;
      double cursor_val = (originY - my) / zoomY;
      char coord[48];
      snprintf(coord, sizeof(coord), "t=%.2fs  v=%.2f", cursor_time, cursor_val);
      SDL_Color dark = {60, 60, 60, 255};
      SDL_Surface *cs = TTF_RenderText_Solid(font, coord, dark);
      if (cs) {
        SDL_Texture *ct = SDL_CreateTextureFromSurface(renderer, cs);
        SDL_Rect cr = {mx + 10, my - 20, 140, 14};
        SDL_RenderCopy(renderer, ct, NULL, &cr);
        SDL_DestroyTexture(ct);
        SDL_FreeSurface(cs);
      }
    }

    SDL_RenderPresent(renderer);
    SDL_Delay(16);  // ~60 FPS
  }

  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  TTF_Quit();
  SDL_Quit();
  return 0;
}