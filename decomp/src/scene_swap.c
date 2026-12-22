/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The shape loader's byte-swap pass (0xc4e3b, 0xc4e7c..0xc5367).
 *
 * Shapes are stored big-endian. renderer_normalize_scene_c4db4 walks the
 * scene's record words and hands each record to 0xc4e3b, which swaps the
 * record's kind and offset words and dispatches on the kind. Kind 0 is a
 * command stream: a header word, then opcodes, each followed by operands
 * that its handler swaps in place. The original threads the handlers
 * (EDI swaps a word, ESI converts a vertex index, EDX loops back); here
 * each handler is a case on the address the opcode table at 0x15af98
 * holds for it. The Watcom build keeps the original tail jump in
 * renderer_endian_helpers.c. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#ifdef EF_DECOMP_NATIVE

#define OPCODE_TABLE    0x0015af98u /* handler address per opcode */
#define INDEX_HOOK      0x0015af8cu /* 0xc53b4 (biased) or 0xc53cf (absolute) */
#define INDEX_BASE      0x0015af90u /* stream header word, the biased base */
#define BAD_OPCODE      0x00158e7du /* "Need newer 3d system" */
#define COLOUR_TABLE    0x00158edcu /* 16 entries of 11 bytes, word at +9 */
#define MATRIX_FCD20    0x001590e4u
#define MATRIX_E7A7C    0x001590c0u

static uint16_t swap_word(ef_addr32 *cursor)
{
	uint16_t value = EF_U16(*cursor);

	value = (uint16_t)((value >> 8) | (value << 8));
	EF_U16(*cursor) = value;
	*cursor += 2u;
	return value;
}

static void swap_dword(ef_addr32 *cursor)
{
	uint32_t value = EF_U32(*cursor);

	EF_U32(*cursor) = (value >> 24) | ((value >> 8) & 0xff00u) |
	                  ((value << 8) & 0xff0000u) | (value << 24);
	*cursor += 4u;
}

/* 0xc5372: a colour word of 0xc0 becomes 0xbf. */
static void swap_colour_word(ef_addr32 *cursor)
{
	if (swap_word(cursor) == 0xc0u)
		EF_U16(*cursor - 2u) = 0xbfu;
}

static void convert_index(ef_addr32 *cursor)
{
	ef_addr32 hook = EF_U32(INDEX_HOOK);

	if (hook == 0x000c53b4u)
		(void)renderer_index_biased_c53b4(*cursor);
	else if (hook == 0x000c53cfu)
		(void)renderer_index_absolute_c53cf(*cursor);
	else
		guest_callptr0_x(hook);
	*cursor += 2u;
}

/* A word count, then COUNT index operands. */
static void counted_indices(ef_addr32 *cursor)
{
	uint32_t count = swap_word(cursor);

	do
		convert_index(cursor);
	while (--count != 0u);
}

/* 0xc5106 and 0xc5261: three angle words become a pointer to a copy of
 * the rotation matrix built from them; the operand area is 0x12 bytes. */
static void rotation(ef_addr32 *cursor, int precise)
{
	ef_addr32 angles, record;
	ef_addr32 matrix = precise ? MATRIX_E7A7C : MATRIX_FCD20;
	uint32_t i;

	swap_word(cursor);
	swap_word(cursor);
	swap_word(cursor);
	angles = *cursor - 6u;
	if (precise)
		build_rotation_matrix_e7a7c(EF_U16(angles), EF_U16(angles + 2u),
		                            EF_U16(angles + 4u));
	else
		build_rotation_matrix_fcd20(EF_U16(angles), EF_U16(angles + 2u),
		                            EF_U16(angles + 4u));
	record = next_pool_record_e3c20();
	EF_U32(angles) = record;
	for (i = 0; i < 9u; i++)
		EF_U32(record + 4u * i) = EF_U32(matrix + 4u * i);
	*cursor = angles + 0x12u;
}

/* Index of VALUE in the colour table, 0 when it is missing. */
static uint16_t colour_slot(uint16_t value)
{
	uint16_t i;

	for (i = 0; i < 16u; i++)
		if (EF_U16(COLOUR_TABLE + 9u + 11u * i) == value)
			return i;
	return 0;
}

/* Swap one opcode's operands. Returns 0 at the end of the stream. */
static int swap_operands(ef_addr32 handler, ef_addr32 *p, ef_addr32 scene)
{
	uint32_t count;
	uint16_t a, b;

	switch (handler) {
	case 0x000c4ec2u: /* opcode -1, before the table: end of stream */
		return 0;
	case 0x000c4ec3u: case 0x000c519du: case 0x000c51adu:
	case 0x000c51afu: case 0x000c5308u: case 0x000c5361u:
		break;
	case 0x000c4ec5u: case 0x000c4ec9u: case 0x000c5079u: case 0x000c50c2u:
	case 0x000c50c6u: case 0x000c50cau: case 0x000c5102u: case 0x000c51a5u:
	case 0x000c51a9u: case 0x000c51e8u: case 0x000c51ecu: case 0x000c51f0u:
	case 0x000c525du: case 0x000c52f8u: case 0x000c52fcu: case 0x000c530au:
		swap_word(p);
		break;
	case 0x000c4f4du: case 0x000c4f53u: case 0x000c50fdu: case 0x000c51f4u:
	case 0x000c51fau: case 0x000c5200u: case 0x000c52e9u: case 0x000c52efu:
	case 0x000c5363u:
		swap_word(p);
		swap_word(p);
		break;
	case 0x000c5187u: case 0x000c5195u: case 0x000c51e0u: case 0x000c5359u:
		swap_word(p);
		swap_word(p);
		swap_word(p);
		break;
	case 0x000c5300u:
		swap_word(p);
		swap_word(p);
		swap_word(p);
		swap_word(p);
		break;
	case 0x000c5183u: case 0x000c51d2u:
		convert_index(p);
		break;
	case 0x000c5093u: case 0x000c523au:
		convert_index(p);
		convert_index(p);
		convert_index(p);
		break;
	case 0x000c509au: case 0x000c5242u:
		convert_index(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		break;
	case 0x000c50aeu: case 0x000c50b9u: case 0x000c51d0u: case 0x000c5210u:
	case 0x000c5216u: case 0x000c521cu:
		swap_word(p);
		convert_index(p);
		break;
	case 0x000c50acu: case 0x000c50b7u: case 0x000c5222u: case 0x000c522au:
	case 0x000c5232u:
		swap_word(p);
		swap_word(p);
		convert_index(p);
		break;
	case 0x000c5206u:
		swap_word(p);
		swap_word(p);
		swap_word(p);
		convert_index(p);
		break;
	case 0x000c4edfu:
		swap_word(p);
		convert_index(p);
		convert_index(p);
		break;
	case 0x000c4eeau: case 0x000c51b1u:
		swap_word(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		break;
	case 0x000c4ef7u: case 0x000c50d5u:
		swap_word(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		break;
	case 0x000c4f55u: case 0x000c50e4u:
		swap_word(p);
		swap_word(p);
		convert_index(p);
		convert_index(p);
		break;
	case 0x000c4f65u: case 0x000c51beu:
		swap_word(p);
		swap_word(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		break;
	case 0x000c4f77u: case 0x000c50ceu:
		swap_word(p);
		swap_word(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		break;
	case 0x000c5047u: case 0x000c518fu: case 0x000c519fu: case 0x000c5257u:
		convert_index(p);
		swap_word(p);
		break;
	case 0x000c51d6u:
		convert_index(p);
		swap_word(p);
		swap_word(p);
		swap_word(p);
		break;
	case 0x000c4ecdu:
		convert_index(p);
		convert_index(p);
		swap_word(p);
		break;
	case 0x000c4ed5u:
		convert_index(p);
		convert_index(p);
		convert_index(p);
		swap_word(p);
		break;
	case 0x000c50f1u:
		convert_index(p);
		convert_index(p);
		convert_index(p);
		swap_word(p);
		swap_word(p);
		break;
	case 0x000c4f30u:
		swap_word(p);
		convert_index(p);
		swap_word(p);
		break;
	case 0x000c4fbfu:
		swap_word(p);
		swap_word(p);
		convert_index(p);
		swap_word(p);
		break;
	case 0x000c4f3bu:
		swap_word(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		swap_dword(p);
		break;
	case 0x000c4fcfu:
		swap_word(p);
		swap_word(p);
		convert_index(p);
		convert_index(p);
		convert_index(p);
		swap_dword(p);
		break;
	case 0x000c506eu: case 0x000c50a1u: case 0x000c524cu:
		counted_indices(p);
		break;
	case 0x000c5009u:
		swap_word(p);
		swap_word(p);
		swap_word(p);
		counted_indices(p);
		break;
	case 0x000c501du:
		swap_word(p);
		swap_word(p);
		swap_word(p);
		swap_word(p);
		counted_indices(p);
		break;
	case 0x000c4f06u: /* the two words trade places, the second counts */
		a = swap_word(p);
		b = swap_word(p);
		EF_U16(*p - 4u) = b;
		EF_U16(*p - 2u) = a;
		count = b;
		do
			convert_index(p);
		while (--count != 0u);
		break;
	case 0x000c4f8bu: /* the first and third words trade places */
		a = swap_word(p);
		swap_word(p);
		b = swap_word(p);
		EF_U16(*p - 6u) = b;
		EF_U16(*p - 2u) = a;
		count = b;
		do
			convert_index(p);
		while (--count != 0u);
		break;
	case 0x000c4f1eu:
		count = swap_word(p);
		do {
			swap_word(p);
			convert_index(p);
			swap_word(p);
		} while (--count != 0u);
		break;
	case 0x000c4fa8u:
		count = swap_word(p);
		do {
			swap_word(p);
			swap_word(p);
			convert_index(p);
			swap_word(p);
		} while (--count != 0u);
		break;
	case 0x000c5036u: /* one index, then COUNT word triples */
		count = swap_word(p);
		convert_index(p);
		do {
			swap_word(p);
			swap_word(p);
			swap_word(p);
		} while (--count != 0u);
		break;
	case 0x000c530eu:
	case 0x000c5311u:
		if (handler == 0x000c530eu)
			*p += 2u;
		count = swap_word(p);
		convert_index(p);
		do {
			swap_word(p);
			swap_word(p);
			swap_word(p);
			*p += 2u;
		} while (--count != 0u);
		break;
	case 0x000c5087u:
		count = swap_word(p);
		do
			*p += 2u;
		while (--count != 0u);
		break;
	case 0x000c507du: case 0x000c5082u:
		*p += 4u;
		break;
	case 0x000c4fe6u: /* the scene's word +0x34 and a 0x1234 marker */
		swap_word(p);
		EF_U16(*p + 2u) = 0x1234u;
		EF_U16(*p) = EF_U16(scene + 0x34u);
		*p += 4u;
		convert_index(p);
		swap_dword(p);
		swap_dword(p);
		break;
	case 0x000c504du:
	case 0x000c5051u:
		if (handler == 0x000c504du) {
			swap_word(p);
		} else {
			EF_U16(*p) = EF_U16(scene + 0x34u);
			*p += 2u;
		}
		count = swap_word(p);
		do {
			swap_word(p);
			swap_colour_word(p);
		} while (--count != 0u);
		break;
	case 0x000c5325u: /* a colour becomes its slot in the colour table */
		a = colour_slot(swap_word(p));
		EF_U16(*p - 2u) = a;
		counted_indices(p);
		break;
	case 0x000c5106u:
		rotation(p, 0);
		convert_index(p);
		swap_word(p);
		break;
	case 0x000c52d9u:
		rotation(p, 1);
		break;
	case 0x000c52e0u:
		rotation(p, 1);
		swap_word(p);
		break;
	case 0x000c4eb4u:
		guest_callptr1_x(g_gui_error_hook, BAD_OPCODE);
		return 0;
	default:
		guest_callptr0_x(handler);
		return 0;
	}
	return 1;
}

/* 0xc4e7c: the header word becomes the biased index base, then each
 * opcode word is swapped, stored times four and its operands swapped. */
static void swap_command_stream(ef_addr32 p, ef_addr32 scene)
{
	EF_U16(INDEX_BASE) = swap_word(&p);
	for (;;) {
		int32_t slot = (int16_t)swap_word(&p) * 4;

		EF_U16(p - 2u) = (uint16_t)slot;
		if (!swap_operands(EF_U32(OPCODE_TABLE + (uint32_t)slot), &p, scene))
			return;
	}
}

/* 0xc4e3b. RECORD's kind word (+0x10, stored times four) and offset word
 * (+0x20) are swapped; the data starts at the offset word plus the
 * offset. SCENE is renderer_normalize_scene_c4db4's argument, which the
 * original handlers read from its frame. */
void normalize_scene_record_c4e3b(ef_addr32 record, ef_addr32 scene)
{
	ef_addr32 kind_word = record + 0x10u;
	ef_addr32 offset_word = record + 0x20u;
	uint16_t kind = swap_word(&kind_word);
	ef_addr32 data;

	EF_U16(record + 0x10u) = (uint16_t)(kind << 2);
	data = record + 0x20u + swap_word(&offset_word);
	switch ((uint16_t)(kind << 2)) {
	case 0u:
		swap_command_stream(data, scene);
		break;
	case 8u:
	case 12u:
		swap_word(&data);
		break;
	default: /* kind 1 is a breakpoint (int3) in the original */
		guest_callptr0_x(0x000c4e72u);
		break;
	}
}

#endif
