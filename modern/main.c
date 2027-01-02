/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* ef2000-modern: the options of the OpenGL port, then the common main of
 * decomp/standalone (renamed ef_decomp_main by the build). */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "video_gl.h"

int ef_decomp_main(int argc, char **argv);

static void print_usage(void)
{
    puts("ef2000-modern draws the flight with OpenGL 3.3 or OpenGL ES 2.0.\n"
         "\n"
         "OpenGL options:\n"
         "  --gles               ask for OpenGL ES 2.0 first\n"
         "  --msaa N             samples per pixel (default 4, 0 = off)\n"
         "  --software           start with the game's own renderer; Ctrl+F12\n"
         "                       switches at any time\n"
         "\n"
         "Overlay and display options:\n"
         "  --fullscreen         start in fullscreen (F11 / Alt+Enter toggles)\n"
         "  --no-fps             hide the top-left FPS counter\n"
         "  --overlay-skin-dir D load optional skin/font/symbol BMPs from D\n"
         "  --overlay-dir D      alias for --overlay-skin-dir\n"
         "  --overlay-frame-bmp F  9-slice window frame BMP for the F12 overlay\n"
         "  --overlay-frame-border N  9-slice border pixels (1..32, default 12)\n"
         "  --overlay-font-bmp F menu font BMP atlas (with .widths.txt beside it)\n"
         "  --overlay-symbols-bmp F  original button symbols BMP\n"
         "  (F12 opens the Flight Controls / System Monitor overlay; Esc closes)\n"
         "\n"
         "View options:\n"
         "  --vr                 show the game in an OpenXR headset; Ctrl+F11 makes the\n"
         "                       direction you look in straight ahead\n"
         "  --stereo             both eyes side by side in the window\n"
         "  --eye-distance MM    instead of the headset's (0 = no depth)\n"
         "  --overlay-distance M HUD and messages this many metres away (default:\n"
         "                       infinitely far, which keeps the HUD on its targets)\n"
         "  --head Y,P,R[,FOV]   test: a fixed head, degrees right, up, clockwise, and\n"
         "                       the horizontal field of view\n"
         "  --head-position X,Y,Z  test: lean right, up, forward in metres in flight\n"
         "\n"
         "All options of ef2000-decomp work too:\n");
}

/* The number after the option at argv[*i], or exit. */
static float number_argument(int argc, char **argv, int *i, float low, float high)
{
    char *end = NULL;
    float value = *i + 1 < argc ? strtof(argv[*i + 1], &end) : 0;

    if (!end || *end || end == argv[*i + 1] || !(value >= low && value <= high)) {
        fprintf(stderr, "ef2000-modern: %s needs a number from %g to %g\n", argv[*i],
                (double)low, (double)high);
        exit(2);
    }
    ++*i;
    return value;
}

static void head_argument(int argc, char **argv, int *i)
{
    ef_video_gl_options *o = &ef_video_gl;
    char rest;
    int count = *i + 1 < argc ? sscanf(argv[*i + 1], "%f,%f,%f,%f%c", &o->yaw, &o->pitch,
                                       &o->roll, &o->field_of_view, &rest) : 0;

    if (count < 3 || count > 4 || o->field_of_view < 0 || o->field_of_view > 170) {
        fputs("ef2000-modern: --head needs YAW,PITCH,ROLL[,FOV]\n", stderr);
        exit(2);
    }
    ++*i;
}

static void position_argument(int argc, char **argv, int *i)
{
    float *p = ef_video_gl.position;
    char rest;

    if (*i + 1 >= argc ||
        sscanf(argv[*i + 1], "%f,%f,%f%c", &p[0], &p[1], &p[2], &rest) != 3 ||
        !isfinite(p[0]) || !isfinite(p[1]) || !isfinite(p[2])) {
        fputs("ef2000-modern: --head-position needs RIGHT,UP,FORWARD in metres\n", stderr);
        exit(2);
    }
    p[1] = -p[1]; /* seat Y points down */
    ++*i;
}

int main(int argc, char **argv)
{
    int kept = 1, i;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--") == 0) {
            while (i < argc)
                argv[kept++] = argv[i++];
            break;
        }
        if (strcmp(argv[i], "--gles") == 0) {
            ef_video_gl.gles = 1;
        } else if (strcmp(argv[i], "--software") == 0) {
            ef_video_gl.software = 1;
        } else if (strcmp(argv[i], "--fullscreen") == 0) {
            ef_video_gl.fullscreen = 1;
        } else if (strcmp(argv[i], "--no-fps") == 0) {
            ef_video_gl.no_fps = 1;
        } else if (strcmp(argv[i], "--overlay-frame-bmp") == 0 && i + 1 < argc) {
            ef_video_gl.overlay_frame_bmp = argv[++i];
        } else if (strcmp(argv[i], "--overlay-font-bmp") == 0 && i + 1 < argc) {
            ef_video_gl.overlay_font_bmp = argv[++i];
        } else if (strcmp(argv[i], "--overlay-symbols-bmp") == 0 && i + 1 < argc) {
            ef_video_gl.overlay_symbols_bmp = argv[++i];
        } else if ((strcmp(argv[i], "--overlay-skin-dir") == 0 ||
                    strcmp(argv[i], "--overlay-dir") == 0) && i + 1 < argc) {
            ef_video_gl.overlay_skin_dir = argv[++i];
        } else if (strcmp(argv[i], "--overlay-frame-border") == 0) {
            ef_video_gl.overlay_frame_border = (int)number_argument(argc, argv, &i, 1, 32);
        } else if (strcmp(argv[i], "--msaa") == 0) {
            ef_video_gl.samples = (int)number_argument(argc, argv, &i, 0, 16);
        } else if (strcmp(argv[i], "--vr") == 0) {
            ef_video_gl.mode = EF_VIEW_HEADSET;
        } else if (strcmp(argv[i], "--stereo") == 0) {
            ef_video_gl.mode = EF_VIEW_STEREO;
        } else if (strcmp(argv[i], "--eye-distance") == 0) {
            ef_video_gl.eye_distance = number_argument(argc, argv, &i, 0, 100000) / 1000;
        } else if (strcmp(argv[i], "--overlay-distance") == 0) {
            ef_video_gl.overlay_distance = number_argument(argc, argv, &i, 0, 1000);
        } else if (strcmp(argv[i], "--head") == 0) {
            head_argument(argc, argv, &i);
        } else if (strcmp(argv[i], "--head-position") == 0) {
            position_argument(argc, argv, &i);
        } else {
            if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
                print_usage();
                fflush(stdout);
            }
            argv[kept++] = argv[i];
        }
    }
    argv[kept] = NULL;
    return ef_decomp_main(kept, argv);
}
