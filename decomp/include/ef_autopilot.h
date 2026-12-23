/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_AUTOPILOT_H
#define EF_AUTOPILOT_H

/* g_autopilot_mode, and the flight model's copy of it. The first four are
 * the tabs of the autopilot panel. */
enum {
    AUTOPILOT_WAYPOINT = 0,   /* fly to the current waypoint */
    AUTOPILOT_HEADING = 1,    /* hold the selected heading and height */
    AUTOPILOT_TRACKING = 2,   /* follow the locked aircraft */
    AUTOPILOT_THROTTLE = 3,   /* hold the speed, the player steers */
    AUTOPILOT_AUTO_LEVEL = 4  /* the auto level key: level out */
};

/* g_autopilot_adjust_axis: what the higher and lower buttons change. */
enum {
    AXIS_WAYPOINT = 1,
    AXIS_HEADING = 2,
    AXIS_HEIGHT = 3,
    AXIS_SPEED = 4
};

/* Limits and steps; heights are negative upwards. */
#define AUTOPILOT_LOWEST_HEIGHT (-60.96)     /* 200 ft */
#define AUTOPILOT_HIGHEST_HEIGHT (-18257.52) /* 59900 ft */
#define AUTOPILOT_HEIGHT_STEP 30.48          /* 100 ft */
#define AUTOPILOT_FASTEST 500.0              /* m/s */
#define AUTOPILOT_SLOWEST 52.0
#define AUTOPILOT_SPEED_STEP 5.15            /* 10 knots */
#define AUTOPILOT_HEADING_STEP 0.01745329252 /* one degree */
/* The heading in degrees, multiplied in the original's order. */
#define AUTOPILOT_HEADING_DEGREES (g_autopilot_selected_heading * 180.0 * 0.3183098861827565)

#endif
