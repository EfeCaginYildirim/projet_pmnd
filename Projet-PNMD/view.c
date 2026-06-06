#include <stdio.h>
#include <string.h>
#include <math.h>
/**
 * @file view.c
 * @brief Implémentation du rendu graphique SDL2 pour l'oscilloscope.
 */

#include "view.h"
#include "model.h"

// ── Rendu de la grille et des axes ───────────────────────────────────────────
static void view_draw_grid(SDL_Renderer *renderer, OscModel *m) {
    // Grille verticale
    SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
    for (int d = 0; d <= NDIV_X; d++) {
        int px = m->ox + d * m->plot_w / NDIV_X;
        SDL_RenderDrawLine(renderer, px, m->plot_top, px, m->plot_top + m->plot_h);
    }
    // Grille horizontale
    for (int d = 0; d <= NDIV_Y; d++) {
        int py = m->plot_top + d * m->plot_h / NDIV_Y;
        SDL_RenderDrawLine(renderer, m->ox, py, m->ox + m->plot_w, py);
    }
    // Axes principaux
    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderDrawLine(renderer, m->ox, m->oy, m->ox + m->plot_w, m->oy);
    SDL_RenderDrawLine(renderer, m->ox, m->plot_top, m->ox, m->plot_top + m->plot_h);
}

// ── Graduations et étiquettes ─────────────────────────────────────────────────
static void view_draw_labels(SDL_Renderer *renderer, TTF_Font *font,
                             OscModel *m, int width,
                             double volts_per_div, double pixels_per_div,
                             double pixels_per_volt) {
    SDL_Color blanc = {200, 200, 200, 255};
    SDL_Color rouge = {220, 80,  80,  255};

    // Graduations Y
    for (int d = -NDIV_Y / 2; d <= NDIV_Y / 2; d++) {
        int py = m->oy - (int)(d * pixels_per_div);
        SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
        SDL_RenderDrawLine(renderer, m->ox - 4, py, m->ox + 4, py);
        char lbl[16];
        snprintf(lbl, sizeof(lbl), "%.2fV", d * volts_per_div);
        SDL_Surface *s = TTF_RenderUTF8_Blended(font, lbl, blanc);
        if (s) {
            SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
            SDL_Rect r = {m->ox - 58, py - 7, 52, 14};
            SDL_RenderCopy(renderer, t, NULL, &r);
            SDL_DestroyTexture(t);
            SDL_FreeSurface(s);
        }
    }

    // Graduations X
    for (int d = 0; d <= NDIV_X; d++) {
        int px = m->ox + d * m->plot_w / NDIV_X;
        double t_val = d * m->secs_per_div;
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
            SDL_Rect r = {px - 15, m->plot_top + m->plot_h + 5, 40, 14};
            SDL_RenderCopy(renderer, t, NULL, &r);
            SDL_DestroyTexture(t);
            SDL_FreeSurface(s);
        }
    }

    // Base de temps
    char tb_str[32], vs_str[32];
    format_timebase(tb_str, sizeof(tb_str), m->secs_per_div);
    snprintf(vs_str, sizeof(vs_str), "%.2f V/div", volts_per_div);

    SDL_Surface *s1 = TTF_RenderUTF8_Blended(font, tb_str, rouge);
    if (s1) {
        SDL_Texture *t1 = SDL_CreateTextureFromSurface(renderer, s1);
        SDL_Rect r1 = {m->ox + 10, 8, 130, 16};
        SDL_RenderCopy(renderer, t1, NULL, &r1);
        SDL_DestroyTexture(t1);
        SDL_FreeSurface(s1);
    }
    SDL_Surface *s2 = TTF_RenderUTF8_Blended(font, vs_str, rouge);
    if (s2) {
        SDL_Texture *t2 = SDL_CreateTextureFromSurface(renderer, s2);
        SDL_Rect r2 = {m->ox + 160, 8, 100, 16};
        SDL_RenderCopy(renderer, t2, NULL, &r2);
        SDL_DestroyTexture(t2);
        SDL_FreeSurface(s2);
    }

    // PAUSE
    if (m->paused) {
        SDL_Color yellow = {255, 200, 0, 255};
        SDL_Surface *sp = TTF_RenderUTF8_Blended(font, "[ PAUSE ]", yellow);
        if (sp) {
            SDL_Texture *tp = SDL_CreateTextureFromSurface(renderer, sp);
            SDL_Rect rp = {width / 2 - 30, 8, 80, 16};
            SDL_RenderCopy(renderer, tp, NULL, &rp);
            SDL_DestroyTexture(tp);
            SDL_FreeSurface(sp);
        }
    }

    // TRIGGER
    if (g_trigger_mode) {
        SDL_Color yellow = {255, 200, 0, 255};
        SDL_Surface *sp = TTF_RenderUTF8_Blended(font, "[ TRIGGER ]", yellow);
        if (sp) {
            SDL_Texture *tp = SDL_CreateTextureFromSurface(renderer, sp);
            SDL_Rect rp = {width / 2 - 30, 8, 80, 16};
            SDL_RenderCopy(renderer, tp, NULL, &rp);
            SDL_DestroyTexture(tp);
            SDL_FreeSurface(sp);
        }
    }

    // Samples affichés
    char info[48];
    snprintf(info, sizeof(info), "%d samples | SR: %.0f Hz", m->snap_count, g_sample_rate);
    SDL_Surface *si = TTF_RenderUTF8_Blended(font, info, blanc);
    if (si) {
        SDL_Texture *ti = SDL_CreateTextureFromSurface(renderer, si);
        SDL_Rect ri = {width - 260, 8, 240, 16};
        SDL_RenderCopy(renderer, ti, NULL, &ri);
        SDL_DestroyTexture(ti);
        SDL_FreeSurface(si);
    }
}

// ── Tracé du signal (mode normal) ────────────────────────────────────────────
static void view_draw_signal_normal(SDL_Renderer *renderer, OscModel *m,
                                    double pixels_per_volt) {
    SDL_SetRenderDrawColor(renderer, 50, 220, 50, 255);
    if (m->snap_count < 2) return;

    for (int px = 0; px < m->plot_w - 1; px++) {
        int i1 = (int)((double) px      / (m->plot_w - 1) * (m->snap_count - 1));
        int i2 = (int)((double)(px + 1) / (m->plot_w - 1) * (m->snap_count - 1));
        if (i2 >= m->snap_count) 
            i2 = m->snap_count - 1;

        double v1, v2;
        if (m->snap_count > m->plot_w) {
            double max = m->snap[i1], min = m->snap[i1];
            for (int i = i1; i < i2; i++) {
                if (m->snap[i] > max) max = m->snap[i];
                if (m->snap[i] < min) min = m->snap[i];
            }
            v1 = adc_to_volts((int)max);
            v2 = adc_to_volts((int)min);
        } else {
            v1 = adc_to_volts(m->snap[i1]);
            v2 = adc_to_volts(m->snap[i2]);
        }

        int y1 = m->oy - (int)(v1 * pixels_per_volt);
        int y2 = m->oy - (int)(v2 * pixels_per_volt);
        if (y1 < m->plot_top)              
            y1 = m->plot_top;
        if (y1 > m->plot_top + m->plot_h)  
            y1 = m->plot_top + m->plot_h;
        if (y2 < m->plot_top)              
            y2 = m->plot_top;
        if (y2 > m->plot_top + m->plot_h)  
            y2 = m->plot_top + m->plot_h;

        if (m->snap_count > m->plot_w)
            SDL_RenderDrawLine(renderer, m->ox + px, y1, m->ox + px, y2);
        else
            SDL_RenderDrawLine(renderer, m->ox + px, y1, m->ox + px + 1, y2);
    }
}

// ── Tracé du signal (mode trigger) ───────────────────────────────────────────
static void view_draw_signal_trigger(SDL_Renderer *renderer, OscModel *m,
                                     double pixels_per_volt) {
    for (int px = 0; px < m->plot_w - 1; px++) {
        int i1 = (int)((double) px      * (BUFFER_TRIGGER - 1)) / (m->plot_w - 1);
        int i2 = (int)((double)(px + 1) * (BUFFER_TRIGGER - 1)) / (m->plot_w - 1);
        if (i2 >= BUFFER_TRIGGER) i2 = BUFFER_TRIGGER - 1;

        double v1, v2;
        if (BUFFER_TRIGGER > m->plot_w) {
            double max = trig[i1], min = trig[i1];
            for (int i = i1; i < i2; i++) {
                if (trig[i] > max) 
                    max = trig[i];
                if (trig[i] < min) 
                    min = trig[i];
            }
            v1 = adc_to_volts((int)max);
            v2 = adc_to_volts((int)min);
        } else {
            v1 = adc_to_volts(trig[i1]);
            v2 = adc_to_volts(trig[i2]);
        }

        int y1 = m->oy - (int)(v1 * pixels_per_volt);
        int y2 = m->oy - (int)(v2 * pixels_per_volt);
        if (y1 < m->plot_top)              
            y1 = m->plot_top;
        if (y1 > m->plot_top + m->plot_h)  
            y1 = m->plot_top + m->plot_h;
        if (y2 < m->plot_top)              
            y2 = m->plot_top;
        if (y2 > m->plot_top + m->plot_h)  
            y2 = m->plot_top + m->plot_h;

        int trig_index_px = (int)(POURCENTAGE_AVANT * BUFFER_TRIGGER);
        int trigger_px    = (trig_index_px * (m->plot_w - 1)) / (BUFFER_TRIGGER - 1);

        SDL_SetRenderDrawColor(renderer, 55, 200, 55, 200);

        if (px == trigger_px) {
            int tx = m->ox + px;
            SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
            for (int i = 0; i < 10; i++)
                SDL_RenderDrawLine(renderer, tx - i, m->oy + i, tx + i, m->oy + i);
        }

        if (BUFFER_TRIGGER > m->plot_w)
            SDL_RenderDrawLine(renderer, m->ox + px, y1, m->ox + px, y2);
        else
            SDL_RenderDrawLine(renderer, m->ox + px, y1, m->ox + px + 1, y2);
    }
}

// ── Curseurs différentiels ────────────────────────────────────────────────────
static void view_draw_cursors(SDL_Renderer *renderer, TTF_Font *font,
                              OscModel *m, double pixels_per_volt) {
    SDL_Color jaune = {255, 220, 0,   255};
    SDL_Color cyan  = {0,   220, 255, 255};

    // Curseur 1 (jaune)
    if (m->cur1_x >= m->ox && m->cur1_x <= m->ox + m->plot_w) {
        SDL_SetRenderDrawColor(renderer, 255, 220, 0, 255);
        SDL_RenderDrawLine(renderer, m->cur1_x, m->plot_top,
                           m->cur1_x, m->plot_top + m->plot_h);
        if (font) {
            SDL_Surface *s = TTF_RenderUTF8_Blended(font, "1", jaune);
            if (s) {
                SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
                SDL_Rect r = {m->cur1_x + 3, m->plot_top + 2, 10, 14};
                SDL_RenderCopy(renderer, t, NULL, &r);
                SDL_DestroyTexture(t);
                SDL_FreeSurface(s);
            }
        }
    }

    // Curseur 2 (cyan)
    if (m->cur2_x >= m->ox && m->cur2_x <= m->ox + m->plot_w) {
        SDL_SetRenderDrawColor(renderer, 0, 220, 255, 255);
        SDL_RenderDrawLine(renderer, m->cur2_x, m->plot_top,
                           m->cur2_x, m->plot_top + m->plot_h);
        if (font) {
            SDL_Surface *s = TTF_RenderUTF8_Blended(font, "2", cyan);
            if (s) {
                SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
                SDL_Rect r = {m->cur2_x + 3, m->plot_top + 2, 10, 14};
                SDL_RenderCopy(renderer, t, NULL, &r);
                SDL_DestroyTexture(t);
                SDL_FreeSurface(s);
            }
        }
    }

    // Calcul Delta t / Delta V / fréquence
    if (font && m->cur1_x != -1 && m->cur2_x != -1) {
        double t1 = (double)(m->cur1_x - m->ox) / m->plot_w * m->total_secs;
        double t2 = (double)(m->cur2_x - m->ox) / m->plot_w * m->total_secs;
        double dt  = t2 - t1;
        double adt = fabs(dt);

        int px1 = m->cur1_x - m->ox;
        int px2 = m->cur2_x - m->ox;
        int i1, i2;
        double v1, v2;

        if (g_trigger_mode) {
            i1 = (int)((double)px1 / (m->plot_w - 1) * (BUFFER_TRIGGER - 1));
            i2 = (int)((double)px2 / (m->plot_w - 1) * (BUFFER_TRIGGER - 1));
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
            i1 = (int)((double)px1 / (m->plot_w - 1) * (m->snap_count - 1));
            i2 = (int)((double)px2 / (m->plot_w - 1) * (m->snap_count - 1));
            if (i1 < 0) 
                i1 = 0;
            if (m->snap_count > 0 && i1 >= m->snap_count) 
                i1 = m->snap_count - 1;
            if (i2 < 0) 
                i2 = 0;
            if (m->snap_count > 0 && i2 >= m->snap_count) 
                i2 = m->snap_count - 1;
            v1 = adc_to_volts(m->snap[i1]);
            v2 = adc_to_volts(m->snap[i2]);
        }

        double dv = v2 - v1;
        char dt_str[32], dv_str[32], f_str[32];

        if (adt >= 1.0)        
            snprintf(dt_str, sizeof(dt_str), "Δt=%.3fs",  dt);
        else if (adt >= 0.001) 
            snprintf(dt_str, sizeof(dt_str), "Δt=%.2fms", dt * 1000.0);
        else                   
            snprintf(dt_str, sizeof(dt_str), "Δt=%.1fµs", dt * 1e6);

        snprintf(dv_str, sizeof(dv_str), "ΔV=%.3fV", dv);

        if (adt > 1e-9) {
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
        snprintf(info, sizeof(info), "%s   %s  %s ", dt_str, dv_str, f_str);

        SDL_Color cyan_panel = {0, 255, 255, 255};
        SDL_Surface *sd = TTF_RenderUTF8_Blended(font, info, cyan_panel);
        if (sd) {
            SDL_Texture *td = SDL_CreateTextureFromSurface(renderer, sd);
            SDL_Rect rd = {m->ox + 10, 35, sd->w, sd->h};
            SDL_RenderCopy(renderer, td, NULL, &rd);
            SDL_DestroyTexture(td);
            SDL_FreeSurface(sd);
        }
    }
}

// ── Curseur souris dynamique ──────────────────────────────────────────────────
static void view_draw_mouse_cursor(SDL_Renderer *renderer, TTF_Font *font,
                                   OscModel *m, double pixels_per_volt) {
    int mx, my;
    SDL_GetMouseState(&mx, &my);

    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderDrawLine(renderer, m->ox, my, m->ox + m->plot_w, my);
    SDL_RenderDrawLine(renderer, mx, m->plot_top, mx, m->plot_top + m->plot_h);

    if (font && mx >= m->ox && mx <= m->ox + m->plot_w) {
        double cur_t = (double)(mx - m->ox) / m->plot_w * m->total_secs;
        double cur_v = (double)(m->oy - my) / pixels_per_volt;
        char coord[64];
        if (cur_t >= 0.001)
            snprintf(coord, sizeof(coord), "t=%.2fms  v=%.3fV", cur_t * 1000.0, cur_v);
        else
            snprintf(coord, sizeof(coord), "t=%.1fµs  v=%.3fV", cur_t * 1e6, cur_v);

        SDL_Color gris = {200, 200, 200, 255};
        SDL_Surface *cs = TTF_RenderUTF8_Blended(font, coord, gris);
        if (cs) {
            SDL_Texture *ct = SDL_CreateTextureFromSurface(renderer, cs);
            SDL_Rect r = {mx + 12, my - 18, cs->w, cs->h};
            SDL_RenderCopy(renderer, ct, NULL, &r);
            SDL_DestroyTexture(ct);
            SDL_FreeSurface(cs);
        }
    }
}

// ── Boîte de seuil éditable ───────────────────────────────────────────────────
static void view_draw_seuil_box(SDL_Renderer *renderer, TTF_Font *font,
                                OscModel *m) {
    SDL_SetRenderDrawColor(renderer, m->seuil_editing ? 80 : 40, 40, 40, 255);
    SDL_RenderFillRect(renderer, &m->seuil_box);
    SDL_SetRenderDrawColor(renderer, m->seuil_editing ? 220 : 100, 100, 100, 255);
    SDL_RenderDrawRect(renderer, &m->seuil_box);

    char seuil_label[32];
    SDL_Color gris = {200, 200, 200, 255};
    snprintf(seuil_label, sizeof(seuil_label), "S:%.2f",
             m->seuil_editing ? atof(m->seuil_str) : seuil);
    SDL_Surface *su = TTF_RenderUTF8_Blended(font, seuil_label, gris);
    if (su) {
        SDL_Texture *s = SDL_CreateTextureFromSurface(renderer, su);
        SDL_Rect r = {m->seuil_box.x + 4, m->seuil_box.y + 3, su->w, su->h};
        SDL_RenderCopy(renderer, s, NULL, &r);
        SDL_DestroyTexture(s);
        SDL_FreeSurface(su);
    }
}

// ── Point d'entrée principal du rendu ────────────────────────────────────────
void view_render(SDL_Renderer *renderer, TTF_Font *font,
                 OscModel *m, int width, int height) {

    double volts_per_div  = VOLT_SCALES[m->vs_index];
    double pixels_per_div = (double)m->plot_h / NDIV_Y;
    double pixels_per_volt = pixels_per_div / volts_per_div;

    // Fond
    SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
    SDL_RenderClear(renderer);

    view_draw_grid(renderer, m);
    if (font)
        view_draw_labels(renderer, font, m, width,
                         volts_per_div, pixels_per_div, pixels_per_volt);

    // Signal
    if (!g_trigger_mode)
        view_draw_signal_normal(renderer, m, pixels_per_volt);
    else
        view_draw_signal_trigger(renderer, m, pixels_per_volt);

    // Curseurs différentiels
    if (m->diff_mode)
        view_draw_cursors(renderer, font, m, pixels_per_volt);

    view_draw_mouse_cursor(renderer, font, m, pixels_per_volt);
    if (font)
        view_draw_seuil_box(renderer, font, m);

    SDL_RenderPresent(renderer);
}
