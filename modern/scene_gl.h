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
/* 1 = linear filtering on the 2D screen texture, 0 = nearest (default). */
void ef_scene_gl_set_smooth_screen(int smooth);

/* Both take column-major matrices to clip space: from the vertices' camera
 * axes, and from the square -1 .. 1 (y up). */
void ef_scene_gl_draw_sky(const float world_from_eye[9],
                          float left, float right, float top, float bottom);
void ef_scene_gl_draw_world(const float matrix[16], const float world_from_head[9]);
void ef_scene_gl_draw_layer(enum ef_gl_layer layer, const float matrix[16]);

/* Host-only RGBA overlay (FPS HUD, help card, and port menu). */
void ef_scene_gl_host_overlay(const uint32_t *rgba, unsigned width, unsigned height);
void ef_scene_gl_draw_host_overlay(int window_width, int window_height,
                                   unsigned overlay_width, unsigned overlay_height);

#endif
