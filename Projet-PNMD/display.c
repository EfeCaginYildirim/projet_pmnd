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

int main2( int temps ) {
    srand(time(NULL));
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("Erreur SDL_Init : %s\n", SDL_GetError());
        return 1;
    }
    TTF_Init();
    TTF_Font *font = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 9);
    SDL_Window *window = SDL_CreateWindow(
     "ADC",
     SDL_WINDOWPOS_CENTERED,
     SDL_WINDOWPOS_CENTERED,
     WIDTH,
     HEIGHT,
     0
 );
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawLine(renderer, 50, HEIGHT / 2, WIDTH - 50, HEIGHT / 2);
    SDL_RenderDrawLine(renderer , 50 , 5 , 50, HEIGHT -5 ) ;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_Color b ={0 , 0, 0, 255};
    for (int i = -(HEIGHT/2)-40 /SCALE ; i<=(HEIGHT/2)-40 /SCALE ; i++) {
        char buffer[10];
        sprintf(buffer , "%d" , i);
        SDL_Surface *graduation =TTF_RenderText_Solid(font,buffer , b );
        SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, graduation);
        SDL_Rect rect ={20 , HEIGHT/2 - i*SCALE -8 , 15 , 15 };
        SDL_RenderCopy(renderer, texture, NULL, &rect);
        SDL_RenderDrawLine(renderer , 40 , HEIGHT/2 - i*SCALE , 60 , HEIGHT/2 -i*SCALE) ;
    }
    /*double dt = 0.016 ; // temps entre points

    for (int i = 0; i <= (WIDTH - 100) *2 ; i++) {
        double t = i * dt;
        if (fabs(fmod(t, 1.0)) < dt) {
            char buffer[10];
            sprintf(buffer, "%d", (int)(t)); // affichage en secondes

            SDL_Surface *graduation = TTF_RenderText_Solid(font, buffer, b);
            SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, graduation);

            int x = 50 + i *0.5 ;

            SDL_Rect rect = {x - 10, HEIGHT / 2 + 10, 30, 15};

            SDL_RenderCopy(renderer, texture, NULL, &rect);
            SDL_RenderDrawLine(renderer,x, HEIGHT / 2 - 5, x, HEIGHT / 2 + 5);

            SDL_FreeSurface(graduation);
            SDL_DestroyTexture(texture);
        }
    }
    */

    int N = (int)(temps / 0.016);
    double *x = malloc(N * sizeof(double));
    double *y = malloc(N * sizeof(double));
    double t=0 ;
    double zoomX = 2;
    double zoomY = SCALE;
    double last_adc_time = 0;
    double dt_adc =0.001 ;
    double  val =0  ;
    double now = SDL_GetTicks() / 1000.0;


    for (int i =0 ; i<N ; i++) {
        x[i]= i * 16* pow(10 , -3) ;
    }
    for (int j =0 ; j<N ; j++) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT) {
                    j=N;
                }
            }
        /*while (now - last_adc_time >= dt_adc) {
            double raw = 6*sin(t) + (rand()%6)- (rand()%6);
            val = moyenne_glissante(raw);

            last_adc_time += dt_adc;
        }*/

        y[j]= (double)lecture_liaison_serie()*3.3/4095 ;

            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
            if (j==0) {
                SDL_RenderDrawLine(renderer ,50 + j * 2 -2 , HEIGHT / 2 - (int)(y[j] * SCALE)  , 50 + j * 2 +2 , HEIGHT / 2 - (int)(y[j] * SCALE));
                SDL_RenderDrawLine(renderer ,50 + j * 2  , HEIGHT / 2 - (int)(y[j] * SCALE) -2  , 50 + j * 2  , (HEIGHT / 2 - (int)(y[j] * SCALE))+2 );
            }
            else {
                int x1 = 50 + j * zoomX;
                int y1 = HEIGHT / 2 - (int)(y[j] * zoomY);

                int x2 = 50 + (j - 1) *zoomX;
                int y2 = HEIGHT / 2 - (int)(y[j - 1] * zoomY);

                SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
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
