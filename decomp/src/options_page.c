/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* In-flight options page (the `~` key): a full-screen picture GAMOPTS.LBM
 * with button groups and three sliders, driven by the mouse until the
 * player returns to the game, ends the mission or quits to DOS. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_gui_report.h"

#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

#define OPTIONS_WIDGET_COUNT 16

#define OPTIONS_STATE_IDLE 0
#define OPTIONS_STATE_PRESSED 1
#define OPTIONS_STATE_JOYSTICK_SLIDE 2
#define OPTIONS_STATE_SFX_SLIDE 3
#define OPTIONS_STATE_MIDI_SLIDE 4

#define OPTIONS_BUTTON_OFF 0
#define OPTIONS_BUTTON_ON 1
#define OPTIONS_BUTTON_UNAVAILABLE 2
#define OPTIONS_BUTTON_FLASH 3

#define OPTIONS_PENDING_END_MISSION 1
#define OPTIONS_PENDING_QUIT 2

#define OPTIONS_SLIDER_SPAN 120

/* Widget names (sprintf formats in the data segment). */
#define NAME_JOYSTICK_SLIDE 0x00186128u
#define NAME_SFX_SLIDE 0x00186138u
#define NAME_MIDI_SLIDE 0x00186144u
#define NAME_CONTROL 0x00186150u
#define NAME_MUSIC 0x00186158u
#define NAME_SFX 0x00186160u
#define NAME_SPEECH 0x00186164u
#define NAME_WORLD_DETAIL 0x0018616cu
#define NAME_G_EFFECTS 0x0018617cu
#define NAME_GEAR_DAMAGE 0x00186188u
#define NAME_PILOT_AIDS 0x00186194u
#define NAME_END_MISSION 0x001861a0u
#define NAME_RET_TO_GAME 0x001861acu
#define NAME_QUIT_TO_DOS 0x001861b8u
#define NAME_CD_NEXT 0x001861c4u
#define NAME_CD_PREV 0x001861ccu

#define QUIT_TO_DOS_MESSAGE 0x0018611cu
#define OPTIONS_PICTURE 0x00186234u
#define OPTIONS_PICTURE_ERROR 0x00186240u

/* Sound driver state behind the volume wrappers. */
#define SFX_DRIVER_READY EF_U8(0x0015bac4u)
#define SFX_DRIVER_HANDLE EF_U32(0x00420e0cu)
#define MIDI_DRIVER_READY EF_U8(0x0015b968u)
#define MIDI_DRIVER_HANDLE EF_U32(0x00420a6cu)
#define AIL_TRACE_ENABLED EF_U32(0x0017d2c8u)
#define AIL_TRACE_STREAM EF_U32(0x004dd620u)

/* The original's double constants, stored to the last bit as they are. */
#define JOYSTICK_SLIDER_SCALE 0.1212121212121212 /* 0x1861d4 */
#define VOLUME_SLIDER_SCALE 0.9448818897637796 /* 0x1861dc */
#define JOYSTICK_SPEED_SCALE 8.25 /* 0x1861ec */
#define VOLUME_SCALE 1.058333333333333 /* 0x18620c */

#ifdef __WATCOMC__
static int32_t options_truncate(double value);
#pragma aux options_truncate = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t options_truncate(double value)
{
    return (int32_t)truncate_9d72c(value);
}
#endif

static int options_name_is(const ef_options_widget *widget, ef_addr32 name)
{
    return guest_strcmp(ef_guest_address(widget->name), name) == 0;
}

static int options_mouse_held(void)
{
    return g_gameport_cursor_primary_button != 0 ||
           g_gameport_cursor_secondary_button != 0;
}

/* 0xd68a0, 192 bytes. Add the mouse motion to the menu cursor, clamp it to
 * -512..512 and latch the buttons. */
void read_options_mouse_d68a0(void)
{
    uint32_t dx = 0;
    uint32_t dy = 0;
    uint16_t buttons;

    mouse_read_motion_ce02c(ef_guest_address(&dx), ef_guest_address(&dy));
    g_menu_cursor_x = (int16_t)(g_menu_cursor_x + (int16_t)dx);
    g_menu_cursor_y = (int16_t)(g_menu_cursor_y + (int16_t)dy);
    if (g_menu_cursor_x < -0x200)
        g_menu_cursor_x = -0x200;
    if (g_menu_cursor_x > 0x200)
        g_menu_cursor_x = 0x200;
    if (g_menu_cursor_y < -0x200)
        g_menu_cursor_y = -0x200;
    if (g_menu_cursor_y > 0x200)
        g_menu_cursor_y = 0x200;
    buttons = (uint16_t)mouse_read_buttons_ce064();
    g_menu_mouse_buttons = (int16_t)buttons;
    g_gameport_cursor_primary_button = (uint8_t)(buttons & 1u);
    g_gameport_cursor_secondary_button = (uint8_t)(buttons & 2u);
}

/* 0x102acc, 84 bytes. Traced AIL call 0x1069c8 (sfx volume) on a driver. */
uint32_t trace_call_102acc(uint32_t driver)
{
    uint32_t result;

    if (AIL_TRACE_ENABLED == 1u)
        guest_fn_bc400(AIL_TRACE_STREAM, 0x00193f1cu, driver);
    result = guest_fn_1069c8(driver);
    if (AIL_TRACE_ENABLED == 1u)
        guest_fn_bc400(AIL_TRACE_STREAM, 0x00193914u, result);
    return result;
}

/* 0x1033fc, 84 bytes. Traced AIL call 0x114318 (music volume) on a driver. */
uint32_t trace_call_1033fc(uint32_t driver)
{
    uint32_t result;

    if (AIL_TRACE_ENABLED == 1u)
        guest_fn_bc400(AIL_TRACE_STREAM, 0x00194378u, driver);
    result = guest_fn_114318(driver);
    if (AIL_TRACE_ENABLED == 1u)
        guest_fn_bc400(AIL_TRACE_STREAM, 0x00193914u, result);
    return result;
}

/* 0xd73f0, 37 bytes. Sound effect volume of the open driver, else 0. */
uint32_t sfx_volume_d73f0(void)
{
    if (SFX_DRIVER_READY == 0u)
        return 0u;
    return trace_call_102acc(SFX_DRIVER_HANDLE);
}

/* 0xd7418, 63 bytes. Set the sound effect volume (0..127) and remember it. */
void set_sfx_volume_d7418(int32_t volume)
{
    if (SFX_DRIVER_READY == 0u || volume > 0x7f || volume < 0)
        return;
    trace_call_102a98(SFX_DRIVER_HANDLE, (uint32_t)volume);
    g_ui_status_flag_a = (uint8_t)volume;
}

/* 0xd5ffc, 37 bytes. Music volume of the open driver, else 0. */
uint32_t music_volume_d5ffc(void)
{
    if (MIDI_DRIVER_READY == 0u)
        return 0u;
    return trace_call_1033fc(MIDI_DRIVER_HANDLE);
}

/* 0x80354, 16 bytes. Sound effect volume while sound effects are enabled. */
uint32_t sfx_volume_80354(void)
{
    if (g_mode_input_enabled_a == 0u)
        return 0u;
    return sfx_volume_d73f0();
}

/* 0x80364, 14 bytes. Set the sound effect volume while they are enabled. */
void set_sfx_volume_80364(int32_t volume)
{
    if (g_mode_input_enabled_a != 0u)
        set_sfx_volume_d7418(volume);
}

/* 0x98134, 14 bytes. Set the music volume while music is available. */
void set_music_volume_98134(uint32_t volume)
{
    if (g_ui_status_flag_c != 0u)
        note_value_d5fc8(volume);
}

/* 0x98144, 16 bytes. Music volume while music is available. */
uint32_t music_volume_98144(void)
{
    if (g_ui_status_flag_c == 0u)
        return 0u;
    return music_volume_d5ffc();
}

/* 0x670f0, 99 bytes. Carry out a pending end-mission or quit request.
 * Returns 0 once the mission was ended, 1 otherwise. */
uint8_t options_pending_action_670f0(void)
{
    if (g_options_pending_action == OPTIONS_PENDING_END_MISSION) {
        show_menu_value_8018c(0x12, sfx_volume_80354());
        g_flight_finished = 1;
        g_options_pending_action = 0;
        ui_release_all_controls();
        return 0;
    }
    if (g_options_pending_action == OPTIONS_PENDING_QUIT) {
        ui_release_all_controls();
        reset_sound_state_984b4();
        rewrite_settings_830b8();
        GUI_REPORT0(QUIT_TO_DOS_MESSAGE);
    }
    return 1;
}

/* 0x67154, 56 bytes. Returns 1 while no key is down; shift+Q quits to DOS,
 * any other key closes the page. */
uint8_t options_keyboard_67154(void)
{
    if (g_key_scancode == 0u)
        return 1;
    if ((g_keyboard_held_keys[0x36] != 0u || g_keyboard_held_keys[0x2a] != 0u) &&
        g_keyboard_held_keys[0x10] != 0u)
        GUI_REPORT0(QUIT_TO_DOS_MESSAGE);
    return 0;
}

/* 0x6718c, 262 bytes. Draw the pointer; fast movement switches to a
 * streaking frame that lingers for 7 or 14 frames. */
void draw_options_pointer_6718c(int16_t x, int16_t y, int16_t old_x, int16_t old_y)
{
    int16_t dx;
    int16_t speed;
    uint32_t bitmap;
    uint32_t frame;

    g_options_cursor_trail--;
    if (g_options_cursor_trail < 0 || g_options_cursor_trail > 0xe)
        g_options_cursor_trail = 0;

    dx = (int16_t)abs_a28f2((int32_t)old_x - (int32_t)x);
    speed = dx;
    if ((int32_t)abs_a28f2((int32_t)old_y - (int32_t)y) > (int32_t)dx)
        speed = (int16_t)abs_a28f2((int32_t)old_y - (int32_t)y);

    bitmap = get_text_slot_cd7f0(7);
    if (bitmap == 0u)
        return;

    if (speed >= 4 && speed < 8)
        g_options_cursor_trail = 7;
    if (speed > 8)
        g_options_cursor_trail = 0xe;

    if (speed < 4 && g_options_cursor_trail == 0)
        frame = 0x4e;
    else if ((speed >= 4 && speed < 8) ||
             (g_options_cursor_trail > 0 && g_options_cursor_trail <= 7))
        frame = 0x92;
    else if (speed >= 8 || g_options_cursor_trail > 7)
        frame = 0x70;
    else
        return;

    blit_masked_cd82c(0u, 0u, 0u, 0u, (uint16_t)y, (uint16_t)x, 0x20u, 0x20u,
                      0x3bu, frame, bitmap);
}

/* 0x67294, 111 bytes. A button flashed for one frame (state 3) goes off. */
void clear_options_flashes_67294(void)
{
    int16_t count = g_options_widget_count;
    int16_t w;
    int16_t i;

    for (w = 0; w < count; w++) {
        ef_options_widget *widget = &g_options_widgets[w];

        if (widget->count == EF_OPTIONS_SLIDER)
            continue;
        for (i = 0; i < widget->count; i++) {
            if (widget->state[i] == OPTIONS_BUTTON_FLASH)
                widget->state[i] = OPTIONS_BUTTON_OFF;
        }
    }
    g_options_widget_count = count;
}

/* 0x67c84, 17 bytes. "control": button 0 selects the joystick. */
void options_control_67c84(int16_t button)
{
    g_flight_control_mode = (uint8_t)(button == 0);
}

/* 0x67be8, 153 bytes. "music": off, CD or MIDI. */
void options_music_67be8(int16_t button)
{
    if (button == 0) {
        g_sound_slot_mode = 0;
        g_options_widgets[5].state[0] = OPTIONS_BUTTON_UNAVAILABLE;
        g_options_widgets[6].state[0] = OPTIONS_BUTTON_UNAVAILABLE;
        reset_sound_state_984b4();
        reset_mode_98280();
    } else if (button == 1) {
        g_sound_slot_mode = 1;
        g_options_widgets[5].state[0] = OPTIONS_BUTTON_UNAVAILABLE;
        g_options_widgets[6].state[0] = OPTIONS_BUTTON_UNAVAILABLE;
        reset_sound_state_984b4();
        update_sound_mode_98198();
    } else if (button == 2) {
        g_sound_slot_mode = 2;
        g_options_widgets[5].state[0] = OPTIONS_BUTTON_OFF;
        g_options_widgets[6].state[0] = OPTIONS_BUTTON_OFF;
        reset_mode_98280();
    }
    if (g_sound_slot_mode > g_ui_status_flag_c)
        g_sound_slot_mode = 0;
}

/* 0x67c98, 50 bytes. "sfx": switch sound effects on or off. */
void options_sfx_67c98(int16_t button)
{
    set_control_mode_a((uint8_t)(button == 0));
    if (get_flag_7eebc() == 0u) {
        g_options_sfx_enabled = 0;
        reset_menu_80120();
    } else {
        g_options_sfx_enabled = 1;
    }
}

/* 0x67ccc, 32 bytes. "speech": switch speech on or off. */
void options_speech_67ccc(int16_t button)
{
    set_control_mode_b((uint8_t)(button == 0));
    g_options_speech_enabled = (uint8_t)(get_flag_810ec() != 0u);
}

/* 0x67cec, 201 bytes. Drag the joystick sensitivity slider. */
void drag_joystick_slider_67cec(void)
{
    double position = (double)((int32_t)g_options_pointer_x -
                               (int32_t)g_options_widgets[1].x[0]);
    int32_t speed;

    if (position > (double)OPTIONS_SLIDER_SPAN)
        position = (double)OPTIONS_SLIDER_SPAN;
    if (0.0 > position)
        position = 0.0;
    g_options_widgets[1].state[0] = (int16_t)options_truncate(position);
    speed = options_truncate(position * JOYSTICK_SPEED_SCALE + 0.5) + 10;
    g_ui_status_scalar = (float)speed;
    if ((double)speed > 1000.0)
        g_ui_status_scalar = 1000.0f;
    if (g_ui_status_scalar < 10.0f)
        g_ui_status_scalar = 10.0f;
}

static int32_t options_volume_slider(ef_options_widget *widget)
{
    double position = (double)((int32_t)g_options_pointer_x - (int32_t)widget->x[0]);
    int32_t volume;

    if (position > (double)OPTIONS_SLIDER_SPAN)
        position = (double)OPTIONS_SLIDER_SPAN;
    if (0.0 > position)
        position = 0.0;
    widget->state[0] = (int16_t)options_truncate(position);
    volume = options_truncate(position * VOLUME_SCALE + 0.5);
    if (volume > 0x7f)
        volume = 0x7f;
    if (volume < 0)
        volume = 0;
    return volume;
}

/* 0x67db8, 173 bytes. Drag the sound effect volume slider. */
void drag_sfx_slider_67db8(void)
{
    set_sfx_volume_80364(options_volume_slider(&g_options_widgets[14]));
}

/* 0x67e68, 173 bytes. Drag the music volume slider. */
void drag_midi_slider_67e68(void)
{
    set_music_volume_98134((uint32_t)options_volume_slider(&g_options_widgets[15]));
}

/* 0x67f18, 137 bytes. "world_detail": high, medium or low. */
void options_world_detail_67f18(int16_t button)
{
    if (button == 0)
        g_mission_difficulty = 2;
    if (button == 1)
        g_mission_difficulty = 1;
    if (button == 2)
        g_mission_difficulty = 0;
    switch (g_mission_difficulty) {
    case 0:
        g_campaign_render_flags |= 0x44u;
        break;
    case 1:
        g_campaign_render_flags |= 0x40u;
        g_campaign_render_flags &= (uint8_t)~0x04u;
        break;
    case 2:
        g_campaign_render_flags &= 0xbbu;
        break;
    default:
        return;
    }
    install_handlers_d1f10();
}

/* 0x67fa4, 36 bytes. "g_effects": switching them off also drops the
 * linked controls and the vision fade. */
void options_g_effects_67fa4(int16_t button)
{
    g_ground_effects_enabled = (uint8_t)(button == 0);
    if (g_ground_effects_enabled == 0u) {
        reset_object_link_controls();
        g_vision_fade_mode = 0;
    }
}

/* 0x67fc8, 17 bytes. "gear_damage". */
void options_gear_damage_67fc8(int16_t button)
{
    g_gear_damage_enabled = (uint8_t)(button == 0);
}

/* 0x67fdc, 17 bytes. "pilot_aids". */
void options_pilot_aids_67fdc(int16_t button)
{
    g_pilot_aids_enabled = (uint8_t)(button == 0);
}

/* 0x67ff0, 51 bytes. "end_mission": request the end on the next frame. */
void options_end_mission_67ff0(int16_t widget, int16_t button)
{
    g_options_pending_action = OPTIONS_PENDING_END_MISSION;
    g_options_widgets[widget].state[button] = OPTIONS_BUTTON_OFF;
}

/* 0x68024, 51 bytes. "quit_to_dos": request the quit on the next frame. */
void options_quit_68024(int16_t widget, int16_t button)
{
    g_options_pending_action = OPTIONS_PENDING_QUIT;
    g_options_widgets[widget].state[button] = OPTIONS_BUTTON_OFF;
}

/* 0x67b90, 42 bytes. "cd_next": flash the button and skip a track. */
void options_cd_next_67b90(int16_t widget, int16_t button)
{
    g_options_widgets[widget].state[button] = OPTIONS_BUTTON_FLASH;
    play_next_cd_track();
}

/* 0x67bbc, 42 bytes. "cd_prev": flash the button and go back a track. */
void options_cd_prev_67bbc(int16_t widget, int16_t button)
{
    g_options_widgets[widget].state[button] = OPTIONS_BUTTON_FLASH;
    play_previous_cd_track();
}

/* 0x67304, 1065 bytes. Handle a mouse press at (X, Y). A drag in progress
 * continues; otherwise a slider starts its drag and a button is selected
 * and acted on. Returns the new page state; 0 leaves the page. */
uint8_t options_press_67304(int16_t x, int16_t y)
{
    int16_t w;
    int16_t i;
    int16_t j;

    if ((uint16_t)g_options_page_state == OPTIONS_STATE_JOYSTICK_SLIDE) {
        drag_joystick_slider_67cec();
        return OPTIONS_STATE_JOYSTICK_SLIDE;
    }
    if ((uint16_t)g_options_page_state == OPTIONS_STATE_SFX_SLIDE) {
        drag_sfx_slider_67db8();
        return OPTIONS_STATE_SFX_SLIDE;
    }
    if ((uint16_t)g_options_page_state == OPTIONS_STATE_MIDI_SLIDE) {
        drag_midi_slider_67e68();
        return OPTIONS_STATE_MIDI_SLIDE;
    }

    for (w = 0; w < g_options_widget_count; w++) {
        ef_options_widget *widget = &g_options_widgets[w];

        if (widget->count == EF_OPTIONS_SLIDER) {
            if (x < widget->x[0] || (int32_t)y < (int32_t)widget->y[0] - 15 ||
                (int32_t)x > (int32_t)widget->x[0] + OPTIONS_SLIDER_SPAN ||
                y > widget->y[0])
                continue;
            if (options_name_is(widget, NAME_JOYSTICK_SLIDE)) {
                drag_joystick_slider_67cec();
                return OPTIONS_STATE_JOYSTICK_SLIDE;
            }
            if (options_name_is(widget, NAME_SFX_SLIDE)) {
                drag_sfx_slider_67db8();
                return OPTIONS_STATE_SFX_SLIDE;
            }
            if (options_name_is(widget, NAME_MIDI_SLIDE)) {
                drag_midi_slider_67e68();
                return OPTIONS_STATE_MIDI_SLIDE;
            }
        }

        for (i = 0; i < widget->count; i++) {
            if (x < widget->x[i] || y < widget->y[i] ||
                (int32_t)x > (int32_t)widget->x[i] + g_options_button_width ||
                (int32_t)y > (int32_t)widget->y[i] + g_options_button_height)
                continue;
            for (j = 0; j < widget->count; j++) {
                if (widget->state[j] == OPTIONS_BUTTON_UNAVAILABLE)
                    return OPTIONS_STATE_PRESSED;
            }
            for (j = 0; j < widget->count; j++)
                widget->state[j] = OPTIONS_BUTTON_OFF;
            if (widget->state[i] == OPTIONS_BUTTON_UNAVAILABLE)
                continue;
            widget->state[i] = OPTIONS_BUTTON_ON;
            show_menu_value_8018c(0x12, sfx_volume_80354());

            if (options_name_is(widget, NAME_CONTROL))
                options_control_67c84(i);
            if (options_name_is(widget, NAME_MUSIC))
                options_music_67be8(i);
            if (options_name_is(widget, NAME_SFX))
                options_sfx_67c98(i);
            if (options_name_is(widget, NAME_SPEECH))
                options_speech_67ccc(i);
            if (options_name_is(widget, NAME_WORLD_DETAIL))
                options_world_detail_67f18(i);
            if (options_name_is(widget, NAME_G_EFFECTS))
                options_g_effects_67fa4(i);
            if (options_name_is(widget, NAME_GEAR_DAMAGE))
                options_gear_damage_67fc8(i);
            if (options_name_is(widget, NAME_PILOT_AIDS))
                options_pilot_aids_67fdc(i);
            if (options_name_is(widget, NAME_END_MISSION))
                options_end_mission_67ff0(w, i);
            if (options_name_is(widget, NAME_RET_TO_GAME))
                return OPTIONS_STATE_IDLE;
            if (options_name_is(widget, NAME_QUIT_TO_DOS))
                options_quit_68024(w, i);
            if (options_name_is(widget, NAME_CD_NEXT))
                options_cd_next_67b90(w, i);
            if (options_name_is(widget, NAME_CD_PREV))
                options_cd_prev_67bbc(w, i);
        }
    }
    return OPTIONS_STATE_PRESSED;
}

/* 0x67730, 457 bytes. Draw the slider knobs and the selected buttons. */
void draw_options_widgets_67730(void)
{
    int16_t w;
    int16_t i;
    int16_t row;

    for (w = 0; w < g_options_widget_count; w++) {
        ef_options_widget *widget = &g_options_widgets[w];

        if (widget->count == EF_OPTIONS_SLIDER) {
            int32_t knob = (int32_t)widget->x[0] + widget->state[0];
            int32_t base = widget->y[0];

            renderer_viewport_five_c8ccc((uint16_t)(base + 3), (uint16_t)knob,
                                         (uint16_t)(base - 7), (uint16_t)knob, 0xf);
            renderer_viewport_five_c8ccc((uint16_t)(base + 4), (uint16_t)(knob + 1),
                                         (uint16_t)(base - 6), (uint16_t)(knob + 1), 0);
            continue;
        }

        for (i = 0; i < widget->count; i++) {
            for (row = widget->y[i];
                 (int32_t)row <= (int32_t)widget->y[i] + g_options_button_height;
                 row++) {
                int16_t state = widget->state[i];
                int32_t left = widget->x[i];
                int32_t right = left + g_options_button_width;

                if (state == OPTIONS_BUTTON_UNAVAILABLE) {
                    int32_t top = widget->y[i];
                    int32_t bottom = top + g_options_button_height;

                    renderer_viewport_five_c8ccc((uint16_t)bottom, (uint16_t)right,
                                                 (uint16_t)top, (uint16_t)left, 10);
                    renderer_viewport_five_c8ccc((uint16_t)bottom, (uint16_t)left,
                                                 (uint16_t)top, (uint16_t)right, 10);
                    row = (int16_t)(widget->y[i] + g_options_button_height);
                } else if (state == OPTIONS_BUTTON_ON || state == OPTIONS_BUTTON_FLASH) {
                    renderer_viewport_five_c8ccc((uint16_t)row, (uint16_t)right,
                                                 (uint16_t)row, (uint16_t)left, 0xf);
                }
            }
        }
    }
}

/* 0x679f8, 21 bytes. */
void options_control_state_679f8(ef_addr32 joystick, ef_addr32 keyboard)
{
    if (g_flight_control_mode == 0u)
        EF_U16(keyboard) = 1;
    else
        EF_U16(joystick) = 1;
}

/* 0x67a10, 84 bytes. Music buttons: off/CD/MIDI, or all unavailable. */
void options_music_state_67a10(ef_addr32 off, ef_addr32 cd, ef_addr32 midi)
{
    EF_U16(midi) = 0;
    EF_U16(cd) = EF_U16(midi);
    EF_U16(off) = EF_U16(midi);
    if (g_ui_status_flag_c == 0u) {
        EF_U16(midi) = 2;
        EF_U16(cd) = EF_U16(midi);
        EF_U16(off) = EF_U16(midi);
        return;
    }
    if (g_sound_slot_mode == 0u)
        EF_U16(off) = 1;
    else if (g_sound_slot_mode == 1u)
        EF_U16(cd) = 1;
    else if (g_sound_slot_mode == 2u)
        EF_U16(midi) = 1;
}

/* 0x67a64, 57 bytes. Sound effect buttons. */
void options_sfx_state_67a64(ef_addr32 on, ef_addr32 off)
{
    if (g_mode_input_enabled_a == 0u) {
        EF_U16(on) = 2;
        EF_U16(off) = 2;
    } else if (get_flag_7eebc() != 0u) {
        EF_U16(on) = 1;
        EF_U16(off) = 0;
    } else {
        EF_U16(on) = 0;
        EF_U16(off) = 1;
    }
}

/* 0x67aa0, 55 bytes. CD buttons work only in CD music mode. */
void options_cd_state_67aa0(void)
{
    int16_t state = g_sound_slot_mode == 2u ? OPTIONS_BUTTON_OFF : OPTIONS_BUTTON_UNAVAILABLE;

    g_options_widgets[5].state[0] = state;
    g_options_widgets[6].state[0] = state;
}

/* 0x67ad8, 57 bytes. Speech buttons. */
void options_speech_state_67ad8(ef_addr32 on, ef_addr32 off)
{
    if (g_mode_input_enabled_b == 0u) {
        EF_U16(on) = 2;
        EF_U16(off) = 2;
    } else if (get_flag_810ec() != 0u) {
        EF_U16(on) = 1;
        EF_U16(off) = 0;
    } else {
        EF_U16(on) = 0;
        EF_U16(off) = 1;
    }
}

/* 0x67b14, 51 bytes. World detail buttons. */
void options_detail_state_67b14(ef_addr32 high, ef_addr32 medium, ef_addr32 low)
{
    if (g_mission_difficulty == 0u)
        EF_U16(low) = 1;
    if (g_mission_difficulty == 1u)
        EF_U16(medium) = 1;
    if (g_mission_difficulty == 2u)
        EF_U16(high) = 1;
}

/* 0x67b48, 21 bytes. */
void options_g_effects_state_67b48(ef_addr32 on, ef_addr32 off)
{
    if (g_ground_effects_enabled == 0u)
        EF_U16(off) = 1;
    else
        EF_U16(on) = 1;
}

/* 0x67b60, 21 bytes. */
void options_gear_damage_state_67b60(ef_addr32 on, ef_addr32 off)
{
    if (g_gear_damage_enabled == 0u)
        EF_U16(off) = 1;
    else
        EF_U16(on) = 1;
}

/* 0x67b78, 21 bytes. */
void options_pilot_aids_state_67b78(ef_addr32 on, ef_addr32 off)
{
    if (g_pilot_aids_enabled == 0u)
        EF_U16(off) = 1;
    else
        EF_U16(on) = 1;
}

/* 0x67990, 104 bytes. Place the slider knobs from the current settings. */
void options_slider_state_67990(void)
{
    g_options_widgets[1].state[0] =
        (int16_t)options_truncate((double)g_ui_status_scalar * JOYSTICK_SLIDER_SCALE);
    g_options_widgets[14].state[0] =
        (int16_t)options_truncate((double)(int32_t)sfx_volume_80354() * VOLUME_SLIDER_SCALE);
    g_options_widgets[15].state[0] =
        (int16_t)options_truncate((double)(int32_t)music_volume_98144() * VOLUME_SLIDER_SCALE);
}

#define WIDGET_STATE(w, i) ef_guest_address(&g_options_widgets[w].state[i])

/* 0x678fc, 145 bytes. Show the current settings on the page. */
void options_load_state_678fc(void)
{
    options_control_state_679f8(WIDGET_STATE(0, 0), WIDGET_STATE(0, 1));
    options_sfx_state_67a64(WIDGET_STATE(2, 0), WIDGET_STATE(2, 1));
    options_speech_state_67ad8(WIDGET_STATE(3, 0), WIDGET_STATE(3, 1));
    options_music_state_67a10(WIDGET_STATE(4, 0), WIDGET_STATE(4, 1), WIDGET_STATE(4, 2));
    options_cd_state_67aa0();
    options_detail_state_67b14(WIDGET_STATE(7, 0), WIDGET_STATE(7, 1), WIDGET_STATE(7, 2));
    options_g_effects_state_67b48(WIDGET_STATE(8, 0), WIDGET_STATE(8, 1));
    options_gear_damage_state_67b60(WIDGET_STATE(9, 0), WIDGET_STATE(9, 1));
    options_pilot_aids_state_67b78(WIDGET_STATE(10, 0), WIDGET_STATE(10, 1));
    options_slider_state_67990();
}

/* 0x68058, 61 bytes. Load and show the page picture. */
void options_load_picture_68058(void)
{
    select_buffer_146e40();
    if ((uint16_t)start_driver_c34cc(OPTIONS_PICTURE) == 0u)
        GUI_REPORT0(OPTIONS_PICTURE_ERROR);
    apply_palette_d663c(0x00425c8cu);
    leave_scroll_mode_c39ac();
    call_e9a24_c386c();
}

typedef struct options_widget_layout {
    int16_t count;
    int16_t x;
    int16_t y[3];
    ef_addr32 name;
} options_widget_layout;

static const options_widget_layout options_layout[OPTIONS_WIDGET_COUNT] = {
    { 2, 293, { 49, 64, 0 }, NAME_CONTROL },
    { EF_OPTIONS_SLIDER, 175, { 278, 0, 0 }, NAME_JOYSTICK_SLIDE },
    { 2, 293, { 82, 97, 0 }, NAME_SFX },
    { 2, 293, { 115, 130, 0 }, NAME_SPEECH },
    { 3, 293, { 148, 163, 178 }, NAME_MUSIC },
    { 1, 293, { 196, 0, 0 }, NAME_CD_NEXT },
    { 1, 293, { 211, 0, 0 }, NAME_CD_PREV },
    { 3, 528, { 49, 64, 79 }, NAME_WORLD_DETAIL },
    { 2, 528, { 97, 112, 0 }, NAME_G_EFFECTS },
    { 2, 528, { 130, 145, 0 }, NAME_GEAR_DAMAGE },
    { 2, 528, { 163, 178, 0 }, NAME_PILOT_AIDS },
    { 1, 528, { 222, 0, 0 }, NAME_END_MISSION },
    { 1, 528, { 240, 0, 0 }, NAME_RET_TO_GAME },
    { 1, 528, { 258, 0, 0 }, NAME_QUIT_TO_DOS },
    { EF_OPTIONS_SLIDER, 175, { 314, 0, 0 }, NAME_SFX_SLIDE },
    { EF_OPTIONS_SLIDER, 175, { 350, 0, 0 }, NAME_MIDI_SLIDE },
};

/* 0x68098, 1076 bytes. Lay out the page widgets and switch every button
 * off. Sliders keep their knob, buttons outside COUNT stay untouched. */
void options_build_widgets_68098(void)
{
    int16_t w;
    int16_t i;

    g_options_widget_count = OPTIONS_WIDGET_COUNT;
    for (w = 0; w < OPTIONS_WIDGET_COUNT; w++) {
        const options_widget_layout *layout = &options_layout[w];
        ef_options_widget *widget = &g_options_widgets[w];
        int16_t positions = layout->count == EF_OPTIONS_SLIDER ? 1 : layout->count;

        guest_sprintf_a4342(ef_guest_address(widget->name), layout->name);
        widget->count = layout->count;
        for (i = 0; i < positions; i++) {
            widget->x[i] = layout->x;
            widget->y[i] = layout->y[i];
        }
    }
    for (w = 0; w < g_options_widget_count; w++) {
        ef_options_widget *widget = &g_options_widgets[w];

        if (widget->count == EF_OPTIONS_SLIDER)
            continue;
        for (i = 0; i < widget->count; i++)
            widget->state[i] = OPTIONS_BUTTON_OFF;
    }
}

static void options_wait_for_release(void)
{
    while (options_mouse_held())
        read_options_mouse_d68a0();
}

static void options_restore_window(uint32_t mode)
{
    if (g_tactical_display_mode != 0u)
        return;
    switch_display_mode_d1e50(mode);
    latch_values_ce328(0u, g_video_width - 1u, 0u, g_video_height - 1u);
}

/* 0x66e30, 704 bytes. Run the in-flight options page until the player
 * leaves it. A custom-player session keeps its clock running: every 50
 * ticks the local player is paused and the owner is told. */
void run_options_page_66e30(void)
{
    uint32_t ticks;

    g_options_pending_action = 0;
    options_restore_window(2u);
    g_options_page_state = OPTIONS_STATE_IDLE;
    options_load_picture_68058();
    options_build_widgets_68098();
    options_load_state_678fc();
    g_key_scancode = 0;
    guest_callptr0_ret_x(g_clock_callback);
    ticks = 0;

    for (;;) {
        int16_t old_x;
        int16_t old_y;

        call_e9a24_c386c();
        read_options_mouse_d68a0();
        if (g_options_pending_action != 0) {
            g_options_page_state = options_pending_action_670f0();
            if (g_options_page_state == 0)
                break;
        }

        old_x = g_options_pointer_x;
        old_y = g_options_pointer_y;
        if (get_global_ce08c() == 0u) {
            g_options_pointer_x = (int16_t)(g_menu_cursor_x + 0x200);
            g_options_pointer_y = (int16_t)(g_menu_cursor_y + 0x200);
        } else {
            uint32_t buttons = 0;

            query_pointer_cdfe8(EF_GLOBAL_ADDRESS(g_options_pointer_x),
                                EF_GLOBAL_ADDRESS(g_options_pointer_y),
                                ef_guest_address(&buttons));
        }
        if ((int32_t)g_options_pointer_x > (int32_t)g_video_width - 0x20) {
            g_options_pointer_x = (int16_t)(g_video_width - 0x20u);
            g_menu_cursor_x = (int16_t)(g_video_width - 0x220u);
        }
        if ((int32_t)g_options_pointer_y > (int32_t)g_video_height - 0x20) {
            g_options_pointer_y = (int16_t)(g_video_height - 0x20u);
            g_menu_cursor_y = (int16_t)(g_video_height - 0x220u);
        }

        if (!options_keyboard_67154())
            break;
        if (options_mouse_held()) {
            if (g_options_pending_action == 0)
                g_options_page_state =
                    options_press_67304(g_options_pointer_x, g_options_pointer_y);
            else
                g_options_page_state = options_pending_action_670f0();
            if (g_options_page_state == 0)
                break;
        } else {
            g_options_page_state = OPTIONS_STATE_IDLE;
        }

        draw_options_widgets_67730();
        draw_options_pointer_6718c(g_options_pointer_x, g_options_pointer_y, old_x, old_y);
        clear_options_flashes_67294();
        forward_sound_state_982d4();
        toggle_page_dc250();
        if (g_options_page_state == OPTIONS_STATE_PRESSED)
            options_wait_for_release();

        if (g_custom_player_mode == 1u) {
            ticks += guest_callptr0_ret_x(g_clock_callback);
            if (ticks >= 50u) {
                g_local_paused = 1;
                ticks = 0;
                send_owner_summary_56a4c();
                tail_jump_58094(0u);
            }
        }
    }

    options_wait_for_release();
    options_restore_window(1u);
    apply_palette_d663c(0x001f74e0u);
    g_alternate_palette_active = 0;
    rewrite_status_file_82e40();
}
