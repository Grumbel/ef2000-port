/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CONTACT_RECORDS 0x4ddee0u /* pointer to five 0xd5-byte records */
#define CONTACT_RECORD_SIZE 0xd5
#define CONTACT_COUNT 5
#define ACCUMULATE_TOTALS 0x433985u
#define TOTAL_FORCE 0x432950u /* three doubles */
#define TOTAL_MOMENT 0x432910u /* three doubles */
#define SHARED_RECORD_VALUE 0x432990u
#define INPUT_A 0x432da0u
#define INPUT_B 0x432200u
#define INPUT_C 0x432ad8u
#define INPUT_D 0x432c28u

/* Per-record work vectors, laid out as the original stack frame. */
struct contact_frame {
	double rotation[9];
	double projected[3];
	double moment[3];
	double force[3];
};

static ef_addr32 contact_record(int index)
{
	return EF_U32(CONTACT_RECORDS) + (uint32_t)index * CONTACT_RECORD_SIZE;
}

#define FRAME_ADDR(field) ((ef_addr32)(uintptr_t)(field))

/* Update the five contact records: optionally clear the total force
   and moment, share record 2's value with records 2 and 3 when record 2
   is active, then compute each record's force and moment, rotate them
   into the record's frame and accumulate them (0x11c350). */
void update_contact_points_11c20c(void)
{
	struct contact_frame frame;
	int i;

	if (EF_U8(ACCUMULATE_TOTALS) != 0) {
		for (i = 0; i < 3; i++) {
			EF_F64(TOTAL_FORCE + 8 * i) = 0.0;
			EF_F64(TOTAL_MOMENT + 8 * i) = 0.0;
		}
	}
	if (EF_U8(contact_record(2) + 0x68) != 0) {
		double value = EF_F64(SHARED_RECORD_VALUE);

		EF_F64(EF_U32(contact_record(2) + 0x69) + 0x20) = value;
		EF_F64(EF_U32(contact_record(3) + 0x69) + 0x20) = value;
	}

	for (i = 0; i < CONTACT_COUNT; i++) {
		project_triple_11c484(FRAME_ADDR(frame.projected), contact_record(i));
		calculate_contact_load_11c584(FRAME_ADDR(frame.force), FRAME_ADDR(frame.moment), contact_record(i),
		                EF_F64(INPUT_A), EF_F64(INPUT_B), EF_F64(INPUT_C), EF_F64(INPUT_D));
		build_matrix_11c4ec(FRAME_ADDR(frame.rotation), contact_record(i));
		accumulate_contact_load_11c350(FRAME_ADDR(frame.force), FRAME_ADDR(frame.moment), FRAME_ADDR(frame.rotation),
		                contact_record(i));
	}
}

typedef struct EF_PACKED contact_surface_segment {
    double profile[4];
    double weight;
    double lift;
    double lateral;
    double moment;
} contact_surface_segment;

typedef struct EF_PACKED contact_load_record {
    uint8_t geometry[0x40];
    double position[3];
    uint8_t reserved_58[0x10];
    uint8_t segment_count;
    ef_addr32 segments;
    double incidence;
    double lift_coefficient;
    double drag_coefficient;
    double lateral_coefficient;
    double moment_coefficient;
    double lift_load;
    double drag_load;
} contact_load_record;
EF_STATIC_ASSERT(contact_segments_off, offsetof(contact_load_record, segments) == 0x69);
EF_STATIC_ASSERT(contact_incidence_off, offsetof(contact_load_record, incidence) == 0x6d);
EF_STATIC_ASSERT(contact_drag_load_off, offsetof(contact_load_record, drag_load) == 0x9d);
EF_STATIC_ASSERT(contact_segment_size, sizeof(contact_surface_segment) == 0x40);

static double contact_incidence(ef_addr32 address, const double profile[10],
                                const double rotation[9], double projected_rate[3])
{
    const contact_load_record *record = ef_guest_memory_ptr(address);
    double arm[3], local_velocity[3], projected_velocity[3];
    ef_addr32 angular_rate = FRAME_ADDR(&g_control_roll_rate);
    unsigned i;

    for (i = 0; i < 3; ++i)
        arm[i] = rotation[3 * i] * profile[8] + record->position[i] -
                 g_contact_body_origin[i];
    cross_product_doubles(FRAME_ADDR(local_velocity), angular_rate, FRAME_ADDR(arm));
    add_vectors_doubles(FRAME_ADDR(local_velocity), FRAME_ADDR(g_contact_linear_velocity),
                        FRAME_ADDR(local_velocity));
    matrix_mul_vector_b4550(FRAME_ADDR(projected_velocity), FRAME_ADDR(local_velocity),
                           FRAME_ADDR(rotation));
    matrix_mul_vector_b4550(FRAME_ADDR(projected_rate), angular_rate, FRAME_ADDR(rotation));
    return atan2_b4620(projected_velocity[2], projected_velocity[0]);
}

/* Resolve contact loads into the local force and moment vectors. */
void calculate_contact_load_11c584(ef_addr32 force_address, ef_addr32 moment_address,
                                  ef_addr32 address, double density, double speed,
                                  double mach, double unused)
{
    contact_load_record *record = ef_guest_memory_ptr(address);
    double *force = ef_guest_memory_ptr(force_address);
    double *moment = ef_guest_memory_ptr(moment_address);
    double profile[10], rotation[9], projected_rate[3];
    ef_addr32 profile_address = FRAME_ADDR(profile);
    double incidence, slope, drag_base, drag_quadratic, moment_rate;
    double lift_increment = 0.0, moment_increment = 0.0;
    double lift, drag, moment_coefficient, drag_load, lift_load, lateral_moment;
    double sine, cosine;
    volatile double zero = 0.0;
    unsigned i;

    (void)unused;
    box_record_fill_10a0d4(profile_address, address);
    build_matrix_11c4ec(FRAME_ADDR(rotation), address);
    incidence = contact_incidence(address, profile, rotation, projected_rate);
    record->incidence = incidence;

    slope = ratio_formula_11b134(profile_address, mach, 6.0);
    g_contact_profile_mix = profile_mix_11b3c8(profile_address, address, mach, 6.0);
    drag_base = constant_double_11b3c0();
    drag_quadratic = ratio_inverse_11bb80(profile_address, mach, 6.0);
    g_control_pitch_derivative = profile_term_11b73c(profile_address, mach, 6.0);
    g_control_pitch_bias = level_below_11b694(profile_address, 0.0);
    moment_rate = falloff_scaled_11bc40(profile_address, address, mach);

    for (i = 0; i < record->segment_count; ++i) {
        ef_addr32 segment_address = record->segments + i * sizeof(contact_surface_segment);
        contact_surface_segment *segment = ef_guest_memory_ptr(segment_address);
        double profile_offset;

        interp_blend_10a164(FRAME_ADDR(&profile_offset), segment_address, address);
        segment->lift = guest_fn_11b5a8_x(address, profile_address, segment_address,
                                           FRAME_ADDR(&profile_offset),
                                           g_control_sink_angle_limit, 6.0) * segment->weight;
        segment->lateral = zero * segment->weight;
        segment->moment = surface_coefficient_delta_11bdc0(profile_address,
                            FRAME_ADDR(&profile_offset), segment_address, mach, 6.0) * segment->weight;
        lift_increment += segment->lift;
        moment_increment += segment->moment;
    }

    lift = slope * incidence + lift_increment;
    if (lift > 1.2)
        lift = 1.2;
    drag = square_double_b3fd0(lift) * drag_quadratic + drag_base;
    moment_coefficient = moment_rate * projected_rate[0] + moment_increment;
    density *= g_contact_density_scale;

    lift_load = square_double_b3fd0(speed) * density * profile[0] * lift;
    drag_load = square_double_b3fd0(speed) * density * profile[0] * drag;
    lateral_moment = square_double_b3fd0(speed) * density * profile[0] * profile[1] * zero;
    moment[0] = square_double_b3fd0(speed) * density * profile[0] * profile[2] * moment_coefficient;
    cosine = guest_fn_b45a2(incidence);
    sine = guest_fn_b45ac(incidence);
    force[0] = -cosine * drag_load + lift_load * sine;
    force[1] = 0.0;
    force[2] = -lift_load * cosine + -sine * drag_load;
    moment[2] = 0.0;
    moment[1] = lateral_moment - profile[8] * force[2];

    record->lateral_coefficient = 0.0;
    record->lift_coefficient = lift;
    record->drag_coefficient = drag;
    record->moment_coefficient = moment_coefficient;
    record->lift_load = lift_load;
    record->drag_load = drag_load;
}
