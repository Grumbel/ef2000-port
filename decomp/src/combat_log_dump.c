/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Text dump of the combat log and its tallies. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9a348, 400 bytes. Clear the 0x40d00x state block: words 0x40d008, 0x40d00a and 0x40d00c, 24 bytes at 0x40d00e, nineteen 6-byte records between 0x40cf90 and 0x40d002, then words 0x40d02c, 0x40d026, 0x40d02a and 0x40d02e. */
void clear_event_totals(void)
{
	static const uint32_t rec[19] = {
		0x0040cfb4u, 0x0040cfbau, 0x0040cfc0u, 0x0040cfc6u, 0x0040cfccu, 0x0040cfd2u, 0x0040cf90u, 0x0040cf96u, 0x0040cf9cu, 0x0040cfa2u, 0x0040cfa8u, 0x0040cfaeu, 0x0040cfdeu, 0x0040cfe4u, 0x0040cfeau, 0x0040cff0u, 0x0040cff6u, 0x0040cffcu, 0x0040d002u
	};
	int i;

	g_event_totals[0] = 0u;
	g_event_totals[1] = 0u;
	g_event_totals[2] = 0u;
	fill_bytes_b3fb0(0x0040d00eu, 0u, 24u);
	for (i = 0; i < 19; i++)
		fill_bytes_b3fb0(rec[i], 0u, 6u);
	EF_U16(0x0040d02cu) = 0u;
	EF_U16(0x0040d026u) = 0u;
	g_tally_history_count = 0u;
	EF_U16(0x0040d02eu) = 0u;
}

/* 0x9a544, 221 bytes. Open the next numbered log file: build the name from the template at 0x98bd0, the running number (word 0x12dda8, post-incremented) and the suffix template at 0x98be4 (appended to the same buffer), open it with the mode string at 0x18b0f0 (error through 0x132a74 when that fails) and write three header lines (formats 0x131754, 0x13177f, 0x131792 with [0x13799e] + 1) and the date line 0x18b114 (words at 0x1379a0, 0x1379a2, 0x1379a4). Returns the file handle. */
uint32_t open_numbered_log_9a544(void)
{
    uint8_t frame[0x24];
    uint32_t f = (uint32_t)(uintptr_t)frame;
    int16_t n = (int16_t)EF_U16(0x0012dda8u);
    uint32_t h;
    uint32_t i;
    for (i = 0u; i < 20u; i++)
        frame[i] = EF_U8(0x00098bd0u + i);
    for (i = 0u; i < 5u; i++)
        frame[0x14u + i] = EF_U8(0x00098be4u + i);
    EF_U16(0x0012dda8u) = (uint16_t)(n + 1);
    signed_to_digits_cbd0f(n, f + 0x1cu, 10u);
    strcat_9ca57(f, f + 0x1cu);
    strcat_9ca57(f, f + 0x14u);
    h = guest_fn_bc36a_w(f, 0x0018b0f0u);
    if (h == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018b0f4u);
    stream_printf_bc400(h, 0x00131754u);
    stream_printf_bc400(h, 0x0013177fu);
    stream_printf_bc400(h, 0x00131792u, g_campaign_day + 1);
    stream_printf_bc400(h, 0x0018b114u, g_campaign_hour, g_campaign_minute, g_campaign_second);
    return h;
}

/* 0x9ab6c, 280 bytes. Dump the page header table at 0x40d006..0x40d024 as text lines to the stream STREAM through 0xbc400 (formats 0x13179b..0x131846 and the closing line 0x18b128); the values are the signed words of the table. */
void dump_page_header_9ab6c(uint32_t stream)
{
    stream_printf_bc400(stream, 0x0013179bu);
    stream_printf_bc400(stream, 0x001317b8u, (int32_t)(int16_t)g_event_totals[0]);
    stream_printf_bc400(stream, 0x001317cau, (int32_t)(int16_t)g_event_totals[1]);
    stream_printf_bc400(stream, 0x001317e0u, (int32_t)(int16_t)g_event_totals[2]);
    stream_printf_bc400(stream, 0x0013180cu);
    stream_printf_bc400(stream, 0x001317f9u, (int32_t)(int16_t)EF_U16(0x0040d00eu), (int32_t)(int16_t)EF_U16(0x0040d016u), (int32_t)(int16_t)EF_U16(0x0040d01eu));
    stream_printf_bc400(stream, 0x00131823u, (int32_t)(int16_t)EF_U16(0x0040d010u), (int32_t)(int16_t)EF_U16(0x0040d018u), (int32_t)(int16_t)EF_U16(0x0040d020u));
    stream_printf_bc400(stream, 0x00131835u, (int32_t)(int16_t)EF_U16(0x0040d012u), (int32_t)(int16_t)EF_U16(0x0040d01au), (int32_t)(int16_t)EF_U16(0x0040d022u));
    stream_printf_bc400(stream, 0x00131846u, (int32_t)(int16_t)EF_U16(0x0040d014u), (int32_t)(int16_t)EF_U16(0x0040d01cu), (int32_t)(int16_t)EF_U16(0x0040d024u));
    stream_printf_bc400(stream, 0x0018b128u);
}

/* 0x9ac84, 448 bytes. Debug dump (fprintf-style, 0xbc400) of the state block A: the high words of the dwords at 0x40cfb2..0x40cfd4 are printed to the stream in AX, one format string per field with a separator string (0x18b12c) after each group. */
void dump_state_block_a_9ac84(ef_addr32 stream)
{
	stream_printf_bc400(stream, 0x0013185cu);
	stream_printf_bc400(stream, 0x00131871u);
	stream_printf_bc400(stream, 0x00131894u, (uint32_t)EF_S16(0x0040cfb4u));
	stream_printf_bc400(stream, 0x001318abu, (uint32_t)EF_S16(0x0040cfb6u));
	stream_printf_bc400(stream, 0x001318c5u, (uint32_t)EF_S16(0x0040cfb8u));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x001318deu, (uint32_t)EF_S16(0x0040cfbau));
	stream_printf_bc400(stream, 0x001318f0u, (uint32_t)EF_S16(0x0040cfbcu));
	stream_printf_bc400(stream, 0x00131905u, (uint32_t)EF_S16(0x0040cfbeu));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131919u, (uint32_t)EF_S16(0x0040cfc0u));
	stream_printf_bc400(stream, 0x00131930u, (uint32_t)EF_S16(0x0040cfc2u));
	stream_printf_bc400(stream, 0x0013194au, (uint32_t)EF_S16(0x0040cfc4u));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131963u, (uint32_t)EF_S16(0x0040cfccu));
	stream_printf_bc400(stream, 0x0013197cu, (uint32_t)EF_S16(0x0040cfceu));
	stream_printf_bc400(stream, 0x00131998u, (uint32_t)EF_S16(0x0040cfd0u));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x001319b3u, (uint32_t)EF_S16(0x0040cfd2u));
	stream_printf_bc400(stream, 0x001319c4u, (uint32_t)EF_S16(0x0040cfd4u));
	stream_printf_bc400(stream, 0x001319d8u, (uint32_t)EF_S16(0x0040cfd6u));
	stream_printf_bc400(stream, 0x0018b128u);
}

/* 0x9ae44, 517 bytes. Debug dump (fprintf-style, 0xbc400) of the state block B: the high words of the dwords at 0x40cf8e..0x40cfb0 are printed to the stream in AX, one format string per field with a separator string (0x18b12c) after each group. */
void dump_state_block_b_9ae44(ef_addr32 stream)
{
	stream_printf_bc400(stream, 0x001319ebu);
	stream_printf_bc400(stream, 0x001319fdu, (uint32_t)EF_S16(0x0040cf90u));
	stream_printf_bc400(stream, 0x00131a14u, (uint32_t)EF_S16(0x0040cf92u));
	stream_printf_bc400(stream, 0x00131a2du, (uint32_t)EF_S16(0x0040cf94u));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131a46u, (uint32_t)EF_S16(0x0040cf96u));
	stream_printf_bc400(stream, 0x00131a5du, (uint32_t)EF_S16(0x0040cf98u));
	stream_printf_bc400(stream, 0x00131a77u, (uint32_t)EF_S16(0x0040cf9au));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131a90u, (uint32_t)EF_S16(0x0040cf9cu));
	stream_printf_bc400(stream, 0x00131aa3u, (uint32_t)EF_S16(0x0040cf9eu));
	stream_printf_bc400(stream, 0x00131ab9u, (uint32_t)EF_S16(0x0040cfa0u));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131aceu, (uint32_t)EF_S16(0x0040cfa2u));
	stream_printf_bc400(stream, 0x00131aedu, (uint32_t)EF_S16(0x0040cfa4u));
	stream_printf_bc400(stream, 0x00131b0fu, (uint32_t)EF_S16(0x0040cfa6u));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131b30u, (uint32_t)EF_S16(0x0040cfa8u));
	stream_printf_bc400(stream, 0x00131b4au, (uint32_t)EF_S16(0x0040cfaau));
	stream_printf_bc400(stream, 0x00131b66u, (uint32_t)EF_S16(0x0040cfacu));
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131b82u, (uint32_t)EF_S16(0x0040cfaeu));
	stream_printf_bc400(stream, 0x00131b9eu, (uint32_t)EF_S16(0x0040cfb0u));
	stream_printf_bc400(stream, 0x00131bbdu, (uint32_t)EF_S16(0x0040cfb2u));
	stream_printf_bc400(stream, 0x0018b128u);
}

/* 0x9b04c, 600 bytes. Debug dump (fprintf-style, 0xbc400) of the state block C: the high words of the dwords at 0x40cfdc..0x40d004 are printed to the stream in AX, one format string per field with a separator string (0x18b12c) after each group. */
void dump_state_block_c_9b04c(ef_addr32 stream)
{
	stream_printf_bc400(stream, 0x00131bdbu);
	stream_printf_bc400(stream, 0x00131bf6u, (uint32_t)(int16_t)g_event_counter_row_0[0]);
	stream_printf_bc400(stream, 0x00131c11u, (uint32_t)(int16_t)g_event_counter_row_0[1]);
	stream_printf_bc400(stream, 0x00131c2fu, (uint32_t)(int16_t)g_event_counter_row_0[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131c4cu, (uint32_t)(int16_t)g_event_counter_row_1[0]);
	stream_printf_bc400(stream, 0x00131c67u, (uint32_t)(int16_t)g_event_counter_row_1[1]);
	stream_printf_bc400(stream, 0x00131c85u, (uint32_t)(int16_t)g_event_counter_row_1[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131ca2u, (uint32_t)(int16_t)g_event_counter_row_2[0]);
	stream_printf_bc400(stream, 0x00131cbcu, (uint32_t)(int16_t)g_event_counter_row_2[1]);
	stream_printf_bc400(stream, 0x00131cd9u, (uint32_t)(int16_t)g_event_counter_row_2[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131cf5u, (uint32_t)(int16_t)g_event_counter_row_3[0]);
	stream_printf_bc400(stream, 0x00131d0eu, (uint32_t)(int16_t)g_event_counter_row_3[1]);
	stream_printf_bc400(stream, 0x00131d2au, (uint32_t)(int16_t)g_event_counter_row_3[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131d45u, (uint32_t)(int16_t)g_event_counter_row_4[0]);
	stream_printf_bc400(stream, 0x00131d5bu, (uint32_t)(int16_t)g_event_counter_row_4[1]);
	stream_printf_bc400(stream, 0x00131d72u, (uint32_t)(int16_t)g_event_counter_row_4[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131d88u, (uint32_t)(int16_t)g_event_counter_row_5[0]);
	stream_printf_bc400(stream, 0x00131d99u, (uint32_t)(int16_t)g_event_counter_row_5[1]);
	stream_printf_bc400(stream, 0x00131dadu, (uint32_t)(int16_t)g_event_counter_row_5[2]);
	stream_printf_bc400(stream, 0x0018b12cu);
	stream_printf_bc400(stream, 0x00131dc0u, (uint32_t)(int16_t)g_event_counter_row_6[0]);
	stream_printf_bc400(stream, 0x00131dd1u, (uint32_t)(int16_t)g_event_counter_row_6[1]);
	stream_printf_bc400(stream, 0x00131de5u, (uint32_t)(int16_t)g_event_counter_row_6[2]);
	stream_printf_bc400(stream, 0x0018b128u);
}

/* 0x9b668, 278 bytes. Rebuild the per-side tallies: clear the two 0x18-byte tables at 0x40ce70 and 0x40cf78, then for every node of the list at 0x137970 whose type byte +0xd is 0, 2, 3 or 4 test its entry byte +0xe against the list 0x137980 (positive 0xcc22c, else negative 0xcc1ac, else zero 0xcc1ec) and increment the matching word (+0, +4 or +2) of the 6-byte row selected by the node's side byte +0xb in both tables. */
void count_side_tallies_9b668(void)
{
    ef_addr32 node;
    uint32_t row;
    uint32_t off;
    uint32_t t;
    uint32_t idx;
    fill_bytes_b3fb0(0x0040ce70u, 0u, 0x18u);
    fill_bytes_b3fb0(0x0040cf78u, 0u, 0x18u);
    for (node = g_campaign_mobiles.head; node != 0u; node = EF_MOBILE(node)->next) {
        t = EF_MOBILE(node)->status;
        if (!(t == 0u || t == 2u || t == 3u || t == 4u))
            continue;
        idx = EF_MOBILE(node)->side;
        if ((uint16_t)side_is_friendly(0u, idx, ef_guest_address(&g_campaign_sides)) != 0u)
            off = 0u;
        else if ((uint16_t)side_is_hostile(0u, idx, ef_guest_address(&g_campaign_sides)) != 0u)
            off = 4u;
        else if ((uint16_t)side_is_neutral(0u, idx, ef_guest_address(&g_campaign_sides)) != 0u)
            off = 2u;
        else
            continue;
        row = (uint32_t)EF_MOBILE(node)->kind * 6u + off;
        EF_U16(0x0040ce70u + row) = (uint16_t)(EF_U16(0x0040ce70u + row) + 1u);
        EF_U16(0x0040cf78u + row) = (uint16_t)(EF_U16(0x0040cf78u + row) + 1u);
    }
}

/* 0x9b780, 287 bytes. Remove the contribution of each active entry to the side tallies: for every 0x36-byte entry of the table at [0x1379bc] (count dword 0x1379b0) whose dword +0xa has high half 1, find the first node of the list 0x137970 whose word +0x13 equals the entry's word +0x1a and decrement the word (+0 positive, +4 negative or +2 zero, tested with 0xcc22c, 0xcc1ac, 0xcc1ec against 0x137980) of the 6-byte row at 0x40ce70 chosen by the high half of the entry's dword +0xe. */
void uncount_side_tallies_9b780(void)
{
    int16_t k;
    for (k = 0; (int32_t)k < (int32_t)g_combat_result_count; k++) {
        ef_addr32 rec = g_combat_results + (uint32_t)((int32_t)k * 0x36);
        ef_addr32 node;
        uint16_t found = 0u;
        uint32_t row;
        if (((int32_t)EF_U32(rec + 0xau) >> 16) != 1)
            continue;
        for (node = g_campaign_mobiles.head; node != 0u && found == 0u; node = EF_MOBILE(node)->next) {
            if (EF_MOBILE(node)->number != EF_U16(rec + 0x1au))
                continue;
            found = 1u;
            row = (uint32_t)(((int32_t)EF_U32(g_combat_results + (uint32_t)((int32_t)k * 0x36) + 0xeu) >> 16) * 6);
            if ((uint16_t)side_is_friendly(0u, EF_MOBILE(node)->side, ef_guest_address(&g_campaign_sides)) != 0u)
                EF_U16(0x0040ce70u + row) = (uint16_t)(EF_U16(0x0040ce70u + row) - 1u);
            else if ((uint16_t)side_is_hostile(0u, EF_MOBILE(node)->side, ef_guest_address(&g_campaign_sides)) != 0u)
                EF_U16(0x0040ce74u + row) = (uint16_t)(EF_U16(0x0040ce74u + row) - 1u);
            else if ((uint16_t)side_is_neutral(0u, EF_MOBILE(node)->side, ef_guest_address(&g_campaign_sides)) != 0u)
                EF_U16(0x0040ce72u + row) = (uint16_t)(EF_U16(0x0040ce72u + row) - 1u);
        }
    }
}

/* 0x9a4d8, 108 bytes. Clear the four tally histories, their counts and the
 * event totals (0x9a348). */
void clear_dead_object_tallies(void)
{
    guest_fn_b3fb0(0x0040cdf8u, 0, 0x78);
    guest_fn_b3fb0(0x0040cf00u, 0, 0x78);
    guest_fn_b3fb0(0x0040cd80u, 0, 0x78);
    guest_fn_b3fb0(0x0040ce88u, 0, 0x78);
    EF_U16(0x0040d02cu) = 0;
    EF_U16(0x0040d026u) = 0;
    g_tally_history_count = 0;
    EF_U16(0x0040d02eu) = 0;
    guest_fn_9a348();
}
