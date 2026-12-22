/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef DECOMP_RAM_GLOBALS_H
#define DECOMP_RAM_GLOBALS_H

/* Place a named game global at its guest address in the test's static
 * array "ram", so that EF_* accesses and the name see the same bytes. */
#define RAM_GLOBAL(name, address) \
    __asm__(".globl " #name "\n.set " #name ", ram + " #address)

#endif
