/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Files, samples and sequences of the AIL sound library. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x105070, 183 bytes. Load a whole file into a caller buffer (or a newly allocated one); returns the buffer or 0 with the error code at 0x17d2d8 set. */
uint32_t load_file_105070(ef_addr32 name, ef_addr32 buffer)
{
	uint32_t size, buf, handle;
	g_ail_file_error = 0;
	size = file_size_by_name_105024(name);
	if (size == 0xffffffffu) {
		g_ail_file_error = 3;
		return 0;
	}
	buf = buffer != 0 ? buffer : tail_jump_c3f70(size);
	if (buf == 0) {
		g_ail_file_error = 2;
		return 0;
	}
	handle = (uint32_t)open_file_fa485(name, 0x200u);
	if (handle == 0xffffffffu) {
		tail_jump_c3f80(buf);
		g_ail_file_error = 3;
		return 0;
	}
	if (dos_read_115871(handle, buf, size) != size) {
		tail_jump_c3f80(buf);
		g_ail_file_error = 5;
		return 0;
	}
	tail_jump_115984(handle);
	return buf;
}

/* 0x105c94, 266 bytes. Fill negative fields of a 24-byte block from defaults, store it, send message 0x304 and return its result. */
uint32_t apply_defaults_105c94(ef_addr32 pobj, ef_addr32 src)
{
	uint16_t w[4];
	uint32_t d[4];
	uint32_t blk[3];
	uint8_t buf[24];
	ef_addr32 a;
	ef_addr32 base;
	uint32_t v;
	uint32_t i;
	uint32_t obj;

	memcpy(buf, ef_guest_memory_ptr(src), 24);
	memcpy(w, buf, 8);
	memcpy(d, buf + 8, 16);
	a = EF_U32(EF_U32(pobj) + 0x10u);
	if (EF_U16(a + 0x10u) != 0) {
		v = EF_U32(a + 0xcu);
		base = (v & 0xffffu) + ((v >> 16) << 4) + g_runtime_segment_base;
		for (i = 0; i < 4; i++) {
			if ((int16_t)w[i] < 0) {
				w[i] = EF_U16(base + 2u * i);
			}
		}
		for (i = 0; i < 4; i++) {
			if ((int32_t)d[i] < 0) {
				d[i] = EF_U32(base + 8u + 4u * i);
			}
		}
	}
	memcpy(buf, w, 8);
	memcpy(buf + 8, d, 16);
	memcpy(ef_guest_memory_ptr(EF_U32(EF_U32(pobj) + 0x10u) + 0x16u), buf, 24);
	memset(blk, 0, sizeof(blk));
	obj = EF_U32(pobj);
	blk[1] = ((EF_U32(0x004dd7f0u) == 0 ? 1u : 3u) << 16) | (blk[1] & 0xffffu);
	return guest_fn_101f88(obj, 0x304u, ef_guest_address(blk), 0);
}

/* 0x106514, 117 bytes. Twin of 0x113af0 using lookup 0x102508: returns 1 if the first lookup fails (error text from 0x194a24 copied to 0x4dd6b0), 2 if the second yields 0, else 0; the second result is stored through a0. */
uint32_t AIL_API_install_DIG_INI(ef_addr32 a0)
{
    uint8_t b[0x118];
    uint32_t r;
    if (AIL_read_INI((uint32_t)(uintptr_t)&b[4], 0x00194a1cu) == 0) {
        memcpy(ef_guest_memory_ptr((ef_addr32)0x004dd6b0u), ef_guest_memory_ptr((ef_addr32)0x00194a24u), 29);
        return 1;
    }
    r = AIL_install_DIG_driver_file((uint32_t)(uintptr_t)&b[0x80], (uint32_t)(uintptr_t)&b[0x100]);
    EF_U32(a0) = r;
    return r == 0 ? 2u : 0u;
}

/* 0x106644, 196 bytes. Reset the stream control block P (cdecl): fixed defaults in the fields up to +0x40 (the clock word 0x4dd7e0 goes into +0x40, 0x2b11 into +0x3c), +0x44 is 0 when the owner's (+0) mode word at +0x18 is 0 or 1 and 0x40 otherwise, the buffer counters at +0x848/+0x84c/+0x850 are cleared, and the block is passed to 0x10535c. */
void AIL_API_init_sample(uint32_t p)
{
    uint32_t mode;
    if (p == 0u)
        return;
    EF_U32(p + 0x04u) = 2u;
    EF_U32(p + 0x08u) = 0u;
    EF_U32(p + 0x10u) = 0u;
    EF_U32(p + 0x18u) = 0u;
    EF_U32(p + 0x20u) = 0u;
    EF_U32(p + 0x0cu) = 0u;
    EF_U32(p + 0x14u) = 0u;
    EF_U32(p + 0x1cu) = 0u;
    EF_U32(p + 0x24u) = 1u;
    EF_U32(p + 0x28u) = 0u;
    EF_U32(p + 0x2cu) = 0xfffffffeu;
    EF_U32(p + 0x30u) = 1u;
    EF_U32(p + 0x34u) = 0u;
    EF_U32(p + 0x38u) = 0u;
    EF_U32(p + 0x40u) = EF_U32(0x004dd7e0u);
    EF_U32(p + 0x3cu) = 0x2b11u;
    mode = EF_U32(EF_U32(p) + 0x18u);
    EF_U32(p + 0x44u) = (mode == 0u || mode == 1u) ? 0u : 0x40u;
    EF_U32(p + 0x848u) = 0u;
    EF_U32(p + 0x84cu) = 0u;
    EF_U32(p + 0x850u) = 0u;
    update_dig_sample_gain_10535c(p);
}

/* 0x112808, 132 bytes. cdecl (OBJ): flush the 32 pending slot dwords at OBJ + 0x558 (one per 4 bytes of OBJ): every slot not equal to -1 is posted (0x1123a4 with OBJ, slot | 0x80, the matching dword at +0x5d8, 0, 0) and reset to -1; afterwards dword +0x554 is cleared, 0x111df0 is told about the object's first dword and, when something was posted and 0x102020 returns 0, trace code 3 is emitted. */
void flush_pending_slots_112808(uint32_t obj)
{
    uint32_t s, posted = 0u;
    for (s = obj; s != obj + 0x80u; s += 4u) {
        uint32_t v = EF_U32(s + 0x558u);
        if (v == 0xffffffffu)
            continue;
        guest_callptr5_x(0x001123a4u, obj, v | 0x80u, EF_U32(s + 0x5d8u), 0u, 0u);
        posted++;
        EF_U32(s + 0x558u) = 0xffffffffu;
    }
    EF_U32(obj + 0x554u) = 0u;
    send_pending_count_message_111df0(EF_U32(obj));
    if (posted != 0u && AIL_interrupt_divisor(0u) == 0u)
        AIL_delay(3u);
}

/* 0x1132b8, 221 bytes. cdecl (OBJ, REC): copy the 24-byte record REC, fill every part of it that is below 1 (four signed words, then four signed dwords) from the default table addressed by dword +0xc of the object's descriptor (real-mode seg:off plus 0x120cc6), provided word +0x10 of that descriptor is non-zero, store the result at descriptor +0x16 and send message 0x304 to the object; returns the message result. */
uint32_t apply_default_record_1132b8(uint32_t obj, uint32_t rec)
{
    uint16_t w[4];
    uint32_t d[4];
    uint32_t desc, p, def, i;
    for (i = 0; i < 4u; i++)
        w[i] = EF_U16(rec + i * 2u);
    for (i = 0; i < 4u; i++)
        d[i] = EF_U32(rec + 8u + i * 4u);
    desc = EF_U32(EF_U32(obj) + 0x10u);
    if (EF_U16(desc + 0x10u) != 0u) {
        p = EF_U32(desc + 0xcu);
        def = g_runtime_segment_base + (p & 0xffffu) + ((p >> 16) << 4);
        for (i = 0; i < 4u; i++)
            if ((int16_t)w[i] < 1)
                w[i] = EF_U16(def + i * 2u);
        for (i = 0; i < 4u; i++)
            if ((int32_t)d[i] < 1)
                d[i] = EF_U32(def + 8u + i * 4u);
    }
    desc = EF_U32(EF_U32(obj) + 0x10u);
    for (i = 0; i < 4u; i++)
        EF_U16(desc + 0x16u + i * 2u) = w[i];
    for (i = 0; i < 4u; i++)
        EF_U32(desc + 0x1eu + i * 4u) = d[i];
    return guest_fn_101f88(EF_U32(obj), 0x304u, 0u, 0u);
}

/* 0x113af0, 117 bytes. Resolve a lookup; returns 1 if the first lookup fails (error text copied to 0x4dd6b0), 2 if the second yields 0, else 0; the second result is stored through a0. */
uint32_t AIL_API_install_MDI_INI(ef_addr32 a0)
{
    uint8_t b[0x118];
    uint32_t r;
    if (AIL_read_INI((uint32_t)(uintptr_t)&b[4], 0x001954d4u) == 0) {
        memcpy(ef_guest_memory_ptr((ef_addr32)0x004dd6b0u), ef_guest_memory_ptr((ef_addr32)0x001954dcu), 29);
        return 1;
    }
    r = AIL_install_MDI_driver_file((uint32_t)(uintptr_t)&b[0x80], (uint32_t)(uintptr_t)&b[0x100]);
    EF_U32(a0) = r;
    return r == 0 ? 2u : 0u;
}

/* 0x113b78, 169 bytes. Classify the record pair CTX (cdecl): returns 3 when the name of the first record (+0xba, only when its size at +8 is at least 0x112) matches neither string at 0x1954fc nor 0x195510, otherwise looks up the name referenced by the second record's far pointer (segment base table 0x120cc6): 1 when it equals the string at 0x19552c and the size at +0xc is at most 0x5000, 2 when it equals the string at 0x195530, else 0. */
uint32_t AIL_API_MDI_driver_type(ef_addr32 ctx)
{
    uint32_t rec = EF_U32(EF_U32(ctx) + 0x10u);
    uint32_t far_ptr;
    uint32_t name;
    if (EF_U32(rec + 8u) >= 0x112u) {
        name = rec + 0xbau;
        if (ascii_stricmp_9d524(name, 0x001954fcu) == 0u)
            return 3u;
        if (ascii_stricmp_9d524(name, 0x00195510u) == 0u)
            return 3u;
    }
    far_ptr = EF_U32(EF_U32(ctx + 4u) + 4u);
    name = (far_ptr >> 16) * 16u + (far_ptr & 0xffffu) + g_runtime_segment_base;
    if (name != 0u && EF_U8(name) != 0u) {
        if (ascii_stricmp_9d524(name, 0x0019552cu) == 0u) {
            if (EF_U32(EF_U32(ctx) + 0xcu) <= 0x5000u)
                return 1u;
        } else if (ascii_stricmp_9d524(name, 0x00195530u) == 0u) {
            return 2u;
        }
    }
    return 0u;
}

/* 0x113c7c, 120 bytes. Under the lock, find the first 0x718-byte slot in obj[+0x18] (count at +0x1c) whose state [+4] is 1, mark it 2, reset it and return it; 0 with error text copied to 0x4dd6b0 if none. */
uint32_t AIL_API_allocate_sequence_handle(ef_addr32 obj)
{
    int32_t i = 0;
    uint32_t slot;
    guest_fn_101e70();
    if ((int32_t)EF_U32(obj + 0x1cu) > 0) {
        uint32_t p = EF_U32(obj + 0x18u);
        while (EF_U32(p + 4u) != 1u) {
            i++;
            p += 0x718u;
            if (i >= (int32_t)EF_U32(obj + 0x1cu))
                break;
        }
    }
    if (i == (int32_t)EF_U32(obj + 0x1cu)) {
        memcpy(ef_guest_memory_ptr((ef_addr32)0x004dd6b0u), ef_guest_memory_ptr((ef_addr32)0x00195538u), 25);
        guest_fn_101e78();
        return 0;
    }
    slot = EF_U32(obj + 0x18u) + (uint32_t)i * 0x718u;
    EF_U32(slot + 4u) = 2;
    reset_table_record_112b1c(slot);
    EF_U32(slot + 0x28u) = 0;
    guest_fn_101e78();
    return slot;
}

/* 0x11451c, 110 bytes. Advance a (column, row) cursor of a text object by 0x4dd804 steps: each step adds +0x68 to the accumulator at +0x6c and carries into the column (+0x5c) and row (+0x60) against the limits at +0x70 and +0x64. Stores row and column through the two pointers. */
void AIL_API_sequence_position(uint32_t obj, uint32_t out_col, uint32_t out_row)
{
    int32_t col;
    int32_t row;
    int32_t acc;
    int32_t i;
    uint32_t rec;
    if (obj == 0u)
        return;
    rec = EF_U32(obj);
    EF_S32(rec + 0x14u) = EF_S32(rec + 0x14u) + 1;
    col = EF_S32(obj + 0x5cu);
    row = EF_S32(obj + 0x60u);
    acc = EF_S32(obj + 0x6cu);
    if (EF_S32(0x004dd804u) > 0) {
        i = 0;
        do {
            acc += EF_S32(obj + 0x68u);
            if (acc >= EF_S32(obj + 0x70u)) {
                col++;
                acc -= EF_S32(obj + 0x70u);
                if (col >= EF_S32(obj + 0x64u)) {
                    row++;
                    col = 0;
                }
            }
            i++;
        } while (i < EF_S32(0x004dd804u));
    }
    if (row < 0)
        row = 0;
    if (out_row != 0u)
        EF_S32(out_row) = row;
    if (out_col != 0u)
        EF_S32(out_col) = col;
    rec = EF_U32(obj);
    EF_S32(rec + 0x14u) = EF_S32(rec + 0x14u) - 1;
}

/* 0x11458c, 138 bytes. Cdecl (REC, KEY): look KEY up in the 6-byte entry table of the animation set at REC+0xc (count: signed word +8, entries from +0xa, key word first); when found, clear REC dword +0x30, set REC +0x14 to REC +0x10 + 8 + the entry's dword +2 and, unless dword 0x4dd808 is set, reset the four dwords at REC +0x84..+0x90 to -1. Does nothing when REC or its set is missing or KEY is not found. */
void AIL_API_branch_index(uint32_t rec, uint32_t key)
{
    uint32_t set, ent, i;
    int32_t n;
    if (rec == 0u)
        return;
    set = EF_U32(rec + 0xcu);
    if (set == 0u)
        return;
    n = (int16_t)EF_U16(set + 8u);
    ent = set + 0xau;
    i = 0u;
    if (n > 0) {
        uint32_t e = ent;
        do {
            if (EF_U16(e) == key)
                break;
            i++;
            e += 6u;
        } while ((int32_t)i < n);
    }
    if ((int32_t)i == n)
        return;
    ent += i * 6u;
    EF_U32(rec + 0x30u) = 0u;
    EF_U32(rec + 0x14u) = EF_U32(rec + 0x10u) + 8u + EF_U32(ent + 2u);
    if (EF_U32(0x004dd808u) == 0u) {
        uint32_t p = rec + 4u;
        for (;;) {
            EF_U32(p + 0x80u) = 0xffffffffu;
            if (p == rec + 0x10u)
                break;
            p += 4u;
        }
    }
}

/* 0x1177ad, 71 bytes. Implicit-register fragment (ESI = source pointer, ECX = fractional step accumulator, EDX = gain table, EDI = destination pointer; ESI, ECX and EDI are updated through the pointers): mix stereo 16-bit samples into the dword buffer at EDI, scaling the second word by table[0] and the first by table[0x100] (>> 7). ESI advances by the dword at 0x17e288 + carry*4 where carry comes from adding the dword at 0x17e284 to ECX; stops at the source end (0x17e278) or the destination end (0x17e280). */
void mix_samples_1177ad(uint32_t *esi, uint32_t *ecx, uint32_t edx, uint32_t *edi)
{
	for (;;) {
		uint32_t bx, ax, sum, carry;
		int32_t t;

		if (*esi >= EF_U32(0x17e278u))
			return;
		bx = EF_U16(*esi);
		ax = EF_U16(*esi + 2u);
		sum = *ecx + EF_U32(0x17e284u);
		carry = (sum < *ecx) ? 1u : 0u;
		*ecx = sum;
		*esi += EF_U32(0x17e288u + carry * 4u);
		t = (int32_t)((int32_t)(int16_t)ax * EF_S32(edx)) >> 7;
		EF_U32(*edi) += (uint32_t)t;
		t = (int32_t)((int32_t)(int16_t)bx * EF_S32(edx + 0x400u)) >> 7;
		EF_U32(*edi + 4u) += (uint32_t)t;
		*edi += 8u;
		if (*edi >= EF_U32(0x17e280u))
			return;
	}
}
