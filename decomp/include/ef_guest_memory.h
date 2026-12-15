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
ef_addr32 ef_guest_address(const void *pointer);
#else
#define ef_guest_address(pointer) ((ef_addr32)(uintptr_t)(pointer))
#endif

#endif
