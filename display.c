//
// Created by enzoa on 30/03/2026.
//

#include "display.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <SDL2/SDL_ttf.h>
#include <time.h>
#include "serie-linux.h"


#include "Traitement.h"

void draw_grid(SDL_Renderer *renderer, double zoomX, double zoomY) {
    SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
    int pixels_per_sec = (int)(zoomX / 0.016);
    if (pixels_per_sec > 0) {
        for (int i = 50; i <= WIDTH - 50; i += pixels_per_sec) {
            SDL_RenderDrawLine(renderer, i, 5, i, HEIGHT - 5);
        }
    }
    int limit = ((HEIGHT/2)+40) / zoomY;
    if (limit > 500) limit = 500;
    for (int i = -limit; i <= limit; i++) {
        SDL_RenderDrawLine(renderer, 50, HEIGHT/2 - i*zoomY, WIDTH - 50, HEIGHT/2 - i*zoomY);
    }
}

void draw_background(SDL_Renderer *renderer, TTF_Font *font, double zoomX, double zoomY) {
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);

    draw_grid(renderer, zoomX, zoomY);

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawLine(renderer, 50, HEIGHT / 2, WIDTH - 50, HEIGHT / 2);
    SDL_RenderDrawLine(renderer, 50, 5, 50, HEIGHT - 5);

    SDL_Color b = {0, 0, 0, 255};
    int limit = ((HEIGHT/2)+40) / zoomY;
    if (limit > 500) limit = 500;
    
    // Axe Y (Volts)
    for (int i = -limit; i <= limit; i++) {
        char buffer[10];
        sprintf(buffer, "%dV", i);
        if (font != NULL && i != 0) {
            SDL_Surface *graduation = TTF_RenderText_Solid(font, buffer, b);
            if (graduation) {
                SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, graduation);
                SDL_Rect rect = {15, HEIGHT/2 - i*zoomY - 8, 25, 15};
                SDL_RenderCopy(renderer, texture, NULL, &rect);
                SDL_FreeSurface(graduation);
                SDL_DestroyTexture(texture);
            }
        }
        SDL_RenderDrawLine(renderer, 40, HEIGHT/2 - i*zoomY, 60, HEIGHT/2 - i*zoomY);
    }
    
    // Axe X (Secondes)
    int pixels_per_sec = (int)(zoomX / 0.016);
    if (pixels_per_sec > 0) {
        for (int t = 0; 50 + t * pixels_per_sec <= WIDTH - 50; t++) {
            char buffer[10];
            sprintf(buffer, "%ds", t);
            int x = 50 + t * pixels_per_sec;
            if (font != NULL) {
                SDL_Surface *graduation = TTF_RenderText_Solid(font, buffer, b);
                if (graduation) {
                    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, graduation);
                    SDL_Rect rect = {x - 10, HEIGHT / 2 + 10, 25, 15};
                    SDL_RenderCopy(renderer, texture, NULL, &rect);
                    SDL_FreeSurface(graduation);
                    SDL_DestroyTexture(texture);
                }
            }
            SDL_RenderDrawLine(renderer, x, HEIGHT / 2 - 5, x, HEIGHT / 2 + 5);
        }
    }
}

int handle_events(int *paused, double *zoomX, double *zoomY) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            return 1;
        }
        if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_SPACE) {
                *paused = !(*paused);
            }
            if (event.key.keysym.sym == SDLK_s) {
                return 1;
            }
            if (event.key.keysym.sym == SDLK_UP) {
                *zoomY *= 1.2;
            }
            if (event.key.keysym.sym == SDLK_DOWN) {
                *zoomY /= 1.2;
            }
            if (event.key.keysym.sym == SDLK_RIGHT) {
                *zoomX *= 1.2;
            }
            if (event.key.keysym.sym == SDLK_LEFT) {
                *zoomX /= 1.2;
            }
        }
    }
    return 0;
}

int main2( int temps ) {
    srand(time(NULL));
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("Erreur SDL_Init : %s\n", SDL_GetError());
        return 1;
    }
    TTF_Init();
    TTF_Font *font = TTF_OpenFont("/System/Library/Fonts/Supplemental/Arial.ttf", 9);
    if (!font) {
        printf("Erreur de chargement de la police (textes non affichés) : %s\n", TTF_GetError());
    }
    SDL_Window *window = SDL_CreateWindow(
     "ADC",
     SDL_WINDOWPOS_CENTERED,
     SDL_WINDOWPOS_CENTERED,
     WIDTH,
     HEIGHT,
     0
 );
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    int N = (int)(temps / 0.016);
    double *x = malloc(N * sizeof(double));
    double *y = malloc(N * sizeof(double));
    double zoomX = 2;
    double zoomY = SCALE;
    double t = 0 ;


    for (int i =0 ; i<N ; i++) {
        x[i]= i * 16* pow(10 , -3) ;
    }
    int paused = 0;
    for (int j =0 ; j<N ; j++) {
            if (handle_events(&paused, &zoomX, &zoomY)) {
                j = N;
            }
            if (paused && j < N) {
                j--;
                SDL_Delay(16);
                continue;
            }
        /*while (now - last_adc_time >= dt_adc) {
            double raw = 6*sin(t) + (rand()%6)- (rand()%6);
            val = moyenne_glissante(raw);

            last_adc_time += dt_adc;
        }*/

        y[j]= (double)lecture_liaison_serie()*3.3/4095 ;

            draw_background(renderer, font, zoomX, zoomY);
            
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
            for (int k = 0; k <= j; k++) {
                if (k == 0) {
                    SDL_RenderDrawLine(renderer, 50 + k * zoomX - 2, HEIGHT / 2 - (int)(y[k] * zoomY), 50 + k * zoomX + 2, HEIGHT / 2 - (int)(y[k] * zoomY));
                    SDL_RenderDrawLine(renderer, 50 + k * zoomX, HEIGHT / 2 - (int)(y[k] * zoomY) - 2, 50 + k * zoomX, HEIGHT / 2 - (int)(y[k] * zoomY) + 2);
                } else {
                    int x1 = 50 + k * zoomX;
                    int y1 = HEIGHT / 2 - (int)(y[k] * zoomY);
                    int x2 = 50 + (k - 1) * zoomX;
                    int y2 = HEIGHT / 2 - (int)(y[k - 1] * zoomY);
                    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
                }
            }
            SDL_RenderPresent(renderer);

            t+= 16* pow(10 , -3);
            SDL_Delay(16);

        }
    int running = 1;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            }
        }


        SDL_Delay(10);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    free (x) ;
    free(y);
    return 0;


}
