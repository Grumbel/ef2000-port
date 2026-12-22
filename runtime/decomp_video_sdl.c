/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* The faithful window: the game's screen through its palette, unscaled
 * pixels stretched to the window. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "decomp_startup.h"
#include "decomp_video.h"

#define FRAME_NS (SDL_NS_PER_SECOND / 60u)

static struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    unsigned width, height;
    uint8_t rgb[EF_DECOMP_CAPTURE_MAX];
} screen;

SDL_Window *ef_video_open(unsigned width, unsigned height)
{
    if (!SDL_CreateWindowAndRenderer("EF2000 (recovered C)", (int)width, (int)height,
                                     SDL_WINDOW_RESIZABLE,
                                     &screen.window, &screen.renderer))
        return NULL;
    SDL_SetRenderVSync(screen.renderer, 0);
    return screen.window;
}

Uint64 ef_video_draw(void)
{
    unsigned width, height;
    if (!ef_decomp_capture_vga(screen.rgb, &width, &height)) {
        SDL_SetRenderDrawColor(screen.renderer, 0, 0, 0, 255);
        SDL_RenderClear(screen.renderer);
        SDL_RenderPresent(screen.renderer);
        return FRAME_NS;
    }
    if (!screen.texture || width != screen.width || height != screen.height) {
        if (screen.texture)
            SDL_DestroyTexture(screen.texture);
        screen.texture = SDL_CreateTexture(screen.renderer, SDL_PIXELFORMAT_RGB24,
                                          SDL_TEXTUREACCESS_STREAMING,
                                          (int)width, (int)height);
        if (!screen.texture) {
            fprintf(stderr, "ef2000-decomp: SDL_CreateTexture: %s\n", SDL_GetError());
            exit(1);
        }
        SDL_SetTextureScaleMode(screen.texture, SDL_SCALEMODE_NEAREST);
        /* 320x200 and 640x400 fill a 4:3 display, as on a CRT. */
        SDL_SetRenderLogicalPresentation(screen.renderer, (int)width, (int)height,
                                         SDL_LOGICAL_PRESENTATION_STRETCH);
        screen.width = width;
        screen.height = height;
    }
    SDL_UpdateTexture(screen.texture, NULL, screen.rgb, (int)(width * 3u));
    SDL_SetRenderDrawColor(screen.renderer, 0, 0, 0, 255);
    SDL_RenderClear(screen.renderer);
    SDL_RenderTexture(screen.renderer, screen.texture, NULL, NULL);
    SDL_RenderPresent(screen.renderer);
    return FRAME_NS;
}

void ef_video_convert_mouse(SDL_Event *event)
{
    SDL_ConvertEventToRenderCoordinates(screen.renderer, event);
}

void ef_video_close(void)
{
    if (screen.texture)
        SDL_DestroyTexture(screen.texture);
    SDL_DestroyRenderer(screen.renderer);
    SDL_DestroyWindow(screen.window);
    screen.texture = NULL;
    screen.renderer = NULL;
    screen.window = NULL;
}
