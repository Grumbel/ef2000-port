/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Altitude-sized side icons for the map's air units. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define NODE_NEXT       0x04u
#define NODE_INDEX      0x09u /* byte: group flag index, label selector */
#define NODE_KIND       0x0bu
#define NODE_X          0x16u /* word */
#define NODE_Y          0x1au /* word, from the map bottom */
#define NODE_ALTITUDE   0x32u /* int16 */

/* Icon origins in the sprite sheet: 9-byte records of x, y words, five
 * sizes for each side (Russian, neutral, NATO), and one marked icon. */
#define ICON_TABLE      0x0013437fu
#define ICON_SIZE       9u
#define ICON_LEVELS     5
#define ICON_MARKED     0x00134742u
#define SPRITE_SHEET    EF_U32(0x00126570u)
#define SHOW_LABELS     EF_S16(0x0012656au)

#define SHEET_STRIDE    0x280
#define MAP_HEIGHT      400
#define ICON_PIXELS     0x14
#define LABEL_HEIGHT    0x1a

enum { SIDE_RUSSIAN, SIDE_NEUTRAL, SIDE_NATO };

static ef_addr32 icon_address(ef_addr32 record)
{
    return SPRITE_SHEET + (uint32_t)((int32_t)EF_S16(record + 2u) * SHEET_STRIDE + EF_S16(record));
}

static int is_air_kind(uint32_t kind)
{
    return kind == 0x31u || kind == 0x0bu || kind == 0x56u || kind == 0x49u;
}

/* 0x443fc, 1007 bytes. For each air unit of the list LIST (EDX points at
 * its head) pick the icon of its side whose display is enabled (NATO first,
 * then Russian, then neutral, using the group flags of VIEW (EAX)), sized by
 * the altitude in thousands clamped to 1..5; a marked unit (0xbc7ec) gets
 * the marked icon instead. The 20x20 icon is centred on the unit, and the
 * unit's label follows when labels are shown. */
void draw_air_icons_443fc(ef_addr32 view, ef_addr32 list)
{
    ef_addr32 node, sprite = 0;
    int32_t level, side;
    int16_t x, y;

    for (node = EF_U32(list); node != 0u; node = EF_U32(node + NODE_NEXT)) {
        if (!is_air_kind(EF_U8(node + NODE_KIND)))
            continue;
        level = EF_S16(node + NODE_ALTITUDE) / 1000;
        if (level < 1)
            level = 1;
        if (level > ICON_LEVELS)
            level = ICON_LEVELS;

        if ((uint16_t)group_flag_positive_cc22c(0, EF_U8(node + NODE_INDEX), view) != 0u && g_map_show_nato != 0)
            side = SIDE_NATO;
        else if ((uint16_t)group_flag_negative_cc1ac(0, EF_U8(node + NODE_INDEX), view) != 0u &&
                 g_map_show_russian != 0)
            side = SIDE_RUSSIAN;
        else if ((uint16_t)group_flag_zero_cc1ec(0, EF_U8(node + NODE_INDEX), view) != 0u &&
                 g_map_show_neutral != 0)
            side = SIDE_NEUTRAL;
        else
            side = -1;
        if (side >= 0)
            sprite = icon_address(ICON_TABLE + (uint32_t)(side * ICON_LEVELS + level - 1) * ICON_SIZE);
        if (guest_fn_bc7ec(node) != 0u) {
            sprite = icon_address(ICON_MARKED);
            side = 0;
        }
        if (side < 0)
            continue;

        x = (int16_t)(EF_U16(node + NODE_X) - 10u);
        y = (int16_t)(MAP_HEIGHT - EF_U16(node + NODE_Y) - 10);
        draw_scaled_sprite_ca620(sprite, (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, ICON_PIXELS, ICON_PIXELS,
                                 SHEET_STRIDE);
        if (SHOW_LABELS != 0)
            guest_fn_440f4_s(EF_U8(node + NODE_INDEX), x, y, ICON_PIXELS, sprite, LABEL_HEIGHT, SHEET_STRIDE);
    }
}
