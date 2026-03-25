



#include <SDL.h>
#include <math.h>
#include <stdio.h>

#define WIDTH 1920
#define HEIGHT 1080
#define N 500
#define SCALE 50

int main(int argc, char *argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("Erreur SDL_Init : %s\n", SDL_GetError());
        return 1;
    }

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
            y[i] = sinf(x[i] + t);
        }

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderDrawLine(renderer, 50, HEIGHT / 2, WIDTH - 50, HEIGHT / 2);
        SDL_RenderDrawLine(renderer , 50 , 40 , 50, HEIGHT -40 ) ;
        for (int i = -(HEIGHT/2)-40 /SCALE ; i<=(HEIGHT/2)-40 /SCALE ; i++) {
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
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}