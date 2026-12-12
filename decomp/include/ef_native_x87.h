/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_NATIVE_X87_H
#define EF_NATIVE_X87_H

/* Map the two exception hooks into the same virtual X-32 address space.
 * The DOS selectors and control word never refer to host CPU state. */
#include "ef_mem.h"
#define g_x32_fpe_hook_slot EF_S32(0x00120d28u)
#define g_previous_fpe_offset EF_U32(0x00132a88u)
#define g_previous_fpe_selector EF_U16(0x00132a8cu)
#define g_fpe_handler_data_selector EF_U16(0x00132a94u)
#define g_fpe_double_hook_message 0x0017f110u
#define g_saved_x87_vector_selector EF_U16(0x0017ee34u)
#define g_x87_initial_control_word EF_U16(0x0017d500u)
#define g_x87_hardware_type EF_U8(0x0013719cu)

extern uint16_t native_x87_control_word;
void native_x87_vector_boundary(void);

#endif
