#ifndef VIEW_H
#define VIEW_H

#include <SDL.h>
#include <SDL_ttf.h>
#include "model.h"

// Effectue un rendu complet d'une frame à partir du modèle
void view_render(SDL_Renderer *renderer, TTF_Font *font, OscModel *m, int width, int height);

#endif // VIEW_H
