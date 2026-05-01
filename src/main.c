#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "my_function.h"

static void draw_filled_circle(SDL_Renderer* renderer, int cx, int cy, int radius) {
    for (int dy = -radius; dy <= radius; dy++) {
        int dx = (int)sqrt((double)(radius * radius - dy * dy));
        SDL_RenderDrawLine(renderer, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

static void world_to_screen(const World* world, double x, double y, int* sx, int* sy, double scale_x, double scale_y) {
    *sx = (int)(x * scale_x);
    *sy = (int)(world->y * scale_y - y * scale_y);
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    World world;
    initialize_world(&world);

    Ball* balls = initialize_balls(&world);
    if (!balls) {
        fprintf(stderr, "failed to allocate balls\n");
        SDL_Quit();
        return 1;
    }

    printf("World initialized with %d balls.\n", world.num_ball);

    const int window_width = 800;
    const int window_height = 600;
    SDL_Window* window = SDL_CreateWindow("Gravity Sandbox",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          window_width,
                                          window_height,
                                          SDL_WINDOW_SHOWN);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        free(balls);
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        free(balls);
        SDL_Quit();
        return 1;
    }

    const double scale_x = window_width / world.x;
    const double scale_y = window_height / world.y;
    const double fixed_dt = world.time_step;
    Uint32 previous_ticks = SDL_GetTicks();
    double accumulator = 0.0;
    int quit = 0;

    while (!quit) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                quit = 1;
            }
        }

        Uint32 current_ticks = SDL_GetTicks();
        double frame_seconds = (current_ticks - previous_ticks) / 1000.0;
        previous_ticks = current_ticks;
        accumulator += frame_seconds;

        while (accumulator >= fixed_dt) {
            status_update(&world, balls);
            accumulator -= fixed_dt;
        }

        SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_Rect border = {0, 0, window_width, window_height};
        SDL_RenderDrawRect(renderer, &border);

        for (int i = 0; i < world.num_ball; i++) {
            int screen_x, screen_y;
            world_to_screen(&world, balls[i].x, balls[i].y, &screen_x, &screen_y, scale_x, scale_y);
            int radius = (int)(balls[i].radius * fmin(scale_x, scale_y));
            SDL_SetRenderDrawColor(renderer, 255, 100, 100, 255);
            draw_filled_circle(renderer, screen_x, screen_y, radius);
        }

        SDL_RenderPresent(renderer);

        Uint32 render_time = SDL_GetTicks() - current_ticks;
        if (render_time < 16) {
            SDL_Delay(16 - render_time);
        }
    }

    free(balls);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}