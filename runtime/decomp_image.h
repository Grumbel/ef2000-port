/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF2000_DECOMP_IMAGE_H
#define EF2000_DECOMP_IMAGE_H

#include <stddef.h>
#include <stdint.h>

/* Match DOS_BASE - GUEST_BASE in the hybrid X-32 runtime. */
#define EF_DECOMP_DOS_BASE 0xf1000000u
#define EF_DECOMP_DOS_SIZE 0x100000u
#define EF_DECOMP_RAM_SIZE (64u * 1024u * 1024u)
/* Host stack for native game code, mapped at a fixed address below 4 GiB.
 * The original is a flat 32-bit program whose functions pass the addresses
 * of their stack locals as data pointers; recovered C keeps those as
 * (ef_addr32)(uintptr_t)&local, which is exact inside this window. */
#if defined(_WIN32) && !defined(_WIN64)
#define EF_DECOMP_STACK_BASE 0x40000000u /* below the system DLLs */
#else
#define EF_DECOMP_STACK_BASE 0x70000000u
#endif
#define EF_DECOMP_STACK_SIZE (8u * 1024u * 1024u)

typedef struct ef_decomp_image_info {
    uint32_t payload_file_offset;
    uint32_t initialized_size;
    uint32_t bss_end;
} ef_decomp_image_info;

/* Structural parser for this version's FlashTek X-32 envelope, useful for
 * synthetic tests. Production loading separately requires the pinned hash. */
int ef_decomp_decode_layout(const uint8_t *exe, size_t length,
                            ef_decomp_image_info *info);

/* Install initialized guest bytes at offset zero and zero all remaining RAM.
 * The real original image is supplied by the user, never embedded in code. */
int ef_decomp_memory_load(const uint8_t *bytes, size_t length, uint32_t bss_end);
/* Install an English payload and return the mapped sizes in layout.
 * The production caller checks the executable digest before loading. */
int ef_decomp_load_english_payload(const uint8_t *payload, ef_decomp_image_info *layout);
void ef_decomp_memory_release(void);

/* A checked host span for native service bindings that access more than one
 * guest byte (e.g. the original memset wrapper). NULL on invalid bounds. */
void *ef_decomp_memory_span(uint32_t address, size_t length);

/* A checked host view of the NUL-terminated guest string at ADDRESS, in
 * guest RAM, the DOS region or the guest stack; NULL when no terminator
 * lies within MAX_LENGTH mapped bytes. */
const char *ef_decomp_memory_string(uint32_t address, size_t max_length);

/* Run FN(ARGC, ARGV) on a thread whose stack is the fixed low window above
 * and return its result; guest RAM accepts addresses inside that window.
 * Returns -1 with a message on stderr when the window cannot be mapped. */
int ef_decomp_run_on_guest_stack(int (*fn)(int, char **), int argc, char **argv);

/* SHA-pinned, read-only loader. Returns zero on success and sets a reason on
 * failure; does not execute original machine code. */
int ef_decomp_load_executable(const char *path, ef_decomp_image_info *info,
                              char *reason, size_t reason_capacity);

#endif
