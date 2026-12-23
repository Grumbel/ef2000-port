/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"
#include "ef_globals.h"

static int32_t compare_records(ef_addr32 compare, ef_addr32 a, ef_addr32 b)
{
    return (int32_t)guest_callptr_eaxedx_ret_x(compare, a, b);
}

static void swap_record_bytes(ef_addr32 a, ef_addr32 b, uint32_t bytes)
{
    while (bytes >= 4u) {
        uint32_t word = EF_U32(a);
        EF_U32(a) = EF_U32(b);
        EF_U32(b) = word;
        a += 4u;
        b += 4u;
        bytes -= 4u;
    }
    while (bytes != 0u) {
        uint8_t byte = EF_U8(a);
        EF_U8(a) = EF_U8(b);
        EF_U8(b) = byte;
        ++a;
        ++b;
        --bytes;
    }
}

static void sort_small_records(ef_addr32 first, uint32_t count, uint32_t width,
                               ef_addr32 compare)
{
    uint32_t gap;

    for (gap = 3; gap != 0; gap = gap == 3 ? 1 : 0) {
        uint32_t i;
        for (i = gap; i < count; i += gap) {
            uint32_t j = i;
            while (j >= gap) {
                ef_addr32 a = first + (j - gap) * width;
                ef_addr32 b = first + j * width;
                if (compare_records(compare, a, b) <= 0)
                    break;
                swap_record_bytes(a, b, width);
                j -= gap;
            }
        }
    }
}

static ef_addr32 choose_pivot(ef_addr32 first, uint32_t count, uint32_t width,
                             ef_addr32 compare)
{
    ef_addr32 middle = first + (count / 2u) * width;
    ef_addr32 last = first + (count - 1u) * width;

    if (count <= 29u)
        return middle;
    if (count > 42u) {
        uint32_t step = (count / 8u) * width;
        first = median_of_three_ded86(first, first + step, first + 2u * step, compare);
        middle = median_of_three_ded86(middle - step, middle, middle + step, compare);
        last = median_of_three_ded86(last - 2u * step, last - step, last, compare);
    }
    return median_of_three_ded86(first, middle, last, compare);
}

void sort_records_dedde(ef_addr32 first, uint32_t count, uint32_t width,
                        ef_addr32 compare)
{
    while (count >= 16u) {
        ef_addr32 pivot = choose_pivot(first, count, width, compare);
        uint32_t pivot_word;
        int32_t left = 0, right = (int32_t)count - 1;
        int32_t equal_left = left, equal_right = right;
        uint32_t less, greater, span;

        if (width == 4u && (first & 3u) == 0u) {
            pivot_word = EF_U32(pivot);
            pivot = ef_guest_address(&pivot_word);
        } else {
            swap_record_bytes(first, pivot, width);
            pivot = first;
        }

        /* Collect keys equal to the pivot at the two ends of the array. */
        while (left <= right) {
            while (left <= right) {
                ef_addr32 item = first + (uint32_t)left * width;
                int32_t order = compare_records(compare, item, pivot);
                if (order > 0)
                    break;
                if (order == 0) {
                    swap_record_bytes(first + (uint32_t)equal_left * width, item, width);
                    ++equal_left;
                }
                ++left;
            }
            while (left <= right) {
                ef_addr32 item = first + (uint32_t)right * width;
                int32_t order = compare_records(compare, item, pivot);
                if (order < 0)
                    break;
                if (order == 0) {
                    swap_record_bytes(item, first + (uint32_t)equal_right * width, width);
                    --equal_right;
                }
                --right;
            }
            if (left <= right) {
                swap_record_bytes(first + (uint32_t)left * width,
                                  first + (uint32_t)right * width, width);
                ++left;
                --right;
            }
        }

        /* Move the equal keys into the middle, then sort the shorter side. */
        less = (uint32_t)(left - equal_left);
        greater = (uint32_t)(equal_right - right);
        span = (uint32_t)equal_left < less ? (uint32_t)equal_left : less;
        swap_record_bytes(first, first + ((uint32_t)left - span) * width,
                          span * width);
        span = count - 1u - (uint32_t)equal_right;
        if (span > greater)
            span = greater;
        swap_record_bytes(first + (uint32_t)left * width,
                          first + (count - span) * width, span * width);

        if (less <= greater) {
            if (less > 1u)
                sort_records_dedde(first, less, width, compare);
            first += (count - greater) * width;
            count = greater;
        } else {
            if (greater > 1u)
                sort_records_dedde(first + (count - greater) * width,
                                   greater, width, compare);
            count = less;
        }
    }
    if (count > 1u)
        sort_small_records(first, count, width, compare);
}

/* 0xded60, 38 bytes. Implicit-register fragment (ESI = first buffer, EDI = second buffer, ECX = byte count; params in that order): swap COUNT bytes between the two buffers, dword-wise first, then the remaining bytes. */
void swap_buffers_ded60(uint32_t a, uint32_t b, uint32_t count)
{
    uint32_t i, n4 = count >> 2;
    for (i = 0; i < n4; i++) {
        uint32_t t = EF_U32(b + i * 4u);
        EF_U32(b + i * 4u) = EF_U32(a + i * 4u);
        EF_U32(a + i * 4u) = t;
    }
    for (i = 0; i < (count & 3u); i++) {
        uint8_t t = EF_U8(b + n4 * 4u + i);
        EF_U8(b + n4 * 4u + i) = EF_U8(a + n4 * 4u + i);
        EF_U8(a + n4 * 4u + i) = t;
    }
}

/* 0xded86, 88 bytes. Median of three: return whichever of A (EAX), B (EDX) and C (EBX) lies between the other two according to the comparison callback CMP (ECX; called with EAX/EDX, result > 0 when the first is larger). */
uint32_t median_of_three_ded86(uint32_t a, uint32_t b, uint32_t c, uint32_t cmp)
{
	if ((int32_t)guest_callptr_eaxedx_ret_x(cmp, a, b) > 0) {
		if ((int32_t)guest_callptr_eaxedx_ret_x(cmp, a, c) > 0) {
			if ((int32_t)guest_callptr_eaxedx_ret_x(cmp, b, c) > 0)
				return b;
			return c;
		}
		return a;
	}
	if ((int32_t)guest_callptr_eaxedx_ret_x(cmp, a, c) >= 0)
		return a;
	if ((int32_t)guest_callptr_eaxedx_ret_x(cmp, b, c) > 0)
		return c;
	return b;
}

/* 0xe6684, 281 bytes. Partition records lo..hi around the middle record's key (descending when the flag is set); returns the pivot's final index. */
uint32_t partition_records_e6684(ef_addr32 base, int16_t lo, int16_t hi, uint32_t descending)
{
    uint32_t temp = guest_fn_cc6c0_x(0x15, 0x00190b50u);
    int16_t mid = (int16_t)(((int32_t)lo + (int32_t)hi) / 2);
    int16_t i = lo;
    int16_t j;
    uint16_t pivot;

    swap_records_e65d8(base + (uint32_t)(int32_t)lo * 0x15u, base + (uint32_t)(int32_t)mid * 0x15u);
    pivot = EF_U8(base + (uint32_t)(int32_t)lo * 0x15u + 6u);
    for (j = (int16_t)(i + 1); j <= hi; j++) {
        uint16_t key = EF_U8(base + (uint32_t)(int32_t)j * 0x15u + 6u);
        int cond = ((uint16_t)descending != 0) ? ((int16_t)key > (int16_t)pivot) : ((int16_t)key < (int16_t)pivot);
        if (cond) {
            i++;
            swap_records_e65d8(base + (uint32_t)(int32_t)i * 0x15u, base + (uint32_t)(int32_t)j * 0x15u);
        }
    }
    swap_records_e65d8(base + (uint32_t)(int32_t)i * 0x15u, base + (uint32_t)(int32_t)lo * 0x15u);
    if (temp != 0)
        guest_fn_cc768(temp);
    return (uint32_t)(int32_t)i;
}

/* 0xe67a0, 93 bytes. Quicksort driver: partition [lo,hi] with e6684, recurse on the left part and loop on the right. */
void quicksort_range_e67a0(ef_addr32 object, int16_t lo, int16_t hi, int16_t extra)
{
    while (lo < hi) {
        int16_t p = (int16_t)guest_fn_e6684_x(object, (int32_t)lo, (int32_t)hi, (int32_t)extra);

        quicksort_range_e67a0(object, lo, (int16_t)(p - 1), extra);
        lo = (int16_t)(p + 1);
    }
}

/* Swap n bytes at offset between two records. */
static void swap_u8(ef_addr32 a, ef_addr32 b, uint32_t offset)
{
    uint8_t t = EF_U8(a + offset);

    EF_U8(a + offset) = EF_U8(b + offset);
    EF_U8(b + offset) = t;
}

static void swap_u16(ef_addr32 a, ef_addr32 b, uint32_t offset)
{
    uint16_t t = EF_U16(a + offset);

    EF_U16(a + offset) = EF_U16(b + offset);
    EF_U16(b + offset) = t;
}

/* 0xe65d8, 169 bytes. Exchange the fields of two 0x15-byte records. */
void swap_records_e65d8(ef_addr32 a, ef_addr32 b)
{
    swap_u8(a, b, 0);
    swap_u8(a, b, 5);
    swap_u8(a, b, 6);
    swap_u16(a, b, 7);
    swap_u16(a, b, 9);
    swap_u16(a, b, 0xb);
    swap_u16(a, b, 0xd);
    swap_u16(a, b, 0xf);
    swap_u16(a, b, 0x11);
    swap_u8(a, b, 0x13);
    swap_u8(a, b, 0x14);
    {
        uint32_t t = EF_U32(a + 1u);

        EF_U32(a + 1u) = EF_U32(b + 1u);
        EF_U32(b + 1u) = t;
    }
}
