/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Conversion specifications of printf and scanf. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xed3b4, 307 bytes. Parse flags (ed4e7), width ('*' or digits), precision ('.' then '*' or digits) and size modifier (N F L h l w) into the spec record; returns the advanced format pointer. */
ef_addr32 parse_output_spec_ed3b4(ef_addr32 fmt, ef_addr32 va_ptr, ef_addr32 spec)
{
    uint8_t c;

    EF_U8(spec + 0x17u) = 0;
    EF_U8(spec + 0x16u) = 0x20;
    fmt = guest_fn_ed4e7_x(fmt, spec);
    EF_U32(spec + 4u) = 0;
    c = EF_U8(fmt);
    if (c >= 0x30 && c <= 0x39) {
        do {
            EF_U32(spec + 4u) = EF_U32(spec + 4u) * 10u + EF_U8(fmt) - 0x30u;
            fmt++;
            c = EF_U8(fmt);
        } while (c >= 0x30 && c <= 0x39);
    } else if (EF_U8(fmt) == 0x2a) {
        uint32_t arg;

        EF_U32(va_ptr) = EF_U32(va_ptr) + 4u;
        arg = EF_U32(EF_U32(va_ptr) - 4u);
        EF_U32(spec + 4u) = arg;
        if ((int32_t)arg < 0) {
            EF_U8(spec + 0x14u) = (uint8_t)(EF_U8(spec + 0x14u) | 8u);
            EF_U32(spec + 4u) = 0u - arg;
        }
        fmt++;
    }
    EF_U32(spec + 8u) = 0xffffffffu;
    if (EF_U8(fmt) == 0x2e) {
        fmt++;
        EF_U32(spec + 8u) = 0;
        if (EF_U8(fmt) == 0x2a) {
            uint32_t arg;

            EF_U32(va_ptr) = EF_U32(va_ptr) + 4u;
            arg = EF_U32(EF_U32(va_ptr) - 4u);
            EF_U32(spec + 8u) = arg;
            if ((int32_t)arg < 0)
                EF_U32(spec + 8u) = 0xffffffffu;
            fmt++;
        } else {
            for (;;) {
                c = EF_U8(fmt);
                if (c < 0x30 || c > 0x39)
                    break;
                EF_U32(spec + 8u) = EF_U32(spec + 8u) * 10u + EF_U8(fmt) - 0x30u;
                fmt++;
            }
        }
    }
    c = EF_U8(fmt);
    if (c == 0x4e || c == 0x4c) {
        EF_U8(spec + 0x14u) = (uint8_t)(EF_U8(spec + 0x14u) | 0x40u);
        fmt++;
    } else if (c == 0x46) {
        EF_U8(spec + 0x14u) = (uint8_t)(EF_U8(spec + 0x14u) | 0x80u);
        fmt++;
    } else if (c == 0x68) {
        EF_U8(spec + 0x14u) = (uint8_t)(EF_U8(spec + 0x14u) | 0x10u);
        fmt++;
    } else if (c == 0x6c || c == 0x77) {
        EF_U8(spec + 0x14u) = (uint8_t)(EF_U8(spec + 0x14u) | 0x20u);
        fmt++;
    }
    return fmt;
}

/* 0x1086f4, 217 bytes. Parse the width and size modifiers of a printf conversion ('*', digits, N/F, h/l/w/L) into the spec record; returns the advanced format pointer. */
ef_addr32 parse_format_modifiers_1086f4(ef_addr32 fmt, ef_addr32 spec)
{
    uint8_t flags;
    uint8_t c;

    flags = (uint8_t)((EF_U8(spec + 0x10u) | 1u) & 3u);
    EF_U32(spec + 0xcu) = 0xffffffffu;
    EF_U8(spec + 0x10u) = flags;
    if (EF_U8(fmt) == 0x2a) {
        EF_U8(spec + 0x10u) = (uint8_t)(EF_U8(spec + 0x10u) & 0xfeu);
        fmt++;
    }
    c = EF_U8(fmt);
    if (EF_U8(0x00195af0u + (uint8_t)(c + 1u)) & 0x20u) {
        uint32_t n = 0;
        do {
            n = n * 10u + c - 0x30u;
            fmt++;
            c = EF_U8(fmt);
        } while (EF_U8(0x00195af0u + (uint8_t)(c + 1u)) & 0x20u);
        EF_U32(spec + 0xcu) = n;
    }
    c = EF_U8(fmt);
    if (c == 0x4e) {
        EF_U8(spec + 0x10u) = (uint8_t)(EF_U8(spec + 0x10u) | 8u);
        fmt++;
    } else if (c == 0x46) {
        EF_U8(spec + 0x10u) = (uint8_t)(EF_U8(spec + 0x10u) | 4u);
        fmt++;
    }
    c = EF_U8(fmt);
    if (c == 0x68) {
        EF_U8(spec + 0x10u) = (uint8_t)(EF_U8(spec + 0x10u) | 0x10u);
        fmt++;
    } else if (c == 0x6c || c == 0x77) {
        EF_U8(spec + 0x10u) = (uint8_t)(EF_U8(spec + 0x10u) | 0x20u);
        fmt++;
    } else if (c == 0x4c) {
        EF_U8(spec + 0x10u) = (uint8_t)(EF_U8(spec + 0x10u) | 0x40u);
        fmt++;
    }
    return fmt;
}

/* 0xed4e7, 91 bytes. Parse the printf flag characters '-', '#', '+', ' ' and '0' into spec+0x14 / spec+0x16; returns the pointer after the flags. */
ef_addr32 parse_output_flags_ed4e7(ef_addr32 fmt, ef_addr32 spec)
{
    EF_U8(spec + 0x14u) = 0;
    for (;;) {
        uint8_t c = EF_U8(fmt);

        if (c == 0x2d) {
            EF_U8(spec + 0x14u) = (uint8_t)(EF_U8(spec + 0x14u) | 8u);
        } else if (c == 0x23) {
            EF_U8(spec + 0x14u) = (uint8_t)(EF_U8(spec + 0x14u) | 1u);
        } else if (c == 0x2b) {
            EF_U8(spec + 0x14u) = (uint8_t)((EF_U8(spec + 0x14u) | 4u) & 0xfdu);
        } else if (c == 0x20) {
            if ((EF_U8(spec + 0x14u) & 4u) == 0)
                EF_U8(spec + 0x14u) = (uint8_t)(EF_U8(spec + 0x14u) | 2u);
        } else if (c == 0x30) {
            EF_U8(spec + 0x16u) = c;
        } else {
            return fmt;
        }
        fmt++;
    }
}

/* 0xed4e7, 91 bytes. Parse printf flag characters into the spec at EDX (+0x14 flags, +0x16 fill); return the pointer past them. */
ef_addr32 parse_format_flags(ef_addr32 text, ef_addr32 spec)
{
    EF_U8(spec + 0x14u) = 0;
    for (;;) {
        uint8_t c = EF_U8(text);
        if (c == 0x2d) {
            EF_U8(spec + 0x14u) |= 8;
        } else if (c == 0x23) {
            EF_U8(spec + 0x14u) |= 1;
        } else if (c == 0x2b) {
            EF_U8(spec + 0x14u) = (uint8_t)((EF_U8(spec + 0x14u) | 4u) & 0xfdu);
        } else if (c == 0x20) {
            if (!(EF_U8(spec + 0x14u) & 4u))
                EF_U8(spec + 0x14u) |= 2;
        } else if (c == 0x30) {
            EF_U8(spec + 0x16u) = c;
        } else {
            return text;
        }
        ++text;
    }
}
