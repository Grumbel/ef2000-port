/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_NATIVE_CLUMP_H
#define EF_NATIVE_CLUMP_H

#include "ef_types.h"

/* The original loader uses an 80-byte stack pathname and reads each
 * packed member into the space measured on its first pass. */
ef_addr32 native_clump_path(ef_addr32 descriptor);
ef_addr32 native_clump_list(ef_addr32 path, uint32_t size);
void native_clump_missing(ef_addr32 path);
void native_clump_read(ef_addr32 path, ef_addr32 data, uint32_t size);

#endif
