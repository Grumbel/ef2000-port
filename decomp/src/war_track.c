/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The watched flight's track and its marks on the war map. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x2e494, 681 bytes. Append the current position of the tracked group (S16 0x1f71cc, 0xca-byte records at 0x19bb58; doubles at +0x69 and +0x61 scaled by 0xb4250, y mirrored as 0x190 - y) to the 10-byte sample table at 0x1a3650 (count at 0x126550, limit 0x1f3) together with the three words at 0x12583c..0x125840; when the new point lies within one unit of the previous sample only the three trailing words of that sample are overwritten. Skipped when 0x126518 or 0x1a666b is set or the group is 0xff. */
static int32_t scaled_double_2e494(ef_addr32 addr)
{
    union {
        uint32_t w[2];
        double d;
    } v;

    v.w[0] = EF_U32(addr);
    v.w[1] = EF_U32(addr + 4u);
    return double_to_scaled_b4250(v.d);
}

static void append_track_sample_2e494(void)
{
    int32_t group = g_watched_group;
    uint32_t sample;
    uint32_t scaledX;
    uint32_t scaledY;

    scaledX = (uint32_t)scaled_double_2e494(ef_guest_address(&EF_FLIGHT_GROUP(group)->position[1]));
    sample = 0x001a3650u + (uint32_t)((int32_t)g_war_track_count * 10);
    EF_U16(sample) = (uint16_t)scaledX;
    group = g_watched_group;
    scaledY = 0x190u - (uint32_t)scaled_double_2e494(ef_guest_address(EF_FLIGHT_GROUP(group)->position));
    sample = 0x001a3650u + (uint32_t)((int32_t)g_war_track_count * 10);
    EF_U16(sample + 2u) = (uint16_t)scaledY;
    EF_U16(sample + 4u) = g_mission_hour;
    EF_U16(sample + 6u) = g_mission_minute;
    EF_U16(sample + 8u) = g_mission_second;
    g_war_track_count = (uint16_t)((uint16_t)g_war_track_count + 1u);
}

void record_track_sample_2e494(void)
{
    int32_t count = g_war_track_count;
    int32_t group;

    if (count >= 0x1f3 || g_flight_finished != 0u || g_local_player != 0u)
        return;
    group = g_watched_group;
    if (group == 0xff)
        return;
    if ((uint16_t)g_war_track_count == 0u) {
        append_track_sample_2e494();
        return;
    }
    {
        uint32_t prev = 0x001a3650u + (uint32_t)((count - 1) * 10);
        int16_t prevX = (int16_t)EF_U16(prev);
        int16_t prevY = (int16_t)EF_U16(prev + 2u);
        ef_flight_group *rec = EF_FLIGHT_GROUP(group);
        int32_t nx = scaled_double_2e494(ef_guest_address(&rec->position[1]));
        int32_t ny;

        rec = EF_FLIGHT_GROUP(g_watched_group);
        ny = 0x190 - scaled_double_2e494(ef_guest_address(rec->position));
        if (abs_a28f2((int32_t)prevX - (int16_t)nx) > 1u || abs_a28f2((int32_t)prevY - (int16_t)ny) > 1u) {
            append_track_sample_2e494();
            return;
        }
        prev = 0x001a3650u + (uint32_t)(((int32_t)g_war_track_count - 1) * 10);
        EF_U16(prev + 4u) = g_mission_hour;
        EF_U16(prev + 6u) = g_mission_minute;
        EF_U16(prev + 8u) = g_mission_second;
    }
}

/* 0x418c4, 210 bytes. When the input-state copy (0xd530) leaves its flag byte zero and either 0x19769a or 0x126576 is set, walk the OBJ records (count word +0x1c, array at +0x20, stride 0x19): store each record's first word and 0x190 minus its word at +4 into the 5-byte table at 0x1a4aa0 (+0 previous record's byte at +0x18, +1/+3 the two words) and call 0x4161c with ARG, the index, the byte, the word and the second value. */
void draw_segment_records_418c4(ef_addr32 obj, int16_t arg)
{
    uint16_t input_a;
    uint16_t input_b;
    uint8_t flag;
    int16_t i;
    int16_t count;
    const ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(obj);

    copy_runtime_input_state(ef_guest_address(&input_a), ef_guest_address(&input_b),
                             ef_guest_address(&flag));
    if (flag != 0u)
        return;
    if ((uint16_t)g_target_window_open == 0u && g_campaign_step_state == 0u)
        return;
    count = flight->waypoint_count;
    g_war_marker_count = (uint16_t)count;
    if (flight->waypoints == 0u || count <= 0)
        return;
    for (i = 0; i < count; i = (int16_t)(i + 1)) {
        const ef_mission_waypoint *waypoint = EF_MISSION_WAYPOINT(flight, i);
        uint16_t first = (uint16_t)waypoint->x;
        uint16_t second = (uint16_t)(0x190u - (uint16_t)waypoint->y);
        uint32_t slot = 0x001a4aa0u + (uint32_t)((int32_t)i * 5);
        uint8_t byte;

        EF_U16(slot + 1u) = first;
        EF_U16(slot + 3u) = second;
        if (i > 0)
            byte = EF_MISSION_WAYPOINT(flight, i - 1)->action;
        else
            byte = EF_MISSION_WAYPOINT(flight, 0)->action;
        EF_U8(slot) = byte;
        guest_fn_4161c((int32_t)arg, (int32_t)i, byte, (int16_t)first, (int16_t)second);
        count = flight->waypoint_count;
    }
}
