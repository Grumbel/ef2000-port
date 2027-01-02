/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* SDL-independent gamepad button/right-stick sequencer for ef2000-modern:
 * turns 4-layer gamepad inputs into PC/AT set-1 scancode events (including
 * E0 extended keys, Shift/Alt combos, repeats, and LB+RB tap view cycling). */

#ifndef EF_MODERN_PAD_KEYS_H
#define EF_MODERN_PAD_KEYS_H

#include "gamepad_map.h"

#include <stdbool.h>
#include <stdint.h>

enum { EF_PAD_STEPS = 64 };

typedef struct ef_pad_step {
    uint8_t code;
    bool extended;
    bool down;
} ef_pad_step;

typedef struct ef_pad_keys {
    /* Callbacks set by the owner. */
    void (*send_scan)(uint8_t byte);
    void (*on_recenter)(void);

    bool lb, rb;
    bool other;            /* another button was pressed while LB+RB held */
    uint64_t both_ns;      /* when LB+RB became held together */
    uint64_t now_ns;
    uint64_t last_step_ns;

    bool stick_out;
    bool stick_lb, stick_rb;

    unsigned held[EF_GP_BUTTON_COUNT];
    uint64_t again_ns[EF_GP_BUTTON_COUNT];

    int view_index;
    bool afterburner;

    ef_pad_step steps[EF_PAD_STEPS];
    int first, count;
} ef_pad_keys;

/* Initialize state (callbacks must be set afterwards or preserved). */
void ef_pad_keys_init(ef_pad_keys *p, void (*send_scan)(uint8_t), void (*on_recenter)(void));

/* Press or release a logical button (including LB, RB, LT, RT, D-pad, face). */
void ef_pad_keys_press(ef_pad_keys *p, int button, bool down);

/* Update right stick position (-32768..32767) and report whether the stick
 * is currently in flight mode (returns true for throttle/rudder, false when
 * shifted to LB/RB functions). */
bool ef_pad_keys_stick(ef_pad_keys *p, int x, int y);

/* Advance timed key sequences and repeats. */
void ef_pad_keys_tick(ef_pad_keys *p, uint64_t now_ns);

/* Release all held keys and clear pending modifier/stick state. */
void ef_pad_keys_release(ef_pad_keys *p);

/* Send a single afterburner on (KP *) or off (KP /) pulse. */
void ef_pad_keys_set_afterburner(ef_pad_keys *p, bool on);

#endif
