/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Opcode handlers of the shape renderer. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xc47e0, 66 bytes. Select the shade table for table index EDI (implicit register): take the signed word 0x14fe58[index] >> 5 clamped to 0..255, look up that entry in the byte table 0x463f60 and set the shading base dword 0x159084 to (byte << 8) + dword 0x164604; clear byte 0x159140. Returns the page address (EBX), which callers index with XLAT. */
uint32_t select_shade_table_c47e0(uint32_t index)
{
    int32_t v = (int32_t)(int16_t)EF_U16(0x0014fe58u + index * 2u) >> 5;
    uint32_t b;
    if (v < 0)
        v = 0;
    if ((uint32_t)v > 0xffu)
        v = 0xff;
    b = EF_U8(0x00463f60u + (uint32_t)v);
    g_texture_shade_page = (b << 8) + g_texture_remap_base;
    g_colour_offset = 0u;
    return g_texture_shade_page;
}

/* 0xc5409, 56 bytes. Divide the three table entries at index ESI (dword arrays 0x150e58, 0x152e58 and 0x154e58) by the signed byte DIV (AL); implicit registers, parameters in the order DIV (AL), INDEX (ESI). */
void divide_table_entries_c5409(uint32_t div, uint32_t index)
{
    int32_t d = (int8_t)div;
    uint32_t off = index * 4u;
    EF_U32(0x00150e58u + off) = (uint32_t)((int32_t)EF_U32(0x00150e58u + off) / d);
    EF_U32(0x00152e58u + off) = (uint32_t)((int32_t)EF_U32(0x00152e58u + off) / d);
    EF_U32(0x00154e58u + off) = (uint32_t)((int32_t)EF_U32(0x00154e58u + off) / d);
}

/* 0xc5441, 62 bytes. Multiply the three table entries at index ESI (arrays 0x150e58, 0x152e58, 0x154e58) by the signed byte MUL (AL, sign extended); nothing is stored when any of the products overflows 32 bits. Implicit registers, parameters in the order MUL (AL), INDEX (ESI). */
void multiply_table_entries_c5441(uint32_t mul, uint32_t index)
{
    int64_t m = (int8_t)mul;
    uint32_t off = index * 4u;
    int64_t a = (int64_t)(int32_t)EF_U32(0x00150e58u + off) * m;
    int64_t b = (int64_t)(int32_t)EF_U32(0x00152e58u + off) * m;
    int64_t c = (int64_t)(int32_t)EF_U32(0x00154e58u + off) * m;
    if (a != (int32_t)a || b != (int32_t)b || c != (int32_t)c)
        return;
    EF_U32(0x00150e58u + off) = (uint32_t)a;
    EF_U32(0x00152e58u + off) = (uint32_t)b;
    EF_U32(0x00154e58u + off) = (uint32_t)c;
}

/* 0xc54ef, 41 bytes. Fetch the scaled value for table index EDI (implicit register): clear byte 0x158ed8, take the signed word 0x14fe58[index], shift it right by (byte 0x15912e - 0x10), store the low word in 0x15912c and return the shifted value (also left in EDX). */
uint32_t fetch_scaled_value_c54ef(uint32_t index)
{
    int32_t v;
    EF_U8(0x00158ed8u) = 0u;
    v = (int16_t)EF_U16(0x0014fe58u + index * 2u);
    v >>= (uint8_t)(g_view_scale_shift - 0x10u) & 31u;
    g_shape_detail_distance = (int16_t)v;
    return (uint32_t)v;
}

/* Shared scaling step for the two renderer entries below. A failed signed
 * multiply leaves all three coordinates unchanged and suppresses drawing.
 * Negation is byte-sized: scale -128 therefore multiplies by -128. */
static uint32_t scale_renderer_coordinates(uint32_t index)
{
    int32_t scale = (int8_t)EF_U8(0x149e58u + index);
    uint32_t off = index * 4u;

    if (scale == 1 || scale == -1)
        return 1u;
    if (scale >= 0) {
        /* Zero is not special-cased: the original divides by zero too. */
        EF_S32(0x150e58u + off) /= scale;
        EF_S32(0x152e58u + off) /= scale;
        EF_S32(0x154e58u + off) /= scale;
    } else {
        int64_t multiplier = (int8_t)(uint8_t)-scale;
        int64_t a = (int64_t)EF_S32(0x150e58u + off) * multiplier;
        int64_t b = (int64_t)EF_S32(0x152e58u + off) * multiplier;
        int64_t c = (int64_t)EF_S32(0x154e58u + off) * multiplier;

        if (a != (int32_t)a || b != (int32_t)b || c != (int32_t)c)
            return 0u;
        EF_S32(0x150e58u + off) = (int32_t)a;
        EF_S32(0x152e58u + off) = (int32_t)b;
        EF_S32(0x154e58u + off) = (int32_t)c;
    }
    return 1u;
}

/* 0xc552e, 35-byte entry plus shared draw body at c5551. ESI is the
 * table index; every successful scaling path continues into drawing. */
void scale_entry_c552e(uint32_t index)
{
    if (scale_renderer_coordinates(index))
        guest_callptr_ebxesi_x(0xc5551u, 0x20u, index);
}

/* 0xc565e, 35-byte entry plus shared draw body at c5681. */
void scale_entry_c565e(uint32_t index)
{
    if (scale_renderer_coordinates(index))
        guest_callptr_ebxesi_x(0xc5681u, 0x24u, index);
}

/* 0xc5518 and 0xc5648, the entries in front of 0xc552e and 0xc565e: first
 * load the two parameter dwords at 0x15914c from the object's record. */
static void load_object_parameters(uint32_t index)
{
    ef_addr32 record = EF_U32(0x00156e58u + index * 4u);

    EF_U32(0x0015914cu) = EF_U32(record);
    EF_U32(0x00159150u) = EF_U32(record + 4u);
}

void load_parameters_scale_entry_c5518(uint32_t index)
{
    load_object_parameters(index);
    scale_entry_c552e(index);
}

void load_parameters_scale_entry_c5648(uint32_t index)
{
    load_object_parameters(index);
    scale_entry_c565e(index);
}

/* 0xc5764, the third object type's entry: the same parameter load and
 * scaling, then draw through 0xc579d. */
void load_parameters_scale_entry_c5764(uint32_t index)
{
    load_object_parameters(index);
    if (scale_renderer_coordinates(index))
        guest_callptr_ebxesi_x(0xc579du, 0x28u, index);
}

/* 0xc5e56, 12 bytes. Implicit-register fragment (ESI is an in/out pointer): fetch the signed word at ESI (advancing ESI by 2) and return the address of its handler, the dword at 0x15b270 plus that offset (the original jumps through it). */
uint32_t dispatch_word_c5e56(uint32_t *esi)
{
	int32_t op = (int16_t)EF_U16(*esi);

	*esi += 2u;
	return EF_U32(0x15b270u + (uint32_t)op);
}

/* 0xc5f08, 17 bytes. Implicit-register fragment (ESI is an in/out pointer): add the signed word at ESI to ESI, fetch the signed word there (advancing ESI by 2) and return the address of its handler, the dword at 0x15b270 plus that offset. */
uint32_t dispatch_relative_c5f08(uint32_t *esi)
{
	int32_t op;

	*esi += (uint32_t)(int32_t)(int16_t)EF_U16(*esi);
	op = (int16_t)EF_U16(*esi);
	*esi += 2u;
	return EF_U32(0x15b270u + (uint32_t)op);
}

/* 0xc6428, 21 bytes. Draft for DF=0: ESI is an in/out pointer, result in AL.
 * Load the word at ESI, add byte 0x159140 to its low byte, translate through
 * the shade table at dword 0x159084, and store the result to byte 0x15908a.
 * Original register/flag clobbers are not represented by this C interface. */
uint8_t shade_lookup_c6428(uint32_t *esi)
{
	uint8_t al = (uint8_t)EF_U16(*esi);
	*esi += 2u;
	al = (uint8_t)(al + g_colour_offset);
	al = EF_U8(g_texture_shade_page + al);
	EF_U8(0x15908au) = al;
	return al;
}

/* 0xc64d0, 20 bytes. Implicit-register fragment (ESI is an in/out pointer; result in AL): like 0xc6428 but also stores the loaded low byte to byte 0x15913c first. */
uint8_t shade_lookup_store_c64d0(uint32_t *esi)
{
	uint8_t al = (uint8_t)EF_U16(*esi);
	*esi += 2u;
	g_source_colour = al;
	al = (uint8_t)(al + g_colour_offset);
	return EF_U8(g_texture_shade_page + al);
}

/* 0xc680b, 60 bytes. Implicit-register fragment (ESI = stream pointer, advanced by 4): read an object index and a word value; the record is 0x17bf70[index]. When bit 0 of the record's word at +0x20 is clear, the record is first projected with project_if_outside_c46f8 (margin = the value) and the fragment ends if that reports zero. Then draw a disc with radius (int16 value << S) / (2 * int16 at +0xa), S being the shift count at 0xc682c that the video mode patches (0xdc34e), centre (word +0x1a, word +0x1e). */
void draw_object_disc_c680b(uint32_t *esi)
{
	uint32_t p = *esi;
	uint32_t rec = (uint32_t)EF_U16(p) + g_renderer_vertex_base;
	uint32_t val = EF_U16(p + 2u);
	int32_t den;

	*esi = p + 4u;
	if ((EF_U16(rec + 0x20u) & 1u) == 0u) {
		if (project_if_outside_c46f8(val, rec) == 0u)
			return;
		rec = EF_U32(0x00158f40u);
	}
	den = 2 * (int32_t)(int16_t)EF_U16(rec + 0xau);
	draw_disc_fdf60((uint32_t)((int32_t)((uint32_t)(int32_t)(int16_t)val << (EF_U8(0x000c682cu) & 31u)) / den),
	                EF_U16(rec + 0x1eu), EF_U16(rec + 0x1au));
}
