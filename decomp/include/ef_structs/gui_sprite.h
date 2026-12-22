/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_GUI_SPRITE_H
#define EF_GUI_SPRITE_H

#include "ef_types.h"

/* A named rectangle of the 256x256 sprite picture ("SpriteDef" line). */
typedef struct EF_PACKED ef_gui_sprite {
    char name[17];
    uint16_t x, y;
    uint16_t width, height;
} ef_gui_sprite;

typedef char ef_gui_sprite_size_check[sizeof(ef_gui_sprite) == 25 ? 1 : -1];

#endif
