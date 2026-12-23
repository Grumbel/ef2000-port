/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED ef_warning_lamp {
    int16_t slot;
    ef_addr32 signal;
    int16_t compare;
    uint16_t signal_type;
    uint16_t inactive_state;
    uint16_t active_state;
    int16_t damage_offset;
} ef_warning_lamp;

typedef struct ef_warning_lamp_sounds {
    int32_t inactive;
    int32_t active;
    int32_t damaged;
    int32_t critical;
} ef_warning_lamp_sounds;

EF_STATIC_ASSERT(ef_warning_lamp_size, sizeof(ef_warning_lamp) == 16);
EF_STATIC_ASSERT(ef_warning_lamp_signal_offset, offsetof(ef_warning_lamp, signal) == 2);
EF_STATIC_ASSERT(ef_warning_lamp_compare_offset, offsetof(ef_warning_lamp, compare) == 6);
EF_STATIC_ASSERT(ef_warning_lamp_type_offset, offsetof(ef_warning_lamp, signal_type) == 8);
EF_STATIC_ASSERT(ef_warning_lamp_inactive_offset, offsetof(ef_warning_lamp, inactive_state) == 10);
EF_STATIC_ASSERT(ef_warning_lamp_active_offset, offsetof(ef_warning_lamp, active_state) == 12);
EF_STATIC_ASSERT(ef_warning_lamp_damage_offset, offsetof(ef_warning_lamp, damage_offset) == 14);
EF_STATIC_ASSERT(ef_warning_sound_stride, sizeof(ef_warning_lamp_sounds) == 16);

#ifndef EF_DECOMP_NATIVE
extern ef_warning_lamp g_warning_lamps[];
#endif
#ifndef EF_DECOMP_NATIVE
extern ef_warning_lamp_sounds g_warning_lamp_sounds[];
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_master_warning_delay;
#endif
#ifndef EF_DECOMP_NATIVE
#endif
#ifndef EF_DECOMP_NATIVE
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_fuel_remaining;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_warning_value_minimum;
#endif

static uint16_t read_warning_signal(const ef_warning_lamp *lamp)
{
    switch (lamp->signal_type) {
    case 1:
        return EF_U8(lamp->signal);
    case 2:
    case 4:
        return EF_U16(lamp->signal);
    case 8:
        return (uint16_t)(int32_t)*(double *)ef_guest_memory_ptr(lamp->signal);
    default:
        guest_callptr2_x(g_gui_error_hook, 0x00185df8u,
                         (uint32_t)(int32_t)(int16_t)lamp->signal_type);
        return 0;
    }
}

/* 0x589c0, 741 bytes. Refresh warning lamps and play transitions. */
void update_warning_lamps(ef_addr32 previous_unit)
{
    ef_addr32 watched = lookup_filtered_indexed_object(g_watched_unit);
    const ef_warning_lamp *lamp = g_warning_lamps;
    const ef_warning_lamp_sounds *sounds = g_warning_lamp_sounds;
    int16_t cue = (int16_t)previous_unit;

    if (watched == 0u)
        return;

    if (g_master_warning_delay != 0) {
        int32_t step = g_simulation_tick_step;
        if (g_master_warning_delay <= step)
            step = g_master_warning_delay;
        g_master_warning_delay -= (int16_t)step;
    }

    set_record_state_14c5c(23, 2);
    set_record_state_14c5c(24, 2);
    set_record_state_14c5c(25, 2);
    set_record_state_14c5c(17, 2);
    set_record_state_14c5c(19, 2);
    set_record_state_14c5c(15, 2);

    if (!(g_fuel_remaining >= g_warning_value_minimum) && g_low_value_warning_latched == 0u) {
        set_record_state_14c5c(11, 10);
        trigger_sound_8160c(56);
        g_low_value_warning_latched = 1;
    } else {
        set_record_state_14c5c(11, 2);
    }

    if (EF_U8(watched + 0x192u) != 0u || EF_U8(watched + 0x193u) != 0u)
        EF_U8(watched + 0x192u) = 50;
    if ((EF_U8(watched + 0x24u) & 2u) != 0u && g_unit_warning_latched == 0u) {
        trigger_sound_8160c(63);
        g_unit_warning_latched = 1;
    }

    for (; lamp->slot != 34; ++lamp, ++sounds) {
        uint16_t state = lamp->inactive_state;

        if (lamp->signal != 0u) {
            uint16_t value = read_warning_signal(lamp);

            if (lamp->compare != -1)
                value = value == (uint16_t)lamp->compare;
            if (value != 0u) {
                state = lamp->active_state;
                cue = (int16_t)sounds->active;
                if (lamp->slot == 0) {
                    if (g_master_warning_delay == 0)
                        g_master_warning_delay = 500;
                    else
                        cue = -1;
                }
            } else {
                cue = (int16_t)sounds->inactive;
            }
        }

        if (lamp->damage_offset != -1) {
            uint8_t damage = EF_U8(watched + (uint32_t)(int32_t)lamp->damage_offset + 0x18eu);

            if (damage > 50u) {
                state = 9;
                cue = (int16_t)sounds->critical;
            } else if (damage != 0u) {
                state = 5;
                cue = (int16_t)sounds->damaged;
            }
        }

        /* Entries without a signal keep the previous cue, and the original
         * compares the whole state word before writing its low byte. */
        if (read_event_slot_byte(lamp->slot) != state)
            trigger_sound_8160c((uint16_t)cue);
        set_record_state_14c5c(lamp->slot, (uint8_t)state);
    }

    draw_label_entries_150d4();
}

/* 0x1e684, 107 bytes. Age the twelve timers; those in state 0xe expire back to state 2. */
void age_timers_1e684(void)
{
    uint16_t delta = g_simulation_tick_step;
    int16_t i;

    for (i = 0; i < 12; i++) {
        uint32_t offset = (uint32_t)((int32_t)i * 2);

        if (EF_U8(0x00123764u + (uint32_t)i) == 0xe) {
            EF_U16(0x0019b0f8u + offset) = (uint16_t)(EF_U16(0x0019b0f8u + offset) + delta);
            if (EF_S16(0x0019b0f8u + offset) > 0x438) {
                EF_U16(0x0019b0f8u + offset) = 0;
                EF_U8(0x00123764u + (uint32_t)i) = 2;
            }
        } else {
            EF_U16(0x0019b0f8u + offset) = 0;
        }
    }
    g_simulation_tick_step = delta;
}
