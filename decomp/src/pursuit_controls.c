/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/object_relation.h"

static ef_motion_object *pursuit_object(void)
{
    return ef_guest_memory_ptr(g_current_object);
}

static ef_object_relation_fields *pursuit_relation(void)
{
    return ef_guest_memory_ptr(g_current_object);
}

static uint8_t pursuit_object_type(void)
{
    const ef_world_grid_cell *cell = ef_guest_memory_ptr(g_world_grid_base +
        (int32_t)pursuit_object()->world_grid_row * (int32_t)sizeof(ef_world_grid_cell));
    return cell->object_type;
}

static int in_maneuver_state(void)
{
    double state = g_pursuit_flight_state;
    return !(state < g_pursuit_maneuver_state || state > g_pursuit_maneuver_state);
}

/* The original stores the bearing as binary64 and subtracts from the
 * still-live x87 value. Keep those two consumers at their own precision. */
#ifdef __WATCOMC__
static double store_heading(double *heading, double bearing);
#pragma aux store_heading = "fst qword ptr [eax]" \
    parm [eax] [8087] value [8087] modify exact []
#else
static long double store_heading(double *heading, long double bearing)
{
    *heading = (double)bearing;
    return bearing;
}
#endif

static double bank_for_heading(void)
{
    return atan2_b4620(sin_b45ac(g_chase_heading_delta * g_pursuit_half_heading) *
                       g_chase_turn_limit * g_chase_forward_speed, 9.81);
}

static void follow_heading(ef_addr32 target)
{
    if (pursuit_relation()->maneuver_enabled == 1)
        pursuit_relation()->maneuver = 0;

    if (!(abs_double_b427c(g_chase_heading_delta) >= g_pursuit_heading_limit))
        g_chase_bank_target = bank_for_heading();
    else
        g_chase_bank_target = 0.0 >= g_chase_heading_delta ?
            -g_chase_bank_limit : g_chase_bank_limit;

    if (g_pursuit_vertical_angle >= g_pursuit_demand_angle)
        g_chase_bank_angle = (g_pursuit_vertical_angle * g_pursuit_maneuver_state *
                              g_pursuit_demand_scale * g_chase_turn_limit) -
                             (g_chase_attitude_bias * g_pursuit_bias_scale);
    else
        g_chase_bank_angle = g_chase_turn_limit;

    if (!record_mode_is_four(pursuit_object_type()) &&
        object_kind_is_eligible(pursuit_object_type()) &&
        !(g_pursuit_relative_turn >= g_pursuit_match_roll_limit)) {
        const ef_motion_object *tracked = ef_guest_memory_ptr(target);
        g_chase_bank_target = tracked->roll_angle;
    }
}

static void apply_maneuver(void)
{
    if (pursuit_relation()->maneuver == 0)
        pursuit_relation()->maneuver = (uint16_t)half_word_9c960() % 5;

    g_chase_bank_angle = g_chase_turn_limit;
    switch (pursuit_relation()->maneuver) {
    case 1:
        g_chase_bank_target = 0.0;
        break;
    case 2:
        g_chase_bank_target = 0.0;
        g_chase_bank_angle = -g_chase_turn_limit * g_pursuit_negative_bank_scale;
        break;
    case 3:
        g_chase_bank_target = -g_chase_bank_limit;
        break;
    case 4:
        g_chase_bank_target = g_chase_bank_limit;
        break;
    default:
        g_chase_bank_target = 0.0 >= g_chase_heading_delta ?
            -g_chase_bank_limit : g_chase_bank_limit;
        break;
    }
    if ((uint16_t)half_word_9c960() % (300 / g_simulation_tick_step) == 0)
        pursuit_relation()->maneuver = 0;
}

static void settle_pursuit_bank(void)
{
    ef_motion_object *obj = pursuit_object();
    volatile double lower = -g_chase_turn_limit * g_pursuit_negative_bank_scale;

    if (g_chase_bank_angle > g_chase_turn_limit)
        g_chase_bank_angle = g_chase_turn_limit;
    if (!(g_chase_bank_angle >= lower))
        g_chase_bank_angle = lower;
    g_chase_bank_angle = (1.0 - g_pursuit_skill_weight) * g_chase_bank_angle;

    if (!(g_pursuit_ground_height + g_pursuit_ground_margin +
          (g_chase_forward_speed * g_pursuit_prediction_scale / g_pursuit_prediction_divisor) *
          sin_b45ac(obj->minimum_pitch) >= obj->position[2])) {
        g_chase_bank_angle = g_chase_turn_limit;
        pursuit_relation()->maneuver = 0;
        g_chase_bank_target = 0.0;
    } else if (!(g_pursuit_ground_height + g_pursuit_deep_margin >= obj->position[2])) {
        if (guest_fn_82478((int16_t)g_grid_secondary_selector, -50.0) > obj->minimum_pitch) {
            g_chase_bank_angle = g_chase_turn_limit;
            g_chase_bank_target = 0.0;
            pursuit_relation()->maneuver = 0;
        }
    } else if (!(g_pursuit_ground_height + g_pursuit_shallow_margin >= obj->position[2])) {
        g_chase_bank_angle = g_chase_turn_limit;
        pursuit_relation()->maneuver = 0;
        g_chase_bank_target = 0.0;
    }
}

/* 0x6d948, 1894 bytes. Update bank demand after registering a pursuit target. */
void update_pursuit_controls(void)
{
    const ef_motion_object *obj;
    ef_addr32 target;
    volatile double ratio;
    double displacement_x, displacement_y;

    if (g_chase_forward_speed < 1.0)
        return;
    if (!register_view_target_2479c((int16_t)g_grid_secondary_selector,
                                    (int16_t)pursuit_relation()->active_slot, 1))
        return;
    if (in_maneuver_state() &&
        !register_view_target_2479c((int16_t)g_grid_secondary_selector,
                                    (int16_t)pursuit_relation()->active_slot, 0))
        return;

    target = lookup_indexed_object((int16_t)pursuit_relation()->active_slot);
    g_pursuit_skill_weight = (10 - (int32_t)g_combat_skill_level) / 20;
    obj = pursuit_object();
    displacement_x = g_pursuit_target_x - obj->position[0];
    displacement_y = g_pursuit_target_y - obj->position[1];
    g_chase_heading_delta = wrap_angle_b42f0(
        store_heading(&g_chase_heading, atan2_b4620(displacement_y, displacement_x)) -
        g_chase_heading_reference);

    ratio = 1.0;
    if (g_chase_air_density > g_pursuit_minimum_density && !(0.0 >= g_chase_forward_speed))
        ratio = (g_chase_lift * g_pursuit_lift_scale * g_pursuit_gravity) /
                (g_chase_air_density * g_chase_forward_speed * g_chase_forward_speed *
                 g_chase_mass_scale * g_chase_area_scale);

    if (!(abs_double_b427c(ratio) < 1.0)) {
        g_chase_bank_limit = 1.2550662651132;
        g_chase_bank_target = bank_for_heading();
        g_chase_bank_angle = g_chase_turn_limit;
        if (!(g_chase_forward_speed >= g_player_minimum_ground_speed_demand))
            g_chase_bank_target = 0.0 >= pursuit_object()->minimum_pitch ?
                -g_chase_bank_limit : g_chase_bank_limit;
    } else {
        if (!record_mode_is_four(pursuit_object_type()) &&
            object_kind_is_eligible(pursuit_object_type()))
            g_chase_bank_limit = acos_neg_e7df4(ratio) * g_pursuit_eligible_bank_scale;
        else
            g_chase_bank_limit = acos_neg_e7df4(ratio) * g_pursuit_other_bank_scale;
        g_chase_turn_limit = (1.0 - ratio) * g_chase_turn_limit;

        if (in_maneuver_state() &&
            !(abs_double_b427c(pursuit_object()->minimum_pitch) >= g_pursuit_maneuver_pitch_limit) &&
            g_combat_skill_level >= 6 && pursuit_relation()->maneuver_enabled == 1 &&
            object_kind_is_eligible(pursuit_object_type()) &&
            !record_mode_is_four(pursuit_object_type()))
            apply_maneuver();
        else
            follow_heading(target);
    }

    settle_pursuit_bank();
    compute_turn_rate_6eaf4(0, 0, 0, 0, 1.3);
    update_speed_demand_24f24();
}
