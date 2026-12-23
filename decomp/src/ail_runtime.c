/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Start, trace and shutdown of the AIL sound library. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x101a90, 169 bytes. One-time runtime init guarded by the flag at 0x17d2cc: register the exit handler pair (0x101a90, 0x103d48) and mark eight 4-byte ranges (0x4dd620..0x4dd640) through 0x104908. */
void init_once_101a90(void)
{
    if (EF_U32(0x0017d2ccu) == 0u) {
        guest_fn_104840(0x00101a90u, 0x00103d48u);
        stack_range_104908(0x004dd624u, 4u);
        stack_range_104908(0x004dd628u, 4u);
        stack_range_104908(0x004dd620u, 4u);
        stack_range_104908(0x004dd62cu, 4u);
        stack_range_104908(0x004dd63cu, 4u);
        stack_range_104908(0x004dd638u, 4u);
        stack_range_104908(0x004dd640u, 4u);
        stack_range_104908(0x004dd630u, 4u);
        EF_U32(0x0017d2ccu) = 1u;
    }
}

/* 0x101ba8, 171 bytes. Write the status line to the stream 0x4dd620: with the mode word 0x4dd634 equal to 1 one formatted line from the values at 0x4dd62c/3c/38/40 (format 0x19378c), otherwise 14 blank lines (0x1937a8) followed by mode-1 more separators (0x1937ac). Always returns 1. */
uint32_t write_status_lines_101ba8(void)
{
    uint32_t value;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    uint32_t n;
    uint32_t i;
    guest_tail_110dcc(0u);
    value = EF_U32(0x004dd62cu);
    b = EF_U32(0x004dd63cu);
    c = EF_U32(0x004dd638u);
    d = EF_U32(0x004dd640u);
    guest_tail_110dd9(0u);
    if (g_ail_trace_mode == 1u) {
        stream_printf_bc400(g_ail_trace_stream, 0x0019378cu, value, b, c, d);
    } else {
        for (i = 0u; i < 14u; i++)
            stream_printf_bc400(g_ail_trace_stream, 0x001937a8u);
    }
    n = g_ail_trace_mode;
    for (i = 1u; i < n; i++) {
        stream_printf_bc400(g_ail_trace_stream, 0x001937acu);
        n = g_ail_trace_mode;
    }
    return 1u;
}

/* 0x101c54, 392 bytes. AIL trace setup. With AIL_DEBUG absent from the DOS
 * environment the default AIL settings are initialized (0x104580). Otherwise
 * the named file (mode "w+t") becomes the trace stream 0x4dd620: a header
 * (usage-script banner, version, start time) is written, the settings are
 * reset, the 100 Hz timer slot 0x4dd630 running 0x101b3c is claimed and
 * started, and "AIL_startup()" is logged with the trace mode word 0x4dd634
 * set to 1 around the status line. AIL_SYS_DEBUG selects flag 0x4dd628. */
void initialize_ail_trace_101c54(void)
{
    uint32_t debug_file;
    uint32_t stream;
    uint32_t now;
    uint32_t slot;
    init_once_101a90();
    EF_U32(0x004dd624u) = 0u;
    EF_U32(0x004dd628u) = 0u;
    debug_file = getenv_9c858(0x001937b0u);
    if (debug_file == 0u) {
        reset_settings_104580();
        return;
    }
    if (getenv_9c858(0x001937bcu) != 0u)
        EF_U32(0x004dd628u) = 1u;
    stream = run_if_available_bc36a(debug_file, 0x001937ccu);
    g_ail_trace_stream = stream;
    if (stream == 0u) {
        reset_settings_104580();
        return;
    }
    if (is_device_handle_1101be(EF_U32(stream + 0x10u)) != 0u)
        set_default_file_buffer_11159a(g_ail_trace_stream, 0u);
    get_time_seconds_a4574(ef_guest_address(&now));
    copy_string_9d749(0x004dd644u,
        asctime_f9ed2(localtime_110123((uint32_t)(uintptr_t)&now)));
    EF_U8(0x004dd65cu) = 0u;
    stream_printf_bc400(g_ail_trace_stream, 0x001937d0u);
    stream_printf_bc400(g_ail_trace_stream, 0x0019382cu, 0x00193824u);
    stream_printf_bc400(g_ail_trace_stream, 0x00193874u, 0x004dd644u);
    stream_printf_bc400(g_ail_trace_stream, 0x00193884u);
    reset_settings_104580();
    EF_U32(0x004dd62cu) = 0u;
    EF_U32(0x004dd63cu) = 0u;
    EF_U32(0x004dd638u) = 0u;
    slot = claim_table_slot_111365(0x00101b3cu);
    EF_U32(0x004dd640u) = 0u;
    EF_U32(0x004dd630u) = slot;
    set_rate_1114f7(slot, 100u);
    table_slot_1_to_2_11141f(EF_U32(0x004dd630u));
    EF_U32(0x004dd624u) = 1u;
    g_ail_trace_mode = 1u;
    write_status_lines_101ba8();
    g_ail_trace_mode = 0u;
    stream_printf_bc400(g_ail_trace_stream, 0x001938d8u);
}

/* 0x102028, 283 bytes. Traced lookup (cdecl, two stack arguments): calls 0x103f04 and, with tracing on (0x17d2c8 == 1), logs the request (format 0x1939e4) and then either the six fields of the found record (name at +0x80, the pointer, the signed words +0x100..+0x106; formats 0x193a00..0x193a50) or a failure line (0x193a60). Returns the record. */
uint32_t traced_lookup_102028(uint32_t p1, uint32_t p2)
{
    uint32_t r;
    uint32_t s;
    if (g_ail_trace_enabled == 1u)
        stream_printf_bc400(g_ail_trace_stream, 0x001939e4u, p1, p2);
    r = guest_fn_103f04_x(p1, p2);
    if (r != 0u) {
        if (g_ail_trace_enabled == 1u) {
            s = g_ail_trace_stream;
            stream_printf_bc400(s, 0x00193a00u, p1 + 0x80u);
            stream_printf_bc400(g_ail_trace_stream, 0x00193a10u, p1);
            stream_printf_bc400(g_ail_trace_stream, 0x00193a20u, (int32_t)(int16_t)EF_U16(p1 + 0x100u));
            stream_printf_bc400(g_ail_trace_stream, 0x00193a30u, (int32_t)(int16_t)EF_U16(p1 + 0x102u));
            stream_printf_bc400(g_ail_trace_stream, 0x00193a40u, (int32_t)(int16_t)EF_U16(p1 + 0x104u));
            stream_printf_bc400(g_ail_trace_stream, 0x00193a50u, (int32_t)(int16_t)EF_U16(p1 + 0x106u));
        }
        return r;
    }
    if (g_ail_trace_enabled == 1u)
        stream_printf_bc400(g_ail_trace_stream, 0x00193a60u, r);
    return r;
}

/* 0x103e0c, 79 bytes. cdecl (OBJ): one-shot guarded notification. When the guard dword 0x17d2d0 is clear, set it, take the handle from 0x101f70 (stored in 0x4dd7c8), send message 0x302 to OBJ (0x101f88), release the handle with 0x101f78 and clear the guard again. */
void send_guarded_message_103e0c(uint32_t obj)
{
    uint32_t h;
    if (EF_U32(0x0017d2d0u) != 0u)
        return;
    EF_U32(0x0017d2d0u) = 1u;
    h = tail_jump_101f70(0u); /* EAX is not set by the original; the callee ignores it */
    EF_U32(0x004dd7c8u) = h;
    guest_fn_101f88(obj, 0x302u, 0u, 0u);
    forward_to_1111e5_101f78(EF_U32(0x004dd7c8u));
    EF_U32(0x0017d2d0u) = 0u;
}

/* 0x103e5c, 166 bytes. Parse a number from the string STR in base BASE (digit characters are looked up case insensitively in the table at 0x1947e8; '-' flips the sign and characters flagged 2 in the table at 0x195af0 are skipped). Parsing stops at the first character that is not a digit. When ENDP is not null, stores the address of the stopping character there. (cdecl) */
int32_t parse_number_103e5c(uint32_t str, int32_t base, uint32_t endp)
{
    int32_t result = 0;
    int32_t sign = 1;
    uint32_t i = 0u;
    while (i < strlen_ds(str)) {
        uint32_t c = EF_U8(str + i);
        int32_t d;
        if (c == 0x2du) {
            sign = -sign;
        } else if ((EF_U8(0x00195af0u + ((c + 1u) & 0xffu)) & 2u) == 0u) {
            d = 0;
            if (base > 0) {
                do {
                    if ((uint32_t)to_upper_ascii((int32_t)c) == EF_U8(0x001947e8u + (uint32_t)d)) {
                        result = result * base + d;
                        break;
                    }
                    d++;
                } while (d < base);
            }
            if (d == base)
                break;
        }
        i++;
    }
    if (endp != 0u)
        EF_U32(endp) = str + i;
    return result * sign;
}

/* 0x104504, 121 bytes. Resolve the far pointer at [[obj+0x10]+0x12]; if set and a current pointer exists, copy its name into [obj+0x10]+0x3a, send message 0x303 and return a copy of the 24-byte record at +0x16 in 0x4dd818 (0 on failure). */
uint32_t send_303_104504(ef_addr32 obj)
{
    uint32_t p = EF_U32(obj + 0x10u);
    uint32_t v = EF_U32(p + 0x12u);
    uint32_t cur;
    if ((v & 0xffffu) + ((v >> 16) << 4) + g_runtime_segment_base == 0)
        return 0;
    cur = guest_current_pointer();
    if (cur == 0)
        return 0;
    copy_padded(p + 0x3au, cur, 0x80u);
    if (trace_call_101f88(obj, 0x303u, 0, 0) == 0xffffffffu)
        return 0;
    memcpy(ef_guest_memory_ptr((ef_addr32)0x004dd818u),
           ef_guest_memory_ptr((ef_addr32)(EF_U32(obj + 0x10u) + 0x16u)), 24);
    return 0x004dd818u;
}

/* 0x104580, 273 bytes. Reset the 19 runtime settings (via 0x101e14: index, value) to their defaults after 0x103d80, clear the 16 dwords at 0x4dd670..0x4dd6ac and the byte 0x4dd6b0, and continue into 0x110fd4 (tail jump). */
void reset_settings_104580(void)
{
    static const uint16_t defaults[19] = {
        0xc8, 1, 0x8000, 0x64, 0x10, 0x64, 0x28f, 0, 0, 1, 0, 0x78, 8, 0x7f, 1, 0, 2, 1, 1
    };
    uint32_t i;
    init_locked_ranges_103d80();
    for (i = 0; i < 19u; i++)
        trace_call_101e14(i, defaults[i]);
    for (i = 4u; i != 0x44u; i += 4u)
        EF_U32(0x004dd66cu + i) = 0u;
    EF_U8(0x004dd6b0u) = 0u;
    guest_fn_110fd4_x();
}

/* 0x1046c4, 135 bytes. When 0x17d2d4 is set, run 0x1048b4 over the range (0x103d80, 0x1046c4), release the six runtime buffers (0x4dd670, 0x4dd7cc, 0x4dd6b0, 0x4dd7b0, 0x17d2d0, 0x4dd7c8) and clear the flag. */
void release_runtime_buffers_1046c4(void)
{
    if (EF_U32(0x0017d2d4u) == 0u)
        return;
    guest_fn_1048b4(0x00103d80u, 0x001046c4u);
    stack_range_104920(0x004dd670u, 0x40u);
    stack_range_104920(0x004dd7ccu, 0x4cu);
    stack_range_104920(0x004dd6b0u, 0x100u);
    stack_range_104920(0x004dd7b0u, 0x18u);
    stack_range_104920(0x0017d2d0u, 4u);
    stack_range_104920(0x004dd7c8u, 4u);
    EF_U32(0x0017d2d4u) = 0u;
}

/* 0x105230, 191 bytes. One-time runtime init guarded by the flag at 0x17d360: register the handler pair (0x105230, 0x106b1c), mark nine ranges (0x17d2dc..0x4dd850) through 0x104908, run 0x117ace and set the flag. */
void init_once_105230(void)
{
    if (EF_U32(0x0017d360u) != 0u)
        return;
    guest_fn_104840(0x00105230u, 0x00106b1cu);
    stack_range_104908(0x0017d2dcu, 0x80u);
    stack_range_104908(0x0017d35cu, 4u);
    stack_range_104908(0x004dd84cu, 4u);
    stack_range_104908(0x004dd840u, 0xcu);
    stack_range_104908(0x004dd850u, 4u);
    stack_range_104908(0x004dd83cu, 4u);
    stack_range_104908(0x004dd834u, 4u);
    stack_range_104908(0x004dd838u, 4u);
    stack_range_104908(0x004dd830u, 4u);
    register_locked_ranges_117ace();
    EF_U32(0x0017d360u) = 1u;
}

/* 0x106b1c, 184 bytes. One-time runtime teardown guarded by the flag at 0x17d360: register the handler pair (0x105230, 0x106b1c) with 0x1048b4 and mark nine ranges through 0x104920 (0x17d2dc..0x4dd850), then clear the flag. */
void teardown_once_106b1c(void)
{
    if (EF_U32(0x0017d360u) == 0u)
        return;
    guest_fn_1048b4(0x00105230u, 0x00106b1cu);
    stack_range_104920(0x0017d2dcu, 0x80u);
    stack_range_104920(0x0017d35cu, 4u);
    stack_range_104920(0x004dd84cu, 4u);
    stack_range_104920(0x004dd840u, 0xcu);
    stack_range_104920(0x004dd850u, 4u);
    stack_range_104920(0x004dd83cu, 4u);
    stack_range_104920(0x004dd834u, 4u);
    stack_range_104920(0x004dd838u, 4u);
    stack_range_104920(0x004dd830u, 4u);
    EF_U32(0x0017d360u) = 0u;
}

/* 0x111c90, 262 bytes. One-time registration (flag 0x17e25c) of the data ranges of this module: the code range 0x111c90..0x114ad8 through 0x104840 and the buffers 0x17e1d8 (0x80 bytes), 0x17e258 and the dwords 0x4ddccc, d0, d4, d8, dc, b8, bc, b4, c0, c8, c4, b0 (4 bytes each) through 0x104908. */
void register_ranges_111c90(void)
{
    static const uint32_t words[] = {
        0x17e258u, 0x4ddcccu, 0x4ddcd0u, 0x4ddcd4u, 0x4ddcd8u, 0x4ddcdcu, 0x4ddcb8u,
        0x4ddcbcu, 0x4ddcb4u, 0x4ddcc0u, 0x4ddcc8u, 0x4ddcc4u, 0x4ddcb0u
    };
    unsigned i;
    if (EF_U32(0x0017e25cu) != 0u)
        return;
    guest_fn_104840(0x00111c90u, 0x00114ad8u);
    stack_range_104908(0x0017e1d8u, 0x80u);
    for (i = 0; i < sizeof(words) / sizeof(words[0]); i++)
        stack_range_104908(words[i], 4u);
    EF_U32(0x0017e25cu) = 1u;
}

/* 0x114ad8, 244 bytes. Release state when dword 0x17e25c is set: unregister the range 0x111c90..0x114ad8 (0x1048b4), unlock the data blocks 0x17e1d8 (0x80 bytes) and the 4-byte cells 0x17e258, 0x4ddccc, 0x4ddcd0, 0x4ddcd8, 0x4ddcdc, 0x4ddcb8, 0x4ddcbc, 0x4ddcb4, 0x4ddcc0, 0x4ddcc8, 0x4ddcc4 and 0x4ddcb0 (0x104920), then clear the flag. */
void release_locked_ranges_114ad8(void)
{
    static const uint32_t cell[12] = {
        0x0017e258u, 0x004ddcccu, 0x004ddcd0u, 0x004ddcd8u, 0x004ddcdcu, 0x004ddcb8u,
        0x004ddcbcu, 0x004ddcb4u, 0x004ddcc0u, 0x004ddcc8u, 0x004ddcc4u, 0x004ddcb0u
    };
    uint32_t i;
    if (EF_U32(0x0017e25cu) == 0u)
        return;
    guest_fn_1048b4(0x00111c90u, 0x00114ad8u);
    stack_range_104920(0x0017e1d8u, 0x80u);
    for (i = 0u; i < 12u; i++)
        stack_range_104920(cell[i], 4u);
    EF_U32(0x0017e25cu) = 0u;
}

/* 0x117ace, 47 bytes. Register the two memory ranges 0x17e270..0x17e290 and 0x1159c8..0x117ace with the lock service (0x104840, cdecl) around saved DS/ES. */
void register_locked_ranges_117ace(void)
{
    guest_fn_104840(0x0017e270u, 0x0017e290u);
    guest_fn_104840(0x001159c8u, 0x00117aceu);
}

/* 0x1068b8, 70 bytes. Deactivate a record that is not yet state 1 or 2: set state 2, run the callbacks at 0x84c and 0x850 (cdecl, record on the stack). */
void deactivate_record_1068b8(ef_addr32 rec)
{
    uint32_t state;
    ef_addr32 callback;
    if (rec == 0)
        return;
    state = EF_U32(rec + 4u);
    if (state == 1u || state == 2u)
        return;
    callback = EF_U32(rec + 0x84cu);
    EF_U32(rec + 4u) = 2;
    if (callback != 0)
        guest_callptr1_x(EF_U32(rec + 0x84cu), rec);
    if (EF_U32(rec + 0x850u) != 0)
        guest_callptr1_x(EF_U32(rec + 0x850u), rec);
}

/* 0x111575, 37 bytes. Register the two code ranges 0x17d624..0x17e1d4 and 0x110dcc..0x111575 with the stack range tracker. */
void register_code_ranges_111575(void)
{
    guest_fn_104840(0x0017d624u, 0x0017e1d4u);
    guest_fn_104840(0x00110dccu, 0x00111575u);
}

/* 0x1115fc, 54 bytes. Tear down a record: run its field 0x874 callback, trace-call 0x102644 if field 0x88c is positive, then set it to -1 (cdecl, record on the stack). */
void teardown_record_1115fc(ef_addr32 rec)
{
    if (EF_U32(rec + 0x874u) != 0)
        guest_callptr1_x(EF_U32(rec + 0x874u), rec);
    if (EF_S32(rec + 0x88cu) > 0)
        trace_call_102644(rec);
    EF_S32(rec + 0x88cu) = -1;
}

/* 0x112b1c, 158 bytes. Reset a table record: clear the slots, fill the index tables with -1 and set defaults. */
void reset_table_record_112b1c(ef_addr32 stack_rec)
{
    uint32_t i;

    for (i = 0; i < 16; i++)
        EF_U32(stack_rec + 0x94u + i * 4u) = i; /* identity channel map */
    guest_fn_b3fb0(stack_rec + 0xd4u, 0xffffffffu, 0x480u);
    for (i = 1; i <= 4; i++)
        EF_U32(stack_rec + i * 4u + 0x80u) = 0xffffffffu;
    for (i = 1; i <= 32; i++)
        EF_U32(stack_rec + i * 4u + 0x554u) = 0xffffffffu;
    EF_U32(stack_rec + 0x554u) = 0;
    EF_U32(stack_rec + 0x30u) = 0;
    EF_U32(stack_rec + 0x5cu) = 0;
    EF_U32(stack_rec + 0x60u) = 0xffffffffu;
    EF_U32(stack_rec + 0x6cu) = 0;
    EF_U32(stack_rec + 0x68u) = 0;
    EF_U32(stack_rec + 0x64u) = 4;
    EF_U32(stack_rec + 0x70u) = 0x7a1200u;
    EF_U32(stack_rec + 0x34u) = 0;
}

/* 0x114170, 47 bytes. Activate a record: trace it, set state 2 and run its field 0x28 callback (cdecl, record on the stack). */
void activate_record_114170(ef_addr32 rec)
{
    ef_addr32 callback;
    if (rec != 0 && EF_U32(rec + 4u) != 1u) {
        trace_call_103148(rec);
        callback = EF_U32(rec + 0x28u);
        EF_U32(rec + 4u) = 2;
        if (callback != 0)
            guest_callptr1_x(callback, rec);
    }
}

/* 0x103d48, 42 bytes. If dword 0x17d2cc is set, run 0x1048b4(0x101a90, 0x103d48) and clear it. */
void shutdown_103d48(void)
{
    if (EF_U32(0x0017d2ccu) != 0) {
        guest_fn_1048b4(0x00101a90u, 0x00103d48u);
        EF_U32(0x0017d2ccu) = 0;
    }
}

/* 0x1041e4, 25 bytes. verified: diff+capture+replays. Exchange dword 0x4dd7cc[index]; return old value. */
uint32_t EF_CDECL exchange_slot_1041e4(uint32_t index, uint32_t value)
{
    uint32_t old = EF_U32(0x004dd7ccu + index * 4u);
    EF_U32(0x004dd7ccu + index * 4u) = value;
    return old;
}

/* 0x104464, 158 bytes. Destroy a record: run its field 0x24 callback with field 0x28, trace-call fields 0x20 and 0x1c, send message 0x306, free the 0x2c-byte record and drop it from the 16-entry table at 0x4dd670 (cdecl, record on the stack). */
void destroy_record_104464(ef_addr32 rec)
{
    uint32_t i;
    if (EF_U32(rec + 0x24u) != 0)
        guest_callptr1_x(EF_U32(rec + 0x24u), EF_U32(rec + 0x28u));
    if (EF_U32(rec + 0x20u) != 0xffffffffu)
        trace_call_102384(EF_U32(rec + 0x20u));
    if (EF_U32(rec + 0x18u) != 0) {
        if (EF_U32(rec + 0x1cu) != 0xffffffffu)
            trace_call_101f44(EF_U32(rec + 0x1cu));
        guest_fn_101f88(rec, 0x306u, 0, 0);
    }
    trace_call_101ed4(0x66u, EF_U32(EF_U32(rec + 0x10u) + 0x36u));
    nop_10483c();
    free_block_1047c4(rec, 0x2cu);
    for (i = 0; i != 0x40u; i += 4u) {
        if (rec == EF_U32(0x004dd670u + i))
            EF_U32(0x004dd670u + i) = 0;
    }
}

/* 0x104694, 45 bytes. Call 0x102488 on each non-null dword 0x4dd670[0..15], then 0x1023b0 and 0x1110c5. */
void shutdown_104694(void)
{
    int32_t offset;
    for (offset = 0x3c; offset != -4; offset -= 4) {
        uint32_t value = EF_U32(0x004dd670u + (uint32_t)offset);
        if (value != 0)
            trace_call_102488(value);
    }
    guest_fn_1023b0();
    guest_fn_1110c5();
}
