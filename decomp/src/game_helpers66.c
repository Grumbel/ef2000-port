/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Flag tests, object reference clearing and player state switch. */

/* 0x69a40, 301 bytes. Test whether any of the low 13 flag bits of a weapon table entry is set. */
uint8_t weapon_flags_any_69a40(int16_t index)
{
    return (EF_U16((uint32_t)(int32_t)index * 0x91u + 0x0012bc95u) & 0x1fffu) != 0;
}

/* 0x8ef38, 270 bytes. Clear nine named object references for the object's id. */
void clear_named_references_8ef38(ef_addr32 object)
{
    static const uint32_t names[9] = {
        0x0018a974u, 0x0018a980u, 0x0018a98cu, 0x0018a994u, 0x0018a99cu,
        0x0018a9a8u, 0x0018a9b4u, 0x0018a9c0u, 0x0018a9ccu
    };
    uint32_t i;

    for (i = 0; i < 9; i++) {
        int16_t v = (int16_t)load_shape_de864(names[i]);

        set_page_word_e7c50((int16_t)(EF_S32(object + 0x1eu) >> 16), (uint16_t)v, (int16_t)(0x15u + i));
    }
}

/* 0x17f10, 289 bytes. Switch the player unit's mode when no blocking state is active. */
void switch_player_mode_17f10(void)
{
    int32_t kind;

    if (g_campaign_ended != 0 || EF_U8(0x001a363au) != 0 || EF_U8(0x00127d42u) != 0 || g_aid_reference_override != 0)
        return;
    if (lookup_filtered_indexed_object((int32_t)g_grid_secondary_selector >> 16) == 0)
        return;
    if (g_campaign_ended != 0 || EF_U8(0x001a363au) != 0 || EF_U8(0x00127d42u) != 0 || g_aid_reference_override != 0)
        return;
    guest_fn_7eec4_w();
    if ((EF_S32(g_preview_fallback_owner + 0x1d4u) >> 24) == 0x14)
        EF_U8(g_preview_fallback_owner + 0x1d7u) = 0;
    set_secondary_object_byte((uint8_t)guest_fn_85d00_w(1));
    EF_U8(0x00128168u) = 0;
    if ((EF_S32(0x001a5a82u) >> 16) == 1 && (EF_S32(g_preview_fallback_owner + 0x1d4u) >> 24) == 0x13)
        set_secondary_object_byte((uint8_t)guest_fn_85d00_w(1));
    kind = EF_S32(g_preview_fallback_owner + 0x1d4u) >> 24;
    if (kind == 0x14) {
        g_key_bindings_ready = 0;
        return;
    }
    if (kind == 0x13)
        reset_ui_panel_selection();
    g_key_bindings_ready = 1;
    g_cockpit_mode = 3;
    EF_U8(0x00128168u) = 0;
}
