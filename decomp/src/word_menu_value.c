/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

/* 0x84dbc, 29 bytes. Word callback registered by 0x84d94 through 0xab838.
 * Looks up the signed item word for VALUE in the table at 0x12bc2c and
 * shows it with the fixed value 0x1f. EDX is preserved. */
void show_word_menu_value_84dbc(uint32_t value)
{
    /* The original loads the dword at 0x12bc2a + 2*value and keeps its
     * high word through SAR 16. */
    int32_t entry = EF_S32(0x0012bc2au + (value & 0xffffu) * 2u);

    show_menu_value_8018c((int16_t)(entry >> 16), 0x1fu);
}
