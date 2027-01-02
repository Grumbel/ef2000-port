/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Common entry point for the first native Linux and DOS decomp builds.
 * This is a bootstrap, not the still-unrecovered EF2000 game entry point.
 * These two globals are fixture data, not the original game's initializers. */

#if !defined(__WATCOMC__)
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700 /* realpath */
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(__WATCOMC__)
#include <errno.h>
#include <strings.h>
#if defined(_WIN32)
#include "windows/posix_windows.h"
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#endif

#include "ef_abi.h"
#include "ef_globals.h"
#if !defined(__WATCOMC__)
#include "decomp_files.h"
#include "decomp_image.h"
#include "decomp_startup.h"
#if defined(EF_DECOMP_SDL)
#include "decomp_sdl.h"
#endif
#endif

#if !defined(EF_DECOMP_NATIVE)
int32_t g_hiscore_current;
ef_hiscore_entry g_hiscore_table[10];
#endif

#if defined(__WATCOMC__)
#define EF_BUILD_PLATFORM "DOS / OpenWatcom"
#elif defined(_WIN32)
#define EF_BUILD_PLATFORM "Windows / GCC"
#else
#define EF_BUILD_PLATFORM "Linux / GCC"
#endif

#if !defined(__WATCOMC__)
/* --dump-frames DIR: write each distinct presented frame as PPM. */
typedef struct frame_dump {
    const char *dir;
    unsigned written;
    int failed;
    unsigned last_width, last_height;
    uint8_t last[EF_DECOMP_CAPTURE_MAX], rgb[EF_DECOMP_CAPTURE_MAX];
} frame_dump;

static void dump_frame(void *data)
{
    frame_dump *dump = (frame_dump *)data;
    char path[4096];
    FILE *out;
    unsigned width, height;
    size_t bytes;
    int ok;
    if (!ef_decomp_capture_vga(dump->rgb, &width, &height))
        return;
    bytes = (size_t)width * height * 3u;
    if (dump->written && width == dump->last_width && height == dump->last_height &&
        memcmp(dump->rgb, dump->last, bytes) == 0)
        return;
    memcpy(dump->last, dump->rgb, bytes);
    dump->last_width = width;
    dump->last_height = height;
    snprintf(path, sizeof(path), "%s/frame-%05u-%07llu.ppm", dump->dir, dump->written,
             (unsigned long long)(ef_decomp_virtual_time_us() / 1000u));
    out = fopen(path, "wb");
    ok = out && fprintf(out, "P6\n%u %u\n255\n", width, height) >= 0 &&
         fwrite(dump->rgb, 1, bytes, out) == bytes;
    if (out && fclose(out) != 0)
        ok = 0;
    if (!ok) {
        if (!dump->failed)
            fprintf(stderr, "ef2000-decomp: cannot write %s: %s\n", path, strerror(errno));
        dump->failed = 1;
        return;
    }
    ++dump->written;
}

static int run_headless;

/* A headless menu waits for input that it cannot get: end the run
 * cleanly when the virtual time limit is reached. */
static void time_limit_reached(void *data)
{
    frame_dump *dump = (frame_dump *)data;
    fflush(stdout);
    if (dump->dir)
        dump_frame(dump);
    printf("Stopped after the time limit of %llu virtual seconds.\n",
           (unsigned long long)(ef_decomp_virtual_time_us() / 1000000u));
    if (run_headless)
        puts("A headless run gets no input: the game may just be waiting at a menu.");
    if (dump->dir)
        printf("Wrote %u frame(s) to %s%s\n", dump->written, dump->dir,
               dump->failed ? " (some frames could not be written)" : "");
    else
        puts("Pass --dump-frames DIR to save the presented frames as PPM images.");
    fflush(stdout);
    _exit(0);
}

#if defined(EF_DECOMP_SDL)
static void window_closed(void *data)
{
    frame_dump *dump = (frame_dump *)data;
    if (dump->dir) {
        dump_frame(dump);
        printf("Wrote %u frame(s) to %s%s\n", dump->written, dump->dir,
               dump->failed ? " (some frames could not be written)" : "");
    }
    puts("Window closed.");
    fflush(stdout);
    _exit(0);
}
#endif
#endif

static int self_test(void)
{
#if defined(EF_DECOMP_NATIVE)
    /* The table lives in guest RAM natively; test it in a blank image. */
    static const uint8_t blank = 0;
    if (ef_decomp_memory_load(&blank, 1u, 0x00200000u) != 0)
        return 1;
#endif
    g_hiscore_table[9].score = -42;
    g_hiscore_current = -41;
    if (hiscore_qualifies() != 1)
        return 1;

    g_hiscore_current = -42;
    if (hiscore_qualifies() != 0)
        return 1;

    g_hiscore_current = -43;
    if (hiscore_qualifies() != 0)
        return 1;

    puts("Recovered C high-score comparison: passed");
    return 0;
}

#if defined(__WATCOMC__)
int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        puts("Usage: ef2000-decomp [--help | --self-test]");
        puts("Standalone recovered-source bootstrap; gameplay is not implemented.");
        return 0;
    }
    if (argc > 1 && (argc != 2 || strcmp(argv[1], "--self-test") != 0)) {
        fputs("ef2000-decomp: unsupported argument (try --help)\n", stderr);
        return 2;
    }
    printf("EF2000 decomp bootstrap (%s)\n", EF_BUILD_PLATFORM);
    if (self_test() != 0) {
        fputs("Recovered C high-score comparison: FAILED\n", stderr);
        return 1;
    }
    return 0;
}
#else
static const char *const probe_names[] = {
    "startup", "arena", "main", "main-exit", "main-channel",
    "x32", "x32-vectors", "x32-traps", "x32-input", "x32-timer",
    "x32-tactcom", "x32-tactcom-timer", "x32-tactcom-ail",
    "x32-tactcom-ail-irq", "x32-tactcom-ail-vectors",
    "x32-tactcom-ail-callback", "x32-tactcom-ail-module",
    "x32-tactcom-ail-slot", "x32-tactcom-ail-rate",
    "x32-tactcom-ail-start", "x32-tactcom-ail-finish",
};
#define PROBE_COUNT (sizeof(probe_names) / sizeof(probe_names[0]))

/* "--probe-" + longest name; the probe dispatch compares these strings. */
static char probe_option[PROBE_COUNT][48];

static void print_usage(FILE *out)
{
    unsigned i;
    fputs("Usage: ef2000-decomp [OPTIONS] GAME_DIR\n"
          "       ef2000-decomp [OPTIONS] --image _EF2000.EXE\n"
          "       ef2000-decomp --self-test\n"
          "\n"
          "Run the recovered EF2000 C code natively against an original installation.\n"
          "GAME_DIR is the EF2000 directory holding _EF2000.EXE and the game data\n"
          "(German or English TACTCOM, see docs/executable.md).\n"
          "The game runs in a window (keyboard, mouse and joystick) until it reaches code that\n"
          "is not recovered yet; without a display it runs headless.\n"
          "\n"
          "General:\n"
          "  -h, --help             show this help\n"
          "      --skip-intro       skip intro animations and jump to the main menu\n"
          "      --self-test        run the built-in recovered-code self-test\n"
          "\n"
          "Display, Audio & Input:\n"
          "      --scale N          window size in multiples of 320x200 (default 4)\n"
          "      --sound on|off     play configured effects and speech (default on in\n"
          "                         a window). Music is disabled.\n"
          "      --joystick auto|off|N\n"
          "                         first usable SDL joystick (default), keyboard,\n"
          "                         or a zero-based device index\n"
          "\n"
          "Paths & Saves:\n"
          "      --image FILE       original _EF2000.EXE (default: GAME_DIR/_EF2000.EXE)\n"
          "      --data-dir DIR     game data directory (default: GAME_DIR, or the\n"
          "                         directory of --image)\n"
          "      --state-dir DIR    keep saved games, settings, custom missions and high\n"
          "                         scores in DIR/saves (default in a window:\n"
#if defined(_WIN32)
          "                         %LOCALAPPDATA%\\ef2000)\n"
#else
          "                         $XDG_STATE_HOME/ef2000, else ~/.local/state/ef2000)\n"
#endif
          "      --no-save          keep them only until the game ends\n"
          "      --original-config  probe the original driver setup with EF2000.CFG\n"
          "                         unchanged; saves only with --state-dir\n"
          "\n"
          "Testing & Diagnostics:\n"
          "      --headless         run without a window, as fast as possible\n"
          "      --dump-frames DIR  write each distinct presented frame as PPM into DIR\n"
          "      --time-limit SECONDS\n"
          "                         stop cleanly after this much virtual game time\n"
          "                         (default: none in a window, 600 headless;\n"
          "                         0 runs until the game stops)\n"
          "      --probe NAME       run probe NAME (default: startup); --probe-NAME works too\n"
          "      --list-probes      list the probe names\n"
          "      --replay-call ADDR lockstep replay (tools/native_lockstep.py): call\n"
          "                         the native C for ADDR on the guest RAM snapshot\n"
          "                         --replay-ram FILE with --replay-regs EAX,EDX,EBX,ECX\n"
          "                         (hex) and write the result to --replay-out FILE\n"
          "\n"
          "Example:\n"
          "  ef2000-decomp --dump-frames /tmp/frames ~/games/EF2000\n", out);
    if (out == stdout) {
        fputs("\nProbes:", out);
        for (i = 0; i < PROBE_COUNT; i++)
            fprintf(out, "%s%s", i % 5 ? " " : "\n  ", probe_names[i]);
        fputc('\n', out);
    }
}

static int usage_error(const char *message, const char *detail)
{
    fprintf(stderr, "ef2000-decomp: %s%s%s%s\n", message, detail ? " '" : "",
            detail ? detail : "", detail ? "'" : "");
    fputs("Try 'ef2000-decomp --help' for usage.\n", stderr);
    return 2;
}

static const char *find_probe(const char *name)
{
    unsigned i;
    for (i = 0; i < PROBE_COUNT; i++) {
        if (strcmp(name, probe_names[i]) == 0) {
            snprintf(probe_option[i], sizeof(probe_option[i]), "--probe-%s", name);
            return probe_option[i];
        }
    }
    return NULL;
}

/* "--opt VALUE" or "--opt=VALUE": 1 matched, 0 not this option, -1 missing. */
static int option_value(int argc, char **argv, int *index, const char *option,
                        const char **value)
{
    const char *arg = argv[*index];
    size_t length = strlen(option);
    if (strncmp(arg, option, length) != 0)
        return 0;
    if (arg[length] == '=') {
        *value = arg + length + 1;
        return **value ? 1 : -1;
    }
    if (arg[length] != 0)
        return 0;
    if (*index + 1 >= argc)
        return -1;
    *value = argv[++*index];
    return 1;
}

static int is_directory(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* DIR/NAME with DOS case-insensitivity; NULL when absent. */
static char *find_dos_file(const char *dir, const char *name)
{
    DIR *entries = opendir(dir);
    struct dirent *entry;
    char *result = NULL;
    if (!entries)
        return NULL;
    while ((entry = readdir(entries)) != NULL) {
        if (strcasecmp(entry->d_name, name) == 0) {
            size_t length = strlen(dir), size = length + strlen(entry->d_name) + 2;
            while (length > 1 && dir[length - 1] == '/')
                length--;
            if ((result = (char *)malloc(size)) != NULL)
                snprintf(result, size, "%.*s/%s", (int)length, dir, entry->d_name);
            break;
        }
    }
    closedir(entries);
    return result;
}

/* EF2000.CFG settings that depend on the host devices of this run. */
static const char *const device_keys[] = {
    "MUSIC", "SOUNDFX", "SPEECH", "CONTROL", "JOY_FACTOR", "STICK"
};
#define DEVICE_KEYS (sizeof(device_keys) / sizeof(device_keys[0]))

/* The player's own value and the one this run uses instead. */
typedef struct device_setting {
    int forced;
    long own, used;
} device_setting;
static device_setting device_settings[DEVICE_KEYS];
static int device_axes, device_audio;

static long device_value(size_t key, long old)
{
    const char *name = device_keys[key];
    long value = 0;
    if (device_audio && (!strcmp(name, "SOUNDFX") || !strcmp(name, "SPEECH")))
        value = old;
    if (!strcmp(name, "CONTROL"))
        value = device_axes != 0;
    if (!strcmp(name, "JOY_FACTOR"))
        value = device_axes && !old ? 100 : old;
    if (!strcmp(name, "STICK")) {
        value = old;
        if (device_axes && device_axes < 4)
            value &= ~(2 | 16); /* throttle and hat */
        if (device_axes && device_axes < 3)
            value &= ~4; /* rudder */
    }
    if (old != value) {
        device_settings[key].forced = 1;
        device_settings[key].own = old;
        device_settings[key].used = value;
    }
    return value;
}

/* A setting the player did not change is saved with its own value. */
static long own_value(size_t key, long written)
{
    const device_setting *setting = &device_settings[key];
    return setting->forced && written == setting->used ? setting->own : written;
}

/* Pass the integer of each device setting in TEXT (NUL-terminated) through
 * VALUE_OF: 1 with a malloc'ed copy, 0 if nothing changed, -1 on failure.
 * An optional comma and volume after the integer stay as they are. */
static int rewrite_settings(const char *text, size_t size, long (*value_of)(size_t, long),
                            char **result, size_t *length)
{
    size_t i, line, copied = 0;
    int changed = 0;
    /* A setting takes at least seven bytes and its new value adds at most
     * twenty. */
    char *output = (char *)malloc(size * 4 + 1);
    if (!output)
        return -1;
    *result = output;
    for (line = 0; line < size; ) {
        for (i = 0; i < DEVICE_KEYS; ++i) {
            size_t n = strlen(device_keys[i]);
            const char *start = text + line + n;
            char *end;
            long old, value;
            if (strncasecmp(text + line, device_keys[i], n) != 0)
                continue;
            start += strspn(start, " \t");
            if (*start != '=')
                continue;
            ++start;
            start += strspn(start, " \t");
            if (*start == '\r' || *start == '\n')
                break;
            old = strtol(start, &end, 10);
            if (end == start)
                break;
            value = value_of(i, old);
            if (old != value) {
                size_t kept = (size_t)(start - text) - copied;
                memcpy(output, text + copied, kept);
                output += kept;
                output += sprintf(output, "%ld", value);
                copied = (size_t)(end - text);
                changed = 1;
            }
            break;
        }
        line += strcspn(text + line, "\r\n") + 1;
    }
    memcpy(output, text + copied, size - copied);
    *length = (size_t)(output - *result) + size - copied;
    if (!changed)
        free(*result);
    return changed;
}

/* Settings forced for this run's devices do not reach the saved file. */
static void *filter_save(const char *name, const void *data, size_t *size)
{
    char *text, *result = NULL;
    size_t length;
    int changed;
    if (strcasecmp(name, "EF2000.CFG") != 0 || !(text = (char *)malloc(*size + 1)))
        return NULL;
    memcpy(text, data, *size);
    text[*size] = 0;
    changed = rewrite_settings(text, *size, own_value, &result, &length);
    free(text);
    if (changed <= 0)
        return NULL;
    *size = length;
    return result;
}

/* Fit the settings to this run's devices. Only the virtual file changes.
 * Settings the game saved earlier take precedence. */
static int configure_devices(const char *data_dir, const char *saves_dir, int axes, int audio)
{
    char *path = saves_dir ? find_dos_file(saves_dir, "EF2000.CFG") : NULL;
    FILE *input;
    char *text = NULL;
    long size;
    size_t length;
    char *config = NULL;
    int changed;
    if (!path && !(path = find_dos_file(data_dir, "EF2000.CFG")))
        return 0;
    input = fopen(path, "rb");
    free(path);
    if (!input)
        return -1;
    if (fseek(input, 0, SEEK_END) != 0 || (size = ftell(input)) < 0 || size > 65536 ||
        fseek(input, 0, SEEK_SET) != 0 || !(text = (char *)malloc((size_t)size + 1)) ||
        fread(text, 1, (size_t)size, input) != (size_t)size) {
        fclose(input);
        free(text);
        return -1;
    }
    fclose(input);
    text[size] = 0;
    device_axes = axes;
    device_audio = audio;
    changed = rewrite_settings(text, (size_t)size, device_value, &config, &length);
    if (changed > 0) {
        if (ef_decomp_files_override("EF2000.CFG", config, length) != 0)
            changed = -1;
        free(config);
    }
    free(text);
    return changed;
}

#if defined(_WIN32)
#define NO_STATE_HOME "no LOCALAPPDATA directory"

/* STATE_DIR/saves, by default %LOCALAPPDATA%/ef2000/saves. */
static char *saves_directory(const char *state_dir)
{
    const char *parent = state_dir ? state_dir : getenv("LOCALAPPDATA");
    const char *middle = state_dir ? "" : "/ef2000";
    size_t size;
    char *path, *p;
    if (!parent || !parent[0])
        return NULL;
    size = strlen(parent) + strlen(middle) + sizeof("/saves");
    if ((path = (char *)malloc(size)) != NULL)
        snprintf(path, size, "%s%s/saves", parent, middle);
    for (p = path; p && *p; p++)
        if (*p == '\\')
            *p = '/';
    return path;
}

/* Whether PATH, which need not exist yet, is DIR or lies below it. */
static int is_inside(const char *path, const char *dir)
{
    char *copy = strdup(path), *root = realpath(dir, NULL), *real, *slash;
    size_t length;
    int inside = 0;
    if (!copy || !root) {
        free(copy);
        free(root);
        return 0;
    }
    while (!(real = realpath(copy, NULL)) && (slash = strrchr(copy, '/')) != NULL)
        *slash = 0;
    if (!real)
        real = realpath(".", NULL);
    length = strlen(root);
    while (length && root[length - 1] == '/')
        length--;
    if (real)
        inside = _strnicmp(real, root, length) == 0 &&
                 (real[length] == 0 || real[length] == '/');
    free(copy);
    free(root);
    free(real);
    return inside;
}
#else
#define NO_STATE_HOME "no absolute XDG_STATE_HOME or HOME"

/* STATE_DIR/saves, by default under $XDG_STATE_HOME/ef2000. The other
 * runners keep their own files beside it. NULL if there is no home. */
static char *saves_directory(const char *state_dir)
{
    const char *parts[2] = { state_dir, "" };
    size_t size;
    char *path;
    if (!state_dir) {
        parts[0] = getenv("XDG_STATE_HOME");
        parts[1] = "/ef2000";
        if (!parts[0] || parts[0][0] != '/') {
            parts[0] = getenv("HOME");
            parts[1] = "/.local/state/ef2000";
            if (!parts[0] || parts[0][0] != '/')
                return NULL;
        }
    }
    size = strlen(parts[0]) + strlen(parts[1]) + sizeof("/saves");
    if ((path = (char *)malloc(size)) != NULL)
        snprintf(path, size, "%s%s/saves", parts[0], parts[1]);
    return path;
}

/* Whether PATH, which need not exist yet, is DIR or lies below it. */
static int is_inside(const char *path, const char *dir)
{
    struct stat root, st;
    char *copy, *slash, *real;
    int inside = 0;
    if (stat(dir, &root) != 0 || !(copy = strdup(path)))
        return 0;
    while (!(real = realpath(copy, NULL)) && (slash = strrchr(copy, '/')) != NULL &&
           slash != copy)
        *slash = 0;
    free(copy);
    if (!real)
        real = realpath(".", NULL);
    while (real && !inside) {
        inside = stat(real, &st) == 0 && st.st_dev == root.st_dev && st.st_ino == root.st_ino;
        slash = strrchr(real, '/');
        if (!slash || slash[1] == 0)
            break;
        slash[slash == real] = 0;
    }
    free(real);
    return inside;
}
#endif

static int standalone_main(int argc, char **argv)
{
    const char *game_path = NULL, *image_path = NULL, *data_dir = NULL;
    const char *probe_type = NULL, *value;
    int self_test_only = 0, original_config = 0, options_done = 0, i;
    static frame_dump dump;
    char *found_image = NULL, *saves_dir = NULL;
    const char *state_dir = NULL;
    int no_save = 0;
    unsigned long time_limit = 600u, scale = 4u;
    int headless = 0, time_limit_given = 0, skip_intro = 0;
    int joystick_index = -1, axes = 0, sound = 1, audio = 0;
    const char *replay_call = NULL, *replay_regs = "0,0,0,0";
    const char *replay_ram = NULL, *replay_out = NULL;

    if (argc == 1) {
#if defined(_WIN32)
        /* Started from the Explorer inside the game directory. */
        if ((found_image = find_dos_file(".", "_EF2000.EXE")) != NULL) {
            free(found_image);
            found_image = NULL;
            game_path = ".";
        } else
#endif
        {
            print_usage(stderr);
            return 2;
        }
    }
    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        int matched;
        if (options_done || arg[0] != '-' || arg[1] == 0) {
            if (game_path)
                return usage_error("only one GAME_DIR may be given; extra argument", arg);
            game_path = arg;
            continue;
        }
        if (strcmp(arg, "--") == 0) {
            options_done = 1;
        } else if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            print_usage(stdout);
            return 0;
        } else if (strcmp(arg, "--list-probes") == 0) {
            unsigned p;
            for (p = 0; p < PROBE_COUNT; p++)
                puts(probe_names[p]);
            return 0;
        } else if (strcmp(arg, "--self-test") == 0) {
            self_test_only = 1;
        } else if (strcmp(arg, "--original-config") == 0) {
            original_config = 1;
        } else if (strcmp(arg, "--no-save") == 0) {
            no_save = 1;
        } else if (strcmp(arg, "--skip-intro") == 0) {
            skip_intro = 1;
        } else if ((matched = option_value(argc, argv, &i, "--state-dir", &value)) != 0) {
            if (matched < 0 || !*value)
                return usage_error("--state-dir needs a directory", NULL);
            if (state_dir)
                return usage_error("--state-dir given twice", NULL);
            state_dir = value;
        } else if ((matched = option_value(argc, argv, &i, "--sound", &value)) != 0) {
            if (matched < 0 || (strcmp(value, "on") && strcmp(value, "off")))
                return usage_error("--sound needs on or off", NULL);
            sound = !strcmp(value, "on");
        } else if ((matched = option_value(argc, argv, &i, "--joystick", &value)) != 0) {
            if (matched < 0)
                return usage_error("--joystick needs auto, off or a device index", NULL);
            if (!strcmp(value, "off"))
                joystick_index = -2;
            else if (!strcmp(value, "auto"))
                joystick_index = -1;
            else {
                char *end;
                long index = strtol(value, &end, 10);
                if (!*value || *end || index < 0 || index > INT32_MAX)
                    return usage_error("invalid joystick index", value);
                joystick_index = (int)index;
            }
        } else if ((matched = option_value(argc, argv, &i, "--image", &value)) != 0) {
            if (matched < 0)
                return usage_error("--image needs the path of _EF2000.EXE", NULL);
            if (image_path)
                return usage_error("--image given twice", NULL);
            image_path = value;
        } else if ((matched = option_value(argc, argv, &i, "--data-dir", &value)) != 0) {
            if (matched < 0)
                return usage_error("--data-dir needs a directory", NULL);
            if (data_dir)
                return usage_error("--data-dir given twice", NULL);
            if (!is_directory(value))
                return usage_error("--data-dir is not a directory:", value);
            data_dir = value;
        } else if ((matched = option_value(argc, argv, &i, "--dump-frames", &value)) != 0) {
            if (matched < 0)
                return usage_error("--dump-frames needs a directory", NULL);
            if (dump.dir)
                return usage_error("--dump-frames given twice", NULL);
            dump.dir = value;
        } else if ((matched = option_value(argc, argv, &i, "--time-limit", &value)) != 0) {
            char *end;
            if (matched < 0)
                return usage_error("--time-limit needs a number of seconds", NULL);
            errno = 0;
            time_limit = strtoul(value, &end, 10);
            if (*end || errno || value[0] == '-' || time_limit > 86400u * 365u)
                return usage_error("--time-limit is not a number of seconds:", value);
            time_limit_given = 1;
        } else if ((matched = option_value(argc, argv, &i, "--replay-call", &value)) != 0) {
            if (matched < 0)
                return usage_error("--replay-call needs a guest address", NULL);
            replay_call = value;
        } else if ((matched = option_value(argc, argv, &i, "--replay-regs", &value)) != 0) {
            if (matched < 0)
                return usage_error("--replay-regs needs hex EAX,EDX,EBX,ECX", NULL);
            replay_regs = value;
        } else if ((matched = option_value(argc, argv, &i, "--replay-ram", &value)) != 0) {
            if (matched < 0)
                return usage_error("--replay-ram needs a file", NULL);
            replay_ram = value;
        } else if ((matched = option_value(argc, argv, &i, "--replay-out", &value)) != 0) {
            if (matched < 0)
                return usage_error("--replay-out needs a file", NULL);
            replay_out = value;
        } else if (strcmp(arg, "--headless") == 0) {
            headless = 1;
        } else if ((matched = option_value(argc, argv, &i, "--scale", &value)) != 0) {
            char *end;
            if (matched < 0)
                return usage_error("--scale needs a number", NULL);
            errno = 0;
            scale = strtoul(value, &end, 10);
            if (*end || errno || value[0] == '-' || scale < 1u || scale > 8u)
                return usage_error("--scale must be a number from 1 to 8:", value);
        } else if ((matched = option_value(argc, argv, &i, "--probe", &value)) != 0) {
            const char *probe;
            if (matched < 0)
                return usage_error("--probe needs a name (see --list-probes)", NULL);
            if (!(probe = find_probe(value)))
                return usage_error("unknown probe (see --list-probes):", value);
            if (probe_type)
                return usage_error("only one probe may be given; extra probe", value);
            probe_type = probe;
        } else if (strncmp(arg, "--probe-", 8) == 0) {
            const char *probe = find_probe(arg + 8);
            if (!probe)
                return usage_error("unknown probe option (see --list-probes):", arg);
            if (probe_type)
                return usage_error("only one probe may be given; extra probe", arg);
            probe_type = probe;
        } else {
            return usage_error("unknown option", arg);
        }
    }

    if (self_test_only) {
        if (game_path || image_path || data_dir || dump.dir || probe_type || original_config)
            return usage_error("--self-test takes no other arguments", NULL);
        printf("EF2000 decomp bootstrap (%s)\n", EF_BUILD_PLATFORM);
        if (self_test() != 0) {
            fputs("Recovered C high-score comparison: FAILED\n", stderr);
            return 1;
        }
        return 0;
    }
#if defined(EF_DECOMP_NATIVE)
    if (replay_call || replay_ram || replay_out) {
        uint32_t registers[4], result, stop;
        unsigned long address;
        char *end;
        if (!replay_call || !replay_ram || !replay_out)
            return usage_error("--replay-call needs --replay-ram and --replay-out", NULL);
        address = strtoul(replay_call, &end, 0);
        if (*end || address >= 0x4000000ul)
            return usage_error("--replay-call is not a guest address:", replay_call);
        if (sscanf(replay_regs, "%x,%x,%x,%x", &registers[0], &registers[1],
                   &registers[2], &registers[3]) != 4)
            return usage_error("--replay-regs needs four numbers:", replay_regs);
        if (ef_decomp_replay_call((uint32_t)address, registers, replay_ram, replay_out,
                                  data_dir, &result, &stop) != 0) {
            fprintf(stderr, "ef2000-decomp: replay of 0x%lx failed (no native C, or I/O)\n",
                    address);
            return 1;
        }
        printf("replay: address=0x%08lx result=0x%08x stop=0x%08x\n", address,
               (unsigned)result, (unsigned)stop);
        fflush(stdout);
        _exit(0);
    }
#endif
    if (game_path) {
        if (is_directory(game_path)) {
            if (!data_dir)
                data_dir = game_path;
            if (!image_path) {
                if (!(found_image = find_dos_file(game_path, "_EF2000.EXE"))) {
                    fprintf(stderr, "ef2000-decomp: %s: no _EF2000.EXE here; "
                            "GAME_DIR must be the EF2000 installation directory\n",
                            game_path);
                    return 1;
                }
                image_path = found_image;
            }
        } else if (!image_path) {
            image_path = game_path;
        } else {
            return usage_error("GAME_DIR is not a directory:", game_path);
        }
    }
    if (!image_path)
        return usage_error("no game given: pass GAME_DIR or --image _EF2000.EXE", NULL);
    if (!probe_type)
        probe_type = find_probe("startup");
    ef_decomp_set_skip_intro(skip_intro);
    if (dump.dir) {
        if (mkdir(dump.dir, 0777) != 0 && errno != EEXIST) {
            fprintf(stderr, "ef2000-decomp: --dump-frames %s: %s\n", dump.dir, strerror(errno));
            free(found_image);
            return 1;
        }
        if (!is_directory(dump.dir) || access(dump.dir, W_OK) != 0) {
            fprintf(stderr, "ef2000-decomp: --dump-frames %s: not a writable directory\n",
                    dump.dir);
            free(found_image);
            return 1;
        }
        ef_decomp_set_present_hook(dump_frame, &dump);
    }
#if defined(EF_DECOMP_SDL)
    if (!headless && strcmp(probe_type, "--probe-startup") == 0 &&
        ef_decomp_sdl_open((unsigned)scale, window_closed, &dump)) {
        atexit(ef_decomp_sdl_close);
        if (joystick_index != -2)
            axes = ef_decomp_sdl_joystick(joystick_index);
        if (sound && !original_config)
            audio = ef_decomp_sdl_audio();
        if (!time_limit_given)
            time_limit = 0u;
    } else
#endif
    {
        headless = 1;
    }
    (void)scale;
    (void)joystick_index;
    (void)sound;
    (void)time_limit_given;
    run_headless = headless;
    ef_decomp_set_virtual_time_budget((uint64_t)time_limit * 1000000u);
    ef_decomp_set_time_limit_hook(time_limit_reached, &dump);
    {
        ef_decomp_image_info info;
        char reason[256];
        char *image_dir;
        int startup_run = strcmp(probe_type, "--probe-startup") == 0;
        if (ef_decomp_load_executable(image_path, &info, reason, sizeof(reason)) != 0) {
            fprintf(stderr, "ef2000-decomp: %s: %s\n", image_path, reason);
            free(found_image);
            return 1;
        }
        image_dir = (char *)malloc(strlen(image_path) + 2);
        if (!image_dir) {
            ef_decomp_memory_release();
            free(found_image);
            return 1;
        }
        strcpy(image_dir, image_path);
        {
            char *separator = strrchr(image_dir, '/');
            if (separator)
                separator[separator == image_dir ? 1 : 0] = 0;
            else
                strcpy(image_dir, ".");
        }
        printf("EF2000 decomp bootstrap (%s)\n", EF_BUILD_PLATFORM);
        printf("Original image mapped: %u initialized bytes, BSS through 0x%08x\n",
               info.initialized_size, info.bss_end);
        /* Automated headless runs save only where they are told to. */
        if (startup_run && !no_save && (state_dir || (!headless && !original_config))) {
            const char *problem = NULL;
            if (!(saves_dir = saves_directory(state_dir)))
                problem = NO_STATE_HOME;
            else if (is_inside(saves_dir, data_dir ? data_dir : image_dir))
                problem = "the directory is inside the game directory";
            else if (ef_decomp_files_saves(saves_dir, filter_save) != 0)
                problem = "path too long";
            if (problem) {
                fprintf(stderr, "ef2000-decomp: saves are kept only until the game ends: %s\n",
                        problem);
                free(saves_dir);
                saves_dir = NULL;
            } else {
                printf("Saves: %s\n", saves_dir);
            }
        }
        if (startup_run && !original_config) {
            int changed = configure_devices(data_dir ? data_dir : image_dir, saves_dir,
                                            axes, audio);
            if (changed < 0) {
                fprintf(stderr, "ef2000-decomp: cannot read EF2000.CFG in %s\n",
                        data_dir ? data_dir : image_dir);
                free(image_dir);
                free(found_image);
                ef_decomp_memory_release();
                return 1;
            }
            if (changed > 0 && !audio)
                puts("Virtual EF2000.CFG: MUSIC, SOUNDFX and SPEECH off (file unchanged).");
        }
        if (probe_type) {
            if (strcmp(probe_type, "--probe-x32") == 0 ||
                strcmp(probe_type, "--probe-x32-vectors") == 0 ||
                strcmp(probe_type, "--probe-x32-traps") == 0 ||
                strcmp(probe_type, "--probe-x32-input") == 0 ||
                strcmp(probe_type, "--probe-x32-timer") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-timer") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail-irq") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail-vectors") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail-callback") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail-module") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail-slot") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail-rate") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail-start") == 0 ||
                strcmp(probe_type, "--probe-x32-tactcom-ail-finish") == 0) {
                ef_decomp_x32_probe x32;
                int virtual_ail_finish =
                    strcmp(probe_type, "--probe-x32-tactcom-ail-finish") == 0;
                int virtual_ail_start = virtual_ail_finish ||
                    strcmp(probe_type, "--probe-x32-tactcom-ail-start") == 0;
                int virtual_ail_rate = virtual_ail_start ||
                    strcmp(probe_type, "--probe-x32-tactcom-ail-rate") == 0;
                int virtual_ail_slot = virtual_ail_rate ||
                    strcmp(probe_type, "--probe-x32-tactcom-ail-slot") == 0;
                int virtual_ail_module = virtual_ail_slot ||
                    strcmp(probe_type, "--probe-x32-tactcom-ail-module") == 0;
                int virtual_ail_callback = virtual_ail_module ||
                    strcmp(probe_type, "--probe-x32-tactcom-ail-callback") == 0;
                int virtual_ail_vectors = virtual_ail_callback ||
                    strcmp(probe_type, "--probe-x32-tactcom-ail-vectors") == 0;
                int virtual_ail_irq = virtual_ail_vectors ||
                    strcmp(probe_type, "--probe-x32-tactcom-ail-irq") == 0;
                int virtual_ail_init = virtual_ail_irq ||
                    strcmp(probe_type, "--probe-x32-tactcom-ail") == 0;
                int virtual_sound_timer = virtual_ail_init ||
                    strcmp(probe_type, "--probe-x32-tactcom-timer") == 0;
                int virtual_tactcom = virtual_sound_timer ||
                    strcmp(probe_type, "--probe-x32-tactcom") == 0;
                int virtual_timer = virtual_tactcom ||
                                    strcmp(probe_type, "--probe-x32-timer") == 0;
                int virtual_input = virtual_timer ||
                                    strcmp(probe_type, "--probe-x32-input") == 0;
                int virtual_traps = virtual_input ||
                                    strcmp(probe_type, "--probe-x32-traps") == 0;
                int virtual_vectors = virtual_traps ||
                                      strcmp(probe_type, "--probe-x32-vectors") == 0;
                int x32_status = virtual_ail_finish
                    ? ef_decomp_probe_x32_tactcom_ail_finish(info.bss_end,
                                                              &x32, reason,
                                                              sizeof(reason))
                    : virtual_ail_start
                    ? ef_decomp_probe_x32_tactcom_ail_start(info.bss_end,
                                                             &x32, reason,
                                                             sizeof(reason))
                    : virtual_ail_rate
                    ? ef_decomp_probe_x32_tactcom_ail_rate(info.bss_end,
                                                            &x32, reason,
                                                            sizeof(reason))
                    : virtual_ail_slot
                    ? ef_decomp_probe_x32_tactcom_ail_slot(info.bss_end,
                                                            &x32, reason,
                                                            sizeof(reason))
                    : virtual_ail_module
                    ? ef_decomp_probe_x32_tactcom_ail_module(info.bss_end,
                                                              &x32, reason,
                                                              sizeof(reason))
                    : virtual_ail_callback
                    ? ef_decomp_probe_x32_tactcom_ail_callback(info.bss_end,
                                                                &x32, reason,
                                                                sizeof(reason))
                    : virtual_ail_vectors
                    ? ef_decomp_probe_x32_tactcom_ail_vectors(info.bss_end,
                                                               &x32, reason,
                                                               sizeof(reason))
                    : virtual_ail_irq
                    ? ef_decomp_probe_x32_tactcom_ail_irq(info.bss_end, &x32,
                                                           reason, sizeof(reason))
                    : virtual_ail_init
                    ? ef_decomp_probe_x32_tactcom_ail(info.bss_end, &x32,
                                                       reason, sizeof(reason))
                    : virtual_sound_timer
                        ? ef_decomp_probe_x32_tactcom_timer(info.bss_end, &x32,
                                                         reason, sizeof(reason))
                    : virtual_tactcom
                        ? ef_decomp_probe_x32_tactcom(info.bss_end, &x32,
                                                      reason, sizeof(reason))
                    : virtual_timer
                        ? ef_decomp_probe_x32_timer(info.bss_end, &x32,
                                                reason, sizeof(reason))
                    : virtual_input
                        ? ef_decomp_probe_x32_input(info.bss_end, &x32,
                                                reason, sizeof(reason))
                    : virtual_traps
                        ? ef_decomp_probe_x32_traps(info.bss_end, &x32,
                                                    reason, sizeof(reason))
                    : virtual_vectors
                        ? ef_decomp_probe_x32_vectors(info.bss_end, &x32,
                                                      reason, sizeof(reason))
                        : ef_decomp_probe_x32(info.bss_end, &x32,
                                              reason, sizeof(reason));
                if (x32_status != 0) {
                    fprintf(stderr, "ef2000-decomp: X-32 probe: %s\n", reason);
                    free(image_dir);
                    ef_decomp_memory_release();
                    return 1;
                }
                printf("Recovered pre-main 0xe20: far stub 0x%08x, cleanup 0x%08x\n",
                       x32.far_stub_address, x32.cleanup_hook);
                printf("X-32 request free %u, timer free %u; first request "
                       "0x%08x selector 0x%04x length 0x%x\n",
                       x32.request_free, x32.timer_free,
                       x32.first_address, x32.first_selector, x32.first_length);
                if (virtual_vectors) {
                    printf("Virtual-only X-32 requests: %u accepted; final request "
                           "0x%08x selector 0x%04x length 0x%x\n",
                           x32.registered_requests, x32.last_address,
                           x32.last_selector, x32.last_length);
                    if (virtual_traps) {
                        printf("Virtual-only X-32 traps: %u descriptions; "
                               "first vector %u handler 0x%08x, "
                               "last vector %u handler 0x%08x\n",
                               x32.registered_traps, x32.first_trap_vector,
                               x32.first_trap_handler, x32.last_trap_vector,
                               x32.last_trap_handler);
                        printf("Synthetic saved trap context: callback 0x%08x "
                               "ESP 0x%08x SS 0x%04x DS 0x%04x\n",
                               x32.saved_trap_callback, x32.saved_trap_esp,
                               x32.saved_trap_ss, x32.saved_trap_ds);
                        if (virtual_input) {
                            printf("Recovered keyboard init: %u LED command bytes, "
                                   "request slots %u/%u, data selector 0x%04x\n",
                                   x32.keyboard_led_bytes,
                                   x32.keyboard_code_slot, x32.keyboard_data_slot,
                                   x32.stored_data_selector);
                            if (virtual_timer) {
                                printf("Virtual-only X-32 timer slot 7: source %u; "
                                       "synthetic AX=2503h 0x%x, AX=2502h 0x%04x:%08x; "
                                       "%u inert AX=2506h registration\n",
                                       x32.pending_timer_source,
                                       x32.timer_2503_result,
                                       x32.timer_2502_result_high,
                                       x32.timer_2502_result_low,
                                       x32.timer_registrations);
                                if (virtual_tactcom) {
                                    printf("Recovered cold input initializer returned to "
                                           "TACTCOM 0x8b47c; state %u, "
                                           "cleanup callback 0x%08x\n",
                                           x32.input_initialized,
                                           x32.input_cleanup_hook);
                                    if (virtual_sound_timer) {
                                        printf("Recovered first-time timer initializer "
                                               "0xe28e8 set guard %u; "
                                               "sound module initialized %u\n",
                                               x32.timer_service_initialized,
                                               x32.sound_module_initialized);
                                        if (virtual_ail_init) {
                                            printf("Recovered cold no-debug AIL setup: "
                                                   "%u inert memory-lock requests, "
                                                   "%u default settings; "
                                                   "trace/settings range flags %u/%u\n",
                                                   x32.ail_locked_ranges,
                                                   x32.ail_settings_written,
                                                   x32.ail_trace_ranges_initialized,
                                                   x32.ail_settings_ranges_initialized);
                                            if (virtual_ail_irq) {
                                                printf("Recovered AIL IRQ table prefix: "
                                                       "%u inert memory-lock requests, "
                                                       "saved DS selector 0x%04x; "
                                                       "virtual IRQ region entered %u\n",
                                                       x32.ail_locked_ranges,
                                                       x32.ail_saved_ds_selector,
                                                       x32.ail_irq_critical_entered);
                                                if (virtual_ail_vectors) {
                                                    printf("Virtual-only DOS IRQ8 vectors: "
                                                           "%u reads, %u inert installation; "
                                                           "saved protected %04x:%08x, "
                                                           "real-mode 0x%08x\n",
                                                           x32.ail_irq_vector_queries,
                                                           x32.ail_irq_vector_registrations,
                                                           x32.ail_irq_original_pm_selector,
                                                           x32.ail_irq_original_pm_offset,
                                                           x32.ail_irq_original_rm_offset);
                                                    if (virtual_ail_callback) {
                                                        printf("Recovered AIL timer callback: "
                                                               "slot 15 value 0x%08x, "
                                                               "PIT reload 0x%08x, %u inert "
                                                               "port writes; virtual IRQ "
                                                               "region exited %u\n",
                                                               x32.ail_timer_slot_value,
                                                               x32.ail_timer_reload,
                                                               x32.ail_pit_port_writes,
                                                               x32.ail_irq_critical_exited);
                                                        if (virtual_ail_module) {
                                                            printf("Recovered AIL sound module: "
                                                                   "%u inert code/data lock "
                                                                   "requests; cleanup 0x%08x "
                                                                   "registered (%u entry)\n",
                                                                   x32.ail_module_locked_ranges,
                                                                   x32.ail_module_cleanup_handler,
                                                                   x32.ail_module_cleanup_count);
                                                            if (virtual_ail_slot) {
                                                                printf("Recovered AIL timer slot: "
                                                                       "offset %u, callback 0x%08x, "
                                                                       "state %u\n",
                                                                       x32.ail_module_timer_slot,
                                                                       x32.ail_module_timer_handler,
                                                                       x32.ail_module_timer_slot_state);
                                                                if (virtual_ail_rate) {
                                                                    printf("Recovered AIL timer rate: "
                                                                           "period %u, PIT reload 0x%08x, "
                                                                           "%u inert cumulative port writes; "
                                                                           "timer handler 0x%08x\n",
                                                                           x32.ail_module_timer_period,
                                                                           x32.ail_module_timer_reload,
                                                                           x32.ail_module_timer_port_writes,
                                                                           x32.ail_module_timer_callback_ptr);
                                                                    if (virtual_ail_finish)
                                                                        printf("Recovered cold TACTCOM tail: "
                                                                               "timer slot 0 running (state 2); "
                                                                               "mode-zero probe and table/word "
                                                                               "selection returned at 0x%08x "
                                                                               "(no DOS IRQ, PIT or audio "
                                                                               "driver installed)\n",
                                                                               x32.stop_address);
                                                                    else if (virtual_ail_start)
                                                                        printf("Recovered AIL timer start: "
                                                                               "slot 0 running (state 2); "
                                                                               "returned to TACTCOM 0x%08x "
                                                                               "(no DOS IRQ, PIT or audio "
                                                                               "driver installed)\n",
                                                                               x32.stop_address);
                                                                    else
                                                                        printf("Stopped before AIL timer start "
                                                                               "0x%08x (no DOS IRQ, PIT or "
                                                                               "audio driver installed)\n",
                                                                               x32.stop_address);
                                                                } else {
                                                                    printf("Stopped before AIL timer interval "
                                                                           "programming 0x%08x (no DOS IRQ, "
                                                                           "PIT or audio driver installed)\n",
                                                                           x32.stop_address);
                                                                }
                                                            } else {
                                                                printf("Stopped before AIL timer-slot "
                                                                       "allocation 0x%08x (no DOS "
                                                                       "IRQ, PIT or audio driver "
                                                                       "installed)\n", x32.stop_address);
                                                            }
                                                        } else {
                                                            printf("Stopped at sound module lock "
                                                                   "0x%08x (no DOS IRQ, PIT "
                                                                   "or audio driver installed)\n",
                                                                   x32.stop_address);
                                                        }
                                                    } else {
                                                        printf("Stopped before AIL timer setup "
                                                               "0x%08x (no DOS IRQ or PIT "
                                                               "installed)\n", x32.stop_address);
                                                    }
                                                } else {
                                                    printf("Stopped at DOS/X-32 IRQ8 vector query "
                                                           "0x%08x (no DOS IRQ or audio driver "
                                                           "installed)\n", x32.stop_address);
                                                }
                                            } else {
                                                printf("Stopped at interrupt-sensitive AIL "
                                                       "runtime initialization 0x%08x "
                                                       "(no audio driver installed)\n",
                                                       x32.stop_address);
                                            }
                                        } else {
                                            printf("Stopped at unimplemented sound service "
                                                   "0x%08x (no sound timer installed)\n",
                                                   x32.stop_address);
                                        }
                                    } else {
                                        printf("TACTCOM post-input C reached first-time "
                                               "timer/sound service 0x%08x "
                                               "(no DOS timer installed)\n",
                                               x32.stop_address);
                                    }
                                } else {
                                    printf("Recovered cold input initializer returned at 0x%08x; "
                                           "state %u, cleanup callback 0x%08x "
                                           "(no DOS timer installed)\n",
                                           x32.stop_address, x32.input_initialized,
                                           x32.input_cleanup_hook);
                                }
                            } else {
                                printf("Timer slot 7 staged source %u; stopped at "
                                       "DOS/X-32 timer service 0x%08x "
                                       "(INT 21h AX=2503h; no timer installed)\n",
                                       x32.pending_timer_source, x32.stop_address);
                            }
                        } else {
                            printf("Recovered X-32 initializer returned at 0x%08x "
                                   "(no DOS interrupts or host traps installed)\n",
                                   x32.stop_address);
                        }
                    } else {
                        printf("Stopped before DOS/X-32 trap registration 0x%08x "
                               "(INT 21h AX=2533h; no vectors installed)\n",
                               x32.stop_address);
                    }
                } else {
                    printf("Stopped at unimplemented DOS/X-32 call 0x%08x "
                           "(INT 21h AX=252Bh; no vector installed)\n",
                           x32.stop_address);
                }
            } else {
                ef_decomp_arena_probe probe;
                uint32_t stopped = 0;
                int startup_probe = strcmp(probe_type, "--probe-startup") == 0;
                int main_probe = strcmp(probe_type, "--probe-main") == 0;
                int main_exit_probe = strcmp(probe_type, "--probe-main-exit") == 0;
                int main_channel_probe = strcmp(probe_type, "--probe-main-channel") == 0;
                int status = main_channel_probe
                    ? ef_decomp_probe_main_channel(info.bss_end, 1u, 0u,
                                                   data_dir ? data_dir : image_dir,
                                                   &probe, &stopped,
                                                   reason, sizeof(reason))
                    : main_exit_probe
                    ? ef_decomp_probe_main_exit_handler(info.bss_end, 1u, 0u,
                                                        data_dir ? data_dir : image_dir,
                                                        &probe, &stopped,
                                                        reason, sizeof(reason))
                    : startup_probe
                    ? ef_decomp_probe_startup(info.bss_end, 1u, 0u,
                                              data_dir ? data_dir : image_dir, &probe, &stopped,
                                              reason, sizeof(reason))
                    : main_probe
                    ? ef_decomp_probe_main(info.bss_end, 1u, 0u,
                                           data_dir ? data_dir : image_dir, &probe, &stopped,
                                           reason, sizeof(reason))
                    : ef_decomp_probe_arena(info.bss_end, &probe, reason, sizeof(reason));
                if (status != 0) {
                    fprintf(stderr, "ef2000-decomp: startup probe: %s\n", reason);
                    free(image_dir);
                    ef_decomp_memory_release();
                    return 1;
                }
                printf("Recovered 0xe29a0 + 0xe2a1c: arena 0x%08x (%u bytes), release hook 0x%08x\n",
                       probe.base, probe.size, probe.release_hook);
                if (main_channel_probe)
                    printf("Recovered channel-mode 0x10dc7f set its mode-change pointer; "
                           "stopped before runtime-hook tail 0x%08x "
                           "(channel 2 unchanged)\n", stopped);
                else if (main_exit_probe)
                    printf("Recovered game main passed TACTCOM and entered exit handler "
                           "0xea470; stopped before channel-mode service 0x%08x "
                           "(no handler installed)\n", stopped);
                else if (startup_probe)
                    printf("Virtual X-32 initialization and game main stopped at 0x%08x\n",
                           stopped);
                else if (main_probe)
                    printf("Recovered game main 0x8b274 entered TACTCOM prefix; "
                           "stopped at unimplemented call 0x%08x\n", stopped);
            }
        }
        if (startup_run) {
            /* Palette fades change the screen without presenting it:
             * keep the screen as the run left it. */
            if (dump.dir)
                dump_frame(&dump);
            if (dump.dir)
                printf("Wrote %u frame(s) to %s%s\n", dump.written, dump.dir,
                       dump.failed ? " (some frames could not be written)" : "");
            else
                puts("Pass --dump-frames DIR to save the presented frames as PPM images.");
            puts("The run ends at the first original code that is not recovered yet.");
        }
        free(image_dir);
        free(found_image);
        ef_decomp_files_override(NULL, NULL, 0);
        ef_decomp_files_saves(NULL, NULL);
        free(saves_dir);
        ef_decomp_memory_release();
        return 0;
    }
}

int main(int argc, char **argv)
{
    int result;
#if defined(_WIN32)
    /* Every path below uses '/', which Windows accepts too. */
    for (int i = 1; i < argc; i++)
        for (char *p = argv[i]; *p; p++)
            if (*p == '\\')
                *p = '/';
#endif
    result = ef_decomp_run_on_guest_stack(standalone_main, argc, argv);
    return result < 0 ? 1 : result;
}
#endif
