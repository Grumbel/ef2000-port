/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_SCENE_GL_H
#define EF_SCENE_GL_H

#include <stdint.h>

#include "scene_capture.h"

/* Draw captured frames with OpenGL ES 2.0 or 3.3. The palette is the VGA
 * DAC: 256 RGB triples of 6 bits per channel. */

enum ef_gl_layer { EF_GL_BACKGROUND, EF_GL_OVERLAY, EF_GL_SCREEN, EF_GL_LAYERS };

/* 0 and a message on stderr when a shader fails. */
int ef_scene_gl_init(void);

/* Upload a new frame; call ef_scene_gl_palette first. */
void ef_scene_gl_palette(const uint8_t *palette);
void ef_scene_gl_frame(const ef_scene_frame *frame);
/* The game's own screen, for everything outside the flight. */
void ef_scene_gl_screen(const uint8_t *rgb, unsigned width, unsigned height);

/* Column-major matrices from camera space (right, down, forward) to clip
 * space. The game's own projection fills the viewport. */
void ef_scene_gl_game_projection(const ef_scene_frame *frame, float matrix[16]);
void ef_scene_gl_draw_world(const float matrix[16]);

/* A layer over the clip-space rectangle, or the whole viewport. */
void ef_scene_gl_draw_layer(enum ef_gl_layer layer);

#endif
