/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF2000_DECOMP_FILES_H
#define EF2000_DECOMP_FILES_H

#include <stddef.h>
#include <stdint.h>
#include "decomp_image.h"

/* Upper guest RAM reserved by the integrated native startup path. */
#define EF_DECOMP_DID_BASE (EF_DECOMP_RAM_SIZE - 0x50000u)
uint8_t *ef_decomp_did_member(int fd, const char *path, uint32_t *size);
void ef_decomp_files_enable_archives(void);

/* The GCC-only file adapters use a caller-chosen read-only data directory.
 * NULL disables file access, preserving the previous unbound probe boundary. */
int ef_decomp_files_begin(const char *directory);
int ef_decomp_files_enabled(void);
void ef_decomp_files_end(void);

/* Serve SIZE bytes of DATA for the top-level DOS file NAME instead of the
 * file in the data directory, which stays untouched. NULL NAME clears it. */
int ef_decomp_files_override(const char *name, const void *data, size_t size);

/* Also keep files the game writes in DIRECTORY, which is created on the first
 * write, and prefer them to the data directory. FILTER may return a malloc'ed
 * replacement for the bytes about to be saved (updating SIZE), or NULL.
 * NULL DIRECTORY keeps writes in memory only. */
typedef void *(*ef_decomp_save_filter)(const char *name, const void *data, size_t *size);
int ef_decomp_files_saves(const char *directory, ef_decomp_save_filter filter);

/* DOS find first/next. FIRST lists the plain files matching PATTERN (and the
 * directories when attribute bit 4 is set) and returns their number, or -1
 * when the directory does not exist. ENTRY fills the caller's 43-byte DTA. */
int ef_decomp_files_find_first(const char *pattern, unsigned int attributes);
int ef_decomp_files_find_entry(int index, uint8_t *dta);

/* Probe-only uncompressed read: 1 read, 0 absent, -1 compressed/unsupported. */
int ef_decomp_files_read_plain(uint32_t path, uint32_t dest, uint32_t length);

/* As above, retaining JR/RA headers and payloads verbatim. */
int ef_decomp_files_read_raw(uint32_t path, uint32_t dest, uint32_t length);

#endif
