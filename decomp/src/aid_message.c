/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Aid.c: choose the next in-flight aid message from the rule tables that
 * init_aid_data_tables_f80 prepares and the request block filled by 0x2e04. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* Request block: the objects the current situation refers to. */
#define AID_PLAYER        0x00197061u /* own aircraft */
#define AID_WEAPON        0x00197065u
#define AID_TARGET        0x00197069u
#define AID_GROUND_TARGET 0x0019706du
#define AID_THREAT        0x00197071u
#define AID_THREAT_TYPE   0x00197075u
#define AID_WINGMAN       0x00197079u

/* Chosen message. */
#define AID_SUBJECT_TEXT  0x00196ffbu
#define AID_OBJECT_TEXT   0x0019702du

#define AID_RULES         0x00196398u /* 50 records of 0x3e bytes */
#define AID_RULE_SIZE     0x3eu
#define RULE_KIND         0x32u
#define RULE_OBJECT_KIND  0x33u
#define RULE_PARAM        0x34u
#define AID_RULE_ROWS     0x001961f9u /* 8 sets of 0x33 bytes, 5 rows of 10 rules */
#define AID_ALT_ROWS      0x00196192u /* 2 sets of 0x34 bytes */
#define AID_RULES_PER_ROW 10

#define OBJECT_TYPE       0x18u /* byte, index into the 0x91-byte type records */
#define OBJECT_ID         0x16u /* word */
#define TYPE_RECORD_SIZE  0x91u
#define TYPE_NAMES        0x0012bc68u /* dword name pointer in each type record */
#define TYPE_CLASSES      0x0012bc94u /* byte class: 1 weapon-on-target, 2 weapon-on-ground */
#define OBJECT_NAMES      0x00132d34u
#define CALLSIGN_NAMES    0x001a62f0u /* 0x11-byte strings */

#define STR_S             0x0017f5d8u /* "%s" */
#define STR_S_PAREN       0x0017f5dcu /* "%s (%s)" */
#define STR_DASH_S        0x0017f5e4u /* "- %s" */
#define STR_DASH_S_PAREN  0x0017f5ecu /* "- %s (%s)" */
#define STR_EMPTY         0x0017f5f8u
#define STR_AID_FIXED     0x0017f5fcu /* "AID_FIXED" */
#define STR_AID_PARA      0x0017f608u /* "AID_PARA_FIXED" */
#define STR_BAILED_PILOT  EF_LOCALIZED(0x001320a2u) /* "ABGESPRUNGENER PILOT" */
#define STR_WEAPON        EF_LOCALIZED(0x001320b7u) /* "WAFFE" */
#define STR_TARGET        EF_LOCALIZED(0x001320bdu) /* "ZIEL" */
#define STR_WINGMAN       EF_LOCALIZED(0x001320c2u) /* "FLUEGELMANN" */
#define STR_THREAT        EF_LOCALIZED(0x001320cdu) /* "BEDROHUNG" */
#define STR_TARGET2       EF_LOCALIZED(0x0012dfa4u) /* "ZIEL" */
#define STR_GROUND_TARGET EF_LOCALIZED(0x0012fa20u) /* "BODENZIEL" */
#define STR_PLAYER        EF_LOCALIZED(0x0012ff09u) /* "SPIELER" */

#define TEXT_SIZE 0x34u

static ef_addr32 obj(ef_addr32 slot)
{
	return EF_U32(slot);
}

static uint32_t type_index(ef_addr32 object)
{
	return EF_U8(object + OBJECT_TYPE);
}

static ef_addr32 type_name(ef_addr32 object)
{
	return EF_U32(TYPE_NAMES + type_index(object) * TYPE_RECORD_SIZE);
}

static ef_addr32 object_name(ef_addr32 object)
{
	return EF_U32(OBJECT_NAMES + EF_UNIT(object)->aircraft * 4u);
}

/* Distance between two objects; z, y and x differences in that order. */
static int32_t distance(ef_addr32 a, ef_addr32 b)
{
	uint32_t z = abs_a28f2((int32_t)(EF_U32(a + 8u) - EF_U32(b + 8u)));
	uint32_t y = abs_a28f2((int32_t)(EF_U32(a + 4u) - EF_U32(b + 4u)));
	uint32_t x = abs_a28f2((int32_t)(EF_U32(a) - EF_U32(b)));

	return vector_length_3c74((int32_t)x, (int32_t)y, (int32_t)z);
}

static int32_t slot_distance(ef_addr32 slot)
{
	return obj(slot) != 0u ? distance(obj(AID_PLAYER), obj(slot)) : 0;
}

/* Replace TEXT with the call sign of the object in SLOT: in a network game
 * the matching entry of the call-sign table (last match wins), otherwise
 * "SPIELER" when it is the player's own aircraft. */
static void use_callsign(ef_addr32 text, ef_addr32 slot)
{
	if (g_network_game != 0u) {
		int16_t i;

		if ((int16_t)(uint16_t)g_dialog_active_index_count <= 0)
			return;
		i = 0;
		do {
			if (EF_U16(obj(slot) + OBJECT_ID) == (uint16_t)g_network_players[i].unit)
				guest_sprintf_a4342(text, STR_S, CALLSIGN_NAMES + (int32_t)i * 0x11);
			++i;
		} while (i < (int16_t)(uint16_t)g_dialog_active_index_count);
	} else if (g_player_unit == EF_U16(obj(slot) + OBJECT_ID)) {
		guest_sprintf_a4342(text, STR_S, STR_PLAYER);
	}
}

static void named(ef_addr32 text, ef_addr32 slot)
{
	guest_sprintf_a4342(text, STR_S, object_name(obj(slot)));
	use_callsign(text, slot);
}

/* 0x20ec, 3211 bytes. Walk the ten rules of the current row and take the
 * first that is unconditional (kind 1, object kind 0) or whose schedule
 * allows it for one of the present objects at its distance. Fill the
 * subject/object texts and parameters of the chosen rule and announce it;
 * without a match fall back to "AID_FIXED". */
void select_aid_message_20ec(void)
{
	char text[TEXT_SIZE];
	ef_addr32 buf = ef_guest_address(text);
	int32_t weapon = slot_distance(AID_WEAPON);
	int32_t target = slot_distance(AID_TARGET);
	int32_t ground = slot_distance(AID_GROUND_TARGET);
	int32_t wingman = slot_distance(AID_WINGMAN);
	int32_t threat = slot_distance(AID_THREAT);
	int32_t threat_type = slot_distance(AID_THREAT_TYPE);
	int32_t weapon_target = 0;
	int32_t weapon_ground = 0;
	uint16_t found = 0u;
	uint16_t rule = 0u;
	ef_addr32 rec;
	int16_t i;

	if (obj(AID_WEAPON) != 0u && obj(AID_TARGET) != 0u &&
	    EF_U8(TYPE_CLASSES + type_index(obj(AID_WEAPON)) * TYPE_RECORD_SIZE) == 1u)
		weapon_target = distance(obj(AID_WEAPON), obj(AID_TARGET));
	if (obj(AID_WEAPON) != 0u && obj(AID_GROUND_TARGET) != 0u &&
	    EF_U8(TYPE_CLASSES + type_index(obj(AID_WEAPON)) * TYPE_RECORD_SIZE) == 2u)
		weapon_ground = distance(obj(AID_WEAPON), obj(AID_GROUND_TARGET));

	for (i = 0; i < AID_RULES_PER_ROW; ++i) {
		uint32_t set = g_aid_rule_set;

		if (set == 0xffu)
			rule = EF_U8(AID_ALT_ROWS + g_aid_alternative_set * 0x34u + g_aid_rule_row * 10u + (int32_t)i);
		else
			rule = EF_U8(AID_RULE_ROWS + set * 0x33u + g_aid_rule_row * 10u + (int32_t)i);
		if (rule == 0xffu)
			break;
		rec = AID_RULES + rule * AID_RULE_SIZE;
		if (EF_U8(rec + RULE_KIND) == 1u && EF_U8(rec + RULE_OBJECT_KIND) == 0u) {
			found = 1u;
			break;
		}
		if (weapon != 0)
			found += schedule_allows_2d78(1u, 2u, (int16_t)rule, (uint32_t)weapon);
		if (target != 0)
			found += schedule_allows_2d78(1u, 3u, (int16_t)rule, (uint32_t)target);
		if (ground != 0)
			found += schedule_allows_2d78(1u, 4u, (int16_t)rule, (uint32_t)ground);
		if (wingman != 0)
			found += schedule_allows_2d78(1u, 5u, (int16_t)rule, (uint32_t)wingman);
		if (threat != 0)
			found += schedule_allows_2d78(1u, 6u, (int16_t)rule, (uint32_t)threat);
		if (threat_type != 0)
			found += schedule_allows_2d78(1u, 7u, (int16_t)rule, (uint32_t)threat_type);
		if (weapon_target != 0)
			found += schedule_allows_2d78(2u, 3u, (int16_t)rule, (uint32_t)weapon_target);
		if (weapon_ground != 0)
			found += schedule_allows_2d78(2u, 4u, (int16_t)rule, (uint32_t)weapon_ground);
		if (found != 0u)
			break;
	}

	if (found == 0u) {
		g_aid_selector_ticks = 0u;
		g_aid_subject_kind = 1u;
		g_aid_subject = obj(AID_PLAYER);
		g_aid_object_kind = 0u;
		g_aid_object = 0u;
		g_aid_selector_interval = 100u;
		g_aid_rule = 0u;
		(void)guest_fn_2fbc4_r(STR_AID_FIXED);
		if (g_aid_target_switch_blocked != 0u)
			(void)guest_fn_2fbc4_r(STR_AID_PARA);
		return;
	}

	rec = AID_RULES + rule * AID_RULE_SIZE;
	switch (EF_U8(rec + RULE_KIND)) {
	case 1:
		g_aid_subject = obj(AID_PLAYER);
		(void)copy_string_9d749(buf, object_name(obj(AID_PLAYER)));
		use_callsign(buf, AID_PLAYER);
		(void)copy_string_9d749(AID_SUBJECT_TEXT, buf);
		break;
	case 2:
		g_aid_subject = obj(AID_WEAPON);
		if (g_aid_target_switch_blocked != 0u)
			(void)copy_string_9d749(AID_SUBJECT_TEXT, STR_BAILED_PILOT);
		else
			guest_sprintf_a4342(AID_SUBJECT_TEXT, STR_S_PAREN, STR_WEAPON, type_name(obj(AID_WEAPON)));
		break;
	case 3:
		g_aid_subject = obj(AID_TARGET);
		named(buf, AID_TARGET);
		guest_sprintf_a4342(AID_SUBJECT_TEXT, STR_S_PAREN, STR_TARGET, buf);
		break;
	case 4:
		g_aid_subject = obj(AID_GROUND_TARGET);
		(void)copy_string_9d749(AID_SUBJECT_TEXT, STR_GROUND_TARGET);
		break;
	case 5:
		g_aid_subject = obj(AID_WINGMAN);
		named(buf, AID_WINGMAN);
		guest_sprintf_a4342(AID_SUBJECT_TEXT, STR_S_PAREN, STR_WINGMAN, buf);
		break;
	case 6:
		g_aid_subject = obj(AID_THREAT);
		guest_sprintf_a4342(AID_SUBJECT_TEXT, STR_S_PAREN, STR_THREAT, object_name(obj(AID_THREAT)));
		break;
	case 7:
		g_aid_subject = obj(AID_THREAT_TYPE);
		guest_sprintf_a4342(AID_SUBJECT_TEXT, STR_S_PAREN, STR_THREAT, type_name(obj(AID_THREAT_TYPE)));
		break;
	}

	switch (EF_U8(rec + RULE_OBJECT_KIND)) {
	case 0:
		g_aid_object = 0u;
		EF_U8(AID_OBJECT_TEXT) = EF_U8(STR_EMPTY);
		break;
	case 1:
		g_aid_object = obj(AID_PLAYER);
		named(buf, AID_PLAYER);
		guest_sprintf_a4342(AID_OBJECT_TEXT, STR_DASH_S, buf);
		break;
	case 2:
		g_aid_object = obj(AID_WEAPON);
		guest_sprintf_a4342(AID_OBJECT_TEXT, STR_DASH_S_PAREN, STR_WEAPON, type_name(obj(AID_WEAPON)));
		break;
	case 3:
		g_aid_object = obj(AID_TARGET);
		named(buf, AID_TARGET);
		guest_sprintf_a4342(AID_OBJECT_TEXT, STR_DASH_S_PAREN, STR_TARGET2, buf);
		break;
	case 4:
		g_aid_object = obj(AID_GROUND_TARGET);
		guest_sprintf_a4342(AID_OBJECT_TEXT, STR_DASH_S, STR_GROUND_TARGET);
		break;
	case 5:
		g_aid_object = obj(AID_WINGMAN);
		named(buf, AID_WINGMAN);
		guest_sprintf_a4342(AID_OBJECT_TEXT, STR_DASH_S_PAREN, STR_WINGMAN, buf);
		break;
	case 6:
		g_aid_object = obj(AID_THREAT);
		guest_sprintf_a4342(AID_OBJECT_TEXT, STR_DASH_S_PAREN, STR_THREAT, object_name(obj(AID_THREAT)));
		break;
	case 7:
		g_aid_object = obj(AID_THREAT_TYPE);
		guest_sprintf_a4342(AID_OBJECT_TEXT, STR_DASH_S_PAREN, STR_THREAT, type_name(obj(AID_THREAT_TYPE)));
		break;
	}

	g_aid_subject_kind = EF_U8(rec + RULE_KIND);
	g_aid_object_kind = EF_U8(rec + RULE_OBJECT_KIND);
	g_aid_selector_interval = EF_U16(rec + RULE_PARAM);
	g_aid_rule = (uint8_t)rule;
	g_aid_selector_ticks = 0u;
	if (guest_strcmp(rec, STR_EMPTY) != 0) {
		(void)guest_fn_2fbc4_r(rec);
		if (g_aid_target_switch_blocked != 0u)
			(void)guest_fn_2fbc4_r(STR_AID_PARA);
	}
}

/* 0x1b70, 359 bytes. Start the mission state machine step selected by byte 0x196fe8. Does nothing in network mode (byte 0x127da8) with phase 3. State 1 (running): wait until word 0x126516 and byte 0x132ac2 are clear, then reset the state byte and set the status byte 0x12db9e to 0x12. Otherwise initialise the request block (0x1a3649 = 0, 0x197080 = 0x1a, words 0x197089 = 0, 0x196fea = 0xfa, 0x196fec = 0x196fee = 1, dwords 0x197061 and 0x19708b = 0, byte 0x19707f = 0), set state 1 and run 0x2e04. If it produced no record (0x197061 still 0) outside play mode, set word 0x126518 = 1 and go idle; otherwise run 0x1f64 and 0x20ec (and 0x3cf0 when byte 0x196ff0), seed the camera blocks 0x19e5b5.. and 0x19e5c1.. from the record's position (y lowered by 0x493e0), mark them valid, hand 0x17f5c4 to 0x2fbc4 and set the status byte to 0x49. */
void start_mission_step_1b70(void)
{
    ef_addr32 rec;
    uint32_t x, y, z;
    if (g_linked_session != 0u && g_kots_mode == 3u)
        return;
    if (g_aid_active == 1u) {
        if (g_player_lost != 0u)
            return;
        if (g_campaign_ended != 0u)
            return;
        g_aid_active = 0u;
        g_view_mode = 0x12u;
        return;
    }
    g_time_acceleration_on = 0u;
    g_aid_situation = 0x1au;
    g_aid_selector_interval = 0u;
    g_aid_banner_countdown = 0xfau;
    g_aid_player = 0u;
    g_aid_priority = 0u;
    g_aid_active = 1u;
    g_aid_group_interval = 0u;
    g_aid_selector_ticks = 1u;
    g_aid_group_ticks = 1u;
    guest_fn_2e04_x();
    if (g_aid_player == 0u && g_network_game == 0u) {
        g_flight_finished = 1u;
        g_aid_active = 0u;
        return;
    }
    select_active_entry_1f64();
    select_aid_message_20ec();
    if (g_aid_reset_pending != 0u)
        reset_selection_3cf0();
    rec = g_aid_player;
    x = (uint32_t)EF_UNIT(rec)->x;
    g_camera_view_target[0] = x;
    g_key_view_eye[0] = x;
    y = (uint32_t)EF_UNIT(rec)->y - 0x493e0u;
    g_camera_view_subject = rec;
    g_camera_view_target[1] = y;
    g_key_view_eye[1] = y;
    z = (uint32_t)EF_UNIT(rec)->z;
    g_aid_camera_object = 0u;
    g_camera_view_target[2] = z;
    g_key_view_eye[2] = z;
    g_key_view_track_selected[0] = 1u;
    g_key_view_track_selected[1] = 1u;
    g_key_view_subject_mode = 1u;
    g_key_view_save_requested = 1u;
    set_general_view_2fbc4(0x0017f5c4u);
    g_view_mode = 0x49u;
}
