/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* SDL-independent 4-layer gamepad flight mapping and stick curve helpers
 * for ef2000-modern (PAD-5..PAD-9, PAD-13). */

#ifndef EF_MODERN_GAMEPAD_MAP_H
#define EF_MODERN_GAMEPAD_MAP_H

#include <stdint.h>
#include <stdlib.h>

#define EF_STICK_DEADZONE 4915 /* ~15% of 32767 (PAD-6) */

/* PAD-6: 15% dead zone, rescaled smoothly so there is no jump at its edge. */
static inline int ef_gamepad_deadzone(int value, int deadzone)
{
    int sign = value < 0 ? -1 : 1;
    int mag = abs(value);
    if (mag <= deadzone)
        return 0;
    if (mag >= 32767)
        return sign * 32767;
    return sign * (int)((double)(mag - deadzone) * 32767.0 / (double)(32767 - deadzone) + 0.5);
}

/* Cubic sensitivity curve around center (20..100%), preserving full deflection. */
static inline int ef_gamepad_stick_curve(int value, int percent)
{
    const long long full = 32767;
    long long v = value < -32767 ? -32767 : (value > 32767 ? 32767 : value);
    if (percent < 20)
        percent = 20;
    if (percent > 100)
        percent = 100;
    return (int)((v * percent + (v * v * v) / (full * full) * (100 - percent)) / 100);
}

/* EF2000's gameport channel 3 (g_stick_position_y) is inverted throttle:
 * low count (-32768) = 1.0 full military thrust, high count (+32767) = idle. */
static inline int16_t ef_gamepad_throttle_axis(double throttle)
{
    int v;
    if (throttle < 0.0) throttle = 0.0;
    if (throttle > 1.0) throttle = 1.0;
    v = 32767 - (int)(throttle * 65535.0 + 0.5);
    if (v < -32768) return -32768;
    if (v > 32767) return 32767;
    return (int16_t)v;
}

/* EF2000's gameport channel 2 (g_gameport_axes[2]) is inverted rudder:
 * demand = centre - average, so positive right rudder maps to negative axis. */
static inline int16_t ef_gamepad_rudder_axis(int rudder)
{
    int v = -rudder;
    if (v < -32768) return -32768;
    if (v > 32767) return 32767;
    return (int16_t)v;
}

/* Logical buttons + right-stick directions (independent of SDL for unit tests). */
enum ef_gp_button {
    EF_GP_A,
    EF_GP_B,
    EF_GP_X,
    EF_GP_Y,
    EF_GP_BACK,
    EF_GP_START,
    EF_GP_LSTICK,
    EF_GP_RSTICK,
    EF_GP_LB,
    EF_GP_RB,
    EF_GP_DUP,
    EF_GP_DDOWN,
    EF_GP_DLEFT,
    EF_GP_DRIGHT,
    EF_GP_LT,
    EF_GP_RT,
    EF_GP_SUP,
    EF_GP_SDOWN,
    EF_GP_SLEFT,
    EF_GP_SRIGHT,
    EF_GP_BUTTON_COUNT
};

/* PC/AT set-1 make code in bits 0..7, plus modifier/behavior flags. */
enum {
    EF_GP_EXT    = 0x0100u, /* 0xE0 extended prefix */
    EF_GP_SHIFT  = 0x0200u, /* wrap with LShift (0x2a) */
    EF_GP_ALT    = 0x0400u, /* wrap with LAlt (0x38) */
    EF_GP_REPEAT = 0x0800u, /* repeat while held */
    EF_GP_HOLD   = 0x1000u, /* hold make code until button release */
    EF_GP_ACTION = 0x2000u, /* special host / multi-key action */

    EF_GP_ACT_NEXT_VIEW = EF_GP_ACTION + 1u,
    EF_GP_ACT_RECENTER  = EF_GP_ACTION + 2u,
    EF_GP_ACT_AB_TOGGLE = EF_GP_ACTION + 3u
};

/* PC set-1 scancodes used in the table below. */
enum {
    EF_SC_ESC       = 0x01,
    EF_SC_MINUS     = 0x0c,
    EF_SC_EQUALS    = 0x0d,
    EF_SC_BACKSPACE = 0x0e,
    EF_SC_Q         = 0x10,
    EF_SC_W         = 0x11,
    EF_SC_E         = 0x12,
    EF_SC_R         = 0x13,
    EF_SC_T         = 0x14,
    EF_SC_U         = 0x16,
    EF_SC_I         = 0x17,
    EF_SC_LBRACKET  = 0x1a,
    EF_SC_RBRACKET  = 0x1b,
    EF_SC_ENTER     = 0x1c,
    EF_SC_A         = 0x1e,
    EF_SC_S         = 0x1f,
    EF_SC_D         = 0x20,
    EF_SC_G         = 0x22,
    EF_SC_H         = 0x23,
    EF_SC_J         = 0x24,
    EF_SC_L         = 0x26,
    EF_SC_APOSTROPHE = 0x28,
    EF_SC_LSHIFT    = 0x2a,
    EF_SC_C         = 0x2e,
    EF_SC_V         = 0x2f,
    EF_SC_B         = 0x30,
    EF_SC_M         = 0x32,
    EF_SC_COMMA     = 0x33,
    EF_SC_PERIOD    = 0x34,
    EF_SC_KP_SLASH  = 0x35,
    EF_SC_KP_STAR   = 0x37,
    EF_SC_LALT      = 0x38,
    EF_SC_SPACE     = 0x39,
    EF_SC_P         = 0x19,
    EF_SC_F1        = 0x3b,
    EF_SC_F2        = 0x3c,
    EF_SC_F3        = 0x3d,
    EF_SC_F4        = 0x3e,
    EF_SC_F5        = 0x3f,
    EF_SC_F6        = 0x40,
    EF_SC_F7        = 0x41,
    EF_SC_F8        = 0x42,
    EF_SC_F9        = 0x43,
    EF_SC_F10       = 0x44,
    EF_SC_KP7       = 0x47,
    EF_SC_KP8       = 0x48,
    EF_SC_KP9       = 0x49,
    EF_SC_KP4       = 0x4b,
    EF_SC_KP1       = 0x4f,
    EF_SC_KP2       = 0x50,
    EF_SC_KP3       = 0x51,
    EF_SC_KP0       = 0x52,
    EF_SC_UP        = 0x48,
    EF_SC_LEFT      = 0x4b,
    EF_SC_RIGHT     = 0x4d,
    EF_SC_DOWN      = 0x50,
    EF_SC_INSERT    = 0x52,
    EF_SC_DELETE    = 0x53
};

/* Layer 0 = base, 1 = LB held, 2 = RB held, 3 = LB + RB held.
 * Start/Guide opens the port menu. Left stick is roll/pitch; right stick in
 * base layer is latched throttle (Y) and rudder (X); LT/RT in base layer are
 * analog rudder left/right. */
static inline unsigned ef_gamepad_action(int button, int lb, int rb)
{
    static const uint16_t table[4][EF_GP_BUTTON_COUNT] = {
        /* Layer 0: Base (primary flight & combat) */
        {
            [EF_GP_A]      = EF_GP_HOLD | EF_SC_SPACE,     /* Fire weapon */
            [EF_GP_B]      = EF_SC_ENTER,                  /* Next AA weapon */
            [EF_GP_X]      = EF_SC_C,                      /* Next target */
            [EF_GP_Y]      = EF_SC_R,                      /* Radar */
            [EF_GP_BACK]   = EF_SC_M,                      /* Map */
            [EF_GP_LSTICK] = EF_SC_Q,                      /* Wingman menu */
            [EF_GP_RSTICK] = EF_GP_ACT_RECENTER,           /* Look ahead / VR recenter */
            [EF_GP_DUP]    = EF_SC_B,                      /* Air brake */
            [EF_GP_DDOWN]  = EF_SC_G,                      /* Landing gear */
            [EF_GP_DLEFT]  = EF_SC_I,                      /* ILS */
            [EF_GP_DRIGHT] = EF_SC_J,                      /* JTIDS */
        },
        /* Layer 1: LB held (aircraft systems, avionics & countermeasures) */
        {
            [EF_GP_A]      = EF_SC_A,                      /* Autopilot */
            [EF_GP_B]      = EF_SC_L,                      /* Auto-level */
            [EF_GP_X]      = EF_GP_EXT | EF_SC_INSERT,     /* Chaff */
            [EF_GP_Y]      = EF_GP_EXT | EF_SC_DELETE,     /* Flares */
            [EF_GP_BACK]   = EF_SC_P,                      /* Pause */
            [EF_GP_LSTICK] = EF_GP_SHIFT | EF_SC_A,        /* HUD overlay */
            [EF_GP_RSTICK] = EF_SC_KP4,                    /* Warning panel */
            [EF_GP_DUP]    = EF_SC_V,                      /* Night vision */
            [EF_GP_DDOWN]  = EF_SC_E,                      /* ECM */
            [EF_GP_DLEFT]  = EF_SC_D,                      /* DASS */
            [EF_GP_DRIGHT] = EF_SC_KP2,                    /* MFD 2 (center) */
            [EF_GP_LT]     = EF_GP_HOLD | EF_SC_W,         /* Wheel brake */
            [EF_GP_RT]     = EF_GP_ACT_AB_TOGGLE,          /* Afterburner on/off */
            [EF_GP_SUP]    = EF_GP_REPEAT | EF_SC_U,       /* HUD brightness */
            [EF_GP_SDOWN]  = EF_GP_ALT | EF_SC_H,          /* HUD declutter */
            [EF_GP_SLEFT]  = EF_SC_KP1,                    /* MFD 1 (left) */
            [EF_GP_SRIGHT] = EF_SC_KP3,                    /* MFD 3 (right) */
        },
        /* Layer 2: RB held (weapons, waypoints & views) */
        {
            [EF_GP_A]      = EF_GP_HOLD | EF_SC_SPACE,     /* Fire weapon (PAD-5) */
            [EF_GP_B]      = EF_SC_BACKSPACE,              /* Next AG weapon */
            [EF_GP_X]      = EF_SC_T,                      /* TIALD */
            [EF_GP_Y]      = EF_SC_F10,                    /* Padlock view */
            [EF_GP_BACK]   = EF_SC_ESC,                    /* Game Esc */
            [EF_GP_LSTICK] = EF_GP_SHIFT | EF_SC_F1,       /* VR/MFD cockpit */
            [EF_GP_RSTICK] = EF_SC_F3,                     /* Rear view */
            [EF_GP_DUP]    = EF_SC_F1,                     /* HUD views */
            [EF_GP_DDOWN]  = EF_SC_F4,                     /* External view */
            [EF_GP_DLEFT]  = EF_GP_ALT | EF_SC_W,          /* Prev waypoint */
            [EF_GP_DRIGHT] = EF_GP_SHIFT | EF_SC_W,        /* Next waypoint */
            [EF_GP_LT]     = EF_GP_HOLD | EF_GP_SHIFT | EF_SC_KP1, /* Zoom out */
            [EF_GP_RT]     = EF_GP_HOLD | EF_GP_SHIFT | EF_SC_KP7, /* Zoom in */
            [EF_GP_SUP]    = EF_GP_HOLD | EF_GP_SHIFT | EF_GP_EXT | EF_SC_UP,    /* Pan up */
            [EF_GP_SDOWN]  = EF_GP_HOLD | EF_GP_SHIFT | EF_GP_EXT | EF_SC_DOWN,  /* Pan down */
            [EF_GP_SLEFT]  = EF_GP_HOLD | EF_GP_SHIFT | EF_GP_EXT | EF_SC_LEFT,  /* Pan left */
            [EF_GP_SRIGHT] = EF_GP_HOLD | EF_GP_SHIFT | EF_GP_EXT | EF_SC_RIGHT, /* Pan right */
        },
        /* Layer 3: LB + RB held (rare & irreversible actions) */
        {
            [EF_GP_A]      = EF_GP_ALT | EF_SC_A,          /* Autopilot mode */
            [EF_GP_B]      = EF_GP_SHIFT | EF_SC_B,        /* Brake chute */
            [EF_GP_X]      = EF_GP_SHIFT | EF_SC_J,        /* Jettison tanks */
            [EF_GP_Y]      = EF_GP_ALT | EF_SC_J,          /* Drop all stores */
            [EF_GP_BACK]   = EF_GP_SHIFT | EF_SC_ESC,      /* Eject */
            [EF_GP_LSTICK] = EF_GP_ALT | EF_SC_B,          /* Retract chute */
            [EF_GP_RSTICK] = EF_GP_SHIFT | EF_SC_F4,       /* Satellite view */
            [EF_GP_DUP]    = EF_GP_SHIFT | EF_SC_T,        /* Time warp */
            [EF_GP_DDOWN]  = EF_GP_SHIFT | EF_SC_S,        /* Skip event */
            [EF_GP_DLEFT]  = EF_SC_APOSTROPHE,             /* Refuel probe */
            [EF_GP_DRIGHT] = EF_SC_KP0,                    /* Briefing */
            [EF_GP_LT]     = EF_SC_LBRACKET,               /* Left engine */
            [EF_GP_RT]     = EF_SC_RBRACKET,               /* Right engine */
            [EF_GP_SUP]    = EF_GP_HOLD | EF_GP_SHIFT | EF_GP_EXT | EF_SC_UP,    /* Pan up */
            [EF_GP_SDOWN]  = EF_GP_HOLD | EF_GP_SHIFT | EF_GP_EXT | EF_SC_DOWN,  /* Pan down */
            [EF_GP_SLEFT]  = EF_SC_KP7,                    /* Look left */
            [EF_GP_SRIGHT] = EF_SC_KP9,                    /* Look right */
        },
    };
    if (button < 0 || button >= EF_GP_BUTTON_COUNT)
        return 0;
    return table[(lb ? 1 : 0) | (rb ? 2 : 0)][button];
}

/* Short human-readable label for the Controls menu and LB/RB help HUD (PAD-13). */
static inline const char *ef_gamepad_action_label(int button, int lb, int rb)
{
    static const char *const labels[4][EF_GP_BUTTON_COUNT] = {
        {
            [EF_GP_A]      = "Fire",
            [EF_GP_B]      = "AA weapon",
            [EF_GP_X]      = "Next target",
            [EF_GP_Y]      = "Radar",
            [EF_GP_BACK]   = "Map",
            [EF_GP_START]  = "Menu",
            [EF_GP_LSTICK] = "Wingman",
            [EF_GP_RSTICK] = "Look ahead",
            [EF_GP_DUP]    = "Air brake",
            [EF_GP_DDOWN]  = "Gear",
            [EF_GP_DLEFT]  = "ILS",
            [EF_GP_DRIGHT] = "JTIDS",
            [EF_GP_LT]     = "Rudder L",
            [EF_GP_RT]     = "Rudder R",
            [EF_GP_SUP]    = "Throttle+",
            [EF_GP_SDOWN]  = "Throttle-",
            [EF_GP_SLEFT]  = "Rudder L",
            [EF_GP_SRIGHT] = "Rudder R",
        },
        {
            [EF_GP_A]      = "Autopilot",
            [EF_GP_B]      = "Auto-level",
            [EF_GP_X]      = "Chaff",
            [EF_GP_Y]      = "Flares",
            [EF_GP_BACK]   = "Pause",
            [EF_GP_START]  = "Menu",
            [EF_GP_LSTICK] = "HUD ovl",
            [EF_GP_RSTICK] = "Warn panel",
            [EF_GP_DUP]    = "Night vis",
            [EF_GP_DDOWN]  = "ECM",
            [EF_GP_DLEFT]  = "DASS",
            [EF_GP_DRIGHT] = "MFD 2",
            [EF_GP_LT]     = "Wheel brk",
            [EF_GP_RT]     = "Afterburn",
            [EF_GP_SUP]    = "HUD brt",
            [EF_GP_SDOWN]  = "Declutter",
            [EF_GP_SLEFT]  = "MFD 1",
            [EF_GP_SRIGHT] = "MFD 3",
        },
        {
            [EF_GP_A]      = "Fire",
            [EF_GP_B]      = "AG weapon",
            [EF_GP_X]      = "TIALD",
            [EF_GP_Y]      = "Padlock",
            [EF_GP_BACK]   = "Game Esc",
            [EF_GP_START]  = "Menu",
            [EF_GP_LSTICK] = "VR cockpt",
            [EF_GP_RSTICK] = "Rear view",
            [EF_GP_DUP]    = "HUD view",
            [EF_GP_DDOWN]  = "Ext view",
            [EF_GP_DLEFT]  = "Prev WPT",
            [EF_GP_DRIGHT] = "Next WPT",
            [EF_GP_LT]     = "Zoom out",
            [EF_GP_RT]     = "Zoom in",
            [EF_GP_SUP]    = "Pan up",
            [EF_GP_SDOWN]  = "Pan down",
            [EF_GP_SLEFT]  = "Pan left",
            [EF_GP_SRIGHT] = "Pan right",
        },
        {
            [EF_GP_A]      = "AP mode",
            [EF_GP_B]      = "Chute",
            [EF_GP_X]      = "Drop tank",
            [EF_GP_Y]      = "Drop all",
            [EF_GP_BACK]   = "EJECT",
            [EF_GP_START]  = "Menu",
            [EF_GP_LSTICK] = "Rel chute",
            [EF_GP_RSTICK] = "Sat view",
            [EF_GP_DUP]    = "Time warp",
            [EF_GP_DDOWN]  = "Skip evnt",
            [EF_GP_DLEFT]  = "Refuel",
            [EF_GP_DRIGHT] = "Briefing",
            [EF_GP_LT]     = "L engine",
            [EF_GP_RT]     = "R engine",
            [EF_GP_SUP]    = "Pan up",
            [EF_GP_SDOWN]  = "Pan down",
            [EF_GP_SLEFT]  = "Look left",
            [EF_GP_SRIGHT] = "Look rgt",
        },
    };
    const char *s;
    if (button < 0 || button >= EF_GP_BUTTON_COUNT)
        return "";
    s = labels[(lb ? 1 : 0) | (rb ? 2 : 0)][button];
    return s ? s : "";
}

#endif
