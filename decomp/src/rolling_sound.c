/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define KNOTS_PER_MPS 0x188718u     /* double 1 / 0.515 */
#define SOUND_BANK 0x1f9078u        /* dword, bank whose +0xc record is the loop sample */
#define VOICE_KIND 0x1f9088u        /* 10 bytes, 3 = rolling loop */

#define UNIT_ON_GROUND 0x18du       /* byte */
#define UNIT_FLAGS 0x24u            /* byte, 0x10 = sound suppressed */

#define ROLL_START_CONTROL 2
#define ROLL_LOOP_CONTROL 3
#define ROLL_VOICES 10

/* 0x7f850, 401 bytes. Ground rolling sound for UNIT (EAX). On the ground
   the speed is floored to whole knots; above 5 knots the start cue is
   claimed once (sound enabled, unit not suppressed), above 10 knots the
   rolling loop is claimed with the loop sample's pitch word temporarily set
   to the speed, and while it runs the rolling voices follow speed changes.
   Off the ground, suppressed or at 10 knots and below, the loop is
   released. */
void update_rolling_sound(ef_addr32 unit)
{
	ef_addr32 sample;
	int32_t saved_pitch;
	int i;

	if (unit == 0)
		return;
	if (EF_U8(unit + UNIT_ON_GROUND) == 0) {
		if (g_rolling_sound_on != 0) {
			end_effect_sample(ROLL_LOOP_CONTROL);
			g_rolling_sound_on = 0;
			g_rolling_start_played = 0;
		}
		return;
	}
	g_rolling_knots = (int32_t)truncate_9d72c(
		guest_fn_e86f7_x(g_player_ground_speed * EF_F64(KNOTS_PER_MPS)));

	if (g_rolling_start_played == 0 && g_landing_gear_down != 0
	    && (EF_U8(unit + UNIT_FLAGS) & 0x10u) == 0 && g_rolling_knots > 5) {
		play_effect_sound(ROLL_START_CONTROL, 1, 1);
		g_rolling_start_played = 1;
	}

	if (g_rolling_sound_on == 0) {
		if ((EF_U8(unit + UNIT_FLAGS) & 0x10u) != 0 || g_rolling_knots <= 10)
			return;
		sample = EF_U32(EF_U32(SOUND_BANK) + 0xcu);
		saved_pitch = get_sample_volume(sample);
		set_sample_volume(sample, (uint16_t)(uint32_t)g_rolling_knots);
		play_effect_sound(ROLL_LOOP_CONTROL, 0, 1);
		set_sample_volume(EF_U32(EF_U32(SOUND_BANK) + 0xcu), (uint16_t)saved_pitch);
		g_rolling_sound_on = 1;
		return;
	}

	if ((EF_U8(unit + UNIT_FLAGS) & 0x10u) == 0 && g_rolling_knots > 10) {
		if (g_rolling_knots == g_rolling_knots_sent)
			return;
		for (i = 0; i < ROLL_VOICES; ++i) {
			if (EF_U8(VOICE_KIND + (uint32_t)i) == 3) {
				change_sample_volume((uint8_t)i, (uint32_t)g_rolling_knots);
				g_rolling_knots_sent = g_rolling_knots;
			}
		}
		return;
	}
	end_effect_sample(ROLL_LOOP_CONTROL);
	g_rolling_sound_on = 0;
}

#define VIEW_SAMPLE 0x12b080u        /* dword, sample playing on voice 10 */
#define VIEW_AUDIBLE 0x12b078u       /* byte, source is audible outside */
#define SOUND_BANK 0x1f9078u
#define FLAG_SOUND_1B 0x1f909bu      /* byte, 0 off, 1 started, 2 running */
#define FLAG_SOUND_D 0x1f9096u       /* byte */
#define FLAG_SOUND_16 0x1f9094u      /* byte, 0 off, 1/2 at the low/high pitch */
#define WANT_SOUND_16 0x1f9098u      /* byte, wanted state for sample 0x16 */

#define NO_SAMPLE 0x47u
#define NO_PITCH 0x2b11u
#define VIEW_VOICE 10u
#define SECOND_VOICE 13u
#define BURNER_SAMPLE 0x41u
#define SAMPLE_1B 0x1bu
#define SAMPLE_16 0x16u

#define SAMPLE_RECORD(s) EF_U32(EF_U32(SOUND_BANK) + (uint32_t)(s) * 4u)

/* Sound source of a unit: sample code and squared distance. */
static ef_addr32 view_unit_source(ef_addr32 unit, uint8_t *sample)
{
	*sample = select_contact_icon_7f9e4(unit);
	g_view_sound_distance = camera_distance_sq_7f6d8(unit);
	return unit;
}

static void view_set_audible_outside(void)
{
	EF_U8(VIEW_AUDIBLE) = g_view_external == 0;
}

/* Advance a one-shot flag: 1 becomes 2, anything else releases. */
static void view_step_flag(uint32_t flag, uint16_t sample)
{
	if (EF_U8(flag) == 1)
		EF_U8(flag) = 2;
	else {
		end_effect_sample(sample);
		EF_U8(flag) = 0;
	}
}

/* Move sample 0x16 toward PITCH in steps of STEP; once there, play it. */
static void slide_seeker_tone(uint16_t pitch, uint16_t step, uint8_t state)
{
	ef_addr32 record;

	end_effect_sample(SAMPLE_16);
	record = SAMPLE_RECORD(SAMPLE_16);
	if (get_sample_rate(record) != pitch) {
		add_to_sample_rate(record, step);
		play_effect_sound(SAMPLE_16, 0, 0);
		return;
	}
	play_effect_sound(SAMPLE_16, 0, 0);
	EF_U8(FLAG_SOUND_16) = state;
}

/* 0x7ef14, 1944 bytes. Pick the sound source for the current view: the
   viewed unit or object by view mode (replay sources at a quarter of the
   distance), its sample and squared distance; volume = the sample's share
   of that distance. For a live unit that is the player's own, voice 10
   follows the throttle (pitch = sample pitch + 100 * (throttle - 60)) and
   above 8.5 the afterburner sample is boosted and claimed; another live
   unit drops the pitch. Volume changes go to voices 10 and 13 and a new
   sample restarts voice 10. Finally the one-shot flags for samples 0xd,
   0x1b and 0x16 advance and sample 0x16 slides toward its wanted pitch. */
void update_view_sound(void)
{
	uint8_t sample = NO_SAMPLE;
	ef_addr32 unit = 0;
	int fixed_sample = 0;
	ef_addr32 record;
	int32_t limit, level, saved_level;
	uint16_t saved_pitch = 0;

	if (g_sound_effects_on == 0)
		return;

	switch (g_view_mode) {
	case 0x2b:
	case 0x3c:
		unit = view_unit_source(lookup_filtered_indexed_object(EF_FLIGHT_GROUP(g_active_group)->units[g_view_member_index]), &sample);
		view_set_audible_outside();
		break;
	case 0x3b:
		unit = lookup_filtered_indexed_object(g_watched_unit);
		if (unit != 0)
			unit = lookup_filtered_indexed_object(EF_S16(unit + 0x43u));
		view_unit_source(unit, &sample);
		view_set_audible_outside();
		break;
	case 0x2d:
	case 0x2e:
	case 0x48:
		if (g_shown_target_unit != 0xff)
			unit = lookup_filtered_indexed_object(g_shown_target_unit);
		else if (g_tactical_selected_object != 0) {
			if (EF_U16(g_tactical_selected_object + 0x1au) == 0)
				unit = g_tactical_selected_object;
		} else if (g_tactical_cursor_lock != 0 && EF_U16(g_tactical_cursor_lock + 0x1au) == 0)
			unit = g_tactical_cursor_lock;
		view_unit_source(unit, &sample);
		EF_U8(VIEW_AUDIBLE) = 0;
		break;
	case 0x3e:
	case 0x3f:
		unit = view_unit_source(lookup_filtered_indexed_object(g_view_target_unit), &sample);
		EF_U8(VIEW_AUDIBLE) = 0;
		break;
	case 0x06:
	case 0x0f:
	case 0x43:
	case 0x44:
		fixed_sample = 1;
		sample = object_glyph_7fb9c(g_follow_target);
		g_view_sound_distance = squared_distance_7f7dc(g_follow_target);
		EF_U8(VIEW_AUDIBLE) = 0;
		break;
	case 0x10:
		fixed_sample = 1;
		sample = object_glyph_7fb9c(g_follow_target);
		g_view_sound_distance = 0;
		EF_U8(VIEW_AUDIBLE) = 0;
		break;
	case 0x24:
		if ((uint16_t)g_view_scene_camera == 0) {
			sample = 0x46;
			fixed_sample = 1;
			g_view_sound_distance = 0;
		}
		break;
	default:
		if (g_aid_active != 1) {
			unit = view_unit_source(lookup_filtered_indexed_object(g_watched_unit), &sample);
			view_set_audible_outside();
			break;
		}
		switch (g_aid_subject_kind) {
		case 1:
		case 3:
		case 5:
		case 6:
			unit = view_unit_source(g_aid_player, &sample);
			g_view_sound_distance >>= 2;
			view_set_audible_outside();
			break;
		case 2:
		case 7:
			sample = object_glyph_7fb9c(g_aid_weapon);
			g_view_sound_distance = squared_distance_7f7dc(g_aid_weapon) >> 2;
			fixed_sample = 1;
			EF_U8(VIEW_AUDIBLE) = 0;
			break;
		}
		break;
	}

	g_view_sound_volume = sample_volume_at_distance(g_view_sound_distance, sample);
	if (unit != 0 && (EF_U8(unit + 0x24u) & 0x0cu) == 0) {
		record = SAMPLE_RECORD(sample);
		if (EF_U16(unit + 0x16u) == (uint16_t)g_watched_unit) {
			limit = g_info_percent;
			level = limit < get_sample_volume(record) ? limit : get_sample_volume(record);
			if ((uint32_t)level < g_view_sound_volume)
				g_view_sound_volume = (uint32_t)level;
			g_view_sound_pitch = (int32_t)get_sample_rate(record)
				+ (g_info_percent - 60) * 100;
			if (g_view_sound_pitch < 0)
				g_view_sound_pitch = NO_PITCH;
			change_sample_rate(VIEW_VOICE, (uint32_t)g_view_sound_pitch);
			g_view_sound_throttle_sent = (uint16_t)g_info_percent;
			if (g_load_factor > 8.5) {
				add_to_sample_volume(SAMPLE_RECORD(BURNER_SAMPLE), (uint16_t)(int32_t)
					truncate_9d72c(g_load_factor * 3.0 + 20.0));
				play_effect_sound(BURNER_SAMPLE, 1, 0);
			}
		} else if ((uint32_t)g_view_sound_pitch != NO_PITCH) {
			change_sample_rate(VIEW_VOICE, get_sample_rate(record));
			g_view_sound_pitch = NO_PITCH;
		}
	} else {
		end_effect_sample(BURNER_SAMPLE);
		if (!fixed_sample)
			sample = NO_SAMPLE;
	}

	if (g_view_sound_volume_sent != g_view_sound_volume) {
		change_sample_volume(VIEW_VOICE, g_view_sound_volume);
		change_sample_volume(SECOND_VOICE, g_view_sound_volume);
		g_view_sound_volume_sent = g_view_sound_volume;
	}

	if (sample != EF_U8(VIEW_SAMPLE)) {
		saved_level = get_sample_volume(SAMPLE_RECORD(sample));
		set_sample_volume(SAMPLE_RECORD(sample), (uint16_t)g_view_sound_volume);
		if ((uint32_t)g_view_sound_pitch != NO_PITCH) {
			saved_pitch = get_sample_rate(SAMPLE_RECORD(sample));
			set_sample_rate(SAMPLE_RECORD(sample), (uint16_t)(uint32_t)g_view_sound_pitch);
		}
		end_sample(VIEW_VOICE);
		play_view_sample(sample);
		EF_U32(VIEW_SAMPLE) = sample;
		g_view_sound_throttle_sent = 0;
		set_sample_volume(SAMPLE_RECORD(sample), (uint16_t)(int16_t)saved_level);
		if ((uint32_t)g_view_sound_pitch != NO_PITCH)
			set_sample_rate(SAMPLE_RECORD(sample), saved_pitch);
	}

	if (g_view_sound_volume == 0)
		g_view_sound_volume = (uint32_t)get_sample_volume(SAMPLE_RECORD(sample));

	if (EF_U8(FLAG_SOUND_D) != 0) {
		if (EF_U8(FLAG_SOUND_D) == 1)
			EF_U8(FLAG_SOUND_D) = 2;
		else {
			end_sample(SECOND_VOICE);
			EF_U8(FLAG_SOUND_D) = 0;
		}
	}
	if (EF_U8(FLAG_SOUND_1B) != 0) {
		if (EF_U8(FLAG_SOUND_1B) == 1 && EF_U8(VIEW_AUDIBLE) != 0)
			EF_U8(FLAG_SOUND_1B) = 2;
		else if (EF_U8(FLAG_SOUND_1B) == 2 || EF_U8(VIEW_AUDIBLE) == 0) {
			end_effect_sample(SAMPLE_1B);
			EF_U8(FLAG_SOUND_1B) = 0;
		}
	}
	if (EF_U8(FLAG_SOUND_16) != 0)
		view_step_flag(FLAG_SOUND_16, SAMPLE_16);

	if (EF_U8(WANT_SOUND_16) == 0 && EF_U8(FLAG_SOUND_16) == 0)
		return;
	switch (EF_U8(WANT_SOUND_16)) {
	case 0:
		end_effect_sample(SAMPLE_16);
		set_sample_rate(SAMPLE_RECORD(SAMPLE_16), 0x5622);
		EF_U8(FLAG_SOUND_16) = 0;
		break;
	case 1:
		if (EF_U8(FLAG_SOUND_16) != 1)
			slide_seeker_tone(0x5622, (uint16_t)-5000, 1);
		break;
	case 2:
		if (EF_U8(FLAG_SOUND_16) != 2)
			slide_seeker_tone(0xf262, 5000, 2);
		break;
	}
}

/* 0x7eec4, 50 bytes. End the tone of the infrared seeker (effect 22), give
 * it back its low pitch 0x5622 and clear its state. */
void stop_seeker_tone(void)
{
    ef_addr32 menu = g_effect_samples;

    EF_U8(0x001f9094u) = 0;
    EF_U8(0x001f9098u) = 0;
    if (menu != 0)
        set_sample_rate(EF_U32(menu + 0x58u), 0x5622);
    end_effect_sample(0x16);
}

static uint8_t contact_target_valid_7f9e4(ef_addr32 unit)
{
    ef_flight_group *target = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));

    return target->active != 0 && EF_U8(unit + 0x16cu) != 0xc;
}

/* 0x7f9e4, 440 bytes. Pick the icon code for a unit record (0x47 for none). */
uint8_t select_contact_icon_7f9e4(ef_addr32 unit)
{
    uint8_t kind;
    uint8_t flag;

    if (unit == 0)
        return 0x47;
    kind = EF_U8(unit + 0xe9u);
    flag = g_view_external;
    if (kind >= 0x18) {
        if (kind <= 0x1b || (kind > 0x1f && kind <= 0x24)) {
            if (!contact_target_valid_7f9e4(unit))
                return 0x47;
            return 0x13;
        }
        if (kind <= 0x1f) {
            if (!contact_target_valid_7f9e4(unit))
                return 0x47;
            return 0x38;
        }
    }
    if (kind != 0) {
        if (!contact_target_valid_7f9e4(unit))
            return 0x47;
        if ((EF_U8(unit + 0x26u) & 8u) == 0)
            return 0x47;
        if ((EF_U8(unit + 0x24u) & 0x20u) != 0)
            return 0x43;
        return flag ? 0x42 : 0x26;
    }
    if ((uint16_t)g_watched_unit == EF_U16(unit + 0x16u)) {
        update_rolling_sound(unit);
        if (g_left_engine_running != 0 || g_right_engine_running != 0) {
            if ((EF_U8(unit + 0x24u) & 0x20u) == 0)
                return flag ? 0x42 : 0x3e;
            return flag ? 0x43 : 0x26;
        }
        if ((uint16_t)g_info_percent == 0)
            return 0x47;
        return flag ? 0x42 : 0x3e;
    }
    if ((EF_U8(unit + 0x26u) & 8u) == 0)
        return 0x47;
    if ((EF_U8(unit + 0x24u) & 0x20u) == 0)
        return flag ? 0x42 : 0x3e;
    return flag ? 0x43 : 0x26;
}

/* 0x8018c, 87 bytes. Play effect ITEM once on a free effect channel at the
 * volume VALUE, at most 127. */
void play_effect_at_volume(int16_t item, uint32_t value)
{
    uint8_t kind;
    uint32_t clamped;

    if (g_sound_effects_on == 0)
        return;
    kind = (uint8_t)guest_fn_d70a0(get_sample_priority(EF_U32(g_effect_samples + (uint32_t)((int32_t)item * 4))) & 0xffu);
    if (kind == 0xe)
        return;
    clamped = value < 0x7fu ? value : 0x7fu;
    play_effect_sample(kind, (int32_t)item, 1, (int32_t)clamped);
}

/* 0x802e0, 52 bytes. Play effect ITEM for ever on channel 10, the sound of
 * the viewed unit, at its own volume; 0x47 is none. */
void play_view_sample(int16_t item)
{
    if (g_sound_effects_on == 0 || item == 0x47)
        return;
    play_effect_sample(0xa, (int32_t)item, 0,
                                (int32_t)get_sample_volume(EF_U32(g_effect_samples + (uint32_t)((int32_t)item * 4))));
}

/* 0x80314, 62 bytes. Play the gun (effect 15) for ever on channel 13 at the
 * volume of the view's sound, unless it plays already. */
void play_gun_sound(void)
{
    if (g_sound_effects_on == 0 || g_view_sound_volume == 0)
        return;
    if ((guest_fn_d7594(0xd) & 0xffu) == 0)
        return;
    play_effect_sample(0xd, 0xf, 0, (int32_t)g_view_sound_volume);
}

/* 0x7f6ac, 43 bytes. True when the signed high word of dword +0x16 is at
 * most 7 and word +0x18 differs from the grid marker. */
uint32_t record_mismatches_marker(ef_addr32 record)
{
    if ((EF_S32(record + 0x16u) >> 16) > 7)
        return 0;
    if ((uint16_t)g_local_player == EF_U16(record + 0x18u))
        return 0;
    return 1;
}
