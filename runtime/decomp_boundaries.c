/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Calls from recovered C into original code that has no native body yet.
 * Each stops the native run at the original address, so a backtrace
 * shows which caller needs the function recovered next. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_native_menu.h"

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
    native_menu_boundary(callback);
    return ((uint64_t)index << 32) | ecx;
}

/* int 21h through intdos: the native DOS services handle it like int386x. */
void guest_dos_intdos_x(uint32_t in, uint32_t out, uint32_t sregs)
{
    guest_dos_int_x(0x21u, in, out, sregs);
}

/* BEGIN GENERATED */
uint16_t bin_coordinate_to_slot(int32_t coordinate) { native_menu_boundary(0x000663a4u); return 0; }
void build_segment_record_10a078(uint32_t dst, uint32_t src) { native_menu_boundary(0x0010a078u); }
void configure_scene_angles(int16_t z, int16_t y, int16_t x) { native_menu_boundary(0x000c4654u); }
void derive_coefficients_10a1c4(uint32_t dst, uint32_t src) { native_menu_boundary(0x0010a1c4u); }
ef_addr32 guest_allocate_parser_text(uint32_t bytes, ef_addr32 source) { native_menu_boundary(0x00121ebcu); return 0; }
void guest_fatal_arg3(ef_addr32 format, uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x00132a74u); }
uint32_t guest_fn_1028f4(uint32_t handle) { native_menu_boundary(0x001028f4u); return 0; }
void guest_fn_103778(uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x00103778u); }
void guest_fn_1048b4(uint32_t first, uint32_t last) { native_menu_boundary(0x001048b4u); }
void guest_fn_1052f0(uint32_t handle) { native_menu_boundary(0x001052f0u); }
void guest_fn_1068b8(uint32_t a) { native_menu_boundary(0x001068b8u); }
void guest_fn_106b0_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s) { native_menu_boundary(0x000106b0u); }
uint32_t guest_fn_106be8_w(uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x00106be8u); return 0; }
void guest_fn_10a9c(int32_t a, int32_t b) { native_menu_boundary(0x00010a9cu); }
void guest_fn_114170(uint32_t a) { native_menu_boundary(0x00114170u); }
uint32_t guest_fn_1149e0_t(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { native_menu_boundary(0x001149e0u); return 0; }
void guest_fn_151c4(uint32_t a) { native_menu_boundary(0x000151c4u); }
void guest_fn_1e130(void) { native_menu_boundary(0x0001e130u); }
void guest_fn_22e98_w(uint32_t a, uint32_t b) { native_menu_boundary(0x00022e98u); }
void guest_fn_2b558(int32_t unit) { native_menu_boundary(0x0002b558u); }
uint8_t guest_fn_2c358(int32_t slot) { native_menu_boundary(0x0002c358u); return 0; }
double guest_fn_2ccf0_x(int32_t unit, double a, double b) { native_menu_boundary(0x0002ccf0u); return 0; }
void EF_CDECL guest_fn_48c90(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text) { native_menu_boundary(0x00048c90u); }
uint32_t guest_fn_48d5c_x(ef_addr32 text) { native_menu_boundary(0x00048d5cu); return 0; }
void guest_fn_53350_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, uint32_t s0, float s1, uint32_t s2) { native_menu_boundary(0x00053350u); }
void guest_fn_56c90_m(uint32_t a, uint32_t mode) { native_menu_boundary(0x00056c90u); }
void guest_fn_56d40(uint32_t value) { native_menu_boundary(0x00056d40u); }
void guest_fn_58094(void) { native_menu_boundary(0x00058094u); }
void guest_fn_6d38c_w(int32_t index, ef_addr32 pos, uint32_t heading_lo, uint32_t heading_hi, uint32_t a_lo, uint32_t a_hi, uint32_t b_lo, uint32_t b_hi, uint32_t c_lo, uint32_t c_hi, uint32_t d_lo, uint32_t d_hi, uint32_t mode) { native_menu_boundary(0x0006d38cu); }
void guest_fn_6e8d8_w(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double v) { native_menu_boundary(0x0006e8d8u); }
void guest_fn_6e8d8_x(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, double arg) { native_menu_boundary(0x0006e8d8u); }
void guest_fn_6ebe0_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5, uint32_t s6, uint32_t s7, uint32_t s8, uint32_t s9) { native_menu_boundary(0x0006ebe0u); }
void guest_fn_7a3b0(ef_addr32 text, uint32_t start, uint32_t length) { native_menu_boundary(0x0007a3b0u); }
uint32_t guest_fn_7b2f4_4(int32_t a, int32_t b, int32_t c, uint32_t d) { native_menu_boundary(0x0007b2f4u); return 0; }
void guest_fn_7e7e0_w(uint32_t a, uint32_t b) { native_menu_boundary(0x0007e7e0u); }
uint8_t guest_fn_8ecdc_x(uint32_t a, uint32_t b, uint32_t s0) { native_menu_boundary(0x0008ecdcu); return 0; }
void guest_fn_8fd70(ef_addr32 buffer, ef_addr32 a, ef_addr32 b) { native_menu_boundary(0x0008fd70u); }
void guest_fn_a1770(void) { native_menu_boundary(0x000a1770u); }
uint16_t guest_fn_a17e8(void) { native_menu_boundary(0x000a17e8u); return 0; }
uint16_t guest_fn_a1858_x(int32_t id, uint32_t arg) { native_menu_boundary(0x000a1858u); return 0; }
void guest_fn_a1b54_w(uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x000a1b54u); }
double guest_fn_a4470(double value) { native_menu_boundary(0x000a4470u); return 0; }
void guest_fn_a7a1c(uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x000a7a1cu); }
void guest_fn_b3d00(void) { native_menu_boundary(0x000b3d00u); }
void guest_fn_c4654(uint32_t a, uint32_t b, uint32_t c) { native_menu_boundary(0x000c4654u); }
void guest_fn_c4654_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { native_menu_boundary(0x000c4654u); }
void guest_fn_c8d30_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s) { native_menu_boundary(0x000c8d30u); }
uint32_t guest_fn_cc6c0_x(uint32_t size, ef_addr32 tag) { native_menu_boundary(0x000cc6c0u); return 0; }
uint32_t guest_fn_d0b68(ef_addr32 a, uint32_t b) { native_menu_boundary(0x000d0b68u); return 0; }
void guest_fn_d0dbc(ef_addr32 record, uint32_t value, uint32_t scale) { native_menu_boundary(0x000d0dbcu); }
void guest_fn_d0fb8(ef_addr32 record, uint32_t value, uint32_t flag) { native_menu_boundary(0x000d0fb8u); }
uint16_t guest_fn_d13ac_x(uint32_t a, uint32_t c) { native_menu_boundary(0x000d13acu); return 0; }
uint32_t guest_fn_d13dc(ef_addr32 a, uint32_t b) { native_menu_boundary(0x000d13dcu); return 0; }
uint16_t guest_fn_d13dc_w(ef_addr32 a, ef_addr32 b) { native_menu_boundary(0x000d13dcu); return 0; }
void guest_fn_dc280_x(uint32_t a, uint32_t i) { native_menu_boundary(0x000dc280u); }
void guest_fn_dc2c0_x(uint32_t a, uint32_t i) { native_menu_boundary(0x000dc2c0u); }
void guest_fn_dc334_w(void) { native_menu_boundary(0x000dc334u); }
void guest_fn_dc71b_x(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) { native_menu_boundary(0x000dc71bu); }
double guest_fn_dcb96_x(double x) { native_menu_boundary(0x000dcb96u); return 0; }
void guest_fn_e7a7c_x(void) { native_menu_boundary(0x000e7a7cu); }
void guest_fn_e7fa4_h(uint32_t a, uint32_t b) { native_menu_boundary(0x000e7fa4u); }
void guest_fn_e9a24_w(uint32_t a, uint32_t b) { native_menu_boundary(0x000e9a24u); }
void guest_fn_e9b38_x(uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4) { native_menu_boundary(0x000e9b38u); }
void guest_fn_e9cd8_x(ef_addr32 obj, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5) { native_menu_boundary(0x000e9cd8u); }
void guest_fn_e9e7c_x(ef_addr32 obj, uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5) { native_menu_boundary(0x000e9e7cu); }
double guest_fn_ea884_x(ef_addr32 vec) { native_menu_boundary(0x000ea884u); return 0; }
double guest_fn_fa362_x(double x) { native_menu_boundary(0x000fa362u); return 0; }
void guest_notify_scene_pair(void) { native_menu_boundary(0x000878c8u); }
ef_addr32 guest_read_candidate_record(void) { native_menu_boundary(0x00132ab4u); return 0; }
uint32_t guest_tail_a3f30(uint32_t a) { native_menu_boundary(0x000a3f30u); return 0; }
uint32_t guest_tail_f8248(uint32_t a) { native_menu_boundary(0x000f8248u); return 0; }
uint8_t guest_validate_candidate_record(ef_addr32 owner, ef_addr32 candidate) { native_menu_boundary(0x00132ab8u); return 0; }
uint8_t probe_scene_pair_state(int32_t base, int32_t kind, int32_t left, int32_t right) { native_menu_boundary(0x000913dcu); return 0; }
void read_tactical_indicator_callback(void) { native_menu_boundary(0x0015bab8u); }
void report_buffer_capacity_exceeded(ef_addr32 message) { native_menu_boundary(0x00132a74u); }
uint32_t guest_alloc_fmt_cc6c0(uint32_t size, ef_addr32 fmt, ...) { native_menu_boundary(0x000cc6c0u); return 0; }
int32_t EF_CDECL guest_fn_df26f_x(ef_addr32 src, ef_addr32 fmt, ...) { native_menu_boundary(0x000df26fu); return 0; }
void guest_fn_2a1fc(int32_t a, uint32_t b) { native_menu_boundary(0x0002a1fcu); }
void guest_fn_dc519_x(uint32_t first, uint32_t second) { native_menu_boundary(0x000dc519u); }
uint8_t guest_link_check_a(ef_addr32 record, uint32_t value) { native_menu_boundary(0x0008c09cu); return 0; }
uint8_t guest_link_check_b(ef_addr32 record, uint32_t value) { native_menu_boundary(0x00090050u); return 0; }
double sqrt_branch_11af14(double a) { native_menu_boundary(0x0011af14u); return 0; }
void update_globals_1198ec(void) { native_menu_boundary(0x001198ecu); }
void draw_debug_counters_404bc(void) { native_menu_boundary(0x000404bcu); }
/* END GENERATED */
