/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* The window of ef2000-modern: the captured flight scene through OpenGL,
 * and the game's own screen whenever there is none. */

#include "video_gl.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_icon.h"
#include "decomp_sdl.h"
#include "decomp_startup.h"
#include "decomp_video.h"
#include "gl_api.h"
#include "gamepad.h"
#include "overlay.h"
#include "scene_capture.h"
#include "scene_gl.h"
#include "settings.h"
#include "startup_report.h"
#include "user_dirs.h"
#include "view.h"
#ifdef EF_MODERN_OPENXR
#include "vr.h"
#endif

#ifndef EF2000_MODERN_VERSION
#define EF2000_MODERN_VERSION "0.0.0-dev"
#endif

#define FRAME_NS        (SDL_NS_PER_SECOND / 60u)
#define HEADSET_POLL_NS 500000u
#define UNITS_PER_METRE (1.0f / 4.8768f) /* one unit is 16 feet */
#define MENU_DISTANCE   2.0f /* metres */
#define MENU_WIDTH      0.7f /* tangent of half the angle it fills */

ef_video_gl_options ef_video_gl = { .samples = 4, .eye_distance = -1.0f,
                                     .overlay_frame_border = 12 };

static struct {
    SDL_Window *window;
    SDL_GLContext context;
    uint64_t serial;
    unsigned width, height; /* the game's screen */
    SDL_FRect screen;       /* where the window shows it, in window pixels */
    int menu;               /* that screen is all there is to see */
    int swallow_alt_g;
    int swallow_ctrl_r;
    uint32_t vga_hash;
    int had_vga;
    ef_settings settings;
    uint8_t rgb[EF_DECOMP_CAPTURE_MAX];
} video;

static void apply_audio_setting(void)
{
    int mute = video.settings.now[EF_SET_MUTE];
    int vol = video.settings.now[EF_SET_VOLUME];
    ef_decomp_sdl_set_audio_gain(mute ? 0.0f : (float)vol / 100.0f);
}

static void on_menu_setting(enum ef_setting key, int value)
{
    switch (key) {
    case EF_SET_FULLSCREEN:
        ef_video_gl.fullscreen = value;
        if (video.window)
            SDL_SetWindowFullscreen(video.window, value != 0);
        break;
    case EF_SET_RENDERER:
        ef_video_gl.software = !value;
        ef_scene_enable(value != 0);
        fprintf(stderr, "renderer: switched to %s\n",
                ef_video_gl.software ? "original" : "OpenGL");
        break;
    case EF_SET_ASPECT:
        ef_video_gl.aspect = (enum ef_aspect_mode)value;
        break;
    case EF_SET_SMOOTH_SCALING:
        ef_video_gl.smooth_scaling = value;
        ef_scene_gl_set_smooth_screen(value);
        break;
    case EF_SET_VSYNC:
        ef_video_gl.vsync = value;
        SDL_GL_SetSwapInterval(value && ef_video_gl.mode != EF_VIEW_HEADSET ? 1 : 0);
        break;
    case EF_SET_SHOW_FPS:
        ef_video_gl.show_fps = value;
        ef_overlay_set_show_fps(value);
        break;
    case EF_SET_VOLUME:
    case EF_SET_MUTE:
        apply_audio_setting();
        break;
    case EF_SET_PAD_PROFILE:
        ef_video_gl.gamepad_raw = !value;
        ef_gamepad_set_flight_profile(value);
        break;
    case EF_SET_PAD_SENSITIVITY:
        ef_gamepad_set_sensitivity(value);
        break;
    case EF_SET_PAD_HELP:
        ef_gamepad_set_help_hud(value);
        break;
    case EF_SET_PAD_MOUSE_SPEED:
        ef_gamepad_set_mouse_speed(value);
        break;
    default:
        break;
    }
}

static void on_menu_recenter(void)
{
#ifdef EF_MODERN_OPENXR
    if (ef_video_gl.mode == EF_VIEW_HEADSET)
        ef_vr_recentre();
#endif
}

static int create_window(unsigned width, unsigned height, int es, int samples)
{
    SDL_GL_ResetAttributes();
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        es ? SDL_GL_CONTEXT_PROFILE_ES : SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, es ? 2 : 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, es ? 0 : 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples > 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
    video.window = SDL_CreateWindow("EF2000", (int)width, (int)height,
                                    SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);
    if (!video.window) {
        fprintf(stderr, "ef2000-modern: no OpenGL%s window (%s)\n",
                es ? " ES 2.0" : " 3.3", SDL_GetError());
        return 0;
    }
    video.context = SDL_GL_CreateContext(video.window);
    if (video.context && ef_gl_load(es) && ef_scene_gl_init())
        return 1;
    fprintf(stderr, "ef2000-modern: no OpenGL%s (%s)\n", es ? " ES 2.0" : " 3.3", SDL_GetError());
    if (video.context)
        SDL_GL_DestroyContext(video.context);
    SDL_DestroyWindow(video.window);
    video.context = NULL;
    video.window = NULL;
    return 0;
}

/* Alt+G switches between OpenGL and the original renderer (KEY-11, GFX-4),
 * Ctrl+R recenters the headset view while VR is active (KEY-11, VR-5, VR-16).
 * F12 toggles the host overlay and F11 / Alt+Enter toggles fullscreen.
 * F10 (padlock) and Shift+F12 (screenshot) always belong to EF2000. */
static bool SDLCALL filter_event(void *data, SDL_Event *event)
{
    (void)data;
    if (event->type == SDL_EVENT_KEY_DOWN || event->type == SDL_EVENT_KEY_UP) {
        int down = event->type == SDL_EVENT_KEY_DOWN;
        int repeat = event->key.repeat != 0;
        SDL_Scancode scan = event->key.scancode;
        int alt = (event->key.mod & SDL_KMOD_ALT) != 0;
        int ctrl = (event->key.mod & SDL_KMOD_CTRL) != 0;

        if (scan == SDL_SCANCODE_G && ((down && alt && !ctrl) || (!down && video.swallow_alt_g))) {
            video.swallow_alt_g = down;
            if (down && !repeat) {
                int gl_on = ef_video_gl.software ? 1 : 0;
                ef_settings_set(&video.settings, EF_SET_RENDERER, gl_on);
                ef_settings_save(&video.settings);
                on_menu_setting(EF_SET_RENDERER, gl_on);
            }
            return false;
        }
        if (scan == SDL_SCANCODE_R &&
            ((down && ctrl && !alt && ef_video_gl.mode == EF_VIEW_HEADSET) ||
             (!down && video.swallow_ctrl_r))) {
            video.swallow_ctrl_r = down;
#ifdef EF_MODERN_OPENXR
            if (down && !repeat && ef_video_gl.mode == EF_VIEW_HEADSET)
                ef_vr_recentre();
#endif
            return false;
        }
    }
    return ef_overlay_filter_event(video.window, event) != 0;
}

SDL_Window *ef_video_open(unsigned width, unsigned height)
{
    /* The headset's pictures have their own multisampling. */
    int samples = ef_video_gl.mode == EF_VIEW_HEADSET ? 0 : ef_video_gl.samples;
    int es = ef_video_gl.gles, attempt;

    /* INT-1, INT-2, INT-3, SDL3-6: metadata is set in main() before SDL_Init. */
    SDL_SetHint(SDL_HINT_APP_NAME, "EF2000");

    if (ef_video_gl.width > 0 && ef_video_gl.height > 0) {
        width = (unsigned)ef_video_gl.width;
        height = (unsigned)ef_video_gl.height;
    }

    /* The other version, then no multisampling, before giving up. */
    for (attempt = 0; attempt < 4 && !video.window; ++attempt)
        create_window(width, height, attempt & 1 ? !es : es,
                      attempt < 2 ? samples : 0);
    if (!video.window)
        return NULL;
    /* Load persistent settings and apply CLI overrides for this run only. */
    {
        char cfg_path[4096];
        const char *cfg_dir = ef_video_gl.no_save ? NULL : user_dir(USER_CONFIG);
        if (cfg_dir && snprintf(cfg_path, sizeof(cfg_path), "%s/config", cfg_dir) < (int)sizeof(cfg_path))
            ef_settings_load(&video.settings, cfg_path);
        else
            ef_settings_load(&video.settings, NULL);

        if (ef_video_gl.cli_overrides & (1u << EF_SET_FULLSCREEN))
            ef_settings_override(&video.settings, EF_SET_FULLSCREEN, ef_video_gl.fullscreen);
        if (ef_video_gl.cli_overrides & (1u << EF_SET_RENDERER))
            ef_settings_override(&video.settings, EF_SET_RENDERER, !ef_video_gl.software);
        if (ef_video_gl.cli_overrides & (1u << EF_SET_ASPECT))
            ef_settings_override(&video.settings, EF_SET_ASPECT, (int)ef_video_gl.aspect);
        if (ef_video_gl.cli_overrides & (1u << EF_SET_SMOOTH_SCALING))
            ef_settings_override(&video.settings, EF_SET_SMOOTH_SCALING, ef_video_gl.smooth_scaling);
        if (ef_video_gl.cli_overrides & (1u << EF_SET_VSYNC))
            ef_settings_override(&video.settings, EF_SET_VSYNC, ef_video_gl.vsync);
        if (ef_video_gl.cli_overrides & (1u << EF_SET_SHOW_FPS))
            ef_settings_override(&video.settings, EF_SET_SHOW_FPS, ef_video_gl.show_fps);
        if (ef_video_gl.cli_overrides & (1u << EF_SET_MUTE))
            ef_settings_override(&video.settings, EF_SET_MUTE, ef_video_gl.mute);
        if (ef_video_gl.cli_overrides & (1u << EF_SET_PAD_PROFILE))
            ef_settings_override(&video.settings, EF_SET_PAD_PROFILE, !ef_video_gl.gamepad_raw);

        ef_video_gl.fullscreen     = video.settings.now[EF_SET_FULLSCREEN];
        ef_video_gl.software       = !video.settings.now[EF_SET_RENDERER];
        ef_video_gl.aspect         = (enum ef_aspect_mode)video.settings.now[EF_SET_ASPECT];
        ef_video_gl.smooth_scaling = video.settings.now[EF_SET_SMOOTH_SCALING];
        ef_video_gl.vsync          = video.settings.now[EF_SET_VSYNC];
        ef_video_gl.show_fps       = video.settings.now[EF_SET_SHOW_FPS];
        ef_video_gl.gamepad_raw    = !video.settings.now[EF_SET_PAD_PROFILE];
    }

    app_icon_set(video.window);
    /* VR-8: while a headset session runs, xrWaitFrame sets the pace and vsync is off. */
    SDL_GL_SetSwapInterval(ef_video_gl.vsync && ef_video_gl.mode != EF_VIEW_HEADSET ? 1 : 0);
    report_video(video.window);
    ef_scene_gl_set_smooth_screen(ef_video_gl.smooth_scaling);
    apply_audio_setting();
    {
        ef_overlay_options opts = {
            .settings = &video.settings,
            .show_fps = ef_video_gl.show_fps,
            .fullscreen = ef_video_gl.fullscreen,
#ifdef EF_MODERN_OPENXR
            .has_openxr = 1,
#else
            .has_openxr = 0,
#endif
            .frame_border = ef_video_gl.overlay_frame_border,
            .frame_bmp = ef_video_gl.overlay_frame_bmp,
            .font_bmp = ef_video_gl.overlay_font_bmp,
            .symbols_bmp = ef_video_gl.overlay_symbols_bmp,
            .skin_dir = ef_video_gl.overlay_skin_dir,
            .on_setting = on_menu_setting,
            .on_recenter = on_menu_recenter,
            .on_quit = NULL
        };
        ef_overlay_init(video.window, &opts);
    }
    {
        ef_gamepad_options gopts = {
            .flight_profile = !ef_video_gl.gamepad_raw,
            .trace = ef_video_gl.trace_joystick,
            .sensitivity = video.settings.now[EF_SET_PAD_SENSITIVITY],
            .help_hud = video.settings.now[EF_SET_PAD_HELP],
            .mouse_speed = video.settings.now[EF_SET_PAD_MOUSE_SPEED],
            .axis_count = ef_video_gl.joystick_axis_count ? ef_video_gl.joystick_axis_count : 4
        };
        for (int i = 0; i < 4; ++i) {
            if (ef_video_gl.joystick_axis_count) {
                gopts.axes[i].index = ef_video_gl.joystick_axis_index[i];
                gopts.axes[i].direction = ef_video_gl.joystick_axis_dir[i];
            } else {
                gopts.axes[i].index = (unsigned)i;
                gopts.axes[i].direction = 1;
            }
        }
        ef_gamepad_attach(video.window, &gopts);
    }
    ef_decomp_sdl_set_pause_hook(ef_overlay_visible);
    SDL_SetEventFilter(filter_event, NULL);
    ef_scene_enable(!ef_video_gl.software);
    if (ef_video_gl.mode == EF_VIEW_HEADSET) {
        /* PAD-6 / VR-14: allow gamepad input when the headset has focus. */
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        SDL_GL_MakeCurrent(video.window, video.context);
#ifdef EF_MODERN_OPENXR
        if (!ef_vr_open(ef_video_gl.samples)) {
            fputs("ef2000-modern: --vr failed to start OpenXR session; exiting\n", stderr);
            ef_video_close();
            exit(1);
        }
#else
        fputs("ef2000-modern: --vr requested, but built without OpenXR\n", stderr);
        ef_video_close();
        exit(1);
#endif
    }
    return video.window;
}

/* Where the game's screen lies in front of its camera. */
static ef_layer_rect screen_rect(const ef_scene_frame *frame)
{
    /* Pixel centres: the game's pixel n covers n .. n + 1 here. */
    float x = frame->centre_x + 0.5f, y = frame->centre_y + 0.5f;
    ef_layer_rect rect = { -x / frame->focal_x, ((float)frame->width - x) / frame->focal_x,
                           -y / frame->focal_y, ((float)frame->height - y) / frame->focal_y, 0 };
    return rect;
}

/* A view of WIDTH x HEIGHT pixels around RECT that shows all of it with the
 * proportions of the WIDE x HIGH screen it stands for. */
static ef_eye fit_eye(const ef_layer_rect *rect, float wide, float high, int width, int height)
{
    float scale = fminf((float)width / wide, (float)height / high);
    float x = (rect->left + rect->right) / 2, y = (rect->top + rect->bottom) / 2;
    float half_x = (rect->right - rect->left) / 2 * (float)width / (wide * scale);
    float half_y = (rect->bottom - rect->top) / 2 * (float)height / (high * scale);
    ef_eye eye = { .left = x - half_x, .right = x + half_x, .top = y - half_y,
                   .bottom = y + half_y };

    memcpy(eye.from_seat, ef_unturned, sizeof(eye.from_seat));
    return eye;
}

/* Ask the game for what the eyes need to see. */
static void request_view(const ef_eye *eyes, int count)
{
    ef_scene_view view = { .wide = 1 };
    float seat_from_eye[2][9], seat_from_head[9];

    ef_matrix_transpose(eyes[0].from_seat, seat_from_eye[0]);
    ef_matrix_transpose(eyes[count - 1].from_seat, seat_from_eye[1]);
    ef_matrix_midway(seat_from_eye[0], seat_from_eye[1], seat_from_head);
    ef_matrix_transpose(seat_from_head, view.head);
    ef_view_reach(eyes, count, view.head, &view.tan_x, &view.tan_y);
    ef_scene_set_view(&view);
}

/* What the window or an eye shows, into the current viewport. */
static void draw_view(const ef_scene_frame *frame, const ef_eye *eye)
{
    float matrix[16];

    gl.ClearColor(0, 0, 0, 1);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    if (frame) {
        ef_layer_rect rect = screen_rect(frame);

        if (frame->has_sky) {
            float seat_from_eye[9], world_from_eye[9];
            ef_matrix_transpose(eye->from_seat, seat_from_eye);
            ef_matrix_multiply(frame->world_from_seat, seat_from_eye, world_from_eye);
            ef_scene_gl_draw_sky(world_from_eye, eye->left, eye->right, eye->top, eye->bottom);
        }
        {
            float seat_from_head[9], world_from_head[9];
            ef_matrix_transpose(frame->head, seat_from_head);
            ef_matrix_multiply(frame->world_from_seat, seat_from_head, world_from_head);
            ef_eye_world_matrix(eye, frame->head, UNITS_PER_METRE, matrix);
            ef_scene_gl_draw_world(matrix, world_from_head);
        }
        rect.distance = ef_video_gl.overlay_distance;
        ef_eye_layer_matrix(eye, &rect, matrix);
        ef_scene_gl_draw_layer(EF_GL_OVERLAY, matrix);
    } else if (video.menu) {
        ef_layer_rect rect = { -MENU_WIDTH, MENU_WIDTH, -MENU_WIDTH * 0.75f, MENU_WIDTH * 0.75f,
                               ef_video_gl.mode == EF_VIEW_FLAT ? 0 : MENU_DISTANCE };
        if (ef_video_gl.mode == EF_VIEW_FLAT && ef_video_gl.aspect == EF_ASPECT_NATIVE &&
            video.width > 0 && video.height > 0) {
            rect.top = -MENU_WIDTH * (float)video.height / (float)video.width;
            rect.bottom = -rect.top;
        }
        ef_eye_layer_matrix(eye, &rect, matrix);
        ef_scene_gl_draw_layer(EF_GL_SCREEN, matrix);
    }
}

/* The whole picture without a headset: one eye or two side by side. */
static void draw_window(const ef_scene_frame *frame, int width, int height)
{
    static const ef_layer_rect menu = { -MENU_WIDTH, MENU_WIDTH, -MENU_WIDTH * 0.75f,
                                        MENU_WIDTH * 0.75f, 0 };
    ef_layer_rect rect = frame ? screen_rect(frame) : menu;
    int count = ef_video_gl.mode == EF_VIEW_STEREO ? 2 : 1, i, k;
    int part = width / count;
    float wide = (float)(video.width ? video.width : 320u);
    float high = (float)(video.height ? video.height : 200u), scale;
    float seat_from_head[9];
    ef_eye eyes[2];

    if (!frame && count == 1 && ef_video_gl.aspect == EF_ASPECT_4_3) {
        /* 320x200 / 640x400 fill a 4:3 CRT frame. */
        wide = 4.0f;
        high = 3.0f;
    } else if (!frame && count == 1 && ef_video_gl.aspect == EF_ASPECT_STRETCH) {
        rect.top = -MENU_WIDTH * (float)height / (float)part;
        rect.bottom = -rect.top;
        wide = (float)part;
        high = (float)height;
    }

    eyes[0] = fit_eye(&rect, wide, high, part, height);
    if (ef_video_gl.field_of_view > 0) {
        float reach = tanf(ef_video_gl.field_of_view * (3.14159265f / 360.0f));
        eyes[0].left = -reach;
        eyes[0].right = reach;
        eyes[0].bottom = reach * (float)height / (float)part;
        eyes[0].top = -eyes[0].bottom;
    }
    ef_matrix_from_angles(ef_video_gl.yaw, ef_video_gl.pitch, ef_video_gl.roll, seat_from_head);
    ef_matrix_transpose(seat_from_head, eyes[0].from_seat);
    if (frame)
        memcpy(eyes[0].position, ef_video_gl.position, sizeof(eyes[0].position));
    eyes[1] = eyes[0];
    for (i = 0; i < count; ++i)
        for (k = 0; k < 3 && count == 2; ++k)
            eyes[i].position[k] += seat_from_head[3 * k] * ((float)i - 0.5f) *
                (ef_video_gl.eye_distance < 0 ? 0.064f : ef_video_gl.eye_distance);
    request_view(eyes, count);
    for (i = 0; i < count; ++i) {
        gl.Viewport(i * part, 0, part, height);
        gl.Enable(GL_SCISSOR_TEST);
        gl.Scissor(i * part, 0, part, height);
        draw_view(frame, &eyes[i]);
        gl.Disable(GL_SCISSOR_TEST);
    }
    scale = fminf((float)part / wide, (float)height / high);
    video.screen.w = wide * scale;
    video.screen.h = high * scale;
    video.screen.x = ((float)part - video.screen.w) / 2;
    video.screen.y = ((float)height - video.screen.h) / 2;
    if (count == 2) { /* the mouse has the whole window */
        video.screen.x = video.screen.y = 0;
        video.screen.w = (float)width;
        video.screen.h = (float)height;
    }
}

#ifdef EF_MODERN_OPENXR
/* 0 while the headset is not in use. */
static int draw_headset(const ef_scene_frame *frame, int width, int height)
{
    ef_eye eyes[2];
    enum ef_vr_step step = ef_vr_begin(eyes);
    int i, k;

    if (step != EF_VR_RENDER)
        return step == EF_VR_SKIP;
    if (ef_video_gl.eye_distance >= 0)
        for (k = 0; k < 3; ++k) {
            float middle = (eyes[0].position[k] + eyes[1].position[k]) / 2;
            for (i = 0; i < 2; ++i) /* along the eye's own right axis */
                eyes[i].position[k] = middle + eyes[i].from_seat[k] * ((float)i - 0.5f) *
                                      ef_video_gl.eye_distance;
        }
    request_view(eyes, 2);
    for (i = 0; i < 2; ++i) {
        ef_vr_begin_eye(i);
        draw_view(frame, &eyes[i]);
        ef_vr_end_eye(i);
    }
    ef_vr_end();
    ef_vr_mirror(width, height);
    video.screen.x = video.screen.y = 0;
    video.screen.w = (float)width;
    video.screen.h = (float)height;
    return 1;
}
#endif

Uint64 ef_video_draw(void)
{
    uint64_t serial;
    const ef_scene_frame *frame = ef_scene_current(&serial);
    int width, height, drawn = 0, changed = 0, overlay_active = 0;
#ifdef EF_MODERN_OPENXR
    Uint64 start = SDL_GetTicksNS();

    if (ef_video_gl.mode == EF_VIEW_HEADSET && ef_vr_waiting())
        return HEADSET_POLL_NS;
#endif

    SDL_GetWindowSizeInPixels(video.window, &width, &height);
    if (frame) {
        ef_scene_gl_palette(ef_decomp_vga_palette());
        if (serial != video.serial) {
            video.serial = serial;
            ef_scene_gl_frame(frame);
            changed = 1;
        }
        video.width = frame->width;
        video.height = frame->height;
    } else {
        video.menu = ef_decomp_capture_vga(video.rgb, &video.width, &video.height) != 0;
        if (video.menu) {
            size_t bytes = (size_t)video.width * video.height * 3u;
            uint32_t hash = 2166136261u;
            for (size_t i = 0; i < bytes; i += 4u)
                hash = (hash ^ video.rgb[i]) * 16777619u;
            if (!video.had_vga || hash != video.vga_hash) {
                video.had_vga = 1;
                video.vga_hash = hash;
                changed = 1;
            }
            ef_scene_gl_screen(video.rgb, video.width, video.height);
        }
    }
#ifdef EF_MODERN_OPENXR
    if (ef_video_gl.mode == EF_VIEW_HEADSET) {
        drawn = draw_headset(frame, width, height);
        if (ef_vr_exit_requested()) {
            fprintf(stderr, "ef2000-modern: headset session ended; continuing in window\n");
            SDL_GL_MakeCurrent(video.window, video.context);
            ef_vr_close();
            ef_video_gl.mode = EF_VIEW_FLAT;
            SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
            SDL_GL_SetSwapInterval(ef_video_gl.vsync ? 1 : 0);
        }
    }
#endif
    if (!drawn)
        draw_window(frame, width, height);
    ef_gamepad_set_video_size(video.width, video.height);
    {
        int help_lb = 0, help_rb = 0;
        ef_gamepad_help_layer(&help_lb, &help_rb);
        ef_overlay_stats stats = {
            .video_width = video.width,
            .video_height = video.height,
            .software = ef_video_gl.software,
            .view_mode = (int)ef_video_gl.mode,
            .in_flight = ef_scene_in_flight(),
            .frame_changed = changed,
            .gamepad_active = ef_gamepad_flight_active(),
            .throttle_percent = ef_gamepad_throttle_percent(),
            .afterburner = ef_gamepad_afterburner_active(),
            .gamepad_name = ef_gamepad_device_name(),
            .gamepad_style = (int)ef_gamepad_style(),
            .help_lb = help_lb,
            .help_rb = help_rb
        };
        if (ef_overlay_update(&stats, &overlay_active))
            ef_scene_gl_host_overlay(ef_overlay_pixels(), EF_OVERLAY_WIDTH, EF_OVERLAY_HEIGHT);
        if (overlay_active) {
            gl.Viewport(0, 0, width, height);
            ef_scene_gl_draw_host_overlay(width, height, EF_OVERLAY_WIDTH, EF_OVERLAY_HEIGHT);
        }
    }
    SDL_GL_SwapWindow(video.window);
#ifdef EF_MODERN_OPENXR
    /* The headset sets the pace, but leave the game half of the time. */
    if (ef_video_gl.mode == EF_VIEW_HEADSET && drawn)
        return SDL_max(HEADSET_POLL_NS, 2u * (SDL_GetTicksNS() - start));
#endif
    return FRAME_NS;
}

void ef_video_convert_mouse(SDL_Event *event)
{
    float *x = event->type == SDL_EVENT_MOUSE_MOTION ? &event->motion.x : &event->button.x;
    float *y = event->type == SDL_EVENT_MOUSE_MOTION ? &event->motion.y : &event->button.y;
    float density = SDL_GetWindowPixelDensity(video.window);

    if (video.screen.w <= 0 || video.screen.h <= 0 || density <= 0)
        return;
    *x = (*x * density - video.screen.x) * (float)video.width / video.screen.w;
    *y = (*y * density - video.screen.y) * (float)video.height / video.screen.h;
    *x = fminf(fmaxf(*x, 0), (float)video.width - 1);
    *y = fminf(fmaxf(*y, 0), (float)video.height - 1);
}

void ef_video_close(void)
{
    ef_decomp_sdl_set_pause_hook(NULL);
    ef_gamepad_close();
    ef_overlay_close();
    ef_settings_free(&video.settings);
#ifdef EF_MODERN_OPENXR
    if (ef_video_gl.mode == EF_VIEW_HEADSET) {
        SDL_GL_MakeCurrent(video.window, video.context);
        ef_vr_close();
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
    }
#endif
    SDL_GL_DestroyContext(video.context);
    SDL_DestroyWindow(video.window);
    video.context = NULL;
    video.window = NULL;
}
