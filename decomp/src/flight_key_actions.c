/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Short actions behind the flight keys in key_handlers.c. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/tactical_text_entry.h"
#include "ef_structs/world_grid.h"

enum {
    REFERENCE_RECORD_SIZE = 171,
    REFERENCE_HIDDEN = 0x47,
    REFERENCE_READY = 0x48,
    OBJECT_INDEX = 0x16,
    OBJECT_FLAGS = 0x24,
    OBJECT_GONE = 0x08,
    OBJECT_GROUP = 0x28,
    NO_OBJECT = 0xff,
    PACKET_SKIP_TIME = 0x35,
    TEXT_LIMIT = 40,
    SETTINGS_MAX = 0x400,
    DOS_EOF = 0x1a
};

/* 0x1e168, 87 bytes. Step through the reference records and select the
 * next one that is ready and visible. */
void select_next_reference_record(void)
{
    int16_t index = g_reference_record_cursor;

    if (g_reference_record_count != 0) {
        ef_addr32 record;
        if (index >= g_reference_record_count)
            index = 0;
        record = g_reference_records + (uint32_t)(index * REFERENCE_RECORD_SIZE);
        if (EF_U8(record + REFERENCE_READY) != 0 && EF_U8(record + REFERENCE_HIDDEN) == 0)
            g_selected_reference_record = record;
        index++;
    }
    g_reference_record_cursor = index;
}

static int object_is_viewable(ef_addr32 object)
{
    const ef_world_grid_cell *group;

    if (object == 0 || (EF_U8(object + OBJECT_FLAGS) & OBJECT_GONE) != 0)
        return 0;
    group = ef_guest_memory_ptr(g_world_grid_base + (uint32_t)(EF_S16(object + OBJECT_GROUP) *
                                                    (int32_t)sizeof(ef_world_grid_cell)));
    return group->reset_state != 0;
}

/* 0x66af0, 129 bytes. Point the unit view at the previous living object
 * of an active group. */
void view_previous_unit(void)
{
    int16_t remaining = g_indexed_object_count;
    int16_t index = g_view_target_unit;

    while (remaining != 0) {
        ef_addr32 object;
        if (--index < 0)
            index = (int16_t)(g_indexed_object_count - 1);
        object = lookup_filtered_indexed_object(index);
        remaining--;
        if (object_is_viewable(object)) {
            g_view_target_unit = EF_S16(object + OBJECT_INDEX);
            break;
        }
    }
    if (g_view_target_unit < 0)
        g_view_target_unit = NO_OBJECT;
}

/* 0x56fcc, 26 bytes. Ask the other players to skip ahead in time. */
void send_time_skip_request(void)
{
    uint8_t packet = PACKET_SKIP_TIME;

    append_packet_a3f74(ef_guest_address(&packet), 1);
}

/* 0xcd5e8, 12 bytes. Empty the typed key queue read by 0xcd5f4. */
void clear_key_queue_cd5e8(void)
{
    EF_U16(0x0041f830u) = 0;
}

/* 0x49094, 176 bytes. Open the tactical text prompt unless one is open.
 * SUBMIT is a guest routine that receives the text for CHANNEL. */
void open_tactical_text_entry(ef_addr32 destination, ef_addr32 prompt, ef_addr32 submit,
                              int16_t x, uint32_t y, uint32_t channel)
{
    ef_addr32 held;

    if (g_tactical_text_entry.active != 0)
        return;
    clear_key_queue_cd5e8();
    g_tactical_text_entry.destination = destination;
    g_tactical_text_entry.prompt_pointer = prompt;
    g_tactical_text_entry.submit_callback = submit;
    g_tactical_text_entry.x = x;
    g_tactical_text_entry.y = (int16_t)y;
    g_tactical_text_entry.active = 1;
    g_tactical_text_entry.text[0] = 0;
    g_tactical_text_insert_mode = 1;
    g_tactical_text_caret = 0;
    /* Release the six held flight control inputs. */
    for (held = 0x00198452u; held <= 0x0019845cu; held += 2u)
        EF_U16(held) = 0;
    EF_U8(0x001a666au) = (uint8_t)channel;
    set_settings_e6120(ef_guest_address(g_tactical_text_entry.text),
                       ef_guest_address(&g_tactical_text_caret),
                       ef_guest_address(&g_tactical_text_insert_mode), TEXT_LIMIT, 1);
}

/* 0xd6080, 16 bytes. Training: stop or resume the attitude changes. */
void toggle_attitude_freeze(void)
{
    EF_U8(0x00420a80u) = (uint8_t)(1u - EF_U8(0x00420a80u));
}

/* 0xd6c8c, 31 bytes. Take the current rudder reading as its center. */
void capture_rudder_center(void)
{
    if ((EF_U8(0x0015bac0u) & 4u) != 0) {
        (void)poll_gameport_d66c2();
        EF_U32(0x00420dacu) = EF_U32(0x00420db8u);
    }
}

/* 0x83024, 145 bytes. Rewrite the JOY_FACTOR line of EF2000.CFG. A file
 * of exactly 0x400 bytes writes the terminator past the original's
 * buffer. */
void save_joystick_factor(void)
{
    char text[SETTINGS_MAX + 1];
    ef_addr32 buffer = ef_guest_address(text);
    uint32_t size = read_file_payload_size_b3b90(g_settings_file_name);
    int16_t i;

    if (size == 0 || size > SETTINGS_MAX)
        return;
    load_file_unpacked_b3c04(g_settings_file_name, buffer);
    text[size] = 0;
    for (i = 0; i < (int32_t)size; i++) {
        if (text[i] == DOS_EOF)
            text[i] = 0;
    }
    compact_ui_fragment(find_matching_ui_fragment(buffer, 0x00188b14u)); /* "JOY_FACTOR" */
    write_status_dword_122dc4(buffer + strlen_ds(buffer));
    write_whole_file_b3d00(g_settings_file_name, buffer, strlen_ds(buffer));
}
