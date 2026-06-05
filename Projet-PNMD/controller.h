#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <SDL.h>
#include "model.h"

// Traite tous les événements SDL et met à jour le modèle en conséquence
void controller_handle_events(OscModel *m, SDL_Window *window);

#endif // CONTROLLER_H
