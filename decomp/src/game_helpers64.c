/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Status request selection and range-limited redraw. */

/* 0xa32e8, 98 bytes. Request the state matching the current limit, or a status string for a lookup. */
void request_status_for_a32e8(uint16_t key)
{
    if (g_dialog_active_index_count > (int32_t)g_session_entry_limit) {
        issue_state_request_a32c8(3);
        return;
    }
    if (EF_U8(0x00136dd0u) != 0) {
        issue_state_request_a32c8(2);
        return;
    }
    {
        int16_t r = (int16_t)guest_fn_a312c_w(key);

        if (r == -1) {
            issue_state_request_a32c8(1);
            return;
        }
        issue_state_request_a32c8(0);
        request_status_string_a3280((uint16_t)r);
    }
}

/* 0xd3c50, 84 bytes. Select the wide-span renderer or its shared textured tail. */
void redraw_wide_span_d3c50(void)
{
    int32_t a;
    int32_t b;
    int32_t d;

    if ((int16_t)((uint16_t)g_texture_right_x - (uint16_t)g_texture_left_x) < 0x10)
        goto textured;
    a = g_texture_left_depth_fixed >> 8;
    b = g_texture_right_depth_fixed >> 8;
    g_texture_left_depth = a;
    g_texture_right_depth = b;
    if (a >= 0x20000 || b >= 0x20000)
        goto textured;
    d = a - b;
    if (d < 0)
        d = -d;
    if (d > 0x800) {
        guest_fn_d3900_w();
        return;
    }
textured:
    /* Original branches enter d3cb2 after d3c50's PUSH EBP.
     * Calling d3cb0 supplies the same saved EBP for that shared body. */
    guest_fn_d3cb0_w();
}
