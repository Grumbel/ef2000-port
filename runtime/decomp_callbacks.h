/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_DECOMP_CALLBACKS_H
#define EF_DECOMP_CALLBACKS_H

#include <stdint.h>

/* Call the recovered C function at guest ADDRESS with the Watcom register
 * arguments REGISTERS (EAX, EDX, EBX, ECX; AVAILABLE of them are valid).
 * Returns 0 when no linked function with at most AVAILABLE register
 * arguments is known for ADDRESS; otherwise stores EAX in RESULT. */
int ef_native_callback(uint32_t address, unsigned available, const uint32_t *registers,
                       uint32_t *result);

/* Stop the native run at the original ADDRESS (generated ABI stubs). */
void ef_native_boundary_stop(uint32_t address);

#endif
