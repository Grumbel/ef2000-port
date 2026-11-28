/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Projecting the world objects near the camera into view space and
 * recording the visible ones as contacts (0x62b84), and the same for
 * the active scene nodes (0x62edc). */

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
            rotate_vector_6456c((ef_addr32)(uintptr_t)rel);
            view[0] = rel[0];
            view[1] = rel[1];
            view[2] = rel[2];
        } else {
            rotate_vector_64618((ef_addr32)(uintptr_t)rel);
            view[0] = rel[0];
            view[1] = rel[1];
            view[2] = rel[2];
            load_sincos_dc7bc(EF_U16(ROLL_ANGLES + (uint32_t)ROLL_INDEX * 4u));
            rotate_point_dc7e4((ef_addr32)(uintptr_t)turned, (int16_t)view[1], (int16_t)view[2]);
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
        rotate_vector_6456c((ef_addr32)(uintptr_t)rel);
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
