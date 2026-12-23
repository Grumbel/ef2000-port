/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Language tables and spoken numbers. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x45bfc, 412 bytes. Select the language tables for LANGUAGE (AL): store the byte in dword 0x1a51f0 and point the ten table slots 0x1a5218, 0x1a51f4, 0x1a5204, 0x1a520c, 0x1a5208, 0x1a51f8, 0x1a51fc, 0x1a5214, 0x1a5210, 0x1a5200 at the set for language 0, 1 or 2; any other value reports 0x184688 through the error hook. */
void select_language_tables_45bfc(uint32_t language)
{
    static const uint32_t sets[3][10] = {
        { 0x126e06u, 0x1268c0u, 0x126960u, 0x126a2cu, 0x126a38u, 0x12b12cu, 0x12b150u, 0x12b120u, 0x12b138u, 0x12b15cu },
        { 0x127236u, 0x126910u, 0x126988u, 0x126a30u, 0x126a3cu, 0x12b130u, 0x12b154u, 0x12b124u, 0x12b13cu, 0x12b160u },
        { 0x127666u, 0x1269b0u, 0x126a00u, 0x126a34u, 0x126a40u, 0x12b134u, 0x12b158u, 0x12b128u, 0x12b140u, 0u }
    };
    static const uint32_t slots[10] = {
        0x001a5218u, 0x001a51f4u, 0x001a5204u, 0x001a520cu, 0x001a5208u,
        0x001a51f8u, 0x001a51fcu, 0x001a5214u, 0x001a5210u, 0x001a5200u
    };
    uint32_t lang = language & 0xffu;
    uint32_t i;
    EF_U32(0x001a51f0u) = lang;
    if (lang > 2u) {
        guest_callptr1_x(g_gui_error_hook, 0x00184688u);
        return;
    }
    for (i = 0u; i < 10u; i++)
        EF_U32(slots[i]) = sets[lang][i];
}

/* 0x45dd4, 358 bytes. Spell the number VALUE (EAX) as a list of glyph words at 0x1a522a (word 0 holds the count, the glyphs follow at +2, +4, ...): thousands from the table pointed to by 0x1a51f4 (glyph = word +2 of the entry, followed by the word of 0x1a5208 +2 in the second slot), hundreds likewise with the "hundred" glyph of 0x1a520c, then 0..19 straight from the table, or the tens digit from 0x1a5204 plus the unit digit. The quotient bytes are truncated to 8 bits as in the original. Returns 0x1a522a. */
ef_addr32 spell_number_45dd4(int32_t value)
{
    ef_addr32 tab = EF_U32(0x001a51f4u);
    int32_t rest = value;
    uint8_t n = 1u;
    uint8_t q;
    q = (uint8_t)(rest / 1000);
    if (q != 0u) {
        EF_U16(0x001a522cu) = EF_U16(tab + (uint32_t)q * 4u + 2u);
        EF_U16(0x001a522eu) = EF_U16(EF_U32(0x001a5208u) + 2u);
        n = 3u;
        rest -= (int32_t)q * 1000;
    }
    q = (uint8_t)(rest / 100);
    if (q != 0u) {
        EF_U16(0x001a522au + (uint32_t)n * 2u) = EF_U16(tab + (uint32_t)q * 4u + 2u);
        n++;
        EF_U16(0x001a522au + (uint32_t)n * 2u) = EF_U16(EF_U32(0x001a520cu) + 2u);
        n++;
        rest -= (int32_t)q * 100;
    }
    if (rest <= 0x13) {
        EF_U16(0x001a522au + (uint32_t)n * 2u) = EF_U16(tab + (uint32_t)rest * 4u + 2u);
        n++;
    } else {
        q = (uint8_t)(rest / 10);
        EF_U16(0x001a522au + (uint32_t)n * 2u) = EF_U16(EF_U32(0x001a5204u) + (uint32_t)q * 4u + 2u);
        n++;
        rest -= (int32_t)q * 10;
        if (rest != 0) {
            EF_U16(0x001a522au + (uint32_t)n * 2u) = EF_U16(tab + (uint32_t)rest * 4u + 2u);
            n++;
        }
    }
    EF_U16(0x001a522au) = (uint16_t)(n - 1u);
    EF_U32(0x001a51f4u) = tab;
    return 0x001a522au;
}
