/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* ef2000-modern: options and startup reporting for the OpenGL port, then the
 * common main of decomp/standalone (renamed ef_decomp_main by the build). */

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "startup_report.h"
#include "user_dirs.h"
#include "video_gl.h"

#ifndef EF2000_MODERN_VERSION
#define EF2000_MODERN_VERSION "0.0.0-dev"
#endif

int ef_decomp_main(int argc, char **argv);

static void print_usage(void)
{
    puts("Usage: ef2000-modern [OPTIONS] GAME_DIR\n"
         "\n"
         "Run recovered EF2000 code with OpenGL 3.3 or OpenGL ES 2.0.\n"
         "\n"
         "General:\n"
         "  -h, --help                    show this help\n"
         "  -v, --version                 print version\n"
         "      --skip-intro              skip intro animations and jump to the main menu\n"
         "      --show-paths              print resolved directories and exit\n"
         "\n"
         "Display:\n"
         "  -f, --fullscreen              start fullscreen\n"
         "  -w, --windowed                start windowed (default)\n"
         "  -g, --geometry WxH            window size (overrides --scale)\n"
         "      --scale N                 window size multiple of 320x200 (default 4)\n"
         "      --aspect-ratio MODE       4:3 (default), native, or stretch\n"
         "      --smooth-scaling          linear filtering on the 2D menu screen\n"
         "      --vsync on|off            vsync when not in VR (default off)\n"
         "      --show-fps                show the top-left FPS counter\n"
         "      --original                start with the original renderer (Alt+G toggles)\n"
         "      --gles                    ask for OpenGL ES 2.0 first\n"
         "      --msaa N                  samples per pixel (default 4, 0 = off)\n"
         "\n"
         "Audio & Input:\n"
         "      --mute                    start with audio muted\n"
         "      --gamepad-raw             use raw axis mapping instead of flight profile\n"
         "      --joystick-axes LIST      2 or 4 comma-separated axes (e.g. 0,-1,2,3)\n"
         "\n"
         "Paths & Saves:\n"
         "      --data-dir DIR            game data directory\n"
         "      --config-dir DIR          config directory\n"
         "      --state-dir DIR           savegame/state directory\n"
         "      --user-data-dir DIR       user data directory\n"
         "      --cache-dir DIR           cache directory\n"
         "      --no-save                 write no state this run\n"
         "\n"
         "Overlay:\n"
         "      --overlay-skin-dir DIR      load optional overlay skin/font/symbol BMPs\n"
         "      --overlay-frame-bmp FILE    9-slice frame BMP for the F12 overlay\n"
         "      --overlay-frame-border N    9-slice border pixels (1..32, default 12)\n"
         "      --overlay-font-bmp FILE     menu font BMP atlas (+ .widths.txt)\n"
         "      --overlay-symbols-bmp FILE  original button symbols BMP\n"
         "\n"
         "VR & Stereo:\n"
         "      --vr                      start in an OpenXR headset (Ctrl+R recenters)\n"
         "      --stereo                  both eyes side by side in the window\n"
         "      --vr-sim Y,P,R            both eyes side by side without a headset\n"
         "      --eye-distance MM         override eye distance (0 = no depth)\n"
         "      --overlay-distance M      HUD distance in metres (default: infinity)\n"
         "      --head Y,P,R[,FOV]        fixed head angles and optional FOV\n"
         "      --head-position X,Y,Z     lean right, up, forward in metres\n"
         "\n"
         "Testing & Diagnostics:\n"
         "      --headless                no window, no sound, as fast as possible\n"
         "      --trace-joystick          print joystick/gamepad sample changes\n"
         "      --dump-frames DIR         write distinct frames as PPM into DIR\n"
         "      --time-limit SECONDS      stop after virtual seconds\n"
         "      --self-test               run the built-in self-test");
}

/* Match "--opt VALUE" or "--opt=VALUE". Returns 1 matched, 0 no, -1 missing value. */
static int match_option(int argc, char **argv, int *i, const char *option, const char **value)
{
    const char *arg = argv[*i];
    size_t len = strlen(option);

    if (strncmp(arg, option, len) != 0)
        return 0;
    if (arg[len] == '=') {
        *value = arg + len + 1;
        return **value ? 1 : -1;
    }
    if (arg[len] != '\0')
        return 0;
    if (*i + 1 >= argc)
        return -1;
    *value = argv[++*i];
    return 1;
}

static int parse_value(int argc, char **argv, int *i, const char *long_opt,
                       const char *short_opt, const char **value)
{
    int m = match_option(argc, argv, i, long_opt, value);
    if (m != 0)
        return m;
    if (short_opt && strcmp(argv[*i], short_opt) == 0) {
        if (*i + 1 >= argc)
            return -1;
        *value = argv[++*i];
        return 1;
    }
    return 0;
}

static float number_value(const char *opt, const char *text, float low, float high)
{
    char *end = NULL;
    float value = text ? strtof(text, &end) : 0;

    if (!text || !end || *end || end == text || !(value >= low && value <= high)) {
        fprintf(stderr, "ef2000-modern: %s needs a number from %g to %g\n", opt,
                (double)low, (double)high);
        exit(2);
    }
    return value;
}

static void head_value(const char *opt, const char *text, int require_stereo)
{
    ef_video_gl_options *o = &ef_video_gl;
    char rest;
    int count = text ? sscanf(text, "%f,%f,%f,%f%c", &o->yaw, &o->pitch,
                              &o->roll, &o->field_of_view, &rest) : 0;

    if (require_stereo) {
        if (count != 3) {
            fprintf(stderr, "ef2000-modern: %s needs YAW,PITCH,ROLL\n", opt);
            exit(2);
        }
        o->mode = EF_VIEW_STEREO;
        return;
    }
    if (count < 3 || count > 4 || o->field_of_view < 0 || o->field_of_view > 170) {
        fprintf(stderr, "ef2000-modern: %s needs YAW,PITCH,ROLL[,FOV]\n", opt);
        exit(2);
    }
}

static void position_value(const char *text)
{
    float *p = ef_video_gl.position;
    char rest;

    if (!text ||
        sscanf(text, "%f,%f,%f%c", &p[0], &p[1], &p[2], &rest) != 3 ||
        !isfinite(p[0]) || !isfinite(p[1]) || !isfinite(p[2])) {
        fputs("ef2000-modern: --head-position needs RIGHT,UP,FORWARD in metres\n", stderr);
        exit(2);
    }
    p[1] = -p[1]; /* seat Y points down */
}

static void geometry_value(const char *text)
{
    int w = 0, h = 0;
    char rest;

    if (!text || sscanf(text, "%dx%d%c", &w, &h, &rest) != 2 ||
        w <= 0 || h <= 0 || w > 16384 || h > 16384) {
        fputs("ef2000-modern: --geometry needs WIDTHxHEIGHT\n", stderr);
        exit(2);
    }
    ef_video_gl.width = w;
    ef_video_gl.height = h;
}

static void axes_argument(const char *value)
{
    const char *p = value;
    int count = 0;

    while (*p) {
        int dir = 1;
        char *end = NULL;
        unsigned long idx;

        if (*p == '-') {
            dir = -1;
            ++p;
        }
        idx = strtoul(p, &end, 10);
        if (end == p || idx > 31 || (*end != ',' && *end != '\0') || count >= 4) {
            fputs("ef2000-modern: --joystick-axes needs 2 or 4 axes (e.g. 0,-1,2,3)\n", stderr);
            exit(2);
        }
        ef_video_gl.joystick_axis_index[count] = (unsigned)idx;
        ef_video_gl.joystick_axis_dir[count] = dir;
        ++count;
        if (*end == ',') {
            p = end + 1;
            if (!*p) {
                fputs("ef2000-modern: --joystick-axes has trailing comma\n", stderr);
                exit(2);
            }
        } else {
            break;
        }
    }
    if (count != 2 && count != 4) {
        fputs("ef2000-modern: --joystick-axes needs 2 or 4 axes\n", stderr);
        exit(2);
    }
    ef_video_gl.joystick_axis_count = count;
    ef_video_gl.gamepad_raw = 1;
    ef_video_gl.cli_overrides |= (1u << EF_SET_PAD_PROFILE);
}

int main(int argc, char **argv)
{
    char **forward = (char **)calloc((size_t)argc + 8u, sizeof(char *));
    int kept = 1, i, m;
    int show_paths = 0, quiet_run = 0, state_dir_given = 0;
    const char *val = NULL;

    if (!forward)
        return 1;
    forward[0] = argv[0];

    /* SDL3-6 / INT-1 / INT-2 / INT-3: set metadata before SDL_Init. */
    SDL_SetAppMetadata("EF2000", EF2000_MODERN_VERSION, "ef2000");
    user_dirs_init("ef2000");

    for (i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (strcmp(arg, "--") == 0) {
            while (i < argc)
                forward[kept++] = argv[i++];
            break;
        }
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            print_usage();
            free(forward);
            return 0;
        }
        if (strcmp(arg, "-v") == 0 || strcmp(arg, "--version") == 0) {
            printf("ef2000-modern %s\n", EF2000_MODERN_VERSION);
            free(forward);
            return 0;
        }
        if (strcmp(arg, "--show-paths") == 0) {
            show_paths = 1;
        } else if (strcmp(arg, "-f") == 0 || strcmp(arg, "--fullscreen") == 0) {
            ef_video_gl.fullscreen = 1;
            ef_video_gl.cli_overrides |= (1u << EF_SET_FULLSCREEN);
        } else if (strcmp(arg, "-w") == 0 || strcmp(arg, "--windowed") == 0) {
            ef_video_gl.fullscreen = 0;
            ef_video_gl.cli_overrides |= (1u << EF_SET_FULLSCREEN);
        } else if (strcmp(arg, "--mute") == 0) {
            ef_video_gl.mute = 1;
            ef_video_gl.cli_overrides |= (1u << EF_SET_MUTE);
        } else if (strcmp(arg, "--no-save") == 0) {
            ef_video_gl.no_save = 1;
            forward[kept++] = argv[i];
        } else if (strcmp(arg, "--gles") == 0) {
            ef_video_gl.gles = 1;
        } else if (strcmp(arg, "--original") == 0) {
            ef_video_gl.software = 1;
            ef_video_gl.cli_overrides |= (1u << EF_SET_RENDERER);
        } else if (strcmp(arg, "--smooth-scaling") == 0) {
            ef_video_gl.smooth_scaling = 1;
            ef_video_gl.cli_overrides |= (1u << EF_SET_SMOOTH_SCALING);
        } else if (strcmp(arg, "--show-fps") == 0) {
            ef_video_gl.show_fps = 1;
            ef_video_gl.cli_overrides |= (1u << EF_SET_SHOW_FPS);
        } else if (strcmp(arg, "--gamepad-raw") == 0) {
            ef_video_gl.gamepad_raw = 1;
            ef_video_gl.cli_overrides |= (1u << EF_SET_PAD_PROFILE);
        } else if (strcmp(arg, "--trace-joystick") == 0) {
            ef_video_gl.trace_joystick = 1;
        } else if (strcmp(arg, "--vr") == 0) {
            ef_video_gl.mode = EF_VIEW_HEADSET;
        } else if (strcmp(arg, "--stereo") == 0) {
            ef_video_gl.mode = EF_VIEW_STEREO;
        } else if ((m = parse_value(argc, argv, &i, "--geometry", "-g", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --geometry needs WIDTHxHEIGHT\n", stderr); return 2; }
            geometry_value(val);
        } else if ((m = match_option(argc, argv, &i, "--vsync", &val)) != 0) {
            if (m < 0 || (strcmp(val, "on") && strcmp(val, "off"))) {
                fputs("ef2000-modern: --vsync needs on or off\n", stderr);
                return 2;
            }
            ef_video_gl.vsync = !strcmp(val, "on");
            ef_video_gl.cli_overrides |= (1u << EF_SET_VSYNC);
        } else if ((m = match_option(argc, argv, &i, "--aspect-ratio", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --aspect-ratio needs 4:3, native, or stretch\n", stderr); return 2; }
            if (strcmp(val, "4:3") == 0)
                ef_video_gl.aspect = EF_ASPECT_4_3;
            else if (strcmp(val, "native") == 0)
                ef_video_gl.aspect = EF_ASPECT_NATIVE;
            else if (strcmp(val, "stretch") == 0)
                ef_video_gl.aspect = EF_ASPECT_STRETCH;
            else {
                fputs("ef2000-modern: --aspect-ratio needs 4:3, native, or stretch\n", stderr);
                return 2;
            }
            ef_video_gl.cli_overrides |= (1u << EF_SET_ASPECT);
        } else if ((m = match_option(argc, argv, &i, "--config-dir", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --config-dir needs a directory\n", stderr); return 2; }
            user_dirs_option("--config-dir", val);
        } else if ((m = match_option(argc, argv, &i, "--state-dir", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --state-dir needs a directory\n", stderr); return 2; }
            user_dirs_option("--state-dir", val);
            state_dir_given = 1;
        } else if ((m = match_option(argc, argv, &i, "--user-data-dir", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --user-data-dir needs a directory\n", stderr); return 2; }
            user_dirs_option("--user-data-dir", val);
        } else if ((m = match_option(argc, argv, &i, "--cache-dir", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --cache-dir needs a directory\n", stderr); return 2; }
            user_dirs_option("--cache-dir", val);
        } else if ((m = match_option(argc, argv, &i, "--joystick-axes", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --joystick-axes needs 2 or 4 axes\n", stderr); return 2; }
            axes_argument(val);
        } else if ((m = match_option(argc, argv, &i, "--overlay-frame-bmp", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --overlay-frame-bmp needs a file\n", stderr); return 2; }
            ef_video_gl.overlay_frame_bmp = val;
        } else if ((m = match_option(argc, argv, &i, "--overlay-font-bmp", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --overlay-font-bmp needs a file\n", stderr); return 2; }
            ef_video_gl.overlay_font_bmp = val;
        } else if ((m = match_option(argc, argv, &i, "--overlay-symbols-bmp", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --overlay-symbols-bmp needs a file\n", stderr); return 2; }
            ef_video_gl.overlay_symbols_bmp = val;
        } else if ((m = match_option(argc, argv, &i, "--overlay-skin-dir", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --overlay-skin-dir needs a directory\n", stderr); return 2; }
            ef_video_gl.overlay_skin_dir = val;
        } else if ((m = match_option(argc, argv, &i, "--overlay-frame-border", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --overlay-frame-border needs a number\n", stderr); return 2; }
            ef_video_gl.overlay_frame_border = (int)number_value("--overlay-frame-border", val, 1, 32);
        } else if ((m = match_option(argc, argv, &i, "--msaa", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --msaa needs a number\n", stderr); return 2; }
            ef_video_gl.samples = (int)number_value("--msaa", val, 0, 16);
        } else if ((m = match_option(argc, argv, &i, "--eye-distance", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --eye-distance needs a number\n", stderr); return 2; }
            ef_video_gl.eye_distance = number_value("--eye-distance", val, 0, 100000) / 1000;
        } else if ((m = match_option(argc, argv, &i, "--overlay-distance", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --overlay-distance needs a number\n", stderr); return 2; }
            ef_video_gl.overlay_distance = number_value("--overlay-distance", val, 0, 1000);
        } else if ((m = match_option(argc, argv, &i, "--vr-sim", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --vr-sim needs YAW,PITCH,ROLL\n", stderr); return 2; }
            head_value("--vr-sim", val, 1);
        } else if ((m = match_option(argc, argv, &i, "--head", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --head needs YAW,PITCH,ROLL[,FOV]\n", stderr); return 2; }
            head_value("--head", val, 0);
        } else if ((m = match_option(argc, argv, &i, "--head-position", &val)) != 0) {
            if (m < 0) { fputs("ef2000-modern: --head-position needs RIGHT,UP,FORWARD\n", stderr); return 2; }
            position_value(val);
        } else {
            if (strcmp(arg, "--self-test") == 0 ||
                strcmp(arg, "--list-probes") == 0 ||
                strncmp(arg, "--replay-call", 13) == 0)
                quiet_run = 1;
            forward[kept++] = argv[i];
        }
    }

    if (show_paths) {
        user_dirs_show(stdout);
        free(forward);
        return 0;
    }

    /* Forward resolved state dir when explicitly overridden or in portable mode (DIR-11). */
    if (state_dir_given || user_dirs_is_portable()) {
        const char *state = user_dir(USER_STATE);
        if (state) {
            forward[kept++] = (char *)"--state-dir";
            forward[kept++] = (char *)state;
        }
    }
    forward[kept] = NULL;

    if (!quiet_run && kept > 1) {
        /* LOG-1 / LOG-2 / LOG-3: startup report on stderr for normal runs. */
        report_program("ef2000-modern", EF2000_MODERN_VERSION);
        user_dirs_show(stderr);
    }

    {
        int rc = ef_decomp_main(kept, forward);
        free(forward);
        return rc;
    }
}
