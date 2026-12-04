/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_GAMEPORT_H
#define EF_STRUCTS_GAMEPORT_H

#include "ef_types.h"

typedef struct ef_gameport_axis {
    uint32_t average;
    uint32_t samples[4];
    uint32_t reserved;
} ef_gameport_axis;

EF_STATIC_ASSERT(gameport_axis_average_off, offsetof(ef_gameport_axis, average) == 0);
EF_STATIC_ASSERT(gameport_axis_samples_off, offsetof(ef_gameport_axis, samples) == 4);
EF_STATIC_ASSERT(gameport_axis_size, sizeof(ef_gameport_axis) == 0x18);

#endif
