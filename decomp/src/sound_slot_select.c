/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* The stack-call shim uses ECX for the target; expose its clobbers here. */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_callptr2_x parm [eax] [edx] [ebx] modify [eax ecx edx]
#endif

/* 0x98050, 141 bytes. Play tune SLOT (0..3), when MIDI music is on, instead
 * of the one before. If it cannot be played, music is switched off and the
 * settings are written. */
void select_tune(uint8_t slot)
{
    ef_addr32 record;

    if (g_music_available == 0u)
        return;
    if (g_music_mode != 1u)
        return;
    if (slot >= 4u)
        guest_callptr2_x(g_gui_error_hook, 0x0018ad0cu, slot);
    /* A returning error callback does not stop the unchecked selection. */
    if (slot != g_active_tune) {
        stop_tune(slot);
        record = g_tune_records + (uint32_t)slot * 13u;
        if (play_midi_sequence(record) != 0u) {
            g_music_mode = 0u;
            g_music_available = 0u;
            rewrite_status_file_82e40();
        }
    }
    g_active_tune = slot;
    g_tune_selected = 1u;
}
