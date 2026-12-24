/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* DOS and extender memory: blocks, locked ranges and selectors. */

#include "ef_abi.h"
#include "ef_dos_calls.h"
#include "ef_dos_extender_calls.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* 0x9c220, 29 bytes. cdecl (OFFSET, SELECTOR, EDX_ARG): DOS-extender int 21h AX=0x252B with EBX = 0x501, ECX = OFFSET, ES = SELECTOR, EDX = EDX_ARG. Returns -1 when the carry flag is set, else 0. (ES is reloaded from DS afterwards.) */
uint32_t extender_call_252b_9c220(uint32_t offset, uint32_t selector, uint32_t edx_arg)
{
	return md_int21_regs(0x252bu, 0x501u, offset, edx_arg, selector, 0);
}

/* 0x9c243, 57 bytes. cdecl (VALUE), returns EDX:EAX: probe DOS interrupt vectors 1, 3 and 5 (int 21h, AX = 0x3501, 0x3503, 0x3505). When all succeed return EAX = 0 and EDX = the last returned BX. If the first call fails, or a later one does, query vector 2 (AX = 0x3502) and return EAX = VALUE (first failure) or 0xffffffff (later failure) with EDX = the word at 0x120cc4. */
uint64_t probe_vectors_9c243(uint32_t value)
{
	uint32_t out[7];
	uint32_t ecx = value;

	run_dos_int_ex(0x21u, 0x3501u, 0u, ecx, 0u, out);
	if (out[6] == 0u) {
		run_dos_int_ex(0x21u, 0x3503u, 0u, ecx, 0u, out);
		ecx = 0xffffffffu;
		if (out[6] == 0u) {
			run_dos_int_ex(0x21u, 0x3505u, 0u, ecx, 0u, out);
			if (out[6] == 0u)
				return (uint64_t)(out[1] & 0xffffu) << 32;
		}
		run_dos_int_ex(0x21u, 0x3502u, 0u, ecx, 0u, out);
	}
	return ((uint64_t)EF_U16(0x120cc4u) << 32) | ecx;
}

/* 0x9c27c, 63 bytes. cdecl (ARG0, SELECTOR): returns -1 when SELECTOR equals the word at 0x120cc4. Otherwise any of ES, FS, GS that holds SELECTOR is reset to 0 (not modelled: the harness has no segment-register writer) and int 21h AX=0x3502 is run with EBX = SELECTOR; the result is -1 when the carry flag is set, else 0. */
uint32_t extender_call_3502_9c27c(uint32_t arg0, uint32_t selector)
{
	(void)arg0;
	if ((selector & 0xffffu) == EF_U16(0x00120cc4u))
		return 0xffffffffu;
	return md_int21_regs(0x3502u, selector, 0u, 0u, 0u, 0);
}

/* 0x9c2bb, 24 bytes. cdecl (ADDEND, SELECTOR): int 21h AX=0x3504 with EBX = SELECTOR; returns ECX + ADDEND, or -1 when the carry flag is set. */
uint32_t extender_call_3504_9c2bb(uint32_t addend, uint32_t selector)
{
	uint32_t ecx;
	if (md_int21_regs(0x3504u, selector, 0u, 0u, 0u, &ecx) != 0u)
		return 0xffffffffu;
	return ecx + addend;
}

/* 0x9c2d3, 61 bytes. cdecl (BASE, LENGTH): address of physical memory for the program. Below 1 MiB that is BASE + the dword at 0x120cc6. A range above 1 MiB is mapped first (int 21h AX=0x350A, EBX = BASE, ECX = LENGTH); the extender returns the mapped address in EBX and the same dword is added to it. Returns -1 on overflow, on a range that starts below 1 MiB but ends above it, and when the mapping fails. */
uint32_t extender_range_9c2d3(uint32_t base, uint32_t length)
{
	uint32_t end;
	uint32_t out[7];
	end = base + length;
	if (end < base)
		return 0xffffffffu;
	if (end <= 0x100000u)
		return g_runtime_segment_base + base;
	if (base < 0x100000u)
		return 0xffffffffu;
	run_dos_int_ex(0x21u, 0x350au, base, length, 0u, out);
	if (out[6] != 0u)
		return 0xffffffffu;
	return out[1] + g_runtime_segment_base;
}

/* 0xeb288, 32 bytes. DOS allocate memory (int 21h, AH = 0x48) for PARAGRAPHS (16-bit): returns the segment/selector, or 0 when the allocation failed. Cdecl, one stack argument. */
uint32_t dos_alloc_eb288(uint32_t paragraphs)
{
#ifdef EF_DECOMP_NATIVE
    return native_dos_alloc(paragraphs & 0xffffu);
#else
    uint32_t out[7];
    run_dos_int_ex(0x21u, 0x4800u, paragraphs & 0xffffu, 0u, 0u, out);
    if (out[6] != 0u)
        return 0u;
    return out[0];
#endif
}

/* 0xeb2a8, 24 bytes. DOS allocate memory with the impossible request BX = 0xffff (int 21h, AH = 0x48), which fails and returns the size of the largest free block in BX: returns that paragraph count. */
uint32_t largest_free_block_eb2a8(void)
{
    uint32_t in[7];
    uint32_t out[7];
    uint8_t sregs[12];
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    in[0] = 0x4800u;
    in[1] = 0xffffu;
    in[2] = 0u;
    in[3] = 0u;
    in[4] = 0u;
    in[5] = 0u;
    in[6] = 0u;
    guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
    return out[1] & 0xffffu;
}

/* 0xfe610, 15 bytes. Store the current data selector in word 0xfe624
 * and return 0xd5. The interrupt handler must reload the live data selector. */
uint32_t store_selector_fe610(void)
{
	EF_U16(0xfe624u) = (uint16_t)guest_seg_x(3u);
	return 0xd5u;
}

/* 0x1047e4, 88 bytes. Try to allocate PARAGRAPHS of DOS memory through int386 (int 21h, AH = 0x48). Cdecl (PARAGRAPHS, BLOCKS_OUT, SEGMENT_OUT, ERROR_OUT): on failure return 0; on success store the BX result in *BLOCKS_OUT, the AX result shifted left 16 in *SEGMENT_OUT, the (zero) carry word in *ERROR_OUT and return 1. */
uint32_t dos_alloc_block_1047e4(uint32_t paragraphs, uint32_t blocks_out, uint32_t segment_out, uint32_t error_out)
{
    uint32_t in[7];
    uint32_t out[7];
    in[0] = 0x4800u;
    in[1] = paragraphs;
    in[2] = 0u;
    in[3] = 0u;
    in[4] = 0u;
    in[5] = 0u;
    in[6] = 0u;
    int386_9c446(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out);
    if (out[6] != 0u)
        return 0u;
    EF_U32(segment_out) = out[0] << 16;
    EF_U32(blocks_out) = out[1];
    EF_U32(error_out) = out[6];
    return 1u;
}

/* 0x104840, 113 bytes. Lock the memory between FIRST and LAST (cdecl): DOS
 * extender service 0x252b / 0x501. Returns 1 when the carry flag in the
 * result is clear. */
uint32_t lock_memory_range(uint32_t first, uint32_t last)
{
    uint32_t in[4];
    uint32_t out[7];
    uint8_t sregs[12];
    uint32_t lo = (first < last) ? first : last;
    uint32_t hi = (first < last) ? last : first;
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    in[0] = 0x252bu;
    in[1] = 0x501u;
    in[2] = lo;
    in[3] = hi - lo + 1u;
    int386x_9c461(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
    return out[6] == 0u;
}

/* 0x1048b4, 82 bytes. Unlock the memory between FIRST and LAST, issued through
 * intdos (0x2b0). ORIGINAL BUGS: the service is 0x252b / 0x61, probably meant
 * as 0x601 (unlock, as 0x501 locks); and 0x2b0 does not store the carry word,
 * so the result tests an uninitialised stack word (always taken as "carry
 * clear" here). */
uint32_t unlock_memory_range(uint32_t first, uint32_t last)
{
    uint32_t in[4];
    uint32_t out[7] = { 0, 0, 0, 0, 0, 0, 0 };
    uint32_t lo = (first < last) ? first : last;
    uint32_t hi = (first < last) ? last : first;
    in[0] = 0x252bu;
    in[1] = 0x61u;
    in[2] = lo;
    in[3] = hi - lo + 1u;
    intdos_2b0((uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out);
    return out[6] == 0u;
}

/* 0x11cda5, 139 bytes. Cached DPMI presence check: 1 when a DPMI host answers (int 2Fh AX=1686h then int 31h AX=0400h), else 0xffffffff. */
uint32_t dpmi_present_11cda5(void)
{
	uint32_t out[7];
	if (EF_U32(0x17e5fcu) == 0u) {
		if (g_dos_extender_mode != 1u) {
			run_dos_int_ex(0x2fu, 0x1686u, 0u, 0u, 0u, out);
			if ((out[0] & 0xffffu) != 0u) {
				EF_U32(0x17e5fcu) = 0xffffffffu;
				return EF_U32(0x17e5fcu);
			}
		}
		run_dos_int_ex(0x31u, 0x0400u, 0u, 0u, 0u, out);
		if ((((out[0] >> 8) & 0xffu) + (out[0] & 0xffu)) > 0u)
			EF_U32(0x17e5fcu) = 1u;
		else
			EF_U32(0x17e5fcu) = 0xffffffffu;
	}
	return EF_U32(0x17e5fcu);
}

/* 0x9bfe3, 65 bytes. Add an offset to a segment:offset pair, renormalising so the offset stays in 0..0xffff. */
uint32_t add_far_offset_9bfe3(uint32_t far_ptr, int32_t delta)
{
    uint32_t seg = far_ptr >> 16;
    int32_t off = (int32_t)((far_ptr & 0xffffu) + (uint32_t)delta);

    /* ORIGINAL BUG: the unsigned test also loops for negative offsets, so a negative delta walks the offset down through the 32-bit wrap. */
    while ((uint32_t)off > 0xffffu) {
        seg++;
        off -= 16;
    }
    while (off < 0) {
        seg--;
        off += 16;
    }
    return (seg << 16) | (uint32_t)off;
}

/* 0x1047a4, 32 bytes. Allocate a block and lock it. */
uint32_t allocate_locked_memory(uint32_t size)
{
    uint32_t block = guest_fn_c3f70(size);
    if (block != 0)
        lock_memory(block, size);
    return block;
}

/* 0x1047c4, 32 bytes. Unlock and free a block. */
void free_locked_memory(uint32_t block, uint32_t size)
{
    if (block == 0)
        return;
    unlock_memory(block, size);
    guest_fn_c3f80(block);
}

/* 0x104908, 21 bytes. Lock LENGTH bytes from BASE on. */
void lock_memory(uint32_t base, uint32_t length)
{
    guest_fn_104840(base, base + length);
}

/* 0x104920, 21 bytes. Unlock LENGTH bytes from BASE on. */
void unlock_memory(uint32_t base, uint32_t length)
{
    guest_fn_1048b4(base, base + length);
}

/* 0x9c024, 23 bytes. Real-mode segment:offset style conversion of a dword (cdecl). */
uint32_t far_to_linear_9c024(uint32_t value)
{
    return ((value & 0xffff0000u) >> 12) + (value & 0xffffu);
}

/* 0x9c1a1, 16 bytes. High word of a dword (cdecl). */
uint32_t high_word_9c1a1(uint32_t value)
{
    return value >> 16;
}

/* 0x9c1b1, 10 bytes. Identity (cdecl). */
uint32_t identity_9c1b1(uint32_t value)
{
    return value;
}

/* 0x9c1bb, 37 bytes. Convert a real-mode segment:offset dword to a linear address. */
uint32_t real_mode_to_linear_9c1bb(uint32_t seg_off)
{
    return (seg_off >> 16) * 16u + g_runtime_segment_base + (seg_off & 0xffffu);
}

/* 0x9c1e0, 63 bytes. Sum 16 times the value of 0xeb2a8 and the +4 field of every node on the list headed at 0x132a70 (node pointers go through 0x9c1bb). */
uint32_t sum_list_9c1e0(void)
{
    uint32_t total = guest_fn_eb2a8_x() << 4;
    uint32_t seg = g_conventional_free_list;
    while (seg != 0u) {
        uint32_t node = real_mode_to_linear_9c1bb(seg);
        total += EF_U32(node + 4u);
        node = real_mode_to_linear_9c1bb(seg);
        seg = EF_U32(node);
    }
    return total;
}

/* 0x9c23d, tail jump. Forward to 0x9c224. */
uint32_t tail_jump_9c23d(void)
{
    return guest_tail_9c224(0x601u);
}
