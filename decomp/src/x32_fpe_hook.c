/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

#ifdef EF_DECOMP_NATIVE
#include "ef_native_x87.h"
#else
extern int32_t g_x32_fpe_hook_slot;
extern uint32_t g_previous_fpe_offset;
extern uint16_t g_previous_fpe_selector;
extern uint16_t g_fpe_handler_data_selector;
extern const char g_fpe_double_hook_message[];
#endif

uint32_t x32_fpe_data_selector(void);
uint32_t x32_fpe_code_selector(void);
#ifdef __WATCOMC__
#pragma aux x32_fpe_data_selector = "mov eax,ds" value [eax] modify exact [eax]
#pragma aux x32_fpe_code_selector = "mov eax,cs" value [eax] modify exact [eax]
#endif

/* 0x81c. Hook the extender's floating-point interrupt and register cleanup. */
int32_t install_x32_fpe_hook_81c(void)
{
    uint64_t previous_vector;
    uint32_t data_selector;
    uint32_t code_selector;

    if (g_x32_fpe_hook_slot != -1)
        ui_report_missing_record(ef_guest_address(g_fpe_double_hook_message));

    previous_vector = dos_call_2502_348(0x75u);
    g_previous_fpe_selector = (uint16_t)(previous_vector >> 32);
    g_previous_fpe_offset = (uint32_t)previous_vector;
    data_selector = x32_fpe_data_selector();
    code_selector = x32_fpe_code_selector();
    g_fpe_handler_data_selector = (uint16_t)data_selector;
    g_x32_fpe_hook_slot = (int32_t)start_timer_734(0x75u, data_selector,
                                                  0x9c358u, code_selector);
    return push_handler_9c3cf(0x7acu);
}
