/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"

enum { PRIORITY_COUNT = 8, UNUSED_PLANE = 37 };
typedef uint8_t plane_priorities[PRIORITY_COUNT];

static const plane_priorities primary_lists[] = {
    { 1, 5, 4, 8, 2, 3, 4, 0 },
    { 3, 4, 2, 0, 7, 1, 18, 5 },
    { 0, 5, 3, 1, 8, 2, 18, 4 },
    { 0, 18, 2, 4, 7, 16, 3, 1 },
    { 0, 2, 18, 4, 5, 3, 7, 1 },
    { 0, 8, 1, 4, 18, 2, 5, 3 },
    { 0, 18, 16, 2, 3, 7, 4, UNUSED_PLANE },
    { 0, 22, 3, 7, 4, 2, 18, UNUSED_PLANE },
    { 29, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 2, 3, 4, 1, 0, 5, 18, 7 },
    { 32, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 35, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 34, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 25, 24, 29, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE },
    { 29, 24, 28, 22, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE }
};

static const plane_priorities secondary_lists[] = {
    { 11, 10, 9, 20, 21, 13, 14, 12 },
    { 11, 21, 9, 13, 14, 21, UNUSED_PLANE, UNUSED_PLANE },
    { 30, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 19, 14, 13, 10, 21, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 33, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 36, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 19, 23, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE },
    { 26, 27, 30, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE },
    { 31, 30, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE }
};

static const plane_priorities fixed_lists[] = {
    { 6, 3, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE },
    { 4, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE },
    { 13, 12, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE },
    { 3, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE,
      UNUSED_PLANE, UNUSED_PLANE, UNUSED_PLANE }
};

static const uint8_t *primary_priority(uint8_t plane_class, uint8_t subclass)
{
    static const int8_t by_subclass[] = { 0, 1, -1, 0, 8, 9, 10, 11, 12, 13, 1, -1, 14 };
    static const int8_t by_class[] = { -1, 2, 2, -1, -1, 2, 3, 4, -1, 5, 6, 7 };
    int index;

    if (subclass == 25u) {
        /* The fallback row overwrites the random selection, but advances RNG. */
        step_generator_a45b3();
        return primary_lists[0];
    }
    if (subclass >= sizeof(by_subclass))
        return 0;
    index = by_subclass[subclass];
    if (index < 0) {
        if (plane_class == 23u)
            index = 5;
        else if (plane_class < sizeof(by_class))
            index = by_class[plane_class];
    }
    return index < 0 ? 0 : primary_lists[index];
}

static const uint8_t *secondary_priority(uint8_t subclass)
{
    static const uint8_t by_subclass[] = { 0, 1, 0, 0, 2, 3, 4, 5, 6, 7, 1, 0, 8 };

    if (subclass == 2u || subclass == 11u || subclass == 25u)
        step_generator_a45b3(); /* All selection paths converge on the first row. */
    if (subclass == 25u)
        return secondary_lists[0];
    if (subclass >= sizeof(by_subclass))
        return 0;
    return secondary_lists[by_subclass[subclass]];
}

ef_addr32 alloc_plane_priority_fb87c(uint32_t plane_class, uint32_t subclass,
                                    uint32_t variant_arg)
{
    static const ef_addr32 failure_messages[] = {
        0x001934f0u, 0x00193508u, 0x0019352cu,
        0x00193574u, 0x00193598u, 0x00193550u
    };
    uint8_t variant = (uint8_t)variant_arg;
    const uint8_t *row;
    ef_addr32 result;
    unsigned i;

    if (variant >= sizeof(failure_messages) / sizeof(failure_messages[0]))
        return 0u;
    result = guest_alloc_fmt_cc6c0(PRIORITY_COUNT, failure_messages[variant]);

    if (variant == 0u)
        row = primary_priority((uint8_t)plane_class, (uint8_t)subclass);
    else if (variant == 1u)
        row = secondary_priority((uint8_t)subclass);
    else
        row = fixed_lists[variant - 2u];

    if (row != 0) {
        for (i = 0; i < PRIORITY_COUNT; ++i)
            EF_U8(result + i) = row[i];
    }
    return result;
}
