/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Host-only 640x480 overlay window manager, software rasterizer, optional
 * BMP skin/font/9-slice loader, and FPS HUD for ef2000-modern. */

#include "overlay.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "decomp_startup.h"

#define EF_PATH_MAX   4096

#define TITLE_HEIGHT  24.0f
#define RESIZE_SIZE   16.0f
#define LINE_HEIGHT   16.0f

#define FONT_FIRST    32
#define FONT_LAST     126
#define FONT_CELL_W   8
#define FONT_CELL_H   12
#define FONT_COLUMNS  16
#define FONT_ATLAS_W  (FONT_CELL_W * FONT_COLUMNS)
#define FONT_ATLAS_H  (FONT_CELL_H * 6)
#define FONT_ASPECT   (6.0f / 5.0f)

#define FPS_HISTORY_CAP 256

enum { PANEL_CONTROLS = 0, PANEL_DIAGNOSTICS = 1 };
enum { GRAB_NONE = 0, GRAB_MOVE = 1, GRAB_RESIZE = 2 };

typedef struct overlay_panel {
    int kind;
    float x, y, w, h;
    int scroll;
    int open;
    int minimized, maximized;
} overlay_panel;

typedef struct bitmap_surface {
    uint32_t *pixels;
    int w, h;
} bitmap_surface;

typedef struct time_ring {
    Uint64 stamps[FPS_HISTORY_CAP];
    int head, count;
} time_ring;

static const char *const controls_lines[] = {
    "Host controls",
    "F12 / Start        Toggle overlay",
    "F11 / Alt+Enter    Fullscreen",
    "Alt+G              OpenGL / original",
    "Ctrl+R             VR recenter",
    "F10 / Shift+F12    Padlock / shot",
    "Esc / B            Close overlay",
    "Tab                Next window",
    "H / D              Open help / stats",
    "Up/Down, PgUp/PgDn Scroll help",
    "",
    "Gamepad flight",
    "Left stick         Roll / pitch",
    "Right X            Rudder axis 4",
    "Right Y            Latched throttle",
    "A / B / X / Y      Gameport buttons",
    "LB + A/B/X/Y       Gear/brake/ECM/radar",
    "RB + A/B/X/Y       Target/air/AG/view",
    "Start / Back       Overlay / Esc",
    "--gamepad-raw      Original mapping",
    "",
    "EF2000 keyboard - main flight",
    "P                  Pause",
    "A                  Autopilot",
    "L                  Auto level",
    "G                  Landing gear",
    "B                  Air brake",
    "W                  Wheel brake",
    "E                  ECM",
    "R                  Radar",
    "T                  TIALD",
    "I                  ILS",
    "D                  DASS",
    "J                  JTIDS",
    "U                  HUD brightness",
    "V                  Night vision",
    "M                  Map",
    "Q                  Wingman commands",
    "1-9 / 0            Wingman menu / back",
    "Y / N              Yes / no",
    "C                  Next target",
    "Enter              Next air weapon",
    "Backspace          Next ground weapon",
    "Space              Fire weapon",
    "- / =              Throttle down / up",
    ", / .              Rudder left / right",
    "[ / ]              Engine left / right",
    "`                  Setup menu",
    "",
    "Views",
    "F1                 HUD views",
    "F2                 Wide cockpit",
    "F3                 Rear view",
    "F4                 Player external",
    "F5                 Wingman external",
    "F6                 Fly-by",
    "F7                 Target view",
    "F8                 Weapon view",
    "F9                 Browse aircraft",
    "F10                Padlock views",
    "",
    "Other useful shortcuts",
    "Shift+Esc          Eject",
    "Shift+Q            Quit to DOS",
    "Shift+W            Next waypoint",
    "Alt+W              Previous waypoint",
    "Alt+R              Video mode",
    "Alt+D              Graphics detail",
    "Insert / Delete    Chaff / flares",
    "KP / / *           AB off / on",
    "KP - / +           Throttle down / up",
    "KP 1/2/3           MFD 1/2/3",
    "KP 0               Briefing",
    "",
    "Based on original keyboard chart",
    "Control details may vary by version"
};

#define CONTROLS_LINE_COUNT ((int)(sizeof(controls_lines) / sizeof(controls_lines[0])))

/* Compact built-in 5x7 ASCII font (chars 32..126), rendered in an 8px cell
 * when no --overlay-font-bmp is supplied. Each byte is one column (LSB top). */
static const uint8_t builtin_font[95][5] = {
    {0x00,0x00,0x00,0x00,0x00}, /*   */
    {0x00,0x00,0x5f,0x00,0x00}, /* ! */
    {0x00,0x07,0x00,0x07,0x00}, /* " */
    {0x14,0x7f,0x14,0x7f,0x14}, /* # */
    {0x24,0x2a,0x7f,0x2a,0x12}, /* $ */
    {0x23,0x13,0x08,0x64,0x62}, /* % */
    {0x36,0x49,0x55,0x22,0x50}, /* & */
    {0x00,0x05,0x03,0x00,0x00}, /* ' */
    {0x00,0x1c,0x22,0x41,0x00}, /* ( */
    {0x00,0x41,0x22,0x1c,0x00}, /* ) */
    {0x14,0x08,0x3e,0x08,0x14}, /* * */
    {0x08,0x08,0x3e,0x08,0x08}, /* + */
    {0x00,0x50,0x30,0x00,0x00}, /* , */
    {0x08,0x08,0x08,0x08,0x08}, /* - */
    {0x00,0x60,0x60,0x00,0x00}, /* . */
    {0x20,0x10,0x08,0x04,0x02}, /* / */
    {0x3e,0x51,0x49,0x45,0x3e}, /* 0 */
    {0x00,0x42,0x7f,0x40,0x00}, /* 1 */
    {0x42,0x61,0x51,0x49,0x46}, /* 2 */
    {0x21,0x41,0x45,0x4b,0x31}, /* 3 */
    {0x18,0x14,0x12,0x7f,0x10}, /* 4 */
    {0x27,0x45,0x45,0x45,0x39}, /* 5 */
    {0x3c,0x4a,0x49,0x49,0x30}, /* 6 */
    {0x01,0x71,0x09,0x05,0x03}, /* 7 */
    {0x36,0x49,0x49,0x49,0x36}, /* 8 */
    {0x06,0x49,0x49,0x29,0x1e}, /* 9 */
    {0x00,0x36,0x36,0x00,0x00}, /* : */
    {0x00,0x56,0x36,0x00,0x00}, /* ; */
    {0x08,0x14,0x22,0x41,0x00}, /* < */
    {0x14,0x14,0x14,0x14,0x14}, /* = */
    {0x00,0x41,0x22,0x14,0x08}, /* > */
    {0x02,0x01,0x51,0x09,0x06}, /* ? */
    {0x32,0x49,0x79,0x41,0x3e}, /* @ */
    {0x7e,0x11,0x11,0x11,0x7e}, /* A */
    {0x7f,0x49,0x49,0x49,0x36}, /* B */
    {0x3e,0x41,0x41,0x41,0x22}, /* C */
    {0x7f,0x41,0x41,0x22,0x1c}, /* D */
    {0x7f,0x49,0x49,0x49,0x41}, /* E */
    {0x7f,0x09,0x09,0x09,0x01}, /* F */
    {0x3e,0x41,0x49,0x49,0x7a}, /* G */
    {0x7f,0x08,0x08,0x08,0x7f}, /* H */
    {0x00,0x41,0x7f,0x41,0x00}, /* I */
    {0x20,0x40,0x41,0x3f,0x01}, /* J */
    {0x7f,0x08,0x14,0x22,0x41}, /* K */
    {0x7f,0x40,0x40,0x40,0x40}, /* L */
    {0x7f,0x02,0x0c,0x02,0x7f}, /* M */
    {0x7f,0x04,0x08,0x10,0x7f}, /* N */
    {0x3e,0x41,0x41,0x41,0x3e}, /* O */
    {0x7f,0x09,0x09,0x09,0x06}, /* P */
    {0x3e,0x41,0x51,0x21,0x5e}, /* Q */
    {0x7f,0x09,0x19,0x29,0x46}, /* R */
    {0x46,0x49,0x49,0x49,0x31}, /* S */
    {0x01,0x01,0x7f,0x01,0x01}, /* T */
    {0x3f,0x40,0x40,0x40,0x3f}, /* U */
    {0x1f,0x20,0x40,0x20,0x1f}, /* V */
    {0x3f,0x40,0x38,0x40,0x3f}, /* W */
    {0x63,0x14,0x08,0x14,0x63}, /* X */
    {0x07,0x08,0x70,0x08,0x07}, /* Y */
    {0x61,0x51,0x49,0x45,0x43}, /* Z */
    {0x00,0x7f,0x41,0x41,0x00}, /* [ */
    {0x02,0x04,0x08,0x10,0x20}, /* \ */
    {0x00,0x41,0x41,0x7f,0x00}, /* ] */
    {0x04,0x02,0x01,0x02,0x04}, /* ^ */
    {0x40,0x40,0x40,0x40,0x40}, /* _ */
    {0x00,0x01,0x02,0x04,0x00}, /* ` */
    {0x20,0x54,0x54,0x54,0x78}, /* a */
    {0x7f,0x48,0x44,0x44,0x38}, /* b */
    {0x38,0x44,0x44,0x44,0x20}, /* c */
    {0x38,0x44,0x44,0x48,0x7f}, /* d */
    {0x38,0x54,0x54,0x54,0x18}, /* e */
    {0x08,0x7e,0x09,0x01,0x02}, /* f */
    {0x0c,0x52,0x52,0x52,0x3e}, /* g */
    {0x7f,0x08,0x04,0x04,0x78}, /* h */
    {0x00,0x44,0x7d,0x40,0x00}, /* i */
    {0x20,0x40,0x44,0x3d,0x00}, /* j */
    {0x7f,0x10,0x28,0x44,0x00}, /* k */
    {0x00,0x41,0x7f,0x40,0x00}, /* l */
    {0x7c,0x04,0x18,0x04,0x78}, /* m */
    {0x7c,0x08,0x04,0x04,0x78}, /* n */
    {0x38,0x44,0x44,0x44,0x38}, /* o */
    {0x7c,0x14,0x14,0x14,0x08}, /* p */
    {0x08,0x14,0x14,0x18,0x7c}, /* q */
    {0x7c,0x08,0x04,0x04,0x08}, /* r */
    {0x48,0x54,0x54,0x54,0x20}, /* s */
    {0x04,0x3f,0x44,0x40,0x20}, /* t */
    {0x3c,0x40,0x40,0x20,0x7c}, /* u */
    {0x1c,0x20,0x40,0x20,0x1c}, /* v */
    {0x3c,0x40,0x30,0x40,0x3c}, /* w */
    {0x44,0x28,0x10,0x28,0x44}, /* x */
    {0x0c,0x50,0x50,0x50,0x3c}, /* y */
    {0x44,0x64,0x54,0x4c,0x44}, /* z */
    {0x00,0x08,0x36,0x41,0x00}, /* { */
    {0x00,0x00,0x7f,0x00,0x00}, /* | */
    {0x00,0x41,0x36,0x08,0x00}, /* } */
    {0x08,0x04,0x08,0x10,0x08}, /* ~ */
};

static struct {
    SDL_Window *window;
    int show_fps;
    int visible;
    int dirty;
    int had_active;
    int fullscreen_enter;
    int frame_border;
    int focused;
    int order[2]; /* back-to-front */
    int grab;
    float start_x, start_y;
    overlay_panel panels[2];
    overlay_panel initial;
    overlay_panel maximize_restore[2];
    float minimize_restore_h[2];

    bitmap_surface frame_bmp;
    bitmap_surface font_bmp;
    bitmap_surface symbols_bmp;
    bitmap_surface title_bmp;
    bitmap_surface panel_bmp;
    int font_widths[FONT_LAST - FONT_FIRST + 1];

    time_ring presents;
    time_ring changes;
    int last_present_fps;
    int last_changed_fps;
    Uint64 last_fps_draw_ns;
    uint8_t held_normal[128];
    uint8_t held_ext[128];

    uint32_t pixels[EF_OVERLAY_WIDTH * EF_OVERLAY_HEIGHT];
} ov;

static inline uint32_t pack_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | ((uint32_t)a << 24);
}

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static int clampi(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static void free_bitmap(bitmap_surface *bm)
{
    free(bm->pixels);
    bm->pixels = NULL;
    bm->w = bm->h = 0;
}

static int load_bmp_rgba(const char *path, bitmap_surface *out, int colorkey_black)
{
    SDL_Surface *raw = SDL_LoadBMP(path);
    SDL_Surface *conv;
    int i, n;

    if (!raw) {
        fprintf(stderr, "ef2000-modern: overlay: cannot load %s (%s)\n", path, SDL_GetError());
        return 0;
    }
    conv = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(raw);
    if (!conv) {
        fprintf(stderr, "ef2000-modern: overlay: cannot convert %s (%s)\n", path, SDL_GetError());
        return 0;
    }
    n = conv->w * conv->h;
    out->pixels = (uint32_t *)malloc((size_t)n * sizeof(uint32_t));
    if (!out->pixels) {
        SDL_DestroySurface(conv);
        return 0;
    }
    out->w = conv->w;
    out->h = conv->h;
    for (int y = 0; y < conv->h; ++y) {
        const uint8_t *row = (const uint8_t *)conv->pixels + y * conv->pitch;
        memcpy(out->pixels + y * conv->w, row, (size_t)conv->w * sizeof(uint32_t));
    }
    SDL_DestroySurface(conv);
    if (colorkey_black) {
        for (i = 0; i < n; ++i) {
            if ((out->pixels[i] & 0x00ffffffu) == 0)
                out->pixels[i] = 0;
        }
    }
    return 1;
}

static int load_font_widths(const char *font_path)
{
    char widths_path[EF_PATH_MAX];
    const char *dot = strrchr(font_path, '.');
    const char *slash = strrchr(font_path, '/');
    size_t base_len = (dot && (!slash || dot > slash)) ? (size_t)(dot - font_path)
                                                       : strlen(font_path);
    FILE *f;
    int i, count = FONT_LAST - FONT_FIRST + 1;

    if (base_len + sizeof(".widths.txt") >= sizeof(widths_path))
        return 0;
    memcpy(widths_path, font_path, base_len);
    strcpy(widths_path + base_len, ".widths.txt");
    f = fopen(widths_path, "r");
    if (!f) {
        fprintf(stderr, "ef2000-modern: overlay: cannot open font widths %s\n", widths_path);
        return 0;
    }
    for (i = 0; i < count; ++i) {
        int w = 0;
        if (fscanf(f, "%d", &w) != 1 || w < -1 || w > FONT_CELL_W) {
            fprintf(stderr, "ef2000-modern: overlay: invalid font width in %s\n", widths_path);
            fclose(f);
            return 0;
        }
        ov.font_widths[i] = w;
    }
    fclose(f);
    return 1;
}

static void load_skin_file(const char *dir, const char *name, bitmap_surface *out)
{
    char path[EF_PATH_MAX];
    if (snprintf(path, sizeof(path), "%s/%s", dir, name) >= (int)sizeof(path))
        return;
    FILE *probe = fopen(path, "rb");
    if (!probe)
        return;
    fclose(probe);
    if (load_bmp_rgba(path, out, 0))
        fprintf(stderr, "ef2000-modern: overlay: loaded %s (%dx%d)\n", path, out->w, out->h);
}

void ef_overlay_init(SDL_Window *window, const ef_overlay_options *options)
{
    char auto_font[EF_PATH_MAX], auto_symbols[EF_PATH_MAX];
    const char *font_path = options ? options->font_bmp : NULL;
    const char *symbols_path = options ? options->symbols_bmp : NULL;

    ef_overlay_close();
    memset(&ov, 0, sizeof(ov));
    ov.window = window;
    ov.show_fps = options ? options->show_fps : 0;
    ov.frame_border = (options && options->frame_border >= 1 && options->frame_border <= 32)
        ? options->frame_border : 12;
    ov.order[0] = 0;
    ov.order[1] = 1;
    ov.focused = 1;
    ov.panels[0] = (overlay_panel){ PANEL_CONTROLS, 28, 45, 385, 360, 0, 1, 0, 0 };
    ov.panels[1] = (overlay_panel){ PANEL_DIAGNOSTICS, 420, 70, 200, 190, 0, 1, 0, 0 };
    ov.dirty = 1;

    if (options && options->fullscreen && window)
        SDL_SetWindowFullscreen(window, true);

    if (options && options->skin_dir && options->skin_dir[0]) {
        load_skin_file(options->skin_dir, "skin-title.bmp", &ov.title_bmp);
        load_skin_file(options->skin_dir, "skin-panel.bmp", &ov.panel_bmp);
        if (!font_path &&
            snprintf(auto_font, sizeof(auto_font), "%s/menu-font.bmp", options->skin_dir) < (int)sizeof(auto_font)) {
            FILE *probe = fopen(auto_font, "rb");
            if (probe) {
                fclose(probe);
                font_path = auto_font;
            }
        }
        if (!symbols_path &&
            snprintf(auto_symbols, sizeof(auto_symbols), "%s/menu-symbols.bmp", options->skin_dir) < (int)sizeof(auto_symbols)) {
            FILE *probe = fopen(auto_symbols, "rb");
            if (probe) {
                fclose(probe);
                symbols_path = auto_symbols;
            }
        }
    }

    if (options && options->frame_bmp && options->frame_bmp[0]) {
        if (load_bmp_rgba(options->frame_bmp, &ov.frame_bmp, 0)) {
            if (ov.frame_bmp.w <= ov.frame_border * 2 || ov.frame_bmp.h <= ov.frame_border * 2) {
                fprintf(stderr, "ef2000-modern: overlay: frame BMP too small for border %d\n",
                        ov.frame_border);
                free_bitmap(&ov.frame_bmp);
            } else {
                fprintf(stderr, "ef2000-modern: overlay: loaded 9-slice frame %s (%dx%d)\n",
                        options->frame_bmp, ov.frame_bmp.w, ov.frame_bmp.h);
            }
        }
    }

    if (font_path && font_path[0]) {
        if (load_font_widths(font_path) && load_bmp_rgba(font_path, &ov.font_bmp, 1)) {
            if (ov.font_bmp.w != FONT_ATLAS_W || ov.font_bmp.h != FONT_ATLAS_H) {
                fprintf(stderr, "ef2000-modern: overlay: font BMP must be %dx%d\n",
                        FONT_ATLAS_W, FONT_ATLAS_H);
                free_bitmap(&ov.font_bmp);
            } else {
                fprintf(stderr, "ef2000-modern: overlay: loaded menu font %s\n", font_path);
            }
        }
    }

    if (symbols_path && symbols_path[0]) {
        if (load_bmp_rgba(symbols_path, &ov.symbols_bmp, 1)) {
            if (ov.symbols_bmp.w < 96 || ov.symbols_bmp.h < 32) {
                fprintf(stderr, "ef2000-modern: overlay: symbols BMP too small\n");
                free_bitmap(&ov.symbols_bmp);
            } else {
                fprintf(stderr, "ef2000-modern: overlay: loaded menu symbols %s\n", symbols_path);
            }
        }
    }
}

void ef_overlay_close(void)
{
    free_bitmap(&ov.frame_bmp);
    free_bitmap(&ov.font_bmp);
    free_bitmap(&ov.symbols_bmp);
    free_bitmap(&ov.title_bmp);
    free_bitmap(&ov.panel_bmp);
}

int ef_overlay_visible(void)
{
    return ov.visible;
}

static void ring_push(time_ring *r, Uint64 stamp)
{
    int idx = (r->head + r->count) % FPS_HISTORY_CAP;
    if (r->count == FPS_HISTORY_CAP) {
        r->head = (r->head + 1) % FPS_HISTORY_CAP;
    } else {
        ++r->count;
    }
    r->stamps[idx] = stamp;
}

static void ring_prune(time_ring *r, Uint64 oldest)
{
    while (r->count > 0 && r->stamps[r->head] < oldest) {
        r->head = (r->head + 1) % FPS_HISTORY_CAP;
        --r->count;
    }
}

static int panel_contains(const overlay_panel *p, float x, float y)
{
    return x >= p->x && x < p->x + p->w && y >= p->y && y < p->y + p->h;
}

static void panel_focus(int index)
{
    ov.focused = index;
    if (ov.order[1] != index) {
        int tmp = ov.order[0];
        ov.order[0] = ov.order[1];
        ov.order[1] = tmp;
    }
    ov.dirty = 1;
}

static void panel_minimize(int index)
{
    overlay_panel *p = &ov.panels[index];
    if (p->maximized)
        *p = ov.maximize_restore[index];
    if (p->minimized) {
        p->h = ov.minimize_restore_h[index];
        p->minimized = 0;
    } else {
        ov.minimize_restore_h[index] = p->h;
        p->h = TITLE_HEIGHT;
        p->minimized = 1;
    }
    ov.dirty = 1;
}

static void panel_maximize(int index)
{
    overlay_panel *p = &ov.panels[index];
    if (p->maximized) {
        *p = ov.maximize_restore[index];
        ov.dirty = 1;
        return;
    }
    ov.maximize_restore[index] = *p;
    p->x = 0;
    p->y = 0;
    p->w = EF_OVERLAY_WIDTH;
    p->h = EF_OVERLAY_HEIGHT - TITLE_HEIGHT;
    p->minimized = 0;
    p->maximized = 1;
    ov.dirty = 1;
}

static int overlay_max_scroll(void)
{
    const overlay_panel *p = &ov.panels[0];
    int rows;
    if (ov.focused != 0)
        return 0;
    rows = (int)((p->h - TITLE_HEIGHT - 35.0f) / LINE_HEIGHT);
    if (rows < 1)
        rows = 1;
    return CONTROLS_LINE_COUNT > rows ? CONTROLS_LINE_COUNT - rows : 0;
}

static void overlay_wheel(int lines)
{
    overlay_panel *p = &ov.panels[ov.focused];
    int max_s = overlay_max_scroll();
    if (!p->open || p->minimized)
        return;
    p->scroll = clampi(p->scroll - lines, 0, max_s);
    ov.dirty = 1;
}

static void overlay_focus_next(void)
{
    int i;
    for (i = 0; i < 2; ++i) {
        int next = (ov.focused + i + 1) % 2;
        if (ov.panels[next].open) {
            panel_focus(next);
            return;
        }
    }
}

static void overlay_open_panel(int kind)
{
    int index = kind == PANEL_CONTROLS ? 0 : 1;
    ov.panels[index].open = 1;
    if (ov.panels[index].minimized)
        panel_minimize(index);
    panel_focus(index);
    ov.dirty = 1;
}

/* SDL scancode to PC set-1 make code (mirrors runtime/decomp_sdl.c). */
static int overlay_pc_scancode(SDL_Scancode scan, int *extended)
{
    static const uint8_t letters[26] = {
        0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
        0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c
    };
    static const uint8_t signs[18] = {
        0x1c, 0x01, 0x0e, 0x0f, 0x39, 0x0c, 0x0d, 0x1a, 0x1b, 0x2b, 0x2b, 0x27,
        0x28, 0x29, 0x33, 0x34, 0x35, 0x3a
    };
    static const uint8_t nav[10] = {
        0x52, 0x47, 0x49, 0x53, 0x4f, 0x51, 0x4d, 0x4b, 0x50, 0x48
    };
    static const uint8_t keypad[11] = {
        0x4f, 0x50, 0x51, 0x4b, 0x4c, 0x4d, 0x47, 0x48, 0x49, 0x52, 0x53
    };
    *extended = 0;
    if (scan >= SDL_SCANCODE_A && scan <= SDL_SCANCODE_Z)
        return letters[scan - SDL_SCANCODE_A];
    if (scan >= SDL_SCANCODE_1 && scan <= SDL_SCANCODE_0)
        return 0x02 + (scan - SDL_SCANCODE_1);
    if (scan >= SDL_SCANCODE_RETURN && scan <= SDL_SCANCODE_CAPSLOCK)
        return signs[scan - SDL_SCANCODE_RETURN];
    if (scan >= SDL_SCANCODE_F1 && scan <= SDL_SCANCODE_F10)
        return 0x3b + (scan - SDL_SCANCODE_F1);
    if (scan >= SDL_SCANCODE_INSERT && scan <= SDL_SCANCODE_UP) {
        *extended = 1;
        return nav[scan - SDL_SCANCODE_INSERT];
    }
    if (scan >= SDL_SCANCODE_KP_1 && scan <= SDL_SCANCODE_KP_PERIOD)
        return keypad[scan - SDL_SCANCODE_KP_1];
    switch (scan) {
    case SDL_SCANCODE_F11: return 0x57;
    case SDL_SCANCODE_F12: return 0x58;
    case SDL_SCANCODE_SCROLLLOCK: return 0x46;
    case SDL_SCANCODE_NUMLOCKCLEAR: return 0x45;
    case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
    case SDL_SCANCODE_KP_MINUS: return 0x4a;
    case SDL_SCANCODE_KP_PLUS: return 0x4e;
    case SDL_SCANCODE_NONUSBACKSLASH: return 0x56;
    case SDL_SCANCODE_LCTRL: return 0x1d;
    case SDL_SCANCODE_LSHIFT: return 0x2a;
    case SDL_SCANCODE_LALT: return 0x38;
    case SDL_SCANCODE_RSHIFT: return 0x36;
    case SDL_SCANCODE_KP_DIVIDE: *extended = 1; return 0x35;
    case SDL_SCANCODE_KP_ENTER: *extended = 1; return 0x1c;
    case SDL_SCANCODE_RCTRL: *extended = 1; return 0x1d;
    case SDL_SCANCODE_RALT: *extended = 1; return 0x38;
    default: return -1;
    }
}

static void release_held_guest_keys(void)
{
    for (int code = 0; code < 128; ++code) {
        if (ov.held_normal[code]) {
            ef_decomp_key_scan((uint8_t)(code | 0x80u));
            ov.held_normal[code] = 0;
        }
        if (ov.held_ext[code]) {
            ef_decomp_key_scan(0xe0u);
            ef_decomp_key_scan((uint8_t)(code | 0x80u));
            ov.held_ext[code] = 0;
        }
    }
}

static void toggle_overlay(void)
{
    ov.visible = !ov.visible;
    if (ov.visible && !ov.panels[0].open && !ov.panels[1].open) {
        ov.panels[0].open = 1;
        ov.panels[1].open = 1;
    }
    ov.grab = GRAB_NONE;
    ov.dirty = 1;
    if (ov.visible) {
        /* Release held guest keys, mouse buttons, and grab so nothing stays latched (MENU-4). */
        release_held_guest_keys();
        ef_decomp_set_mouse(0, 0, 0);
        if (ov.window) {
            SDL_SetWindowMouseGrab(ov.window, false);
            SDL_SetWindowRelativeMouseMode(ov.window, false);
        }
        SDL_ShowCursor();
    } else {
        SDL_HideCursor();
    }
}

void ef_overlay_toggle(void)
{
    toggle_overlay();
}

static void toggle_fullscreen(SDL_Window *window)
{
    if (!window)
        return;
    SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
}

static void window_to_canvas(SDL_Window *window, float wx, float wy, float *cx, float *cy)
{
    int w = 0, h = 0;
    SDL_GetWindowSize(window, &w, &h);
    if (w <= 0 || h <= 0) {
        *cx = wx;
        *cy = wy;
        return;
    }
    *cx = wx * (float)EF_OVERLAY_WIDTH / (float)w;
    *cy = wy * (float)EF_OVERLAY_HEIGHT / (float)h;
}

static int handle_overlay_button(float x, float y, int down, int left)
{
    int z;
    if (!left)
        return 1;
    if (!down) {
        ov.grab = GRAB_NONE;
        return 1;
    }
    ov.grab = GRAB_NONE;
    for (z = 1; z >= 0; --z) {
        int index = ov.order[z];
        overlay_panel *p = &ov.panels[index];
        if (!p->open || !panel_contains(p, x, y))
            continue;
        panel_focus(index);
        if (y >= p->y + 4.0f && y < p->y + TITLE_HEIGHT - 2.0f) {
            if (x >= p->x + p->w - 18.0f) {
                p->open = 0;
                ov.grab = GRAB_NONE;
                if (ov.panels[1 - index].open)
                    panel_focus(1 - index);
                ov.dirty = 1;
                return 1;
            }
            if (x >= p->x + p->w - 33.0f) {
                panel_maximize(index);
                return 1;
            }
            if (x >= p->x + p->w - 48.0f) {
                panel_minimize(index);
                return 1;
            }
        }
        ov.start_x = x;
        ov.start_y = y;
        ov.initial = *p;
        if (!p->maximized && !p->minimized &&
            x >= p->x + p->w - RESIZE_SIZE && y >= p->y + p->h - RESIZE_SIZE)
            ov.grab = GRAB_RESIZE;
        else if (!p->maximized && y < p->y + TITLE_HEIGHT)
            ov.grab = GRAB_MOVE;
        return 1;
    }
    return 1;
}

static void handle_overlay_motion(float x, float y)
{
    overlay_panel *p;
    float dx, dy, min_w;
    if (ov.grab == GRAB_NONE)
        return;
    p = &ov.panels[ov.focused];
    if (!p->open)
        return;
    dx = x - ov.start_x;
    dy = y - ov.start_y;
    if (ov.grab == GRAB_MOVE) {
        p->x = clampf(ov.initial.x + dx, -ov.initial.w + 90.0f, EF_OVERLAY_WIDTH - 90.0f);
        p->y = clampf(ov.initial.y + dy, 0.0f, EF_OVERLAY_HEIGHT - TITLE_HEIGHT);
    } else {
        min_w = p->kind == PANEL_CONTROLS ? 220.0f : 165.0f;
        p->w = clampf(ov.initial.w + dx, min_w,
                      fmaxf(min_w, (float)EF_OVERLAY_WIDTH - p->x));
        p->h = clampf(ov.initial.h + dy, 120.0f,
                      fmaxf(120.0f, (float)EF_OVERLAY_HEIGHT - p->y));
    }
    ov.dirty = 1;
}

int ef_overlay_filter_event(SDL_Window *window, const SDL_Event *event)
{
    if (event->type == SDL_EVENT_KEY_DOWN || event->type == SDL_EVENT_KEY_UP) {
        int down = event->type == SDL_EVENT_KEY_DOWN;
        int repeat = event->key.repeat != 0;
        SDL_Scancode scan = event->key.scancode;
        int shift = (event->key.mod & SDL_KMOD_SHIFT) != 0;
        int ctrl = (event->key.mod & SDL_KMOD_CTRL) != 0;
        int alt = (event->key.mod & SDL_KMOD_ALT) != 0;

        /* F10 (padlock) and Shift+F12 (screenshot) belong to EF2000. */
        if (scan == SDL_SCANCODE_F10 || (scan == SDL_SCANCODE_F12 && shift && !ctrl && !alt))
            return 1;

        if (scan == SDL_SCANCODE_F12 && !ctrl && !alt) {
            if (down && !repeat)
                toggle_overlay();
            return 0;
        }
        if (scan == SDL_SCANCODE_F11 && !ctrl && !alt) {
            if (down && !repeat)
                toggle_fullscreen(window);
            return 0;
        }
        if (scan == SDL_SCANCODE_RETURN && (alt || ov.fullscreen_enter)) {
            ov.fullscreen_enter = down;
            if (down && !repeat)
                toggle_fullscreen(window);
            return 0;
        }
        if (ov.visible) {
            if (down && !repeat) {
                if (scan == SDL_SCANCODE_ESCAPE)
                    toggle_overlay();
                else if (scan == SDL_SCANCODE_TAB)
                    overlay_focus_next();
                else if (scan == SDL_SCANCODE_H)
                    overlay_open_panel(PANEL_CONTROLS);
                else if (scan == SDL_SCANCODE_D)
                    overlay_open_panel(PANEL_DIAGNOSTICS);
                else if (scan == SDL_SCANCODE_DOWN || scan == SDL_SCANCODE_PAGEDOWN)
                    overlay_wheel(scan == SDL_SCANCODE_DOWN ? -1 : -8);
                else if (scan == SDL_SCANCODE_UP || scan == SDL_SCANCODE_PAGEUP)
                    overlay_wheel(scan == SDL_SCANCODE_UP ? 1 : 8);
            }
            return 0;
        }
        /* Track keys forwarded to the guest so opening the overlay can release them. */
        if (!repeat) {
            int extended = 0;
            int code = overlay_pc_scancode(scan, &extended);
            if (code >= 0 && code < 128) {
                if (extended)
                    ov.held_ext[code] = (uint8_t)(down ? 1 : 0);
                else
                    ov.held_normal[code] = (uint8_t)(down ? 1 : 0);
            }
        }
        return 1;
    }

    if (!ov.visible)
        return 1;

    if (event->type == SDL_EVENT_MOUSE_WHEEL) {
        float amount = event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED
            ? -event->wheel.y : event->wheel.y;
        int ticks = amount > 0 ? (int)fmaxf(1.0f, roundf(amount))
                  : amount < 0 ? (int)fminf(-1.0f, roundf(amount)) : 0;
        overlay_wheel(ticks * 3);
        return 0;
    }
    if (event->type == SDL_EVENT_MOUSE_MOTION) {
        float cx, cy;
        window_to_canvas(window, event->motion.x, event->motion.y, &cx, &cy);
        handle_overlay_motion(cx, cy);
        return 0;
    }
    if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || event->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        float cx, cy;
        window_to_canvas(window, event->button.x, event->button.y, &cx, &cy);
        handle_overlay_button(cx, cy, event->type == SDL_EVENT_MOUSE_BUTTON_DOWN,
                              event->button.button == SDL_BUTTON_LEFT);
        return 0;
    }
    return 1;
}

/* --- Software rasterizer (640x480 RGBA32) --- */

static void fill_rect(float xf, float yf, float wf, float hf, uint8_t r, uint8_t g, uint8_t b)
{
    int x0 = (int)xf, y0 = (int)yf;
    int x1 = (int)(xf + wf), y1 = (int)(yf + hf);
    uint32_t c = pack_rgba(r, g, b, 255);
    int x, y;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > EF_OVERLAY_WIDTH) x1 = EF_OVERLAY_WIDTH;
    if (y1 > EF_OVERLAY_HEIGHT) y1 = EF_OVERLAY_HEIGHT;
    for (y = y0; y < y1; ++y) {
        uint32_t *row = ov.pixels + y * EF_OVERLAY_WIDTH;
        for (x = x0; x < x1; ++x)
            row[x] = c;
    }
}

static void blit_scaled_tinted(const bitmap_surface *src,
                               float sx, float sy, float sw, float sh,
                               float dx, float dy, float dw, float dh,
                               uint8_t mr, uint8_t mg, uint8_t mb, int use_alpha)
{
    int x0 = (int)dx, y0 = (int)dy;
    int x1 = (int)(dx + dw + 0.5f), y1 = (int)(dy + dh + 0.5f);
    int x, y;

    if (!src->pixels || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
        return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > EF_OVERLAY_WIDTH) x1 = EF_OVERLAY_WIDTH;
    if (y1 > EF_OVERLAY_HEIGHT) y1 = EF_OVERLAY_HEIGHT;

    for (y = y0; y < y1; ++y) {
        int iy = (int)(sy + ((float)y + 0.5f - dy) * sh / dh);
        if (iy < 0) iy = 0;
        if (iy >= src->h) iy = src->h - 1;
        for (x = x0; x < x1; ++x) {
            int ix = (int)(sx + ((float)x + 0.5f - dx) * sw / dw);
            uint32_t p;
            uint8_t a, r, g, b;
            if (ix < 0) ix = 0;
            if (ix >= src->w) ix = src->w - 1;
            p = src->pixels[iy * src->w + ix];
            a = (uint8_t)(p >> 24);
            if (use_alpha && a < 128)
                continue;
            r = (uint8_t)((p & 0xffu) * mr / 255u);
            g = (uint8_t)(((p >> 8) & 0xffu) * mg / 255u);
            b = (uint8_t)(((p >> 16) & 0xffu) * mb / 255u);
            ov.pixels[y * EF_OVERLAY_WIDTH + x] = pack_rgba(r, g, b, 255);
        }
    }
}

static void draw_builtin_char(int x, int y, unsigned char ch, uint8_t r, uint8_t g, uint8_t b)
{
    uint32_t c = pack_rgba(r, g, b, 255);
    int col, row;

    if (ch < FONT_FIRST || ch > FONT_LAST)
        return;
    for (col = 0; col < 5; ++col) {
        uint8_t bits = builtin_font[ch - FONT_FIRST][col];
        int px = x + col;
        if (px < 0 || px >= EF_OVERLAY_WIDTH)
            continue;
        for (row = 0; row < 7; ++row) {
            int py = y + row;
            if ((bits & (1u << row)) && py >= 0 && py < EF_OVERLAY_HEIGHT)
                ov.pixels[py * EF_OVERLAY_WIDTH + px] = c;
        }
    }
}

static int menu_glyph_advance(unsigned char code)
{
    int w;
    if (code == ' ')
        return 5;
    if (code < FONT_FIRST || code > FONT_LAST)
        return 8;
    w = ov.font_widths[code - FONT_FIRST];
    return (w > 0 && w <= FONT_CELL_W) ? w + 2 : 8;
}

static int measure_text(const char *text)
{
    int w = 0;
    const unsigned char *p = (const unsigned char *)text;
    if (!ov.font_bmp.pixels)
        return (int)strlen(text) * 8;
    while (*p)
        w += menu_glyph_advance(*p++);
    return w;
}

static void draw_text_pass(float x, float y, const char *text, int max_pixels,
                           uint8_t r, uint8_t g, uint8_t b)
{
    float offset = 0;
    const unsigned char *p = (const unsigned char *)text;

    while (*p) {
        unsigned char code = *p++;
        int adv = ov.font_bmp.pixels ? menu_glyph_advance(code) : 8;
        if ((int)(offset + (float)adv) > max_pixels)
            break;
        if (ov.font_bmp.pixels) {
            if (code != ' ' && code >= FONT_FIRST && code <= FONT_LAST) {
                int idx = (int)code - FONT_FIRST;
                int gw = ov.font_widths[idx];
                if (gw > 0 && gw <= FONT_CELL_W) {
                    float sx = (float)((idx % FONT_COLUMNS) * FONT_CELL_W);
                    float sy = (float)((idx / FONT_COLUMNS) * FONT_CELL_H);
                    blit_scaled_tinted(&ov.font_bmp, sx, sy, (float)gw, (float)FONT_CELL_H,
                                       x + offset, y, (float)gw, (float)FONT_CELL_H * FONT_ASPECT,
                                       r, g, b, 1);
                } else {
                    draw_builtin_char((int)(x + offset), (int)y, code, r, g, b);
                }
            }
        } else {
            draw_builtin_char((int)(x + offset), (int)y, code, r, g, b);
        }
        offset += (float)adv;
    }
}

static void draw_text(float x, float y, const char *text, int max_pixels,
                      uint8_t r, uint8_t g, uint8_t b)
{
    if (max_pixels <= 0 || !text || !*text)
        return;
    if (ov.font_bmp.pixels)
        draw_text_pass(x + 1.0f, y + FONT_ASPECT, text, max_pixels, 0, 0, 0);
    draw_text_pass(x, y, text, max_pixels, r, g, b);
}

static void draw_skin_fill(const bitmap_surface *tex, float x, float y, float w, float h,
                           uint8_t r, uint8_t g, uint8_t b)
{
    float left, top, right, bottom;
    fill_rect(x, y, w, h, r, g, b);
    if (!tex->pixels)
        return;
    left = clampf(x, 0.0f, 640.0f);
    top = clampf(y, 0.0f, 480.0f);
    right = clampf(x + w, 0.0f, 640.0f);
    bottom = clampf(y + h, 0.0f, 480.0f);
    if (right <= left || bottom <= top)
        return;
    blit_scaled_tinted(tex, left, top * (400.0f / 480.0f),
                       right - left, (bottom - top) * (400.0f / 480.0f),
                       left, top, right - left, bottom - top, 255, 255, 255, 0);
}

static void draw_chrome_button(float x, float y, int kind, int toggled)
{
    const uint8_t fg = 19;
    fill_rect(x + 1, y + 1, 15, 17, 18, 18, 23);
    fill_rect(x, y, 14, 16, 172, 174, 191);
    fill_rect(x + 1, y + 1, 12, 14, 100, 102, 121);
    fill_rect(x + 2, y + 2, 10, 12, 138, 141, 160);
    fill_rect(x + 12, y + 1, 1, 14, 49, 52, 64);
    fill_rect(x + 1, y + 14, 12, 1, 49, 52, 64);
    if (ov.symbols_bmp.pixels && (kind == 1 || kind == 2)) {
        if (kind == 1)
            blit_scaled_tinted(&ov.symbols_bmp, 76, 16, 16, 14, x + 3, y + 3, 9, 10,
                               255, 255, 255, 1);
        else
            blit_scaled_tinted(&ov.symbols_bmp, 64, 16, 12, 14, x + 1, y + 1, 12, 14,
                               255, 255, 255, 1);
        return;
    }
    if (kind == 0) {
        fill_rect(x + 3, y + 3, 9, 11, 31, 33, 40);
        fill_rect(x + 4, y + 4, 7, 9, 97, 100, 116);
        fill_rect(x + 4, y + 3, 7, 1, 185, 189, 204);
        fill_rect(x + 11, y + 3, 1, 10, 185, 189, 204);
        fill_rect(x + 4, y + 13, 8, 1, 47, 49, 59);
    } else if (kind == 1) {
        if (toggled) {
            fill_rect(x + 5, y + 3, 6, 1, fg, fg, fg);
            fill_rect(x + 5, y + 3, 1, 6, fg, fg, fg);
            fill_rect(x + 3, y + 5, 6, 1, fg, fg, fg);
            fill_rect(x + 3, y + 5, 1, 6, fg, fg, fg);
        } else {
            fill_rect(x + 3, y + 3, 8, 1, fg, fg, fg);
            fill_rect(x + 3, y + 3, 1, 8, fg, fg, fg);
            fill_rect(x + 10, y + 3, 1, 8, fg, fg, fg);
            fill_rect(x + 3, y + 10, 8, 1, fg, fg, fg);
        }
    } else {
        int step;
        for (step = 0; step < 8; ++step) {
            fill_rect(x + 3 + step, y + 3 + step, 1, 1, fg, fg, fg);
            fill_rect(x + 10 - step, y + 3 + step, 1, 1, fg, fg, fg);
        }
    }
}

static void draw_panel_frame(const overlay_panel *p)
{
    float border = (float)ov.frame_border;
    float bw, bh, sx[4], sy[4], dx[4], dy[4];
    int row, col;

    if (!ov.frame_bmp.pixels) {
        fill_rect(p->x, p->y, p->w, p->h, 40, 40, 52);
        if (p->h > TITLE_HEIGHT + 1.0f)
            draw_skin_fill(&ov.panel_bmp, p->x + 1.0f, p->y + TITLE_HEIGHT,
                           p->w - 2.0f, p->h - TITLE_HEIGHT - 1.0f, 115, 115, 115);
        fill_rect(p->x, p->y, p->w, 1.0f, 159, 159, 175);
        fill_rect(p->x + p->w - 1.0f, p->y, 1.0f, p->h, 159, 159, 175);
        return;
    }

    bw = fminf(border, p->w / 2.0f);
    bh = fminf(border, p->h / 2.0f);
    sx[0] = 0; sx[1] = border; sx[2] = (float)ov.frame_bmp.w - border; sx[3] = (float)ov.frame_bmp.w;
    sy[0] = 0; sy[1] = border; sy[2] = (float)ov.frame_bmp.h - border; sy[3] = (float)ov.frame_bmp.h;
    dx[0] = p->x; dx[1] = p->x + bw; dx[2] = p->x + p->w - bw; dx[3] = p->x + p->w;
    dy[0] = p->y; dy[1] = p->y + bh; dy[2] = p->y + p->h - bh; dy[3] = p->y + p->h;

    for (row = 0; row < 3; ++row) {
        for (col = 0; col < 3; ++col) {
            float dw = dx[col + 1] - dx[col];
            float dh = dy[row + 1] - dy[row];
            if (dw > 0 && dh > 0)
                blit_scaled_tinted(&ov.frame_bmp,
                                   sx[col], sy[row], sx[col + 1] - sx[col], sy[row + 1] - sy[row],
                                   dx[col], dy[row], dw, dh, 255, 255, 255, 0);
        }
    }
    if (p->h > TITLE_HEIGHT + border + 2.0f)
        fill_rect(p->x + border, p->y + TITLE_HEIGHT + 1.0f,
                  p->w - 2.0f * border, p->h - TITLE_HEIGHT - border - 2.0f, 91, 91, 91);
}

static int is_heading(const char *s)
{
    return !strcmp(s, "Host controls") ||
           !strcmp(s, "Gamepad flight") ||
           !strcmp(s, "EF2000 keyboard - main flight") ||
           !strcmp(s, "Views") ||
           !strcmp(s, "Other useful shortcuts") ||
           !strcmp(s, "Video / OpenGL");
}

static void render_overlay(const ef_overlay_stats *stats)
{
    memset(ov.pixels, 0, sizeof(ov.pixels));

    if (ov.show_fps) {
        char label[64];
        snprintf(label, sizeof(label), "SDL FPS %d   CHANGED FPS %d",
                 ov.last_present_fps, ov.last_changed_fps);
        fill_rect(5, 5, 240, 20, 0, 0, 0);
        draw_text(10, 11, label, 230, 255, 255, 255);
    }

    if (!ov.visible)
        return;

    for (int z = 0; z < 2; ++z) {
        int index = ov.order[z];
        overlay_panel *p = &ov.panels[index];
        int focused = ov.focused == index;
        const char *title = index == 0 ? "Flight Controls" : "System Monitor";
        float title_w, tab_w, inset;
        int rows, max_scroll, scroll, max_px, line;
        char diag_buf[10][64];
        const char *diag_lines[10];
        const char *const *lines;
        int line_count;

        if (!p->open)
            continue;

        /* Original windows cast their solid offset shadow to the left. */
        fill_rect(p->x - 4.0f, p->y + 4.0f, p->w, p->h, 0, 0, 0);
        draw_panel_frame(p);

        title_w = (float)measure_text(title);
        tab_w = fminf(p->w - 67.0f, title_w + 20.0f);
        if (ov.title_bmp.pixels) {
            draw_skin_fill(&ov.title_bmp, p->x + 1.0f, p->y + 1.0f,
                           p->w - 2.0f, TITLE_HEIGHT - 3.0f, 45, 59, 35);
            fill_rect(p->x + 1.0f, p->y, p->w - 2.0f, 1.0f, 159, 159, 175);
            fill_rect(p->x + 1.0f, p->y + TITLE_HEIGHT - 2.0f, p->w - 2.0f, 2.0f, 40, 40, 52);
            draw_text(p->x + 13.0f, p->y + 6.0f, title, (int)(p->w - 68.0f), 255, 255, 255);
        } else {
            draw_skin_fill(&ov.title_bmp, p->x + 5.0f, p->y + 5.0f,
                           tab_w - 9.0f, 17.0f, focused ? 62 : 46,
                           focused ? 69 : 51, focused ? 42 : 31);
            draw_skin_fill(&ov.title_bmp, p->x + 5.0f + tab_w - 9.0f, p->y + 8.0f,
                           9.0f, 14.0f, focused ? 62 : 46,
                           focused ? 69 : 51, focused ? 42 : 31);
            fill_rect(p->x + 5.0f, p->y + 4.0f, tab_w - 12.0f, 1.0f, 173, 185, 159);
            fill_rect(p->x + 5.0f + tab_w - 12.0f, p->y + 5.0f, 5.0f, 1.0f, 173, 185, 159);
            fill_rect(p->x + 5.0f + tab_w - 7.0f, p->y + 6.0f, 4.0f, 1.0f, 173, 185, 159);
            draw_text(p->x + 10.0f, p->y + 9.0f, title, (int)(tab_w - 10.0f), 255, 255, 255);
        }

        draw_chrome_button(p->x + p->w - 47.0f, p->y + 4.0f, 0, p->minimized);
        draw_chrome_button(p->x + p->w - 32.0f, p->y + 4.0f, 1, p->maximized);
        draw_chrome_button(p->x + p->w - 17.0f, p->y + 4.0f, 2, 0);
        if (p->minimized)
            continue;

        fill_rect(p->x + p->w - 13.0f, p->y + p->h - 7.0f, 8.0f, 1.0f, 159, 159, 175);
        fill_rect(p->x + p->w - 7.0f, p->y + p->h - 13.0f, 1.0f, 8.0f, 159, 159, 175);

        if (index == 0) {
            lines = controls_lines;
            line_count = CONTROLS_LINE_COUNT;
        } else {
            const char *mode = stats->view_mode == 2 ? "OpenXR"
                             : stats->view_mode == 1 ? "Stereo" : "Flat";
            snprintf(diag_buf[0], sizeof(diag_buf[0]), "Video / OpenGL");
            snprintf(diag_buf[1], sizeof(diag_buf[1]), "SDL FPS: %d", ov.last_present_fps);
            snprintf(diag_buf[2], sizeof(diag_buf[2]), "Changed: %d", ov.last_changed_fps);
            snprintf(diag_buf[3], sizeof(diag_buf[3]), "Video: %ux%u",
                     stats->video_width, stats->video_height);
            snprintf(diag_buf[4], sizeof(diag_buf[4]), "Renderer: %s",
                     stats->software ? "Software" : "OpenGL");
            snprintf(diag_buf[5], sizeof(diag_buf[5]), "View: %s", mode);
            diag_buf[6][0] = '\0';
            if (stats->gamepad_active)
                snprintf(diag_buf[7], sizeof(diag_buf[7]), "Throttle: %d%%",
                         stats->throttle_percent);
            else
                snprintf(diag_buf[7], sizeof(diag_buf[7]), "Alt+G: GL / orig");
            snprintf(diag_buf[8], sizeof(diag_buf[8]), "Runs while overlay open");
            for (int k = 0; k < 9; ++k)
                diag_lines[k] = diag_buf[k];
            lines = diag_lines;
            line_count = 9;
        }

        rows = (int)((p->h - TITLE_HEIGHT - 35.0f) / LINE_HEIGHT);
        if (rows < 1)
            rows = 1;
        max_scroll = line_count > rows ? line_count - rows : 0;
        p->scroll = clampi(p->scroll, 0, max_scroll);
        scroll = p->scroll;
        inset = ov.frame_bmp.pixels ? fmaxf(10.0f, (float)ov.frame_border + 2.0f) : 10.0f;
        max_px = (int)(p->w - inset - 10.0f);
        if (max_px < 1)
            max_px = 1;

        for (line = scroll; line < line_count && line < scroll + rows; ++line) {
            const char *val = lines[line];
            int h = is_heading(val);
            draw_text(p->x + inset, p->y + 31.0f + (float)(line - scroll) * LINE_HEIGHT,
                      val, max_px, h ? 218 : 242, h ? 226 : 242, h ? 204 : 242);
        }
        draw_text(p->x + inset, p->y + p->h - 15.0f,
                  index == 0 ? "Scroll: wheel / Up-Down" : "Live guest display",
                  max_px, 210, 218, 204);
    }

    fill_rect(0, 458, 640, 22, 39, 43, 23);
    draw_text(8, 465, "F12 Close  Alt+G Renderer  F11/Alt+Enter Fullscreen  Tab Focus",
              624, 255, 255, 255);
}

int ef_overlay_update(const ef_overlay_stats *stats, int *active)
{
    int draw = ov.show_fps || ov.visible;
    *active = draw;
    if (!draw) {
        ov.had_active = 0;
        return 0;
    }

    Uint64 now = SDL_GetTicksNS();
    Uint64 oldest = now > SDL_NS_PER_SECOND ? now - SDL_NS_PER_SECOND : 0;
    ring_push(&ov.presents, now);
    ring_prune(&ov.presents, oldest);
    if (stats->frame_changed)
        ring_push(&ov.changes, now);
    ring_prune(&ov.changes, oldest);

    int need_render = ov.dirty || !ov.had_active;
    if (!need_render && (ov.presents.count != ov.last_present_fps ||
                         ov.changes.count != ov.last_changed_fps)) {
        if (now - ov.last_fps_draw_ns >= SDL_NS_PER_SECOND / 4u)
            need_render = 1;
    }

    if (!need_render)
        return 0;

    ov.last_present_fps = ov.presents.count;
    ov.last_changed_fps = ov.changes.count;
    ov.last_fps_draw_ns = now;
    ov.dirty = 0;
    ov.had_active = 1;
    render_overlay(stats);
    return 1;
}

const uint32_t *ef_overlay_pixels(void)
{
    return ov.pixels;
}
