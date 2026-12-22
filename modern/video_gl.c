/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* The window of ef2000-modern: the captured flight scene through OpenGL,
 * and the game's own screen whenever there is none. */

#include "video_gl.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "decomp_startup.h"
#include "decomp_video.h"
#include "gl_api.h"
#include "scene_capture.h"
#include "scene_gl.h"

ef_video_gl_options ef_video_gl = { .samples = 4 };

static struct {
    SDL_Window *window;
    SDL_GLContext context;
    uint64_t serial;
    unsigned width, height; /* the game's screen */
    uint8_t rgb[EF_DECOMP_CAPTURE_MAX];
} video;

static int create_window(unsigned width, unsigned height, int es, int samples)
{
    SDL_GL_ResetAttributes();
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        es ? SDL_GL_CONTEXT_PROFILE_ES : SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, es ? 2 : 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, es ? 0 : 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples > 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
    video.window = SDL_CreateWindow("EF2000 (OpenGL)", (int)width, (int)height,
                                    SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);
    if (!video.window) {
        fprintf(stderr, "ef2000-modern: no OpenGL%s window (%s)\n",
                es ? " ES 2.0" : " 3.3", SDL_GetError());
        return 0;
    }
    video.context = SDL_GL_CreateContext(video.window);
    if (video.context && ef_gl_load(es) && ef_scene_gl_init())
        return 1;
    fprintf(stderr, "ef2000-modern: no OpenGL%s (%s)\n", es ? " ES 2.0" : " 3.3", SDL_GetError());
    if (video.context)
        SDL_GL_DestroyContext(video.context);
    SDL_DestroyWindow(video.window);
    video.context = NULL;
    video.window = NULL;
    return 0;
}

/* Ctrl+F12 switches between OpenGL and the game's rasterizer. The game
 * does not get to see the key. */
static bool SDLCALL filter_event(void *data, SDL_Event *event)
{
    (void)data;
    if ((event->type != SDL_EVENT_KEY_DOWN && event->type != SDL_EVENT_KEY_UP) ||
        event->key.scancode != SDL_SCANCODE_F12 || !(event->key.mod & SDL_KMOD_CTRL))
        return true;
    if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat) {
        ef_video_gl.software = !ef_video_gl.software;
        ef_scene_enable(!ef_video_gl.software);
    }
    return false;
}

SDL_Window *ef_video_open(unsigned width, unsigned height)
{
    int es = ef_video_gl.gles, attempt;

    /* The other version, then no multisampling, before giving up. */
    for (attempt = 0; attempt < 4 && !video.window; ++attempt)
        create_window(width, height, attempt & 1 ? !es : es,
                      attempt < 2 ? ef_video_gl.samples : 0);
    if (!video.window)
        return NULL;
    fprintf(stderr, "ef2000-modern: %s on %s\n", (const char *)gl.GetString(GL_VERSION),
            (const char *)gl.GetString(GL_RENDERER));
    /* decomp_sdl.c paces the frames. */
    SDL_GL_SetSwapInterval(0);
    SDL_SetEventFilter(filter_event, NULL);
    ef_scene_enable(!ef_video_gl.software);
    return video.window;
}

static void draw_scene(const ef_scene_frame *frame)
{
    float matrix[16];

    ef_scene_gl_draw_layer(EF_GL_BACKGROUND);
    ef_scene_gl_game_projection(frame, matrix);
    ef_scene_gl_draw_world(matrix);
    ef_scene_gl_draw_layer(EF_GL_OVERLAY);
}

void ef_video_draw(void)
{
    uint64_t serial;
    const ef_scene_frame *frame = ef_scene_current(&serial);
    int width, height;

    SDL_GetWindowSizeInPixels(video.window, &width, &height);
    gl.Viewport(0, 0, width, height);
    gl.ClearColor(0, 0, 0, 1);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    if (frame) {
        ef_scene_gl_palette(ef_decomp_vga_palette());
        if (serial != video.serial) {
            video.serial = serial;
            ef_scene_gl_frame(frame);
        }
        video.width = frame->width;
        video.height = frame->height;
        draw_scene(frame);
    } else if (ef_decomp_capture_vga(video.rgb, &video.width, &video.height)) {
        ef_scene_gl_screen(video.rgb, video.width, video.height);
        ef_scene_gl_draw_layer(EF_GL_SCREEN);
    }
    SDL_GL_SwapWindow(video.window);
}

void ef_video_convert_mouse(SDL_Event *event)
{
    float *x = event->type == SDL_EVENT_MOUSE_MOTION ? &event->motion.x : &event->button.x;
    float *y = event->type == SDL_EVENT_MOUSE_MOTION ? &event->motion.y : &event->button.y;
    int width, height;

    if (!SDL_GetWindowSize(video.window, &width, &height) || width <= 0 || height <= 0)
        return;
    *x *= (float)video.width / (float)width;
    *y *= (float)video.height / (float)height;
}

void ef_video_close(void)
{
    SDL_GL_DestroyContext(video.context);
    SDL_DestroyWindow(video.window);
    video.context = NULL;
    video.window = NULL;
}
