/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* SDL3 gamepad flight profile (latched throttle, LB/RB shoulder chords,
 * Start overlay toggle, Back game Esc) and raw axis remapping for ef2000-modern. */

#include "gamepad.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "decomp_sdl.h"
#include "decomp_startup.h"
#include "overlay.h"
#include "startup_report.h"
#include "video_gl.h"

#define STICK_DEADZONE 4915 /* ~15% of 32767 (PAD-6) */

static struct {
    SDL_Window *window;
    ef_gamepad_options opts;
    int index;                  /* -1 = first usable, >=0 = explicit device index */
    int initialized;
    SDL_Gamepad *gamepad;
    SDL_Joystick *stick;
    Uint64 next_probe_ns;
    Uint64 last_sample_ns;
    Uint64 next_trace_ns;
    double throttle;            /* 0.0 .. 1.0, starts at 0.5 */
    uint8_t held_scancodes[4];  /* PC set-1 make codes held by LB/RB chords */
    uint8_t face_mode[4];       /* 0 = idle, 1 = gameport button, 2 = chord key (PAD-5) */
    int last_start;
    int last_back;
    int last_east;
    int back_sent_esc;
    int16_t last_axes[4];
    uint8_t last_buttons;
    int last_count;
} gp;

static void send_chord_key(uint8_t pc_code, int down)
{
    if (!pc_code)
        return;
    ef_decomp_key_scan((uint8_t)(pc_code | (down ? 0 : 0x80u)));
}

static void release_chord_keys(void)
{
    for (int i = 0; i < 4; ++i) {
        if (gp.held_scancodes[i]) {
            send_chord_key(gp.held_scancodes[i], 0);
            gp.held_scancodes[i] = 0;
        }
        gp.face_mode[i] = 0;
    }
    if (gp.back_sent_esc) {
        send_chord_key(0x01, 0);
        gp.back_sent_esc = 0;
    }
}

static void close_device(void)
{
    release_chord_keys();
    if (gp.gamepad) {
        SDL_CloseGamepad(gp.gamepad);
        gp.gamepad = NULL;
    }
    if (gp.stick) {
        SDL_CloseJoystick(gp.stick);
        gp.stick = NULL;
    }
    gp.last_sample_ns = 0;
    gp.last_start = 0;
    gp.last_back = 0;
    gp.last_east = 0;
}

static void probe_device(int startup)
{
    Uint64 now;
    int count = 0;
    SDL_JoystickID *ids;

    if (gp.gamepad && !SDL_GamepadConnected(gp.gamepad)) {
        close_device();
        fprintf(stderr, "ef2000-modern: gamepad disconnected\n");
    }
    if (gp.stick && !SDL_JoystickConnected(gp.stick)) {
        close_device();
        fprintf(stderr, "ef2000-modern: joystick disconnected\n");
    }
    if (gp.gamepad || gp.stick)
        return;

    now = SDL_GetTicksNS();
    if (!startup && now < gp.next_probe_ns)
        return;
    gp.next_probe_ns = now + SDL_NS_PER_SECOND;

    ids = SDL_GetJoysticks(&count);
    for (int i = 0; i < count; ++i) {
        SDL_JoystickID id;
        if (gp.index >= 0 && gp.index != i)
            continue;
        id = ids[i];
        if (SDL_IsGamepad(id))
            gp.gamepad = SDL_OpenGamepad(id);
        if (!gp.gamepad)
            gp.stick = SDL_OpenJoystick(id);
        if (gp.gamepad || gp.stick) {
            if (gp.gamepad) {
                report_gamepad(gp.gamepad);
            } else {
                fprintf(stderr, "input: joystick %d, %s, %d axes (raw)\n",
                        i, SDL_GetJoystickName(gp.stick) ? SDL_GetJoystickName(gp.stick) : "unknown",
                        gp.opts.axis_count);
            }
            break;
        }
    }
    SDL_free(ids);
    if (startup && !gp.gamepad && !gp.stick && gp.index >= 0)
        fprintf(stderr, "ef2000-modern: joystick %d unavailable, using keyboard\n", gp.index);
}

static int16_t clamp_axis(int v)
{
    if (v < -32768) return -32768;
    if (v > 32767) return 32767;
    return (int16_t)v;
}

/* PAD-6: 15% dead zone, rescaled smoothly so there is no jump at its edge. */
static int rescale_deadzone(int v, int deadzone)
{
    int sign = v < 0 ? -1 : 1;
    int mag = abs(v);
    if (mag <= deadzone)
        return 0;
    if (mag >= 32767)
        return sign * 32767;
    return sign * (int)((double)(mag - deadzone) * 32767.0 / (double)(32767 - deadzone) + 0.5);
}

static int sample_hook(int16_t out_axes[4], uint8_t *out_buttons)
{
    static const SDL_GamepadAxis gp_axes[4] = {
        SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY,
        SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY
    };
    static const SDL_GamepadButton gp_buttons[4] = {
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST,
        SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH
    };
    /* PC set-1 make codes:
     * LB + A/B/X/Y -> G(0x22), B(0x30), E(0x12), R(0x13)
     * RB + A/B/X/Y -> C(0x2e), Enter(0x1c), Backspace(0x0e), F4(0x3e) */
    static const uint8_t lb_codes[4] = { 0x22, 0x30, 0x12, 0x13 };
    static const uint8_t rb_codes[4] = { 0x2e, 0x1c, 0x0e, 0x3e };

    /* VR-14 / PAD-6: keep gamepad active without window focus while in VR. */
    int allow_input = (ef_video_gl.mode == EF_VIEW_HEADSET) ||
                      (gp.window && (SDL_GetWindowFlags(gp.window) & SDL_WINDOW_INPUT_FOCUS) != 0);
    int ov_open = ef_overlay_visible();
    int count = 0;
    Uint64 now = SDL_GetTicksNS();

    memset(out_axes, 0, sizeof(int16_t) * 4);
    *out_buttons = 0;

    if (!gp.initialized)
        return 0;

    probe_device(0);

    if (gp.gamepad && gp.opts.flight_profile) {
        /* PAD-4 / KEY-8: Start opens/closes the port overlay; Back sends Esc. */
        int start = allow_input && SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_START);
        int back = allow_input && SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_BACK);
        int east = allow_input && SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_EAST);
        int lx = 0, ly = 0, rx = 0, ry = 0;
        int face[4] = {0}, ls = 0, rs = 0;
        int rudder, throttle_in;
        double dt = 0.0, defl;
        const uint8_t *layer;
        int modified;

        if (start && !gp.last_start) {
            ef_overlay_toggle();
            ov_open = ef_overlay_visible();
            if (ov_open)
                release_chord_keys();
        }
        gp.last_start = start;

        /* KEY-8: B closes the overlay when it is open. */
        if (ov_open && east && !gp.last_east) {
            ef_overlay_toggle();
            ov_open = 0;
        }
        gp.last_east = east;

        if (ov_open) {
            if (gp.back_sent_esc) {
                send_chord_key(0x01, 0);
                gp.back_sent_esc = 0;
            }
            gp.last_back = back;
        } else {
            if (back != gp.last_back) {
                send_chord_key(0x01, back); /* PC set-1 Esc */
                gp.back_sent_esc = back;
                gp.last_back = back;
            }
        }

        if (allow_input && !ov_open) {
            lx = rescale_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFTX), STICK_DEADZONE);
            ly = rescale_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFTY), STICK_DEADZONE);
            rx = rescale_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_RIGHTX), STICK_DEADZONE);
            ry = rescale_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_RIGHTY), STICK_DEADZONE);
            for (int i = 0; i < 4; ++i)
                face[i] = SDL_GetGamepadButton(gp.gamepad, gp_buttons[i]) ? 1 : 0;
            ls = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) ? 1 : 0;
            rs = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) ? 1 : 0;
        }

        if (gp.last_sample_ns && now > gp.last_sample_ns) {
            dt = (double)(now - gp.last_sample_ns) / (double)SDL_NS_PER_SECOND;
            if (dt > 0.1) dt = 0.1;
        }
        gp.last_sample_ns = now;

        /* PAD-9: ignore small sideways movement while moving throttle. */
        throttle_in = ry;
        rudder = (throttle_in != 0 && abs(rx) < 12000) ? 0 : rx;
        /* PAD-8: throttle speed grows with square of deflection (~2 s idle to full). */
        defl = (double)throttle_in / 32767.0;
        gp.throttle -= defl * fabs(defl) * dt * 0.5;
        if (gp.throttle < 0.0) gp.throttle = 0.0;
        if (gp.throttle > 1.0) gp.throttle = 1.0;

        out_axes[0] = clamp_axis(lx);
        out_axes[1] = clamp_axis(ly);
        out_axes[2] = clamp_axis((int)(gp.throttle * 65535.0 + 0.5) - 32768);
        out_axes[3] = clamp_axis(rudder);
        count = 4;

        /* PAD-5: a button keeps the meaning it had when pressed, even if LB/RB
         * is released before the button itself. */
        layer = ls ? lb_codes : rb_codes;
        modified = ls || rs;
        for (int i = 0; i < 4; ++i) {
            if (!face[i]) {
                if (gp.held_scancodes[i]) {
                    send_chord_key(gp.held_scancodes[i], 0);
                    gp.held_scancodes[i] = 0;
                }
                gp.face_mode[i] = 0;
                continue;
            }
            if (gp.face_mode[i] == 0) {
                if (modified) {
                    gp.face_mode[i] = 2;
                    gp.held_scancodes[i] = layer[i];
                    send_chord_key(gp.held_scancodes[i], 1);
                } else {
                    gp.face_mode[i] = 1;
                }
            }
            if (gp.face_mode[i] == 1)
                *out_buttons |= (uint8_t)(1u << i);
        }
    } else if (gp.gamepad || gp.stick) {
        unsigned raw_axes = gp.stick ? (unsigned)SDL_max(0, SDL_GetNumJoystickAxes(gp.stick)) : 4u;
        for (int i = 0; i < gp.opts.axis_count && i < 4; ++i) {
            ef_axis_binding b = gp.opts.axes[i];
            int axis = 0;
            if (b.index >= raw_axes || (gp.gamepad && b.index >= 4u))
                break;
            if (allow_input && !ov_open) {
                axis = gp.gamepad ? SDL_GetGamepadAxis(gp.gamepad, gp_axes[b.index])
                                  : SDL_GetJoystickAxis(gp.stick, (int)b.index);
            }
            out_axes[count++] = clamp_axis(axis * b.direction);
        }
        if (allow_input && !ov_open) {
            unsigned raw_btns = gp.stick ? (unsigned)SDL_max(0, SDL_GetNumJoystickButtons(gp.stick)) : 4u;
            for (unsigned i = 0; i < 4u; ++i) {
                int pressed = gp.gamepad
                    ? SDL_GetGamepadButton(gp.gamepad, gp_buttons[i])
                    : (i < raw_btns && SDL_GetJoystickButton(gp.stick, (int)i));
                if (pressed)
                    *out_buttons |= (uint8_t)(1u << i);
            }
        }
    } else {
        release_chord_keys();
        gp.last_sample_ns = 0;
        gp.last_start = 0;
        gp.last_back = 0;
        gp.last_east = 0;
    }

    if (gp.opts.trace && now >= gp.next_trace_ns &&
        (count != gp.last_count || *out_buttons != gp.last_buttons ||
         memcmp(out_axes, gp.last_axes, sizeof(gp.last_axes)) != 0)) {
        fprintf(stderr, "ef2000-modern: joystick axes=");
        for (int i = 0; i < count; ++i)
            fprintf(stderr, "%s%d", i ? "," : "", (int)out_axes[i]);
        fprintf(stderr, " buttons=0x%x\n", (unsigned)*out_buttons);
        gp.last_count = count;
        gp.last_buttons = *out_buttons;
        memcpy(gp.last_axes, out_axes, sizeof(gp.last_axes));
        gp.next_trace_ns = now + SDL_NS_PER_SECOND / 4u;
    }

    return count;
}

static int init_hook(int index)
{
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "ef2000-modern: gamepad unavailable (%s)\n", SDL_GetError());
        return -1;
    }
    gp.index = index;
    gp.initialized = 1;
    gp.throttle = 0.5;
    probe_device(1);
    if (gp.gamepad && gp.opts.flight_profile)
        return 4;
    if (gp.gamepad || gp.stick)
        return gp.opts.axis_count;
    return 0;
}

void ef_gamepad_attach(SDL_Window *window, const ef_gamepad_options *options)
{
    memset(&gp, 0, sizeof(gp));
    gp.window = window;
    gp.throttle = 0.5;
    if (options) {
        gp.opts = *options;
    } else {
        gp.opts.flight_profile = 1;
        gp.opts.axis_count = 4;
        for (unsigned i = 0; i < 4u; ++i) {
            gp.opts.axes[i].index = i;
            gp.opts.axes[i].direction = 1;
        }
    }
    ef_decomp_sdl_set_joystick_init_hook(init_hook);
    ef_decomp_sdl_set_joystick_hook(sample_hook);
}

void ef_gamepad_close(void)
{
    ef_decomp_sdl_set_joystick_init_hook(NULL);
    ef_decomp_sdl_set_joystick_hook(NULL);
    close_device();
    gp.initialized = 0;
}

int ef_gamepad_flight_active(void)
{
    return gp.gamepad != NULL && gp.opts.flight_profile != 0;
}

int ef_gamepad_throttle_percent(void)
{
    return (int)(gp.throttle * 100.0 + 0.5);
}
