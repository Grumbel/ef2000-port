/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Keyboard, mouse and joystick polling. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xac854, 297 bytes. Poll the pointer device: when byte 0x41f2e1 is set read the motion counters and the button bits (copied to 0x41f2f1, with bit 0 to 0x41f2f2, bit 1 to 0x41f2f0 and bit 2 to 0x41f2f3); then move the cursor (0x13725e, 0x137260) either by the motion or, when 0xce08c returns 1, to the pointer position reported by the service (0xcdfe8). The word 0x41eec2 gains 8 * (|dx| + |dy|) - 0x20, clamped to 0..0x2ff; when its 0x300 bits change and word 0x41eede is zero the default video entry is reselected (0xaca14). Finally clamp the cursor (0xac7f0). */
void poll_pointer_device_ac854(void)
{
    uint16_t dx = 0u;
    uint16_t dy = 0u;
    uint16_t tmp = 0u;
    uint16_t old = g_pointer_motion_level;
    uint32_t t;
    uint32_t s;
    if (g_ui_pointer_device_enabled != 0u) {
        uint8_t bt;
        mouse_read_motion_ce02c((uint32_t)(uintptr_t)&dx, (uint32_t)(uintptr_t)&dy);
        bt = (uint8_t)mouse_read_buttons_ce064();
        EF_U8(0x0041f2f1u) = bt;
        EF_U8(0x0041f2f2u) = bt & 1u;
        EF_U8(0x0041f2f0u) = bt & 2u;
        EF_U8(0x0041f2f3u) = bt & 4u;
    }
    if (get_global_ce08c() == 1u) {
        query_pointer_cdfe8(0x0013725eu, 0x00137260u, (uint32_t)(uintptr_t)&tmp);
    } else {
        g_ui_cursor_x = (uint16_t)((uint16_t)g_ui_cursor_x + dx);
        g_ui_cursor_y = (uint16_t)((uint16_t)g_ui_cursor_y + dy);
    }
    t = abs_a28f2((int16_t)dx);
    s = abs_a28f2((int16_t)dy) + t;
    g_pointer_motion_level = (uint16_t)(g_pointer_motion_level + (s * 8u - 0x20u));
    if ((int16_t)g_pointer_motion_level < 0)
        g_pointer_motion_level = 0u;
    if ((int16_t)g_pointer_motion_level > 0x2ff)
        g_pointer_motion_level = 0x2ffu;
    if ((int16_t)(old & 0x300u) != (int16_t)(g_pointer_motion_level & 0x300u) && g_default_entry_override == 0u)
        select_default_video_aca14();
    clamp_cursor_ac7f0();
}

/* 0xcd3c0, 83 bytes. Send the byte VALUE to the keyboard controller (port 0x60) and wait for the 0xfa acknowledge, retrying up to three times: wait for the input buffer to empty (port 0x64 bit 1 clear), write, wait for output data (bit 0 set) and read the answer. */
void send_keyboard_byte_cd3c0(uint32_t value)
{
    uint32_t tries;
    for (tries = 0u; tries < 3u; tries++) {
        while (inp_9c430(0x64u) & 2u)
            ;
        outp_117b0c(0x60u, value & 0xffu);
        while (!(inp_9c430(0x64u) & 1u))
            ;
        if ((inp_9c430(0x60u) & 0xffu) == 0xfau)
            break;
    }
}

/* 0xcd414, 27 bytes. Set the keyboard LEDs: command 0xed followed by the LED mask byte, with interrupts disabled. */
void set_keyboard_leds_cd414(uint32_t mask)
{
    /* Otherwise the keyboard interrupt may take the answer from the port. */
    disable_interrupts_11f2d3();
    send_keyboard_byte_cd3c0(0xedu);
    send_keyboard_byte_cd3c0(mask & 0xffu);
    enable_interrupts_11f2d5();
}

/* 0xd6694, 46 bytes. Poll the game port six times, enough to fill the
 * averages; 0 when it does not answer, otherwise -1. */
uint32_t fill_gameport_samples(void)
{
    if (guest_fn_d66c2_x() == 0u)
        return 0u;
    guest_fn_d66c2_x();
    guest_fn_d66c2_x();
    guest_fn_d66c2_x();
    guest_fn_d66c2_x();
    guest_fn_d66c2_x();
    return 0xffffffffu;
}

/* 0xd6b80, 268 bytes. Read an axis from the latched position 0x420dac against the calibration words 0x420db8 (centre), 0x420da8 (max) and 0x420dc0 (min) when bit 4 of byte 0x15bac0 is set (otherwise return 0): ratio = (centre - pos) / (pos <= centre ? max - pos : pos - min), squared with its sign kept (-ratio * |ratio|) times the double 0x18f914; if that float is not above the float 0x18f91c the value becomes -1.0, it is capped at 1.0, negated and stored as a float at OUT (EAX). Returns 1 when written. */
uint8_t read_axis_d6b80(ef_addr32 out)
{
    int32_t pos = (int32_t)EF_U32(0x00420dacu);
    int32_t centre = (int32_t)EF_U32(0x00420db8u);
    int32_t a, b;
    float ratio, shaped, thr;
    double k, v, x;
    if ((g_joystick_axes_present & 0x4u) == 0u)
        return 0u;
    a = centre - pos;
    if (centre >= pos)
        b = (int32_t)EF_U32(0x00420da8u) - pos;
    else
        b = pos - (int32_t)EF_U32(0x00420dc0u);
    ratio = (float)((double)a / (double)b);
    k = 1.1;
    thr = -1.0f;
    shaped = (float)((-(double)ratio * abs_double_b427c((double)ratio)) * k);
    if (shaped > thr)
        v = (double)shaped;
    else
        v = -1.0;
    if (1.0 > v)
        x = v;
    else
        x = 1.0;
    {
        float o = (float)(-x);
        memcpy(ef_guest_memory_ptr(out), &o, sizeof o);
    }
    EF_U32(0x00420dacu) = (uint32_t)pos;
    return 1u;
}

/* 0xd6cac, 176 bytes. Read the throttle axis: when the first joystick axis
 * is present store 1 less its reading (as a share of the full range, 0..1)
 * as a float at OUT and return 1; otherwise return 0. */
uint8_t read_throttle_axis(uint32_t out)
{
    float r;
    double v, t;
    if (!(g_joystick_axes_present & 1u))
        return 0u;
    r = (float)((double)(int32_t)EF_U32(0x00420db0u) / (double)(int32_t)EF_U32(0x00420db4u));
    v = (0.0 < (double)r) ? (double)r : 0.0;
    if (1.0 > v)
        t = (0.0 < (double)r) ? (double)r : 0.0;
    else
        t = 1.0;
    *(float *)ef_guest_memory_ptr(out) = (float)(1.0 - t);
    return 1u;
}

/* 0xddae0, 232 bytes. Poll the mouse: add the motion (0xce02c) to the pointer words 0x425fc8 (x) and 0x425fc6 (y), clamp x to the dword range 0x15bdc0..0x15bdc4 and y to 0x15bdc8..0x15bdcc (an out-of-range value is replaced by the limit), read the button word (0xce064) into 0x425fc4 and split bits 1, 2 and 4 into the bytes 0x425fcc, 0x425fca and 0x425fcb. */
void poll_mouse_ddae0(void)
{
    int32_t d[2];
    uint16_t x, y;
    mouse_read_motion_ce02c((uint32_t)(uintptr_t)&d[0], (uint32_t)(uintptr_t)&d[1]);
    x = (uint16_t)((uint16_t)g_menu_cursor_x + (uint16_t)d[0]);
    y = (uint16_t)((uint16_t)g_menu_cursor_y + (uint16_t)d[1]);
    g_menu_cursor_x = x;
    g_menu_cursor_y = y;
    if ((int32_t)g_menu_cursor_x < (int32_t)g_view_clip_left)
        g_menu_cursor_x = (uint16_t)g_view_clip_left;
    if ((int32_t)g_menu_cursor_x > (int32_t)g_view_clip_right)
        g_menu_cursor_x = (uint16_t)g_view_clip_right;
    if ((int32_t)g_menu_cursor_y < (int32_t)g_view_clip_top)
        g_menu_cursor_y = (uint16_t)g_view_clip_top;
    if ((int32_t)g_menu_cursor_y > (int32_t)g_view_clip_bottom)
        g_menu_cursor_y = (uint16_t)g_view_clip_bottom;
    g_menu_mouse_buttons = (uint16_t)mouse_read_buttons_ce064();
    g_gameport_cursor_primary_button = (uint8_t)(EF_U8(0x00425fc4u) & 1u);
    g_gameport_cursor_secondary_button = (uint8_t)(EF_U8(0x00425fc4u) & 2u);
    EF_U8(0x00425fcbu) = (uint8_t)(EF_U8(0x00425fc4u) & 4u);
}

/* 0x1101e3, 5 bytes. Implicit-register fragment (EAX, EDX): returns immediately when EDX is zero, otherwise falls into the key translator 0x1101e8 with EAX; the result (EAX, -1 after translation) is returned. When EDX is zero EAX is passed through unchanged. */
int32_t translate_key_if_1101e3(uint32_t code, uint32_t flag)
{
    if (flag == 0u) {
        return (int32_t)code;
    }
    return report_dos_error_1101e8(code);
}

/* 0x97f90, 110 bytes. Install the MIDI driver when music is available,
 * choose the tune records for its device, install the two music handlers and
 * take the music mode from the settings. */
void start_midi_music(void)
{
    uint32_t device = 0xffffffffu;

    EF_U32(0x0015b964u) = EF_LOCALIZED(0x00130eadu);
    if (g_music_available != 0)
        device = guest_fn_d5d18(0x0018ad04u);
    if (device != 0xffffffffu) {
        if (device == 0)
            g_tune_records = 0x0012dd10u;
        else
            g_tune_records = 0x0012dd54u;
    }
    EF_U32(0x0012dd04u) = 0x00098134u;
    EF_U32(0x0012dd08u) = 0x00098144u;
    g_music_mode = g_music_available;
}

/* 0xac7f0, 97 bytes. Clamp the cursor (0x13725e, 0x137260) into the window rectangle. */
void clamp_cursor_ac7f0(void)
{
    int16_t y = g_ui_cursor_y;
    int16_t x = g_ui_cursor_x;

    if (!(x >= (int16_t)EF_U16(0x00137950u)))
        x = (int16_t)EF_U16(0x00137950u);
    if (!(x < (int16_t)EF_U16(0x00137954u)))
        x = (int16_t)(EF_U16(0x00137954u) - 1);
    if (!(y >= (int16_t)EF_U16(0x00137952u)))
        y = (int16_t)EF_U16(0x00137952u);
    if (!(y < (int16_t)EF_U16(0x00137956u)))
        y = (int16_t)(EF_U16(0x00137956u) - 1);
    g_ui_cursor_x = (uint16_t)x;
    g_ui_cursor_y = (uint16_t)y;
}

/* 0xcd554, 146 bytes. Drain the pending key table, release the buffers and restore the page. */
void restore_page_cd554(void)
{
    uint32_t spin;
    uint32_t i;
    uint32_t pending;

    if (g_input_service_state == 0 || g_input_service_state == 2)
        return;
    for (spin = 0; spin < 100000u; spin++) {
        pending = 0;
        for (i = 1; i < 0x80; i++)
            if (EF_U8(0x0041f790u + i) != 0)
                pending++;
        if (pending == 0)
            break;
    }
    guest_fn_6b8_w(EF_U32(0x0041f828u));
    guest_fn_6b8_w(EF_U32(0x0041f82cu));
    guest_fn_7b4_w(EF_U32(0x0041f824u));
    guest_fn_cd414_w((EF_U8(g_runtime_segment_base + 0x417u) >> 4) & 7);
    g_input_service_state = 2;
}

/* 0xcdfe8, 68 bytes. Query service 0x33 sub-function 3 through 0x8b8 and return the low three bits of the status, half the x value and the y value. */
void query_pointer_cdfe8(ef_addr32 x_out, ef_addr32 y_out, ef_addr32 buttons_out)
{
    g_mouse_int_eax = 3u;
    guest_fn_8b8(0x33u, 0x004201b0u);
    EF_U16(buttons_out) = (uint16_t)(EF_U8(0x004201c0u) & 7u);
    EF_U16(x_out) = (uint16_t)((int32_t)EF_S32(0x004201c8u) >> 1);
    EF_U16(y_out) = EF_U16(0x004201c4u);
}

/* 0x97f70, 21 bytes. Result of 0x9c858, or 0x18acb0 when it returns 0. */
uint32_t pointer_or_default(void)
{
    uint32_t value = guest_current_pointer();
    if (value == 0)
        value = 0x0018acb0u;
    return value;
}

/* 0xcd430, 161 bytes. Clear the key state tables and set the default scan codes. */
void init_keyboard_tables(void)
{
    uint32_t i = 0;
    do {
        ++i;
        EF_U8(0x0041f78fu + i) = 0;
        EF_U8(0x0041f70fu + i) = 0;
    } while ((int32_t)i < 0x80);
    EF_U8(0x0041f722u) = 0;
    EF_U8(0x0041f72cu) = 0x1c;
    EF_U8(0x0041f72du) = 0x1d;
    EF_U8(0x0041f748u) = 0x38;
    EF_U8(0x0041f758u) = 0x79;
    EF_U8(0x0041f745u) = 0x35;
    EF_U8(0x0041f757u) = 0x73;
    EF_U8(0x0041f75bu) = 0x75;
    EF_U8(0x0041f759u) = 0x77;
    EF_U8(0x0041f75du) = 0x78;
    EF_U8(0x0041f75fu) = 0x72;
    EF_U8(0x0041f761u) = 0x76;
    EF_U8(0x0041f763u) = 0x70;
    EF_U8(0x0041f760u) = 0x71;
    EF_U8(0x0041f762u) = 0x74;
    EF_U8(0x0041f73au) = 0;
    EF_U8(0x0041f746u) = 0;
}

/* 0xcd4d4, 125 bytes. Initialize keyboard input, its two request buffers and
 * timer; install the restore-page callback on the first initialization. */
void initialize_input_services_cd4d4(void)
{
    uint16_t code_selector = (uint16_t)guest_seg_x(1u);
    uint16_t data_selector = (uint16_t)guest_seg_x(3u);

    if (g_input_service_state != 1u) {
        set_keyboard_leds_cd414(0u);
        init_keyboard_tables();
        (void)store_selector_fe610();
        EF_U32(0x0041f828u) = start_request_628(0x000fe61fu,
                                                   code_selector, 0xd5);
        EF_U32(0x0041f82cu) = start_request_628(0x0041f833u,
                                                   data_selector, 0x118);
        EF_U32(0x0041f824u) = start_timer_734(9u, 0u, 0x000fe61fu,
                                               code_selector);
        if (g_input_service_state == 0u)
            guest_fn_9c3cf(0x000cd554u);
        g_input_service_state = 1u;
    }
#if defined(EF_DECOMP_NATIVE)
    {
        extern void ef_decomp_x32_after_input(void);
        ef_decomp_x32_after_input();
    }
#endif
}

/* 0xcdf60, 72 bytes. Query the mouse driver once and cache the button count. */
uint16_t mouse_button_count_cdf60(void)
{
    if (EF_U8(0x0015b760u) == 0) {
        g_mouse_int_eax = 0;
        g_mouse_int_ebx = 0;
        guest_fn_8b8(0x33, 0x004201b0u);
        if (g_mouse_int_eax != 0)
            EF_U16(0x0015b762u) = (uint16_t)(EF_U8(0x004201c0u) & 3u);
    }
    return EF_U16(0x0015b762u);
}

/* 0xce02c, 54 bytes. Mouse function 0xb: read motion counters into two outputs. */
void mouse_read_motion_ce02c(ef_addr32 out_x, ef_addr32 out_y)
{
    g_mouse_int_eax = 0xb;
    guest_fn_8b8(0x33, 0x004201b0u);
    EF_U16(out_x) = EF_U16(0x004201c8u);
    EF_U16(out_y) = EF_U16(0x004201c4u);
}

/* 0xce064, 39 bytes. Mouse function 3: button state. */
uint32_t mouse_read_buttons_ce064(void)
{
    g_mouse_int_eax = 3;
    guest_fn_8b8(0x33, 0x004201b0u);
    return EF_U8(0x004201c0u) & 7u;
}
