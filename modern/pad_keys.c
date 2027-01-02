/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "pad_keys.h"

#include <stdlib.h>
#include <string.h>

enum {
    EF_PAD_NOTHING = 0xffffu
};

#define NS_MS(ms)    ((uint64_t)(ms) * 1000000ull)
#define STEP_GAP_NS  NS_MS(20)  /* spacing between queued scancode edges */
#define REPEAT_DELAY NS_MS(350)
#define REPEAT_RATE  NS_MS(120)
#define TAP_WINDOW   NS_MS(300)
#define STICK_ON     16384
#define STICK_OFF    10000
#define STICK_CENTRE 6000

static void emit_key(const ef_pad_keys *p, uint8_t code, bool extended, bool down)
{
    if (!p->send_scan || !code)
        return;
    if (extended)
        p->send_scan(0xe0u);
    p->send_scan((uint8_t)(code | (down ? 0u : 0x80u)));
}

static void enqueue_step(ef_pad_keys *p, uint8_t code, bool extended, bool down)
{
    int idx;
    if (p->count >= EF_PAD_STEPS)
        return;
    idx = (p->first + p->count) % EF_PAD_STEPS;
    p->steps[idx].code = code;
    p->steps[idx].extended = extended;
    p->steps[idx].down = down;
    ++p->count;
}

static void tap_key(ef_pad_keys *p, uint8_t code, bool extended)
{
    enqueue_step(p, code, extended, true);
    enqueue_step(p, code, extended, false);
}

static void tap_with_mod(ef_pad_keys *p, uint8_t mod, uint8_t code, bool extended)
{
    enqueue_step(p, mod, false, true);
    enqueue_step(p, code, extended, true);
    enqueue_step(p, code, extended, false);
    enqueue_step(p, mod, false, false);
}

static void hold_with_mod(ef_pad_keys *p, uint8_t mod, uint8_t code, bool extended)
{
    enqueue_step(p, mod, false, true);
    enqueue_step(p, code, extended, true);
}

static void release_with_mod(ef_pad_keys *p, uint8_t mod, uint8_t code, bool extended)
{
    enqueue_step(p, code, extended, false);
    enqueue_step(p, mod, false, false);
}

static void next_view(ef_pad_keys *p)
{
    static const uint8_t view_keys[] = {
        EF_SC_F1, EF_SC_F2, EF_SC_F4, EF_SC_F5, EF_SC_F6, EF_SC_F7, EF_SC_F8, EF_SC_F9
    };
    p->view_index = (p->view_index + 1) % (int)(sizeof(view_keys) / sizeof(view_keys[0]));
    tap_key(p, view_keys[p->view_index], false);
}

void ef_pad_keys_set_afterburner(ef_pad_keys *p, bool on)
{
    p->afterburner = on;
    if (on)
        tap_key(p, EF_SC_KP_STAR, false);
    else
        tap_key(p, EF_SC_KP_SLASH, true);
}

static void begin_action(ef_pad_keys *p, unsigned action)
{
    uint8_t code = (uint8_t)(action & 0xffu);
    bool ext = (action & EF_GP_EXT) != 0;
    uint8_t mod = (action & EF_GP_ALT) ? EF_SC_LALT
                : (action & EF_GP_SHIFT) ? EF_SC_LSHIFT : 0;

    if (action == EF_PAD_NOTHING || action == 0)
        return;

    switch (action) {
    case EF_GP_ACT_NEXT_VIEW:
        next_view(p);
        return;
    case EF_GP_ACT_RECENTER:
        if (p->on_recenter)
            p->on_recenter();
        else
            tap_key(p, EF_SC_KP8, false);
        return;
    case EF_GP_ACT_AB_TOGGLE:
        ef_pad_keys_set_afterburner(p, !p->afterburner);
        return;
    default:
        break;
    }

    if (action & EF_GP_HOLD) {
        if (mod)
            hold_with_mod(p, mod, code, ext);
        else
            enqueue_step(p, code, ext, true);
        return;
    }

    if (mod)
        tap_with_mod(p, mod, code, ext);
    else
        tap_key(p, code, ext);
}

static void end_action(ef_pad_keys *p, unsigned action)
{
    uint8_t code = (uint8_t)(action & 0xffu);
    bool ext = (action & EF_GP_EXT) != 0;
    uint8_t mod = (action & EF_GP_ALT) ? EF_SC_LALT
                : (action & EF_GP_SHIFT) ? EF_SC_LSHIFT : 0;

    if (!(action & EF_GP_HOLD) || (action & EF_GP_ACTION))
        return;
    if (mod)
        release_with_mod(p, mod, code, ext);
    else
        enqueue_step(p, code, ext, false);
}

static void press_button(ef_pad_keys *p, int button, bool down, bool lb, bool rb)
{
    unsigned action = p->held[button];
    if (down) {
        p->other = true;
        if (action)
            return;
        action = ef_gamepad_action(button, lb ? 1 : 0, rb ? 1 : 0);
        if (!action)
            action = EF_PAD_NOTHING;
        p->held[button] = action;
        p->again_ns[button] = p->now_ns + REPEAT_DELAY;
        begin_action(p, action);
    } else {
        p->held[button] = 0;
        if (action && action != EF_PAD_NOTHING)
            end_action(p, action);
    }
}

void ef_pad_keys_init(ef_pad_keys *p, void (*send_scan)(uint8_t), void (*on_recenter)(void))
{
    memset(p, 0, sizeof(*p));
    p->send_scan = send_scan;
    p->on_recenter = on_recenter;
}

void ef_pad_keys_press(ef_pad_keys *p, int button, bool down)
{
    if (button < 0 || button >= EF_GP_BUTTON_COUNT)
        return;
    if (button == EF_GP_LB || button == EF_GP_RB) {
        bool *held = (button == EF_GP_LB) ? &p->lb : &p->rb;
        bool both = p->lb && p->rb;
        if (*held == down)
            return;
        *held = down;
        if (p->lb && p->rb) {
            p->other = false;
            p->both_ns = p->now_ns;
        } else if (both && !p->other && p->now_ns - p->both_ns < TAP_WINDOW) {
            next_view(p);
        }
        return;
    }
    press_button(p, button, down, p->lb, p->rb);
}

static void stick_dir(ef_pad_keys *p, int button, int value)
{
    bool held = p->held[button] != 0;
    if (value > STICK_ON && !held)
        press_button(p, button, true, p->stick_lb, p->stick_rb);
    else if (value < STICK_OFF && held)
        press_button(p, button, false, false, false);
}

bool ef_pad_keys_stick(ef_pad_keys *p, int x, int y)
{
    /* PAD-5: stick keeps the layer it had when leaving the center. */
    bool out = abs(x) > STICK_CENTRE || abs(y) > STICK_CENTRE;
    if (!out || !p->stick_out) {
        p->stick_lb = p->lb;
        p->stick_rb = p->rb;
    }
    p->stick_out = out;

    if (!p->stick_lb && !p->stick_rb) {
        /* Base layer: right stick is analog throttle & rudder, not keys. */
        stick_dir(p, EF_GP_SUP, 0);
        stick_dir(p, EF_GP_SDOWN, 0);
        stick_dir(p, EF_GP_SLEFT, 0);
        stick_dir(p, EF_GP_SRIGHT, 0);
        return true;
    }

    /* LB-only layer: pick dominant axis so HUD/MFD actions don't mix. */
    if (p->stick_lb && !p->stick_rb) {
        if (abs(x) > abs(y))
            y = 0;
        else
            x = 0;
    }
    stick_dir(p, EF_GP_SUP, -y);
    stick_dir(p, EF_GP_SDOWN, y);
    stick_dir(p, EF_GP_SLEFT, -x);
    stick_dir(p, EF_GP_SRIGHT, x);
    return false;
}

static void drain_steps(ef_pad_keys *p)
{
    while (p->count > 0) {
        if (p->last_step_ns && p->now_ns < p->last_step_ns + STEP_GAP_NS)
            break;
        ef_pad_step s = p->steps[p->first];
        p->first = (p->first + 1) % EF_PAD_STEPS;
        --p->count;
        emit_key(p, s.code, s.extended, s.down);
        p->last_step_ns = p->now_ns;
    }
}

void ef_pad_keys_tick(ef_pad_keys *p, uint64_t now_ns)
{
    p->now_ns = now_ns;
    drain_steps(p);
    for (int b = 0; b < EF_GP_BUTTON_COUNT; ++b) {
        unsigned action = p->held[b];
        if (!action || action == EF_PAD_NOTHING || !(action & EF_GP_REPEAT))
            continue;
        if (p->count > 0 || now_ns < p->again_ns[b])
            continue;
        p->again_ns[b] = now_ns + REPEAT_RATE;
        begin_action(p, action);
    }
}

void ef_pad_keys_release(ef_pad_keys *p)
{
    /* Flush any pending release steps and release all currently held keys. */
    for (int b = 0; b < EF_GP_BUTTON_COUNT; ++b) {
        unsigned action = p->held[b];
        p->held[b] = 0;
        if (action && action != EF_PAD_NOTHING && (action & EF_GP_HOLD) && !(action & EF_GP_ACTION)) {
            uint8_t code = (uint8_t)(action & 0xffu);
            bool ext = (action & EF_GP_EXT) != 0;
            uint8_t mod = (action & EF_GP_ALT) ? EF_SC_LALT
                        : (action & EF_GP_SHIFT) ? EF_SC_LSHIFT : 0;
            emit_key(p, code, ext, false);
            if (mod)
                emit_key(p, mod, false, false);
        }
    }
    while (p->count > 0) {
        ef_pad_step s = p->steps[p->first];
        p->first = (p->first + 1) % EF_PAD_STEPS;
        --p->count;
        if (!s.down)
            emit_key(p, s.code, s.extended, false);
    }
    p->lb = false;
    p->rb = false;
    p->stick_out = false;
    p->stick_lb = false;
    p->stick_rb = false;
    p->other = false;
}
