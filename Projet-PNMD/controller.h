/**
 * @file controller.h
 * @brief Gestion des événements utilisateurs (clavier, souris) et mise à jour du modèle.
 */

#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <SDL.h>
#include "model.h"

/**
 * @brief Traite tous les événements SDL et met à jour le modèle en conséquence.
 * @param m Pointeur vers l'état complet de l'oscilloscope (OscModel).
 * @param window Pointeur vers la fenêtre SDL active.
 */
void controller_handle_events(OscModel *m, SDL_Window *window);

#endif // CONTROLLER_H
