/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define GROUND_SPEED 0x1a3078u      /* double, m/s */
#define KNOTS_PER_MPS 0x188718u     /* double 1 / 0.515 */
#define ROLL_KNOTS 0x12b084u        /* dword, rounded ground speed */
#define ROLL_SOUND_ON 0x12b088u     /* byte, rolling loop (control 3) active */
#define ROLL_START_PLAYED 0x12b089u /* byte, start cue (control 2) played */
#define ROLL_PITCH_KNOTS 0x12b0ccu  /* dword, speed last sent to the voices */
#define SOUND_ENABLED 0x126528u     /* byte */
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
void update_rolling_sound_7f850(ef_addr32 unit)
{
	ef_addr32 sample;
	int32_t saved_pitch;
	int i;

	if (unit == 0)
		return;
	if (EF_U8(unit + UNIT_ON_GROUND) == 0) {
		if (EF_U8(ROLL_SOUND_ON) != 0) {
			ui_release_matching_control(ROLL_LOOP_CONTROL);
			EF_U8(ROLL_SOUND_ON) = 0;
			EF_U8(ROLL_START_PLAYED) = 0;
		}
		return;
	}
	EF_S32(ROLL_KNOTS) = (int32_t)truncate_9d72c(
		guest_fn_e86f7_x(EF_F64(GROUND_SPEED) * EF_F64(KNOTS_PER_MPS)));

	if (EF_U8(ROLL_START_PLAYED) == 0 && EF_U8(SOUND_ENABLED) != 0
	    && (EF_U8(unit + UNIT_FLAGS) & 0x10u) == 0 && EF_S32(ROLL_KNOTS) > 5) {
		claim_ui_slot_801e4(ROLL_START_CONTROL, 1, 1);
		EF_U8(ROLL_START_PLAYED) = 1;
	}

	if (EF_U8(ROLL_SOUND_ON) == 0) {
		if ((EF_U8(unit + UNIT_FLAGS) & 0x10u) != 0 || EF_S32(ROLL_KNOTS) <= 10)
			return;
		sample = EF_U32(EF_U32(SOUND_BANK) + 0xcu);
		saved_pitch = get_high_word_d771c(sample);
		set_word_d7714(sample, (uint16_t)EF_U32(ROLL_KNOTS));
		claim_ui_slot_801e4(ROLL_LOOP_CONTROL, 0, 1);
		set_word_d7714(EF_U32(EF_U32(SOUND_BANK) + 0xcu), (uint16_t)saved_pitch);
		EF_U8(ROLL_SOUND_ON) = 1;
		return;
	}

	if ((EF_U8(unit + UNIT_FLAGS) & 0x10u) == 0 && EF_S32(ROLL_KNOTS) > 10) {
		if (EF_S32(ROLL_KNOTS) == EF_S32(ROLL_PITCH_KNOTS))
			return;
		for (i = 0; i < ROLL_VOICES; ++i) {
			if (EF_U8(VOICE_KIND + (uint32_t)i) == 3) {
				channel_call_102858_d73b8((uint8_t)i, EF_U32(ROLL_KNOTS));
				EF_U32(ROLL_PITCH_KNOTS) = EF_U32(ROLL_KNOTS);
			}
		}
		return;
	}
	ui_release_matching_control(ROLL_LOOP_CONTROL);
	EF_U8(ROLL_SOUND_ON) = 0;
}

#define VIEW_SOUND_ON 0x12b070u      /* byte, sound feature enabled */
#define VIEW_MODE 0x12db9eu          /* byte, current view mode */
#define VIEW_SAMPLE 0x12b080u        /* dword, sample playing on voice 10 */
#define VIEW_DISTANCE 0x1f907cu      /* dword, squared distance of the source */
#define VIEW_VOLUME 0x12b07cu        /* dword, volume from the sample share */
#define VIEW_VOLUME_SENT 0x12b0b8u   /* dword, volume last sent to voices 10/13 */
#define VIEW_AUDIBLE 0x12b078u       /* byte, source is audible outside */
#define VIEW_PITCH 0x1f9080u         /* dword, pitch sent to voice 10 */
#define VIEW_THROTTLE_SENT 0x12b0bcu /* word */
#define VIEW_INSIDE 0x21454au        /* byte, cockpit view */
#define VIEW_TARGET_TYPE 0x19bb5eu   /* word, type index of the viewed group */
#define VIEW_TARGET_MEMBER 0x12dc34u /* byte */
#define VIEW_CHASE_UNIT 0x1a8236u    /* word, 0xff = none */
#define VIEW_CHASE_A 0x1a821cu       /* dword, record */
#define VIEW_CHASE_B 0x1a8210u       /* dword, record */
#define VIEW_TRACK_UNIT 0x1a823cu    /* word */
#define VIEW_OBJECT 0x20f15cu        /* dword, viewed object */
#define VIEW_MODE_24_BUSY 0x12dc76u  /* word */
#define REPLAY_ACTIVE 0x196fe8u      /* byte */
#define REPLAY_KIND 0x19707du        /* byte, 1..7 */
#define REPLAY_UNIT 0x197061u        /* dword */
#define REPLAY_OBJECT 0x197065u      /* dword */
#define PLAYER_UNIT_WORD 0x1f71cau
#define PLAYER_THROTTLE 0x19724eu    /* word */
#define PLAYER_BURNER 0x1a3040u      /* double */
#define UNIT_TYPES 0x19bb58u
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
	EF_U32(VIEW_DISTANCE) = camera_distance_sq_7f6d8(unit);
	return unit;
}

static void view_set_audible_outside(void)
{
	EF_U8(VIEW_AUDIBLE) = EF_U8(VIEW_INSIDE) == 0;
}

/* Advance a one-shot flag: 1 becomes 2, anything else releases. */
static void view_step_flag(uint32_t flag, uint16_t sample)
{
	if (EF_U8(flag) == 1)
		EF_U8(flag) = 2;
	else {
		ui_release_matching_control(sample);
		EF_U8(flag) = 0;
	}
}

/* Move sample 0x16 toward PITCH in steps of STEP; once there, play it. */
static void view_slide_sample_16(uint16_t pitch, uint16_t step, uint8_t state)
{
	ef_addr32 record;

	ui_release_matching_control(SAMPLE_16);
	record = SAMPLE_RECORD(SAMPLE_16);
	if (get_word_d76fc(record) != pitch) {
		add_word_d7704(record, step);
		claim_ui_slot_801e4(SAMPLE_16, 0, 0);
		return;
	}
	claim_ui_slot_801e4(SAMPLE_16, 0, 0);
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
void update_view_sound_7ef14(void)
{
	uint8_t sample = NO_SAMPLE;
	ef_addr32 unit = 0;
	int fixed_sample = 0;
	ef_addr32 record;
	int32_t limit, level, saved_level;
	uint16_t saved_pitch = 0;

	if (EF_U8(VIEW_SOUND_ON) == 0)
		return;

	switch (EF_U8(VIEW_MODE)) {
	case 0x2b:
	case 0x3c:
		unit = view_unit_source(lookup_filtered_indexed_object(EF_S16(
			EF_U32(UNIT_TYPES) + (int32_t)EF_S16(VIEW_TARGET_TYPE) * 0xca
			+ (uint32_t)EF_U8(VIEW_TARGET_MEMBER) * 2u + 0x50u)), &sample);
		view_set_audible_outside();
		break;
	case 0x3b:
		unit = lookup_filtered_indexed_object(EF_S16(PLAYER_UNIT_WORD));
		if (unit != 0)
			unit = lookup_filtered_indexed_object(EF_S16(unit + 0x43u));
		view_unit_source(unit, &sample);
		view_set_audible_outside();
		break;
	case 0x2d:
	case 0x2e:
	case 0x48:
		if (EF_S16(VIEW_CHASE_UNIT) != 0xff)
			unit = lookup_filtered_indexed_object(EF_S16(VIEW_CHASE_UNIT));
		else if (EF_U32(VIEW_CHASE_A) != 0) {
			if (EF_U16(EF_U32(VIEW_CHASE_A) + 0x1au) == 0)
				unit = EF_U32(VIEW_CHASE_A);
		} else if (EF_U32(VIEW_CHASE_B) != 0 && EF_U16(EF_U32(VIEW_CHASE_B) + 0x1au) == 0)
			unit = EF_U32(VIEW_CHASE_B);
		view_unit_source(unit, &sample);
		EF_U8(VIEW_AUDIBLE) = 0;
		break;
	case 0x3e:
	case 0x3f:
		unit = view_unit_source(lookup_filtered_indexed_object(EF_S16(VIEW_TRACK_UNIT)), &sample);
		EF_U8(VIEW_AUDIBLE) = 0;
		break;
	case 0x06:
	case 0x0f:
	case 0x43:
	case 0x44:
		fixed_sample = 1;
		sample = object_glyph_7fb9c(EF_U32(VIEW_OBJECT));
		EF_U32(VIEW_DISTANCE) = squared_distance_7f7dc(EF_U32(VIEW_OBJECT));
		EF_U8(VIEW_AUDIBLE) = 0;
		break;
	case 0x10:
		fixed_sample = 1;
		sample = object_glyph_7fb9c(EF_U32(VIEW_OBJECT));
		EF_U32(VIEW_DISTANCE) = 0;
		EF_U8(VIEW_AUDIBLE) = 0;
		break;
	case 0x24:
		if (EF_U16(VIEW_MODE_24_BUSY) == 0) {
			sample = 0x46;
			fixed_sample = 1;
			EF_U32(VIEW_DISTANCE) = 0;
		}
		break;
	default:
		if (EF_U8(REPLAY_ACTIVE) != 1) {
			unit = view_unit_source(lookup_filtered_indexed_object(EF_S16(PLAYER_UNIT_WORD)), &sample);
			view_set_audible_outside();
			break;
		}
		switch (EF_U8(REPLAY_KIND)) {
		case 1:
		case 3:
		case 5:
		case 6:
			unit = view_unit_source(EF_U32(REPLAY_UNIT), &sample);
			EF_U32(VIEW_DISTANCE) >>= 2;
			view_set_audible_outside();
			break;
		case 2:
		case 7:
			sample = object_glyph_7fb9c(EF_U32(REPLAY_OBJECT));
			EF_U32(VIEW_DISTANCE) = squared_distance_7f7dc(EF_U32(REPLAY_OBJECT)) >> 2;
			fixed_sample = 1;
			EF_U8(VIEW_AUDIBLE) = 0;
			break;
		}
		break;
	}

	EF_U32(VIEW_VOLUME) = remaining_share_7fc34(EF_U32(VIEW_DISTANCE), sample);
	if (unit != 0 && (EF_U8(unit + 0x24u) & 0x0cu) == 0) {
		record = SAMPLE_RECORD(sample);
		if (EF_U16(unit + 0x16u) == EF_U16(PLAYER_UNIT_WORD)) {
			limit = EF_S16(PLAYER_THROTTLE);
			level = limit < get_high_word_d771c(record) ? limit : get_high_word_d771c(record);
			if ((uint32_t)level < EF_U32(VIEW_VOLUME))
				EF_U32(VIEW_VOLUME) = (uint32_t)level;
			EF_S32(VIEW_PITCH) = (int32_t)get_word_d76fc(record)
				+ (EF_S16(PLAYER_THROTTLE) - 60) * 100;
			if (EF_S32(VIEW_PITCH) < 0)
				EF_U32(VIEW_PITCH) = NO_PITCH;
			channel_call_102824_d7458(VIEW_VOICE, EF_U32(VIEW_PITCH));
			EF_U16(VIEW_THROTTLE_SENT) = EF_U16(PLAYER_THROTTLE);
			if (EF_F64(PLAYER_BURNER) > 8.5) {
				add_to_word_11(SAMPLE_RECORD(BURNER_SAMPLE), (uint16_t)(int32_t)
					truncate_9d72c(EF_F64(PLAYER_BURNER) * 3.0 + 20.0));
				claim_ui_slot_801e4(BURNER_SAMPLE, 1, 0);
			}
		} else if (EF_U32(VIEW_PITCH) != NO_PITCH) {
			channel_call_102824_d7458(VIEW_VOICE, get_word_d76fc(record));
			EF_U32(VIEW_PITCH) = NO_PITCH;
		}
	} else {
		ui_release_matching_control(BURNER_SAMPLE);
		if (!fixed_sample)
			sample = NO_SAMPLE;
	}

	if (EF_U32(VIEW_VOLUME_SENT) != EF_U32(VIEW_VOLUME)) {
		channel_call_102858_d73b8(VIEW_VOICE, EF_U32(VIEW_VOLUME));
		channel_call_102858_d73b8(SECOND_VOICE, EF_U32(VIEW_VOLUME));
		EF_U32(VIEW_VOLUME_SENT) = EF_U32(VIEW_VOLUME);
	}

	if (sample != EF_U8(VIEW_SAMPLE)) {
		saved_level = get_high_word_d771c(SAMPLE_RECORD(sample));
		set_word_d7714(SAMPLE_RECORD(sample), (uint16_t)EF_U32(VIEW_VOLUME));
		if (EF_U32(VIEW_PITCH) != NO_PITCH) {
			saved_pitch = get_word_d76fc(SAMPLE_RECORD(sample));
			set_word_d76f4(SAMPLE_RECORD(sample), (uint16_t)EF_U32(VIEW_PITCH));
		}
		channel_start_d74d0(VIEW_VOICE);
		show_menu_item_802e0(sample);
		EF_U32(VIEW_SAMPLE) = sample;
		EF_U16(VIEW_THROTTLE_SENT) = 0;
		set_word_d7714(SAMPLE_RECORD(sample), (uint16_t)(int16_t)saved_level);
		if (EF_U32(VIEW_PITCH) != NO_PITCH)
			set_word_d76f4(SAMPLE_RECORD(sample), saved_pitch);
	}

	if (EF_U32(VIEW_VOLUME) == 0)
		EF_U32(VIEW_VOLUME) = (uint32_t)get_high_word_d771c(SAMPLE_RECORD(sample));

	if (EF_U8(FLAG_SOUND_D) != 0) {
		if (EF_U8(FLAG_SOUND_D) == 1)
			EF_U8(FLAG_SOUND_D) = 2;
		else {
			channel_start_d74d0(SECOND_VOICE);
			EF_U8(FLAG_SOUND_D) = 0;
		}
	}
	if (EF_U8(FLAG_SOUND_1B) != 0) {
		if (EF_U8(FLAG_SOUND_1B) == 1 && EF_U8(VIEW_AUDIBLE) != 0)
			EF_U8(FLAG_SOUND_1B) = 2;
		else if (EF_U8(FLAG_SOUND_1B) == 2 || EF_U8(VIEW_AUDIBLE) == 0) {
			ui_release_matching_control(SAMPLE_1B);
			EF_U8(FLAG_SOUND_1B) = 0;
		}
	}
	if (EF_U8(FLAG_SOUND_16) != 0)
		view_step_flag(FLAG_SOUND_16, SAMPLE_16);

	if (EF_U8(WANT_SOUND_16) == 0 && EF_U8(FLAG_SOUND_16) == 0)
		return;
	switch (EF_U8(WANT_SOUND_16)) {
	case 0:
		ui_release_matching_control(SAMPLE_16);
		set_word_d76f4(SAMPLE_RECORD(SAMPLE_16), 0x5622);
		EF_U8(FLAG_SOUND_16) = 0;
		break;
	case 1:
		if (EF_U8(FLAG_SOUND_16) != 1)
			view_slide_sample_16(0x5622, (uint16_t)-5000, 1);
		break;
	case 2:
		if (EF_U8(FLAG_SOUND_16) != 2)
			view_slide_sample_16(0xf262, 5000, 2);
		break;
	}
}
