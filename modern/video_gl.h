/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_VIDEO_GL_H
#define EF_VIDEO_GL_H

enum ef_view_mode {
    EF_VIEW_FLAT,
    EF_VIEW_STEREO, /* both eyes side by side in the window */
    EF_VIEW_HEADSET /* OpenXR; the window shows the left eye */
};

enum ef_aspect_mode {
    EF_ASPECT_4_3,
    EF_ASPECT_NATIVE,
    EF_ASPECT_STRETCH
};

typedef struct ef_video_gl_options {
    int gles;       /* ask for OpenGL ES 2.0 first */
    int software;   /* start with the game's own rasterizer */
    int samples;    /* multisampling, 0 = off */
    enum ef_view_mode mode;
    float eye_distance;       /* metres; < 0: the headset's */
    float overlay_distance;   /* metres; 0: infinitely far */
    float yaw, pitch, roll;   /* degrees; fixed head for testing */
    float position[3];        /* seat coordinates in metres for testing */
    float field_of_view;      /* degrees per eye for testing, 0 = the game's */
    int fullscreen;           /* start in fullscreen mode */
    int show_fps;             /* show the top-left FPS HUD (--show-fps) */
    int vsync;                /* 1 = vsync on when not in VR (OPT-4, VR-8) */
    int smooth_scaling;       /* linear filtering on the 2D screen */
    int mute;                 /* start muted (--mute) */
    int no_save;              /* do not write config/state (--no-save) */
    unsigned cli_overrides;   /* bitmask of enum ef_setting overridden on CLI */
    enum ef_aspect_mode aspect;
    int width, height;        /* --geometry WxH, 0 = use --scale */
    int overlay_frame_border; /* 9-slice border width (1..32, default 12) */
    const char *overlay_frame_bmp;
    const char *overlay_font_bmp;
    const char *overlay_symbols_bmp;
    const char *overlay_skin_dir;
    int gamepad_raw;          /* 1 = raw axis mapping instead of flight profile */
    int trace_joystick;       /* print joystick/gamepad changes */
    int joystick_axis_count;  /* 0 = default (0,1,2,3), else 2 or 4 */
    unsigned joystick_axis_index[4];
    int joystick_axis_dir[4];
} ef_video_gl_options;

extern ef_video_gl_options ef_video_gl;

#endif
