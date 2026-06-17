



#include <SDL.h>
#include <math.h>
#include <stdio.h>
#include <SDL_ttf.h>
#include "display.h"
#include "Serie.h"

#define WIDTH 1280
#define HEIGHT 720
#define N 500
#define SCALE 50

int main(int argc, char *argv[]) {
   /* if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("Erreur SDL_Init : %s\n", SDL_GetError());
        return 1;
    }
    TTF_Init();
    TTF_Font *font = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 7);

    SDL_Window *window = SDL_CreateWindow(
        "Temps reel",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WIDTH,
        HEIGHT,
        0
    );

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    int running = 1;
    double x[N];
    double y[N];
    double t = 0.0;


    for (int i = 0; i < N; i++) {
        x[i] = i * 0.05;
    }

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            }
        }


        for (int i = 0; i < N; i++) {
            y[i] = sinf(x[i] +t );
        }

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer);


        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        int mouse_x ;
        int mouse_y ;
        SDL_GetMouseState(&mouse_x , &mouse_y) ;
        SDL_RenderDrawLine(renderer , mouse_x-10, mouse_y  , mouse_x+10 , mouse_y)  ;
        SDL_RenderDrawLine(renderer , mouse_x , mouse_y +10  , mouse_x , mouse_y -10)  ;
        SDL_RenderDrawLine(renderer, 50, HEIGHT / 2, WIDTH - 50, HEIGHT / 2);
        SDL_RenderDrawLine(renderer , 50 , 5 , 50, HEIGHT -5 ) ;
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
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);

        for (int i = 0; i < N - 1; i++) {
            int x1 = 50 + i * 2;
            int y1 = HEIGHT / 2 - (int)(y[i] * SCALE);

            int x2 = 50 + (i + 1) * 2;
            int y2 = HEIGHT / 2 - (int)(y[i + 1] * SCALE);

            SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
        }

        SDL_RenderPresent(renderer);

        t += 0.05;
        SDL_Delay(2);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
    */
    main2(10) ;
}