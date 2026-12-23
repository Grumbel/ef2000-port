/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>
#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#if defined(__WATCOMC__)

/* Convert at x87 precision, preserving the original integer store width. */
static uint32_t store_aid_long(double value);
#pragma aux store_aid_long = \
    "call truncate_9d72c" "sub esp,8" "fistp qword ptr [esp]" \
    "pop eax" "add esp,4" parm [8087] value [eax] modify exact [eax]

static uint32_t store_aid_word(double value);
#pragma aux store_aid_word = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" \
    "pop eax" parm [8087] value [eax] modify exact [eax]
#endif

/* The bounded native startup probe stops when the original would step
 * outside its supported stream or tables. The guest parser uses the
 * unchecked original indices. */
#if defined(__WATCOMC__)
#define AID_ROW_GUARD(stream, site) ((void)0)
#define AID_NAME_GUARD(stream, site) ((void)0)
#define AID_COUNT_GUARD(stream, object, row, column, site) ((void)0)
#else
#define AID_ROW_GUARD guest_tactcom_aid_row_guard_f80
#define AID_NAME_GUARD guest_tactcom_aid_name_guard_f80
#define AID_COUNT_GUARD guest_tactcom_aid_count_guard_f80
#endif

/* Aid.c ReadAidData(), 0x00000f80..0x00001119. The original initializes
 * four unrelated tables before attempting to open views/aid2.dat. Keep the
 * original record strides and the five-byte default identifier copy. */
void init_aid_data_tables_f80(void)
{
    uint32_t i, row, col;

    for (i = 0; i < 27u; ++i)
        EF_U8(0x00196fcau + i) = 0u;

    for (i = 0; i < 8u; ++i)
        EF_U8(0x00196390u + i) = 0u;

    for (i = 0; i < 50u; ++i) {
        ef_addr32 rec = 0x00196398u + i * 0x3eu;
        EF_U32(rec) = EF_U32(0x0017f3bcu);
        EF_U8(rec + 4u) = EF_U8(0x0017f3c0u);
        EF_U8(rec + 0x32u) = 0u;
        EF_U8(rec + 0x33u) = 0u;
        EF_U16(rec + 0x34u) = 0u;
        EF_U32(rec + 0x36u) = 0u;
        EF_U32(rec + 0x3au) = 0u;
    }

    for (i = 0; i < 8u; ++i) {
        ef_addr32 rec = 0x001961f8u + i * 0x33u;
        EF_U8(rec) = 0u;
        for (row = 0; row < 5u; ++row)
            for (col = 0; col < 10u; ++col)
                EF_U8(rec + 1u + row * 10u + col) = 0xffu;
    }

    for (i = 0; i < 2u; ++i) {
        ef_addr32 rec = 0x00196190u + i * 0x34u;
        EF_U8(rec) = 0xffu;
        EF_U8(rec + 1u) = 0u;
        for (row = 0; row < 5u; ++row)
            for (col = 0; col < 10u; ++col)
                EF_U8(rec + 2u + row * 10u + col) = 0xffu;
    }
}

/* 0x1119..0x1202: file setup and the two fixed-size mapping arrays.
 * The first line in each block is skipped by the source, then its reader
 * obtains the *second* token from 27 or 8 following lines and truncates the
 * parsed integer to a byte. The next call enters nested associations. */

/* 0x1269..0x14bd and 0x16f3..0x1947: the two relationship fields use the same source labels
 * but the second permits NONE. Keep the non-numeric order of the original
 * enum (WINGMAN=5, THREAT=6, MTHREAT=7). */
static void read_aid_relationship(ef_addr32 stream, uint8_t *relationship,
                                  uint32_t second, uint32_t special_group)
{
    static const struct { ef_addr32 name; uint8_t value; } labels[] = {
        { 0x0017f3fcu, 1u }, { 0x0017f404u, 2u },
        { 0x0017f40cu, 3u }, { 0x0017f414u, 4u },
        { 0x0017f41cu, 6u }, { 0x0017f424u, 7u },
        { 0x0017f42cu, 5u }
    };
    uint32_t i;
    for (i = 0u; i < sizeof(labels) / sizeof(labels[0]); ++i) {
        if (ascii_stricmp_9d524(labels[i].name, stream + 0x400u) == 0) {
            *relationship = labels[i].value;
            return;
        }
    }
    if (second && ascii_stricmp_9d524(0x0017f3bcu, stream + 0x400u) == 0) {
        *relationship = 0u;
        return;
    }
#if defined(__WATCOMC__)
    guest_callptr3_x(g_gui_error_hook, special_group ?
        (second ? 0x0017f56cu : 0x0017f51cu) :
        (second ? 0x0017f484u : 0x0017f434u),
        stream + 0x400u, EF_U32(stream + 0x552u));
#else
    guest_tactcom_aid_enum_boundary_f80(stream, special_group ?
        (second ? 0x00001931u : 0x000017efu) :
        (second ? 0x000014a7u : 0x00001365u));
#endif
}

/* 0x14de..0x1573: 0x9d55d loads a decimal; source constants at 0x17f5b9
 * and 0x17f5bd are IEEE floats (32 and 50 in the original payload).
 * 0x9d72c sets x87 rounding toward zero before FISTP. The first two
 * destinations use the low dword of a signed qword; the third uses the low
 * word of a signed dword. */
static uint32_t aid_scaled_integer_f80(ef_addr32 stream,
                                       ef_addr32 scale_address, uint32_t word)
{
    float scale = *(const float *)ef_guest_memory_ptr(scale_address);
#if defined(__WATCOMC__)
    double value = parse_decimal_9d55d(stream + 0x400u, 0u) * scale;
    return word ? store_aid_word(value) : store_aid_long(value);
#else
    long double value = (long double)guest_tactcom_view_decimal_9d55d(stream)
                      * (long double)scale;
    if (word) {
        if (value < -0x1p31L || value >= 0x1p31L)
            return (uint16_t)INT32_MIN;
        return (uint16_t)(int32_t)value;
    }
    if (value < -0x1p63L || value >= 0x1p63L)
        return (uint32_t)INT64_MIN;
    return (uint32_t)(int64_t)value;
#endif
}

/* Both loops decode the same 0x3e-byte association objects. The original
 * has two copies of this block at 0x1252..0x15aa and 0x16dc..0x1a37;
 * their error sites and surrounding grid selection differ. */
static void read_aid_association_object_f80(ef_addr32 stream,
                                             uint32_t object_index,
                                             uint32_t special_group)
{
    ef_addr32 rec = 0x00196398u + object_index * 0x3eu;
    uint32_t value;

    read_text_line_9d1e8(stream); /* relation: keyword, source, target */
    AID_ROW_GUARD(stream, special_group ? 0x000016deu : 0x00001254u);
    read_next_token_9d278(stream);
    read_next_token_9d278(stream);
    read_aid_relationship(stream, &EF_U8(rec + 0x32u), 0u, special_group);
    read_next_token_9d278(stream);
    read_aid_relationship(stream, &EF_U8(rec + 0x33u), 1u, special_group);

    read_text_line_9d1e8(stream); /* two fixed-point values, ~ means zero */
    AID_ROW_GUARD(stream, special_group ? 0x00001953u : 0x000014c9u);
    read_next_token_9d278(stream);
    read_next_token_9d278(stream);
    EF_U32(rec + 0x36u) = aid_scaled_integer_f80(stream, 0x0017f5b9u, 0u);
    read_next_token_9d278(stream);
    value = EF_U8(stream + 0x400u) == '~' ? 0u :
        aid_scaled_integer_f80(stream, 0x0017f5b9u, 0u);
    EF_U32(rec + 0x3au) = value;

    read_text_line_9d1e8(stream); /* scaled 16-bit value */
    AID_ROW_GUARD(stream, special_group ? 0x000019d4u : 0x00001544u);
    read_next_token_9d278(stream);
    read_next_token_9d278(stream);
    EF_U16(rec + 0x34u) = (uint16_t)aid_scaled_integer_f80(stream, 0x0017f5bdu, 1u);

    read_text_line_9d1e8(stream); /* identifier, copied without padding */
    AID_ROW_GUARD(stream, special_group ? 0x00001a0cu : 0x0000157cu);
    read_next_token_9d278(stream);
    read_next_token_9d278(stream);
    AID_NAME_GUARD(stream, special_group ? 0x00001a32u : 0x000015a5u);
    copy_string_9d749(rec, stream + 0x400u);
}

/* 0x1202..0x162c: seven ordinary groups numbered 1..7. Each group has
 * up to five rows (Option) and ten associations per row (Seqs). An arbitrary
 * other terminator ends a group. The global association index advances
 * across every group and continues into the subsequent special section. */
static uint32_t read_aid_regular_groups_f80(ef_addr32 stream)
{
    uint32_t group, row, column, object_index = 0u;
    ef_addr32 token = stream + 0x400u;

    read_text_line_9d1e8(stream);
    AID_ROW_GUARD(stream, 0x0000120eu);
    read_text_line_9d1e8(stream);
    AID_ROW_GUARD(stream, 0x00001217u);
    for (group = 1u; group < 8u; ++group) {
        ef_addr32 grid = 0x001961f8u + group * 0x33u;
        read_text_line_9d1e8(stream); /* group heading */
        AID_ROW_GUARD(stream, 0x00001238u);
        row = 0u;
        do {
            read_text_line_9d1e8(stream); /* option heading */
            AID_ROW_GUARD(stream, 0x00001244u);
            read_next_token_9d278(stream);
            column = 0u;
            do {
                AID_COUNT_GUARD(stream, object_index, row,
                                                  column, 0x00001252u);
                read_aid_association_object_f80(stream, object_index, 0u);
                EF_U8(grid + 1u + row * 10u + column) = (uint8_t)object_index;
                ++object_index;
                read_text_line_9d1e8(stream);
                AID_ROW_GUARD(stream, 0x000015cbu);
                read_next_token_9d278(stream);
                ++column;
            } while (ascii_stricmp_9d524(token, 0x0017f4d4u) == 0);
            EF_U8(grid) = (uint8_t)++row;
        } while (ascii_stricmp_9d524(token, 0x0017f4dcu) == 0);
    }
    return object_index;
}

/* 0x162c..0x1ab6: two special groups keyed to the 27 0x1e-stride names
 * starting at 0x120d31. The first key follows a heading token; the second
 * key follows the previous group's terminal marker on the *same* line.
 * The grids use the same five-by-ten shape but begin two bytes into each
 * 0x34-byte record (key + count instead of a single count byte). */
static void read_aid_special_groups_f80(ef_addr32 stream, uint32_t object_index)
{
    uint32_t group, row, column;
    int16_t name_index;
    ef_addr32 token = stream + 0x400u;

    read_text_line_9d1e8(stream);
    AID_ROW_GUARD(stream, 0x00001633u);
    read_next_token_9d278(stream);
    for (group = 0u; group < 2u; ++group) {
        ef_addr32 grid = 0x00196190u + group * 0x34u;
        read_next_token_9d278(stream);
        for (name_index = 0; ; ++name_index) {
            if (ascii_stricmp_9d524(
                  0x00120d31u + (uint32_t)name_index * 0x1eu, token) == 0)
                break;
            if (name_index == 27) {
#if defined(__WATCOMC__)
                guest_callptr3_x(g_gui_error_hook, 0x0017f4e4u,
                                 token, EF_U32(stream + 0x552u));
#else
                guest_tactcom_aid_unknown_special_f80(stream);
#endif
            }
        }
        EF_U8(grid) = (uint8_t)name_index;

        read_text_line_9d1e8(stream); /* special group heading */
        AID_ROW_GUARD(stream, 0x000016c2u);
        row = 0u;
        do {
            read_text_line_9d1e8(stream); /* option heading */
            AID_ROW_GUARD(stream, 0x000016ceu);
            read_next_token_9d278(stream);
            column = 0u;
            do {
                AID_COUNT_GUARD(stream, object_index, row,
                                                  column, 0x000016dcu);
                read_aid_association_object_f80(stream, object_index, 1u);
                EF_U8(grid + 2u + row * 10u + column) = (uint8_t)object_index;
                ++object_index;
                read_text_line_9d1e8(stream);
                /* At 0x1a58 the original tokenizes even an empty EOF
                 * line. It ends the last group, but the first group still
                 * needs a line carrying the next special key. */
                if (group == 0u)
                    AID_ROW_GUARD(stream, 0x00001a58u);
                read_next_token_9d278(stream);
                ++column;
            } while (ascii_stricmp_9d524(token, 0x0017f4d4u) == 0);
            EF_U8(grid + 1u) = (uint8_t)++row;
        } while (ascii_stricmp_9d524(token, 0x0017f4dcu) == 0);
    }
}

static void read_aid_data(ef_addr32 frame, ef_addr32 stream)
{
    uint32_t handle, i;

    init_aid_data_tables_f80();
    build_default_path_9c980(frame);
    strcat_9ca57(frame, 0x0017f3c4u);
#if defined(__WATCOMC__)
    handle = open_resource_9ccb8(frame);
    if (handle == UINT32_MAX)
        guest_callptr2_x(g_gui_error_hook, 0x0017f3d4u, frame);
    else
        stream = new_stream_9d114(handle);
#else
    handle = guest_fn_9ccb8(frame);
    EF_U32(frame + 0x70u) = handle;
    if (handle == UINT32_MAX)
        guest_callptr2_x(g_gui_error_hook, 0x0017f3d4u, frame);
    stream = new_stream_9d114(handle);
#endif
    read_text_line_9d1e8(stream); /* first mapping block heading */
    for (i = 0; i < 27u; ++i) {
        read_text_line_9d1e8(stream);
        AID_ROW_GUARD(stream, 0x00001171u);
        read_next_token_9d278(stream);
        read_next_token_9d278(stream);
        EF_U8(0x00196fcau + i) = (uint8_t)parse_int(stream + 0x400u);
    }

    read_text_line_9d1e8(stream); /* second mapping block heading */
    for (i = 0; i < 8u; ++i) {
        read_text_line_9d1e8(stream);
        AID_ROW_GUARD(stream, 0x000011cbu);
        read_next_token_9d278(stream);
        read_next_token_9d278(stream);
        EF_U8(0x00196390u + i) = (uint8_t)parse_int(stream + 0x400u);
    }
    i = read_aid_regular_groups_f80(stream);
    read_aid_special_groups_f80(stream, i);
#if defined(__WATCOMC__)
    free_text_stream(stream);
    close_request_9ce84(handle);
#else
    guest_tactcom_view_release_stream_9d088(stream);
    guest_tactcom_view_close_handle_9ce84(handle);
#endif
    reset_selection_state_1ad8();
}


#if defined(__WATCOMC__)
/* 0x00000f80: load views/aid2.dat and reset the selector. EBX supplies
 * the stream only if the resource-open error callback returns. */
void read_aid_data_f80(ef_addr32 fallback_stream)
{
    char path[100];
    read_aid_data(ef_guest_address(path), fallback_stream);
}
#else
void read_aid_data_prefix_f80(ef_addr32 frame)
{
    read_aid_data(frame, 0u);
}
#endif

typedef struct EF_PACKED ef_aid_reference_record {
    int32_t x;
    uint8_t reserved[4];
    int32_t y;
} ef_aid_reference_record;

typedef struct EF_PACKED ef_aid_weapon_record {
    uint8_t reserved_00[0x18];
    uint8_t kind;
    uint8_t reserved_19[0x29];
    uint8_t target_switch_enabled;
} ef_aid_weapon_record;

EF_STATIC_ASSERT(aid_reference_y_off, offsetof(ef_aid_reference_record, y) == 8);
EF_STATIC_ASSERT(aid_weapon_kind_off, offsetof(ef_aid_weapon_record, kind) == 0x18);
EF_STATIC_ASSERT(aid_weapon_switch_off, offsetof(ef_aid_weapon_record, target_switch_enabled) == 0x42);

#ifdef __WATCOMC__
static int32_t truncate_aid_coordinate(double value);
#pragma aux truncate_aid_coordinate = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_aid_coordinate(double value)
{
    if (!(value >= -2147483648.0 && value < 2147483648.0))
        return (-2147483647 - 1);
    return (int32_t)value;
}
#endif

static void retarget_aid_weapon(void)
{
    const ef_aid_weapon_record *weapon = ef_guest_memory_ptr(g_aid_weapon);

    if (g_aid_weapon == 0 || g_aid_target_switch_blocked != 0)
        return;

    if (weapon->kind != 0x20 && weapon->kind != 0x1f && weapon->kind != 1 &&
        weapon->target_switch_enabled == 0)
        return;

    /* ORIGINAL BUG: the situation guard can never equal both 3 and 4. */
    if (g_aid_weapon == g_aid_subject) {
        g_aid_weapon = g_aid_target;
        g_aid_subject = g_aid_target;
        g_aid_subject_kind = 3;
    }
    if (g_aid_weapon == g_aid_object) {
        g_aid_weapon = g_aid_target;
        g_aid_object = g_aid_target;
        g_aid_object_kind = 3;
    }
}

/* 0x1cd8, 543 bytes. Advance the aid clocks and refresh the selection when due. */
void update_aid_selection_1cd8(void)
{
    uint16_t ticks = g_simulation_tick_step;

    if (g_player_lost != 0 && g_network_game == 0) {
        const ef_aid_reference_record *player = ef_guest_memory_ptr(g_aid_player);

        g_player_position[1] = (double)(truncate_aid_coordinate(
            player->x * g_aid_reference_scale) >> 8);
        g_player_position[2] = 0.0;
        g_player_position[0] = (double)(truncate_aid_coordinate(
            player->y * g_aid_reference_scale) >> 8);
    }

    g_camera_view_subject = g_aid_subject;
    g_aid_camera_object = g_aid_object;
    if (g_time_acceleration_on != 0)
        ticks /= 5;
    if (g_aid_group_timer_hold == 0)
        g_aid_group_ticks = (uint16_t)(g_aid_group_ticks + ticks);
    g_aid_selector_ticks = (uint16_t)(g_aid_selector_ticks + ticks);
    retarget_aid_weapon();

    if (g_aid_group_ticks >= g_aid_group_interval) {
        select_aid_group_2e04();
        select_active_entry_1f64();
        select_aid_message_20ec();
        if (g_aid_reset_pending != 0)
            reset_selection_3cf0();
    } else if (g_aid_selector_ticks > g_aid_selector_interval) {
        g_aid_selection_changes += refresh_selection_3d74();
        g_aid_selection_changes += update_aid_situation_3668();
        if (g_aid_selection_changes == 0) {
            tick_selector_1ef8();
        } else {
            select_active_entry_1f64();
            select_aid_message_20ec();
            g_aid_selection_changes = 0;
        }
        select_aid_message_20ec();
    }
}
