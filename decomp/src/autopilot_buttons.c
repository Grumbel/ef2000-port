/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The buttons of the autopilot page on the third MFD. */

#include "ef_abi.h"
#include "ef_autopilot.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifndef EF_DECOMP_NATIVE
extern uint8_t g_runtime_slot_records[54][29];
extern uint16_t g_current_button;
#endif

/* The latched state of the pressed button. */
static uint8_t *active_slot_flag(void)
{
    return &g_runtime_slot_records[(int16_t)g_current_button][0];
}

static void release_active_slot(void)
{
    set_runtime_slot_flag((int16_t)g_current_button, 0);
}

/* 0x13ff0. AUTOPILOT EIN/AUS: engage with the current mode's targets. */
void toggle_autopilot(void)
{
    if (g_autopilot_mode == AUTOPILOT_AUTO_LEVEL)
        return;
    if (g_runtime_reinitializing_slots) {
        g_autopilot_engaged = 0;
        g_autopilot_mode = AUTOPILOT_WAYPOINT;
        *active_slot_flag() = 0;
        return;
    }
    g_autopilot_engaged = *active_slot_flag();
    if (!g_autopilot_engaged)
        return;
    switch (g_autopilot_mode) {
    case AUTOPILOT_WAYPOINT:
        g_autopilot_height = g_autopilot_waypoint_height;
        g_autopilot_speed = g_autopilot_waypoint_speed;
        break;
    case AUTOPILOT_HEADING:
        g_autopilot_heading = g_autopilot_selected_heading;
        g_autopilot_height = g_autopilot_selected_height;
        g_autopilot_speed = g_autopilot_heading_speed;
        break;
    case AUTOPILOT_TRACKING:
        g_autopilot_speed = g_autopilot_tracking_speed;
        break;
    default:
        g_autopilot_speed = g_autopilot_throttle_speed;
        break;
    }
}

static const double AUTOPILOT_DEFAULT_HEIGHT = -304.8;      /* 1000 ft */
static const double AUTOPILOT_DEFAULT_SELECTED_HEIGHT = -2133.6; /* 7000 ft */
static const double AUTOPILOT_DEFAULT_SPEED = 257.5;

/* The player's current waypoint height, 1000 ft when it has none. */
static double player_waypoint_height(uint8_t waypoint)
{
    double height = waypoint_height_84f60(g_watched_unit, waypoint);

    return height == 0.0 ? AUTOPILOT_DEFAULT_HEIGHT : height;
}

/* 0x14124. AUTOPILOT-MODUS: waypoint, heading, tracking, throttle. */
void cycle_autopilot_mode(void)
{
    double height;

    if (g_runtime_reinitializing_slots) {
        height = waypoint_height_84f60(g_watched_unit, 0);
        g_autopilot_waypoint_height = height == 0.0 ? AUTOPILOT_DEFAULT_HEIGHT : height;
        g_autopilot_height = height;
        g_autopilot_selected_height = AUTOPILOT_DEFAULT_SELECTED_HEIGHT;
        g_autopilot_waypoint_speed = AUTOPILOT_DEFAULT_SPEED;
        g_autopilot_heading_speed = AUTOPILOT_DEFAULT_SPEED;
        g_autopilot_tracking_speed = AUTOPILOT_DEFAULT_SPEED;
        g_autopilot_throttle_speed = AUTOPILOT_DEFAULT_SPEED;
        g_autopilot_selected_heading = 0.0;
        *active_slot_flag() = 0;
        return;
    }
    if (g_autopilot_speed == 0.0)
        g_autopilot_speed = g_player_ground_speed;
    switch (g_autopilot_mode) {
    case AUTOPILOT_WAYPOINT:
        if (g_autopilot_selected_height == 0.0)
            g_autopilot_selected_height = AUTOPILOT_DEFAULT_SELECTED_HEIGHT;
        if (g_autopilot_engaged)
            g_autopilot_height = g_autopilot_selected_height;
        g_autopilot_heading = g_autopilot_selected_heading;
        g_autopilot_speed = g_autopilot_heading_speed;
        g_autopilot_mode = AUTOPILOT_HEADING;
        g_autopilot_adjust_axis = AXIS_HEADING;
        break;
    case AUTOPILOT_HEADING:
        g_autopilot_speed = g_autopilot_tracking_speed;
        g_autopilot_mode = AUTOPILOT_TRACKING;
        g_autopilot_adjust_axis = AXIS_SPEED;
        break;
    case AUTOPILOT_TRACKING:
        g_autopilot_speed = g_autopilot_throttle_speed;
        g_autopilot_mode = AUTOPILOT_THROTTLE;
        g_autopilot_adjust_axis = AXIS_SPEED;
        break;
    case AUTOPILOT_THROTTLE:
        g_autopilot_waypoint_height = player_waypoint_height(
            EF_FLIGHT_GROUP(g_active_group)->waypoint);
        if (g_autopilot_engaged)
            g_autopilot_height = g_autopilot_waypoint_height;
        g_autopilot_speed = g_autopilot_waypoint_speed;
        g_autopilot_mode = AUTOPILOT_WAYPOINT;
        g_autopilot_adjust_axis = AXIS_WAYPOINT;
        break;
    default:
        g_autopilot_mode = AUTOPILOT_THROTTLE;
        break;
    }
    release_active_slot();
}

/* 0x1442c. AUTOPILOT WAEHLEN: choose what higher/lower adjusts:
 * waypoint, height or speed in waypoint mode, heading, height or speed in
 * heading mode. */
void select_autopilot_axis(void)
{
    if (g_runtime_reinitializing_slots) {
        if (g_autopilot_mode == AUTOPILOT_WAYPOINT)
            g_autopilot_adjust_axis = AXIS_WAYPOINT;
        else if (g_autopilot_mode == AUTOPILOT_HEADING)
            g_autopilot_adjust_axis = AXIS_HEADING;
        *active_slot_flag() = 0;
        return;
    }
    if (g_autopilot_mode == AUTOPILOT_WAYPOINT) {
        if (g_autopilot_adjust_axis == AXIS_WAYPOINT)
            g_autopilot_adjust_axis = AXIS_HEIGHT;
        else if (g_autopilot_adjust_axis == AXIS_SPEED)
            g_autopilot_adjust_axis = AXIS_WAYPOINT;
        else
            g_autopilot_adjust_axis++;
    } else if (g_autopilot_mode == AUTOPILOT_HEADING) {
        if (g_autopilot_adjust_axis == AXIS_SPEED)
            g_autopilot_adjust_axis = AXIS_HEADING;
        else
            g_autopilot_adjust_axis++;
    }
    release_active_slot();
}

/* Held higher/lower buttons act once, then repeat after 20 ticks' worth
 * of frames. Returns nonzero while the repeat delay runs. */
static int autopilot_repeat_waiting(void)
{
    if (g_autopilot_repeat_ticks != 0
        && g_autopilot_repeat_ticks <= 20 / (int32_t)g_simulation_tick_step) {
        g_autopilot_repeat_ticks++;
        return 1;
    }
    g_autopilot_repeat_ticks++;
    return 0;
}

static double *autopilot_mode_speed(void)
{
    switch (g_autopilot_mode) {
    case AUTOPILOT_WAYPOINT: return &g_autopilot_waypoint_speed;
    case AUTOPILOT_HEADING: return &g_autopilot_heading_speed;
    case AUTOPILOT_TRACKING: return &g_autopilot_tracking_speed;
    default: return &g_autopilot_throttle_speed;
    }
}

/* 0x14504. AUTOPILOT HOEHER. */
void autopilot_higher(void)
{
    double *speed;

    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    if (!autopilot_repeat_waiting()) {
        switch (g_autopilot_adjust_axis) {
        case AXIS_WAYPOINT:
            next_player_waypoint();
            break;
        case AXIS_HEADING:
            if (g_autopilot_mode == AUTOPILOT_WAYPOINT)
                break;
            if (AUTOPILOT_HEADING_DEGREES > 179.0)
                g_autopilot_selected_heading = -3.12413936108;
            else
                g_autopilot_selected_heading += AUTOPILOT_HEADING_STEP;
            g_autopilot_heading = g_autopilot_selected_heading;
            break;
        case AXIS_HEIGHT:
            if (g_autopilot_mode == AUTOPILOT_WAYPOINT) {
                if (g_autopilot_waypoint_height > AUTOPILOT_HIGHEST_HEIGHT)
                    g_autopilot_waypoint_height -= AUTOPILOT_HEIGHT_STEP;
                g_autopilot_height = g_autopilot_waypoint_height;
            } else {
                if (g_autopilot_selected_height > AUTOPILOT_HIGHEST_HEIGHT)
                    g_autopilot_selected_height -= AUTOPILOT_HEIGHT_STEP;
                g_autopilot_height = g_autopilot_selected_height;
            }
            break;
        default:
            speed = autopilot_mode_speed();
            if (!(*speed >= AUTOPILOT_FASTEST)) {
                *speed += AUTOPILOT_SPEED_STEP;
                g_autopilot_speed = *speed;
            }
            break;
        }
    }
    release_active_slot();
}

/* 0x14830. AUTOPILOT NIEDRIGER. */
void autopilot_lower(void)
{
    double *speed;

    if (g_runtime_reinitializing_slots) {
        *active_slot_flag() = 0;
        return;
    }
    if (!autopilot_repeat_waiting()) {
        switch (g_autopilot_adjust_axis) {
        case AXIS_WAYPOINT:
            previous_player_waypoint();
            break;
        case AXIS_HEADING:
            if (g_autopilot_mode == AUTOPILOT_WAYPOINT)
                break;
            if (AUTOPILOT_HEADING_DEGREES >= -178.0)
                g_autopilot_selected_heading -= AUTOPILOT_HEADING_STEP;
            else
                g_autopilot_selected_heading = 3.1415926536;
            g_autopilot_heading = g_autopilot_selected_heading;
            break;
        case AXIS_HEIGHT:
            if (g_autopilot_mode == AUTOPILOT_WAYPOINT) {
                if (!(g_autopilot_waypoint_height >= AUTOPILOT_LOWEST_HEIGHT))
                    g_autopilot_waypoint_height += AUTOPILOT_HEIGHT_STEP;
                else
                    g_autopilot_waypoint_height = AUTOPILOT_LOWEST_HEIGHT;
                g_autopilot_height = g_autopilot_waypoint_height;
            } else {
                if (!(g_autopilot_selected_height >= AUTOPILOT_LOWEST_HEIGHT))
                    g_autopilot_selected_height += AUTOPILOT_HEIGHT_STEP;
                else
                    g_autopilot_selected_height = AUTOPILOT_LOWEST_HEIGHT;
                g_autopilot_height = g_autopilot_selected_height;
            }
            break;
        default:
            speed = autopilot_mode_speed();
            if (*speed > AUTOPILOT_SLOWEST) {
                *speed -= AUTOPILOT_SPEED_STEP;
                g_autopilot_speed = *speed;
            }
            break;
        }
    }
    release_active_slot();
}
