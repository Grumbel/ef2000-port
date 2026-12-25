/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_FINE_LAYER_H
#define EF_FINE_LAYER_H

#include <stdint.h>

#include "ef_abi.h"
#include "scene_capture.h"

/* The HUD and the cockpit's displays with more pixels than the game has;
 * see fine_layer.c. Everything here does nothing but call the original
 * while no flight is shown through OpenGL. */

void ef_fine_enable(int enabled);
void ef_fine_start_flight(void);
void ef_fine_end_flight(void);

/* The game's screen has just been filled with EF_SCENE_KEY. */
void ef_fine_begin_screen(unsigned width, unsigned height);
/* It is complete: store it as the overlay of FRAME. */
void ef_fine_end_screen(ef_scene_frame *frame);
/* Page number PAGE of FRAME is the texture at ADDRESS. */
void ef_fine_copy_page(ef_scene_frame *frame, unsigned page, ef_addr32 address);

/* Drawing calls whose hooks are in scene_capture.c. */
void ef_fine_polygon(uint32_t object, void (*original)(uint32_t));
void ef_fine_fill(uint32_t colour, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                  void (*original)(uint32_t, int32_t, int32_t, int32_t, int32_t));
void ef_fine_plot(uint8_t colour, int32_t x, int32_t y,
                  void (*original)(uint8_t, int32_t, int32_t));

#endif
