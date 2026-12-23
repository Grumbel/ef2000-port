/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xab820, 21 bytes. EAX value, six other registers preserved, plain RET.
 * Callers f1a02/f1a5f pass five and retain EDX/EBX respectively. */
void run_word_callback_ab820(uint32_t value)
{
    volatile uint32_t *callback = (volatile uint32_t *)
        ef_guest_memory_ptr(0x0041ed80u);

    /* Preserve separate original presence check and indirect-target read. */
    if (*callback != 0u)
        guest_callptr_eax_x(*callback, value & 0xffffu);
}

/* 0xab838, 6 bytes. */
void set_global_ab838(uint32_t value)
{
    g_optional_word_callback = value;
}
