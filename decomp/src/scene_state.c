/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"
#include <stddef.h>

#ifdef __WATCOMC__
static void call_c4654_stack3(uint32_t first, uint32_t second, uint32_t third);
#pragma aux call_c4654_stack3 parm [eax] [edx] [ebx] \
    modify [eax ebx ecx edx] = \
    "mov ecx,0x000c4654" \
    "push ebx" \
    "push edx" \
    "push eax" \
    "call ecx"
#else
/* Host tests observe the stack-argument matrix routine through its C name. */
static void call_c4654_stack3(uint32_t first, uint32_t second, uint32_t third)
{
    configure_scene_angles((int16_t)first, (int16_t)second, (int16_t)third);
}
#endif

/* 0x0009125c, size 0x3c, 16 distinct caller functions. 0x18ab30 is
 * passed as the *address* of the directory name, never dereferenced here.
 * AX=0 and AX=-1 are explicit missing-key sentinels. */
int16_t scene_lookup_named_word(int32_t key)
{
    int32_t group = lookup_name_value_a1a40(0x18ab30);
    int16_t low_key = (int16_t)key;
    if (group != 0 && low_key != 0 && low_key != -1) {
        ef_addr32 entry = find_scene_named_entry(low_key, group);
        if (entry != 0) {
            return *(const int16_t *)ef_guest_memory_ptr(entry);
        }
    }
    return 0;
}

/* 0x00091298, size 0x1d, callers include 0x918f0 and seven others.
 * The original calls 0x7b16c with EAX=0, EDX=0x21444c, EBX=0x214450.
 * The subtraction wraps modulo 32 bits, not at a C signed overflow trap. */
int32_t scene_metric_remaining(void)
{
    int32_t value = evaluate_scene_metric(0, g_camera_ground_position[0], g_camera_ground_position[1]);
    return (int32_t)(0xfffffffeu - (uint32_t)value);
}

/* 0x000918f0, size 0x1e, seven independent caller functions. The EAX
 * input is overwritten before 0x91298 and has no effect on the predicate;
 * EDX is preserved in ECX for a signed >= comparison. */
uint8_t scene_metric_reaches_threshold(int32_t ignored, int32_t threshold)
{
    (void)ignored;
    return (uint8_t)(scene_metric_remaining() >= threshold);
}

/* 0x00091910, size 0x49, 13 distinct callers. Three original 32-bit
 * inputs are copied to two places; their signed high words are mirrored
 * to 16-bit slots 4 bytes apart without overwriting the gap bytes. */
void set_scene_input_triplet(int32_t x, int32_t y, int32_t z)
{
    g_scene_input_triplet.x = x;
    g_scene_input_triplet.y = y;
    g_scene_input_triplet.z = z;
    g_scene_input_high.x = (int16_t)((uint32_t)x >> 16);
    g_scene_input_high.y = (int16_t)((uint32_t)y >> 16);
    g_scene_input_high.z = (int16_t)((uint32_t)z >> 16);
    g_scene_runtime_triplet[2] = x;
    g_scene_runtime_triplet[1] = y;
    g_scene_runtime_triplet[0] = z;
}

/* 0x0009195c, size 0x3f, 14 distinct callers. Watcom passes x/y/z
 * in AX/DX/BX; the original calls a stack-argument matrix routine, then
 * copies the low 16 bits of its three incoming values to 0x2144a4..a8. */
void set_scene_angles(int16_t x, int16_t y, int16_t z)
{
    call_c4654_stack3((uint32_t)(int32_t)z,
                      (uint32_t)(int32_t)y,
                      (uint32_t)(int32_t)x);
    g_scene_last_angles[0] = x;
    g_scene_last_angles[1] = y;
    g_scene_last_angles[2] = z;
}

/* 0x00091acc, size 0x2d, 14 distinct callers. Probe 0x913dc with
 * EAX=255, EDX=2, EBX=left, ECX=right; invoke 0x91afc only for
 * returned unsigned AL values 0 or 1. */
void request_scene_pair(int32_t left, int32_t right)
{
    uint8_t status = step_view_transition_913dc(0xff, 2);
    if (status < 2) {
        perform_scene_pair_request((int16_t)left, (int16_t)right);
    }
}

/* 0x00091c20, size 0x13, caller functions 0x91c48, 0x91c9c,
 * 0x91d30. Both words are zeroed; +0x2144ac is also the high signed
 * half of a dword at +0x2144aa. */
void clear_scene_event_counters(void)
{
    g_scene_event_counters.count = 0;
    g_scene_event_counters.secondary = 0;
}

/* 0x00091c48, size 0x50, 12 distinct caller functions. Control codes
 * 15/16 re-arm the history, then a signed high-word bound <10 controls
 * insertion. There is deliberately no lower-bound test on the counter. */
void record_scene_event(int32_t packed_event)
{
    if (g_view_mode == 15 || g_view_mode == 16) {
        g_view_snap_frames = 1;
        clear_scene_event_counters();
    }
    if (g_scene_event_counters.count < 10) {
        int16_t slot = g_scene_event_counters.count;
        g_scene_event_history[slot] = (int16_t)packed_event;
        g_scene_event_counters.count = (int16_t)(uint16_t)(slot + 1);
    }
    scene_event_callback();
}

/* 0x8bde0, 6 bytes. Set the current scene node. */
void set_current_scene_node(uint32_t value)
{
    g_current_scene_node = value;
}

/* 0x92f10, 135 bytes. Reset the scene record from the current object and the scene angle record. */
void reset_scene_record_92f10(void)
{
    ef_addr32 object;

    if (g_scene_scan_cursor == 0)
        scan_nodes_near_unit_18a68();
    object = guest_lookup_object_8ffe8((int16_t)g_scene_scan_cursor);
    g_player_height = (int32_t)g_player_eye_z;
    init_bounds_d0b68(0x00214404u);
    if (object != 0) {
        g_scene_camera_position[0] = EF_U32(object);
        g_scene_camera_position[1] = EF_U32(object + 4u);
        g_scene_camera_position[2] = EF_U32(object + 8u);
        if (scene_lookup_named_word(EF_S32(object + 0x1eu) >> 16) != 0)
            g_view_data_word = (uint16_t)scene_lookup_named_word(EF_S32(object + 0x1eu) >> 16);
    }
    init_bounds_d0b68(0x00214378u);
    update_chase_camera_9357c();
}

/* 0x940e0, 8 bytes. Whether the scene record pointer is unset. */
uint8_t scene_record_unset_940e0(void)
{
    return g_scene_subject == 0;
}

/* 0x89140, 33 bytes. Record dword +0x26 plus a double constant, truncated
 * toward zero through the 0x9d72c rounding helper, stored back; then 0x89924. */
void adjust_record_scalar(ef_addr32 record)
{
    double value = (double)EF_S32(record + 0x26u) + 2152.230971128609;
    EF_S32(record + 0x26u) = (int32_t)value;
    guest_after_scalar_adjust(record);
}

typedef struct EF_PACKED ef_scene_scatter_source {
    ef_scene_subject pose;
    uint8_t reserved_12[6];
    uint8_t kind;
    uint8_t reserved_19[0x0d];
    uint32_t scalar;
    uint8_t reserved_2a[0x21];
    ef_addr32 owner;
} ef_scene_scatter_source;

EF_STATIC_ASSERT(scene_scatter_kind_off, offsetof(ef_scene_scatter_source, kind) == 0x18);
EF_STATIC_ASSERT(scene_scatter_scalar_off, offsetof(ef_scene_scatter_source, scalar) == 0x26);
EF_STATIC_ASSERT(scene_scatter_owner_off, offsetof(ef_scene_scatter_source, owner) == 0x4b);

#ifdef __WATCOMC__
static int32_t truncate_scene_coordinate(double value);
#pragma aux truncate_scene_coordinate = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_scene_coordinate(double value)
{
    if (!(value >= -2147483648.0 && value < 2147483648.0))
        return INT32_MIN;
    return (int32_t)value;
}
#endif

/* 0x89164, 473 bytes. Scatter type-16 scene records around the source. */
void scatter_scene_records_89164(ef_addr32 source)
{
    const ef_scene_scatter_source *record;
    volatile double heading;
    uint32_t ground;
    int32_t spread;
    unsigned count;
    unsigned index;

    if (source == 0)
        return;

    refresh_record_selection(source);
    record = ef_guest_memory_ptr(source);
    count = record->kind == 0x0fu ? 70u : 14u;
    heading = (int16_t)record->pose.yaw * g_scene_scatter_pi * g_scene_scatter_heading_scale;
    ground = cell_distance_at_7b16c(0u, record->pose.position[0] >> 8,
                                   record->pose.position[2] >> 8);
    spread = ((int32_t)(0u - ground) / 150 + 2000) * 9;

    for (index = 0; index < count; ++index) {
        ef_addr32 owner = record->owner;
        uint32_t scalar = record->scalar;
        int32_t roll = (int16_t)record->pose.roll;
        int32_t yaw = (int16_t)record->pose.yaw;
        int32_t pitch = (int16_t)record->pose.pitch;
        int32_t radial_y = (int32_t)(uint16_t)guest_random_word() % (spread * 2) - spread;
        volatile double base_y = radial_y * cos_b45a2(heading) + record->pose.position[2];
        volatile double sine = sin_b45ac(heading);
        int32_t jitter_y = (uint16_t)guest_random_word() % 8000;
        int32_t y = truncate_scene_coordinate(jitter_y + base_y + g_scene_scatter_horizontal_bias);
        uint32_t z = (uint32_t)record->pose.position[1] + (uint16_t)guest_random_word() % 5000 - 2500u;
        int32_t radial_x = (int32_t)(uint16_t)guest_random_word() % (spread * 2) - spread;
        volatile double base_x = radial_x * sine + record->pose.position[0];
        int32_t jitter_x = (uint16_t)guest_random_word() % 8000;
        int32_t x = truncate_scene_coordinate(jitter_x + base_x + g_scene_scatter_horizontal_bias);

        create_unit_87db8((uint32_t)x, z, (uint32_t)y, (uint32_t)pitch,
                          (uint32_t)yaw, (uint32_t)roll, scalar, 0x10u, 0u, owner);
    }
}

/* 0x89960, 48 bytes. Clear byte 0x12d7b3; if byte 0x125847 is set call
 * 0x9e508(high word of dword +0x2c, 4); then 0x8a318(record). */
void finish_record_89960(ef_addr32 record)
{
    g_ui_active_record_scan_latch = 0;
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_S32(record + 0x2cu) >> 16, 4);
    step_flight_object_8a318(record);
}

/* 0x8bdd4, 11 bytes. Restore the page point hook from dword 0x20f420. */
void restore_page_point_hook(void)
{
    g_page_point_request_hook = EF_U32(0x0020f420u);
}

/* 0x91238, 33 bytes. Byte 0x12db9e = 0x35, word 0x21449c = 1, 0xd0b68(0x12dbec). */
void begin_mode_35(void)
{
    g_view_mode = 0x35;
    g_scene_change_pending = 1;
    guest_runtime_acquire(0x0012dbecu);
}

/* 0x919b8, 25 bytes. If mode byte 0x12db9e is 0x36 call 0xdc334(1, 1). */
void end_mode_36(void)
{
    if (g_view_mode == 0x36)
        guest_mode_36_hook(1, 1);
}

/* 0x91c34, 17 bytes. AL = word 0x2144ae != word 0x2144ac. */
uint8_t scene_words_differ(void)
{
    return (uint8_t)((uint16_t)g_scene_event_counters.secondary != (uint16_t)g_scene_event_counters.count);
}

/* 0x94194, 39 bytes. Clear words 0x12dba0/0x12dba6; run 0x91df4, 0x9202c,
 * 0x93a8c, then request a scene refresh. */
void reset_scene_update_94194(void)
{
    g_view_distance = 0;
    g_view_offset[2] = 0;
    nudge_view_orientation_91df4();
    recompute_scene_extents_9202c();
    update_offset_camera_93a8c();
    request_scene_refresh();
}

/* 0x941bc, 39 bytes. Identical body to 0x94194 at a second entry point. */
void reset_scene_update_941bc(void)
{
    g_view_distance = 0;
    g_view_offset[2] = 0;
    nudge_view_orientation_91df4();
    recompute_scene_extents_9202c();
    update_offset_camera_93a8c();
    request_scene_refresh();
}

/* 0x94948, 11 bytes. Forward record and its dword +0x30 to 0x9457c. */
uint32_t forward_record_field_30(ef_addr32 record)
{
    return guest_record_field_30(record, EF_U32(record + 0x30u));
}

/* 0x94ce8, 31 bytes. Clear three words 0x12dba2/a4/a6 then call 0x94a74. */
void reset_scene_words_and_update(void)
{
    g_view_offset[2] = 0;
    g_view_offset[1] = 0;
    g_view_offset[0] = 0;
    update_tracked_camera_94a74();
}

/* 0x94ffc, 28 bytes. Signed high word of dword 0x21449e selects a filtered
 * object; if found store it at 0x214458 and call 0x94d08. All paths fall
 * through into 0x95018. */
void select_scene_object(void)
{
    ef_addr32 object = lookup_filtered_indexed_object((int16_t)EF_S16(0x002144a0u));
    if (object != 0) {
        g_scene_subject = object;
        guest_scene_apply();
    }
    request_scene_refresh();
}
