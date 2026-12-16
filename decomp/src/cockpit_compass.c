/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define COMPASS_SLOT 0xf
#define LADDER_SLOT 0xd
#define HEADING_FORMAT 0x001834a4u /* "%03hd" */

/* Signed sine and cosine words of the 0x141e08 table for an angle word. */
static int32_t sine_word(uint32_t angle)
{
    return EF_S32(0x00141e06u + (angle >> 3) * 2u) >> 16;
}

static int32_t cosine_word(uint32_t angle)
{
    return EF_S32(0x00142e06u + (angle >> 3) * 2u) >> 16;
}

static void compass_line(uint32_t colour, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    g_tactical_pending_line.color = (uint16_t)colour;
    g_tactical_pending_line.x0 = (int16_t)x0;
    g_tactical_pending_line.y0 = (int16_t)y0;
    g_tactical_pending_line.x1 = (int16_t)x1;
    g_tactical_pending_line.y1 = (int16_t)y1;
    forward_record_cf78c();
}

/* A needle from radius 12 to radius 9 around (0x5f, 0x84), drawn 2x2
 * pixels thick. */
static void compass_needle(uint32_t colour, uint32_t angle)
{
    int32_t s = sine_word(angle);
    int32_t c = cosine_word(angle);
    int32_t outer_x = -(s * 12) >> 15;
    int32_t outer_y = -(c * 12) >> 15;
    int32_t inner_x = -(s * 9) >> 15;
    int32_t inner_y = -(c * 9) >> 15;
    int32_t dx, dy;

    for (dy = 0; dy < 2; dy++)
        for (dx = 0; dx < 2; dx++)
            compass_line(colour, outer_x + 0x5f + dx, outer_y + 0x84 + dy,
                         inner_x + 0x5f + dx, inner_y + 0x84 + dy);
}

/* 0x38ce4: the compass on cockpit text slot 15. Colour 12 marks the
 * bearing TAPE, colour 2 the HEADING, which is also printed in degrees. */
void draw_compass_38ce4(int32_t heading, int32_t tape)
{
    uint32_t face = get_text_slot_cd7f0(COMPASS_SLOT);
    uint32_t target;
    uint32_t angle = (uint16_t)heading;
    char text[8];
    int16_t width;

    if (face == 0u)
        return;
    target = get_text_slot_cd7f0(COMPASS_SLOT);
    if (target == 0u)
        return;
    enter_scroll_mode_c39f0(target, 0x100u, 0xc0u);
    blit_masked_cd82c(0u, 0u, 0u, 0u, 0x77u, 0x52u, 0x1au, 0x1au, 0xa4u, 0x63u, face);
    compass_needle(12u, (uint16_t)tape);
    compass_needle(2u, angle);
    store_four_dwords_17cf9c(0u, EF_U32(0x0015b744u) - 1u, 0u, EF_U32(0x0015b748u) - 1u);
    guest_sprintf_a4342(ef_guest_address(text), HEADING_FORMAT,
                        (int32_t)(int16_t)((int32_t)angle / 0xb6));
    width = (int16_t)formatted_text_width_48c34(1u, ef_guest_address(text));
    draw_formatted_text_mode_48bb0(2u, 1u, (int16_t)(0x60 - (width >> 1)), 0x82,
                                   ef_guest_address(text));
    leave_scroll_mode_c39ac();
}

/* 0x390a4: the climb ladder on cockpit text slot 15, with a marker at
 * row 0x7e + CLIMB drawn from slot 13's bitmap. */
void draw_climb_ladder_390a4(int32_t climb)
{
    uint32_t marker = get_text_slot_cd7f0(LADDER_SLOT);
    uint32_t target = get_text_slot_cd7f0(COMPASS_SLOT);
    uint16_t row = (uint16_t)((int16_t)climb + 0x7e);

    if (marker == 0u || target == 0u)
        return;
    enter_scroll_mode_c39f0(target, 0x100u, 0xc0u);
    latch_values_ce328(3u, 0xbu, 0x63u, 0x98u);
    store_four_dwords_17cf9c(3u, 0xbu, 0x63u, 0x98u);
    blit_masked_cd82c(0u, 0u, 0u, 0u, 0x63u, 3u, 0x36u, 9u, 0u, 0xdeu, marker);
    renderer_viewport_five_c8ccc(row, 6u, 0x7eu, 6u, 0xfu);
    renderer_viewport_five_c8ccc(row, 7u, 0x7eu, 7u, 0xfu);
    renderer_viewport_five_c8ccc(row, 9u, row, 4u, 0xfu);
    renderer_viewport_five_c8ccc((uint16_t)(row + 1u), 9u, (uint16_t)(row + 1u), 4u, 0xfu);
    leave_scroll_mode_c39ac();
}
