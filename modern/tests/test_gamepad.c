/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Unit tests for ef2000-modern gamepad mapping, key sequencer, and settings. */

#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "gamepad_map.h"
#include "pad_keys.h"
#include "settings.h"

static uint8_t scan_log[256];
static int scan_count;
static int recenter_count;

static void record_scan(uint8_t byte)
{
    assert(scan_count < (int)(sizeof(scan_log) / sizeof(scan_log[0])));
    scan_log[scan_count++] = byte;
}

static void record_recenter(void)
{
    ++recenter_count;
}

static void reset_log(void)
{
    scan_count = 0;
    recenter_count = 0;
}

static void advance_ticks(ef_pad_keys *p, uint64_t *now, int steps)
{
    for (int i = 0; i < steps; ++i) {
        *now += 25000000ull; /* 25 ms */
        ef_pad_keys_tick(p, *now);
    }
}

static void test_stick_math(void)
{
    /* Deadzone suppresses small values and rescales smoothly to full range. */
    assert(ef_gamepad_deadzone(0, EF_STICK_DEADZONE) == 0);
    assert(ef_gamepad_deadzone(EF_STICK_DEADZONE, EF_STICK_DEADZONE) == 0);
    assert(ef_gamepad_deadzone(-EF_STICK_DEADZONE, EF_STICK_DEADZONE) == 0);
    assert(ef_gamepad_deadzone(EF_STICK_DEADZONE + 1, EF_STICK_DEADZONE) > 0);
    assert(ef_gamepad_deadzone(EF_STICK_DEADZONE + 1, EF_STICK_DEADZONE) < 100);
    assert(ef_gamepad_deadzone(32767, EF_STICK_DEADZONE) == 32767);
    assert(ef_gamepad_deadzone(-32767, EF_STICK_DEADZONE) == -32767);

    /* Sensitivity curve preserves 0 and full deflection, reduces mid-range. */
    assert(ef_gamepad_stick_curve(0, 40) == 0);
    assert(ef_gamepad_stick_curve(32767, 40) == 32767);
    assert(ef_gamepad_stick_curve(-32767, 40) == -32767);
    assert(ef_gamepad_stick_curve(16384, 100) == 16384);
    assert(ef_gamepad_stick_curve(16384, 40) < 16384);
    assert(ef_gamepad_stick_curve(16384, 40) > 0);

    /* EF2000 throttle axis (ch 3) and rudder axis (ch 2) are both inverted. */
    assert(ef_gamepad_throttle_axis(0.0) == 32767);
    assert(ef_gamepad_throttle_axis(1.0) == -32768);
    assert(abs((int)ef_gamepad_throttle_axis(0.5)) <= 1);
    assert(ef_gamepad_rudder_axis(0) == 0);
    assert(ef_gamepad_rudder_axis(32767) == -32767);
    assert(ef_gamepad_rudder_axis(-32767) == 32767);
}

static void test_mapping_invariants(void)
{
    /* PAD-5: Fire is the same alone and with RB. */
    assert(ef_gamepad_action(EF_GP_A, 0, 0) == ef_gamepad_action(EF_GP_A, 0, 1));
    assert(ef_gamepad_action(EF_GP_A, 0, 0) == (EF_GP_HOLD | EF_SC_SPACE));

    /* Irreversible actions are only in LB+RB layer. */
    assert(ef_gamepad_action(EF_GP_BACK, 1, 1) == (EF_GP_SHIFT | EF_SC_ESC));
    assert(ef_gamepad_action(EF_GP_Y, 1, 1) == (EF_GP_ALT | EF_SC_J));
    assert(ef_gamepad_action(EF_GP_X, 1, 1) == (EF_GP_SHIFT | EF_SC_J));

    /* Every mapped action has a non-empty label for the menu/HUD (PAD-13). */
    for (int lb = 0; lb <= 1; ++lb) {
        for (int rb = 0; rb <= 1; ++rb) {
            for (int b = 0; b < EF_GP_BUTTON_COUNT; ++b) {
                if (ef_gamepad_action(b, lb, rb) != 0) {
                    const char *lbl = ef_gamepad_action_label(b, lb, rb);
                    assert(lbl != NULL && lbl[0] != '\0');
                }
            }
        }
    }
}

static void test_pad_keys_sequences(void)
{
    ef_pad_keys p;
    uint64_t now = 1000000000ull;

    ef_pad_keys_init(&p, record_scan, record_recenter);

    /* Extended key: LB + X -> Chaff (E0 52, E0 D2). */
    reset_log();
    ef_pad_keys_press(&p, EF_GP_LB, true);
    ef_pad_keys_press(&p, EF_GP_X, true);
    /* PAD-5: release LB before X; X keeps its LB meaning. */
    ef_pad_keys_press(&p, EF_GP_LB, false);
    ef_pad_keys_press(&p, EF_GP_X, false);
    advance_ticks(&p, &now, 4);
    assert(scan_count == 4);
    assert(scan_log[0] == 0xe0 && scan_log[1] == EF_SC_INSERT);
    assert(scan_log[2] == 0xe0 && scan_log[3] == (EF_SC_INSERT | 0x80));

    /* Shift combo: LB + RB + Back -> Eject (LShift down, Esc down, Esc up, LShift up). */
    reset_log();
    ef_pad_keys_press(&p, EF_GP_LB, true);
    ef_pad_keys_press(&p, EF_GP_RB, true);
    ef_pad_keys_press(&p, EF_GP_BACK, true);
    ef_pad_keys_press(&p, EF_GP_BACK, false);
    ef_pad_keys_press(&p, EF_GP_RB, false);
    ef_pad_keys_press(&p, EF_GP_LB, false);
    advance_ticks(&p, &now, 6);
    assert(scan_count == 4);
    assert(scan_log[0] == EF_SC_LSHIFT);
    assert(scan_log[1] == EF_SC_ESC);
    assert(scan_log[2] == (EF_SC_ESC | 0x80));
    assert(scan_log[3] == (EF_SC_LSHIFT | 0x80));

    /* Recenter callback on R3 in base layer. */
    reset_log();
    ef_pad_keys_press(&p, EF_GP_RSTICK, true);
    ef_pad_keys_press(&p, EF_GP_RSTICK, false);
    assert(recenter_count == 1);

    /* Right stick layer lock (PAD-5): RB + Right stick up -> pan up, stays
     * shifted even after RB is released until stick returns to center. */
    reset_log();
    ef_pad_keys_press(&p, EF_GP_RB, true);
    assert(!ef_pad_keys_stick(&p, 0, -25000));
    ef_pad_keys_press(&p, EF_GP_RB, false);
    assert(!ef_pad_keys_stick(&p, 0, -25000)); /* still pan mode, not throttle */
    advance_ticks(&p, &now, 4);
    assert(scan_count == 3); /* LShift down, E0 Up down */
    assert(scan_log[0] == EF_SC_LSHIFT && scan_log[1] == 0xe0 && scan_log[2] == EF_SC_UP);
    /* Return stick to center: releases pan and returns to flight mode. */
    assert(ef_pad_keys_stick(&p, 0, 0));
    advance_ticks(&p, &now, 4);
    assert(scan_count == 6);
    assert(scan_log[3] == 0xe0 && scan_log[4] == (EF_SC_UP | 0x80));
    assert(scan_log[5] == (EF_SC_LSHIFT | 0x80));

    /* LB+RB quick tap cycles view. */
    reset_log();
    ef_pad_keys_press(&p, EF_GP_RB, true);
    ef_pad_keys_press(&p, EF_GP_LB, true);
    now += 50000000ull; /* 50 ms < 300 ms */
    ef_pad_keys_tick(&p, now);
    ef_pad_keys_press(&p, EF_GP_LB, false);
    ef_pad_keys_press(&p, EF_GP_RB, false);
    advance_ticks(&p, &now, 4);
    assert(scan_count == 2);
    assert(scan_log[0] == EF_SC_F2 && scan_log[1] == (EF_SC_F2 | 0x80));

    /* Afterburner on/off. */
    reset_log();
    ef_pad_keys_set_afterburner(&p, true);
    advance_ticks(&p, &now, 4);
    assert(p.afterburner);
    assert(scan_count == 2 && scan_log[0] == EF_SC_KP_STAR && scan_log[1] == (EF_SC_KP_STAR | 0x80));
    reset_log();
    ef_pad_keys_set_afterburner(&p, false);
    advance_ticks(&p, &now, 4);
    assert(!p.afterburner);
    assert(scan_count == 4 && scan_log[0] == 0xe0 && scan_log[1] == EF_SC_KP_SLASH);

    /* Release flushes held keys immediately. */
    reset_log();
    ef_pad_keys_press(&p, EF_GP_A, true);
    advance_ticks(&p, &now, 2);
    assert(scan_count == 1 && scan_log[0] == EF_SC_SPACE);
    ef_pad_keys_release(&p);
    assert(scan_count == 2 && scan_log[1] == (EF_SC_SPACE | 0x80));
}

static void test_settings_roundtrip(void)
{
    char path[] = "/tmp/ef2000_test_cfg_XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    close(fd);
    unlink(path);

    ef_settings s;
    ef_settings_load(&s, path);
    assert(s.now[EF_SET_PAD_PROFILE] == 1);
    assert(s.now[EF_SET_PAD_SENSITIVITY] == 100);
    assert(s.now[EF_SET_VOLUME] == 100);

    /* CLI override changes now[] without modifying kept[] or marking changed. */
    ef_settings_override(&s, EF_SET_FULLSCREEN, 1);
    assert(s.now[EF_SET_FULLSCREEN] == 1);
    assert(s.kept[EF_SET_FULLSCREEN] == 0);
    assert(!s.changed);

    /* Menu change updates kept[] and persists on save. */
    ef_settings_set(&s, EF_SET_PAD_SENSITIVITY, 60);
    ef_settings_set(&s, EF_SET_VOLUME, 70);
    assert(s.changed);
    assert(ef_settings_save(&s));
    assert(!s.changed);
    ef_settings_free(&s);

    ef_settings s2;
    ef_settings_load(&s2, path);
    assert(s2.now[EF_SET_FULLSCREEN] == 0);
    assert(s2.now[EF_SET_PAD_SENSITIVITY] == 60);
    assert(s2.now[EF_SET_VOLUME] == 70);
    ef_settings_free(&s2);
    unlink(path);
}

int main(void)
{
    test_stick_math();
    test_mapping_invariants();
    test_pad_keys_sequences();
    test_settings_roundtrip();
    puts("test_modern_gamepad: OK");
    return 0;
}
