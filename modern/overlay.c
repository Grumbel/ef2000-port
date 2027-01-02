/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Gamepad-, keyboard-, and mouse-driven port menu, LB/RB held gamepad help HUD,
 * optional BMP skin/font/9-slice loader, and FPS HUD for ef2000-modern. */

#include "overlay.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef EF_MODERN_FREETYPE
#include <ft2build.h>
#include FT_FREETYPE_H
#endif

#include "decomp_startup.h"
#include "gamepad.h"
#include "gamepad_map.h"

#define EF_PATH_MAX     4096
#define FONT_FIRST      32
#define FONT_LAST       126
#define FONT_CELL_W     8
#define FONT_CELL_H     12
#define FONT_COLUMNS    16
#define FONT_ATLAS_W    (FONT_CELL_W * FONT_COLUMNS)
#define FONT_ATLAS_H    (FONT_CELL_H * 6)
#define FONT_ASPECT     (6.0f / 5.0f)
#define FPS_HISTORY_CAP 256

#define MENU_DEPTH      4
#define MAX_MENU_ITEMS  16
#define MAX_TEXT_LINES  96

/* Layout constants on the 1600x1000 overlay canvas (a10cuba-style center menu
 * flanked by How to play / Gamepad side panels and bottom Keyboard panel). */
#define BOX_X           480
#define BOX_Y           40
#define BOX_W           640
#define BOX_H           680
#define HEADER_H        56
#define FOOTER_H        48
#define ITEM_H          44
#define ITEM_TOP        (BOX_Y + HEADER_H + 18)
#define TEXT_LINE_H     27
#define TEXT_TOP        (BOX_Y + HEADER_H + 16)
#define TEXT_ROWS       20

#define SIDE_W          440
#define LEFT_X          24
#define RIGHT_X         (EF_OVERLAY_WIDTH - 24 - SIDE_W)
#define BOTTOM_X        24
#define BOTTOM_Y        (BOX_Y + BOX_H + 16)
#define BOTTOM_W        (EF_OVERLAY_WIDTH - 48)
#define BOTTOM_H        (EF_OVERLAY_HEIGHT - BOTTOM_Y - 24)

enum text_style {
    TEXT_REGULAR = 0,
    TEXT_BOLD,
    TEXT_MONO,
    TEXT_SMALL,
    TEXT_TINY,
    TEXT_TINY_BOLD
};

enum menu_page {
    PAGE_MAIN = 0,
    PAGE_GRAPHICS,
    PAGE_SOUND,
    PAGE_CONTROLS,
    PAGE_GAMEPAD,
    PAGE_KEYBOARD,
    PAGE_HEADSET,
    PAGE_SYSTEM
};

enum item_kind {
    ITEM_CONTINUE = 0,
    ITEM_SUBMENU,
    ITEM_SETTING,
    ITEM_INFO,
    ITEM_RECENTER,
    ITEM_QUIT
};

typedef struct menu_item {
    enum item_kind kind;
    char label[48];
    char value[40];
    enum menu_page target_page;
    enum ef_setting setting;
    int step, low, high;
    const char *const *names;
    int name_count;
} menu_item;

typedef struct page_view {
    const char *title;
    int is_text;
    menu_item items[MAX_MENU_ITEMS];
    int item_count;
    char lines[MAX_TEXT_LINES][96];
    int line_count;
} page_view;

typedef struct bitmap_surface {
    uint32_t *pixels;
    int w, h;
} bitmap_surface;

typedef struct time_ring {
    Uint64 stamps[FPS_HISTORY_CAP];
    int head, count;
} time_ring;

static const char *const keyboard_lines[] = {
    "Host shortcuts",
    "  F12 / Start / Guide  Open or close this menu",
    "  F11 / Alt+Enter      Toggle fullscreen",
    "  Alt+G                Toggle OpenGL / Original renderer",
    "  Ctrl+R               Recenter VR headset",
    "  F10 / Shift+F12      EF2000 padlock / screenshot",
    "",
    "2D Menu gamepad mouse emulation",
    "  Left stick / D-pad   Move cursor (LB slow, RB fast)",
    "  L3 (stick click)     Center cursor",
    "  A / B                Left / Right mouse click",
    "  X / Y / Back         Enter / Space / Esc",
    "",
    "EF2000 flight controls",
    "  Space                Fire selected weapon",
    "  Enter / Backspace    Cycle AA / AG weapons",
    "  C / T                Next target / TIALD sight",
    "  R / D / E / I / J    Radar / DASS / ECM / ILS / JTIDS",
    "  Insert / Delete      Release chaff / flares",
    "  G / B / W            Landing gear / Air brake / Wheel brake",
    "  Shift+B / Alt+B      Deploy / release brake chute",
    "  A / Alt+A / L        Autopilot / AP mode / Auto-level",
    "  - / =  (KP - / +)    Throttle down / up",
    "  KP * / KP /          Afterburner on / off",
    "  , / .                Rudder left / right",
    "  [ / ]                Toggle left / right engine",
    "  M / KP .             Tactical map",
    "  P / `                Pause / In-flight setup",
    "  Q / 1-9 / 0          Wingman commands",
    "  U / V / Alt+H        HUD brightness / Night vision / Declutter",
    "  Shift+W / Alt+W      Next / Previous waypoint",
    "  Shift+T / Shift+S    Time warp / Skip to next event",
    "  Shift+J / Alt+J      Jettison tanks / Drop all stores",
    "  Shift+Esc            Eject",
    "",
    "Views & MFDs",
    "  F1 / Shift+F1        HUD views / VR cockpit",
    "  F2 / F3 / F4         Wide cockpit / Rear / External",
    "  F5 / F6 / F7 / F8    Wingman / Fly-by / Target / Weapon",
    "  F9 / F10             Browse aircraft / Padlock",
    "  Shift+F4             Satellite view",
    "  Shift+Arrows         Pan camera",
    "  Shift+KP 7 / KP 1    Zoom external view in / out",
    "  KP 1 / 2 / 3 / 4     MFD 1 / 2 / 3 / Warning panel",
    "  KP 7 / 8 / 9 / 0     Look L / Ahead / R / Briefing"
};

#define KEYBOARD_LINE_COUNT ((int)(sizeof(keyboard_lines) / sizeof(keyboard_lines[0])))

/* Compact built-in 5x7 ASCII font (chars 32..126). */
static const uint8_t builtin_font[95][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5f,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7f,0x14,0x7f,0x14}, {0x24,0x2a,0x7f,0x2a,0x12}, {0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, {0x00,0x1c,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1c,0x00}, {0x14,0x08,0x3e,0x08,0x14}, {0x08,0x08,0x3e,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00},
    {0x20,0x10,0x08,0x04,0x02}, {0x3e,0x51,0x49,0x45,0x3e}, {0x00,0x42,0x7f,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4b,0x31}, {0x18,0x14,0x12,0x7f,0x10},
    {0x27,0x45,0x45,0x45,0x39}, {0x3c,0x4a,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1e}, {0x00,0x36,0x36,0x00,0x00},
    {0x00,0x56,0x36,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, {0x32,0x49,0x79,0x41,0x3e},
    {0x7e,0x11,0x11,0x11,0x7e}, {0x7f,0x49,0x49,0x49,0x36}, {0x3e,0x41,0x41,0x41,0x22},
    {0x7f,0x41,0x41,0x22,0x1c}, {0x7f,0x49,0x49,0x49,0x41}, {0x7f,0x09,0x09,0x09,0x01},
    {0x3e,0x41,0x49,0x49,0x7a}, {0x7f,0x08,0x08,0x08,0x7f}, {0x00,0x41,0x7f,0x41,0x00},
    {0x20,0x40,0x41,0x3f,0x01}, {0x7f,0x08,0x14,0x22,0x41}, {0x7f,0x40,0x40,0x40,0x40},
    {0x7f,0x02,0x0c,0x02,0x7f}, {0x7f,0x04,0x08,0x10,0x7f}, {0x3e,0x41,0x41,0x41,0x3e},
    {0x7f,0x09,0x09,0x09,0x06}, {0x3e,0x41,0x51,0x21,0x5e}, {0x7f,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7f,0x01,0x01}, {0x3f,0x40,0x40,0x40,0x3f},
    {0x1f,0x20,0x40,0x20,0x1f}, {0x3f,0x40,0x38,0x40,0x3f}, {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7f,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7f,0x00}, {0x04,0x02,0x01,0x02,0x04},
    {0x40,0x40,0x40,0x40,0x40}, {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78},
    {0x7f,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20}, {0x38,0x44,0x44,0x48,0x7f},
    {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7e,0x09,0x01,0x02}, {0x0c,0x52,0x52,0x52,0x3e},
    {0x7f,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7d,0x40,0x00}, {0x20,0x40,0x44,0x3d,0x00},
    {0x7f,0x10,0x28,0x44,0x00}, {0x00,0x41,0x7f,0x40,0x00}, {0x7c,0x04,0x18,0x04,0x78},
    {0x7c,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38}, {0x7c,0x14,0x14,0x14,0x08},
    {0x08,0x14,0x14,0x18,0x7c}, {0x7c,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3f,0x44,0x40,0x20}, {0x3c,0x40,0x40,0x20,0x7c}, {0x1c,0x20,0x40,0x20,0x1c},
    {0x3c,0x40,0x30,0x40,0x3c}, {0x44,0x28,0x10,0x28,0x44}, {0x0c,0x50,0x50,0x50,0x3c},
    {0x44,0x64,0x54,0x4c,0x44}, {0x00,0x08,0x36,0x41,0x00}, {0x00,0x00,0x7f,0x00,0x00},
    {0x00,0x41,0x36,0x08,0x00}, {0x08,0x04,0x08,0x10,0x08}
};

static struct {
    SDL_Window *window;
    ef_settings *settings;
    int show_fps;
    int has_openxr;
    int visible;
    int dirty;
    int had_active;
    int fullscreen_enter;
    int frame_border;
    void (*on_setting)(enum ef_setting key, int value);
    void (*on_recenter)(void);
    void (*on_quit)(void);

    struct {
        enum menu_page page;
        int at;
        int scroll;
    } stack[MENU_DEPTH];
    int depth;
    int confirm_quit;
    char status_msg[96];

    ef_overlay_stats last_stats;
    int last_help_lb, last_help_rb;

    bitmap_surface frame_bmp;
    bitmap_surface font_bmp;
    bitmap_surface symbols_bmp;
    bitmap_surface title_bmp;
    bitmap_surface panel_bmp;
    int font_widths[FONT_LAST - FONT_FIRST + 1];

#ifdef EF_MODERN_FREETYPE
    FT_Library ft_lib;
    FT_Face ft_regular;
    FT_Face ft_bold;
    FT_Face ft_mono;
    FT_Face ft_small;
    FT_Face ft_tiny;
    FT_Face ft_tiny_bold;
#endif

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
    if (!conv)
        return 0;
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
    if (!f)
        return 0;
    for (i = 0; i < count; ++i) {
        int w = 0;
        if (fscanf(f, "%d", &w) != 1 || w < -1 || w > FONT_CELL_W) {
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
    load_bmp_rgba(path, out, 0);
}

#ifdef EF_MODERN_FREETYPE
static FT_Face load_ft_face(const char *const *candidates, int count, unsigned pixel_size)
{
    for (int i = 0; i < count; ++i) {
        FT_Face face = NULL;
        if (!candidates[i] || !candidates[i][0])
            continue;
        if (FT_New_Face(ov.ft_lib, candidates[i], 0, &face) == 0) {
            FT_Set_Pixel_Sizes(face, 0, pixel_size);
            return face;
        }
    }
    return NULL;
}

static void init_freetype_fonts(void)
{
    static const char *const regular_paths[] = {
#ifdef EF_OVERLAY_FONT_PATH
        EF_OVERLAY_FONT_PATH,
#endif
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf"
    };
    static const char *const bold_paths[] = {
#ifdef EF_OVERLAY_BOLD_FONT_PATH
        EF_OVERLAY_BOLD_FONT_PATH,
#endif
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSansBold.ttf"
    };
    static const char *const mono_paths[] = {
#ifdef EF_OVERLAY_MONO_FONT_PATH
        EF_OVERLAY_MONO_FONT_PATH,
#endif
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeMono.ttf"
    };

    if (FT_Init_FreeType(&ov.ft_lib) != 0) {
        ov.ft_lib = NULL;
        return;
    }
    ov.ft_regular = load_ft_face(regular_paths, (int)(sizeof(regular_paths) / sizeof(regular_paths[0])), 21);
    ov.ft_bold = load_ft_face(bold_paths, (int)(sizeof(bold_paths) / sizeof(bold_paths[0])), 22);
    ov.ft_mono = load_ft_face(mono_paths, (int)(sizeof(mono_paths) / sizeof(mono_paths[0])), 16);
    ov.ft_small = load_ft_face(regular_paths, (int)(sizeof(regular_paths) / sizeof(regular_paths[0])), 16);
    ov.ft_tiny = load_ft_face(regular_paths, (int)(sizeof(regular_paths) / sizeof(regular_paths[0])), 14);
    ov.ft_tiny_bold = load_ft_face(bold_paths, (int)(sizeof(bold_paths) / sizeof(bold_paths[0])), 15);
    if (!ov.ft_bold)
        ov.ft_bold = load_ft_face(regular_paths, (int)(sizeof(regular_paths) / sizeof(regular_paths[0])), 22);
    if (!ov.ft_mono)
        ov.ft_mono = load_ft_face(regular_paths, (int)(sizeof(regular_paths) / sizeof(regular_paths[0])), 16);
    if (!ov.ft_tiny_bold)
        ov.ft_tiny_bold = load_ft_face(regular_paths, (int)(sizeof(regular_paths) / sizeof(regular_paths[0])), 15);
}

static void close_freetype_fonts(void)
{
    if (ov.ft_regular)   { FT_Done_Face(ov.ft_regular);   ov.ft_regular = NULL; }
    if (ov.ft_bold)      { FT_Done_Face(ov.ft_bold);      ov.ft_bold = NULL; }
    if (ov.ft_mono)      { FT_Done_Face(ov.ft_mono);      ov.ft_mono = NULL; }
    if (ov.ft_small)     { FT_Done_Face(ov.ft_small);     ov.ft_small = NULL; }
    if (ov.ft_tiny)      { FT_Done_Face(ov.ft_tiny);      ov.ft_tiny = NULL; }
    if (ov.ft_tiny_bold) { FT_Done_Face(ov.ft_tiny_bold); ov.ft_tiny_bold = NULL; }
    if (ov.ft_lib)       { FT_Done_FreeType(ov.ft_lib);   ov.ft_lib = NULL; }
}
#endif

void ef_overlay_init(SDL_Window *window, const ef_overlay_options *options)
{
    char auto_font[EF_PATH_MAX], auto_symbols[EF_PATH_MAX];
    const char *font_path = options ? options->font_bmp : NULL;
    const char *symbols_path = options ? options->symbols_bmp : NULL;

    ef_overlay_close();
    memset(&ov, 0, sizeof(ov));
    ov.window = window;
    if (options) {
        ov.settings = options->settings;
        ov.show_fps = options->show_fps;
        ov.has_openxr = options->has_openxr;
        ov.frame_border = (options->frame_border >= 1 && options->frame_border <= 32)
            ? options->frame_border : 12;
        ov.on_setting = options->on_setting;
        ov.on_recenter = options->on_recenter;
        ov.on_quit = options->on_quit;
    } else {
        ov.frame_border = 12;
    }
    ov.dirty = 1;

    if (options && options->fullscreen && window)
        SDL_SetWindowFullscreen(window, true);

    if (options && options->skin_dir && options->skin_dir[0]) {
        load_skin_file(options->skin_dir, "skin-title.bmp", &ov.title_bmp);
        load_skin_file(options->skin_dir, "skin-panel.bmp", &ov.panel_bmp);
        if (!font_path &&
            snprintf(auto_font, sizeof(auto_font), "%s/menu-font.bmp", options->skin_dir) < (int)sizeof(auto_font)) {
            FILE *probe = fopen(auto_font, "rb");
            if (probe) { fclose(probe); font_path = auto_font; }
        }
        if (!symbols_path &&
            snprintf(auto_symbols, sizeof(auto_symbols), "%s/menu-symbols.bmp", options->skin_dir) < (int)sizeof(auto_symbols)) {
            FILE *probe = fopen(auto_symbols, "rb");
            if (probe) { fclose(probe); symbols_path = auto_symbols; }
        }
    }
    if (options && options->frame_bmp && options->frame_bmp[0]) {
        if (load_bmp_rgba(options->frame_bmp, &ov.frame_bmp, 0) &&
            (ov.frame_bmp.w <= ov.frame_border * 2 || ov.frame_bmp.h <= ov.frame_border * 2))
            free_bitmap(&ov.frame_bmp);
    }
    if (font_path && font_path[0]) {
        if (load_font_widths(font_path) && load_bmp_rgba(font_path, &ov.font_bmp, 1)) {
            if (ov.font_bmp.w != FONT_ATLAS_W || ov.font_bmp.h != FONT_ATLAS_H)
                free_bitmap(&ov.font_bmp);
        }
    }
    if (symbols_path && symbols_path[0]) {
        if (load_bmp_rgba(symbols_path, &ov.symbols_bmp, 1)) {
            if (ov.symbols_bmp.w < 96 || ov.symbols_bmp.h < 32)
                free_bitmap(&ov.symbols_bmp);
        }
    }
#ifdef EF_MODERN_FREETYPE
    init_freetype_fonts();
#endif
}

void ef_overlay_close(void)
{
#ifdef EF_MODERN_FREETYPE
    close_freetype_fonts();
#endif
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

void ef_overlay_set_show_fps(int enabled)
{
    ov.show_fps = enabled ? 1 : 0;
    ov.dirty = 1;
}

/* --- Controller glyph naming (Xbox / PlayStation / Nintendo) --- */

typedef struct pad_glyphs {
    const char *a, *b, *x, *y;
    const char *lb, *rb, *lt, *rt;
    const char *back, *start, *l3, *r3;
} pad_glyphs;

static const pad_glyphs *glyphs_for_style(int style)
{
    static const pad_glyphs xbox = {
        "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Back", "Start", "L3", "R3"
    };
    static const pad_glyphs sony = {
        "Cross", "Circle", "Square", "Tri", "L1", "R1", "L2", "R2", "Share", "Opt", "L3", "R3"
    };
    static const pad_glyphs nintendo = {
        "B", "A", "Y", "X", "L", "R", "ZL", "ZR", "-", "+", "L3", "R3"
    };
    if (style == EF_PAD_SONY)
        return &sony;
    if (style == EF_PAD_NINTENDO)
        return &nintendo;
    return &xbox;
}

/* --- Page construction (MENU-2 / MENU-8 / PAD-13) --- */

static menu_item *add_item(page_view *pv, enum item_kind kind, const char *label)
{
    menu_item *it;
    if (pv->item_count >= MAX_MENU_ITEMS)
        return NULL;
    it = &pv->items[pv->item_count++];
    memset(it, 0, sizeof(*it));
    it->kind = kind;
    snprintf(it->label, sizeof(it->label), "%s", label);
    return it;
}

static void add_submenu(page_view *pv, const char *label, enum menu_page page)
{
    menu_item *it = add_item(pv, ITEM_SUBMENU, label);
    if (it)
        it->target_page = page;
}

static void add_setting(page_view *pv, const char *label, enum ef_setting key,
                        int step, int low, int high,
                        const char *const *names, int name_count)
{
    menu_item *it = add_item(pv, ITEM_SETTING, label);
    int val = ov.settings ? ov.settings->now[key] : low;
    if (!it)
        return;
    it->setting = key;
    it->step = step;
    it->low = low;
    it->high = high;
    it->names = names;
    it->name_count = name_count;
    if (names && val >= 0 && val < name_count)
        snprintf(it->value, sizeof(it->value), "< %s >", names[val]);
    else
        snprintf(it->value, sizeof(it->value), "< %d%% >", val);
}

static void add_info(page_view *pv, const char *label, const char *value)
{
    menu_item *it = add_item(pv, ITEM_INFO, label);
    if (it)
        snprintf(it->value, sizeof(it->value), "%s", value ? value : "");
}

static void add_text_line(page_view *pv, const char *line)
{
    if (pv->line_count < MAX_TEXT_LINES)
        snprintf(pv->lines[pv->line_count++], sizeof(pv->lines[0]), "%.95s", line);
}

static void build_page(enum menu_page which, page_view *pv)
{
    static const char *const off_on[] = { "off", "on" };
    static const char *const renderers[] = { "Original", "OpenGL" };
    static const char *const aspects[] = { "4:3", "Native", "Stretch" };
    static const char *const pad_modes[] = { "Raw", "Flight" };
    const pad_glyphs *g = glyphs_for_style(ov.last_stats.gamepad_style);
    char buf[96];

    memset(pv, 0, sizeof(*pv));
    switch (which) {
    case PAGE_MAIN:
        pv->title = "EF2000";
        add_item(pv, ITEM_CONTINUE, "Continue");
        add_submenu(pv, "Graphics...", PAGE_GRAPHICS);
        add_submenu(pv, "Sound...", PAGE_SOUND);
        add_submenu(pv, "Controls...", PAGE_CONTROLS);
        if (ov.has_openxr || ov.last_stats.view_mode == 2)
            add_submenu(pv, "Headset...", PAGE_HEADSET);
        add_submenu(pv, "System Info...", PAGE_SYSTEM);
        add_item(pv, ITEM_QUIT, "Quit");
        break;

    case PAGE_GRAPHICS:
        pv->title = "Graphics";
        add_setting(pv, "Full screen", EF_SET_FULLSCREEN, 1, 0, 1, off_on, 2);
        add_setting(pv, "Renderer", EF_SET_RENDERER, 1, 0, 1, renderers, 2);
        add_setting(pv, "Aspect ratio", EF_SET_ASPECT, 1, 0, 2, aspects, 3);
        add_setting(pv, "Smooth scaling", EF_SET_SMOOTH_SCALING, 1, 0, 1, off_on, 2);
        add_setting(pv, "Wait for monitor (VSync)", EF_SET_VSYNC, 1, 0, 1, off_on, 2);
        add_setting(pv, "Show FPS", EF_SET_SHOW_FPS, 1, 0, 1, off_on, 2);
        break;

    case PAGE_SOUND:
        pv->title = "Sound";
        add_setting(pv, "Volume", EF_SET_VOLUME, 10, 0, 100, NULL, 0);
        add_setting(pv, "Mute", EF_SET_MUTE, 1, 0, 1, off_on, 2);
        break;

    case PAGE_CONTROLS:
        pv->title = "Controls";
        add_submenu(pv, "Keyboard and mouse...", PAGE_KEYBOARD);
        add_submenu(pv, "Gamepad...", PAGE_GAMEPAD);
        add_setting(pv, "Gamepad mode", EF_SET_PAD_PROFILE, 1, 0, 1, pad_modes, 2);
        add_setting(pv, "Stick sensitivity", EF_SET_PAD_SENSITIVITY, 20, 20, 100, NULL, 0);
        add_setting(pv, "Help while LB or RB is held", EF_SET_PAD_HELP, 1, 0, 1, off_on, 2);
        add_setting(pv, "Menu cursor speed", EF_SET_PAD_MOUSE_SPEED, 20, 40, 200, NULL, 0);
        add_info(pv, "Connected gamepad",
                 (ov.last_stats.gamepad_name && ov.last_stats.gamepad_name[0])
                     ? ov.last_stats.gamepad_name : "none");
        break;

    case PAGE_GAMEPAD: {
        static const struct { int btn; const char *name_override; } rows[] = {
            { EF_GP_A, NULL }, { EF_GP_B, NULL }, { EF_GP_X, NULL }, { EF_GP_Y, NULL },
            { EF_GP_DUP, "D-Up" }, { EF_GP_DDOWN, "D-Down" },
            { EF_GP_DLEFT, "D-Left" }, { EF_GP_DRIGHT, "D-Right" },
            { EF_GP_LT, NULL }, { EF_GP_RT, NULL },
            { EF_GP_LSTICK, NULL }, { EF_GP_RSTICK, NULL },
            { EF_GP_BACK, NULL },
            { EF_GP_SUP, "R-Up" }, { EF_GP_SDOWN, "R-Down" },
            { EF_GP_SLEFT, "R-Left" }, { EF_GP_SRIGHT, "R-Right" },
        };
        pv->title = "Gamepad Layout (Flight)";
        pv->is_text = 1;
        snprintf(buf, sizeof(buf), "%-8s %-11s %-11s %-11s %-11s",
                 "Button", "Alone", g->lb, g->rb, "Both");
        add_text_line(pv, buf);
        add_text_line(pv, "-------------------------------------------------------");
        for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
            int b = rows[i].btn;
            const char *nm = rows[i].name_override;
            if (!nm) {
                switch (b) {
                case EF_GP_A: nm = g->a; break;
                case EF_GP_B: nm = g->b; break;
                case EF_GP_X: nm = g->x; break;
                case EF_GP_Y: nm = g->y; break;
                case EF_GP_LT: nm = g->lt; break;
                case EF_GP_RT: nm = g->rt; break;
                case EF_GP_LSTICK: nm = g->l3; break;
                case EF_GP_RSTICK: nm = g->r3; break;
                case EF_GP_BACK: nm = g->back; break;
                default: nm = "?"; break;
                }
            }
            snprintf(buf, sizeof(buf), "%-8s %-11s %-11s %-11s %-11s",
                     nm,
                     ef_gamepad_action_label(b, 0, 0),
                     ef_gamepad_action_label(b, 1, 0),
                     ef_gamepad_action_label(b, 0, 1),
                     ef_gamepad_action_label(b, 1, 1));
            add_text_line(pv, buf);
        }
        add_text_line(pv, "");
        add_text_line(pv, "Left stick: Roll / Pitch   L+R tap: Next view");
        add_text_line(pv, "2D menus: L-Stick/D-Pad cursor, A/B click, L3 center");
        add_text_line(pv, "Start / Guide: Open or close this menu");
        break;
    }

    case PAGE_KEYBOARD:
        pv->title = "Keyboard & Menu Controls";
        pv->is_text = 1;
        for (int i = 0; i < KEYBOARD_LINE_COUNT; ++i)
            add_text_line(pv, keyboard_lines[i]);
        break;

    case PAGE_HEADSET:
        pv->title = "Headset (VR)";
        add_info(pv, "Status", ov.last_stats.view_mode == 2 ? "OpenXR active" : "Inactive (--vr)");
        add_item(pv, ITEM_RECENTER, "Recenter headset view");
        break;

    case PAGE_SYSTEM: {
        const char *mode = ov.last_stats.view_mode == 2 ? "OpenXR"
                         : ov.last_stats.view_mode == 1 ? "Stereo" : "Flat";
        pv->title = "System Info";
        snprintf(buf, sizeof(buf), "%d (changed %d)", ov.last_present_fps, ov.last_changed_fps);
        add_info(pv, "FPS", buf);
        snprintf(buf, sizeof(buf), "%ux%u", ov.last_stats.video_width, ov.last_stats.video_height);
        add_info(pv, "Video", buf);
        add_info(pv, "Renderer", ov.last_stats.software ? "Original" : "OpenGL");
        add_info(pv, "View mode", mode);
        add_info(pv, "Game mode", ov.last_stats.in_flight ? "3D Flight" : "2D Menu (pad mouse)");
        if (ov.last_stats.gamepad_active) {
            snprintf(buf, sizeof(buf), "%d%%%s", ov.last_stats.throttle_percent,
                     ov.last_stats.afterburner ? " (AB)" : "");
            add_info(pv, "Throttle", buf);
        }
        add_info(pv, "Gamepad",
                 (ov.last_stats.gamepad_name && ov.last_stats.gamepad_name[0])
                     ? ov.last_stats.gamepad_name : "none");
        break;
    }
    }
}

/* --- Menu navigation & actions --- */

static void apply_setting_delta(const menu_item *it, int dir, int wrap)
{
    int val, next;
    if (!ov.settings)
        return;
    val = ov.settings->now[it->setting];
    next = val + dir * it->step;
    if (wrap) {
        if (next > it->high) next = it->low;
        if (next < it->low) next = it->high;
    } else {
        next = clampi(next, it->low, it->high);
    }
    if (next == val)
        return;
    ef_settings_set(ov.settings, it->setting, next);
    if (!ef_settings_save(ov.settings))
        snprintf(ov.status_msg, sizeof(ov.status_msg), "Could not save config file");
    if (ov.on_setting)
        ov.on_setting(it->setting, next);
    ov.dirty = 1;
}

static void close_menu(void)
{
    ov.visible = 0;
    ov.depth = 0;
    ov.confirm_quit = 0;
    ov.status_msg[0] = '\0';
    ov.dirty = 1;
    SDL_HideCursor();
}

void ef_overlay_menu_key(enum ef_menu_key key)
{
    page_view pv;
    int top_idx;

    if (!ov.visible || ov.depth <= 0)
        return;
    top_idx = ov.depth - 1;
    build_page(ov.stack[top_idx].page, &pv);

    if (key != EF_MENU_SELECT)
        ov.confirm_quit = 0;
    ov.status_msg[0] = '\0';

    if (pv.is_text) {
        int max_scroll = pv.line_count > TEXT_ROWS ? pv.line_count - TEXT_ROWS : 0;
        if (key == EF_MENU_UP)
            ov.stack[top_idx].scroll = clampi(ov.stack[top_idx].scroll - 1, 0, max_scroll);
        else if (key == EF_MENU_DOWN)
            ov.stack[top_idx].scroll = clampi(ov.stack[top_idx].scroll + 1, 0, max_scroll);
        else if (key == EF_MENU_LEFT)
            ov.stack[top_idx].scroll = clampi(ov.stack[top_idx].scroll - 6, 0, max_scroll);
        else if (key == EF_MENU_RIGHT)
            ov.stack[top_idx].scroll = clampi(ov.stack[top_idx].scroll + 6, 0, max_scroll);
        else if (key == EF_MENU_BACK || key == EF_MENU_SELECT) {
            if (ov.depth > 1)
                --ov.depth;
            else
                close_menu();
        }
        ov.dirty = 1;
        return;
    }

    if (pv.item_count <= 0) {
        if (key == EF_MENU_BACK) {
            if (ov.depth > 1) --ov.depth;
            else close_menu();
            ov.dirty = 1;
        }
        return;
    }

    ov.stack[top_idx].at = clampi(ov.stack[top_idx].at, 0, pv.item_count - 1);
    menu_item *cur = &pv.items[ov.stack[top_idx].at];

    switch (key) {
    case EF_MENU_UP:
        ov.stack[top_idx].at = (ov.stack[top_idx].at + pv.item_count - 1) % pv.item_count;
        break;
    case EF_MENU_DOWN:
        ov.stack[top_idx].at = (ov.stack[top_idx].at + 1) % pv.item_count;
        break;
    case EF_MENU_LEFT:
        if (cur->kind == ITEM_SETTING)
            apply_setting_delta(cur, -1, 0);
        break;
    case EF_MENU_RIGHT:
        if (cur->kind == ITEM_SETTING)
            apply_setting_delta(cur, 1, 0);
        break;
    case EF_MENU_SELECT:
        switch (cur->kind) {
        case ITEM_CONTINUE:
            close_menu();
            return;
        case ITEM_SUBMENU:
            if (ov.depth < MENU_DEPTH) {
                ov.stack[ov.depth].page = cur->target_page;
                ov.stack[ov.depth].at = 0;
                ov.stack[ov.depth].scroll = 0;
                ++ov.depth;
            }
            break;
        case ITEM_SETTING:
            apply_setting_delta(cur, 1, 1);
            break;
        case ITEM_RECENTER:
            if (ov.on_recenter) {
                ov.on_recenter();
                snprintf(ov.status_msg, sizeof(ov.status_msg), "Headset view recentered");
            }
            break;
        case ITEM_QUIT:
            if (!ov.confirm_quit) {
                ov.confirm_quit = 1;
                snprintf(ov.status_msg, sizeof(ov.status_msg), "Select Quit again to exit");
            } else if (ov.on_quit) {
                ov.on_quit();
            } else {
                SDL_Event ev = { .type = SDL_EVENT_QUIT };
                SDL_PushEvent(&ev);
            }
            break;
        case ITEM_INFO:
            break;
        }
        break;
    case EF_MENU_BACK:
        if (ov.depth > 1)
            --ov.depth;
        else
            close_menu();
        break;
    }
    ov.dirty = 1;
}

/* --- Guest key tracking & toggle --- */

static void ring_push(time_ring *r, Uint64 stamp)
{
    int idx = (r->head + r->count) % FPS_HISTORY_CAP;
    if (r->count == FPS_HISTORY_CAP)
        r->head = (r->head + 1) % FPS_HISTORY_CAP;
    else
        ++r->count;
    r->stamps[idx] = stamp;
}

static void ring_prune(time_ring *r, Uint64 oldest)
{
    while (r->count > 0 && r->stamps[r->head] < oldest) {
        r->head = (r->head + 1) % FPS_HISTORY_CAP;
        --r->count;
    }
}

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

void ef_overlay_toggle(void)
{
    if (ov.visible) {
        close_menu();
        return;
    }
    ov.visible = 1;
    ov.depth = 1;
    ov.stack[0].page = PAGE_MAIN;
    ov.stack[0].at = 0;
    ov.stack[0].scroll = 0;
    ov.confirm_quit = 0;
    ov.status_msg[0] = '\0';
    ov.dirty = 1;

    /* MENU-4: release held guest keys, mouse buttons, and grab. */
    release_held_guest_keys();
    ef_decomp_set_mouse(0, 0, 0);
    if (ov.window) {
        SDL_SetWindowMouseGrab(ov.window, false);
        SDL_SetWindowRelativeMouseMode(ov.window, false);
    }
    SDL_ShowCursor();
}

static void toggle_fullscreen(SDL_Window *window)
{
    int next;
    if (!window)
        return;
    next = !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN);
    SDL_SetWindowFullscreen(window, next != 0);
    if (ov.settings) {
        ef_settings_set(ov.settings, EF_SET_FULLSCREEN, next);
        ef_settings_save(ov.settings);
    }
    ov.dirty = 1;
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
    float win_aspect = (float)w / (float)h;
    float ov_aspect = (float)EF_OVERLAY_WIDTH / (float)EF_OVERLAY_HEIGHT;
    float ox = 0.0f, oy = 0.0f, ow = (float)w, oh = (float)h;
    if (win_aspect > ov_aspect) {
        ow = (float)h * ov_aspect;
        ox = ((float)w - ow) * 0.5f;
    } else {
        oh = (float)w / ov_aspect;
        oy = ((float)h - oh) * 0.5f;
    }
    *cx = (wx - ox) * (float)EF_OVERLAY_WIDTH / ow;
    *cy = (wy - oy) * (float)EF_OVERLAY_HEIGHT / oh;
}

static int hit_menu_row(float cx, float cy)
{
    page_view pv;
    int row;
    if (ov.depth <= 0)
        return -1;
    build_page(ov.stack[ov.depth - 1].page, &pv);
    if (pv.is_text)
        return -1;
    if (cx < BOX_X + 24 || cx > BOX_X + BOX_W - 24)
        return -1;
    if (cy < ITEM_TOP)
        return -1;
    row = (int)((cy - ITEM_TOP) / ITEM_H);
    if (row < 0 || row >= pv.item_count)
        return -1;
    return row;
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

        /* F10 (padlock) and Shift+F12 (screenshot) always belong to EF2000. */
        if (scan == SDL_SCANCODE_F10 || (scan == SDL_SCANCODE_F12 && shift && !ctrl && !alt))
            return 1;

        if (scan == SDL_SCANCODE_F12 && !ctrl && !alt) {
            if (down && !repeat)
                ef_overlay_toggle();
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
            if (down) {
                if (scan == SDL_SCANCODE_UP)
                    ef_overlay_menu_key(EF_MENU_UP);
                else if (scan == SDL_SCANCODE_DOWN)
                    ef_overlay_menu_key(EF_MENU_DOWN);
                else if (scan == SDL_SCANCODE_LEFT || scan == SDL_SCANCODE_PAGEUP)
                    ef_overlay_menu_key(EF_MENU_LEFT);
                else if (scan == SDL_SCANCODE_RIGHT || scan == SDL_SCANCODE_PAGEDOWN)
                    ef_overlay_menu_key(EF_MENU_RIGHT);
                else if (!repeat && (scan == SDL_SCANCODE_RETURN || scan == SDL_SCANCODE_SPACE))
                    ef_overlay_menu_key(EF_MENU_SELECT);
                else if (!repeat && (scan == SDL_SCANCODE_ESCAPE || scan == SDL_SCANCODE_BACKSPACE))
                    ef_overlay_menu_key(EF_MENU_BACK);
            }
            return 0;
        }
        /* Track keys forwarded to the guest so opening the menu can release them. */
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
        if (amount > 0.0f)
            ef_overlay_menu_key(EF_MENU_UP);
        else if (amount < 0.0f)
            ef_overlay_menu_key(EF_MENU_DOWN);
        return 0;
    }
    if (event->type == SDL_EVENT_MOUSE_MOTION) {
        float cx, cy;
        int row;
        window_to_canvas(window, event->motion.x, event->motion.y, &cx, &cy);
        row = hit_menu_row(cx, cy);
        if (row >= 0 && ov.depth > 0 && ov.stack[ov.depth - 1].at != row) {
            ov.stack[ov.depth - 1].at = row;
            ov.confirm_quit = 0;
            ov.dirty = 1;
        }
        return 0;
    }
    if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (event->button.button == SDL_BUTTON_RIGHT) {
            ef_overlay_menu_key(EF_MENU_BACK);
        } else if (event->button.button == SDL_BUTTON_LEFT) {
            float cx, cy;
            int row;
            window_to_canvas(window, event->button.x, event->button.y, &cx, &cy);
            row = hit_menu_row(cx, cy);
            if (row >= 0 && ov.depth > 0) {
                ov.stack[ov.depth - 1].at = row;
                ef_overlay_menu_key(EF_MENU_SELECT);
            }
        }
        return 0;
    }
    if (event->type == SDL_EVENT_MOUSE_BUTTON_UP)
        return 0;

    return 1;
}

/* --- Software rasterizer (640x480 RGBA32) --- */

static void fill_rect_alpha(int x0, int y0, int w, int h,
                            uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    int x1 = x0 + w, y1 = y0 + h;
    uint32_t c = pack_rgba(r, g, b, a);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > EF_OVERLAY_WIDTH) x1 = EF_OVERLAY_WIDTH;
    if (y1 > EF_OVERLAY_HEIGHT) y1 = EF_OVERLAY_HEIGHT;
    for (int y = y0; y < y1; ++y) {
        uint32_t *row = ov.pixels + y * EF_OVERLAY_WIDTH;
        for (int x = x0; x < x1; ++x)
            row[x] = c;
    }
}

static void fill_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b)
{
    fill_rect_alpha(x, y, w, h, r, g, b, 255);
}

static void draw_border(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b)
{
    fill_rect(x, y, w, 2, r, g, b);
    fill_rect(x, y + h - 2, w, 2, r, g, b);
    fill_rect(x, y, 2, h, r, g, b);
    fill_rect(x + w - 2, y, 2, h, r, g, b);
}

static inline void blend_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    if (a == 0 || x < 0 || y < 0 || x >= EF_OVERLAY_WIDTH || y >= EF_OVERLAY_HEIGHT)
        return;
    uint32_t *dst = &ov.pixels[y * EF_OVERLAY_WIDTH + x];
    if (a == 255) {
        *dst = pack_rgba(r, g, b, 255);
        return;
    }
    uint32_t d = *dst;
    uint32_t dr = d & 0xffu;
    uint32_t dg = (d >> 8) & 0xffu;
    uint32_t db = (d >> 16) & 0xffu;
    uint32_t da = (d >> 24) & 0xffu;
    uint32_t inv = 255u - a;
    uint32_t out_a = a + (da * inv + 127u) / 255u;
    if (out_a == 0) {
        *dst = 0;
        return;
    }
    uint32_t out_r = (r * a + dr * da * inv / 255u + out_a / 2u) / out_a;
    uint32_t out_g = (g * a + dg * da * inv / 255u + out_a / 2u) / out_a;
    uint32_t out_b = (b * a + db * da * inv / 255u + out_a / 2u) / out_a;
    *dst = pack_rgba((uint8_t)out_r, (uint8_t)out_g, (uint8_t)out_b, (uint8_t)out_a);
}

static void blit_scaled_tinted(const bitmap_surface *src,
                               float sx, float sy, float sw, float sh,
                               float dx, float dy, float dw, float dh,
                               uint8_t mr, uint8_t mg, uint8_t mb, int use_alpha)
{
    int x0 = (int)dx, y0 = (int)dy;
    int x1 = (int)(dx + dw + 0.5f), y1 = (int)(dy + dh + 0.5f);

    if (!src->pixels || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
        return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > EF_OVERLAY_WIDTH) x1 = EF_OVERLAY_WIDTH;
    if (y1 > EF_OVERLAY_HEIGHT) y1 = EF_OVERLAY_HEIGHT;

    for (int y = y0; y < y1; ++y) {
        int iy = (int)(sy + ((float)y + 0.5f - dy) * sh / dh);
        if (iy < 0) iy = 0;
        if (iy >= src->h) iy = src->h - 1;
        for (int x = x0; x < x1; ++x) {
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
    if (ch < FONT_FIRST || ch > FONT_LAST)
        return;
    for (int col = 0; col < 5; ++col) {
        uint8_t bits = builtin_font[ch - FONT_FIRST][col];
        for (int row = 0; row < 7; ++row) {
            if (!(bits & (1u << row)))
                continue;
            for (int dy = 0; dy < 2; ++dy) {
                int py = y + row * 2 + dy;
                if (py < 0 || py >= EF_OVERLAY_HEIGHT)
                    continue;
                for (int dx = 0; dx < 2; ++dx) {
                    int px = x + col * 2 + dx;
                    if (px >= 0 && px < EF_OVERLAY_WIDTH)
                        ov.pixels[py * EF_OVERLAY_WIDTH + px] = c;
                }
            }
        }
    }
}

static int menu_glyph_advance(unsigned char code)
{
    int w;
    if (code == ' ')
        return 10;
    if (code < FONT_FIRST || code > FONT_LAST)
        return 16;
    w = ov.font_widths[code - FONT_FIRST];
    return (w > 0 && w <= FONT_CELL_W) ? (w + 2) * 2 : 16;
}

#ifdef EF_MODERN_FREETYPE
static FT_Face ft_face_for_style(enum text_style style)
{
    switch (style) {
    case TEXT_BOLD:      return ov.ft_bold ? ov.ft_bold : ov.ft_regular;
    case TEXT_MONO:      return ov.ft_mono ? ov.ft_mono : ov.ft_regular;
    case TEXT_SMALL:     return ov.ft_small ? ov.ft_small : ov.ft_regular;
    case TEXT_TINY:      return ov.ft_tiny ? ov.ft_tiny : ov.ft_small;
    case TEXT_TINY_BOLD: return ov.ft_tiny_bold ? ov.ft_tiny_bold : ov.ft_bold;
    default:             return ov.ft_regular;
    }
}
#endif

static int measure_text(const char *text, enum text_style style)
{
    int w = 0;
    const unsigned char *p = (const unsigned char *)text;
    if (!text || !*text)
        return 0;
    if (style != TEXT_MONO && ov.font_bmp.pixels) {
        while (*p)
            w += menu_glyph_advance(*p++);
        return w;
    }
#ifdef EF_MODERN_FREETYPE
    FT_Face face = ft_face_for_style(style);
    if (face) {
        while (*p) {
            if (FT_Load_Char(face, *p++, FT_LOAD_DEFAULT) == 0)
                w += (int)(face->glyph->advance.x >> 6);
        }
        return w;
    }
#endif
    return (int)strlen(text) * 14;
}

static void draw_text_ex(int x, int y, const char *text, int max_pixels,
                         uint8_t r, uint8_t g, uint8_t b, enum text_style style)
{
    int offset = 0;
    const unsigned char *p = (const unsigned char *)text;
    if (max_pixels <= 0 || !text || !*text)
        return;

    if (style != TEXT_MONO && ov.font_bmp.pixels) {
        while (*p) {
            unsigned char code = *p++;
            int adv = menu_glyph_advance(code);
            if (offset + adv > max_pixels)
                break;
            if (code != ' ' && code >= FONT_FIRST && code <= FONT_LAST) {
                int idx = (int)code - FONT_FIRST;
                int gw = ov.font_widths[idx];
                if (gw > 0 && gw <= FONT_CELL_W) {
                    float sx = (float)((idx % FONT_COLUMNS) * FONT_CELL_W);
                    float sy = (float)((idx / FONT_COLUMNS) * FONT_CELL_H);
                    blit_scaled_tinted(&ov.font_bmp, sx, sy, (float)gw, (float)FONT_CELL_H,
                                       (float)(x + offset), (float)y,
                                       (float)(gw * 2), (float)FONT_CELL_H * 2.0f * FONT_ASPECT,
                                       r, g, b, 1);
                } else {
                    draw_builtin_char(x + offset, y, code, r, g, b);
                }
            }
            offset += adv;
        }
        return;
    }

#ifdef EF_MODERN_FREETYPE
    FT_Face face = ft_face_for_style(style);
    if (face) {
        int baseline = y + (int)(face->size->metrics.ascender >> 6);
        while (*p) {
            unsigned char code = *p++;
            if (FT_Load_Char(face, code, FT_LOAD_RENDER) != 0)
                continue;
            FT_GlyphSlot slot = face->glyph;
            int adv = (int)(slot->advance.x >> 6);
            if (offset + adv > max_pixels)
                break;
            int gx = x + offset + slot->bitmap_left;
            int gy = baseline - slot->bitmap_top;
            for (unsigned row = 0; row < slot->bitmap.rows; ++row) {
                const uint8_t *src = slot->bitmap.buffer + row * (unsigned)slot->bitmap.pitch;
                for (unsigned col = 0; col < slot->bitmap.width; ++col) {
                    uint8_t a = src[col];
                    if (a)
                        blend_pixel(gx + (int)col, gy + (int)row, r, g, b, a);
                }
            }
            offset += adv;
        }
        return;
    }
#endif

    while (*p) {
        unsigned char code = *p++;
        int adv = 14;
        if (offset + adv > max_pixels)
            break;
        draw_builtin_char(x + offset, y, code, r, g, b);
        offset += adv;
    }
}

/* --- Smooth SDF button icons & a10cuba-style side panels ---------------- */

static float sdf_box(float x, float y, float half_w, float half_h, float radius)
{
    float dx = fabsf(x) - half_w + radius;
    float dy = fabsf(y) - half_h + radius;
    return hypotf(fmaxf(dx, 0.0f), fmaxf(dy, 0.0f)) + fminf(fmaxf(dx, dy), 0.0f) - radius;
}

static float sdf_triangle(float x, float y, float size)
{
    return fmaxf(y - size * 0.5f, fabsf(x) * 0.866f - y * 0.5f - size * 0.5f);
}

static void draw_sdf_shape(int shape, float cx, float cy, float w, float h, float radius,
                           int turn, float line_w, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    float reach = fmaxf(w, h) + line_w + 2.0f;
    int x0 = clampi((int)floorf(cx - reach), 0, EF_OVERLAY_WIDTH);
    int y0 = clampi((int)floorf(cy - reach), 0, EF_OVERLAY_HEIGHT);
    int x1 = clampi((int)ceilf(cx + reach), 0, EF_OVERLAY_WIDTH);
    int y1 = clampi((int)ceilf(cy + reach), 0, EF_OVERLAY_HEIGHT);

    for (int py = y0; py < y1; ++py) {
        for (int px = x0; px < x1; ++px) {
            float x = (float)px + 0.5f - cx;
            float y = (float)py + 0.5f - cy;
            for (int k = 0; k < turn; ++k) {
                float old = x;
                x = y;
                y = -old;
            }
            float d = shape == 0 ? sdf_box(x, y, w, h, radius) : sdf_triangle(x, y, w);
            if (line_w > 0.0f)
                d = fabsf(d) - line_w * 0.5f;
            float cov = fminf(fmaxf(0.5f - d, 0.0f), 1.0f);
            if (cov > 0.0f)
                blend_pixel(px, py, r, g, b, (uint8_t)(cov * (float)a + 0.5f));
        }
    }
}

static void draw_disc(float cx, float cy, float r, uint8_t cr, uint8_t cg, uint8_t cb)
{
    draw_sdf_shape(0, cx, cy, r, r, r, 0, 0.0f, cr, cg, cb, 255);
}

static void draw_text_centered(float cx, float cy, const char *text,
                               uint8_t r, uint8_t g, uint8_t b, enum text_style style)
{
    int tw = measure_text(text, style);
    int th = (style == TEXT_TINY || style == TEXT_TINY_BOLD) ? 15 : 18;
    draw_text_ex((int)(cx - (float)tw * 0.5f + 0.5f), (int)(cy - (float)th * 0.5f + 0.5f),
                 text, tw + 8, r, g, b, style);
}

static float pill_half_w(const char *text)
{
    int tw = measure_text(text, TEXT_TINY_BOLD);
    float half = (float)tw * 0.5f + 6.0f;
    return half < 13.0f ? 13.0f : half;
}

static void draw_pill(float cx, float cy, const char *text, int lit)
{
    float half = pill_half_w(text);
    if (lit)
        draw_sdf_shape(0, cx, cy, half, 10.0f, 5.0f, 0, 0.0f, 112, 224, 255, 255);
    else
        draw_sdf_shape(0, cx, cy, half, 10.0f, 5.0f, 0, 0.0f, 214, 220, 214, 255);
    draw_text_centered(cx, cy, text, 20, 28, 22, TEXT_TINY_BOLD);
}

static void draw_face_btn(float cx, float cy, int btn, int style)
{
    const pad_glyphs *g = glyphs_for_style(style);
    const char *lbl = btn == EF_GP_A ? g->a : btn == EF_GP_B ? g->b
                    : btn == EF_GP_X ? g->x : g->y;
    char short_lbl[2] = { lbl[0], '\0' };
    uint8_t cr = 180, cg = 180, cb = 180;
    if (style == EF_PAD_SONY) {
        if (btn == EF_GP_A)      { cr = 110; cg = 155; cb = 240; short_lbl[0] = 'X'; }
        else if (btn == EF_GP_B) { cr = 235; cg = 100; cb = 100; short_lbl[0] = 'O'; }
        else if (btn == EF_GP_X) { cr = 230; cg = 130; cb = 190; short_lbl[0] = 'S'; }
        else                     { cr = 85;  cg = 205; cb = 165; short_lbl[0] = 'T'; }
    } else if (style == EF_PAD_NINTENDO) {
        cr = 216; cg = 220; cb = 216;
    } else {
        if (btn == EF_GP_A)      { cr = 80;  cg = 180; cb = 85;  }
        else if (btn == EF_GP_B) { cr = 220; cg = 75;  cb = 75;  }
        else if (btn == EF_GP_X) { cr = 75;  cg = 145; cb = 235; }
        else                     { cr = 235; cg = 195; cb = 65;  }
    }
    draw_disc(cx, cy, 10.5f, cr, cg, cb);
    draw_text_centered(cx, cy, short_lbl, 20, 24, 20, TEXT_TINY_BOLD);
}

static void draw_dpad_icon(float cx, float cy, int turn)
{
    static const float dx[4] = { 0.0f, 5.5f, 0.0f, -5.5f };
    static const float dy[4] = { -5.5f, 0.0f, 5.5f, 0.0f };
    draw_sdf_shape(0, cx, cy, 10.5f, 3.6f, 1.5f, 0, 0.0f, 96, 104, 98, 255);
    draw_sdf_shape(0, cx, cy, 3.6f, 10.5f, 1.5f, 0, 0.0f, 96, 104, 98, 255);
    draw_sdf_shape(1, cx + dx[turn], cy + dy[turn], 4.4f, 4.4f, 0.0f, turn, 0.0f, 248, 255, 248, 255);
}

static void draw_stick_dir_icon(float cx, float cy, int turn)
{
    static const float dx[4] = { 0.0f, 10.5f, 0.0f, -10.5f };
    static const float dy[4] = { -10.5f, 0.0f, 10.5f, 0.0f };
    draw_disc(cx, cy, 7.2f, 98, 106, 100);
    draw_text_centered(cx, cy, "R", 248, 255, 248, TEXT_TINY_BOLD);
    draw_sdf_shape(1, cx + dx[turn], cy + dy[turn], 3.8f, 3.8f, 0.0f, turn, 0.0f, 248, 255, 248, 255);
}

static void draw_stick_click_icon(float cx, float cy, const char *side)
{
    draw_sdf_shape(0, cx, cy, 10.5f, 10.5f, 10.5f, 0, 1.6f, 214, 220, 214, 255);
    draw_disc(cx, cy, 7.8f, 214, 220, 214);
    draw_text_centered(cx, cy, side, 20, 26, 22, TEXT_TINY_BOLD);
}

static float button_icon_half_w(int btn, int style)
{
    const pad_glyphs *g = glyphs_for_style(style);
    switch (btn) {
    case EF_GP_LB:   return pill_half_w(g->lb);
    case EF_GP_RB:   return pill_half_w(g->rb);
    case EF_GP_LT:   return pill_half_w(g->lt);
    case EF_GP_RT:   return pill_half_w(g->rt);
    case EF_GP_BACK: return pill_half_w(g->back);
    case EF_GP_SUP: case EF_GP_SDOWN: case EF_GP_SLEFT: case EF_GP_SRIGHT:
        return 14.0f;
    default:
        return 11.5f;
    }
}

static void draw_button_icon(float cx, float cy, int btn, int lit, int style)
{
    const pad_glyphs *g = glyphs_for_style(style);
    switch (btn) {
    case EF_GP_A: case EF_GP_B: case EF_GP_X: case EF_GP_Y:
        draw_face_btn(cx, cy, btn, style); break;
    case EF_GP_LB:     draw_pill(cx, cy, g->lb, lit); break;
    case EF_GP_RB:     draw_pill(cx, cy, g->rb, lit); break;
    case EF_GP_LT:     draw_pill(cx, cy, g->lt, 0); break;
    case EF_GP_RT:     draw_pill(cx, cy, g->rt, 0); break;
    case EF_GP_BACK:   draw_pill(cx, cy, g->back, 0); break;
    case EF_GP_LSTICK: draw_stick_click_icon(cx, cy, "L"); break;
    case EF_GP_RSTICK: draw_stick_click_icon(cx, cy, "R"); break;
    case EF_GP_DUP:    draw_dpad_icon(cx, cy, 0); break;
    case EF_GP_DRIGHT: draw_dpad_icon(cx, cy, 1); break;
    case EF_GP_DDOWN:  draw_dpad_icon(cx, cy, 2); break;
    case EF_GP_DLEFT:  draw_dpad_icon(cx, cy, 3); break;
    case EF_GP_SUP:    draw_stick_dir_icon(cx, cy, 0); break;
    case EF_GP_SRIGHT: draw_stick_dir_icon(cx, cy, 1); break;
    case EF_GP_SDOWN:  draw_stick_dir_icon(cx, cy, 2); break;
    case EF_GP_SLEFT:  draw_stick_dir_icon(cx, cy, 3); break;
    default: break;
    }
}

static int button_from_token(const char *tok, size_t n)
{
    static const struct { const char *name; int btn; } map[] = {
        { "A", EF_GP_A }, { "B", EF_GP_B }, { "X", EF_GP_X }, { "Y", EF_GP_Y },
        { "LB", EF_GP_LB }, { "RB", EF_GP_RB }, { "LT", EF_GP_LT }, { "RT", EF_GP_RT },
        { "DU", EF_GP_DUP }, { "DD", EF_GP_DDOWN }, { "DL", EF_GP_DLEFT }, { "DR", EF_GP_DRIGHT },
        { "SU", EF_GP_SUP }, { "SD", EF_GP_SDOWN }, { "SL", EF_GP_SLEFT }, { "SR", EF_GP_SRIGHT },
        { "L3", EF_GP_LSTICK }, { "R3", EF_GP_RSTICK }, { "BK", EF_GP_BACK }
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); ++i)
        if (strlen(map[i].name) == n && strncmp(map[i].name, tok, n) == 0)
            return map[i].btn;
    return -1;
}

/* Draw inline text with {GAMEPAD_BTNS|KEY} tokens rendered as icons or keycaps. */
static void draw_marked_line(int x0, int cy, int max_x, const char *text,
                             int style, int use_gamepad)
{
    char part[128];
    int x = x0;
    while (*text && x < max_x) {
        size_t n = strcspn(text, "{");
        if (n > 0) {
            snprintf(part, sizeof(part), "%.*s", (int)n, text);
            draw_text_ex(x, cy - 8, part, max_x - x, 220, 236, 224, TEXT_TINY);
            x += measure_text(part, TEXT_TINY);
            text += n;
        }
        if (*text != '{')
            break;
        const char *bar = strchr(text, '|');
        const char *end = bar ? strchr(bar, '}') : NULL;
        if (!bar || !end)
            break;
        if (use_gamepad) {
            const char *b = text + 1;
            while (b < bar) {
                while (b < bar && *b == ' ') ++b;
                size_t len = 0;
                while (b + len < bar && b[len] != ' ') ++len;
                if (len == 0) break;
                int btn = button_from_token(b, len);
                if (btn >= 0) {
                    float hw = button_icon_half_w(btn, style);
                    draw_button_icon((float)x + hw + 1.0f, (float)cy, btn, 0, style);
                    x += (int)(2.0f * hw) + 4;
                }
                b += len;
            }
        } else {
            snprintf(part, sizeof(part), "%.*s", (int)(end - bar - 1), bar + 1);
            float hw = pill_half_w(part);
            draw_pill((float)x + hw + 1.0f, (float)cy, part, 0);
            x += (int)(2.0f * hw) + 4;
        }
        text = end + 1;
    }
}

/* Draw the LB/RB held help panels on the LEFT and RIGHT edges of the screen
 * during flight (matching a10cuba-port's side-of-screen held panels). */
static void render_held_side(int side, const ef_overlay_stats *stats)
{
    static const int sides[2][12] = {
        { EF_GP_LB, EF_GP_LT, EF_GP_LSTICK, EF_GP_DUP, EF_GP_DDOWN, EF_GP_DLEFT, EF_GP_DRIGHT, EF_GP_BACK, -1 },
        { EF_GP_RB, EF_GP_RT, EF_GP_Y, EF_GP_X, EF_GP_B, EF_GP_A, EF_GP_SUP, EF_GP_SDOWN, EF_GP_SLEFT, EF_GP_SRIGHT, EF_GP_RSTICK, -1 }
    };
    int shown[12], rows = 0;
    int lb = stats->help_lb, rb = stats->help_rb;
    int style = stats->gamepad_style;

    for (int i = 0; sides[side][i] >= 0; ++i) {
        int b = sides[side][i];
        const char *act = ef_gamepad_action_label(b, lb, rb);
        if (b == EF_GP_LB || b == EF_GP_RB || (act && act[0]))
            shown[rows++] = b;
    }
    if (rows == 0)
        return;

    const int row_h = 30;
    const int panel_w = 292;
    const int panel_h = rows * row_h + 16;
    const int panel_x = side == 0 ? 16 : EF_OVERLAY_WIDTH - panel_w - 16;
    const int panel_y = (EF_OVERLAY_HEIGHT - panel_h) / 2;

    fill_rect_alpha(panel_x, panel_y, panel_w, panel_h, 24, 34, 24, 210);
    draw_border(panel_x, panel_y, panel_w, panel_h, 96, 136, 104);

    for (int i = 0; i < rows; ++i) {
        int b = shown[i];
        int cy = panel_y + 8 + i * row_h + row_h / 2;
        int held = (b == EF_GP_LB) ? lb : (b == EF_GP_RB && rb);
        int shoulder = (b == EF_GP_LB || b == EF_GP_RB);
        const char *text = !shoulder ? ef_gamepad_action_label(b, lb, rb)
                         : !held ? "tap: next view"
                         : (lb && rb) ? "held (rare)"
                         : lb ? "aircraft & avionics"
                         : "weapons & views";
        draw_button_icon((float)(panel_x + 34), (float)cy, b, held, style);
        draw_text_ex(panel_x + 70, cy - 8, text, panel_w - 78,
                     held ? 112 : 228, held ? 224 : 240, held ? 255 : 232,
                     held ? TEXT_TINY_BOLD : TEXT_SMALL);
    }
}

static void render_help_hud(const ef_overlay_stats *stats)
{
    render_held_side(0, stats);
    render_held_side(1, stats);
}

static void draw_panel_frame(int x, int y, int w, int h, const char *title)
{
    fill_rect_alpha(x + 6, y + 6, w, h, 0, 0, 0, 160);
    fill_rect_alpha(x, y, w, h, 24, 34, 26, 242);
    fill_rect_alpha(x, y, w, HEADER_H, 42, 74, 50, 250);
    draw_border(x, y, w, h, 116, 156, 126);
    fill_rect(x + 2, y + HEADER_H, w - 4, 2, 86, 126, 96);
    draw_text_ex(x + 20, y + 17, title, w - 40, 248, 255, 248, TEXT_BOLD);
}

static void render_how_to_play_panel(int style, int has_pad)
{
    static const char *const guide[] = {
        "#Take off & cruise",
        "{SU|=} throttle up (push again for afterburner)",
        "Pull back at 150 kt, then {DD|G} gear up",
        "{LB A|A} autopilot, {LB B|L} auto-level",
        "#Air-to-air combat",
        "{Y|R} radar, {X|C} cycle target, {B|Enter} AA weapon",
        "{RB Y|F10} padlock target, {A|Space} fire",
        "#Air-to-ground",
        "{RB B|Bksp} AG weapon, {RB X|T} TIALD sight",
        "{LB SL|KP 1} {LB DR|KP 2} {LB SR|KP 3} switch MFDs",
        "#Under fire",
        "Turn across the missile and dispense",
        "{LB X|Ins} chaff (radar), {LB Y|Del} flares (IR)",
        "{LB DD|E} ECM jammer, {LB DL|D} DASS",
        "#Navigation & views",
        "{RB DR|Sh+W} next waypoint, {BK|M} tactical map",
        "{RB|F1} / {LB|F4} HUD & external views",
        "{R3|KP 8} look ahead / recenter VR",
        "#Landing",
        "{DL|I} ILS, {DU|B} air brake, {DD|G} gear down",
        "{LB LT|W} wheel brakes, {LB RB B|Sh+B} chute",
    };

    draw_panel_frame(LEFT_X, BOX_Y, SIDE_W, BOX_H, "How to play");
    int y = BOX_Y + HEADER_H + 22;
    for (size_t i = 0; i < sizeof(guide) / sizeof(guide[0]); ++i) {
        const char *line = guide[i];
        if (line[0] == '#') {
            if (i > 0) y += 8;
            draw_text_ex(LEFT_X + 18, y - 8, line + 1, SIDE_W - 36,
                         112, 224, 255, TEXT_TINY_BOLD);
            y += 24;
        } else {
            draw_marked_line(LEFT_X + 18, y, LEFT_X + SIDE_W - 14, line, style, has_pad);
            y += 26;
        }
    }
}

static void render_gamepad_panel(int style)
{
    static const int rows[] = {
        EF_GP_A, EF_GP_B, EF_GP_X, EF_GP_Y, EF_GP_LT, EF_GP_RT,
        EF_GP_DUP, EF_GP_DDOWN, EF_GP_DLEFT, EF_GP_DRIGHT,
        EF_GP_SUP, EF_GP_SDOWN, EF_GP_SLEFT, EF_GP_SRIGHT,
        EF_GP_LSTICK, EF_GP_RSTICK, EF_GP_BACK
    };
    const int col_x[3] = { RIGHT_X + 66, RIGHT_X + 190, RIGHT_X + 314 };

    draw_panel_frame(RIGHT_X, BOX_Y, SIDE_W, BOX_H, "Gamepad");
    int y = BOX_Y + HEADER_H + 22;
    draw_text_ex(col_x[0], y - 8, "alone", 110, 168, 192, 172, TEXT_TINY_BOLD);
    draw_button_icon((float)(col_x[1] + 18), (float)y, EF_GP_LB, 0, style);
    draw_button_icon((float)(col_x[2] + 18), (float)y, EF_GP_RB, 0, style);

    for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
        y += 29;
        draw_button_icon((float)(RIGHT_X + 28), (float)y, rows[i], 0, style);
        for (int k = 0; k < 3; ++k) {
            const char *act = ef_gamepad_action_label(rows[i], k == 1, k == 2);
            if (act && act[0])
                draw_text_ex(col_x[k], y - 8, act, 122, 220, 236, 224, TEXT_TINY);
        }
    }

    y += 32;
    draw_marked_line(RIGHT_X + 16, y, RIGHT_X + SIDE_W - 14,
                     "{LB RB|} held: {Y|} drop stores   {BK|} eject", style, 1);
    y += 28;
    draw_marked_line(RIGHT_X + 16, y, RIGHT_X + SIDE_W - 14,
                     "Hold {RB|} and tap {LB|} for next view", style, 1);
    y += 26;
    draw_text_ex(RIGHT_X + 16, y - 8, "Left stick: roll & pitch   Start: menu",
                 SIDE_W - 32, 180, 206, 186, TEXT_TINY);
}

static void render_keyboard_panel(void)
{
    static const struct { const char *key; const char *desc; } shortcuts[] = {
        { "Arrows / Stick", "Roll & pitch" },
        { "= / -",          "Throttle up / down" },
        { "KP * / KP /",    "Afterburner on / off" },
        { ", / .",          "Rudder left / right" },
        { "Space",          "Fire weapon" },
        { "Enter / Bksp",   "Next AA / AG weapon" },
        { "C / T",          "Next target / TIALD" },
        { "R / D / E",      "Radar / DASS / ECM" },
        { "Ins / Del",      "Chaff / Flares" },
        { "G / B / W",      "Gear / Air / Wheel brake" },
        { "A / L",          "Autopilot / Auto-level" },
        { "I / J / M",      "ILS / JTIDS / Map" },
        { "F1 / F2 / F4",   "HUD / Wide / External" },
        { "F10 / KP 8",     "Padlock / Look ahead" },
        { "KP 1-3 / KP 4",  "MFDs 1-3 / Warnings" },
        { "Sh+W / Alt+W",   "Next / Prev waypoint" },
        { "F12 / Start",    "This port menu" },
        { "F11 / Alt+Ent",  "Full screen" },
        { "Alt+G",          "OpenGL / Original" },
        { "Ctrl+R",         "Recenter VR headset" },
    };

    draw_panel_frame(BOTTOM_X, BOTTOM_Y, BOTTOM_W, BOTTOM_H, "Keyboard and mouse");
    const int per_col = 5;
    const int col_w = (BOTTOM_W - 40) / 4;
    for (size_t i = 0; i < sizeof(shortcuts) / sizeof(shortcuts[0]); ++i) {
        int col = (int)(i / per_col);
        int row = (int)(i % per_col);
        int x = BOTTOM_X + 20 + col * col_w;
        int y = BOTTOM_Y + HEADER_H + 16 + row * 31;
        draw_text_ex(x, y, shortcuts[i].key, 136, 168, 200, 174, TEXT_TINY_BOLD);
        draw_text_ex(x + 142, y, shortcuts[i].desc, col_w - 150, 224, 238, 228, TEXT_TINY);
    }
}

static void render_menu(void)
{
    page_view pv;
    int top_idx;

    if (ov.depth <= 0)
        return;
    top_idx = ov.depth - 1;
    build_page(ov.stack[top_idx].page, &pv);

    /* Subtle dark backdrop behind the menu so text stays crisp over any scene. */
    fill_rect_alpha(0, 0, EF_OVERLAY_WIDTH, EF_OVERLAY_HEIGHT, 8, 12, 10, 155);

    /* Surrounding reference panels (How to play, Gamepad, Keyboard). */
    render_how_to_play_panel(ov.last_stats.gamepad_style,
                             ov.last_stats.gamepad_name && ov.last_stats.gamepad_name[0]);
    render_gamepad_panel(ov.last_stats.gamepad_style);
    render_keyboard_panel();

    /* Center menu box. */
    draw_panel_frame(BOX_X, BOX_Y, BOX_W, BOX_H, pv.title);
    fill_rect_alpha(BOX_X + 2, BOX_Y + BOX_H - FOOTER_H, BOX_W - 4, FOOTER_H - 2, 28, 42, 34, 250);
    fill_rect(BOX_X + 2, BOX_Y + BOX_H - FOOTER_H, BOX_W - 4, 2, 70, 104, 80);

    if (pv.is_text) {
        int max_scroll = pv.line_count > TEXT_ROWS ? pv.line_count - TEXT_ROWS : 0;
        int scroll = clampi(ov.stack[top_idx].scroll, 0, max_scroll);
        ov.stack[top_idx].scroll = scroll;
        for (int i = 0; i < TEXT_ROWS && scroll + i < pv.line_count; ++i) {
            const char *line = pv.lines[scroll + i];
            int is_hdr = (line[0] != '\0' && line[0] != ' ' && line[0] != '-');
            draw_text_ex(BOX_X + 20, TEXT_TOP + i * TEXT_LINE_H, line, BOX_W - 40,
                         is_hdr ? 245 : 210, is_hdr ? 255 : 230, is_hdr ? 190 : 215,
                         is_hdr ? TEXT_TINY_BOLD : TEXT_MONO);
        }
        if (max_scroll > 0) {
            char ind[32];
            snprintf(ind, sizeof(ind), "%d/%d", scroll + 1, max_scroll + 1);
            int iw = measure_text(ind, TEXT_SMALL);
            draw_text_ex(BOX_X + BOX_W - 24 - iw, BOX_Y + 18, ind, iw + 8, 195, 220, 200, TEXT_SMALL);
        }
    } else {
        int at = clampi(ov.stack[top_idx].at, 0, pv.item_count > 0 ? pv.item_count - 1 : 0);
        ov.stack[top_idx].at = at;
        for (int i = 0; i < pv.item_count; ++i) {
            const menu_item *it = &pv.items[i];
            int y = ITEM_TOP + i * ITEM_H;
            int selected = (i == at);
            if (selected) {
                fill_rect_alpha(BOX_X + 16, y - 4, BOX_W - 32, ITEM_H - 4, 58, 108, 72, 245);
                draw_border(BOX_X + 16, y - 4, BOX_W - 32, ITEM_H - 4, 140, 210, 155);
            }
            draw_text_ex(BOX_X + 32, y + 6, it->label, 340,
                         selected ? 255 : 218, selected ? 255 : 234, selected ? 255 : 220,
                         selected ? TEXT_BOLD : TEXT_REGULAR);
            if (it->value[0]) {
                int vw = measure_text(it->value, TEXT_REGULAR);
                int vx = BOX_X + BOX_W - 32 - vw;
                if (vx < BOX_X + 300) vx = BOX_X + 300;
                draw_text_ex(vx, y + 6, it->value, BOX_X + BOX_W - 28 - vx,
                             selected ? 160 : 175, selected ? 245 : 205, selected ? 255 : 185,
                             TEXT_REGULAR);
            }
        }
    }

    /* Footer: status message or navigation hints (MENU-6). */
    if (ov.status_msg[0]) {
        draw_text_ex(BOX_X + 24, BOX_Y + BOX_H - FOOTER_H + 15, ov.status_msg,
                     BOX_W - 48, 255, 225, 120, TEXT_SMALL);
    } else if (pv.is_text) {
        draw_text_ex(BOX_X + 24, BOX_Y + BOX_H - FOOTER_H + 15,
                     "Up/Down: Scroll   B/Esc: Back   Start/F12: Close",
                     BOX_W - 48, 178, 204, 184, TEXT_SMALL);
    } else {
        draw_text_ex(BOX_X + 24, BOX_Y + BOX_H - FOOTER_H + 15,
                     "D-Pad/Arrows: Move   A/Enter: Select   B/Esc: Back",
                     BOX_W - 48, 178, 204, 184, TEXT_SMALL);
    }
}

static void render_all(const ef_overlay_stats *stats)
{
    memset(ov.pixels, 0, sizeof(ov.pixels));

    if (ov.show_fps) {
        char label[64];
        snprintf(label, sizeof(label), "SDL FPS %d   CHANGED FPS %d",
                 ov.last_present_fps, ov.last_changed_fps);
        fill_rect_alpha(16, 16, 360, 34, 0, 0, 0, 210);
        draw_text_ex(28, 24, label, 336, 255, 255, 255, TEXT_MONO);
    }

    if (ov.visible)
        render_menu();
    else if (stats->help_lb || stats->help_rb)
        render_help_hud(stats);
}

int ef_overlay_update(const ef_overlay_stats *stats, int *active)
{
    int help_active = !ov.visible && (stats->help_lb || stats->help_rb);
    int draw = ov.show_fps || ov.visible || help_active;
    *active = draw;
    ov.last_stats = *stats;

    if (!draw) {
        ov.had_active = 0;
        ov.last_help_lb = 0;
        ov.last_help_rb = 0;
        return 0;
    }

    Uint64 now = SDL_GetTicksNS();
    Uint64 oldest = now > SDL_NS_PER_SECOND ? now - SDL_NS_PER_SECOND : 0;
    ring_push(&ov.presents, now);
    ring_prune(&ov.presents, oldest);
    if (stats->frame_changed)
        ring_push(&ov.changes, now);
    ring_prune(&ov.changes, oldest);

    int need_render = ov.dirty || !ov.had_active ||
                      stats->help_lb != ov.last_help_lb ||
                      stats->help_rb != ov.last_help_rb;
    if (!need_render && (ov.presents.count != ov.last_present_fps ||
                         ov.changes.count != ov.last_changed_fps)) {
        if (now - ov.last_fps_draw_ns >= SDL_NS_PER_SECOND / 4u)
            need_render = 1;
    }
    if (!need_render && ov.visible && ov.depth > 0 &&
        ov.stack[ov.depth - 1].page == PAGE_SYSTEM) {
        if (now - ov.last_fps_draw_ns >= SDL_NS_PER_SECOND / 4u)
            need_render = 1;
    }

    if (!need_render)
        return 0;

    ov.last_present_fps = ov.presents.count;
    ov.last_changed_fps = ov.changes.count;
    ov.last_fps_draw_ns = now;
    ov.last_help_lb = stats->help_lb;
    ov.last_help_rb = stats->help_rb;
    ov.dirty = 0;
    ov.had_active = 1;
    render_all(stats);
    return 1;
}

const uint32_t *ef_overlay_pixels(void)
{
    return ov.pixels;
}
