/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CONTACT_SOUND_ON  0x00121e5cu /* double: nonzero enables the contact sound */

#define NO_UNIT           0xff

/*
 * 0x73ec, 430 bytes. Flight A (EAX) has come into contact with flight B (EDX).
 * Nothing happens when both are on the same side or B is not in the air
 * yet. Otherwise B is marked as contacted, may play its contact sound,
 * may get a task assigned, may answer with a message or event when it lies
 * in a map cell of A's side, and finally escorts and radio calls are handled.
 */
void handle_unit_contact_73ec(ef_addr32 finder, ef_addr32 contact)
{
	const ef_flight_group *a = ef_guest_memory_ptr(finder);
	ef_flight_group *b = ef_guest_memory_ptr(contact);
	int16_t cell_point[2];
	int16_t active;
	uint8_t kind;

	if (a->side == b->side)
		return;
	kind = b->mode;
	if (kind == EF_MODE_NONE || kind == EF_MODE_IN_HANGAR)
		return;

	cell_point[0] = (int16_t)double_to_scaled_b4250(b->position[0]);
	cell_point[1] = (int16_t)double_to_scaled_b4250(b->position[1]);
	(void)distance_2d_b415c(ef_guest_address(a->position), ef_guest_address(b->position)); /* distance, unused */

	b->detected = 1;
	if (b->mode == EF_MODE_TAKE_OFF && b->base != 0xff &&
	    EF_F64(CONTACT_SOUND_ON) != 0.0)
		guest_fn_47764_x((int32_t)a->units[0], 0x39u, (int32_t)b->base, 0u, 0u);

	active = g_active_group;
	if (active != NO_UNIT) {
		ef_flight_group *rec = EF_FLIGHT_GROUP(active);

		if (rec->intercepted_by == NO_UNIT) {
			if ((uint16_t)g_contact_player_cell == (uint16_t)g_active_group)
				assign_task_71fc(finder, contact);
		} else if (b->intercepted_by == NO_UNIT) {
			assign_task_71fc(finder, contact);
		}
	}

	if ((uint16_t)guest_fn_85bc8_x(ef_guest_address(cell_point)) == (uint16_t)a->side) {
		if (a->side == 2 &&
		    (int32_t)(uint16_t)guest_random_word() % (int32_t)g_contact_reply_odds == 0)
			dispatch_unit_event_46254((uint32_t)(int32_t)a->units[0],
			                          (int32_t)b->units[0], 0x40u, 0u, 0u, 0u);
		else if (b->intercepted_by == NO_UNIT)
			maybe_fire_message_7308(finder, contact);
	}

	if (b->mode == EF_MODE_INTERCEPT)
		report_escort_contact_7030(finder, contact);
	if (b->intercepted_by != NO_UNIT)
		maybe_radio_call_6f48(finder, contact);
}

#ifdef __WATCOMC__
static int32_t truncate_escort_distance(double value);
#pragma aux truncate_escort_distance = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_escort_distance(double value)
{
    if (!(value >= -2147483648.0 && value < 2147483648.0))
        return INT32_MIN;
    return (int32_t)value;
}
#endif

/* 0x7030, 459 bytes. Report a contact to the escort and its neighbors. */
void report_escort_contact_7030(ef_addr32 source, ef_addr32 contact)
{
    const ef_flight_group *source_cell = ef_guest_memory_ptr(source);
    const ef_flight_group *contact_cell = ef_guest_memory_ptr(contact);
    int16_t escort_index = contact_cell->intercept_target;
    const ef_flight_group *escort = EF_FLIGHT_GROUP(escort_index);
    unsigned slot;

    if ((uint16_t)source_cell->side !=
        (uint16_t)escort->side ||
        escort_index == NO_UNIT || escort->mode == EF_MODE_NONE)
        return;

    for (slot = 0; slot < 8; ++slot) {
        const ef_grid_adjacency *list = ef_guest_memory_ptr(g_group_routes +
            (int32_t)escort->mission_group * (int32_t)sizeof(ef_grid_adjacency));
        int16_t index = list->neighbors[slot];
        const ef_flight_group *neighbor;
        uint32_t kind;
        uint32_t arg;
        uint32_t distance = 0;
        uint32_t height = 0;

        if (index == NO_UNIT)
            continue;
        neighbor = EF_FLIGHT_GROUP(index);
        if (index == escort_index) {
            ef_addr32 point = ef_guest_address(neighbor->position);
            volatile double bearing = grid_distance_to_point(point, g_contact_player_cell);

            kind = 0x38u;
            arg = (uint32_t)(int32_t)(int16_t)scale_to_angle_45fc4(bearing);
            distance = (uint32_t)truncate_escort_distance(
                scaled_grid_distance_to_point(point, g_contact_player_cell) *
                g_escort_report_distance_scale);
            height = scale_to_byte_4600c(contact_cell->position[2]);
        } else if (neighbor->mission == EF_FLIGHT_MISSION_ESCORT) {
            kind = 0x3bu;
            arg = (uint32_t)(int32_t)g_contact_player_cell;
            distance = (uint32_t)(int32_t)escort_index;
        } else {
            kind = 0x3fu;
            arg = (uint32_t)(int32_t)escort_index;
        }

        if ((uint16_t)guest_random_word() % g_contact_reply_odds == 0)
            dispatch_unit_event_46254((uint32_t)source_cell->units[0],
                neighbor->units[0], kind, arg, distance, height);
    }
}

/* 0x73d4, 23 bytes. EDX points at a record; AL = !(double at +0x71 > double
 * constant 0x1803c4). Unordered compares also yield 1 (JBE after SAHF). */
uint8_t record_value_not_above_limit(ef_addr32 record)
{
    double value = *(const double *)ef_guest_memory_ptr(record + 0x71u);
    double limit = -200.0;
    return (uint8_t)!(value > limit);
}
