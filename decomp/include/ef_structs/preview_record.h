/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_PREVIEW_RECORD_H
#define EF_STRUCTS_PREVIEW_RECORD_H

#include "ef_types.h"

/* The preview callback can update the loop's completion byte in CL. */
typedef uint8_t ef_preview_step(ef_addr32 record, uint32_t finished);
#if defined(__WATCOMC__)
#pragma aux ef_preview_step parm [eax] [ecx] value [cl] modify [eax ebx ecx edx]
#endif
#if UINTPTR_MAX == UINT32_MAX
typedef ef_preview_step *ef_preview_step_address;
#define EF_PREVIEW_CALLBACK(address) (address)
#else
typedef ef_addr32 ef_preview_step_address;
#define EF_PREVIEW_CALLBACK(address) ((ef_preview_step *)(uintptr_t)(address))
#endif

typedef struct EF_PACKED ef_preview_record {
    int32_t x;
    int32_t altitude;
    int32_t y;
    int16_t orientation[3];
    uint8_t reserved_12[0x14];
    uint32_t step_parameter;
    uint8_t reserved_2a[0x12];
    ef_preview_step_address step;
} ef_preview_record;

EF_STATIC_ASSERT(preview_x_off, offsetof(ef_preview_record, x) == 0);
EF_STATIC_ASSERT(preview_altitude_off, offsetof(ef_preview_record, altitude) == 4);
EF_STATIC_ASSERT(preview_y_off, offsetof(ef_preview_record, y) == 8);
EF_STATIC_ASSERT(preview_orientation_off, offsetof(ef_preview_record, orientation) == 0x0c);
EF_STATIC_ASSERT(preview_parameter_off, offsetof(ef_preview_record, step_parameter) == 0x26);
EF_STATIC_ASSERT(preview_step_off, offsetof(ef_preview_record, step) == 0x3c);
EF_STATIC_ASSERT(preview_record_size, sizeof(ef_preview_record) == 0x40);

#endif
