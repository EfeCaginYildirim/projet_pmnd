/**
 * @file display2.c
 * @brief Implémentation de la boucle principale d'affichage SDL2.
 */

#include <SDL.h>
#include <SDL_ttf.h>
#include <stdio.h>
#include "display2.h"
#include "model.h"
#include "controller.h"
#include "view.h"

int fullscreen = 0;

int display2() {

    // ── Initialisation SDL ────────────────────────────────────────
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("Erreur SDL_Init : %s\n", SDL_GetError());
        return 1;
    }
    TTF_Init();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

#ifdef __APPLE__
    TTF_Font *font = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", 11);
#else
    TTF_Font *font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 11);
#endif
    if (!font)
        printf("Avertissement TTF_OpenFont: %s\n", TTF_GetError());

    SDL_Window *window = SDL_CreateWindow(
        "Oscilloscope numérique (scroll = base de temps, Shift+scroll = Volts/div, f11 fullscreen , M = Curseur , K = quitter mode trigger , space = pause)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIDTH, HEIGHT, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    // ── Initialisation du modèle ──────────────────────────────────
    OscModel m;
    model_init(&m);

    // ── Boucle principale ─────────────────────────────────────────
    while (m.running) {

        int width, height;
        SDL_GetWindowSize(window, &width, &height);

        // 1. Géométrie (dépend de la taille courante de la fenêtre)
        model_update_geometry(&m, width, height);

        // 2. Grandeurs temporelles
        model_update_timings(&m);

        // 3. Contrôleur : traitement des événements → mise à jour du modèle
        controller_handle_events(&m, window);

        // 4. Mise à jour du snapshot depuis le buffer partagé
        model_update_snapshot(&m);

        // 5. Vue : rendu complet
        view_render(renderer, font, &m, width, height);

        SDL_Delay(16);
    }

    // ── Nettoyage ─────────────────────────────────────────────────
    model_free(&m);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
