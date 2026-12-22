/* SDL2 backend for packed-frame programs. */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include "ti68k.h"

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;

static void shutdown_video(void)
{
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

static void video(void)
{
    if (texture)
        return;
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) == 0) {
        atexit(shutdown_video);
        window = SDL_CreateWindow("ti68k", SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH * 4, SCREEN_HEIGHT * 4, 0);
        if (window)
            renderer = SDL_CreateRenderer(window, -1, 0);
        if (renderer)
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
    }
    if (!texture) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        exit(1);
    }
}

void present(const uint8_t frame[SCREEN_HEIGHT][SCREEN_STRIDE])
{
    static uint32_t pixels[SCREEN_HEIGHT][SCREEN_WIDTH];
    video();
    for (int y = 0; y < SCREEN_HEIGHT; ++y)
        for (int x = 0; x < SCREEN_WIDTH; ++x)
            pixels[y][x] = frame[y][x >> 3] & (128 >> (x & 7))
                ? 0xff172926 : 0xffcbd6ae;
    SDL_UpdateTexture(texture, NULL, pixels, sizeof pixels[0]);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

int clock_available(void)
{
    video();
    return 1;
}

uint32_t ticks(void)
{
    return SDL_GetTicks();
}

uint16_t keys(void)
{
    static const SDL_Scancode codes[] = {
        SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN,
        SDL_SCANCODE_SPACE, SDL_SCANCODE_P, SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE
    };
    SDL_Event event;
    uint16_t mask = 0;
    video();
    SDL_Delay(1);
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT)
            return KEY_EXIT;
        /* Keep taps that began and ended between keyboard snapshots. */
        if (event.type == SDL_KEYDOWN && !event.key.repeat) {
            for (unsigned i = 0; i < SDL_arraysize(codes); ++i)
                if (event.key.keysym.scancode == codes[i])
                    mask |= 1u << i;
        }
        if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_EXPOSED) {
            SDL_RenderCopy(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
        }
    }
    const Uint8 *state = SDL_GetKeyboardState(NULL);
    for (unsigned i = 0; i < SDL_arraysize(codes); ++i)
        if (state[codes[i]])
            mask |= 1u << i;
    return mask;
}

void keys_cleanup(void) {}
