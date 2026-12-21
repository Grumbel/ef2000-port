/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The Y and N keys answer the latest radio message. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/radio_message.h"
#include "ef_structs/world_grid.h"

#ifndef EF_DECOMP_NATIVE
extern radio_message g_radio_message;
extern uint16_t g_unit_event_cooldowns[][200];
extern uint8_t g_unit_event_cooldown_active;
#endif

enum {
    NO_MESSAGE = 0xff,
    NO_GROUP = 0xff,
    EVENT_PATROL = 0x13,
    EVENT_REJOIN = 0x14,
    EVENT_ATTACKING = 0x28,
    EVENT_RETURNING = 0x29,
    EVENT_ACCEPT = 0x34,
    EVENT_DECLINE = 0x36,
    DECLINE_COOLDOWN = 4000,
    DECLINED_LINK_DELAY = 30,
    GROUP_LINK_DELAY = 0x3f,
    OBJECT_TYPE = 0x2a
};

static ef_world_grid_cell *watched_group(void)
{
    return ef_guest_memory_ptr(g_world_grid_base +
                               (uint32_t)(g_active_grid_index * (int32_t)sizeof(ef_world_grid_cell)));
}

static void reply(int16_t event)
{
    dispatch_unit_event_46254(g_watched_unit, g_radio_message.sender, event, 0, 0, 0);
}

static void drop_message(void)
{
    shift_history_46070();
    if (g_radio_message.code == NO_MESSAGE)
        EF_U8(0x00126655u) = 0;
}

/* 0x47868, 501 bytes. Accept the request in the latest message. */
void accept_radio_message(void)
{
    ef_world_grid_cell *group;

    if (g_active_grid_index == NO_GROUP)
        return;
    if (g_radio_message.sender != g_watched_unit) {
        switch ((uint16_t)g_radio_message.code) {
        case 0x06: case 0x07: case 0x08: case 0x09:
        case 0x0b: case 0x0c: case 0x0d:
        case 0x12: case 0x13: case 0x14:
        case 0x2a: case 0x38: case 0x3d: case 0x40: case 0x63:
            reply(EVENT_ACCEPT);
            break;
        case 0x0e:
            reply(EVENT_ATTACKING);
            break;
        case 0x0f:
            reply(EVENT_RETURNING);
            break;
        case 0x1b:
            set_grid_link_state(g_active_grid_index, 2);
            break;
        case 0x3a: case 0x3b:
            reply(EVENT_ACCEPT);
            link_grid_cell(g_active_grid_index, (int16_t)g_radio_message.first);
            break;
        case 0x64:
            reply(EVENT_ACCEPT);
            link_external_grid_cell(g_active_grid_index, (int16_t)g_radio_message.first);
            group = watched_group();
            group->link_pending_marker = 1;
            group->row_link_packed = (int32_t)(((uint32_t)group->row_link_packed & 0xffffu) |
                                               ((uint32_t)g_radio_message.first << 16));
            break;
        }
    }
    drop_message();
}

/* 0x47a60, 447 bytes. Decline the request in the latest message, and
 * keep its sender from repeating it for a while. */
void decline_radio_message(void)
{
    ef_addr32 sender;
    int quiet = 1;

    if (g_radio_message.sender != g_watched_unit) {
        switch ((uint16_t)g_radio_message.code) {
        case 0x06: case 0x07: case 0x08: case 0x09:
        case 0x0e: case 0x0f: case 0x1b: case 0x40:
            reply(EVENT_DECLINE);
            break;
        case 0x12: case 0x14:
            reply(EVENT_DECLINE);
            reply(EVENT_REJOIN);
            break;
        case 0x13:
            reply(EVENT_DECLINE);
            reply(EVENT_PATROL);
            break;
        case 0x3a: case 0x3b: case 0x64:
            if (g_active_grid_index == NO_GROUP)
                return;
            reply(EVENT_DECLINE);
            EF_U8(ef_guest_address(watched_group()) + GROUP_LINK_DELAY) = DECLINED_LINK_DELAY;
            /* ORIGINAL BUG: 0x47bbd tests the flags left by the row
             * offset computation, so group 0 gets no cooldown. */
            quiet = g_active_grid_index != 0;
            break;
        }
        if (quiet) {
            sender = lookup_filtered_indexed_object(g_radio_message.sender);
            if (sender != 0) {
                g_unit_event_cooldown_active = 1;
                g_unit_event_cooldowns[EF_U8(sender + OBJECT_TYPE)][g_radio_message.code] =
                    DECLINE_COOLDOWN;
            }
        }
    }
    drop_message();
}
