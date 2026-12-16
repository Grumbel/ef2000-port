/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Full-screen cockpit displays: a display page stretched over the view,
 * with a mouse cursor that presses the display's buttons, shows their help
 * text and moves to the neighbouring display at the edges. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define CURSOR_X 0x0012287cu
#define CURSOR_Y 0x0012287eu
#define CURSOR_DISPLAY 0x0012288eu
#define PRESS_STATE 0x00122883u /* 0 held, 1 released, 2 repeating */
#define LAST_BUTTON 0x00122880u
#define HOVER_TIME 0x00121ed0u
#define RELEASE_TIME 0x00121eceu
#define FIRST_BUTTON 0x00121ec8u /* word per display */
#define BUTTONS 0x00121fb4u /* 0x1d-byte entries */
#define ORIGIN_X 0x00128236u
#define ORIGIN_Y 0x00128238u
#define TEXT_ORIGIN_X 0x0012823au
#define TEXT_ORIGIN_Y 0x0012823cu
#define DRAG_X 0x00197c40u
#define DRAG_Y 0x00197c42u
#define DRAG_BUTTON 0x00197c44u

/* Button entry fields. */
#define BUTTON_X 4u
#define BUTTON_Y 6u
#define BUTTON_W 8u
#define BUTTON_H 0xau
#define BUTTON_FLAGS 0xeu /* 1 drag, 4 repeat, 8 disabled */
#define BUTTON_HELP 0x10u
#define BUTTON_ACTION 0x19u

static ef_addr32 button(int32_t index)
{
    return BUTTONS + (uint32_t)index * 0x1du;
}

/* 0x12e10: the first of COUNT buttons from FIRST under the cursor, or -1
 * when none is or it is disabled. */
static int32_t hit_test_buttons_12e10(int32_t first, int16_t count)
{
    int32_t index = first;
    int found = 0;

    while (count != 0 && !found) {
        ef_addr32 entry = button((int16_t)index);
        int32_t x = EF_S16(CURSOR_X), y = EF_S16(CURSOR_Y);

        if (x >= EF_S16(entry + BUTTON_X) &&
            x < EF_S16(entry + BUTTON_X) + EF_S16(entry + BUTTON_W) &&
            y >= EF_S16(entry + BUTTON_Y) &&
            y < EF_S16(entry + BUTTON_Y) + EF_S16(entry + BUTTON_H)) {
            found = 1;
        } else {
            count--;
            index++;
        }
    }
    if (!found || (EF_U16(button((int16_t)index) + BUTTON_FLAGS) & 8u) != 0u)
        return -1;
    return index;
}

static void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t colour)
{
    renderer_viewport_five_c8ccc((uint16_t)y1, (uint16_t)x1, (uint16_t)y0,
                                 (uint16_t)x0, (uint16_t)colour);
}

/* Read the mouse into the display cursor, relative to the display's
 * unscaled origin. */
static void move_cursor(uint8_t display, int16_t *moved_x, int16_t *moved_y)
{
    int16_t dx, dy;
    uint16_t buttons;

    mouse_read_motion_ce02c(ef_guest_address(&dx), ef_guest_address(&dy));
    if (get_global_ce08c() == 0u) {
        EF_U16(CURSOR_X) = (uint16_t)(EF_U16(CURSOR_X) + dx);
        EF_U16(CURSOR_Y) = (uint16_t)(EF_U16(CURSOR_Y) + dy);
    } else {
        query_pointer_cdfe8(CURSOR_X, CURSOR_Y, ef_guest_address(&buttons));
        EF_S16(CURSOR_X) = (int16_t)((EF_S16(CURSOR_X) >> g_tactical_display_mode) -
                                     EF_S16(ORIGIN_X));
        EF_S16(CURSOR_Y) = (int16_t)((EF_S16(CURSOR_Y) >> g_tactical_display_mode) -
                                     EF_S16(ORIGIN_Y));
    }
    if (dx != 0 || dy != 0)
        EF_U16(HOVER_TIME) = 0u;
    if (EF_U16(CURSOR_DISPLAY) != display) {
        EF_U16(CURSOR_DISPLAY) = display;
        EF_U16(CURSOR_X) = 0x6eu;
        EF_U16(CURSOR_Y) = 0x5au;
    }
    *moved_x = dx;
    *moved_y = dy;
}

/* A click at an edge of the zoomed display moves to its neighbour: the
 * three panel displays 1, 2, 4 in a row above 8, 0x10, 0x20. */
static void step_to_neighbour(void)
{
    int32_t x = EF_S16(CURSOR_X), y = EF_S16(CURSOR_Y);

    switch (g_scene_transition_flags) {
    case 0x01u:
        if (x >= 0xe4) g_scene_transition_flags = 0x02u;
        if (y <= 0) g_scene_transition_flags = 0x08u;
        break;
    case 0x02u:
        if (x <= -4) g_scene_transition_flags = 0x01u;
        if (EF_S16(CURSOR_X) >= 0xe4) g_scene_transition_flags = 0x04u;
        if (y <= 0) g_scene_transition_flags = 0x10u;
        break;
    case 0x04u:
        if (x <= -4) g_scene_transition_flags = 0x02u;
        if (y <= 0) g_scene_transition_flags = 0x20u;
        break;
    case 0x08u:
        if (x >= 0xe4) g_scene_transition_flags = 0x10u;
        if (y >= 0xb9) g_scene_transition_flags = 0x01u;
        break;
    case 0x10u:
        if (x <= -4) g_scene_transition_flags = 0x08u;
        if (EF_S16(CURSOR_X) >= 0xe4) g_scene_transition_flags = 0x20u;
        if (y >= 0xb9) g_scene_transition_flags = 0x04u;
        break;
    case 0x20u:
        if (x <= -4) g_scene_transition_flags = 0x10u;
        /* ORIGINAL BUG: the lower right display leads to the upper right
         * one, as from 0x10; 2 above it is never reached this way. */
        if (y >= 0xb9) g_scene_transition_flags = 0x04u;
        break;
    default:
        break;
    }
}

static void clamp_cursor(void)
{
    if (EF_S16(CURSOR_X) > 0xe4)
        EF_U16(CURSOR_X) = 0xe4u;
    if (EF_S16(CURSOR_X) < -4)
        EF_S16(CURSOR_X) = -4;
    if (EF_S16(CURSOR_Y) > 0xb9)
        EF_U16(CURSOR_Y) = 0xb9u;
    if (EF_S16(CURSOR_Y) < 0)
        EF_U16(CURSOR_Y) = 0u;
}

/* Press button HIT of a panel display. */
static void press_button(int32_t hit)
{
    ef_addr32 entry = button(hit);

    if (EF_U8(PRESS_STATE) == 1u) {
        claim_ui_slot_801e4(0x12, 1u, 0u);
        EF_U8(PRESS_STATE) = 2u;
    }
    if ((EF_U16(entry + BUTTON_FLAGS) & 1u) != 0u) {
        EF_U16(DRAG_X) = EF_U16(CURSOR_X);
        EF_U16(DRAG_BUTTON) = (uint16_t)hit;
        EF_U16(DRAG_Y) = EF_U16(CURSOR_Y);
    } else {
        EF_U8(entry) = (uint8_t)(1u - EF_U8(entry));
        draw_button_11e7c((int16_t)hit);
        refresh_group_entries_12210((int16_t)hit);
    }
    EF_U16(LAST_BUTTON) = (uint16_t)hit;
    if (EF_U32(entry + BUTTON_ACTION) != 0u)
        guest_callptr_eax_x(EF_U32(entry + BUTTON_ACTION), (uint32_t)hit * 0x1du);
    if ((EF_U16(entry + BUTTON_FLAGS) & 4u) == 0u)
        EF_U8(PRESS_STATE) = 0u;
}

static void clip_to(int32_t x0, int32_t x1, int32_t y0, int32_t y1)
{
    latch_values_ce328((uint32_t)x0, (uint32_t)x1, (uint32_t)y0, (uint32_t)y1);
    store_four_dwords_17cf9c((uint32_t)x0, (uint32_t)x1, (uint32_t)y0, (uint32_t)y1);
}

/* The help text of button HIT beside it, boxed, with the box scaled to
 * the zoomed display and the text not. */
static void draw_help_text(int32_t hit)
{
    ef_addr32 entry = button(hit);
    ef_addr32 help = EF_U32(entry + BUTTON_HELP);
    int32_t zoom = g_tactical_display_mode + 1;
    int32_t bx = EF_S16(entry + BUTTON_X), by = EF_S16(entry + BUTTON_Y);
    int16_t tx, ty;
    int32_t width, left, right, top, bottom, x, y;

    if (help == 0u)
        return;
    if (by > 0x96) {
        if (bx > 0x64)
            tx = (int16_t)(bx + EF_S16(entry + BUTTON_W) -
                           (int16_t)formatted_width_48da0(help) / zoom);
        else
            tx = (int16_t)bx;
        ty = (int16_t)(by - 0x12);
    } else {
        if (bx > 0x64)
            tx = (int16_t)(bx - (int16_t)formatted_width_48da0(help) / zoom - 10);
        else
            tx = (int16_t)(bx + EF_S16(entry + BUTTON_W) + 10);
        ty = (int16_t)(EF_S16(entry + BUTTON_H) / 2 + by - 3);
    }
    g_tactical_text_shadow = 1u;
    width = (int16_t)formatted_width_48da0(help);
    x = EF_S16(ORIGIN_X) + tx;
    y = EF_S16(ORIGIN_Y) + ty;
    fill_rect_ceccc(3u, (x - 1) * zoom, (y - 1) * zoom - g_tactical_display_mode,
                    (x + 1) * zoom + width, (y + 5) * zoom);
    left = (x - 1) * zoom - 1;
    right = (x + 1) * zoom + width;
    top = (y - 1) * zoom - g_tactical_display_mode - 1;
    bottom = (y + 5) * zoom + 1;
    line(left, top, left, bottom, 1u);
    line(left, bottom, right, bottom, 1u);
    width = (int16_t)formatted_width_48da0(help);
    line((x + 1) * zoom + width, bottom, (x + 1) * zoom + width, top, 1u);
    line(left, top, right, top, 1u);
    draw_shadowed_text_48c90(1u, (int16_t)(EF_S16(ORIGIN_X) + tx),
                             (int16_t)(EF_S16(ORIGIN_Y) + ty), help);
}

/* 0x12318: cursor and buttons of the zoomed DISPLAY (0-2 panel displays,
 * 3-5 the lower row). */
void draw_display_cursor_12318(int32_t display_arg)
{
    uint8_t display = (uint8_t)display_arg;
    int32_t hit = -1;
    int32_t zoom, x, y;
    int16_t dx, dy;
    uint8_t click;

    move_cursor(display, &dx, &dy);
    click = (uint8_t)(mouse_read_buttons_ce064() & 1u);
    if ((mouse_read_buttons_ce064() & 2u) != 0u)
        g_scene_transition_flags = 0u;
    if (click)
        step_to_neighbour();
    clamp_cursor();
    zoom = g_tactical_display_mode + 1;
    if (display == 0u || display == 1u || display == 2u) {
        hit = (int16_t)hit_test_buttons_12e10(EF_S16(FIRST_BUTTON + display * 2u), 0x12);
        if (!click) {
            EF_U8(PRESS_STATE) = 1u;
            EF_U16(RELEASE_TIME) = 0u;
        } else if (EF_U8(PRESS_STATE) != 0u && hit != -1) {
            press_button(hit);
        }
        clip_to((EF_S16(ORIGIN_X) + 1) * zoom, (EF_S16(ORIGIN_X) + 0xdb) * zoom,
                (EF_S16(ORIGIN_Y) + 1) * zoom, (EF_S16(ORIGIN_Y) + 0xb8) * zoom);
    } else {
        clip_to(zoom, zoom * 300, (EF_S16(ORIGIN_Y) + 1) * zoom,
                (EF_S16(ORIGIN_Y) + 0xb8) * zoom);
    }
    x = EF_S16(ORIGIN_X) + EF_S16(CURSOR_X);
    y = EF_S16(ORIGIN_Y) + EF_S16(CURSOR_Y);
    if (EF_S16(HOVER_TIME) < 0x96) {
        if (hit == -1) {
            line((x - 5) * zoom, y * zoom, (x + 5) * zoom, y * zoom, 0xfu);
            line(x * zoom, (y - 5) * zoom, x * zoom, (y + 5) * zoom, 0xfu);
        } else {
            line((x - 5) * zoom, (y - 5) * zoom, (x + 5) * zoom, (y - 5) * zoom, 0xfu);
            line((x + 5) * zoom, (y - 5) * zoom, (x + 5) * zoom, (y + 5) * zoom, 0xfu);
            line((x + 5) * zoom, (y + 5) * zoom, (x - 5) * zoom, (y + 5) * zoom, 0xfu);
            line((x - 5) * zoom, (y + 5) * zoom, (x - 5) * zoom, (y - 5) * zoom, 0xfu);
            if (EF_S16(HOVER_TIME) < 0x96)
                draw_help_text(hit);
        }
    }
    EF_U16(HOVER_TIME) = (uint16_t)(EF_U16(HOVER_TIME) + g_simulation_tick_step);
}

/* 0x636e8: stretch the page bitmap of DISPLAY over the view as a textured
 * quad, then run its cursor. Display 9 is the 320x135 text strip. */
void draw_zoomed_display_636e8(int32_t display_arg)
{
    uint8_t display = (uint8_t)display_arg;
    int32_t zoom = g_tactical_display_mode + 1;
    int16_t quad[17];
    int32_t x0, y0, x1, y1, u1, v1;
    int8_t slot;

    if (display == 9u) {
        u1 = 0xc0;
        v1 = 0x50;
        x0 = EF_S16(TEXT_ORIGIN_X) * zoom;
        y0 = EF_S16(TEXT_ORIGIN_Y) * zoom;
        x1 = (EF_S16(TEXT_ORIGIN_X) + 0x140) * zoom;
        y1 = (EF_S16(TEXT_ORIGIN_Y) + 0x87) * zoom;
    } else {
        u1 = 0xdc;
        v1 = 0xba;
        x0 = EF_S16(ORIGIN_X) * zoom;
        y0 = EF_S16(ORIGIN_Y) * zoom;
        x1 = (EF_S16(ORIGIN_X) + 0xdc) * zoom;
        y1 = (EF_S16(ORIGIN_Y) + 0xba) * zoom;
    }
    quad[0] = 4;
    quad[1] = 0;            quad[2] = 0;
    quad[3] = (int16_t)u1;  quad[4] = 0;
    quad[5] = (int16_t)u1;  quad[6] = (int16_t)v1;
    quad[7] = 0;            quad[8] = (int16_t)v1;
    quad[9] = (int16_t)x0;  quad[10] = (int16_t)y0;
    quad[11] = (int16_t)x1; quad[12] = (int16_t)y0;
    quad[13] = (int16_t)x1; quad[14] = (int16_t)y1;
    quad[15] = (int16_t)x0; quad[16] = (int16_t)y1;
    x0 = quad[9];
    y0 = quad[10];
    x1 = quad[11];
    y1 = quad[14];
    slot = (int8_t)EF_U8(0x00127a98u + display * 10u + 8u);
    if (get_text_slot_cd7f0(slot) != 0u) {
        latch_values_ce328((uint32_t)x0, (uint32_t)x1, (uint32_t)y0, (uint32_t)y1);
        store_four_dwords_17cf9c((uint32_t)(x0 + 2), (uint32_t)(x1 - 2), (uint32_t)(y0 + 2),
                                 (uint32_t)(y1 - 2));
        g_renderer_texture_source = get_text_slot_cd7f0(slot);
        call_e9a24_c3888();
        render_texture_stream_c4a50(ef_guest_address(quad));
        /* The original leaves the clip with both x edges moved left. */
        latch_values_ce328((uint32_t)(x0 - 2), (uint32_t)(x1 - 2), (uint32_t)(y0 + 2),
                           (uint32_t)(y1 - 2));
    }
    draw_display_cursor_12318(display);
}
