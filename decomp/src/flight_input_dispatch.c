/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED ef_input_repeat_action {
    ef_addr32 callback;
    int16_t interval;
    int16_t remaining;
    uint8_t held;
} ef_input_repeat_action;

EF_STATIC_ASSERT(ef_input_repeat_action_size, sizeof(ef_input_repeat_action) == 9);

#define JOYSTICK_FLAGS EF_U8(0x00198466u)
#define VIEW_NUDGE_FLAGS EF_U8(0x002144aau)
#define HAT_REPEAT_COUNT EF_U32(0x00122dc8u)
#define AXIS_MAXIMUM EF_S16(0x00198448u)
#define AXIS_CURRENT EF_S16(0x00198450u)
#define AXIS_CENTRE EF_S16(0x00198446u)
#define AXIS_MINIMUM EF_S16(0x0019844cu)
#define AXIS_BASELINE EF_S32(0x0015ba60u)
#define F64(a) (*(const double *)ef_guest_memory_ptr(a))

/* 0x1c53c, 9 bytes. Clear the repeat latch and the high byte of AX. */
uint32_t dispatch_clear_latch_1c53c(uint32_t index)
{
    g_input_button_was_held = 0u;
    return index & 0xffff00ffu;
}

/* Preserve the callback's register-in/register-out interface. EDX is the
 * byte index to write back and CH is the secondary action's new held flag. */
uint64_t invoke_input_repeat_action(ef_addr32 callback, uint32_t index,
                                    uint32_t ecx, uint32_t ebx, uint32_t ticks);
#ifdef __WATCOMC__
#pragma aux invoke_input_repeat_action = \
    "push eax" "mov eax,edx" "call dword ptr [esp]" "add esp,4" "mov eax,ecx" \
    parm [eax] [edx] [ecx] [ebx] [esi] value [edx eax] \
    modify exact [eax ebx ecx edx esi]
#endif

static void tick_input_repeat_actions(uint16_t ticks)
{
    ef_input_repeat_action *main_actions = ef_guest_memory_ptr(0x00122ca4u);
    ef_input_repeat_action *secondary_actions = ef_guest_memory_ptr(0x00122d34u);
    uint8_t active = (uint8_t)((EF_U8(0x00198414u) & 4u) | (EF_U8(0x00198416u) & 2u)
                            | (EF_U8(0x00198418u) & 1u) | (EF_U8(0x0019841au) & 8u)) ^ 15u;
    int primary;
    unsigned i;
    ef_addr32 table;
    ef_input_repeat_action *action;
    uint64_t result;

    for (i = 0; i < 16; ++i) {
        int16_t a = main_actions[i].remaining;
        int16_t b = secondary_actions[i].remaining;
        main_actions[i].remaining = a > 0 ? (int16_t)(a - ticks) : 0;
        secondary_actions[i].remaining = b > 0 ? (int16_t)(b - ticks) : 0;
    }
    for (i = 0; i < 16; ++i) {
        if (i != active) {
            main_actions[i].held = 0u;
            secondary_actions[i].held = 0u;
        }
    }

    g_input_button_was_held = 0u;
    primary = (JOYSTICK_FLAGS & 8u) != 0u;
    table = primary ? 0x00122ca4u : 0x00122d34u;
    action = (primary ? main_actions : secondary_actions) + active;
    g_simulation_tick_step = ticks;
    if (action->remaining > 0)
        return;

    g_input_button_was_held = action->held;
    result = invoke_input_repeat_action(action->callback, (uint32_t)active * sizeof(*action),
                                        primary ? 0u : 0x100u,
                                        primary ? (uint16_t)action->remaining : active, ticks);
    action = ef_guest_memory_ptr(table + (uint32_t)(result >> 32));
    action->held = primary ? 1u : (uint8_t)(result >> 8);
    action->remaining = action->interval;
}

static void update_analog_flight_input(void)
{
    float axis;
    double demand;

    if (!g_left_engine_running && !g_right_engine_running) {
        g_player_throttle = 0.0;
    } else if (store_inverse_ratio_d6cac((ef_addr32)(uintptr_t)&axis)) {
        demand = (double)axis * F64(0x001818c9u) + F64(0x001818c1u);
        g_player_throttle = demand > 1.0 ? 1.0 : demand;
    } else if ((JOYSTICK_FLAGS & 2u) != 0u && AXIS_MAXIMUM > AXIS_CURRENT) {
        int32_t capped = EF_S32(0x0015ba78u);
        if (capped > AXIS_MAXIMUM)
            capped = AXIS_MAXIMUM;
        if (g_player_throttle >= F64(0x001818c1u)) {
            int32_t span = AXIS_MAXIMUM - AXIS_CURRENT;
            g_player_throttle = 1.0 - ((int16_t)capped - AXIS_CURRENT) * F64(0x001818c9u) / span;
        }
        if (g_player_throttle > 1.0)
            g_player_throttle = 1.0;
    }

    if (read_axis_d6b80((ef_addr32)(uintptr_t)&axis)) {
        g_saved_player_rudder = axis;
        g_rudder_hold_mode = 3u;
    } else if ((JOYSTICK_FLAGS & 4u) != 0u && AXIS_CENTRE != 0 && AXIS_MINIMUM != 0) {
        int32_t offset = (int32_t)((uint32_t)(int32_t)AXIS_MINIMUM - (uint32_t)AXIS_BASELINE);
        demand = offset / (AXIS_CENTRE * F64(0x001818d1u));
        if (demand < F64(0x001818d9u))
            demand = -1.0;
        g_saved_player_rudder = demand > 1.0 ? 1.0 : demand;
        g_rudder_hold_mode = 3u;
    }
}

static void update_joystick_hat(void)
{
    uint32_t handle;

    if (store_handle_if_enabled((ef_addr32)(uintptr_t)&handle)) {
        static const uint8_t masks[] = { 0xf8u, 0xf0u, 0xf4u, 0xf1u };
        static const uint8_t flags[] = { 8u, 2u, 4u, 1u };
        if (scene_words_differ())
            return;
        if (handle >= 1u && handle <= 4u) {
            VIEW_NUDGE_FLAGS = (VIEW_NUDGE_FLAGS & masks[handle - 1u]) | flags[handle - 1u];
            ++HAT_REPEAT_COUNT;
        } else {
            VIEW_NUDGE_FLAGS &= 0xf0u;
            HAT_REPEAT_COUNT = 0u;
        }
    } else {
        double angle;
        int16_t position;
        uint8_t flag = 0u;
        if ((JOYSTICK_FLAGS & 16u) == 0u || scene_words_differ())
            return;
        angle = ((double)(int32_t)g_gameport_axis_four_first_sample - AXIS_CURRENT)
                * *(const float *)ef_guest_memory_ptr(0x001818e1u)
                / (AXIS_MAXIMUM - AXIS_CURRENT);
        position = (int16_t)(int32_t)truncate_9d72c(angle);
        if (position >= 7 && position <= 13)
            flag = 2u;
        else if (position >= 17 && position <= 24)
            flag = 8u;
        else if (position >= 28 && position <= 35)
            flag = 1u;
        else if (position >= -1 && position <= 4)
            flag = 4u;
        if (flag != 0u) {
            VIEW_NUDGE_FLAGS |= flag;
            ++HAT_REPEAT_COUNT;
        } else {
            HAT_REPEAT_COUNT = 0u;
        }
    }

    if ((int32_t)HAT_REPEAT_COUNT > 6) {
        nudge_view_orientation_91df4();
        HAT_REPEAT_COUNT = 0u;
    }
}

void dispatch_flight_input_1c780(void)
{
    if (EF_U8(0x00132ac2u) != 0u || EF_U8(0x001a363au) != 0u ||
        EF_U8(0x00127d42u) != 0u || g_aid_reference_override != 0u)
        return;

    tick_input_repeat_actions(g_simulation_tick_step);
    update_analog_flight_input();
    update_joystick_hat();
}
