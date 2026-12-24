/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

typedef uint32_t (*ef_credits_size)(ef_addr32);
typedef uint32_t (*ef_credits_load)(ef_addr32, ef_addr32);
typedef void (EF_CDECL *ef_credits_error)(ef_addr32, ...);

/* 0x371b0, 161 bytes. EAX=widget. Error callbacks may return; the original
 * default error handler preserves EDX (the file size) and ECX (the widget). */
void load_credits_window_371b0(ef_addr32 widget)
{
    char filename[144];
    ef_addr32 path = ef_guest_address(filename);
    uint32_t size;

    build_path_9c9c0(path, 0x00183298u);
#ifdef EF_DECOMP_NATIVE
    size = guest_callptr_eax_ret_x(g_resource_size_hook, path);
    if (size == 0)
        guest_callptr2_x(g_gui_error_hook, 0x001832b0u, path);
    if (g_credits_text_buffer == 0) {
        g_credits_text_buffer = alloc_zeroed_ab840(size + 16u);
        if (g_credits_text_buffer == 0)
            guest_callptr1_x(g_gui_error_hook, 0x001832d4u);
    }
    if ((uint8_t)guest_callptr_eaxedx_ret_x(g_resource_load_hook, path,
                                            g_credits_text_buffer) == 0)
        guest_callptr2_x(g_gui_error_hook, 0x001832fcu, path);
#else
    size = ((ef_credits_size)(uintptr_t)g_resource_size_hook)(path);
    if (size == 0)
        ((ef_credits_error)(uintptr_t)g_gui_error_hook)(0x001832b0u, path);
    if (g_credits_text_buffer == 0) {
        g_credits_text_buffer = alloc_zeroed_ab840(size + 16u);
        if (g_credits_text_buffer == 0)
            ((ef_credits_error)(uintptr_t)g_gui_error_hook)(0x001832d4u);
    }
    if ((uint8_t)((ef_credits_load)(uintptr_t)g_resource_load_hook)(
            path, g_credits_text_buffer) == 0)
        ((ef_credits_error)(uintptr_t)g_gui_error_hook)(0x001832fcu, path);
#endif
    confine_pointer_to_window(widget);
    set_window_text(widget, g_credits_text_buffer, 0);
}
