/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Calendar and clock time of the C library. */

#include <string.h>
#include "ef_abi.h"
#include "ef_dos_calls.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa4574, 45 bytes. Get the current time as seconds (0xf118d over the broken-down time from 0xf10ca, whose first field is bumped when the fraction returned is 500 or more) and store it at OUT (EDX) when non-null. */
uint32_t get_time_seconds_a4574(ef_addr32 out)
{
    uint32_t tm[9];
    uint32_t t = (uint32_t)(uintptr_t)tm;
    uint32_t r;
    memset(tm, 0, sizeof(tm));
    if ((int32_t)dos_get_time_f10ca(t) >= 0x1f4)
        tm[0]++;
    r = mktime_f118d(t);
    if (out != 0u)
        EF_U32(out) = r;
    return r;
}

/* 0xa45e4, 16 bytes. Store the stack argument VALUE into the code-patch dword at 0xa45a4 (stdcall-style frame, ret 4). */
void set_patch_dword_a45e4(uint32_t value)
{
    EF_U32(0x000a45a4u) = value;
}

/* 0xf10ca, 195 bytes. Fill the broken-down time record TM (EAX) from DOS: dwords +0 seconds, +4 minutes, +8 hours, +0xc day, +0x10 month - 1, +0x14 year - 1900, +0x20 = -1 (DST unknown). The date (INT 21h/2Ah) is read before and after the time (2Ch); when the day rolled over meanwhile and the hour is not 23, the later date is used. Returns the hundredths of a second times 10. */
uint32_t dos_get_time_f10ca(uint32_t tm)
{
    uint32_t r[7];
    uint32_t d0, d1, t;
    run_dos_int_ex(0x21u, 0x2a00u, 0u, 0u, 0u, r);
    d0 = ((((r[2] & 0xffffu) - 0x76cu) & 0xffu) << 16) | (((r[0] & 0xffu)) << 24) | (r[3] & 0xffffu);
    EF_U32(tm + 0x14u) = (d0 >> 16) & 0xffu;
    EF_U32(tm + 0x10u) = ((d0 >> 8) & 0xffu) - 1u;
    EF_U32(tm + 0xcu) = d0 & 0xffu;
    run_dos_int_ex(0x21u, 0x2c00u, 0u, 0u, 0u, r);
    t = ((r[2] & 0xffffu) << 16) | (r[3] & 0xffffu);
    EF_U32(tm + 8u) = t >> 24;
    EF_U32(tm + 4u) = (t >> 16) & 0xffu;
    EF_U32(tm) = (t >> 8) & 0xffu;
    run_dos_int_ex(0x21u, 0x2a00u, 0u, 0u, 0u, r);
    d1 = ((((r[2] & 0xffffu) - 0x76cu) & 0xffu) << 16) | (((r[0] & 0xffu)) << 24) | (r[3] & 0xffffu);
    if ((d1 & 0xffu) != (d0 & 0xffu) && EF_U32(tm + 8u) != 0x17u) {
        EF_U32(tm + 0x14u) = (d1 >> 16) & 0xffu;
        EF_U32(tm + 0x10u) = ((d1 >> 8) & 0xffu) - 1u;
        EF_U32(tm + 0xcu) = d1 & 0xffu;
    }
    EF_U32(tm + 0x20u) = 0xffffffffu;
    return (t & 0xffu) * 10u;
}

/* 0xf118d, 340 bytes. mktime: convert the broken-down time at TM (EAX; sec, min, hour, mday, mon, year since 1900 at +0..+0x14, isdst at +0x20) to seconds since 1970. The month is normalised into the year (tables 0x195cb0 and 0x195cca for leap years), the day count and the seconds of the day are built, the structure is normalised (0x10ec62), the zone offset dword 0x17d554 is added (0x10eda1 sets it up, 0x10e97f resolves a negative isdst) and the daylight saving shift dword 0x17d558 is removed when isdst is positive; returns -1 when the date is before the epoch or out of range. */
uint32_t mktime_f118d(ef_addr32 tm)
{
    int32_t mon = (int32_t)EF_U32(tm + 0x10u);
    int32_t year = (int32_t)EF_U32(tm + 0x14u);
    int32_t r = mon % 12;
    int32_t days;
    int32_t secs;
    uint32_t tbl = 0x00195cb0u;
    int32_t y;
    if (year < (int32_t)0xf4fb7ea1u)
        return 0xffffffffu;
    year += mon / 12;
    while (r < 0) {
        year--;
        r += 12;
    }
    if (year < 0)
        return 0xffffffffu;
    if (is_leap_year(year + 0x76c) != 0u)
        tbl = 0x00195ccau;
    y = year;
    days = (int32_t)EF_U32(tm + 0xcu) + (int32_t)(int16_t)EF_U16(tbl + (uint32_t)r * 2u) + 365 * y + ((y + 3) >> 2) - 1;
    if (year != 0)
        days--;
    secs = (int32_t)EF_U32(tm) + ((int32_t)EF_U32(tm + 4u) + (int32_t)EF_U32(tm + 8u) * 60) * 60;
    while (secs < 0) {
        days--;
        secs += 0x15180;
    }
    (void)break_down_time_10ec62((uint32_t)days, (uint32_t)secs, 0, tm);
    initialize_time_zone_10eda1();
    secs += (int32_t)g_time_zone_standard_offset;
    if ((int32_t)EF_U32(tm + 0x20u) < 0)
        guest_fn_10e97f_x(tm);
    if ((int32_t)EF_U32(tm + 0x20u) > 0)
        secs -= (int32_t)g_time_zone_daylight_shift;
    while (secs < 0) {
        days--;
        secs += 0x15180;
    }
    if (days < 0x63de)
        return 0xffffffffu;
    if (days == 0x63de) {
        secs -= 0x15180;
        if ((int32_t)g_time_zone_standard_offset <= 0 || secs < 0)
            return 0xffffffffu;
        return (uint32_t)secs;
    }
    return (uint32_t)(secs + (days - 0x63df) * 0x15180);
}

/* 0x10e872, 229 bytes. Day-of-year index of a calendar slot: for the record at P (EAX; +0x10 month, +0xc week-of-month, +0x18 weekday, +0x1c day-of-year, +0x20 mode) and the year offset YEAR (EDX). Mode 0 builds the first of the month with 0xf118d, counts the days in the month from the leap or normal month tables and returns week*7 + first-day-of-year + weekday offset; mode 1 returns +0x1c minus one; otherwise +0x1c. */
int32_t calendar_day_index_10e872(ef_addr32 p, int32_t year)
{
	uint32_t tm[9];
	int32_t month_days, rem, week, base;
	ef_addr32 mon;
	if (EF_U32(p + 0x20u) != 0u) {
		if (EF_U32(p + 0x20u) == 1u)
			return (int32_t)EF_U32(p + 0x1cu) - 1;
		return (int32_t)EF_U32(p + 0x1cu);
	}
	mon = EF_U32(p + 0x10u);
	if (is_leap_year(year + 0x76c) != 0u)
		month_days = (int32_t)EF_S16(0x195cc8u + mon * 2u + 4u) - (int32_t)EF_S16(0x195cc8u + mon * 2u + 2u);
	else
		month_days = (int32_t)EF_S16(0x195caeu + mon * 2u + 4u) - (int32_t)EF_S16(0x195caeu + mon * 2u + 2u);
	memset(tm, 0, sizeof(tm));
	tm[3] = 1u;
	tm[4] = mon;
	tm[5] = (uint32_t)year;
	mktime_f118d((uint32_t)(uintptr_t)tm);
	rem = ((int32_t)EF_U32(p + 0x18u) - (int32_t)tm[6] + 7) % 7;
	if (EF_U32(p + 0xcu) == 5u) {
		if (rem + 1 + 28 <= month_days)
			week = 4;
		else
			week = (int32_t)EF_U32(p + 0xcu) - 2;
	} else {
		week = (int32_t)EF_U32(p + 0xcu) - 1;
	}
	base = (int32_t)tm[7] + rem;
	return week * 7 + base;
}

/* 0x10edda, 278 bytes. Parse a "[:]text[+-]H:M:S" time string: copies the leading text (max 30 chars) to buf and stores the signed seconds to *out. Returns the end pointer. */
ef_addr32 parse_time_string_10edda(ef_addr32 str, ef_addr32 buf, ef_addr32 out)
{
	ef_addr32 p = str;
	ef_addr32 start;
	uint8_t term;
	int32_t len;
	int32_t neg = 0;
	int32_t slot[3];

	if (EF_U8(p) == 0x3a) {
		p++;
	}
	start = p;
	for (;;) {
		term = EF_U8(p);
		if (term == 0 || term == 0x2c || term == 0x2d || term == 0x2b) {
			break;
		}
		if (term >= 0x30 && term <= 0x39) {
			break;
		}
		p++;
	}
	len = (int32_t)(p - start);
	if (len > 0x1e) {
		len = 0x1e;
	}
	memcpy(ef_guest_memory_ptr(buf), ef_guest_memory_ptr(start), (size_t)len);
	EF_U8(buf + (uint32_t)len) = 0;
	if (term == 0x2d) {
		neg = 1;
		p++;
	} else if (term == 0x2b) {
		p++;
	}
	if (EF_U8(p) >= 0x30 && EF_U8(p) <= 0x39) {
		uint8_t sep;
		int32_t v;

		slot[0] = 0;
		slot[1] = 0;
		slot[2] = 0;
		p = parse_decimal(p, ef_guest_address(&slot[2]));
		sep = EF_U8(p);
		if (sep == 0x3a) {
			p = parse_decimal(p + 1, ef_guest_address(&slot[1]));
			if (EF_U8(p) == sep) {
				p = parse_decimal(p + 1, ef_guest_address(&slot[0]));
			}
		}
		v = (slot[1] + slot[2] * 60) * 60 + slot[0];
		EF_S32(out) = v;
		if (neg) {
			EF_S32(out) = -v;
		}
	}
	return p;
}

/* 0x1100d2, 81 bytes. localtime: break the time_t at TIMEP (EAX) into TM (EDX) relative to the epoch day 0x63df using the zone offset dword 0x17d554 (0x10eda1 sets the zone up), and again with the daylight saving shift dword 0x17d558 removed when 0x10e97f reports daylight time for the result. Returns TM. */
ef_addr32 localtime_1100d2(ef_addr32 timep, ef_addr32 tm)
{
    uint32_t secs;
    initialize_time_zone_10eda1();
    secs = EF_U32(timep);
    (void)break_down_time_10ec62(0x63dfu, secs, (int32_t)g_time_zone_standard_offset, tm);
    if (guest_fn_10e97f_ret_x(tm) != 0u)
        (void)break_down_time_10ec62(0x63dfu, secs, (int32_t)(g_time_zone_standard_offset - g_time_zone_daylight_shift), tm);
    return tm;
}

/* 0x11004b, 91 bytes. DOS get-time call (int 21h, AH=2Ch) converted to hundredths of a second since midnight. */
uint32_t dos_time_hundredths_11004b(void)
{
    uint8_t regs[0x1c];

    regs[1] = 0x2c;
    guest_fn_11f287_x((uint32_t)(uintptr_t)regs, (uint32_t)(uintptr_t)regs);
    return ((((uint32_t)regs[9] * 60u + regs[8]) * 60u + regs[0xd]) * 100u) + regs[0xc];
}

/* 0xf9ecd, 5 bytes. ctime: localtime, then fall through into asctime
 * (0xf9ed2) with the record in EAX. */
ef_addr32 ctime_f9ecd(ef_addr32 time)
{
    return asctime_f9ed2(localtime_110123(time));
}

/* 0xf9ed2, 13 bytes. asctime: format TIME into the static buffer. */
ef_addr32 asctime_f9ed2(ef_addr32 time)
{
    return format_time_f9dcb(time, 0x00485f80u);
}
