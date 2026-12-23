/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x120485, 49 bytes. Install once, but apply the x87 control word on
 * every call, including the already-installed path. */
void install_runtime_hook_120485(void)
{
    if (EF_U32(0x00160790u) != 0x001207a3u) {
        g_soft_float_signal_callback = 0x0010dc4bu;
        initialize_x87_runtime_120746();
        EF_U32(0x00160790u) = 0x001207a3u;
    }
    guest_fn_120800_x();
}

#ifdef EF_DECOMP_NATIVE
#include "ef_native_x87.h"
#else
extern uint8_t g_x87_hardware_type;

uint16_t read_extra_segment(void);
void restore_extra_segment(uint16_t selector);
#endif
#ifdef __WATCOMC__
#pragma aux read_extra_segment = "mov ax,es" value [ax] modify exact [ax]
#pragma aux restore_extra_segment = "mov es,ax" parm [ax] modify exact []
#endif

/* 0x120746, 93 bytes. Install the x87 vector once when hardware is available.
 * Vector services preserve DS but can leave ES holding a returned selector. */
void initialize_x87_runtime_120746(void)
{
#ifndef EF_DECOMP_NATIVE
    uint16_t saved_es;
#endif

    if (g_saved_x87_vector_selector != 0 || g_x87_hardware_type == 0)
        return;

#ifdef EF_DECOMP_NATIVE
    /* The mapped cold image has no detected coprocessor. Installing
     * an extender-specific vector requires a separate DOS service. */
    native_x87_vector_boundary();
#else
    saved_es = read_extra_segment();
    switch (g_dos_extender_mode) {
    case 0:
        install_dos_x87_vector_mode0();
        break;
    case 1:
        install_dos_x87_vector_mode1();
        break;
    case 9:
        install_dpmi_x87_vector();
        break;
    default:
        install_extender_x87_vector();
        break;
    }
    x87_unmask_exceptions();
    restore_extra_segment(saved_es);
#endif
}

/* 0x11d24e. Install the runtime hook (0x120485). */
uint32_t startup_install_hook(uint32_t a)
{
    return guest_tail_120485(a);
}
