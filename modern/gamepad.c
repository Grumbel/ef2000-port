/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* SDL3 gamepad flight profile, 2D menu mouse emulation, and port-menu
 * navigation for ef2000-modern. */

#include "gamepad.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "decomp_sdl.h"
#include "decomp_startup.h"
#include "gamepad_map.h"
#include "overlay.h"
#include "pad_keys.h"
#include "scene_capture.h"
#include "startup_report.h"
#include "video_gl.h"
#ifdef EF_MODERN_OPENXR
#include "vr.h"
#endif

#define TRIGGER_ON      12000
#define TRIGGER_OFF     8000
#define MENU_STICK_ON   16384
#define MENU_STICK_OFF  10000
#define MENU_REPEAT_DELAY_NS (350ull * 1000000ull)
#define MENU_REPEAT_RATE_NS  (110ull * 1000000ull)
#define HELP_HUD_DELAY_NS    (180ull * 1000000ull)
#define BASE_CURSOR_PX_PER_S 360.0f

static struct {
    SDL_Window *window;
    ef_gamepad_options opts;
    int index;                  /* -1 = first usable, >=0 = explicit device index */
    int initialized;
    SDL_Gamepad *gamepad;
    SDL_Joystick *stick;
    char device_name[64];
    enum ef_pad_style style;
    Uint64 next_probe_ns;
    Uint64 last_sample_ns;
    Uint64 next_trace_ns;

    unsigned video_w, video_h;

    /* Flight profile state */
    ef_pad_keys keys;
    double throttle;            /* 0.0 .. 1.0, starts at 0.5 */
    int ab_armed_up;            /* stick centered at 100% -> next push engages AB */
    int ab_release_lock;        /* pulled back from AB -> wait for center before thrust drops */
    int throttle_key_dir;       /* -1 = minus held, +1 = equals held, 0 = none */
    int rudder_key_dir;         /* -1 = left ('.') held, +1 = right (',') held, 0 = none */
    int in_flight_prev;
    int trigger_digital[2];     /* LT/RT digital state in shifted layers */
    Uint64 shift_held_since_ns;

    /* Menu navigation state */
    int last_start;
    int last_guide;
    int wait_release_after_menu; /* MENU-4: ignore game input until closing button released */
    int menu_dir_held[4];       /* up, down, left, right */
    Uint64 menu_dir_next_ns[4];
    int menu_btn_last[2];       /* A, B */

    /* 2D menu mouse emulation state */
    float cursor_x, cursor_y;
    int cursor_inited;
    int mouse_l_last, mouse_r_last;
    int menu_key_last[3];       /* X=Enter, Y=Space, Back=Esc */
    int menu_l3_last;

    /* Trace state */
    int16_t last_axes[4];
    uint8_t last_buttons;
    int last_count;
} gp;

static void send_scan_byte(uint8_t byte)
{
    ef_decomp_key_scan(byte);
}

static void on_recenter(void)
{
#ifdef EF_MODERN_OPENXR
    if (ef_video_gl.mode == EF_VIEW_HEADSET) {
        ef_vr_recentre();
        return;
    }
#endif
    /* Outside VR: KP 8 restores forward cockpit/HUD view. */
    ef_decomp_key_scan(EF_SC_KP8);
    ef_decomp_key_scan((uint8_t)(EF_SC_KP8 | 0x80u));
}

static void send_menu_key_edge(uint8_t code, int down)
{
    ef_decomp_key_scan((uint8_t)(code | (down ? 0u : 0x80u)));
}

static void release_menu_emulation(void)
{
    static const uint8_t menu_codes[3] = { EF_SC_ENTER, EF_SC_SPACE, EF_SC_ESC };
    for (int i = 0; i < 3; ++i) {
        if (gp.menu_key_last[i]) {
            send_menu_key_edge(menu_codes[i], 0);
            gp.menu_key_last[i] = 0;
        }
    }
    if (gp.mouse_l_last || gp.mouse_r_last) {
        float mx = 0.0f, my = 0.0f;
        uint32_t btns = 0;
        ef_decomp_sdl_get_mouse(&mx, &my, &btns);
        ef_decomp_sdl_set_mouse(mx, my, 0u);
        gp.mouse_l_last = 0;
        gp.mouse_r_last = 0;
    }
    gp.menu_l3_last = 0;
}

static void set_throttle_key_dir(int dir)
{
    if (dir == gp.throttle_key_dir)
        return;
    if (gp.throttle_key_dir > 0)
        ef_decomp_key_scan((uint8_t)(EF_SC_EQUALS | 0x80u));
    else if (gp.throttle_key_dir < 0)
        ef_decomp_key_scan((uint8_t)(EF_SC_MINUS | 0x80u));
    if (dir > 0)
        ef_decomp_key_scan(EF_SC_EQUALS);
    else if (dir < 0)
        ef_decomp_key_scan(EF_SC_MINUS);
    gp.throttle_key_dir = dir;
}

static void set_rudder_key_dir(int dir)
{
    if (dir == gp.rudder_key_dir)
        return;
    if (gp.rudder_key_dir > 0)
        ef_decomp_key_scan((uint8_t)(EF_SC_COMMA | 0x80u));
    else if (gp.rudder_key_dir < 0)
        ef_decomp_key_scan((uint8_t)(EF_SC_PERIOD | 0x80u));
    if (dir > 0)
        ef_decomp_key_scan(EF_SC_COMMA);
    else if (dir < 0)
        ef_decomp_key_scan(EF_SC_PERIOD);
    gp.rudder_key_dir = dir;
}

static void release_all_flight_inputs(void)
{
    ef_pad_keys_release(&gp.keys);
    set_throttle_key_dir(0);
    set_rudder_key_dir(0);
    gp.trigger_digital[0] = 0;
    gp.trigger_digital[1] = 0;
    gp.shift_held_since_ns = 0;
}

static enum ef_pad_style detect_pad_style(SDL_Gamepad *pad)
{
    SDL_GamepadType type = SDL_GetGamepadType(pad);
    switch (type) {
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5:
        return EF_PAD_SONY;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return EF_PAD_NINTENDO;
    default:
        return EF_PAD_XBOX;
    }
}

static void close_device(int unexpected)
{
    release_all_flight_inputs();
    release_menu_emulation();
    if (gp.gamepad) {
        SDL_CloseGamepad(gp.gamepad);
        gp.gamepad = NULL;
    }
    if (gp.stick) {
        SDL_CloseJoystick(gp.stick);
        gp.stick = NULL;
    }
    gp.device_name[0] = '\0';
    gp.style = EF_PAD_XBOX;
    gp.last_sample_ns = 0;
    gp.last_start = 0;
    gp.last_guide = 0;
    memset(gp.menu_dir_held, 0, sizeof(gp.menu_dir_held));
    memset(gp.menu_btn_last, 0, sizeof(gp.menu_btn_last));

    /* KEY-9: unplugging during flight pauses by opening the port menu. */
    if (unexpected && ef_scene_in_flight() && !ef_overlay_visible())
        ef_overlay_toggle();
}

static void probe_device(int startup)
{
    Uint64 now;
    int count = 0;
    SDL_JoystickID *ids;

    if (gp.gamepad && !SDL_GamepadConnected(gp.gamepad)) {
        fprintf(stderr, "ef2000-modern: gamepad disconnected\n");
        close_device(1);
    }
    if (gp.stick && !SDL_JoystickConnected(gp.stick)) {
        fprintf(stderr, "ef2000-modern: joystick disconnected\n");
        close_device(1);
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
                const char *name = SDL_GetGamepadName(gp.gamepad);
                snprintf(gp.device_name, sizeof(gp.device_name), "%s",
                         name ? name : "Gamepad");
                gp.style = detect_pad_style(gp.gamepad);
                report_gamepad(gp.gamepad);
            } else {
                const char *name = SDL_GetJoystickName(gp.stick);
                snprintf(gp.device_name, sizeof(gp.device_name), "%s",
                         name ? name : "Joystick");
                gp.style = EF_PAD_XBOX;
                fprintf(stderr, "input: joystick %d, %s, %d axes (raw)\n",
                        i, gp.device_name, gp.opts.axis_count);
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

static int any_menu_close_button_held(void)
{
    if (!gp.gamepad)
        return 0;
    return SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_SOUTH) ||
           SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_EAST) ||
           SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_START) ||
           SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_GUIDE);
}

/* Drive the port's own menu while it is open (MENU-3 / KEY-8 / KEY-9). */
static void drive_port_menu(Uint64 now, int allow_input)
{
    int lx = 0, ly = 0;
    int dirs[4] = {0, 0, 0, 0}; /* up, down, left, right */
    int btn_a = 0, btn_b = 0;
    static const enum ef_menu_key dir_keys[4] = {
        EF_MENU_UP, EF_MENU_DOWN, EF_MENU_LEFT, EF_MENU_RIGHT
    };

    if (allow_input && gp.gamepad) {
        lx = SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFTX);
        ly = SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFTY);
        dirs[0] = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP) ||
                  (ly < -(gp.menu_dir_held[0] ? MENU_STICK_OFF : MENU_STICK_ON));
        dirs[1] = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) ||
                  (ly > (gp.menu_dir_held[1] ? MENU_STICK_OFF : MENU_STICK_ON));
        dirs[2] = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT) ||
                  (lx < -(gp.menu_dir_held[2] ? MENU_STICK_OFF : MENU_STICK_ON));
        dirs[3] = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) ||
                  (lx > (gp.menu_dir_held[3] ? MENU_STICK_OFF : MENU_STICK_ON));
        btn_a = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_SOUTH) ? 1 : 0;
        btn_b = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_EAST) ? 1 : 0;
    }

    for (int i = 0; i < 4; ++i) {
        if (dirs[i]) {
            if (!gp.menu_dir_held[i]) {
                gp.menu_dir_held[i] = 1;
                gp.menu_dir_next_ns[i] = now + MENU_REPEAT_DELAY_NS;
                ef_overlay_menu_key(dir_keys[i]);
            } else if (now >= gp.menu_dir_next_ns[i]) {
                gp.menu_dir_next_ns[i] = now + MENU_REPEAT_RATE_NS;
                ef_overlay_menu_key(dir_keys[i]);
            }
        } else {
            gp.menu_dir_held[i] = 0;
        }
    }

    if (btn_a && !gp.menu_btn_last[0]) {
        ef_overlay_menu_key(EF_MENU_SELECT);
        if (!ef_overlay_visible())
            gp.wait_release_after_menu = 1;
    }
    gp.menu_btn_last[0] = btn_a;

    if (btn_b && !gp.menu_btn_last[1]) {
        ef_overlay_menu_key(EF_MENU_BACK);
        if (!ef_overlay_visible())
            gp.wait_release_after_menu = 1;
    }
    gp.menu_btn_last[1] = btn_b;
}

/* Mouse emulation & menu shortcuts on EF2000's own 2D screens (PAD-2 / PAD-12). */
static void drive_game_menu_mouse(double dt, int allow_input)
{
    static const uint8_t menu_codes[3] = { EF_SC_ENTER, EF_SC_SPACE, EF_SC_ESC };
    int lx = 0, ly = 0;
    int dup = 0, ddown = 0, dleft = 0, dright = 0;
    int lb = 0, rb = 0, l3 = 0;
    int btn_a = 0, btn_b = 0;
    int keys[3] = {0, 0, 0};
    float vx = 0.0f, vy = 0.0f;
    float max_x = (float)(gp.video_w ? gp.video_w - 1u : 639u);
    float max_y = (float)(gp.video_h ? gp.video_h - 1u : 399u);
    float speed_scale = (float)gp.opts.mouse_speed / 100.0f;
    int moved = 0;

    if (allow_input && gp.gamepad) {
        lx = ef_gamepad_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFTX),
                                 EF_STICK_DEADZONE);
        ly = ef_gamepad_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFTY),
                                 EF_STICK_DEADZONE);
        dup = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP) ? 1 : 0;
        ddown = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) ? 1 : 0;
        dleft = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT) ? 1 : 0;
        dright = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) ? 1 : 0;
        lb = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) ? 1 : 0;
        rb = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) ? 1 : 0;
        l3 = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK) ? 1 : 0;
        btn_a = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_SOUTH) ? 1 : 0;
        btn_b = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_EAST) ? 1 : 0;
        keys[0] = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_WEST) ? 1 : 0;
        keys[1] = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_NORTH) ? 1 : 0;
        keys[2] = SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_BACK) ? 1 : 0;
    }

    if (speed_scale < 0.4f) speed_scale = 0.4f;
    if (speed_scale > 2.0f) speed_scale = 2.0f;
    if (lb && !rb) speed_scale *= 0.4f;
    else if (rb && !lb) speed_scale *= 1.8f;

    /* Scale cursor speed gently for 320x200 vs 640x400 screens. */
    float base_speed = BASE_CURSOR_PX_PER_S * speed_scale * ((max_x + 1.0f) / 640.0f);
    if (lx != 0 || ly != 0) {
        float nx = (float)lx / 32767.0f;
        float ny = (float)ly / 32767.0f;
        /* Fine precision near center, fast travel at full deflection. */
        vx = (0.35f * nx + 0.65f * nx * fabsf(nx)) * base_speed;
        vy = (0.35f * ny + 0.65f * ny * fabsf(ny)) * base_speed;
    }
    if (dleft || dright || dup || ddown) {
        float dspeed = base_speed * 0.55f;
        vx += (float)(dright - dleft) * dspeed;
        vy += (float)(ddown - dup) * dspeed;
    }

    if (vx != 0.0f || vy != 0.0f || (l3 && !gp.menu_l3_last) ||
        btn_a != gp.mouse_l_last || btn_b != gp.mouse_r_last) {
        float mx = 0.0f, my = 0.0f;
        uint32_t mbtns = 0;
        ef_decomp_sdl_get_mouse(&mx, &my, &mbtns);
        /* Pick up from the real mouse position if the player moved it (PAD-1). */
        if (!gp.cursor_inited || fabsf(mx - gp.cursor_x) > 1.5f || fabsf(my - gp.cursor_y) > 1.5f) {
            gp.cursor_x = mx;
            gp.cursor_y = my;
            gp.cursor_inited = 1;
        }
        if (l3 && !gp.menu_l3_last) {
            gp.cursor_x = (max_x + 1.0f) * 0.5f;
            gp.cursor_y = (max_y + 1.0f) * 0.5f;
            moved = 1;
        }
        if (vx != 0.0f || vy != 0.0f) {
            gp.cursor_x += vx * (float)dt;
            gp.cursor_y += vy * (float)dt;
            if (gp.cursor_x < 0.0f) gp.cursor_x = 0.0f;
            if (gp.cursor_x > max_x) gp.cursor_x = max_x;
            if (gp.cursor_y < 0.0f) gp.cursor_y = 0.0f;
            if (gp.cursor_y > max_y) gp.cursor_y = max_y;
            moved = 1;
        }
        uint32_t new_btns = (btn_a ? 1u : 0u) | (btn_b ? 2u : 0u);
        if (moved || btn_a != gp.mouse_l_last || btn_b != gp.mouse_r_last) {
            ef_decomp_sdl_set_mouse(gp.cursor_x, gp.cursor_y, new_btns);
            gp.mouse_l_last = btn_a;
            gp.mouse_r_last = btn_b;
        }
    }
    gp.menu_l3_last = l3;

    for (int i = 0; i < 3; ++i) {
        if (keys[i] != gp.menu_key_last[i]) {
            send_menu_key_edge(menu_codes[i], keys[i]);
            gp.menu_key_last[i] = keys[i];
        }
    }
}

static void drive_flight_profile(Uint64 now, double dt, int allow_input,
                                 int16_t out_axes[4])
{
    static const struct {
        SDL_GamepadButton sdl;
        int gp_btn;
    } btn_map[] = {
        { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,  EF_GP_LB },
        { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, EF_GP_RB },
        { SDL_GAMEPAD_BUTTON_SOUTH,          EF_GP_A },
        { SDL_GAMEPAD_BUTTON_EAST,           EF_GP_B },
        { SDL_GAMEPAD_BUTTON_WEST,           EF_GP_X },
        { SDL_GAMEPAD_BUTTON_NORTH,          EF_GP_Y },
        { SDL_GAMEPAD_BUTTON_BACK,           EF_GP_BACK },
        { SDL_GAMEPAD_BUTTON_LEFT_STICK,     EF_GP_LSTICK },
        { SDL_GAMEPAD_BUTTON_RIGHT_STICK,    EF_GP_RSTICK },
        { SDL_GAMEPAD_BUTTON_DPAD_UP,        EF_GP_DUP },
        { SDL_GAMEPAD_BUTTON_DPAD_DOWN,      EF_GP_DDOWN },
        { SDL_GAMEPAD_BUTTON_DPAD_LEFT,      EF_GP_DLEFT },
        { SDL_GAMEPAD_BUTTON_DPAD_RIGHT,     EF_GP_DRIGHT },
    };

    int lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0;
    int rudder_analog = 0;
    int throttle_in = 0;

    if (allow_input && gp.gamepad) {
        lx = ef_gamepad_stick_curve(
            ef_gamepad_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFTX),
                                EF_STICK_DEADZONE),
            gp.opts.sensitivity);
        ly = ef_gamepad_stick_curve(
            ef_gamepad_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFTY),
                                EF_STICK_DEADZONE),
            gp.opts.sensitivity);
        rx = ef_gamepad_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_RIGHTX),
                                 EF_STICK_DEADZONE);
        ry = ef_gamepad_deadzone(SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_RIGHTY),
                                 EF_STICK_DEADZONE);
        lt = SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
        rt = SDL_GetGamepadAxis(gp.gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
        if (lt < 0) lt = 0;
        if (rt < 0) rt = 0;

        /* Update LB/RB first so new button presses in the same sample see them. */
        for (size_t i = 0; i < sizeof(btn_map) / sizeof(btn_map[0]); ++i) {
            bool down = SDL_GetGamepadButton(gp.gamepad, btn_map[i].sdl);
            ef_pad_keys_press(&gp.keys, btn_map[i].gp_btn, down);
        }

        /* LT / RT: analog rudder in base layer, digital actions when LB or RB held. */
        if (gp.keys.lb || gp.keys.rb) {
            int trig[2] = { lt, rt };
            int gp_trig[2] = { EF_GP_LT, EF_GP_RT };
            for (int t = 0; t < 2; ++t) {
                if (!gp.trigger_digital[t] && trig[t] > TRIGGER_ON) {
                    gp.trigger_digital[t] = 1;
                    ef_pad_keys_press(&gp.keys, gp_trig[t], true);
                } else if (gp.trigger_digital[t] && trig[t] < TRIGGER_OFF) {
                    gp.trigger_digital[t] = 0;
                    ef_pad_keys_press(&gp.keys, gp_trig[t], false);
                }
            }
        } else {
            /* Release any previously held shifted trigger actions. */
            if (gp.trigger_digital[0]) {
                gp.trigger_digital[0] = 0;
                ef_pad_keys_press(&gp.keys, EF_GP_LT, false);
            }
            if (gp.trigger_digital[1]) {
                gp.trigger_digital[1] = 0;
                ef_pad_keys_press(&gp.keys, EF_GP_RT, false);
            }
            int trig_diff = ef_gamepad_deadzone(rt - lt, EF_STICK_DEADZONE / 2);
            rudder_analog = ef_gamepad_stick_curve(trig_diff, gp.opts.sensitivity);
        }
    } else {
        release_all_flight_inputs();
    }

    /* Track LB/RB hold time for the optional help HUD. */
    if (gp.keys.lb || gp.keys.rb) {
        if (!gp.shift_held_since_ns)
            gp.shift_held_since_ns = now;
    } else {
        gp.shift_held_since_ns = 0;
    }

    /* Right stick: relative flight throttle (Y) and rudder (X) when unshifted,
     * keys when shifted. */
    int want_throttle_key = 0;
    if (ef_pad_keys_stick(&gp.keys, rx, ry)) {
        int stick_rudder;
        /* PAD-9: ignore small sideways deflection while moving throttle. */
        throttle_in = ry;
        stick_rudder = (throttle_in != 0 && abs(rx) < 12000) ? 0 : rx;
        stick_rudder = ef_gamepad_stick_curve(stick_rudder, gp.opts.sensitivity);
        if (abs(stick_rudder) > abs(rudder_analog))
            rudder_analog = stick_rudder;

        /* PAD-8: relative latched throttle with quadratic speed (~2s idle to full)
         * and afterburner detent at 100%. Also drives EF2000's =/- keys so
         * relative throttle works identically with or without EF2000.CFG. */
        if (throttle_in == 0) {
            if (gp.throttle >= 0.999)
                gp.ab_armed_up = 1;
            gp.ab_release_lock = 0;
        } else if (throttle_in < 0) {
            /* Pushing stick up (negative Y): increase throttle or engage AB. */
            if (gp.throttle >= 0.999 && gp.ab_armed_up && !gp.keys.afterburner) {
                ef_pad_keys_set_afterburner(&gp.keys, true);
                gp.ab_armed_up = 0;
            } else if (!gp.ab_release_lock) {
                double defl = (double)throttle_in / 32767.0;
                gp.throttle -= defl * fabs(defl) * dt * 0.5;
                if (gp.throttle >= 1.0) {
                    gp.throttle = 1.0;
                    gp.ab_armed_up = 0;
                }
                want_throttle_key = 1;
            }
        } else {
            /* Pulling stick down (positive Y): turn off AB first, wait for center. */
            if (gp.keys.afterburner) {
                ef_pad_keys_set_afterburner(&gp.keys, false);
                gp.ab_release_lock = 1;
            } else if (!gp.ab_release_lock) {
                double defl = (double)throttle_in / 32767.0;
                gp.throttle -= defl * fabs(defl) * dt * 0.5;
                if (gp.throttle < 0.0)
                    gp.throttle = 0.0;
                gp.ab_armed_up = 0;
                want_throttle_key = -1;
            }
        }
    }
    set_throttle_key_dir(allow_input ? want_throttle_key : 0);
    set_rudder_key_dir(!allow_input ? 0 : rudder_analog > 8000 ? 1 : rudder_analog < -8000 ? -1 : 0);

    ef_pad_keys_tick(&gp.keys, now);

    /* EF2000 gameport channels: 0 = roll, 1 = pitch, 2 = rudder (inverted),
     * 3 = throttle (inverted). */
    out_axes[0] = clamp_axis(lx);
    out_axes[1] = clamp_axis(ly);
    out_axes[2] = ef_gamepad_rudder_axis(rudder_analog);
    out_axes[3] = ef_gamepad_throttle_axis(gp.throttle);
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

    /* VR-14 / PAD-6: keep gamepad active without window focus while in VR. */
    int allow_input = (ef_video_gl.mode == EF_VIEW_HEADSET) ||
                      (gp.window && (SDL_GetWindowFlags(gp.window) & SDL_WINDOW_INPUT_FOCUS) != 0);
    int ov_open = ef_overlay_visible();
    int in_flight = ef_scene_in_flight();
    int count = 0;
    Uint64 now = SDL_GetTicksNS();
    double dt = 0.0;

    memset(out_axes, 0, sizeof(int16_t) * 4);
    *out_buttons = 0;

    if (!gp.initialized)
        return 0;

    if (gp.last_sample_ns && now > gp.last_sample_ns) {
        dt = (double)(now - gp.last_sample_ns) / (double)SDL_NS_PER_SECOND;
        if (dt > 0.1)
            dt = 0.1;
    }
    gp.last_sample_ns = now;

    probe_device(0);

    /* MENU-1 / KEY-8: Start or Guide opens/closes the port menu in all modes. */
    if (gp.gamepad) {
        int start = allow_input && SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_START);
        int guide = allow_input && SDL_GetGamepadButton(gp.gamepad, SDL_GAMEPAD_BUTTON_GUIDE);
        if ((start && !gp.last_start) || (guide && !gp.last_guide)) {
            ef_overlay_toggle();
            ov_open = ef_overlay_visible();
            if (ov_open) {
                release_all_flight_inputs();
                release_menu_emulation();
            } else {
                gp.wait_release_after_menu = 1;
            }
        }
        gp.last_start = start;
        gp.last_guide = guide;
    }

    if (ov_open) {
        release_all_flight_inputs();
        release_menu_emulation();
        drive_port_menu(now, allow_input);
        return gp.gamepad && gp.opts.flight_profile ? 4 : gp.opts.axis_count;
    }

    /* MENU-4: don't pass closing button through to the game until released. */
    if (gp.wait_release_after_menu) {
        if (any_menu_close_button_held())
            return gp.gamepad && gp.opts.flight_profile ? 4 : gp.opts.axis_count;
        gp.wait_release_after_menu = 0;
    }

    /* Cleanly release inputs when transitioning between 2D menus and 3D flight. */
    if (in_flight != gp.in_flight_prev) {
        release_all_flight_inputs();
        release_menu_emulation();
        gp.in_flight_prev = in_flight;
        if (in_flight) {
            gp.throttle = 0.5;
            gp.ab_armed_up = 0;
            gp.ab_release_lock = 0;
            gp.keys.afterburner = false;
        }
    }

    if (gp.gamepad && gp.opts.flight_profile) {
        if (in_flight) {
            drive_flight_profile(now, dt, allow_input, out_axes);
        } else {
            drive_game_menu_mouse(dt, allow_input);
        }
        count = 4;
    } else if (gp.gamepad || gp.stick) {
        unsigned raw_axes = gp.stick ? (unsigned)SDL_max(0, SDL_GetNumJoystickAxes(gp.stick)) : 4u;
        for (int i = 0; i < gp.opts.axis_count && i < 4; ++i) {
            ef_axis_binding b = gp.opts.axes[i];
            int axis = 0;
            if (b.index >= raw_axes || (gp.gamepad && b.index >= 4u))
                break;
            if (allow_input) {
                axis = gp.gamepad ? SDL_GetGamepadAxis(gp.gamepad, gp_axes[b.index])
                                  : SDL_GetJoystickAxis(gp.stick, (int)b.index);
            }
            out_axes[count++] = clamp_axis(axis * b.direction);
        }
        if (allow_input) {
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
        release_all_flight_inputs();
        release_menu_emulation();
        gp.last_start = 0;
        gp.last_guide = 0;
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
    ef_pad_keys_init(&gp.keys, send_scan_byte, on_recenter);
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
    gp.video_w = 640;
    gp.video_h = 400;
    ef_pad_keys_init(&gp.keys, send_scan_byte, on_recenter);
    if (options) {
        gp.opts = *options;
    } else {
        gp.opts.flight_profile = 1;
        gp.opts.sensitivity = 100;
        gp.opts.help_hud = 1;
        gp.opts.mouse_speed = 100;
        gp.opts.axis_count = 4;
        for (unsigned i = 0; i < 4u; ++i) {
            gp.opts.axes[i].index = i;
            gp.opts.axes[i].direction = 1;
        }
    }
    if (gp.opts.sensitivity < 20 || gp.opts.sensitivity > 100)
        gp.opts.sensitivity = 100;
    if (gp.opts.mouse_speed < 40 || gp.opts.mouse_speed > 200)
        gp.opts.mouse_speed = 100;
    ef_decomp_sdl_set_joystick_init_hook(init_hook);
    ef_decomp_sdl_set_joystick_hook(sample_hook);
}

void ef_gamepad_set_flight_profile(int enabled)
{
    if (gp.opts.flight_profile == (enabled ? 1 : 0))
        return;
    release_all_flight_inputs();
    release_menu_emulation();
    gp.opts.flight_profile = enabled ? 1 : 0;
}

void ef_gamepad_set_sensitivity(int percent)
{
    if (percent < 20) percent = 20;
    if (percent > 100) percent = 100;
    gp.opts.sensitivity = percent;
}

void ef_gamepad_set_help_hud(int enabled)
{
    gp.opts.help_hud = enabled ? 1 : 0;
}

void ef_gamepad_set_mouse_speed(int percent)
{
    if (percent < 40) percent = 40;
    if (percent > 200) percent = 200;
    gp.opts.mouse_speed = percent;
}

void ef_gamepad_set_video_size(unsigned width, unsigned height)
{
    if (width > 0 && height > 0) {
        gp.video_w = width;
        gp.video_h = height;
    }
}

void ef_gamepad_close(void)
{
    ef_decomp_sdl_set_joystick_init_hook(NULL);
    ef_decomp_sdl_set_joystick_hook(NULL);
    close_device(0);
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

int ef_gamepad_afterburner_active(void)
{
    return gp.keys.afterburner ? 1 : 0;
}

const char *ef_gamepad_device_name(void)
{
    return gp.device_name;
}

enum ef_pad_style ef_gamepad_style(void)
{
    return gp.style;
}

int ef_gamepad_help_layer(int *lb, int *rb)
{
    if (!gp.gamepad || !gp.opts.flight_profile || !gp.opts.help_hud)
        return 0;
    if (!ef_scene_in_flight() || ef_overlay_visible())
        return 0;
    if (!gp.shift_held_since_ns || (!gp.keys.lb && !gp.keys.rb))
        return 0;
    if (SDL_GetTicksNS() - gp.shift_held_since_ns < HELP_HUD_DELAY_NS)
        return 0;
    if (lb) *lb = gp.keys.lb ? 1 : 0;
    if (rb) *rb = gp.keys.rb ? 1 : 0;
    return 1;
}
