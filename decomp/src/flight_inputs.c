/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Loading the flight model's inputs from the aircraft input block. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define AUTOPILOT_HOLD 0x00433979u   /* input 0x4338e5 */
#define ATTITUDE_HELD 0x00433983u    /* input 0x433918 */
#define FREEZE_INPUTS 0x0043397fu
#define RESTORE_STATE 0x004332c8u

struct copy {
    uint32_t dst;
    uint32_t src;
};

/* Doubles and single bytes copied unconditionally, after the controls. */
static const struct copy input_doubles[] = {
    { 0x004328f8u, 0x004338c1u }, { 0x00432568u, 0x00433847u },
    { 0x00432590u, 0x0043384fu }, { 0x004327f8u, 0x00433861u },
    { 0x00432f58u, 0x00433869u }, { 0x00432170u, 0x004338dcu },
    { 0x004321a8u, 0x004338e7u }, { 0x004321d8u, 0x004338efu },
    { 0x00432198u, 0x004338f7u },
};

static const struct copy input_bytes[] = {
    { 0x00433991u, 0x004338d9u }, { 0x00433995u, 0x004338dau },
    { 0x0043398bu, 0x00433846u }, { 0x00433986u, 0x00433844u },
    { 0x00433987u, 0x00433845u }, { 0x0043399cu, 0x00433972u },
    { 0x00433978u, 0x004338dbu }, { 0x00433975u, 0x004338e4u },
    { AUTOPILOT_HOLD, 0x004338e5u }, { 0x00433976u, 0x004338e6u },
};

static const struct copy model_doubles[] = {
    { 0x00432240u, 0x00433919u }, { 0x004328e8u, 0x004338b1u },
    { 0x004328f0u, 0x004338b9u }, { 0x00432a50u, 0x00433942u },
    { 0x00432a58u, 0x0043394au }, { 0x00432a60u, 0x00433952u },
    { 0x004329f8u, 0x0043395au }, { 0x00432a00u, 0x00433962u },
    { 0x00432a08u, 0x0043396au }, { 0x00432180u, 0x0043393au },
    { 0x00432f50u, 0x00433879u }, { 0x00432020u, 0x00433881u },
    { 0x00432018u, 0x00433889u }, { 0x00432050u, 0x00433891u },
    { 0x00432cb8u, 0x00433871u },
};

static const struct copy model_bytes[] = {
    { 0x0043397bu, 0x00433973u }, { 0x0043397au, 0x00433974u },
    { 0x0015fa85u, 0x004332cau }, { 0x0015fa84u, 0x004332c9u },
    { 0x0015fa86u, 0x004332cbu }, { 0x0015fa87u, 0x004332cdu },
    { 0x0015fa89u, 0x004332ceu }, { 0x0015fa88u, 0x004332cfu },
    { 0x0043399bu, 0x00433939u },
};

static void copy_words(uint32_t dst, uint32_t src, unsigned count)
{
    unsigned i;

    for (i = 0; i < count; ++i)
        EF_U32(dst + i * 4u) = EF_U32(src + i * 4u);
}

static void copy_table(const struct copy *table, unsigned count, unsigned size)
{
    unsigned i;

    for (i = 0; i < count; ++i) {
        if (size == 1u)
            EF_U8(table[i].dst) = EF_U8(table[i].src);
        else
            copy_words(table[i].dst, table[i].src, 2u);
    }
}

#define COUNT(t) (sizeof(t) / sizeof((t)[0]))

/* 0x000e70fc, 784 bytes. Copy the aircraft input block (0x433843..)
 * into the flight model. The heading, altitude and speed targets are
 * kept while the autopilot holds them or the inputs are frozen; a set
 * restore flag finally reloads the saved flight state. */
void load_flight_inputs_e70fc(void)
{
    uint8_t frozen;
    uint8_t restore;

    if (EF_U8(AUTOPILOT_HOLD) == 0u)
        copy_words(0x004327c0u, 0x00433857u, 2u);
    frozen = EF_U8(FREEZE_INPUTS);
    copy_words(0x00432028u, 0x00433921u, 6u); /* position */
    g_model_mode_flags[15] = EF_U8(0x00433843u);
    EF_U8(ATTITUDE_HELD) = EF_U8(0x00433918u);
    g_control_previous_dynamic_mode = EF_U8(0x00433917u);
    if (frozen == 0u) {
        if (EF_U8(0x00433917u) == 0u)
            copy_words(0x004323b0u, 0x004338c9u, 2u);
        if (EF_U8(ATTITUDE_HELD) == 0u)
            copy_words(0x004322e0u, 0x004338d1u, 2u);
    }
    copy_table(input_doubles, COUNT(input_doubles), 8u);
    g_sink_drive_a = (double)EF_U8(0x0043385fu);
    g_sink_drive_b = (double)EF_U8(0x00433860u);
    copy_table(input_bytes, COUNT(input_bytes), 1u);
    if (EF_U8(AUTOPILOT_HOLD) != 0u)
        copy_words(0x004321b0u, 0x004338ffu, 6u);
    restore = EF_U8(RESTORE_STATE);
    copy_table(model_doubles, COUNT(model_doubles), 8u);
    copy_table(model_bytes, COUNT(model_bytes), 1u);
    if (restore != 0u)
        restore_flight_state_e740c();
}
