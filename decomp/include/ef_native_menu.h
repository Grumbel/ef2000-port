/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_NATIVE_MENU_H
#define EF_NATIVE_MENU_H

#include <stdint.h>

void native_real_mode_call(const uint32_t in[7], uint32_t out[7]);
void native_video_boundary(void);

#endif
