/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Strings, the environment and the binary search of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9c858, 90 bytes. getenv: search the environment table at [0x160a18] (null terminated array of "NAME=value" strings) for NAME, ignoring case; returns the address of the value or 0. */
ef_addr32 getenv_9c858(ef_addr32 name)
{
    uint32_t env = g_environ;
    uint32_t len = 0u;
    uint32_t entry;
    if (env == 0u || name == 0u)
        return 0u;
    while (EF_U8(name + len) != 0u)
        len++;
    for (entry = EF_U32(env); entry != 0u; entry = EF_U32(env)) {
        if (compare_nocase_eb374(entry, name, (int32_t)len) == 0 && EF_U8(entry + len) == 0x3du)
            return entry + len + 1u;
        env += 4u;
    }
    return 0u;
}

/* 0x9ca57, 55 bytes. strcat: append the string SRC to DST; returns DST. */
ef_addr32 strcat_9ca57(ef_addr32 dst, ef_addr32 src)
{
    uint32_t d = dst;
    uint8_t c;
    while (EF_U8(d) != 0u)
        d++;
    do {
        c = EF_U8(src);
        EF_U8(d) = c;
        src++;
        d++;
    } while (c != 0u);
    return dst;
}

/* 0xe7d27, 194 bytes. strstr(HAY = EAX, NEEDLE = EDX): the first occurrence of NEEDLE in HAY, or 0. An empty needle returns HAY; a one-character needle is a plain character scan (the terminator never matches). */
uint32_t strstr_e7d27(uint32_t hay, uint32_t needle)
{
    uint32_t n, end, p, i;
    uint8_t c0 = EF_U8(needle);
    if (c0 == 0u)
        return hay;
    if (EF_U8(needle + 1u) == 0u) {
        for (p = hay;; p++) {
            uint8_t c = EF_U8(p);
            if (c == c0)
                return p;
            if (c == 0u)
                return 0u;
        }
    }
    for (end = hay; EF_U8(end) != 0u; end++)
        ;
    for (n = 0; EF_U8(needle + n) != 0u; n++)
        ;
    p = hay;
    for (;;) {
        uint32_t left = end - p;
        if ((int32_t)left < (int32_t)n)
            return 0u;
        for (i = 0; i < left && EF_U8(p + i) != c0; i++)
            ;
        if (i >= left)
            return 0u;
        p += i;
        for (i = 0; i < n && EF_U8(p + i) == EF_U8(needle + i); i++)
            ;
        if (i == n)
            return p;
        p++;
    }
}

/* 0xed542, 36 bytes. Length of the string at SEG:OFFSET (the selector SEG is ignored in the flat model), limited to MAX: counts characters until a zero byte or MAX is reached. */
uint32_t strnlen_far_ed542(uint32_t offset, uint32_t seg, uint32_t max)
{
    uint32_t n = 0u;
    (void)seg;
    for (;;) {
        uint8_t c = EF_U8(offset + n);
        if (c == 0u)
            break;
        if (n == max)
            break;
        n++;
    }
    return n;
}

/* 0xed566, 35 bytes. Wide-character counterpart of 0xed542: length in 16-bit units of the string at SEG:OFFSET (selector ignored in the flat model), stopping at a zero word or when MAX is reached. Parameters in the order offset (EAX), seg (EDX), max (EBX). */
uint32_t wcsnlen_far_ed566(uint32_t offset, uint32_t seg, uint32_t max)
{
	uint32_t n = 0u;
	(void)seg;
	for (;;) {
		if (EF_U16(offset) == 0u)
			break;
		offset += 2u;
		if (n == max)
			break;
		n++;
	}
	return n;
}

/* 0xfc354, 69 bytes. strdup: allocate strlen+1 bytes through 0xfc795 and copy the string including the NUL; returns 0 if allocation fails. */
ef_addr32 strdup_fc354(ef_addr32 s)
{
    uint32_t len = 0;
    ef_addr32 p;
    uint32_t i;
    while (EF_U8(s + len) != 0) {
        len++;
    }
    len++;
    p = allocate_heap_fc795(len);
    if (p != 0) {
        for (i = 0; i < len; i++) {
            EF_U8(p + i) = EF_U8(s + i);
        }
    }
    return p;
}

/* 0x10d9e3, 107 bytes. bsearch: find KEY in the sorted array BASE of N elements of SIZE bytes using the comparison callback CMP (stack argument, EAX/EDX = key and element pointers, result sign in EAX). Returns the matching element or 0. */
uint32_t bsearch_10d9e3(uint32_t key, uint32_t base, uint32_t n, uint32_t size, uint32_t cmp)
{
    uint32_t lo, hi, mid;
    int32_t r;
    if (n == 0u)
        return 0u;
    lo = base;
    hi = base + (n - 1u) * size;
    while (lo < hi) {
        mid = lo + (((hi - lo) / size) >> 1) * size;
        r = (int32_t)guest_callptr_eaxedx_ret_x(cmp, key, mid);
        if (r == 0)
            return mid;
        if (r < 0)
            hi = mid;
        else
            lo = mid + size;
    }
    if (lo == hi && (int32_t)guest_callptr_eaxedx_ret_x(cmp, key, lo) == 0)
        return lo;
    return 0u;
}

/* 0xe5c03, 41 bytes. strncmp. */
int32_t compare_strings_e5c03(ef_addr32 a, ef_addr32 b, uint32_t count)
{
    while (count != 0) {
        uint8_t ca = EF_U8(a);
        uint8_t cb = EF_U8(b);

        if (ca != cb)
            return (int32_t)((uint32_t)ca - (uint32_t)cb);
        if (EF_U8(a) == 0)
            return 0;
        a++;
        b++;
        count--;
    }
    return 0;
}

/* 0xeb374, 87 bytes. Case-insensitive compare of up to n bytes. */
int32_t compare_nocase_eb374(ef_addr32 a, ef_addr32 b, int32_t count)
{
    while (count != 0) {
        uint8_t ca = EF_U8(a);
        uint8_t cb = EF_U8(b);

        if (ca >= 0x41 && ca <= 0x5a)
            ca = (uint8_t)(ca + 0x20);
        if (cb >= 0x41 && cb <= 0x5a)
            cb = (uint8_t)(cb + 0x20);
        if (ca != cb)
            return (int32_t)ca - (int32_t)cb;
        if (cb == 0)
            return 0;
        a++;
        b++;
        count--;
    }
    return 0;
}

/* 0x10d1b5, 37 bytes. strncpy with NUL padding; returns the destination. */
ef_addr32 copy_padded(ef_addr32 destination, ef_addr32 source, uint32_t count)
{
    ef_addr32 start = destination;
    while (count != 0) {
        uint8_t c = EF_U8(source);
        if (c == 0)
            break;
        ++source;
        --count;
        EF_U8(destination) = c;
        ++destination;
    }
    while (count != 0) {
        --count;
        EF_U8(destination) = 0;
        ++destination;
    }
    return start;
}

/* 0x10d1da, 26 bytes. verified: diff+capture+replays. Last byte match includes the terminator. */
ef_addr32 find_last_char(ef_addr32 text, uint8_t ch)
{
    ef_addr32 found = 0;
    uint8_t c;
    do {
        if (ch == EF_U8(text))
            found = text;
        c = EF_U8(text);
        ++text;
    } while (c != 0);
    return found;
}

/* 0xe7cd0, 28 bytes. Append a fixed string and then second to first. */
void append_two_e7cd0(ef_addr32 first, ef_addr32 second)
{
    guest_fn_9ca57(first, 0x00190c4cu);
    guest_fn_9ca57(first, second);
}

/* 0xa4380, 161 bytes. strcmp: 0, -1 or 1. */
int32_t guest_strcmp(ef_addr32 first, ef_addr32 second)
{
    if (first == second)
        return 0;
    for (;;) {
        uint8_t a = EF_U8(first);
        uint8_t b = EF_U8(second);
        if (a != b)
            return a < b ? -1 : 1;
        if (a == 0)
            return 0;
        ++first;
        ++second;
    }
}

/* 0xa4421, 31 bytes. Uppercase ASCII a..z in place; returns the pointer. */
ef_addr32 uppercase_string(ef_addr32 text)
{
    ef_addr32 p = text;
    while (EF_U8(p) != 0) {
        uint8_t c = EF_U8(p);
        if ((uint8_t)(c - 0x61u) <= 0x19u)
            EF_U8(p) = (uint8_t)(c - 0x20u);
        ++p;
    }
    return text;
}

/* 0xb1b8b, 25 bytes. strlen over guest memory (repnz scasb, ES=DS). */
uint32_t strlen_ds(ef_addr32 s)
{
    uint32_t n = 0;

    while (EF_U8(s + n) != 0)
        n++;
    return n;
}

/* 0xed115, 30 bytes. memcmp of EBX bytes at EAX and EDX: 0, -1 or 1 (unsigned). */
int32_t guest_memcmp(ef_addr32 first, ef_addr32 second, uint32_t count)
{
    while (count != 0) {
        uint8_t a = EF_U8(first);
        uint8_t b = EF_U8(second);
        if (a != b)
            return a < b ? -1 : 1;
        ++first;
        ++second;
        --count;
    }
    return 0;
}

/* 0xedb15, 24 bytes. Uppercase the string at EAX in place. */
void uppercase_string_edb15(ef_addr32 text)
{
    while (EF_U8(text) != 0) {
        EF_U8(text) = (uint8_t)to_upper_ascii(EF_U8(text));
        ++text;
    }
}
