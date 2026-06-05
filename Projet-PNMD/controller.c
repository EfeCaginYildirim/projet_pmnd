/**
 * @file controller.c
 * @brief Implémentation de la gestion des événements SDL (clavier, souris) pour l'oscilloscope.
 */

#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "controller.h"
#include "model.h"

// Référence externe pour le mode plein écran
extern int fullscreen;

void controller_handle_events(OscModel *m, SDL_Window *window) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {

        if (ev.type == SDL_QUIT)
            m->running = 0;

        // ── Clavier ──────────────────────────────────────────────
        if (ev.type == SDL_KEYDOWN) {
            if (ev.key.keysym.sym == SDLK_SPACE)
                m->paused = !m->paused;

            if (ev.key.keysym.sym == SDLK_s)
                m->running = 0;

            // Flèches gauche/droite : base de temps
            if (ev.key.keysym.sym == SDLK_LEFT  && m->tb_index > 0)
                m->tb_index--;
            if (ev.key.keysym.sym == SDLK_RIGHT && m->tb_index < N_TIME_BASES - 1)
                m->tb_index++;

            // Flèches haut/bas : échelle Y
            if (ev.key.keysym.sym == SDLK_UP   && m->vs_index > 0)
                m->vs_index--;
            if (ev.key.keysym.sym == SDLK_DOWN && m->vs_index < N_VOLT_SCALES - 1)
                m->vs_index++;

            // K : reset trigger
            if (ev.key.keysym.sym == SDLK_k) {
                g_trigger_mode = 0;
                trigger        = 0;
                trigger_index  = 0;
            }

            // F11 : plein écran
            if (ev.key.keysym.sym == SDLK_F11) {
                fullscreen = !fullscreen;
                if (fullscreen)
                    SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);
                else
                    SDL_SetWindowFullscreen(window, 0);
            }

            // M : activer / désactiver les curseurs différentiels
            if (ev.key.keysym.sym == SDLK_m) {
                m->diff_mode = !m->diff_mode;
                if (!m->diff_mode) {
                    m->cur1_x        = -1;
                    m->cur2_x        = -1;
                    m->cur1_dragging = 0;
                    m->cur2_dragging = 0;
                } else {
                    m->cur1_x = m->ox + m->plot_w / 3;
                    m->cur2_x = m->ox + (2 * m->plot_w) / 3;
                }
            }

            // Édition du seuil : backspace / entrée
            if (m->seuil_editing) {
                if (ev.key.keysym.sym == SDLK_BACKSPACE && strlen(m->seuil_str) > 0)
                    m->seuil_str[strlen(m->seuil_str) - 1] = '\0';
                if (ev.key.keysym.sym == SDLK_RETURN) {
                    seuil            = atof(m->seuil_str);
                    m->seuil_editing = 0;
                    SDL_StopTextInput();
                }
            }
        }

        // ── Molette ──────────────────────────────────────────────
        if (ev.type == SDL_MOUSEWHEEL) {
            if (SDL_GetModState() & KMOD_SHIFT) {
                // Shift + molette → échelle Y
                if (ev.wheel.y > 0 && m->vs_index > 0)
                    m->vs_index--;
                if (ev.wheel.y < 0 && m->vs_index < N_VOLT_SCALES - 1)
                    m->vs_index++;
            } else if (!g_trigger_mode) {
                // Molette seule → base de temps
                if (ev.wheel.y > 0 && m->tb_index > 0)
                    m->tb_index--;
                if (ev.wheel.y < 0 && m->tb_index < N_TIME_BASES - 1)
                    m->tb_index++;
            }
        }

        // ── Clic souris ──────────────────────────────────────────
        if (ev.type == SDL_MOUSEBUTTONDOWN) {
            int mx = ev.button.x;
            int my = ev.button.y;

            // Clic dans la boîte seuil ?
            if (mx >= m->seuil_box.x && mx <= m->seuil_box.x + m->seuil_box.w &&
                my >= m->seuil_box.y && my <= m->seuil_box.y + m->seuil_box.h) {
                m->seuil_editing  = 1;
                m->seuil_str[0]   = '\0';
                SDL_StartTextInput();
            } else {
                m->seuil_editing = 0;
                SDL_StopTextInput();

                // Drag des curseurs différentiels
                if (m->diff_mode && ev.button.button == SDL_BUTTON_LEFT) {
                    if (my >= m->plot_top && my <= m->plot_top + m->plot_h) {
                        if (abs(mx - m->cur1_x) <= 10)
                            m->cur1_dragging = 1;
                        else if (abs(mx - m->cur2_x) <= 10)
                            m->cur2_dragging = 1;
                    }
                }
            }
        }

        // ── Saisie texte (seuil) ─────────────────────────────────
        if (m->seuil_editing && ev.type == SDL_TEXTINPUT) {
            if (strlen(m->seuil_str) < 15)
                strncat(m->seuil_str, ev.text.text, 1);
        }

        // ── Relâchement bouton / mouvement (drag curseurs) ───────
        if (m->diff_mode) {
            if (ev.type == SDL_MOUSEBUTTONUP && ev.button.button == SDL_BUTTON_LEFT) {
                m->cur1_dragging = 0;
                m->cur2_dragging = 0;
            }

            if (ev.type == SDL_MOUSEMOTION) {
                int mx = ev.motion.x;
                if (mx < m->ox + 1)              mx = m->ox + 1;
                if (mx > m->ox + m->plot_w - 2)  mx = m->ox + m->plot_w - 2;

                if (m->cur1_dragging)      m->cur1_x = mx;
                else if (m->cur2_dragging) m->cur2_x = mx;
            }
        }
    }
}
