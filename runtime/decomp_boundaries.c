/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Calls from recovered C into original code that has no native body yet.
 * Each stops the native run at the original address, so a backtrace
 * shows which caller needs the function recovered next. */

#include <math.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"
#include "ef_native_menu.h"
#include "decomp_callbacks.h"

#include <stdarg.h>
#include <string.h>

int ef_guest_pointer_lookup(uintptr_t host, ef_addr32 *address);

/* Call the recovered C for ADDRESS from the generated callback table with
 * the Watcom register arguments (EAX, EDX, EBX, ECX); stop at the boundary
 * when the table has no linked entry. */
static uint32_t forward_or_stop(uint32_t address, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const uint32_t registers[4] = { a, b, c, d };
    uint32_t result = 0u;

    if (!ef_native_callback(address, 4u, registers, &result))
        native_menu_boundary(address);
    return result;
}

/* 0xdf26f is sscanf. Native callers pass host pointers to their locals
 * and globals (or plain guest addresses); each conversion's pointer
 * becomes a guest address in a guest-stack argument list for the
 * recovered scanner. */
int32_t EF_CDECL guest_fn_df26f_x(ef_addr32 src, ef_addr32 fmt, ...)
{
    uint32_t args[32];
    uint32_t count = 0;
    ef_addr32 cursor = fmt;
    va_list ap;

    va_start(ap, fmt);
    while (EF_U8(cursor) != 0u) {
        uint8_t c = EF_U8(cursor++);
        int suppressed = 0;

        if (c != '%')
            continue;
        if (EF_U8(cursor) == '%') {
            cursor++;
            continue;
        }
        if (EF_U8(cursor) == '*')
            suppressed = 1;
        /* Skip flags, width and size to the conversion character. */
        while (EF_U8(cursor) != 0u && strchr("*0123456789hlLNF", EF_U8(cursor)))
            cursor++;
        if (EF_U8(cursor) == '[') {
            cursor++;
            if (EF_U8(cursor) == ']')
                cursor++;
            while (EF_U8(cursor) != 0u && EF_U8(cursor) != ']')
                cursor++;
        }
        if (EF_U8(cursor) != 0u)
            cursor++;
        if (!suppressed) {
            uintptr_t value = va_arg(ap, uintptr_t);
            ef_addr32 address;

            if (count == 32u)
                native_menu_boundary(0x000df26fu);
            if (!ef_guest_pointer_lookup(value, &address))
                address = (ef_addr32)value;
            args[count++] = address;
        }
    }
    va_end(ap);
    /* Like Watcom's va_list, the scanner takes the address of a cursor. */
    cursor = ef_guest_address(args);
    return sscanf_core_df248(src, fmt, ef_guest_address(&cursor));
}

/* The stubs only report where execution would continue. */
#pragma GCC diagnostic ignored "-Wunused-parameter"

/* Indirect calls whose targets have no native dispatch yet stop at the
 * target address. */
uint32_t guest_callptr5_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    native_menu_boundary(fn);
    return 0;
}

void guest_callptr7_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e,
                      uint32_t f, uint32_t g)
{
    native_menu_boundary(fn);
}

/* Held-key repeat callbacks (table 0x122ca4) take EAX/ECX/EBX/ESI. */
uint64_t invoke_input_repeat_action(ef_addr32 callback, uint32_t index,
                                    uint32_t ecx, uint32_t ebx, uint32_t ticks)
{
    /* Every recovered action preserves EDX and ECX. */
    (void)ebx;
    (void)ticks;
    switch (callback) {
    case 0x0001c53cu: (void)dispatch_clear_latch_1c53c(index); break;
    case 0x0001c6e0u: nudge_camera_plus_1c6e0(); break;
    case 0x0001c704u: nudge_camera_minus_1c704(); break;
    case 0x0001c728u: nudge_scene_plus_1c728(); break;
    case 0x0001c74cu: nudge_scene_minus_1c74c(); break;
    case 0x00017754u: update_trigger_hold_17754(); break;
    case 0x00018d08u: refresh_mode_button_18d08(); break;
    default: native_menu_boundary(callback);
    }
    return ((uint64_t)index << 32) | ecx;
}

/* int 21h through intdos: the native DOS services handle it like int386x. */
void guest_dos_intdos_x(uint32_t in, uint32_t out, uint32_t sregs)
{
    guest_dos_int_x(0x21u, in, out, sregs);
}

/* A double passed as two stack dwords, low word first. */
static double stack_double(uint32_t low, uint32_t high)
{
    uint64_t bits = ((uint64_t)high << 32) | low;
    double value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

/* BEGIN GENERATED */
uint16_t bin_coordinate_to_slot(int32_t coordinate) { return (uint16_t)find_next_unit_663a4((uint32_t)coordinate, 0u); }
/* 0xc4654 takes three stack angles, the first at [ESP+4]. */
void configure_scene_angles(int16_t z, int16_t y, int16_t x)
{
    set_params_and_run_c4654(0, 0, 0, 0, (uint32_t)(int32_t)z, (uint32_t)(int32_t)y,
                             (uint32_t)(int32_t)x);
}
/* Calls through the parser allocation hook at 0x121ebc (0xe744 or 0xe764);
 * both read only EAX. */
ef_addr32 guest_allocate_parser_text(uint32_t bytes, ef_addr32 source)
{
    (void)source;
    return guest_callptr_eax_ret_x(EF_U32(0x00121ebcu), bytes);
}
void guest_fatal_arg3(ef_addr32 format, uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x00132a74u); }
uint32_t guest_fn_1028f4(uint32_t handle) { native_menu_boundary(0x001028f4u); return 0; }
void guest_fn_103778(uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x00103778u); }
void guest_fn_1048b4(uint32_t first, uint32_t last) { native_menu_boundary(0x001048b4u); }
void guest_fn_1052f0(uint32_t handle) { native_menu_boundary(0x001052f0u); }
void guest_fn_1068b8(uint32_t a) { native_menu_boundary(0x001068b8u); }
/* 0x106b0 reads AX, EDX, ECX and the stack byte; EBX is overwritten. */
void guest_fn_106b0_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s)
{
    (void)c;
    pack_runtime_position((int16_t)a, (int32_t)b, (int32_t)d, (uint8_t)s);
}
uint32_t guest_fn_106be8_w(uint32_t a, uint32_t b, uint32_t c) { return forward_or_stop(0x00106be8u, a, b, c, 0u); }
void guest_fn_114170(uint32_t a) { native_menu_boundary(0x00114170u); }
uint32_t guest_fn_1149e0_t(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { native_menu_boundary(0x001149e0u); return 0; }
void guest_fn_151c4(uint32_t a) { (void)a; nop_151c4(); }
void guest_fn_22e98_w(uint32_t a, uint32_t b) { (void)b; highlight_widget_22e98((int16_t)a); } /* EDX unused */
void guest_fn_2b558(int32_t unit, int32_t neighbor) { link_grid_cell((int16_t)unit, (int16_t)neighbor); }
uint8_t guest_fn_2c358(int32_t slot) { (void)slot; return (uint8_t)any_nearby_flagged_2c358(); }
double guest_fn_2ccf0_x(int32_t unit, double a, double b) { native_menu_boundary(0x0002ccf0u); return 0; }
void guest_fn_53350_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t s0, float s1, uint32_t s2)
{
    float x, z;
    memcpy(&x, &s0, 4);
    memcpy(&z, &s2, 4);
    build_view_basis_53350(x, s1, z);
}
void guest_fn_56c90_m(uint32_t a, uint32_t mode) { (void)forward_or_stop(0x00056c90u, a, mode, 0u, 0u); }
void guest_fn_56d40(uint32_t value) { (void)forward_or_stop(0x00056d40u, value, 0u, 0u, 0u); }
/* 0x58094 is a tail jump to 0xa3f30. */
void guest_fn_58094(void) { flush_pending_bytes_a3f30(); }
static double native_pair_double(uint32_t lo, uint32_t hi)
{
    uint64_t bits = ((uint64_t)hi << 32) | lo;
    double value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

void guest_fn_6d38c_w(int32_t index, ef_addr32 pos, uint32_t heading_lo, uint32_t heading_hi, uint32_t a_lo, uint32_t a_hi, uint32_t b_lo, uint32_t b_hi, uint32_t c_lo, uint32_t c_hi, uint32_t d_lo, uint32_t d_hi, uint32_t mode)
{
    place_object_6d38c((int16_t)index, pos, native_pair_double(heading_lo, heading_hi),
                       native_pair_double(a_lo, a_hi), native_pair_double(b_lo, b_hi),
                       native_pair_double(c_lo, c_hi), native_pair_double(d_lo, d_hi), mode);
}
void guest_fn_6e8d8_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double v) { damp_chase_bank_6e8d8(v); }
void guest_fn_6e8d8_x(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double arg) { damp_chase_bank_6e8d8(arg); }
void guest_fn_6ebe0_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5, uint32_t s6, uint32_t s7, uint32_t s8, uint32_t s9)
{
    update_camera_pitch_6ebe0(stack_double(s0, s1), stack_double(s2, s3), stack_double(s4, s5),
                              stack_double(s6, s7), stack_double(s8, s9));
}
uint32_t guest_fn_7b2f4_4(int32_t a, int32_t b, int32_t c, uint32_t d) { return forward_or_stop(0x0007b2f4u, (uint32_t)a, (uint32_t)b, (uint32_t)c, d); }
void guest_fn_7e7e0_w(uint32_t a, uint32_t b) { (void)forward_or_stop(0x0007e7e0u, a, b, 0u, 0u); }
uint8_t guest_fn_8ecdc_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0) { return scan_neighbours_8ecdc(a, b, c, d, s0); }
/* The only caller (0x8fe58) loads ECX = EBX = the third argument. */
void guest_fn_8fd70(ef_addr32 buffer, ef_addr32 a, ef_addr32 b) { build_path_8fd70(buffer, a, b, b); }
uint16_t guest_fn_a1858_x(int32_t id, uint32_t arg) { (void)arg; return record_flag_bits56((int16_t)id); }
void guest_fn_a1b54_w(uint32_t a, uint32_t b, uint32_t c) { (void)forward_or_stop(0x000a1b54u, a, b, c, 0u); }
/* 0xa4470: checked square root, domain code 3. Negative operands and NaN
 * (ftst sets C0) go through the math error dispatcher 0xedb2d. */
double guest_fn_a4470(double value)
{
    if (value >= 0.0)
        return sqrt(value);
    return math_error_edb2d(0u, 0u, 0u, 0u, value, 3u);
}
void guest_fn_a7a1c(uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x000a7a1cu); }
void guest_fn_c4654(uint32_t a, uint32_t b, uint32_t c) { set_params_and_run_c4654(0, 0, 0, 0, a, b, c); }
/* 0xe3ad0 pushes 0x1590a8, 0x1590ac, 0x1590b0: they arrive here as B, C, D
 * and reach 0xc4654 in reverse order. */
void guest_fn_c4654_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    (void)a;
    set_params_and_run_c4654(0, 0, 0, 0, d, c, b);
}
void guest_fn_c8d30_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s) { native_menu_boundary(0x000c8d30u); }
uint32_t guest_fn_d0b68(ef_addr32 a, uint32_t b) { (void)b; init_bounds_d0b68(a); return 0; }
void guest_fn_d0dbc(ef_addr32 record, uint32_t value, uint32_t scale) { (void)scale; update_scene_angle_second(record, (uint16_t)value); }
void guest_fn_d0fb8(ef_addr32 record, uint32_t value, uint32_t flag) { (void)flag; update_scene_angle_third(record, (uint16_t)value); }
uint16_t guest_fn_d13ac_x(uint32_t a, uint32_t c) { (void)c; return (uint16_t)angle_d13ac(a); }
uint32_t guest_fn_d13dc(ef_addr32 a, uint32_t b) { (void)b; return forward_pair_d13dc(a); }
uint16_t guest_fn_d13dc_w(ef_addr32 a, ef_addr32 b) { (void)b; return (uint16_t)forward_pair_d13dc(a); }
void guest_fn_dc280_x(uint32_t a, uint32_t i) { (void)a; (void)i; cycle_page_dc280(); }
void guest_fn_dc2c0_x(uint32_t a, uint32_t i) { (void)a; (void)i; clear_buffer_dc2c0(); }
void guest_fn_dc334_w(void) { native_menu_boundary(0x000dc334u); }
/* Stores the viewport into the immediates of the span code at 0xdc5xx. */
void guest_fn_dc71b_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) { patch_span_dc71b(0, 0, 0, 0, a, b, c, d, e); }
/* 0xdcb96 natively: exp(x) with the original thresholds; arguments at or
 * below the lower limit (and NaN) give 0, overflow stays a boundary. */
double guest_fn_dcb96_x(double x)
{
    const double upper = *(const double *)ef_guest_memory_ptr(0x000dcb7eu);
    const double lower = *(const double *)ef_guest_memory_ptr(0x000dcb86u);

    if (x > upper) {
        native_menu_boundary(0x000dcb96u);
        return 0;
    }
    if (!(x > lower))
        return 0.0;
    return exp(x);
}
/* Only 0xc4654 calls 0xe7a7c this way: it loads EBX, ESI and EDI from the
 * angles it has just stored. */
void guest_fn_e7a7c_x(void)
{
    build_rotation_matrix_e7a7c(EF_U32(0x001590a8u), EF_U32(0x001590acu), EF_U32(0x001590b0u));
}
void guest_fn_e9a24_w(uint32_t a, uint32_t b) { native_menu_boundary(0x000e9a24u); }
void guest_fn_e9b38_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4) { rotate_add_words_e9b38(0, 0, 0, 0, s0, s1, s2, s3, s4); }
void guest_fn_e9e7c_x(ef_addr32 obj, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5)
{ euler_to_matrix_e9e7c(obj, native_pair_double(s0, s1), native_pair_double(s2, s3), native_pair_double(s4, s5)); }
float int_vector_length_ea884(ef_addr32 vec);
double guest_fn_ea884_x(ef_addr32 vec) { return (double)int_vector_length_ea884(vec); }
/* The domain-error path returns 0 instead of the value classify_double_110130
 * leaves in ST0. */
double guest_fn_fa362_x(double x) { return ln_checked_fa362(x, 0); }
void guest_notify_scene_pair(ef_addr32 object) { release_object_878c8(object); }
uint32_t guest_tail_a3f30(uint32_t a) { return forward_or_stop(0x000a3f30u, a, 0u, 0u, 0u); }
uint32_t guest_tail_f8248(uint32_t a) { (void)a; return elapsed_centiseconds(); }
/* Older callers' name for 0x913dc; EBX/ECX are not read by the original. */
uint8_t probe_scene_pair_state(int32_t base, int32_t kind, int32_t left, int32_t right)
{
    (void)left;
    (void)right;
    return step_view_transition_913dc((uint8_t)base, (uint8_t)kind);
}
void read_tactical_indicator_callback(void) { guest_callptr0_x(EF_U32(0x0015bab8u)); }
void report_buffer_capacity_exceeded(ef_addr32 message) { native_menu_boundary(0x00132a74u); }
void guest_fn_2a1fc(int32_t a, uint32_t b) { native_menu_boundary(0x0002a1fcu); }
void guest_fn_dc519_x(uint32_t first, uint32_t second) { patch_rotation_immediates_dc519(0, 0, 0, 0, first, second); }
uint8_t guest_link_check_a(ef_addr32 record, uint32_t value) { (void)value; return indexed_object_is_canonical(record); }
uint8_t guest_link_check_b(ef_addr32 record, uint32_t value) { (void)value; return scene_node_is_registered(record); }
void draw_debug_counters_404bc(void) { native_menu_boundary(0x000404bcu); }
/* Batch 087's name for sscanf with one guest output address. */
uint32_t environment_scan_value_087(ef_addr32 source, ef_addr32 format, ef_addr32 output)
{
    return (uint32_t)guest_fn_df26f_x(source, format, output);
}
void guest_set_scale_pair_x(uint32_t value) { set_scale_pair_c486c(0, 0, 0, 0, value); }
void guest_fn_1ece0(int32_t page) { native_menu_boundary(0x0001ece0u); }
void guest_fn_222d0(int32_t page) { native_menu_boundary(0x000222d0u); }
void guest_fn_d86e0_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { (void)c; (void)d; draw_horizon_d86e0(a, b); }
void guest_fn_dc334_s(uint32_t a, uint32_t b) { native_menu_boundary(0x000dc334u); }
void guest_fn_5c7dc_w(uint32_t a) { (void)a; refresh_map_label_5c7dc(); }
int32_t guest_fn_86f7c_x(uint32_t a, uint32_t b) { native_menu_boundary(0x00086f7cu); return 0; }
void EF_CDECL guest_fn_a4342_plain(ef_addr32 destination, ef_addr32 format) { native_menu_boundary(0x000a4342u); }
void build_flight_direction_88fb4(ef_addr32 out, double heading, double pitch) { direction_vector_88fb4(out, 0u, 0u, 0u, heading, pitch); }
void build_flight_rotation_88e98(double heading, double pitch, double bank, ef_addr32 out) { rotation_matrix_88e98(0u, 0u, 0u, 0u, heading, pitch, bank, out); }
void guest_after_scalar_adjust(ef_addr32 record) { recalculate_object_temporarily(record); }
void guest_fn_8fa58_x(ef_addr32 unit, ef_addr32 out, ef_addr32 out2) { (void)out2; convert_navigation_vector(unit, out); }
void write_flight_angles_88ddc(ef_addr32 out, double pitch, double heading, double speed) { store_scaled_angles_88ddc(out, pitch, heading, speed); }
int32_t guest_fn_40774(uint32_t a, uint32_t b) { (void)b; return clock_words_to_seconds(a); }
/* END GENERATED */

/* 0xcc6c0, cdecl (SIZE, FMT, ...): allocate SIZE zeroed bytes (0xc3f70,
 * 0xb3fb0). On failure the original formats FMT with the arguments and
 * reports it through the fatal hook at 0x132a74; the native build reports
 * the unformatted text (or the default at 0x18f408 when FMT is 0). */
static uint32_t native_alloc_zeroed(uint32_t size, ef_addr32 fmt)
{
    uint32_t block = tail_jump_c3f70(size);
    if (block == 0u)
        guest_callptr1_x(EF_U32(0x00132a74u), fmt != 0u ? fmt : 0x0018f408u);
    fill_bytes_b3fb0(block, 0u, size);
    return block;
}

uint32_t guest_fn_cc6c0_x(uint32_t size, ef_addr32 tag) { return native_alloc_zeroed(size, tag); }
uint32_t guest_fn_cc6c0_3(uint32_t size, ef_addr32 fmt, uint32_t arg) { (void)arg; return native_alloc_zeroed(size, fmt); }
uint32_t guest_fn_cc6c0_z(uint32_t size, ef_addr32 tag, uint32_t n) { (void)n; return native_alloc_zeroed(size, tag); }
uint32_t guest_fn_cc6c0_q(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { (void)c; (void)d; return native_alloc_zeroed(a, b); }
uint32_t guest_fn_cc6c0(uint32_t size, ef_addr32 tag, uint32_t size2, uint32_t count) { (void)size2; (void)count; return native_alloc_zeroed(size, tag); }
uint32_t guest_alloc_fmt_cc6c0(uint32_t size, ef_addr32 fmt, ...) { return native_alloc_zeroed(size, fmt); }
void guest_fn_1e168(void) { native_menu_boundary(0x0001e168u); }
void guest_fn_2f040(void) { native_menu_boundary(0x0002f040u); }
void guest_fn_32bdc(void) { native_menu_boundary(0x00032bdcu); }
void guest_fn_47868(void) { native_menu_boundary(0x00047868u); }
void guest_fn_47a60(void) { native_menu_boundary(0x00047a60u); }
void guest_fn_47f2c(void) { native_menu_boundary(0x00047f2cu); }
void guest_fn_48118(void) { native_menu_boundary(0x00048118u); }
void guest_fn_49094(ef_addr32 field, ef_addr32 text, ef_addr32 callback, uint32_t length, uint32_t ticks, uint32_t channel) { native_menu_boundary(0x00049094u); }
void guest_fn_56fcc(void) { native_menu_boundary(0x00056fccu); }
void guest_fn_66af0(void) { native_menu_boundary(0x00066af0u); }
void guest_fn_83024(void) { native_menu_boundary(0x00083024u); }
void guest_fn_85a24(void) { native_menu_boundary(0x00085a24u); }
void guest_fn_85a60(void) { native_menu_boundary(0x00085a60u); }
uint8_t guest_fn_85e74(uint8_t kind) { native_menu_boundary(0x00085e74u); return 0; }
void guest_fn_9211c(void) { native_menu_boundary(0x0009211cu); }
void guest_fn_97b60(void) { native_menu_boundary(0x00097b60u); }
void guest_fn_98350(void) { native_menu_boundary(0x00098350u); }
void guest_fn_983f8(void) { native_menu_boundary(0x000983f8u); }

/* AIL volume services behind the traced wrappers of the options page and
 * the music volume note (0xd5fc8); the native build has no AIL driver. */
uint32_t guest_fn_1069c8(uint32_t driver) { (void)driver; native_menu_boundary(0x001069c8u); return 0u; }
uint32_t guest_fn_114318(uint32_t driver) { (void)driver; native_menu_boundary(0x00114318u); return 0u; }
void guest_fn_1142cc(uint32_t a, uint32_t b) { (void)a; (void)b; native_menu_boundary(0x001142ccu); }

/* 0x810ec ignores its EAX argument and returns the byte at 0x12b104. */
uint32_t guest_query_status_value(ef_addr32 destination)
{
    (void)destination;
    return get_flag_810ec();
}
void guest_fn_98498(void) { native_menu_boundary(0x00098498u); }
void guest_fn_d6080(void) { native_menu_boundary(0x000d6080u); }
void guest_fn_d6c8c(void) { native_menu_boundary(0x000d6c8cu); }

/* comms_initialize.c: the driver initializer installed at 0x136ba0.
 * The native build has no IPX, serial or modem hardware.  The IPX
 * initializer 0xed090 asks INT 2Fh AX=7A00h for IPX and returns status 3
 * when it is absent; the game then reports the missing network itself.
 * The other drivers still stop at their address. */
uint8_t initialize_comms_driver(void)
{
    uint32_t driver = EF_U32(0x00136ba0u);

    if (driver == 0x000ed090u)
        return 3u;
    native_menu_boundary(driver);
    return 0u;
}

/* The comms clock at 0x15b620 returns BX and DX besides EAX; it is only
 * reached after a driver initialized successfully. */
uint64_t initialize_comms_clock(uint32_t upper_bx)
{
    (void)upper_bx;
    native_menu_boundary(EF_U32(0x0015b620u));
    return 0u;
}
