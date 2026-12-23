/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Broken-down time and the time zone rules of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xf9d98, 51 bytes. Write a value (0..99) as two ASCII digits at buffer[pos]. */
void put_two_digits_f9d98(int32_t value, uint32_t pos, ef_addr32 buffer)
{
    EF_U8(buffer + pos) = (uint8_t)(value / 10 + 0x30);
    EF_U8(buffer + pos + 1u) = (uint8_t)(value % 10 + 0x30);
}

/* 0xf9dcb, 233 bytes. asctime: format a broken-down time record into "Www Mmm dd hh:mm:ss yyyy\n"; returns the buffer. */
ef_addr32 format_time_f9dcb(ef_addr32 tm, ef_addr32 out)
{
    uint32_t wday = EF_U32(tm + 0x18u);
    uint32_t mon = EF_U32(tm + 0x10u);
    int32_t year = EF_S32(tm + 0x14u);

    EF_U8(out) = EF_U8(0x00195c40u + wday);
    EF_U8(out + 1u) = EF_U8(0x00195c47u + wday);
    EF_U8(out + 2u) = EF_U8(0x00195c4eu + wday);
    EF_U8(out + 3u) = 0x20;
    EF_U8(out + 4u) = EF_U8(0x00195c1cu + mon);
    EF_U8(out + 5u) = EF_U8(0x00195c28u + mon);
    EF_U8(out + 6u) = EF_U8(0x00195c34u + mon);
    EF_U8(out + 7u) = 0x20;
    put_two_digits_f9d98(EF_S32(tm + 0xcu), 8, out);
    if (EF_U8(out + 8u) == 0x30)
        EF_U8(out + 8u) = 0x20;
    EF_U8(out + 0xau) = 0x20;
    put_two_digits_f9d98(EF_S32(tm + 8u), 0xb, out);
    EF_U8(out + 0xdu) = 0x3a;
    put_two_digits_f9d98(EF_S32(tm + 4u), 0xe, out);
    EF_U8(out + 0x10u) = 0x3a;
    put_two_digits_f9d98(EF_S32(tm), 0x11, out);
    EF_U8(out + 0x13u) = 0x20;
    put_two_digits_f9d98(year / 100 + 0x13, 0x14, out);
    put_two_digits_f9d98(year % 100, 0x16, out);
    EF_U8(out + 0x18u) = 0xa;
    EF_U8(out + 0x19u) = 0;
    return out;
}

/* 0x10ec62, 277 bytes. Break a day count and seconds-of-day (minus a zone offset) into a broken-down time record: +0 sec, +4 min, +8 hour, +0xc day of month, +0x10 month, +0x14 year (from 1900), +0x18 weekday, +0x1c day of year; returns the record. */
ef_addr32 break_down_time_10ec62(uint32_t days, uint32_t secs, int32_t offset, ef_addr32 tm)
{
    uint32_t rem;
    uint32_t year;
    uint32_t yday;
    uint32_t year_len;
    uint32_t month;
    ef_addr32 table;

    if (secs < 0xa8c0u && offset > 0) {
        secs = secs + 0x15180u - (uint32_t)offset;
        days = days + secs / 0x15180u - 1u;
    } else {
        secs = secs - (uint32_t)offset;
        days = days + secs / 0x15180u;
    }
    rem = secs % 0x15180u;
    EF_U32(tm + 8u) = rem / 0xe10u;
    rem %= 0xe10u;
    EF_U32(tm + 4u) = rem / 0x3cu;
    EF_U32(tm) = rem % 0x3cu;

    year = days / 0x16eu;
    yday = days - year * 0x16du;
    if (year > 0)
        yday -= (year - 1u) >> 2;
    year_len = is_leap_year(year + 0x76cu) + 0x16du;
    /* ORIGINAL BUG: the year length is not recomputed as the year advances. */
    while (yday >= year_len) {
        year++;
        yday -= year_len;
    }
    EF_U32(tm + 0x1cu) = yday;
    EF_U32(tm + 0x14u) = year;
    table = 0x00195cb0u;
    if (is_leap_year(year + 0x76cu) != 0)
        table = 0x00195ccau;
    month = yday / 0x1fu;
    if (yday >= EF_U16(table + month * 2u + 2u))
        month++;
    EF_U32(tm + 0x10u) = month;
    EF_U32(tm + 0xcu) = yday - (uint32_t)EF_S16(table + month * 2u) + 1u;
    EF_U32(tm + 0x18u) = (days + 1u) % 7u;
    return tm;
}

/* 0x10eda1. Load TZ when set. An omitted daylight offset defaults to
 * one hour ahead of standard time. Missing rules retain their old values. */
void initialize_time_zone_10eda1(void)
{
    ef_addr32 text = getenv_9c858(ef_guest_address(&g_time_zone_environment_key));
    uint32_t daylight_offset;

    if (text == 0u)
        return;

    g_time_zone_has_daylight = 0u;
    text = parse_time_string_10edda(text, ef_guest_address(&g_time_zone_standard_name),
                                    ef_guest_address(&g_time_zone_standard_offset));
    if (EF_U8(text) == 0u) {
        g_time_zone_daylight_name = 0;
        return;
    }

    g_time_zone_has_daylight = 1u;
    daylight_offset = g_time_zone_standard_offset - 3600u;
    text = parse_time_string_10edda(text, ef_guest_address(&g_time_zone_daylight_name),
                                    ef_guest_address(&daylight_offset));
    g_time_zone_daylight_shift = g_time_zone_standard_offset - daylight_offset;

    if (EF_U8(text) == ',')
        text = parse_tz_rule_10eef0(text + 1u, ef_guest_address(&g_time_zone_daylight_start));
    if (EF_U8(text) == ',')
        parse_tz_rule_10eef0(text + 1u, ef_guest_address(&g_time_zone_daylight_end));
}

/* 0x10eef0, 242 bytes. Parse a TZ rule ("Jn", "n" or "Mm.w.d", optionally "/h:m:s") into the record at out; returns the text position after the rule. Fields: +0 seconds, +4 minutes, +8 hours (default 2), +0xc week, +0x10 month-1, +0x18 weekday, +0x1c day of year, +0x20 kind (1 = J, -1 = plain day, 0 = M). */
ef_addr32 parse_tz_rule_10eef0(ef_addr32 text, ef_addr32 out)
{
    uint32_t tmp;
    uint32_t hms[3];
    int32_t kind = -1;
    ef_addr32 p = text;

    if (EF_U8(p) == 0x4a) {
        kind = 1;
        p += 1u;
    }
    if (EF_U8(p) == 0x4d) {
        p++;
        kind = 0;
    }
    EF_S32(out + 0x20u) = kind;
    p = parse_decimal(p, (uint32_t)(uintptr_t)&tmp);
    if (kind != 0) {
        EF_U32(out + 0x1cu) = tmp;
    } else {
        EF_U32(out + 0x10u) = tmp - 1u;
        if (EF_U8(p) == 0x2e) {
            p = parse_decimal(p + 1u, (uint32_t)(uintptr_t)&tmp);
            EF_U32(out + 0xcu) = tmp;
            if (EF_U8(p) == 0x2e) {
                p = parse_decimal(p + 1u, (uint32_t)(uintptr_t)&tmp);
                EF_U32(out + 0x18u) = tmp;
            }
        }
        EF_U32(out + 0x1cu) = 0;
    }
    hms[0] = 0;
    hms[1] = 0;
    hms[2] = 2;
    if (EF_U8(p) == 0x2f) {
        p = parse_decimal(p + 1u, (uint32_t)(uintptr_t)&hms[2]);
        if (EF_U8(p) == 0x3a) {
            p = parse_decimal(p + 1u, (uint32_t)(uintptr_t)&hms[1]);
            if (EF_U8(p) == 0x3a)
                p = parse_decimal(p + 1u, (uint32_t)(uintptr_t)&hms[0]);
        }
    }
    EF_U32(out) = hms[0];
    EF_U32(out + 4u) = hms[1];
    EF_U32(out + 8u) = hms[2];
    return p;
}

/* 0xf9d98, 51 bytes. Store the two decimal digits of EAX at EBX+EDX. */
void store_two_digits(int32_t value, ef_addr32 base, int32_t offset)
{
    int32_t tens = value / 10;
    int32_t ones = value % 10;
    EF_U8(base + (uint32_t)offset) = (uint8_t)(tens + 0x30);
    EF_U8(base + (uint32_t)offset + 1u) = (uint8_t)(ones + 0x30);
}
