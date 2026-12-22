/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Projecting the world objects near the camera into view space and
 * recording the visible ones as contacts (0x62b84), the same for the
 * active scene nodes (0x62edc), and ranking the aircraft contacts
 * (0x633ac). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define OBJECT_LIST          EF_U32(0x0020f160u)
#define OBJECT_LIST_END      EF_U32(0x0020f164u)
#define OBJECT_NEXT          0x34u
#define OBJECT_POS           0x00u  /* three int32, 24.8 fixed point */
#define OBJECT_TYPE          0x18u  /* byte: index into the type table */
#define OBJECT_ID_HIGH       0x50u  /* byte */
#define OBJECT_ID_LOW        0x51u  /* word */

#define TYPE_CLASS(type)     EF_U8(0x0012bc97u + (uint32_t)(type) * 0x91u)
#define CLASS_NONE           0u
#define CLASS_SECOND         2u
#define CLASS_HIDDEN         4u

#define CAMERA_X             EF_S32(0x001a5becu)
#define CAMERA_Y             EF_S32(0x001a5bf0u)
#define CAMERA_Z             EF_S32(0x001a5be8u)
#define RANGE_SQUARED        EF_S32(0x001a7d10u)
#define VIEW_MODE            EF_U8(0x001a81e2u)  /* 1: plain rotation; nonzero: debug range check */
#define DEBUG_LIMIT          EF_S32(0x001a7d24u)
#define DEBUG_TEXT_Y         EF_S16(0x001a81c6u)

#define ROLL_INDEX           EF_U8(0x0012823fu)
#define ROLL_ANGLES          0x00128278u  /* 4-byte records, angle word first */
#define FOV_X                EF_S16(0x00128214u)
#define FOV_Y                EF_S16(0x00128216u)
#define FOV_SCALE            0x001a7c5cu  /* int16 per half field of view */
#define FOV_DEPTH            0x234

#define SCREEN_WIDTH         EF_U32(0x0015b744u)
#define SCREEN_HEIGHT        EF_U32(0x0015b748u)

#define CONTACT_COUNT        EF_S16(0x001a81c2u)
#define MAX_CONTACTS         0x31
#define CONTACT_VIEW         0x001a79a8u  /* three int32 per contact */
#define CONTACT_RECORDS      0x001a7d28u  /* 0x17 bytes per contact */
#define CONTACT_RECORD_SIZE  0x17u

static int32_t fov_limit(int16_t fov, int32_t depth)
{
    return (int32_t)EF_S16(FOV_SCALE + 2u * (uint32_t)(int32_t)(fov / 2)) * depth / FOV_DEPTH;
}

/* Clip to the screen and print the out-of-range view vector. */
static void report_far_contact(const int32_t *view)
{
    int32_t limit = DEBUG_LIMIT;

    store_four_dwords_17cf9c(0, SCREEN_WIDTH - 1u, 0, SCREEN_HEIGHT - 1u);
    draw_formatted_text_mode_48bb0(0, 0, 0x28, DEBUG_TEXT_Y, 0x0012ff73u,
                                   (int32_t)abs_a28f2(view[0]) - limit, (int32_t)abs_a28f2(view[1]) - limit,
                                   (int32_t)abs_a28f2(view[2]) - limit, abs_a28f2(view[0]), abs_a28f2(view[1]),
                                   abs_a28f2(view[2]));
    DEBUG_TEXT_Y += 10;
}

/* 0x62b84, 853 bytes. For every object of the list whose type class is
 * set and not hidden, within range of the camera (squared distance in
 * 1/64 units), rotate the camera-relative position into view space (with
 * the roll of the current view unless the view mode is 1). In debug mode
 * a vector beyond the debug limit is printed instead. A contact in front
 * of the camera and inside the field of view is recorded, up to 49. */
void collect_view_contacts_62b84(void)
{
    ef_addr32 object;
    int32_t view[3], rel[3];
    int16_t turned[2];
    uint8_t second;

    for (object = EF_U32(OBJECT_LIST + OBJECT_NEXT); object != OBJECT_LIST_END;
         object = EF_U32(object + OBJECT_NEXT)) {
        uint8_t class = TYPE_CLASS(EF_U8(object + OBJECT_TYPE));
        int32_t depth;

        rel[0] = ((EF_S32(object + OBJECT_POS) >> 8) - CAMERA_X) / 64;
        rel[1] = ((EF_S32(object + OBJECT_POS + 4u) >> 8) - CAMERA_Y) / 64;
        rel[2] = ((EF_S32(object + OBJECT_POS + 8u) >> 8) - CAMERA_Z) / 64;
        if (class == CLASS_NONE || class == CLASS_HIDDEN)
            continue;
        if ((int32_t)((uint32_t)(rel[1] * rel[1]) + (uint32_t)(rel[0] * rel[0]) + (uint32_t)(rel[2] * rel[2])) >=
            RANGE_SQUARED)
            continue;

        if (VIEW_MODE == 1u) {
            rotate_vector_6456c(ef_guest_address(rel));
            view[0] = rel[0];
            view[1] = rel[1];
            view[2] = rel[2];
        } else {
            rotate_vector_64618(ef_guest_address(rel));
            view[0] = rel[0];
            view[1] = rel[1];
            view[2] = rel[2];
            load_sincos_dc7bc(EF_U16(ROLL_ANGLES + (uint32_t)ROLL_INDEX * 4u));
            rotate_point_dc7e4(ef_guest_address(turned), (int16_t)view[1], (int16_t)view[2]);
            view[1] = turned[0];
            view[2] = turned[1];
        }
        second = TYPE_CLASS(EF_U8(object + OBJECT_TYPE)) == CLASS_SECOND;

        if (VIEW_MODE != 0u && ((int32_t)abs_a28f2(view[0]) > DEBUG_LIMIT || (int32_t)abs_a28f2(view[1]) > DEBUG_LIMIT ||
                                (int32_t)abs_a28f2(view[2]) > DEBUG_LIMIT)) {
            report_far_contact(view);
            continue;
        }
        depth = view[2];
        if (depth < 0)
            continue;
        if ((int32_t)abs_a28f2(view[0]) >= fov_limit(FOV_X, depth))
            continue;
        if ((int32_t)abs_a28f2(view[1]) >= fov_limit(FOV_Y, depth))
            continue;
        if (CONTACT_COUNT >= MAX_CONTACTS)
            continue;
        {
            uint32_t n = (uint32_t)(int32_t)CONTACT_COUNT;
            ef_addr32 record = CONTACT_RECORDS + n * CONTACT_RECORD_SIZE;

            EF_S32(CONTACT_VIEW + n * 12u) = view[0];
            EF_S32(CONTACT_VIEW + n * 12u + 4u) = view[1];
            EF_S32(CONTACT_VIEW + n * 12u + 8u) = view[2];
            EF_U8(record + 0x0au) = 0xff;
            EF_U16(record + 0x00u) = 0;
            EF_U8(record + 0x08u) = 0;
            EF_U16(record + 0x0cu) =
                (uint16_t)(((uint32_t)EF_U8(object + OBJECT_ID_HIGH) << 12) + EF_U16(object + OBJECT_ID_LOW));
            EF_U8(record + 0x0bu) = (uint8_t)(second + 3u);
            CONTACT_COUNT++;
        }
    }
}

#define NODE_STATE           0x3au  /* byte */
#define NODE_STATE_ACTIVE    0x1bu
#define NODE_FLAGS           0x30u  /* byte */
#define NODE_DESTROYED       0x01u
#define NODE_HIDDEN          0x02u
#define NODE_ID              0x16u  /* word */
#define NODE_OWNER           0x34u  /* pointer; side word at +0x1d */
#define OWNER_SIDE           0x1du
#define PLAYER_SIDE          EF_U16(0x00197250u)
#define SIDE_NEUTRAL         4
#define SELECTED_OBJECT      EF_U32(0x001a821cu)
#define FAR_NODE_TEXT        0x0012ffb5u

/* 0x62edc, 702 bytes. For every active scene node (0x9065c) within range
 * of the camera, rotate the camera-relative position (1/64 units) into
 * view space and drop its height. A node beyond the debug limit prints
 * a notice instead. A node in front of the camera, inside the
 * horizontal field of view, not destroyed or hidden and not blocked by
 * the line-of-sight check is recorded as a contact, up to 49. It records
 * whether the node belongs to the player's side (unless that side is
 * neutral), whether it is the selected object, its squared view distance
 * and its id, which also goes into the history. */
void collect_node_contacts_62edc(void)
{
    ef_addr32 node = 0;
    int32_t rel[3], view[3];

    while ((node = next_scene_node(node)) != 0u) {
        uint32_t n;
        ef_addr32 record;
        int32_t limit;

        if (EF_U8(node + NODE_STATE) < NODE_STATE_ACTIVE)
            continue;
        rel[0] = ((EF_S32(node + OBJECT_POS) >> 8) - CAMERA_X) / 64;
        rel[1] = ((EF_S32(node + OBJECT_POS + 4u) >> 8) - CAMERA_Y) / 64;
        rel[2] = ((EF_S32(node + OBJECT_POS + 8u) >> 8) - CAMERA_Z) / 64;
        if ((int32_t)((uint32_t)(rel[0] * rel[0]) + (uint32_t)(rel[1] * rel[1]) + (uint32_t)(rel[2] * rel[2])) >=
            RANGE_SQUARED)
            continue;
        rotate_vector_6456c(ef_guest_address(rel));
        view[0] = rel[0];
        view[1] = 0;
        view[2] = rel[2];

        limit = DEBUG_LIMIT;
        if (limit < view[0] || limit < 0 || view[2] > limit) {
            draw_formatted_text_mode_48bb0(1, 0, 0x28, 0, FAR_NODE_TEXT);
            continue;
        }
        if (view[2] < 0)
            continue;
        if (EF_U8(node + NODE_FLAGS) & (NODE_DESTROYED | NODE_HIDDEN))
            continue;
        if ((int32_t)abs_a28f2(view[0]) >= fov_limit(FOV_X, view[2]))
            continue;
        if ((int32_t)abs_a28f2(view[1]) >= fov_limit(FOV_Y, view[2]))
            continue;
        if (CONTACT_COUNT >= MAX_CONTACTS)
            continue;
        if (request_los_66d80(node) != 0u)
            continue;

        n = (uint32_t)(int32_t)CONTACT_COUNT;
        record = CONTACT_RECORDS + n * CONTACT_RECORD_SIZE;
        EF_S32(CONTACT_VIEW + n * 12u) = view[0];
        EF_S32(CONTACT_VIEW + n * 12u + 4u) = view[1];
        EF_S32(CONTACT_VIEW + n * 12u + 8u) = view[2];
        if (PLAYER_SIDE == EF_U16(EF_U32(node + NODE_OWNER) + OWNER_SIDE))
            EF_U8(record + 0x09u) = (int16_t)PLAYER_SIDE != SIDE_NEUTRAL;
        else
            EF_U8(record + 0x09u) = 0;
        EF_U8(record + 0x08u) = node == SELECTED_OBJECT;
        EF_U8(record + 0x0au) = 0xff;
        EF_S32(record + 0x0eu) = (int32_t)((uint32_t)(view[1] * view[1]) + (uint32_t)(view[0] * view[0]) +
                                           (uint32_t)(view[2] * view[2]));
        EF_U16(record + 0x0cu) = EF_U16(node + NODE_ID);
        EF_U8(record + 0x0bu) = 2;
        push_history_6319c(EF_U16(node + NODE_ID));
        CONTACT_COUNT++;
    }
}

#define CONTACT_RANK         0x0au  /* byte: place in the ranked list */
#define CONTACT_KIND         0x0bu  /* byte */
#define CONTACT_ID           0x0cu  /* word */
#define CONTACT_SCORE        0x12u  /* int32 */
#define CONTACT_CLASS        0x16u  /* byte */
#define KIND_AIRCRAFT        1u
#define CLASS_PRIORITY       2u
#define PRIORITY_ONLY        EF_U8(0x001a81e4u)
#define RANKED               0x001a7c00u  /* 8-byte entries: kind, contact, id word, score */
#define RANKED_MAX           6
#define RANKED_COUNT         EF_S16(0x001a81d6u)
#define RANKED_TOP_ID        EF_U16(0x001a81acu)
#define RANKED_CHANGED       EF_U8(0x001a81e3u)

static void rank_contact(int16_t place, int16_t contact)
{
    ef_addr32 entry = RANKED + (uint32_t)((int32_t)place * 8);
    ef_addr32 record = CONTACT_RECORDS + (uint32_t)(int32_t)contact * CONTACT_RECORD_SIZE;

    EF_U8(entry + 1u) = (uint8_t)contact;
    EF_U16(entry + 2u) = EF_U16(record + CONTACT_ID);
    EF_U8(entry + 0u) = EF_U8(record + CONTACT_KIND);
    EF_S32(entry + 4u) = EF_S32(record + CONTACT_SCORE);
}

/* 0x633ac, 528 bytes. Rebuild the list of the six aircraft contacts with
 * the highest score, walking the contacts from the last; with the
 * priority filter set only class 2 contacts count. A contact goes before
 * the first entry it beats (pushing the rest down, the sixth falls off)
 * or, if it beats none, at the end while there is room. Each listed
 * contact records its place. The list is flagged changed when it is
 * empty or its first contact differs from the last one. */
void rank_air_contacts_633ac(void)
{
    int16_t contact = CONTACT_COUNT;
    int16_t place, m, i, n;
    ef_addr32 record;
    int placed;

    RANKED_COUNT = 0;
    while (contact != 0) {
        contact--;
        record = CONTACT_RECORDS + (uint32_t)(int32_t)contact * CONTACT_RECORD_SIZE;
        if (EF_U8(record + CONTACT_KIND) != KIND_AIRCRAFT)
            continue;
        if (PRIORITY_ONLY != 0u && EF_U8(record + CONTACT_CLASS) != CLASS_PRIORITY)
            continue;
        placed = 0;
        place = 0;
        if (RANKED_COUNT > 0) {
            for (; place < RANKED_COUNT && !placed; place++) {
                if (EF_S32(record + CONTACT_SCORE) <= EF_S32(RANKED + (uint32_t)((int32_t)place * 8) + 4u))
                    continue;
                placed = 1;
                for (m = RANKED_COUNT; m != 0 && m > place; m--) {
                    if (m < RANKED_MAX) {
                        EF_U32(RANKED + (uint32_t)((int32_t)m * 8)) = EF_U32(RANKED + (uint32_t)((int32_t)m * 8) - 8u);
                        EF_U32(RANKED + (uint32_t)((int32_t)m * 8) + 4u) = EF_U32(RANKED + (uint32_t)((int32_t)m * 8) - 4u);
                    }
                }
                rank_contact(place, contact);
                if (RANKED_COUNT < RANKED_MAX)
                    RANKED_COUNT++;
            }
        }
        if (!placed && place < RANKED_MAX) {
            rank_contact(place, contact);
            RANKED_COUNT++;
        }
    }

    n = RANKED_COUNT;
    for (i = 0; i < n; i++)
        EF_U8(CONTACT_RECORDS + (uint32_t)EF_U8(RANKED + (uint32_t)((int32_t)i * 8) + 1u) * CONTACT_RECORD_SIZE +
              CONTACT_RANK) = (uint8_t)i;
    if (RANKED_COUNT == 0) {
        RANKED_CHANGED = 1;
        RANKED_TOP_ID = 0xffffu;
    } else {
        if (EF_U16(RANKED + 2u) != RANKED_TOP_ID)
            RANKED_CHANGED = 1;
        RANKED_TOP_ID = EF_U16(RANKED + 2u);
    }
}

#define FLIGHTS              EF_U32(0x0019bb58u)
#define FLIGHT_COUNT         EF_S16(0x0019bb5cu)
#define FLIGHT_SIZE          0xcau
#define FLIGHT_SIDE          0x15u  /* word */
#define FLIGHT_ACTIVE        0x20u  /* byte */
#define FLIGHT_SLOTS         0x50u  /* six unit index words */
#define FLIGHT_X             0x61u  /* double */
#define FLIGHT_Z             0x69u  /* double */
#define SLOTS_PER_FLIGHT     6
#define NO_FLIGHT            0xff
#define FLIGHT_NEAR          0x5a870

#define PLAYER_INDEX         EF_S16(0x001f71cau)
#define IGNORED_INDEX        EF_U16(0x001f71d0u)
#define LOCKED_OBJECT        EF_U32(0x001a8210u)
#define HOSTILE_CONTACTS     EF_U16(0x001a81ceu)
#define VIEW_MATRIX          0x001a5bc0u  /* 3x3 int32, 1.15 fixed point */

/* The player's radar: range per aircraft type in km, the azimuth of
 * each view and the scan window. */
#define RADAR_RANGE(type)    EF_S32(0x0012863fu + (uint32_t)(type) * 0xe5u)
#define VIEW_AZIMUTH(view)   (*(double *)ef_guest_memory_ptr(0x00128284u + (uint32_t)(view) * 8u))
#define SCAN_WIDTH           (*(double *)ef_guest_memory_ptr(0x00128224u))
#define SCAN_HEIGHT          (*(double *)ef_guest_memory_ptr(0x0012822cu))
#define RADAR_MODE_SEARCH    1u

#define UNIT_POS             0x00u  /* three int32, 24.8 fixed point */
#define UNIT_ID              0x12u  /* word */
#define UNIT_INDEX           0x16u  /* word */
#define UNIT_TARGET          0x1cu  /* dword */
#define UNIT_FLAGS           0x24u  /* byte */
#define UNIT_FLIGHT          0x28u  /* word */
#define UNIT_TYPE            0xe9u  /* byte */
#define UNIT_DYING           0x04u
#define UNIT_DEAD            0x08u
#define UNIT_HEADING(i)      (*(double *)ef_guest_memory_ptr(unit + 0xa1u + (uint32_t)(i) * 8u))

#define CONTACT_FLAGS        0x08u  /* byte */
#define CONTACT_FRIENDLY     0x09u  /* byte */
#define CONTACT_DISTANCE     0x0eu  /* int32, squared view distance */
#define CONTACT_SELECTED     0x01u
#define CONTACT_ATTACKING    0x02u
#define CONTACT_LOCKED       0x04u

static ef_addr32 flight_record(int16_t flight)
{
    return FLIGHTS + (uint32_t)((int32_t)flight * (int32_t)FLIGHT_SIZE);
}

static int32_t flight_offset(ef_addr32 a, ef_addr32 b, uint32_t field)
{
    return (int32_t)abs_a28f2((int32_t)truncate_9d72c(*(double *)ef_guest_memory_ptr(a + field) -
                                                      *(double *)ef_guest_memory_ptr(b + field)));
}

static int in_radar_scan(ef_addr32 player, int16_t index)
{
    return check_unit_link_candidate_73210(PLAYER_INDEX, index,
                                           (double)(int32_t)(RADAR_RANGE(EF_U8(player + UNIT_TYPE)) * 1000),
                                           VIEW_AZIMUTH(ROLL_INDEX), 0.0, SCAN_WIDTH * 0.5, SCAN_HEIGHT * 0.5,
                                           RADAR_MODE_SEARCH) != 0u;
}

/* The unit's heading vector in view space, three words in 1/100. */
static void store_heading(ef_addr32 record, ef_addr32 unit)
{
    int32_t a = (int32_t)truncate_9d72c(UNIT_HEADING(3) * 100.0);
    int32_t b = (int32_t)truncate_9d72c(UNIT_HEADING(6) * 100.0);
    int32_t c = (int32_t)truncate_9d72c(100.0 * UNIT_HEADING(0));
    int i;

    for (i = 0; i < 3; i++)
        EF_U16(record + 2u + (uint32_t)i * 2u) =
            (uint16_t)((a * EF_S32(VIEW_MATRIX + (uint32_t)i * 4u) + b * EF_S32(VIEW_MATRIX + 12u + (uint32_t)i * 4u) +
                        c * EF_S32(VIEW_MATRIX + 24u + (uint32_t)i * 4u)) >> 15);
}

/* Record UNIT as the next contact with its view vector VIEW. */
static void add_unit_contact(ef_addr32 unit, const int32_t *view)
{
    uint32_t n = (uint32_t)(int32_t)CONTACT_COUNT;
    ef_addr32 record = CONTACT_RECORDS + n * CONTACT_RECORD_SIZE;
    int32_t distance;
    int32_t scale;

    EF_S32(CONTACT_VIEW + n * 12u) = view[0];
    EF_S32(CONTACT_VIEW + n * 12u + 4u) = view[1];
    EF_S32(CONTACT_VIEW + n * 12u + 8u) = view[2];
    EF_U8(record + CONTACT_FLAGS) = unit == SELECTED_OBJECT;
    if (EF_U32(unit + UNIT_TARGET) != 0u)
        EF_U8(record + CONTACT_FLAGS) = (uint8_t)((unit == SELECTED_OBJECT) | CONTACT_ATTACKING);
    if (unit == SELECTED_OBJECT && SELECTED_OBJECT == LOCKED_OBJECT)
        EF_U8(record + CONTACT_FLAGS) |= CONTACT_LOCKED;
    if (PLAYER_SIDE == EF_U16(flight_record(EF_S16(unit + UNIT_FLIGHT)) + FLIGHT_SIDE))
        EF_U8(record + CONTACT_FRIENDLY) = (int16_t)PLAYER_SIDE != SIDE_NEUTRAL;
    else
        EF_U8(record + CONTACT_FRIENDLY) = 0;
    if (EF_U8(record + CONTACT_FRIENDLY) == 0u)
        HOSTILE_CONTACTS++;

    distance = (int32_t)((uint32_t)(view[1] * view[1]) + (uint32_t)(view[0] * view[0]) + (uint32_t)(view[2] * view[2]));
    EF_S32(record + CONTACT_DISTANCE) = distance;
    EF_U8(record + CONTACT_RANK) = 0xff;
    if (EF_U8(record + CONTACT_FRIENDLY) == 0u) {
        /* ORIGINAL QUIRK: 0x66c4 measures the selected object, not this
         * contact, so every hostile contact shares that score. */
        EF_S32(record + CONTACT_SCORE) = current_object_metric_66c4() << 16;
        scale = distance / 80;
        if (scale == 0)
            scale = 1;
        EF_S32(record + CONTACT_SCORE) = EF_S32(record + CONTACT_SCORE) / scale;
    }
    EF_U16(record + 0x00u) = EF_U16(unit + UNIT_ID);
    store_heading(record, unit);
    EF_U16(record + CONTACT_ID) = EF_U16(unit + UNIT_INDEX);
    EF_U8(record + CONTACT_KIND) = KIND_AIRCRAFT;
    EF_U8(record + CONTACT_CLASS) = object_category(unit);
    CONTACT_COUNT++;
}

/* 0x625d8, 1449 bytes. Record the aircraft the player's radar sees as
 * contacts: for every flight within 0x5a870 feet of the player's flight
 * on both axes, every live member of an active flight (other than the
 * player and the ignored unit) that the radar scan (0x73210) finds,
 * up to 49 contacts and within range of the camera, is rotated into view
 * space like 0x62b84 and recorded with its selection and lock flags, its
 * side, its squared view distance, a score for hostile contacts, its
 * heading in view space and its category. Hostile contacts are
 * counted. */
void collect_radar_contacts_625d8(void)
{
    ef_addr32 player;
    ef_addr32 flight;
    ef_addr32 unit;
    int32_t rel[3], view[3];
    int16_t turned[2];
    int16_t i, j;
    uint16_t member;

    player = lookup_filtered_indexed_object(PLAYER_INDEX);
    for (i = 0; i < FLIGHT_COUNT; i++) {
        if (i == NO_FLIGHT)
            continue;
        flight = flight_record(i);
        if (flight_offset(flight_record(EF_S16(player + UNIT_FLIGHT)), flight, FLIGHT_X) >= FLIGHT_NEAR)
            continue;
        if (flight_offset(flight_record(EF_S16(player + UNIT_FLIGHT)), flight, FLIGHT_Z) >= FLIGHT_NEAR)
            continue;
        for (j = 0; j < SLOTS_PER_FLIGHT; j++) {
            member = EF_U16(flight_record(i) + FLIGHT_SLOTS + (uint32_t)((int32_t)j * 2));
            if (member == IGNORED_INDEX || member == (uint16_t)PLAYER_INDEX)
                continue;
            unit = lookup_filtered_indexed_object((int16_t)member);
            if (unit == 0u)
                continue;
            if ((EF_U8(unit + UNIT_FLAGS) & UNIT_DEAD) != 0u || (EF_U8(unit + UNIT_FLAGS) & UNIT_DYING) != 0u)
                continue;
            if (EF_U8(flight_record(EF_S16(unit + UNIT_FLIGHT)) + FLIGHT_ACTIVE) != 1u)
                continue;
            if (!in_radar_scan(player, (int16_t)member))
                continue;
            if (CONTACT_COUNT >= MAX_CONTACTS)
                continue;

            rel[0] = ((EF_S32(unit + UNIT_POS) >> 8) - CAMERA_X) / 64;
            rel[1] = ((EF_S32(unit + UNIT_POS + 4u) >> 8) - CAMERA_Y) / 64;
            rel[2] = ((EF_S32(unit + UNIT_POS + 8u) >> 8) - CAMERA_Z) / 64;
            if ((int32_t)((uint32_t)(rel[0] * rel[0]) + (uint32_t)(rel[1] * rel[1]) + (uint32_t)(rel[2] * rel[2])) >=
                RANGE_SQUARED)
                continue;
            rotate_vector_64618(ef_guest_address(rel));
            view[0] = rel[0];
            view[1] = rel[1];
            view[2] = rel[2];
            load_sincos_dc7bc(EF_U16(ROLL_ANGLES + (uint32_t)ROLL_INDEX * 4u));
            rotate_point_dc7e4(ef_guest_address(turned), (int16_t)view[1], (int16_t)view[2]);
            view[1] = turned[0];
            view[2] = turned[1];
            add_unit_contact(unit, view);
        }
    }
}
