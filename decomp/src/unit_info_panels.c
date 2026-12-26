/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Panels with the state of a unit, and the debug overlay. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x275e0, 502 bytes. Draw one row of the statistics table at (X,Y) in COLOUR: when ROW is the selected row (stack word), draw the highlighted frame text and then either five dotted placeholders (when the byte at 0x19b438+row*0x73 is set) or the five formatted dwords at 0x19b48d..0x19b4a7 right-aligned at x 0x55; otherwise draw the plain row marker. */
void draw_stat_row_275e0(int16_t x, int16_t y, uint32_t colour, int16_t row, uint16_t selected_row)
{
    char text[0x20];
    ef_addr32 buf = ef_guest_address(text);
    uint32_t base;
    uint32_t i;
    uint32_t py;

    if ((uint16_t)row != selected_row) {
        guest_fn_dd370(0x31u, (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, colour);
        return;
    }
    guest_fn_dd370(0u, (uint32_t)(int32_t)(int16_t)(x + 1), (uint32_t)(int32_t)(int16_t)(y + 1), colour);
    guest_fn_dd370(0x9cu, (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, colour);
    base = (uint32_t)((int32_t)row * 0x73);
    if (EF_U8(0x0019b438u + base) != 0u) {
        py = 0x93u;
        for (i = 0u; (int16_t)i < 5; i++) {
            guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(0x00182174u)),
                           (uint32_t)(int32_t)(int16_t)py, 0x00182174u);
            py += 8u;
        }
        return;
    }
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b48du + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0x93u, buf);
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b491u + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0x9bu, buf);
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b495u + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0xa3u, buf);
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b4a3u + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0xabu, buf);
    guest_sprintf_a4342(buf, 0x00182178u, EF_U32(0x0019b4a7u + base));
    guest_fn_dd370(0x37u, (uint32_t)(int32_t)(int16_t)(0x55u - text_width_dd2f4(buf)), 0xb3u, buf);
}

/* 0x58714, 610 bytes. Debug overlay: clip to the full screen, print the selected object's header lines (object looked up by the id word at 0x1a823c, flag bits of +0x24, owner record +0x28) and then one line per non-empty row of the 80x8-word table at 0x1a5df0. */
void draw_debug_overlay_58714(void)
{
    uint32_t width = g_video_width;
    uint32_t height = g_video_height;
    ef_addr32 obj;
    int32_t y = 0x10;
    int16_t row;

    latch_values_ce328(0u, width - 1u, 0u, height - 1u);
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    obj = lookup_filtered_indexed_object(g_view_target_unit);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0x0cu, 0, 0, 0x00185d30u);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0x0fu, 0, 8, 0x00185d40u, g_network_game, g_network_player_count, g_network_players_ready);
    if (obj != 0u) {
        uint16_t flags;
        int32_t owner;

        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0cu, 0, 0x10, 0x00185d64u, (int32_t)(int16_t)EF_UNIT(obj)->owner, g_local_player);
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0cu, 0, 0x18, 0x00185d7cu, EF_UNIT(obj)->id,
                                 g_watched_unit);
        flags = EF_UNIT(obj)->flags;
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0cu, 0, 0x20, 0x00185d8cu, (uint32_t)((flags >> 3) & 1u),
                                 (uint32_t)((flags >> 2) & 1u), (uint32_t)((flags >> 1) & 1u));
        owner = EF_UNIT(obj)->flight;
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0cu, 0, 0x28, 0x00185da8u, owner,
                                 (uint32_t)EF_FLIGHT_GROUP(owner)->active);
        y = 0x30;
    }
    latch_values_ce328(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    for (row = 0; row < 0x50; row++) {
        uint32_t base = 0x001a5df0u + ((uint32_t)(int32_t)row << 4);
        uint16_t sum = 0u;
        int32_t k;

        for (k = 0; k < 8; k++)
            sum = (uint16_t)(sum + EF_U16(base + (uint32_t)(k * 2)));
        if (sum == 0u)
            continue;
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0x0fu, 0, (int16_t)y, 0x00185dc0u, (int32_t)row,
                                 EF_S32(base - 2u) >> 16, EF_S32(base) >> 16, EF_S32(base + 2u) >> 16,
                                 EF_S32(base + 4u) >> 16, EF_S32(base + 6u) >> 16, EF_S32(base + 8u) >> 16,
                                 EF_S32(base + 10u) >> 16, EF_S32(base + 12u) >> 16);
        y += 8;
    }
}

/* 0x78f3c, 489 bytes. Draw the info panel for the unit selected by the key in 0x12db9e ('-', '>' or '+'): pick its object id (the '+' key goes through the current group record table at 0x19bb58 and byte 0x12dc34), then print its uppercase name, a status word, its number plus group name and, when flag 0x127da9 is set, the labels of the eight table entries whose id matches the object's. */
void draw_unit_info_78f3c(void)
{
    char text[0x64];
    char name[0x34];
    ef_addr32 buf = ef_guest_address(text);
    ef_addr32 object;
    ef_flight_group *rec;
    uint32_t id;
    uint8_t key = g_view_mode;
    uint8_t i;
    uint16_t state;
    uint32_t fmt;

    if (key == 0x2du) {
        id = EF_U32(0x001a8234u);
    } else if (key == 0x3eu) {
        id = g_position_bin_packed;
    } else if (key == 0x2bu) {
        if (lookup_filtered_indexed_object((int16_t)g_watched_unit) == 0u)
            return;
        id = (uint32_t)EF_FLIGHT_GROUP(g_active_group)->units[g_view_member_index] << 16;
    } else {
        return;
    }
    object = lookup_filtered_indexed_object((int16_t)((int32_t)id >> 16));
    if (object == 0u)
        return;
    build_unit_name_7548c(buf, (uint32_t)EF_UNIT(object)->id);
    uppercase_string(buf);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0xfu, 0xa, 0x14, buf);
    rec = EF_FLIGHT_GROUP(EF_UNIT(object)->flight);
    state = (uint16_t)rec->side;
    if (state == 1u || state == 4u)
        fmt = EF_LOCALIZED(0x0012f4c8u);
    else if (state == 0u)
        fmt = EF_LOCALIZED(0x0012f4cdu);
    else
        fmt = EF_LOCALIZED(0x0012f4d7u);
    guest_sprintf_a4342(buf, fmt);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0xfu, 0xa, 0x1e, buf);
    rec = EF_FLIGHT_GROUP(EF_UNIT(object)->flight);
    guest_sprintf_a4342(buf, EF_LOCALIZED(0x0012f4e0u), (int32_t)rec->mission_group + 1);
    rec = EF_FLIGHT_GROUP(EF_UNIT(object)->flight);
    copy_string_9d749(ef_guest_address(name), 0x00125708u + (uint32_t)rec->mission * 20u);
    strcat_9ca57(buf, ef_guest_address(name));
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(0xfu, 0xa, 0x28, buf);
    if (g_network_game == 0u)
        return;
    for (i = 0u; i < 8u; i++) {
        if (EF_UNIT(object)->id == g_network_players[i].unit) {
            g_tactical_text_shadow = 1u;
            draw_shadowed_text_48c90(0xcu, 0xa, 0x32, 0x001a62f0u + (uint32_t)i * 17u);
        }
    }
}
