/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* SDL3 window for the native decomp build: shows the virtual VGA/VESA
 * screen, keeps virtual time no faster than real time, and feeds the
 * keyboard (as PC set-1 scancodes for the game's IRQ 1 handler) and the
 * mouse (to the virtual INT 33h driver). */

#include "decomp_sdl.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

#include "decomp_startup.h"
#include "decomp_video.h"
#include "ef_native_audio.h"

/* Fall behind real time by more than this and the clock is resynced
 * rather than catching up in a burst. */
#define SDL_FRONT_MAX_LAG_NS (SDL_NS_PER_SECOND / 4u)

static struct {
    SDL_Window *window;
    SDL_AudioStream *audio;
    SDL_Joystick *stick;
    int stick_index, stick_axes;
    Uint64 start_ns, next_frame_ns, next_audio_ns;
    uint64_t start_virtual_us;
    float mouse_x, mouse_y;
    uint32_t buttons;
    void (*on_quit)(void *);
    void *quit_data;
    int (*joy_hook)(int16_t axes[4], uint8_t *buttons);
    int (*joy_init_hook)(int index);
    int (*pause_hook)(void);
    float audio_gain;
    int audio_gain_set;
} front;

/* SDL scancode (USB HID usage) to PC set-1 make code; extended keys get
 * an E0 prefix. -1: not a key the PC keyboard has. */
static int pc_scancode(SDL_Scancode scan, int *extended)
{
    static const uint8_t letters[26] = {
        0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
        0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c };
    /* Return, Escape, Backspace, Tab, Space, - = [ ] \ (non-US #) ; ' ` , . / CapsLock */
    static const uint8_t signs[18] = {
        0x1c, 0x01, 0x0e, 0x0f, 0x39, 0x0c, 0x0d, 0x1a, 0x1b, 0x2b, 0x2b, 0x27,
        0x28, 0x29, 0x33, 0x34, 0x35, 0x3a };
    /* Insert Home PageUp Delete End PageDown Right Left Down Up */
    static const uint8_t navigation[10] = {
        0x52, 0x47, 0x49, 0x53, 0x4f, 0x51, 0x4d, 0x4b, 0x50, 0x48 };
    /* Keypad 1-9, 0, . */
    static const uint8_t keypad[11] = {
        0x4f, 0x50, 0x51, 0x4b, 0x4c, 0x4d, 0x47, 0x48, 0x49, 0x52, 0x53 };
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
        return navigation[scan - SDL_SCANCODE_INSERT];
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

static void key_event(const SDL_KeyboardEvent *key)
{
    int extended, code;
    if (key->repeat)
        return; /* the game tracks held keys itself */
    code = pc_scancode(key->scancode, &extended);
    if (code < 0)
        return;
    if (extended)
        ef_decomp_key_scan(0xe0u);
    ef_decomp_key_scan((uint8_t)(code | (key->down ? 0 : 0x80)));
}

static void update_mouse(void)
{
    ef_decomp_set_mouse((int32_t)front.mouse_x, (int32_t)front.mouse_y, front.buttons);
}

static void sample_joystick(void)
{
    int16_t axes[4] = {0};
    uint8_t buttons = 0;
    if (front.joy_hook && front.joy_hook(axes, &buttons) >= 0) {
        ef_decomp_set_joystick(axes, buttons);
        return;
    }
    if (front.stick && SDL_GetKeyboardFocus() == front.window) {
        for (int i = 0; i < front.stick_axes; ++i)
            axes[i] = SDL_GetJoystickAxis(front.stick, i);
        for (int i = 0; i < 4; ++i)
            if (SDL_GetJoystickButton(front.stick, i))
                buttons |= 1u << i;
    }
    /* Leave a centered stick on disconnect or focus loss so the game
     * cannot retain the previous turn or a held trigger. */
    ef_decomp_set_joystick(axes, buttons);
}

static void connect_joystick(void)
{
    int count = 0;
    SDL_JoystickID *ids = SDL_GetJoysticks(&count);
    for (int i = 0; i < count; ++i) {
        if (front.stick_index >= 0 && front.stick_index != i)
            continue;
        SDL_Joystick *stick = SDL_OpenJoystick(ids[i]);
        if (!stick)
            continue;
        int axes = SDL_GetNumJoystickAxes(stick);
        if (axes >= 2) {
            front.stick = stick;
            front.stick_axes = axes > 4 ? 4 : axes;
            fprintf(stderr, "ef2000-decomp: joystick %d (%s), %d axes\n",
                    i, SDL_GetJoystickName(stick), front.stick_axes);
            break;
        }
        SDL_CloseJoystick(stick);
    }
    SDL_free(ids);
}

void ef_decomp_sdl_set_joystick_hook(int (*hook)(int16_t axes[4], uint8_t *buttons))
{
    front.joy_hook = hook;
}

void ef_decomp_sdl_set_joystick_init_hook(int (*hook)(int index))
{
    front.joy_init_hook = hook;
}

void ef_decomp_sdl_set_pause_hook(int (*hook)(void))
{
    front.pause_hook = hook;
}

void ef_decomp_sdl_set_audio_gain(float gain)
{
    if (gain < 0.0f)
        gain = 0.0f;
    if (gain > 1.0f)
        gain = 1.0f;
    front.audio_gain = gain;
    front.audio_gain_set = 1;
    if (front.audio)
        SDL_SetAudioStreamGain(front.audio, gain);
}

void ef_decomp_sdl_get_mouse(float *x, float *y, uint32_t *buttons)
{
    if (x)
        *x = front.mouse_x;
    if (y)
        *y = front.mouse_y;
    if (buttons)
        *buttons = front.buttons;
}

void ef_decomp_sdl_set_mouse(float x, float y, uint32_t buttons)
{
    front.mouse_x = x;
    front.mouse_y = y;
    front.buttons = buttons & 3u;
    update_mouse();
}

int ef_decomp_sdl_joystick(int index)
{
    if (front.joy_init_hook) {
        int handled = front.joy_init_hook(index);
        if (handled >= 0) {
            front.stick_axes = handled;
            return handled;
        }
    }
    if (!SDL_InitSubSystem(SDL_INIT_JOYSTICK)) {
        fprintf(stderr, "ef2000-decomp: joystick unavailable (%s)\n", SDL_GetError());
        return 0;
    }
    front.stick_index = index;
    connect_joystick();
    if (front.stick)
        sample_joystick();
    else if (index >= 0)
        fprintf(stderr, "ef2000-decomp: joystick %d unavailable, using keyboard\n", index);
    return front.stick_axes;
}

static void pump_events(void)
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            if (front.on_quit)
                front.on_quit(front.quit_data);
            exit(0);
        case SDL_EVENT_JOYSTICK_REMOVED:
            if (front.stick && event.jdevice.which == SDL_GetJoystickID(front.stick)) {
                SDL_CloseJoystick(front.stick);
                front.stick = NULL;
            }
            break;
        case SDL_EVENT_JOYSTICK_ADDED:
            if (front.stick_axes && !front.stick)
                connect_joystick();
            break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            key_event(&event.key);
            break;
        case SDL_EVENT_MOUSE_MOTION:
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            ef_video_convert_mouse(&event);
            if (event.type == SDL_EVENT_MOUSE_MOTION) {
                front.mouse_x = event.motion.x;
                front.mouse_y = event.motion.y;
            } else {
                uint32_t bit = event.button.button == SDL_BUTTON_LEFT ? 1u :
                               event.button.button == SDL_BUTTON_RIGHT ? 2u : 0u;
                front.mouse_x = event.button.x;
                front.mouse_y = event.button.y;
                front.buttons = event.button.down ? front.buttons | bit
                                                  : front.buttons & ~bit;
            }
            update_mouse();
            break;
        default:
            break;
        }
    }
}

int ef_decomp_sdl_audio(void)
{
    SDL_AudioSpec format = {SDL_AUDIO_S16, 2, EF_AUDIO_RATE};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        front.audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                                 &format, NULL, NULL);
    if (!front.audio || !SDL_ResumeAudioStreamDevice(front.audio)) {
        fprintf(stderr, "ef2000-decomp: audio unavailable (%s), continuing silently\n",
                SDL_GetError());
        if (front.audio)
            SDL_DestroyAudioStream(front.audio);
        front.audio = NULL;
        return 0;
    }
    if (front.audio_gain_set)
        SDL_SetAudioStreamGain(front.audio, front.audio_gain);
    ef_decomp_enable_audio(1);
    return 1;
}

/* The mixer follows guest pointers and fires game callbacks. Run it on
 * the simulation thread and give SDL only the resulting PCM. Keep up
 * to three blocks queued to cover scheduling jitter at 60 Hz. */
static void pump_audio(Uint64 now)
{
    int16_t block[EF_AUDIO_SAMPLES];
    const Uint64 duration = (Uint64)EF_AUDIO_FRAMES * SDL_NS_PER_SECOND / EF_AUDIO_RATE;
    int queued = SDL_GetAudioStreamQueued(front.audio);
    /* If the device stops draining, still advance samples on the clock.
     * The opening sequence waits for its completion callback. */
    if (queued < 0 || queued >= 3 * (int)sizeof(block)) {
        if (now >= front.next_audio_ns) {
            ef_decomp_audio_block(block);
            front.next_audio_ns = now + duration;
        }
        return;
    }
    for (; queued < 3 * (int)sizeof(block); queued += (int)sizeof(block)) {
        if (!ef_decomp_audio_block(block))
            break;
        front.next_audio_ns = now + 3 * duration;
        if (!SDL_PutAudioStreamData(front.audio, block, sizeof(block))) {
            fprintf(stderr, "ef2000-decomp: audio write failed (%s)\n", SDL_GetError());
            break;
        }
    }
}

/* Virtual time advances; pace it to real time and keep the window live. */
static void tick(void *data)
{
    Uint64 now = SDL_GetTicksNS();
    Uint64 virtual_ns = (Uint64)(ef_decomp_virtual_time_us() - front.start_virtual_us) * 1000u;
    Uint64 real_ns = now - front.start_ns;
    (void)data;
    if (virtual_ns > real_ns) {
        SDL_DelayNS(virtual_ns - real_ns);
        now = SDL_GetTicksNS();
    } else if (real_ns - virtual_ns > SDL_FRONT_MAX_LAG_NS) {
        front.start_ns = now - virtual_ns;
    }
    if (now >= front.next_frame_ns) {
        pump_events();
        if (front.stick_axes || front.joy_hook)
            sample_joystick();
        if (front.pause_hook && front.pause_hook()) {
            if (front.audio)
                SDL_ClearAudioStream(front.audio);
            while (front.pause_hook && front.pause_hook()) {
                Uint64 frame_start = SDL_GetTicksNS();
                Uint64 delay_ns;
                pump_events();
                if (front.stick_axes || front.joy_hook)
                    sample_joystick();
                delay_ns = ef_video_draw();
                now = SDL_GetTicksNS();
                if (now - frame_start < delay_ns)
                    SDL_DelayNS(delay_ns - (now - frame_start));
            }
            now = SDL_GetTicksNS();
            front.start_ns = now - virtual_ns;
            front.next_frame_ns = now;
            return;
        }
        if (front.audio)
            pump_audio(now);
        front.next_frame_ns = now + ef_video_draw();
    }
}

int ef_decomp_sdl_open(unsigned scale, void (*on_quit)(void *), void *quit_data)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "ef2000-decomp: no window (SDL_Init: %s); running headless\n",
                SDL_GetError());
        return 0;
    }
    front.window = ef_video_open(320u * scale, 200u * scale);
    if (!front.window) {
        fprintf(stderr, "ef2000-decomp: no window (%s); running headless\n",
                SDL_GetError());
        SDL_Quit();
        return 0;
    }
    SDL_HideCursor();
    front.on_quit = on_quit;
    front.quit_data = quit_data;
    front.start_ns = SDL_GetTicksNS();
    front.start_virtual_us = ef_decomp_virtual_time_us();
    front.next_frame_ns = front.start_ns;
    ef_decomp_set_tick_hook(tick, NULL);
    return 1;
}

void ef_decomp_sdl_close(void)
{
    if (!front.window)
        return;
    ef_decomp_set_tick_hook(NULL, NULL);
    if (front.stick)
        SDL_CloseJoystick(front.stick);
    ef_decomp_set_joystick(NULL, 0);
    if (front.audio) {
        ef_decomp_enable_audio(0);
        SDL_DestroyAudioStream(front.audio);
    }
    ef_video_close();
    SDL_Quit();
    front.window = NULL;
}
