/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* File handles of the C library on DOS calls. */

#ifdef __WATCOMC__
#include <malloc.h>
#endif
#include "ef_abi.h"
#include "ef_dos_calls.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xf44, 22 bytes. DOS service 0x68 (commit file) for the handle in the word at offset 0x5ce of the segment named by the word at 0x132a24; all registers preserved. */
void dos_commit_f44(void)
{
    uint32_t in[6];
    uint32_t out[7];
    uint8_t sregs[12];

    segread_9be0d((uint32_t)(uintptr_t)sregs);
    in[0] = 0x6800u;
    in[1] = EF_U16(EF_U16(0x00132a24u) + 0x5ceu);
    in[2] = 0u;
    in[3] = 0u;
    in[4] = 0u;
    in[5] = 0u;
    guest_dos_intdos_x((uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
}

/* 0xdecde, 29 bytes. DOS find first (int 21h, AH = 0x4e): set the DTA to DTA (EBX), search for NAME (EAX) with attributes ATTR (EDX), translate the result (0x1084c0) and copy the DTA out. Returns the translated result. */
uint32_t find_first_decde(uint32_t name, uint32_t attr, uint32_t dta)
{
	uint32_t out[7];
	uint32_t result;

	run_dos_int_ex(0x21u, 0x1a00u, 0u, 0u, dta, out);
	run_dos_int_ex(0x21u, 0x4e00u, 0u, attr, name, out);
	result = dos_result_1084c0(out[0], out[6]);
	copy_dta_out_ded1a(0u, dta);
	return result;
}

/* 0xdecfb, 28 bytes. DOS find next (int 21h, AH = 0x4f): set the DTA to DTA (EAX), load the search state from it, step the search, translate the result (0x1084c0) and copy the DTA back out. Returns the translated result. */
uint32_t find_next_decfb(uint32_t dta)
{
	uint32_t out[7];
	uint32_t result;

	run_dos_int_ex(0x21u, 0x1a00u, 0u, 0u, dta, out);
	copy_dta_in_ded3d(0u, dta);
	run_dos_int_ex(0x21u, 0x4f00u, 0u, 0u, 0u, out);
	result = dos_result_1084c0(out[0], out[6]);
	copy_dta_out_ded1a(0u, dta);
	return result;
}

/* 0xded1a, 35 bytes. When the file-search mode byte 0x132a5e is 9, copy the 0x2b-byte DOS DTA (address from int 21h, AH = 0x2f) to the buffer DST. */
void copy_dta_out_ded1a(uint32_t u0, uint32_t dst)
{
    uint32_t out[7];
    uint32_t i;
    (void)u0;
    if (g_dos_extender_mode != 9u)
        return;
    run_dos_int_ex(0x21u, 0x2f00u, 0u, 0u, 0u, out);
    for (i = 0u; i < 0x2bu; i++)
        EF_U8(dst + i) = EF_U8(out[1] + i);
}

/* 0xded3d, 35 bytes. The reverse of 0xded1a: copy the 0x2b bytes at SRC into the DOS DTA. */
void copy_dta_in_ded3d(uint32_t u0, uint32_t src)
{
    uint32_t out[7];
    uint32_t i;
    (void)u0;
    if (g_dos_extender_mode != 9u)
        return;
    run_dos_int_ex(0x21u, 0x2f00u, 0u, 0u, 0u, out);
    for (i = 0u; i < 0x2bu; i++)
        EF_U8(out[1] + i) = EF_U8(src + i);
}

/* 0xfa4a9, 453 bytes. Cdecl shared open/create core; preserves the original
 * DOS request encoding, error ordering and partial-byte handle-slot updates. */
int32_t open_shared_fa4a9(ef_addr32 name, uint32_t flags, uint32_t share, uint32_t mode)
{
    uint32_t out[7], access = flags & 0x83u;
    uint32_t result, slot, request, scratch;
    uint32_t handle = 0xffffffffu;
    while (EF_U8(name) == 0x20u)
        ++name;
    run_dos_int_ex(0x21u, 0x3d00u | access | (share & 0xffu), 0u, 0u, name, out);
    result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
    if (out[6] == 0u)
        handle = result & 0xffffu;
    if ((flags & 3u) != 0u && handle != 0xffffffffu &&
        is_device_handle_1101be(handle) == 0u) {
        if ((flags & 0x400u) != 0u) {
            run_dos_int_ex(0x21u, 0x3e00u, handle, 0u, 0u, out);
            store_through_ebd30(7u);
            return -1;
        }
        if ((flags & 0x40u) != 0u) {
            run_dos_int_ex(0x21u, 0x4000u, handle, 0u,
                           (uint32_t)(uintptr_t)&scratch, out);
            result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
            if (out[6] != 0u) {
                run_dos_int_ex(0x21u, (result & 0xffff00ffu) | 0x3e00u,
                               handle, 0u, 0u, out);
                return report_dos_error_1101e8(result & 0xffffu);
            }
        }
    }
    if (handle == 0xffffffffu) {
        if ((flags & 0x20u) == 0u || (result & 0xffffu) != 2u)
            return report_dos_error_1101e8(result & 0xffffu);
        if (mode == 0u)
            mode = 0x180u;
        request = mode ^ g_file_creation_permission_mask;
        run_dos_int_ex(0x21u, (request & 0xffff00ffu) | 0x3c00u, 0u,
                       (request & 0x80u) != 0u ? 0u : 1u, name, out);
        result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
        if (out[6] != 0u)
            return report_dos_error_1101e8(result & 0xffffu);
        run_dos_int_ex(0x21u, (result & 0xffff00ffu) | 0x3e00u,
                       result, 0u, 0u, out);
        result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
        if (out[6] != 0u)
            return report_dos_error_1101e8(result & 0xffffu);
        request = (result & 0xffff0000u) | 0x3d00u | access | (share & 0xffu);
        run_dos_int_ex(0x21u, request, 0u, (share & 0xffu) << 8, name, out);
        result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
        if (out[6] != 0u)
            return report_dos_error_1101e8(result & 0xffffu);
        handle = result & 0xffffu;
    }
    /* AND AL,3c retains the other three bytes, including existing slot bits. */
    slot = lookup_slot_11024e((int32_t)handle) & 0xffffff3cu;
    if (is_device_handle_1101be(handle) != 0u)
        slot |= 0x2000u;
    access &= 0x7fu;
    if (access == 2u) slot |= 3u;
    if (access == 0u) slot |= 1u;
    if (access == 1u) slot |= 2u;
    if ((flags & 0x10u) != 0u) slot |= 0x80u;
    if ((flags & 0x200u) != 0u ||
        ((flags & 0x300u) == 0u && g_default_file_translation_mode == 0x200u))
        slot |= 0x40u;
    store_flagged_value(handle, slot);
    return (int32_t)handle;
}

/* 0xfa95f, 65 bytes. DOS lseek (int 21h, AH = 0x42): move the file HANDLE to OFFSET relative to WHENCE. Returns the new position (DX:AX), or -1 after reporting the DOS error through 0x1101e8 when the carry flag is set. */
uint32_t lseek_fa95f(uint32_t handle, uint32_t offset, uint32_t whence)
{
    uint32_t in[7];
    uint32_t out[7];
    uint8_t sregs[12];
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    /* MOV AH,42 preserves the upper half of the incoming whence. */
    in[0] = (whence & 0xffff00ffu) | 0x4200u;
    in[1] = handle;
    in[2] = offset >> 16;
    in[3] = offset;
    in[4] = 0u;
    in[5] = 0u;
    in[6] = 0u;
    guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
    if (out[6] != 0u) {
        (void)report_dos_error_1101e8(out[0] & 0xffffu);
        return 0xffffffffu;
    }
    return ((out[3] & 0xffffu) << 16) | (out[0] & 0xffffu);
}

/* 0xfa9a0, 50 bytes. close: close the DOS handle HANDLE (EAX, int 21h AH = 0x3e); on success clear its table entry (0x1102a3 with 0) and return 0, on failure set error 4 (0xebe6d) and return -1. */
uint32_t close_handle_fa9a0(uint32_t handle)
{
    uint32_t out[7];
    /* MOV AH,3e preserves AL and the upper half of the incoming handle. */
    run_dos_int_ex(0x21u, (handle & 0xffff00ffu) | 0x3e00u,
                   handle, 0u, handle, out);
    /* RCL/ROR replaces bit 31 with CF; the returned EAX sign is discarded. */
    if (out[6] == 0u) {
        store_flagged_value(out[3], 0u);
        return 0u;
    }
    store_through_ebd30(4u);
    return 0xffffffffu;
}

/* 0xfe541, 31 bytes. DOS delete file (int 21h, AH = 0x41) NAME: 0 on success, otherwise the translated DOS error (0x1101e8) of the failing code. */
uint32_t delete_file_fe541(uint32_t name)
{
    uint32_t out[7];
    /* MOV AH,41 preserves AL and the upper half of the filename address. */
    run_dos_int_ex(0x21u, (name & 0xffff00ffu) | 0x4100u, 0u, 0u, name, out);
    if (out[6] != 0u)
        return (uint32_t)report_dos_error_1101e8(out[0] & 0xffffu);
    return 0u;
}

/* 0x1084c0, 19 bytes. Result of a DOS call (EAX = value, CF = carry on
 * entry, passed as the second parameter): 0 without carry, otherwise report
 * the DOS error code to errno and return it. */
uint32_t dos_result_1084c0(uint32_t value, uint32_t carry)
{
	if (!carry)
		return 0u;
	value &= 0xffffu;
	guest_fn_1101e8_x(value);
	return value;
}

/* 0x10f0e8, 31 bytes. DOS read (int 21h, AH = 0x3f): read COUNT bytes from HANDLE into BUFFER. Returns the byte count, or the translated DOS error (0x1101e8) when the carry flag is set. */
uint32_t dos_read_10f0e8(uint32_t handle, uint32_t buffer, uint32_t count)
{
    uint32_t out[7];
    run_dos_int_ex(0x21u, (handle & 0xffff00ffu) | 0x3f00u, handle, count, buffer, out);
    if (out[6] != 0u)
        return (uint32_t)report_dos_error_1101e8(out[0] & 0xffffu);
    /* RCL/ROR replaces the returned sign bit with carry. */
    return out[0] & 0x7fffffffu;
}

/* 0x10f26a, 465 bytes. Register-call write with optional CR/LF expansion.
 * The short-write result adds output bytes to the last committed INPUT count. */
uint32_t write_handle_10f26a(uint32_t handle, ef_addr32 source, uint32_t count)
{
    uint32_t out[7], flags = lookup_slot_11024e((int32_t)handle);
    uint32_t request = flags, result, position, available, capacity;
    uint32_t used = 0u, consumed = 0u, committed = 0u;
    uint8_t *buffer;
    if (flags == 0u) {
        store_through_ebd30(4u);
        return 0xffffffffu;
    }
    if ((flags & 2u) == 0u) {
        store_through_ebd30(6u);
        return 0xffffffffu;
    }
    if ((flags & 0x80u) != 0u) {
        run_dos_int_ex(0x21u, (flags & 0xffff0000u) | 0x4202u,
                       handle, 0u, 0u, out);
        position = ((out[3] & 0x7fffu) << 16) | (out[0] & 0xffffu) |
                   (out[6] ? 0x80000000u : 0u);
        if (out[6] != 0u)
            return (uint32_t)report_dos_error_1101e8(position & 0xffffu);
        request = out[0];
    }
    if ((flags & 0x40u) != 0u) {
        run_dos_int_ex(0x21u, (request & 0xffff00ffu) | 0x4000u,
                       handle, count, source, out);
        result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
        if (out[6] != 0u)
            return (uint32_t)report_dos_error_1101e8(result & 0xffffu);
        if (result != count)
            store_through_ebd30(0xcu);
        return result;
    }
    available = stack_used_dcb74();
    if (available < 0xb0u)
        stack_overflow_11d695();
    capacity = available < 0x230u ? 0x80u : 0x200u;
#ifdef __WATCOMC__
    buffer = (uint8_t *)__alloca(capacity);
#else
    buffer = (uint8_t *)__builtin_alloca(capacity);
#endif
    while (consumed < count) {
        if (EF_U8(source) == 0x0au) {
            buffer[used++] = 0x0du;
            if (used == capacity) {
                request = (uint32_t)(uintptr_t)buffer;
                run_dos_int_ex(0x21u, (request & 0xffff00ffu) | 0x4000u,
                               handle, capacity, request, out);
                result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
                if (out[6] != 0u)
                    return (uint32_t)report_dos_error_1101e8(result & 0xffffu);
                if (result != capacity) {
                    store_through_ebd30(0xcu);
                    return committed + result;
                }
                used = 0u;
                committed = consumed;
            }
        }
        buffer[used++] = EF_U8(source++);
        ++consumed;
        if (used == capacity) {
            request = (uint32_t)(uintptr_t)buffer;
            run_dos_int_ex(0x21u, (request & 0xffff00ffu) | 0x4000u,
                           handle, capacity, request, out);
            result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
            if (out[6] != 0u)
                return (uint32_t)report_dos_error_1101e8(result & 0xffffu);
            if (result != capacity) {
                store_through_ebd30(0xcu);
                return committed + result;
            }
            used = 0u;
            committed = consumed;
        }
    }
    if (used != 0u) {
        run_dos_int_ex(0x21u, (consumed & 0xffff00ffu) | 0x4000u,
                       handle, used, (uint32_t)(uintptr_t)buffer, out);
        result = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
        if (out[6] != 0u)
            return (uint32_t)report_dos_error_1101e8(result & 0xffffu);
        if (result != used) {
            store_through_ebd30(0xcu);
            return committed + result;
        }
    }
    return count;
}

/* 0x1101be, 30 bytes. DOS IOCTL get device information (int 21h, AX = 0x4400) for HANDLE: true when bit 7 of the device word (a character device) is set. */
uint32_t is_device_handle_1101be(uint32_t handle)
{
    uint32_t out[7];
    run_dos_int_ex(0x21u, 0x4400u, handle, 0u, 0u, out);
    return (out[3] & 0x80u) != 0u ? 1u : 0u;
}

/* 0x110393, 124 bytes. DOS write (int 21h AH=40h) of COUNT bytes from BUFFER to HANDLE, seeking to the end first (AX=4202h) for flagged slots. Returns the written count; errors go through 0x1101e8. */
uint32_t dos_write_110393(uint32_t handle, uint32_t buffer, uint32_t count)
{
	uint32_t out[7];
	uint32_t flags = lookup_slot_11024e((int32_t)handle);
	if ((flags & 0x80u) != 0u) {
		uint32_t position;
		run_dos_int_ex(0x21u, 0x4202u, handle, 0u, 0u, out);
		/* RCL/ROR DX moves carry into position bit 31, dropping DX bit 15. */
		position = ((out[3] & 0x7fffu) << 16) |
		           (out[0] & 0xffffu) | (out[6] ? 0x80000000u : 0u);
		if ((position & 0x80000000u) != 0u) {
			(void)report_dos_error_1101e8(position & 0xffffu);
			return 0xffffffffu;
		}
	}
	run_dos_int_ex(0x21u, 0x4000u, handle, count, buffer, out);
	/* The 32-bit RCL/ROR pair replaces EAX bit 31 with carry. */
	out[0] = (out[0] & 0x7fffffffu) | (out[6] ? 0x80000000u : 0u);
	if ((out[0] & 0x80000000u) != 0u) {
		(void)report_dos_error_1101e8(out[0] & 0xffffu);
		return 0xffffffffu;
	}
	if (out[0] != count)
		store_through_ebd30(0xcu);
	return out[0];
}

/* 0x115871, 275 bytes. DOS read(handle, buffer, count). Binary handles (flag 0x40) read directly; text handles drop CR bytes and stop at Ctrl-Z by seeking back. Returns the byte count, or the translated DOS error. */
uint32_t dos_read_115871(uint32_t handle, uint32_t buffer, uint32_t count)
{
	uint32_t out[7];
	uint32_t flags = lookup_slot_11024e((int32_t)handle);
	uint32_t total;
	uint32_t cursor;
	if (flags == 0u) {
		store_through_ebd30(4u);
		return 0xffffffffu;
	}
	if ((flags & 1u) == 0u) {
		store_through_ebd30(6u);
		return 0xffffffffu;
	}
	if ((flags & 0x40u) != 0u) {
		run_dos_int_ex(0x21u, 0x3f00u, handle, count, buffer, out);
		if (out[6] != 0u)
			return (uint32_t)report_dos_error_1101e8((int32_t)(out[0] & 0xffffu));
		return out[0];
	}
	total = 0u;
	cursor = buffer;
	for (;;) {
		uint32_t n;
		uint32_t kept = 0u;
		uint32_t idx = 0u;
		uint32_t p;
		uint32_t end;
		run_dos_int_ex(0x21u, 0x3f00u, handle, count, cursor, out);
		if (out[6] != 0u)
			return (uint32_t)report_dos_error_1101e8((int32_t)(out[0] & 0xffffu));
		n = out[0];
		if (n == 0u)
			return total;
		end = cursor + n;
		for (p = cursor; p < end; p++, idx++) {
			uint8_t c = EF_U8(p);
			if (c == 0x1au) {
				lseek_fa95f(handle, idx - n + 1u, 1u);
				return total;
			}
			if (c != 0x0du) {
				EF_U8(cursor + kept) = c;
				total++;
				kept++;
			}
		}
		count -= kept;
		cursor += kept;
		if ((flags & 0x2000u) != 0u)
			return total;
		if (count == 0u)
			return total;
	}
}

/* 0xcbc9b, tail jump. Forward to 0xfe541. */
uint32_t tail_jump_cbc9b(uint32_t a)
{
    return guest_tail_fe541(a);
}

/* 0x105024, 76 bytes. Open a file and return its size; the error code is left at 0x17d2d8 (3 open failed, 5 size failed). */
uint32_t file_size_by_name_105024(ef_addr32 name)
{
    uint32_t handle, size;
    g_ail_file_error = 0u;
    handle = (uint32_t)open_file_fa485(name, 0x200u);
    if (handle == 0xffffffffu) {
        g_ail_file_error = 3u;
        return handle;
    }
    size = file_size_115989(handle);
    if (size == 0xffffffffu)
        g_ail_file_error = 5u;
    tail_jump_115984(handle);
    return size;
}
