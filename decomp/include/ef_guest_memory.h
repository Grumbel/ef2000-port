/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_GUEST_MEMORY_H
#define EF_GUEST_MEMORY_H

#include "ef_types.h"

#if (defined(EF_DECOMP_HOST_TEST) || defined(EF_DECOMP_NATIVE)) && defined(__WATCOMC__)
#error Host guest-memory translation must never be enabled in an OpenWatcom guest build
#endif

/* In the 32-bit guest, original pointer values address mapped guest RAM.
 * Host tests and the native Linux decomp provide a bounded guest-RAM mapping.
 * OpenWatcom uses direct addresses inside its original 32-bit address space. */
#if defined(EF_DECOMP_HOST_TEST) || defined(EF_DECOMP_NATIVE)
void *ef_guest_memory_ptr(ef_addr32 address);
#else
static void *ef_guest_memory_ptr(ef_addr32 address)
{
    return (void *)(uintptr_t)address;
}
#endif

/* The guest address of an object in guest memory: the inverse of
 * ef_guest_memory_ptr. Only the native decomp maps guest RAM elsewhere. */
#if defined(EF_DECOMP_NATIVE)
ef_addr32 ef_guest_pointer_address(const void *pointer);
/* Native builds name some guest arrays by their integer guest address;
 * those pass through unchanged, host pointers are translated. */
#define ef_guest_address(object) \
    _Generic((object), \
        int: (ef_addr32)(uintptr_t)(object), \
        unsigned int: (ef_addr32)(uintptr_t)(object), \
        long: (ef_addr32)(uintptr_t)(object), \
        unsigned long: (ef_addr32)(uintptr_t)(object), \
        long long: (ef_addr32)(uintptr_t)(object), \
        unsigned long long: (ef_addr32)(uintptr_t)(object), \
        default: ef_guest_pointer_address((const void *)(uintptr_t)(object)))
#else
#define ef_guest_address(pointer) ((ef_addr32)(uintptr_t)(pointer))
#endif

/* The guest address of a named global, usable in static initializers:
 * OpenWatcom relocates the symbol; the native build, whose guest RAM is
 * mapped at run time, takes the address constant tools/gen_native_globals.py
 * generates for each ef_globals.h extern. */
#if defined(EF_DECOMP_NATIVE)
#define EF_GLOBAL_ADDRESS(name) EF_ADDRESS_##name
#else
#define EF_GLOBAL_ADDRESS(name) ((ef_addr32)(uintptr_t)(name))
#endif

/* The guest code address of a recovered function stored as a callback.
 * The native decomp dispatches callbacks by their original address. */
#if defined(EF_DECOMP_NATIVE)
#define EF_CODE_ADDRESS(function, address) ((ef_addr32)(address))
#else
#define EF_CODE_ADDRESS(function, address) ((ef_addr32)(uintptr_t)(function))
#endif

#endif
