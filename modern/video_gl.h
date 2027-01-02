/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF_VIDEO_GL_H
#define EF_VIDEO_GL_H

enum ef_view_mode {
    EF_VIEW_FLAT,
    EF_VIEW_STEREO, /* both eyes side by side in the window */
    EF_VIEW_HEADSET /* OpenXR; the window shows the left eye */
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
    int no_fps;               /* hide the top-left FPS HUD */
    int overlay_frame_border; /* 9-slice border width (1..32, default 12) */
    const char *overlay_frame_bmp;
    const char *overlay_font_bmp;
    const char *overlay_symbols_bmp;
    const char *overlay_skin_dir;
} ef_video_gl_options;

extern ef_video_gl_options ef_video_gl;

#endif
