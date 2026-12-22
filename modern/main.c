/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* ef2000-modern: the options of the OpenGL port, then the common main of
 * decomp/standalone (renamed ef_decomp_main by the build). */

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
         "All options of ef2000-decomp work too:\n");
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
        } else if (strcmp(argv[i], "--msaa") == 0) {
            char *end = NULL;
            long samples = i + 1 < argc ? strtol(argv[++i], &end, 10) : -1;
            if (!end || *end || end == argv[i] || samples < 0 || samples > 16) {
                fputs("ef2000-modern: --msaa needs a number from 0 to 16\n", stderr);
                return 2;
            }
            ef_video_gl.samples = (int)samples;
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
