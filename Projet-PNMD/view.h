/**
 * @file view.h
 * @brief Gestion du rendu graphique (SDL2) de l'oscilloscope.
 */

#ifndef VIEW_H
#define VIEW_H

#include <SDL.h>
#include <SDL_ttf.h>
#include "model.h"

/**
 * @brief Effectue un rendu complet d'une frame à partir du modèle.
 * @param renderer Pointeur vers le renderer SDL actif.
 * @param font Police TTF utilisée pour le texte.
 * @param m Pointeur vers le modèle contenant l'état de l'oscilloscope.
 * @param width Largeur actuelle de la fenêtre.
 * @param height Hauteur actuelle de la fenêtre.
 */
void view_render(SDL_Renderer *renderer, TTF_Font *font, OscModel *m, int width, int height);

#endif // VIEW_H
