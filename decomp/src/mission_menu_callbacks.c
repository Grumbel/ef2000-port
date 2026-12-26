/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x4ec44, 44 bytes: the Mission1Click body subtracts 60 from the
 * unsigned 16-bit speed (wrapping) then clamps only small values. */
void mpDecSpeed(void)
{
    uint16_t speed = (uint16_t)(g_route_speed - 60u);
    g_route_speed = speed;
    if (speed < 120u)
        g_route_speed = 120u;
    update_route_summary();
}

static void close_warning(ef_addr32 identifier)
{
    ef_addr32 window = find_gui_window(identifier);
    close_gui_window(EF_U8(window + 0x10u));
    use_whole_screen_view();
}

/* 0x4f2f8, 28 bytes: dialog OK selects its widget's +0x10 byte. */
void mpWarningOkClick(void)
{
    close_warning(0x184b80u);
}

/* 0x4f36c, 28 bytes: warning dialog follows identical sequence. */
void cgWarningOkClick(void)
{
    close_warning(0x184e18u);
}

/* 0x505e4, 32 bytes: close and release campaign dialog in order. */
void mpClickCampaign(void)
{
    ef_addr32 window = find_gui_window(0x184ec4u);
    open_named_gui_window(0x184ec4u);
    confine_pointer_to_window(window);
}

/* 0x50604, 52 bytes: restore three saved menu state bytes and leave. */
void mpReturnToCampaign(void)
{
    g_map_show_nato = EF_U8(0x1a53d8u);
    g_map_show_russian = EF_U8(0x1a53d9u);
    g_map_show_neutral = EF_U8(0x1a53dau);
    use_whole_screen_view();
    g_planner_mode = 6u;
}

/* 0x50750, 32 bytes: task toggle is zero-vs-nonzero, not XOR 1. */
void mpToggleIcons(void)
{
    uint8_t task = g_planner_tasks_shown;

    g_map_markers_changed = 1u;
    g_planner_map_changed = 1u;
    g_planner_tasks_shown = task == 0u;
}

static uint8_t menu_widget_id(ef_addr32 name)
{
    ef_addr32 item = find_gui_window(name);
    return EF_U8(item + 0x10u);
}

/* 0x507f4, 23 bytes: set role by selected widget's choice byte. */
void mpClickV8Okay(void)
{
    close_gui_window(menu_widget_id(0x184eccu));
}

/* 0x5080c, 46 bytes: select aircraft type, deselect previous selection. */
void mpSetRole(void)
{
    close_gui_window(menu_widget_id(0x184af0u));
    open_gui_window(menu_widget_id(0x184a8cu));
}

/* 0x50c2c, 18 bytes: tail-jump to map zoom or the high-score callback. */
void mpClickMap(ef_addr32 widget)
{
    if (EF_U8(0x1a53deu) == 0u)
        mpMapSelect(widget);
    else
        gcZoomMapInOut(widget);
}

/* 0x50c40, 43 bytes: invert + update target view label. */
void mpChangeMode(ef_addr32 widget)
{
    uint8_t mode = (uint8_t)(1u - EF_U8(0x1a53deu));
    EF_U8(0x1a53deu) = mode;
    set_icon_text(widget, mode == 0u ? EF_LOCALIZED(0x13211eu) : EF_LOCALIZED(0x132119u));
}
