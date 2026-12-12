/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

typedef struct {
    uint32_t *words;
    uint16_t byte_offset;
    uint32_t value;
} flight_seed_word;

static void apply_flight_seed(const flight_seed_word *seed, unsigned count)
{
    while (count != 0u) {
        seed->words[seed->byte_offset / sizeof(uint32_t)] = seed->value;
        ++seed;
        --count;
    }
}

#define FLIGHT_SEED_COUNT(table) (sizeof(table) / sizeof((table)[0]))

/* Keep the original binary64 halves where the flight model loads part
 * of a coefficient before the x87 calculation or preserves one half.
 * The tables update only the specified slots of each parameter block. */
static const flight_seed_word model4_before_inertia[] = {
    /* Profile seed. */
    { g_model_profile_seed, 0x1cu, 0x3ff326e9u },
    { g_model_profile_seed, 0x28u, 0x810624ddu },
    { g_model_profile_seed, 0x58u, 0x0e560419u },
    { g_model_profile_seed, 0x74u, 0x3fe1b22du },
    { g_model_profile_seed, 0x84u, 0x3ffd78d4u },
    /* Tail profile seed. */
    { g_model_tail_profile_seed, 0x08u, 0x6a7ef9dbu },
    { g_model_tail_profile_seed, 0x14u, 0x40084fdfu },
    /* Reference seed. */
    { g_model_reference_seed, 0x1cu, 0x40490000u },
    /* Tail source box. */
    { g_model_tail_source_box, 0x00u, 0x00000000u },
    { g_model_tail_source_box, 0x08u, 0x00000000u },
    { g_model_tail_source_box, 0x0cu, 0x00000000u },
    { g_model_tail_source_box, 0x10u, 0x0624dd2fu },
    { g_model_tail_source_box, 0x1cu, 0x400feb85u },
    { g_model_tail_source_box, 0x2cu, 0x00000000u },
    { g_model_tail_source_box, 0x30u, 0x00000000u },
    { g_model_tail_source_box, 0x38u, 0x6a7ef9dbu },
    /* Secondary source box. */
    { g_model_secondary_source_box, 0x00u, 0x0e560419u },
    { g_model_secondary_source_box, 0x0cu, 0xbfc33333u },
    { g_model_secondary_source_box, 0x18u, 0x0e560419u },
    { g_model_secondary_source_box, 0x1cu, 0x4028322du },
    { g_model_secondary_source_box, 0x28u, 0x9999999au },
    { g_model_secondary_source_box, 0x38u, 0x645a1cacu },
    /* Primary source box. */
    { g_model_primary_source_box, 0x18u, 0xef9db22du },
    { g_model_primary_source_box, 0x28u, 0x00000000u },
    { g_model_primary_source_box, 0x34u, 0x400547aeu },
};

static const flight_seed_word model4_geometry[] = {
    /* Aero seed. */
    { g_model_aero_seed, 0x128u, 0xc30feedeu },
    { g_model_aero_seed, 0x12cu, 0x3fafee02u },
    { g_model_aero_seed, 0x158u, 0x8fb2b3b6u },
    { g_model_aero_seed, 0x15cu, 0x3fc27a54u },
    { g_model_aero_seed, 0x160u, 0xbc6a7efau },
    { g_model_aero_seed, 0x164u, 0x3f989374u },
    { g_model_aero_seed, 0x1a0u, 0x7ef9db23u },
    { g_model_aero_seed, 0x1a4u, 0x3fe0bc6au },
    { g_model_aero_seed, 0x1b0u, 0xf5c28f5cu },
    { g_model_aero_seed, 0x1b4u, 0x3fef5c28u },
    { g_model_aero_seed, 0x1c0u, 0x74bc6a7fu },
    { g_model_aero_seed, 0x1c4u, 0x400a1893u },
    { g_model_aero_seed, 0x1f8u, 0xadab9f56u },
    { g_model_aero_seed, 0x1fcu, 0x40055fd8u },
    { g_model_aero_seed, 0x218u, 0xced91687u },
    { g_model_aero_seed, 0x21cu, 0x3fd353f7u },
    { g_model_aero_seed, 0x228u, 0x652bd3c3u },
    { g_model_aero_seed, 0x230u, 0x00000000u },
    { g_model_aero_seed, 0x234u, 0x00000000u },
    /* Profile seed. */
    { g_model_profile_seed, 0x00u, 0x33333333u },
    { g_model_profile_seed, 0x04u, 0x40033333u },
    { g_model_profile_seed, 0x18u, 0x78d4fdf4u },
    { g_model_profile_seed, 0x20u, 0x6a7ef9dbu },
    { g_model_profile_seed, 0x24u, 0x3feb74bcu },
    { g_model_profile_seed, 0x2cu, 0x40144395u },
    { g_model_profile_seed, 0x30u, 0xd0e56042u },
    { g_model_profile_seed, 0x34u, 0x3fe1db22u },
    { g_model_profile_seed, 0x5cu, 0x4022722du },
    { g_model_profile_seed, 0x60u, 0x147ae148u },
    { g_model_profile_seed, 0x64u, 0x401547aeu },
    { g_model_profile_seed, 0x68u, 0x0624dd2fu },
    { g_model_profile_seed, 0x6cu, 0x3fe79581u },
    { g_model_profile_seed, 0x70u, 0x0e560419u },
    { g_model_profile_seed, 0x78u, 0xd916872bu },
    { g_model_profile_seed, 0x7cu, 0x3ff5f7ceu },
    { g_model_profile_seed, 0x80u, 0xfdf3b646u },
    { g_model_profile_seed, 0x88u, 0x7ced9168u },
    { g_model_profile_seed, 0x8cu, 0x3fde353fu },
    /* Tail profile seed. */
    { g_model_tail_profile_seed, 0x00u, 0x00000000u },
    { g_model_tail_profile_seed, 0x04u, 0x3fec0000u },
    { g_model_tail_profile_seed, 0x0cu, 0x3feb74bcu },
    { g_model_tail_profile_seed, 0x10u, 0x3b645a1du },
    { g_model_tail_profile_seed, 0x18u, 0x6a7ef9dbu },
    { g_model_tail_profile_seed, 0x1cu, 0x3fdb74bcu },
    /* Reference seed. */
    { g_model_reference_seed, 0x00u, 0x00000000u },
    { g_model_reference_seed, 0x04u, 0x40250000u },
    { g_model_reference_seed, 0x08u, 0x00000000u },
    { g_model_reference_seed, 0x0cu, 0x40c38800u },
    { g_model_reference_seed, 0x18u, 0x00000000u },
    { g_model_reference_seed, 0x20u, 0x00000000u },
    { g_model_reference_seed, 0x24u, 0x40af4000u },
    { g_model_reference_seed, 0x28u, 0x5e353f7du },
    { g_model_reference_seed, 0x2cu, 0x4016c9bau },
    { g_model_reference_seed, 0x30u, 0x9999999au },
    { g_model_reference_seed, 0x34u, 0x400d9999u },
    { g_model_reference_seed, 0x38u, 0x00000000u },
    { g_model_reference_seed, 0x3cu, 0x00000000u },
    { g_model_reference_seed, 0x40u, 0x00000000u },
    { g_model_reference_seed, 0x44u, 0x00000000u },
    /* Tail source box. */
    { g_model_tail_source_box, 0x04u, 0x3fec0000u },
    { g_model_tail_source_box, 0x14u, 0x3fef9581u },
    { g_model_tail_source_box, 0x18u, 0x1eb851ecu },
    { g_model_tail_source_box, 0x20u, 0x020c49bau },
    { g_model_tail_source_box, 0x24u, 0x400a872bu },
    { g_model_tail_source_box, 0x28u, 0x00000000u },
    { g_model_tail_source_box, 0x34u, 0x00000000u },
    { g_model_tail_source_box, 0x3cu, 0x3feb74bcu },
    /* Secondary source box. */
    { g_model_secondary_source_box, 0x04u, 0x3fe1b22du },
    { g_model_secondary_source_box, 0x08u, 0x33333333u },
    { g_model_secondary_source_box, 0x10u, 0x33333333u },
    { g_model_secondary_source_box, 0x14u, 0x40257333u },
    { g_model_secondary_source_box, 0x20u, 0xfdf3b646u },
    { g_model_secondary_source_box, 0x24u, 0x3ffd78d4u },
    { g_model_secondary_source_box, 0x2cu, 0x3fc99999u },
    { g_model_secondary_source_box, 0x30u, 0x6872b021u },
    { g_model_secondary_source_box, 0x34u, 0x4024ad91u },
    { g_model_secondary_source_box, 0x3cu, 0x40259f3bu },
    /* Primary source box. */
    { g_model_primary_source_box, 0x00u, 0x083126e9u },
    { g_model_primary_source_box, 0x04u, 0x3fe61cacu },
    { g_model_primary_source_box, 0x08u, 0x00000000u },
    { g_model_primary_source_box, 0x0cu, 0x00000000u },
    { g_model_primary_source_box, 0x10u, 0x8b439581u },
    { g_model_primary_source_box, 0x14u, 0x4003e76cu },
    { g_model_primary_source_box, 0x1cu, 0x402246a7u },
    { g_model_primary_source_box, 0x20u, 0x810624ddu },
    { g_model_primary_source_box, 0x24u, 0x40144395u },
    { g_model_primary_source_box, 0x2cu, 0x00000000u },
    { g_model_primary_source_box, 0x30u, 0x147ae148u },
    { g_model_primary_source_box, 0x38u, 0xcccccccdu },
    { g_model_primary_source_box, 0x3cu, 0x40104cccu },
};

static const flight_seed_word model4_state[] = {
    /* Curve seed. */
    { g_model_curve_seed, 0x00u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x04u, 0xc008624du },
    { g_model_curve_seed, 0x08u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x0cu, 0xbff8624du },
    { g_model_curve_seed, 0x18u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x1cu, 0x3ff8624du },
    { g_model_curve_seed, 0x20u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x24u, 0x3ff8624du },
    { g_model_curve_seed, 0x30u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x34u, 0xbff8624du },
    { g_model_curve_seed, 0x38u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x3cu, 0xc008624du },
    { g_model_curve_seed, 0x40u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x44u, 0xc008624du },
    { g_model_curve_seed, 0x48u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x4cu, 0xc008624du },
    { g_model_curve_seed, 0x50u, 0x9f559b3eu },
    { g_model_curve_seed, 0x54u, 0xc011adabu },
    { g_model_curve_seed, 0x58u, 0xce703afbu },
    { g_model_curve_seed, 0x5cu, 0xc00ad288u },
    { g_model_curve_seed, 0x60u, 0x5e353f7du },
    { g_model_curve_seed, 0x64u, 0xc00249bau },
    { g_model_curve_seed, 0x68u, 0xdbf487fdu },
    { g_model_curve_seed, 0x6cu, 0xbff381d7u },
    { g_model_curve_seed, 0x70u, 0xdbf487fdu },
    { g_model_curve_seed, 0x74u, 0x3ff381d7u },
    { g_model_curve_seed, 0x78u, 0x5e353f7du },
    { g_model_curve_seed, 0x7cu, 0x400249bau },
    { g_model_curve_seed, 0x80u, 0xce703afbu },
    { g_model_curve_seed, 0x84u, 0x400ad288u },
    { g_model_curve_seed, 0x88u, 0x9f559b3eu },
    { g_model_curve_seed, 0x8cu, 0x4011adabu },
    { g_model_curve_seed, 0x90u, 0xdbf487fdu },
    { g_model_curve_seed, 0x94u, 0xbff381d7u },
    { g_model_curve_seed, 0x98u, 0xdbf487fdu },
    { g_model_curve_seed, 0x9cu, 0x3ff381d7u },
    { g_model_curve_seed, 0xa8u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xacu, 0x3fdd42c3u },
    { g_model_curve_seed, 0xb0u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xb4u, 0x3fdd42c3u },
    { g_model_curve_seed, 0xb8u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xbcu, 0x3fdd42c3u },
    { g_model_curve_seed, 0xc0u, 0xdbf487fdu },
    { g_model_curve_seed, 0xc4u, 0x3fe381d7u },
    { g_model_curve_seed, 0xc8u, 0xdbf487fdu },
    { g_model_curve_seed, 0xccu, 0x3fe381d7u },
    { g_model_curve_seed, 0xd0u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xd4u, 0x3fdd42c3u },
    { g_model_curve_seed, 0xd8u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xdcu, 0x3fdd42c3u },
    { g_model_curve_seed, 0xe0u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xe4u, 0x3fdd42c3u },
    { g_model_curve_seed, 0xe8u, 0xdbf487fdu },
    { g_model_curve_seed, 0xecu, 0x3fe381d7u },
    { g_model_curve_seed, 0xf0u, 0xdbf487fdu },
    { g_model_curve_seed, 0xf4u, 0x3fe381d7u },
    /* Motion seed. */
    { g_model_motion_seed, 0x138u, 0x4ae79455u },
    { g_model_motion_seed, 0x13cu, 0x3fb65718u },
    { g_model_motion_seed, 0x208u, 0x5da1796bu },
    { g_model_motion_seed, 0x20cu, 0x3fdbecdeu },
    /* Control seed. */
    { g_model_control_seed, 0x38u, 0x00000000u },
    { g_model_control_seed, 0x3cu, 0x403e0000u },
    { g_model_control_seed, 0x88u, 0x624dd2f2u },
    { g_model_control_seed, 0x8cu, 0xbffd5810u },
    { g_model_control_seed, 0x90u, 0xa3d70a3du },
    { g_model_control_seed, 0x94u, 0xc0003d70u },
    { g_model_control_seed, 0x98u, 0x8e8a71deu },
    { g_model_control_seed, 0x9cu, 0x3ff3f2e4u },
    { g_model_control_seed, 0xd0u, 0xed916873u },
    { g_model_control_seed, 0xd4u, 0x40093f7cu },
    { g_model_control_seed, 0xd8u, 0x00000000u },
    { g_model_control_seed, 0xdcu, 0x00000000u },
    { g_model_control_seed, 0xe0u, 0xeab367a1u },
    { g_model_control_seed, 0xe4u, 0x3ff7b573u },
    { g_model_control_seed, 0x200u, 0x624dd2f2u },
    { g_model_control_seed, 0x204u, 0xbffd5810u },
    { g_model_control_seed, 0x208u, 0xa3d70a3du },
    { g_model_control_seed, 0x20cu, 0x40003d70u },
    { g_model_control_seed, 0x210u, 0x8e8a71deu },
    { g_model_control_seed, 0x214u, 0x3ff3f2e4u },
    /* Power seed. */
    { g_model_power_seed, 0x00u, 0x9999999au },
    { g_model_power_seed, 0x04u, 0x3fe99999u },
    { g_model_power_seed, 0x14u, 0x41086a00u },
    { g_model_power_seed, 0x18u, 0x00000000u },
    { g_model_power_seed, 0x1cu, 0x00000000u },
    { g_model_power_seed, 0x20u, 0x00000000u },
    { g_model_power_seed, 0x24u, 0x00000000u },
    { g_model_power_seed, 0x28u, 0x00000000u },
    { g_model_power_seed, 0x2cu, 0x00000000u },
    { g_model_power_seed, 0x48u, 0xcccccccdu },
    { g_model_power_seed, 0x4cu, 0x40344cccu },
    { g_model_power_seed, 0x5cu, 0x40f86a00u },
    { g_model_power_seed, 0x74u, 0x40080000u },
    { g_model_power_seed, 0x78u, 0xfcce1c58u },
    { g_model_power_seed, 0x7cu, 0x3f400e6au },
    { g_model_power_seed, 0xa8u, 0xd2f1a9fcu },
    { g_model_power_seed, 0xacu, 0x3f60624du },
    { g_model_power_seed, 0xb8u, 0x382daf40u },
    { g_model_power_seed, 0xbcu, 0x3ff0c152u },
    { g_model_power_seed, 0xe4u, 0x40330000u },
    { g_model_power_seed, 0x124u, 0xc0080000u },
    { g_model_power_seed, 0x170u, 0x4ae79455u },
    { g_model_power_seed, 0x174u, 0x3fd65718u },
    { g_model_power_seed, 0x180u, 0x5da1796bu },
    { g_model_power_seed, 0x184u, 0x3febecdeu },
    { g_model_power_seed, 0x1acu, 0x3fd65718u },
    { g_model_power_seed, 0x208u, 0x5da1796bu },
    { g_model_power_seed, 0x20cu, 0xbfebecdeu },
    { g_model_power_seed, 0x308u, 0xa71de69bu },
    { g_model_power_seed, 0x30cu, 0x3fbe48e8u },
    /* Aero seed. */
    { g_model_aero_seed, 0x38u, 0x2d0e5604u },
    { g_model_aero_seed, 0x3cu, 0xbfd79db2u },
    { g_model_aero_seed, 0xb0u, 0x00000000u },
    { g_model_aero_seed, 0xb4u, 0x3ff00000u },
    { g_model_aero_seed, 0xc0u, 0x00000000u },
    { g_model_aero_seed, 0xc4u, 0xbfe00000u },
    { g_model_aero_seed, 0xd0u, 0x00000000u },
    { g_model_aero_seed, 0xd4u, 0xc0140000u },
    { g_model_aero_seed, 0x100u, 0x63886595u },
    { g_model_aero_seed, 0x104u, 0x3fcedc5du },
    { g_model_aero_seed, 0x130u, 0x44d013a9u },
    { g_model_aero_seed, 0x134u, 0x3fa4f0d8u },
    { g_model_aero_seed, 0x140u, 0x9999999au },
    { g_model_aero_seed, 0x144u, 0x3f999999u },
    { g_model_aero_seed, 0x148u, 0x66666666u },
    { g_model_aero_seed, 0x14cu, 0x3fee6666u },
    { g_model_aero_seed, 0x178u, 0x9999999au },
    { g_model_aero_seed, 0x17cu, 0xbfa99999u },
    { g_model_aero_seed, 0x190u, 0xab9f559bu },
    { g_model_aero_seed, 0x194u, 0xbf9fd8adu },
    { g_model_aero_seed, 0x22cu, 0x3fa8e219u },
};

static const flight_seed_word default_geometry[] = {
    /* Profile seed. */
    { g_model_profile_seed, 0x18u, 0x78d4fdf4u },
    { g_model_profile_seed, 0x1cu, 0x3ff326e9u },
    { g_model_profile_seed, 0x20u, 0x6a7ef9dbu },
    { g_model_profile_seed, 0x24u, 0x3feb74bcu },
    { g_model_profile_seed, 0x28u, 0x810624ddu },
    { g_model_profile_seed, 0x2cu, 0x40144395u },
    { g_model_profile_seed, 0x30u, 0xd0e56042u },
    { g_model_profile_seed, 0x34u, 0x3fe1db22u },
    { g_model_profile_seed, 0x70u, 0x0e560419u },
    { g_model_profile_seed, 0x74u, 0x3fe1b22du },
    { g_model_profile_seed, 0x78u, 0xd916872bu },
    { g_model_profile_seed, 0x7cu, 0x3ff5f7ceu },
    { g_model_profile_seed, 0x80u, 0xfdf3b646u },
    { g_model_profile_seed, 0x84u, 0x3ffd78d4u },
    { g_model_profile_seed, 0x88u, 0x7ced9168u },
    { g_model_profile_seed, 0x8cu, 0x3fde353fu },
    /* Tail profile seed. */
    { g_model_tail_profile_seed, 0x00u, 0x00000000u },
    { g_model_tail_profile_seed, 0x04u, 0x3fec0000u },
    { g_model_tail_profile_seed, 0x08u, 0x6a7ef9dbu },
    { g_model_tail_profile_seed, 0x0cu, 0x3feb74bcu },
    { g_model_tail_profile_seed, 0x10u, 0x3b645a1du },
    { g_model_tail_profile_seed, 0x14u, 0x40084fdfu },
    { g_model_tail_profile_seed, 0x18u, 0x6a7ef9dbu },
    { g_model_tail_profile_seed, 0x1cu, 0x3fdb74bcu },
    /* Tail source box. */
    { g_model_tail_source_box, 0x00u, 0x00000000u },
    { g_model_tail_source_box, 0x04u, 0x3fec0000u },
    { g_model_tail_source_box, 0x10u, 0x0624dd2fu },
    { g_model_tail_source_box, 0x14u, 0x3fef9581u },
    { g_model_tail_source_box, 0x18u, 0x1eb851ecu },
    { g_model_tail_source_box, 0x1cu, 0x400feb85u },
    { g_model_tail_source_box, 0x20u, 0x020c49bau },
    { g_model_tail_source_box, 0x24u, 0x400a872bu },
    { g_model_tail_source_box, 0x30u, 0x00000000u },
    { g_model_tail_source_box, 0x34u, 0x00000000u },
    { g_model_tail_source_box, 0x38u, 0x6a7ef9dbu },
    { g_model_tail_source_box, 0x3cu, 0x3feb74bcu },
    /* Secondary source box. */
    { g_model_secondary_source_box, 0x00u, 0x0e560419u },
    { g_model_secondary_source_box, 0x04u, 0x3fe1b22du },
    { g_model_secondary_source_box, 0x08u, 0x33333333u },
    { g_model_secondary_source_box, 0x0cu, 0xbfc33333u },
    { g_model_secondary_source_box, 0x10u, 0x33333333u },
    { g_model_secondary_source_box, 0x14u, 0x40257333u },
    { g_model_secondary_source_box, 0x18u, 0x0e560419u },
    { g_model_secondary_source_box, 0x1cu, 0x4028322du },
    { g_model_secondary_source_box, 0x20u, 0xfdf3b646u },
    { g_model_secondary_source_box, 0x24u, 0x3ffd78d4u },
    { g_model_secondary_source_box, 0x28u, 0x9999999au },
    { g_model_secondary_source_box, 0x2cu, 0x3fc99999u },
    { g_model_secondary_source_box, 0x30u, 0x6872b021u },
    { g_model_secondary_source_box, 0x34u, 0x4024ad91u },
    { g_model_secondary_source_box, 0x38u, 0x645a1cacu },
    { g_model_secondary_source_box, 0x3cu, 0x40259f3bu },
    /* Primary source box. */
    { g_model_primary_source_box, 0x00u, 0x083126e9u },
    { g_model_primary_source_box, 0x04u, 0x3fe61cacu },
    { g_model_primary_source_box, 0x08u, 0x00000000u },
    { g_model_primary_source_box, 0x0cu, 0x00000000u },
    { g_model_primary_source_box, 0x10u, 0x8b439581u },
    { g_model_primary_source_box, 0x14u, 0x4003e76cu },
    { g_model_primary_source_box, 0x18u, 0xef9db22du },
    { g_model_primary_source_box, 0x1cu, 0x402246a7u },
    { g_model_primary_source_box, 0x20u, 0x810624ddu },
    { g_model_primary_source_box, 0x24u, 0x40144395u },
    { g_model_primary_source_box, 0x28u, 0x00000000u },
    { g_model_primary_source_box, 0x2cu, 0x00000000u },
    { g_model_primary_source_box, 0x30u, 0x147ae148u },
    { g_model_primary_source_box, 0x34u, 0x400547aeu },
    { g_model_primary_source_box, 0x38u, 0xcccccccdu },
    { g_model_primary_source_box, 0x3cu, 0x40104cccu },
};

static const flight_seed_word default_reference[] = {
    /* Aero seed. */
    { g_model_aero_seed, 0x128u, 0xc30feedeu },
    { g_model_aero_seed, 0x12cu, 0x3fafee02u },
    { g_model_aero_seed, 0x140u, 0x9999999au },
    { g_model_aero_seed, 0x144u, 0x3f999999u },
    { g_model_aero_seed, 0x148u, 0x66666666u },
    { g_model_aero_seed, 0x14cu, 0x3fee6666u },
    { g_model_aero_seed, 0x158u, 0x8fb2b3b6u },
    { g_model_aero_seed, 0x15cu, 0x3fc27a54u },
    { g_model_aero_seed, 0x164u, 0x3f989374u },
    { g_model_aero_seed, 0x1a0u, 0x7ef9db23u },
    { g_model_aero_seed, 0x1a4u, 0x3fe0bc6au },
    { g_model_aero_seed, 0x1b0u, 0xf5c28f5cu },
    { g_model_aero_seed, 0x1b4u, 0x3fef5c28u },
    { g_model_aero_seed, 0x1c0u, 0x74bc6a7fu },
    { g_model_aero_seed, 0x1c4u, 0x400a1893u },
    { g_model_aero_seed, 0x1f8u, 0xadab9f56u },
    { g_model_aero_seed, 0x1fcu, 0x40055fd8u },
    { g_model_aero_seed, 0x218u, 0xced91687u },
    { g_model_aero_seed, 0x21cu, 0x3fd353f7u },
    { g_model_aero_seed, 0x228u, 0x652bd3c3u },
    { g_model_aero_seed, 0x22cu, 0x3fa8e219u },
    { g_model_aero_seed, 0x230u, 0x00000000u },
    { g_model_aero_seed, 0x234u, 0x00000000u },
    /* Profile seed. */
    { g_model_profile_seed, 0x00u, 0x33333333u },
    { g_model_profile_seed, 0x04u, 0x40033333u },
    /* Reference seed. */
    { g_model_reference_seed, 0x00u, 0x00000000u },
    { g_model_reference_seed, 0x04u, 0x40250000u },
    { g_model_reference_seed, 0x08u, 0x00000000u },
    { g_model_reference_seed, 0x0cu, 0x40c38800u },
    { g_model_reference_seed, 0x18u, 0x00000000u },
    { g_model_reference_seed, 0x20u, 0x00000000u },
    { g_model_reference_seed, 0x24u, 0x40af4000u },
    { g_model_reference_seed, 0x28u, 0x5e353f7du },
    { g_model_reference_seed, 0x2cu, 0x4016c9bau },
    { g_model_reference_seed, 0x30u, 0x66666666u },
    { g_model_reference_seed, 0x34u, 0x40136666u },
    { g_model_reference_seed, 0x38u, 0x00000000u },
    { g_model_reference_seed, 0x3cu, 0x00000000u },
    { g_model_reference_seed, 0x40u, 0x00000000u },
    { g_model_reference_seed, 0x44u, 0x00000000u },
};

static const flight_seed_word default_state[] = {
    /* Curve seed. */
    { g_model_curve_seed, 0x00u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x04u, 0xc008624du },
    { g_model_curve_seed, 0x08u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x0cu, 0xbff8624du },
    { g_model_curve_seed, 0x18u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x1cu, 0x3ff8624du },
    { g_model_curve_seed, 0x20u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x24u, 0x3ff8624du },
    { g_model_curve_seed, 0x30u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x34u, 0xbff8624du },
    { g_model_curve_seed, 0x38u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x3cu, 0xc008624du },
    { g_model_curve_seed, 0x40u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x44u, 0xc008624du },
    { g_model_curve_seed, 0x48u, 0xd2f1a9fcu },
    { g_model_curve_seed, 0x4cu, 0xc008624du },
    { g_model_curve_seed, 0x50u, 0x9f559b3eu },
    { g_model_curve_seed, 0x54u, 0xc011adabu },
    { g_model_curve_seed, 0x58u, 0xce703afbu },
    { g_model_curve_seed, 0x5cu, 0xc00ad288u },
    { g_model_curve_seed, 0x60u, 0x5e353f7du },
    { g_model_curve_seed, 0x64u, 0xc00249bau },
    { g_model_curve_seed, 0x68u, 0xdbf487fdu },
    { g_model_curve_seed, 0x6cu, 0xbff381d7u },
    { g_model_curve_seed, 0x70u, 0xdbf487fdu },
    { g_model_curve_seed, 0x74u, 0x3ff381d7u },
    { g_model_curve_seed, 0x78u, 0x5e353f7du },
    { g_model_curve_seed, 0x7cu, 0x400249bau },
    { g_model_curve_seed, 0x80u, 0xce703afbu },
    { g_model_curve_seed, 0x84u, 0x400ad288u },
    { g_model_curve_seed, 0x88u, 0x9f559b3eu },
    { g_model_curve_seed, 0x8cu, 0x4011adabu },
    { g_model_curve_seed, 0x90u, 0xdbf487fdu },
    { g_model_curve_seed, 0x94u, 0xbff381d7u },
    { g_model_curve_seed, 0x98u, 0xdbf487fdu },
    { g_model_curve_seed, 0x9cu, 0x3ff381d7u },
    { g_model_curve_seed, 0xa8u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xacu, 0x3fdd42c3u },
    { g_model_curve_seed, 0xb0u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xb4u, 0x3fdd42c3u },
    { g_model_curve_seed, 0xb8u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xbcu, 0x3fdd42c3u },
    { g_model_curve_seed, 0xc0u, 0xdbf487fdu },
    { g_model_curve_seed, 0xc4u, 0x3fe381d7u },
    { g_model_curve_seed, 0xc8u, 0xdbf487fdu },
    { g_model_curve_seed, 0xccu, 0x3fe381d7u },
    { g_model_curve_seed, 0xd0u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xd4u, 0x3fdd42c3u },
    { g_model_curve_seed, 0xd8u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xdcu, 0x3fdd42c3u },
    { g_model_curve_seed, 0xe0u, 0xc9eecbfdu },
    { g_model_curve_seed, 0xe4u, 0x3fdd42c3u },
    { g_model_curve_seed, 0xe8u, 0xdbf487fdu },
    { g_model_curve_seed, 0xecu, 0x3fe381d7u },
    { g_model_curve_seed, 0xf0u, 0xdbf487fdu },
    { g_model_curve_seed, 0xf4u, 0x3fe381d7u },
    /* Motion seed. */
    { g_model_motion_seed, 0x138u, 0x4ae79455u },
    { g_model_motion_seed, 0x13cu, 0x3fb65718u },
    { g_model_motion_seed, 0x208u, 0x5da1796bu },
    { g_model_motion_seed, 0x20cu, 0x3fdbecdeu },
    { g_model_motion_seed, 0x248u, 0x4ae79455u },
    { g_model_motion_seed, 0x24cu, 0x3fd65718u },
    /* Control seed. */
    { g_model_control_seed, 0x38u, 0x66666666u },
    { g_model_control_seed, 0x3cu, 0x403ee666u },
    { g_model_control_seed, 0xa0u, 0x00000000u },
    { g_model_control_seed, 0xa4u, 0x4105f900u },
    { g_model_control_seed, 0xa8u, 0x00000000u },
    { g_model_control_seed, 0xacu, 0x4105f900u },
    { g_model_control_seed, 0xb0u, 0x00000000u },
    { g_model_control_seed, 0xb4u, 0x4105f900u },
    { g_model_control_seed, 0x100u, 0x00000000u },
    { g_model_control_seed, 0x104u, 0x40dd4c00u },
    { g_model_control_seed, 0x108u, 0x00000000u },
    { g_model_control_seed, 0x10cu, 0x40dd4c00u },
    { g_model_control_seed, 0x110u, 0x00000000u },
    { g_model_control_seed, 0x114u, 0x40dd4c00u },
    { g_model_control_seed, 0x178u, 0x624dd2f2u },
    { g_model_control_seed, 0x17cu, 0xbffd5810u },
    { g_model_control_seed, 0x180u, 0xa3d70a3du },
    { g_model_control_seed, 0x184u, 0xc0003d70u },
    { g_model_control_seed, 0x188u, 0x930be0dfu },
    { g_model_control_seed, 0x18cu, 0x3fc182a9u },
    { g_model_control_seed, 0x190u, 0x624dd2f2u },
    { g_model_control_seed, 0x194u, 0xbffd5810u },
    { g_model_control_seed, 0x198u, 0xa3d70a3du },
    { g_model_control_seed, 0x19cu, 0xc0003d70u },
    { g_model_control_seed, 0x1a0u, 0x930be0dfu },
    { g_model_control_seed, 0x1a4u, 0x3fc182a9u },
    { g_model_control_seed, 0x1a8u, 0x70a3d70au },
    { g_model_control_seed, 0x1acu, 0x40250a3du },
    { g_model_control_seed, 0x1b0u, 0x00000000u },
    { g_model_control_seed, 0x1b4u, 0x00000000u },
    { g_model_control_seed, 0x1b8u, 0x00000000u },
    { g_model_control_seed, 0x1bcu, 0x00000000u },
    /* Power seed. */
    { g_model_power_seed, 0x00u, 0x33333333u },
    { g_model_power_seed, 0x04u, 0x3ff33333u },
    { g_model_power_seed, 0x14u, 0x40fd4c00u },
    { g_model_power_seed, 0x18u, 0x00000000u },
    { g_model_power_seed, 0x1cu, 0x00000000u },
    { g_model_power_seed, 0x20u, 0x00000000u },
    { g_model_power_seed, 0x24u, 0x00000000u },
    { g_model_power_seed, 0x28u, 0x00000000u },
    { g_model_power_seed, 0x2cu, 0x00000000u },
    { g_model_power_seed, 0x48u, 0xcccccccdu },
    { g_model_power_seed, 0x4cu, 0x40344cccu },
    { g_model_power_seed, 0x5cu, 0x40ed4c00u },
    { g_model_power_seed, 0x74u, 0x40080000u },
    { g_model_power_seed, 0x78u, 0xe1719f80u },
    { g_model_power_seed, 0x7cu, 0x3f264840u },
    { g_model_power_seed, 0xa8u, 0x8db8bac7u },
    { g_model_power_seed, 0xacu, 0x3f46f006u },
    { g_model_power_seed, 0xb8u, 0x382daf40u },
    { g_model_power_seed, 0xbcu, 0x3ff0c152u },
    { g_model_power_seed, 0xe4u, 0x40220000u },
    { g_model_power_seed, 0x124u, 0xc0080000u },
    { g_model_power_seed, 0x170u, 0x382daf40u },
    { g_model_power_seed, 0x174u, 0x3ff0c152u },
    { g_model_power_seed, 0x180u, 0x5da1796bu },
    { g_model_power_seed, 0x184u, 0x3febecdeu },
    { g_model_power_seed, 0x1acu, 0x3fe65718u },
    { g_model_power_seed, 0x208u, 0x382daf40u },
    { g_model_power_seed, 0x20cu, 0x3ff0c152u },
    { g_model_power_seed, 0x308u, 0xa71de69bu },
    { g_model_power_seed, 0x30cu, 0x3fbe48e8u },
    /* Aero seed. */
    { g_model_aero_seed, 0xb0u, 0x00000000u },
    { g_model_aero_seed, 0xb4u, 0x3ff00000u },
    { g_model_aero_seed, 0xc0u, 0x00000000u },
    { g_model_aero_seed, 0xc4u, 0xbff80000u },
    { g_model_aero_seed, 0xd0u, 0x00000000u },
    { g_model_aero_seed, 0xd4u, 0xc0140000u },
    { g_model_aero_seed, 0x100u, 0x63886595u },
    { g_model_aero_seed, 0x104u, 0x3fcedc5du },
    { g_model_aero_seed, 0x160u, 0xbc6a7efau },
    { g_model_aero_seed, 0x178u, 0x9999999au },
    { g_model_aero_seed, 0x17cu, 0xbfa99999u },
    { g_model_aero_seed, 0x190u, 0xab9f559bu },
    { g_model_aero_seed, 0x194u, 0xbf9fd8adu },
    /* Trim seed. */
    { g_model_trim_seed, 0x00u, 0x4dd2f1aau },
    { g_model_trim_seed, 0x04u, 0x40101062u },
    { g_model_trim_seed, 0x08u, 0x00000000u },
    { g_model_trim_seed, 0x0cu, 0x00000000u },
    { g_model_trim_seed, 0x10u, 0xcbfb15b5u },
    { g_model_trim_seed, 0x14u, 0x3ffbc9eeu },
    /* Trim geometry. */
    { g_model_trim_geometry, 0x00u, 0x916872b0u },
    { g_model_trim_geometry, 0x04u, 0xbfef7cedu },
    { g_model_trim_geometry, 0x08u, 0xa3d70a3du },
    { g_model_trim_geometry, 0x0cu, 0xc0003d70u },
    { g_model_trim_geometry, 0x10u, 0xcbfb15b5u },
    { g_model_trim_geometry, 0x14u, 0x3ffbc9eeu },
    /* Initial reference. */
    { g_model_initial_reference, 0x00u, 0x916872b0u },
    { g_model_initial_reference, 0x04u, 0xbfef7cedu },
    { g_model_initial_reference, 0x08u, 0xa3d70a3du },
    { g_model_initial_reference, 0x0cu, 0x40003d70u },
    { g_model_initial_reference, 0x10u, 0xcbfb15b5u },
    { g_model_initial_reference, 0x14u, 0x3ffbc9eeu },
};

static const flight_seed_word model3_geometry[] = {
    /* Profile seed. */
    { g_model_profile_seed, 0x18u, 0x70a3d70au },
    { g_model_profile_seed, 0x1cu, 0x40250a3du },
    { g_model_profile_seed, 0x20u, 0xa3d70a3du },
    { g_model_profile_seed, 0x24u, 0x3fe23d70u },
    { g_model_profile_seed, 0x28u, 0xd70a3d71u },
    { g_model_profile_seed, 0x2cu, 0x402a70a3u },
    { g_model_profile_seed, 0x30u, 0xa3d70a3du },
    { g_model_profile_seed, 0x34u, 0x3fe23d70u },
    { g_model_profile_seed, 0x70u, 0x00000000u },
    { g_model_profile_seed, 0x74u, 0x00000000u },
    { g_model_profile_seed, 0x78u, 0x51eb851fu },
    { g_model_profile_seed, 0x7cu, 0x3fed1eb8u },
    { g_model_profile_seed, 0x80u, 0x70a3d70au },
    { g_model_profile_seed, 0x84u, 0x40160a3du },
    { g_model_profile_seed, 0x88u, 0xd70a3d71u },
    { g_model_profile_seed, 0x8cu, 0x3fdd70a3u },
    /* Tail profile seed. */
    { g_model_tail_profile_seed, 0x00u, 0x66666666u },
    { g_model_tail_profile_seed, 0x04u, 0x400a6666u },
    { g_model_tail_profile_seed, 0x08u, 0x1eb851ecu },
    { g_model_tail_profile_seed, 0x0cu, 0x3ff5eb85u },
    { g_model_tail_profile_seed, 0x10u, 0x0a3d70a4u },
    { g_model_tail_profile_seed, 0x14u, 0x4020a3d7u },
    { g_model_tail_profile_seed, 0x18u, 0xd70a3d71u },
    { g_model_tail_profile_seed, 0x1cu, 0x3fdd70a3u },
    /* Tail source box. */
    { g_model_tail_source_box, 0x00u, 0x66666666u },
    { g_model_tail_source_box, 0x04u, 0x400a6666u },
    { g_model_tail_source_box, 0x10u, 0xae147ae1u },
    { g_model_tail_source_box, 0x14u, 0x3ffee147u },
    { g_model_tail_source_box, 0x18u, 0xa3d70a3du },
    { g_model_tail_source_box, 0x1cu, 0x401c3d70u },
    { g_model_tail_source_box, 0x20u, 0x0a3d70a4u },
    { g_model_tail_source_box, 0x24u, 0x4020a3d7u },
    { g_model_tail_source_box, 0x30u, 0xd70a3d71u },
    { g_model_tail_source_box, 0x34u, 0x3fcd70a3u },
    { g_model_tail_source_box, 0x38u, 0x51eb851fu },
    { g_model_tail_source_box, 0x3cu, 0x3ffd1eb8u },
    /* Secondary source box. */
    { g_model_secondary_source_box, 0x00u, 0x00000000u },
    { g_model_secondary_source_box, 0x04u, 0x00000000u },
    { g_model_secondary_source_box, 0x08u, 0xf5c28f5cu },
    { g_model_secondary_source_box, 0x0cu, 0xbffb5c28u },
    { g_model_secondary_source_box, 0x10u, 0x7ae147aeu },
    { g_model_secondary_source_box, 0x14u, 0x3ff7ae14u },
    { g_model_secondary_source_box, 0x18u, 0x8f5c28f6u },
    { g_model_secondary_source_box, 0x1cu, 0x4018f5c2u },
    { g_model_secondary_source_box, 0x20u, 0x70a3d70au },
    { g_model_secondary_source_box, 0x24u, 0x40140a3du },
    { g_model_secondary_source_box, 0x28u, 0x0a3d70a4u },
    { g_model_secondary_source_box, 0x2cu, 0xc002a3d7u },
    { g_model_secondary_source_box, 0x30u, 0x00000000u },
    { g_model_secondary_source_box, 0x34u, 0x00000000u },
    { g_model_secondary_source_box, 0x38u, 0x851eb852u },
    { g_model_secondary_source_box, 0x3cu, 0x3ff051ebu },
    /* Primary source box. */
    { g_model_primary_source_box, 0x00u, 0x00000000u },
    { g_model_primary_source_box, 0x04u, 0x00000000u },
    { g_model_primary_source_box, 0x08u, 0xf5c28f5cu },
    { g_model_primary_source_box, 0x0cu, 0x3fef5c28u },
    { g_model_primary_source_box, 0x10u, 0x00000000u },
    { g_model_primary_source_box, 0x14u, 0x40308000u },
    { g_model_primary_source_box, 0x18u, 0x8f5c28f6u },
    { g_model_primary_source_box, 0x1cu, 0x403535c2u },
    { g_model_primary_source_box, 0x20u, 0xae147ae1u },
    { g_model_primary_source_box, 0x24u, 0x402ce147u },
    { g_model_primary_source_box, 0x28u, 0xb851eb85u },
    { g_model_primary_source_box, 0x2cu, 0xbfe3851eu },
    { g_model_primary_source_box, 0x30u, 0x00000000u },
    { g_model_primary_source_box, 0x34u, 0x40298000u },
    { g_model_primary_source_box, 0x38u, 0x00000000u },
    { g_model_primary_source_box, 0x3cu, 0x402c0000u },
};

static const flight_seed_word model3_reference[] = {
    /* Profile seed. */
    { g_model_profile_seed, 0x00u, 0x00000000u },
    /* Reference seed. */
    { g_model_reference_seed, 0x00u, 0x00000000u },
    { g_model_reference_seed, 0x04u, 0x40250000u },
    { g_model_reference_seed, 0x08u, 0x00000000u },
    { g_model_reference_seed, 0x18u, 0x00000000u },
    { g_model_reference_seed, 0x2cu, 0x4016c9bau },
};

static const flight_seed_word model3_state[] = {
    /* Curve seed. */
    { g_model_curve_seed, 0x00u, 0x00000000u },
    { g_model_curve_seed, 0x04u, 0x00000000u },
    { g_model_curve_seed, 0x08u, 0x00000000u },
    { g_model_curve_seed, 0x0cu, 0x00000000u },
    { g_model_curve_seed, 0x18u, 0x00000000u },
    { g_model_curve_seed, 0x1cu, 0x00000000u },
    { g_model_curve_seed, 0x20u, 0x00000000u },
    { g_model_curve_seed, 0x24u, 0x00000000u },
    { g_model_curve_seed, 0x30u, 0x00000000u },
    { g_model_curve_seed, 0x34u, 0x00000000u },
    { g_model_curve_seed, 0x38u, 0x00000000u },
    { g_model_curve_seed, 0x3cu, 0x00000000u },
    { g_model_curve_seed, 0x40u, 0x00000000u },
    { g_model_curve_seed, 0x44u, 0x00000000u },
    { g_model_curve_seed, 0x48u, 0x00000000u },
    { g_model_curve_seed, 0x4cu, 0x00000000u },
    { g_model_curve_seed, 0x50u, 0x00000000u },
    { g_model_curve_seed, 0x54u, 0x00000000u },
    { g_model_curve_seed, 0x58u, 0x00000000u },
    { g_model_curve_seed, 0x5cu, 0x00000000u },
    { g_model_curve_seed, 0x60u, 0x00000000u },
    { g_model_curve_seed, 0x64u, 0x00000000u },
    { g_model_curve_seed, 0x68u, 0x00000000u },
    { g_model_curve_seed, 0x6cu, 0x00000000u },
    { g_model_curve_seed, 0x70u, 0x00000000u },
    { g_model_curve_seed, 0x74u, 0x00000000u },
    { g_model_curve_seed, 0x78u, 0x00000000u },
    { g_model_curve_seed, 0x7cu, 0x00000000u },
    { g_model_curve_seed, 0x80u, 0x00000000u },
    { g_model_curve_seed, 0x84u, 0x00000000u },
    { g_model_curve_seed, 0x88u, 0x00000000u },
    { g_model_curve_seed, 0x8cu, 0x00000000u },
    { g_model_curve_seed, 0x90u, 0x00000000u },
    { g_model_curve_seed, 0x94u, 0x00000000u },
    { g_model_curve_seed, 0x98u, 0x00000000u },
    { g_model_curve_seed, 0x9cu, 0x00000000u },
    { g_model_curve_seed, 0xa8u, 0x00000000u },
    { g_model_curve_seed, 0xacu, 0x00000000u },
    { g_model_curve_seed, 0xb0u, 0x00000000u },
    { g_model_curve_seed, 0xb4u, 0x00000000u },
    { g_model_curve_seed, 0xb8u, 0x00000000u },
    { g_model_curve_seed, 0xbcu, 0x00000000u },
    { g_model_curve_seed, 0xc0u, 0x00000000u },
    { g_model_curve_seed, 0xc4u, 0x00000000u },
    { g_model_curve_seed, 0xc8u, 0x00000000u },
    { g_model_curve_seed, 0xccu, 0x00000000u },
    { g_model_curve_seed, 0xd0u, 0x00000000u },
    { g_model_curve_seed, 0xd4u, 0x00000000u },
    { g_model_curve_seed, 0xd8u, 0x00000000u },
    { g_model_curve_seed, 0xdcu, 0x00000000u },
    { g_model_curve_seed, 0xe0u, 0x00000000u },
    { g_model_curve_seed, 0xe4u, 0x00000000u },
    { g_model_curve_seed, 0xe8u, 0x00000000u },
    { g_model_curve_seed, 0xecu, 0x00000000u },
    { g_model_curve_seed, 0xf0u, 0x00000000u },
    { g_model_curve_seed, 0xf4u, 0x00000000u },
    /* Motion seed. */
    { g_model_motion_seed, 0x208u, 0x382daf40u },
    { g_model_motion_seed, 0x20cu, 0x3fd0c152u },
    /* Control seed. */
    { g_model_control_seed, 0x38u, 0x00000000u },
    { g_model_control_seed, 0x3cu, 0x403e0000u },
    { g_model_control_seed, 0x88u, 0x66666666u },
    { g_model_control_seed, 0x8cu, 0xc0186666u },
    { g_model_control_seed, 0x90u, 0xb851eb85u },
    { g_model_control_seed, 0x94u, 0xc005851eu },
    { g_model_control_seed, 0x98u, 0x9999999au },
    { g_model_control_seed, 0x9cu, 0x40039999u },
    { g_model_control_seed, 0xa0u, 0x00000000u },
    { g_model_control_seed, 0xa4u, 0x41324f80u },
    { g_model_control_seed, 0xa8u, 0x00000000u },
    { g_model_control_seed, 0xacu, 0x41324f80u },
    { g_model_control_seed, 0xb0u, 0x00000000u },
    { g_model_control_seed, 0xb4u, 0x41324f80u },
    { g_model_control_seed, 0xd0u, 0x70a3d70au },
    { g_model_control_seed, 0xd4u, 0x40308a3du },
    { g_model_control_seed, 0xd8u, 0x00000000u },
    { g_model_control_seed, 0xdcu, 0x00000000u },
    { g_model_control_seed, 0xe0u, 0x9999999au },
    { g_model_control_seed, 0xe4u, 0x40039999u },
    { g_model_control_seed, 0x100u, 0x00000000u },
    { g_model_control_seed, 0x104u, 0x40c77000u },
    { g_model_control_seed, 0x108u, 0x00000000u },
    { g_model_control_seed, 0x10cu, 0x40c77000u },
    { g_model_control_seed, 0x110u, 0x00000000u },
    { g_model_control_seed, 0x114u, 0x40c77000u },
    { g_model_control_seed, 0x178u, 0x9999999au },
    { g_model_control_seed, 0x17cu, 0xc0029999u },
    { g_model_control_seed, 0x180u, 0x51eb851fu },
    { g_model_control_seed, 0x184u, 0x401b1eb8u },
    { g_model_control_seed, 0x188u, 0x00000000u },
    { g_model_control_seed, 0x18cu, 0x00000000u },
    { g_model_control_seed, 0x190u, 0x9999999au },
    { g_model_control_seed, 0x194u, 0xc0029999u },
    { g_model_control_seed, 0x198u, 0x51eb851fu },
    { g_model_control_seed, 0x19cu, 0xc01b1eb8u },
    { g_model_control_seed, 0x1a0u, 0x00000000u },
    { g_model_control_seed, 0x1a4u, 0x00000000u },
    { g_model_control_seed, 0x1a8u, 0x70a3d70au },
    { g_model_control_seed, 0x1acu, 0x40250a3du },
    { g_model_control_seed, 0x1b0u, 0x00000000u },
    { g_model_control_seed, 0x1b4u, 0x00000000u },
    { g_model_control_seed, 0x1b8u, 0x00000000u },
    { g_model_control_seed, 0x1bcu, 0x00000000u },
    { g_model_control_seed, 0x200u, 0x66666666u },
    { g_model_control_seed, 0x204u, 0xc0186666u },
    { g_model_control_seed, 0x208u, 0xb851eb85u },
    { g_model_control_seed, 0x20cu, 0x4005851eu },
    { g_model_control_seed, 0x210u, 0x9999999au },
    { g_model_control_seed, 0x214u, 0x40039999u },
    /* Power seed. */
    { g_model_power_seed, 0x00u, 0x9999999au },
    { g_model_power_seed, 0x04u, 0x3fe99999u },
    { g_model_power_seed, 0x14u, 0x41098340u },
    { g_model_power_seed, 0x18u, 0x7eb2c421u },
    { g_model_power_seed, 0x1cu, 0x40210de2u },
    { g_model_power_seed, 0x20u, 0xaa16900du },
    { g_model_power_seed, 0x24u, 0x40139464u },
    { g_model_power_seed, 0x28u, 0xaa16900eu },
    { g_model_power_seed, 0x2cu, 0x3ff39464u },
    { g_model_power_seed, 0x48u, 0x00000000u },
    { g_model_power_seed, 0x4cu, 0x40340000u },
    { g_model_power_seed, 0x50u, 0x33333333u },
    { g_model_power_seed, 0x54u, 0x3feb3333u },
    { g_model_power_seed, 0x5cu, 0x00000000u },
    { g_model_power_seed, 0x68u, 0x00000000u },
    { g_model_power_seed, 0x6cu, 0x4143d620u },
    { g_model_power_seed, 0x74u, 0x40000000u },
    { g_model_power_seed, 0x78u, 0xfcce1c58u },
    { g_model_power_seed, 0x7cu, 0x3f400e6au },
    { g_model_power_seed, 0xa8u, 0x00000000u },
    { g_model_power_seed, 0xacu, 0x00000000u },
    { g_model_power_seed, 0xb8u, 0x5da1796bu },
    { g_model_power_seed, 0xbcu, 0x3febecdeu },
    { g_model_power_seed, 0xe4u, 0x40080000u },
    { g_model_power_seed, 0x124u, 0xbff00000u },
    { g_model_power_seed, 0x170u, 0x4ae79455u },
    { g_model_power_seed, 0x174u, 0x3fd65718u },
    { g_model_power_seed, 0x180u, 0x4ae79455u },
    { g_model_power_seed, 0x184u, 0x3fe65718u },
    { g_model_power_seed, 0x1acu, 0x3fc65718u },
    { g_model_power_seed, 0x208u, 0x382daf40u },
    { g_model_power_seed, 0x20cu, 0x3ff0c152u },
    { g_model_power_seed, 0x2e0u, 0x33333333u },
    { g_model_power_seed, 0x2e4u, 0x3fc33333u },
    { g_model_power_seed, 0x308u, 0x9999999au },
    { g_model_power_seed, 0x30cu, 0x3fb99999u },
    /* Aero seed. */
    { g_model_aero_seed, 0x38u, 0x9999999au },
    { g_model_aero_seed, 0x3cu, 0xbfb99999u },
    { g_model_aero_seed, 0x50u, 0x33333333u },
    { g_model_aero_seed, 0x54u, 0xbfd33333u },
    { g_model_aero_seed, 0x58u, 0x9999999au },
    { g_model_aero_seed, 0x5cu, 0x3fb99999u },
    { g_model_aero_seed, 0x100u, 0xcccccccdu },
    { g_model_aero_seed, 0x104u, 0x3ff4ccccu },
    { g_model_aero_seed, 0x128u, 0xc30feedeu },
    { g_model_aero_seed, 0x12cu, 0x3fafee02u },
    { g_model_aero_seed, 0x130u, 0x44d013a9u },
    { g_model_aero_seed, 0x134u, 0x3fa4f0d8u },
    { g_model_aero_seed, 0x140u, 0x00000000u },
    { g_model_aero_seed, 0x144u, 0x3ff00000u },
    { g_model_aero_seed, 0x148u, 0x66666666u },
    { g_model_aero_seed, 0x14cu, 0x3fee6666u },
    { g_model_aero_seed, 0x158u, 0x8fb2b3b6u },
    { g_model_aero_seed, 0x15cu, 0x3fc27a54u },
    { g_model_aero_seed, 0x160u, 0x6a7ef9dbu },
    { g_model_aero_seed, 0x164u, 0x3fa374bcu },
    { g_model_aero_seed, 0x190u, 0x00000000u },
    { g_model_aero_seed, 0x194u, 0x00000000u },
    { g_model_aero_seed, 0x1a0u, 0x00000000u },
    { g_model_aero_seed, 0x1a4u, 0x3ff40000u },
    { g_model_aero_seed, 0x1b0u, 0x66666666u },
    { g_model_aero_seed, 0x1b4u, 0x3ff66666u },
    { g_model_aero_seed, 0x1c0u, 0x00000000u },
    { g_model_aero_seed, 0x1c4u, 0x00000000u },
    { g_model_aero_seed, 0x1e0u, 0x47ae147bu },
    { g_model_aero_seed, 0x1e4u, 0xbfa47ae1u },
    { g_model_aero_seed, 0x1e8u, 0x9999999au },
    { g_model_aero_seed, 0x1ecu, 0xbfd99999u },
    { g_model_aero_seed, 0x1f8u, 0x9999999au },
    { g_model_aero_seed, 0x1fcu, 0x40059999u },
    { g_model_aero_seed, 0x218u, 0x33333333u },
    { g_model_aero_seed, 0x21cu, 0x3fe33333u },
    { g_model_aero_seed, 0x228u, 0x00000000u },
    { g_model_aero_seed, 0x22cu, 0x00000000u },
    { g_model_aero_seed, 0x230u, 0x00000000u },
    { g_model_aero_seed, 0x234u, 0x00000000u },
    /* Profile seed. */
    { g_model_profile_seed, 0x04u, 0x40240000u },
    /* Reference seed. */
    { g_model_reference_seed, 0x0cu, 0x40c38800u },
    { g_model_reference_seed, 0x1cu, 0x40490000u },
    { g_model_reference_seed, 0x20u, 0x00000000u },
    { g_model_reference_seed, 0x24u, 0x40af4000u },
    { g_model_reference_seed, 0x28u, 0x5e353f7du },
    { g_model_reference_seed, 0x30u, 0x00000000u },
    { g_model_reference_seed, 0x34u, 0x402b0000u },
    { g_model_reference_seed, 0x38u, 0x00000000u },
    { g_model_reference_seed, 0x3cu, 0x00000000u },
    { g_model_reference_seed, 0x40u, 0x00000000u },
    { g_model_reference_seed, 0x44u, 0x00000000u },
    /* Trim seed. */
    { g_model_trim_seed, 0x00u, 0x872b020cu },
    { g_model_trim_seed, 0x04u, 0x4023d916u },
    { g_model_trim_seed, 0x08u, 0x00000000u },
    { g_model_trim_seed, 0x0cu, 0x00000000u },
    { g_model_trim_seed, 0x10u, 0x9999999au },
    { g_model_trim_seed, 0x14u, 0x40039999u },
    /* Trim geometry. */
    { g_model_trim_geometry, 0x00u, 0x66666666u },
    { g_model_trim_geometry, 0x04u, 0xc0086666u },
    { g_model_trim_geometry, 0x08u, 0xb851eb85u },
    { g_model_trim_geometry, 0x0cu, 0xc005851eu },
    { g_model_trim_geometry, 0x10u, 0x9999999au },
    { g_model_trim_geometry, 0x14u, 0x40039999u },
    /* Initial reference. */
    { g_model_initial_reference, 0x00u, 0x66666666u },
    { g_model_initial_reference, 0x04u, 0xc0086666u },
    { g_model_initial_reference, 0x08u, 0xb851eb85u },
    { g_model_initial_reference, 0x0cu, 0x4005851eu },
    { g_model_initial_reference, 0x10u, 0x9999999au },
    { g_model_initial_reference, 0x14u, 0x40039999u },
};

static const flight_seed_word shared_contact_geometry[] = {
    /* Profile seed. */
    { g_model_profile_seed, 0x58u, 0x0e560419u },
    { g_model_profile_seed, 0x5cu, 0x4022722du },
    { g_model_profile_seed, 0x60u, 0x147ae148u },
    { g_model_profile_seed, 0x64u, 0x401547aeu },
    { g_model_profile_seed, 0x68u, 0x0624dd2fu },
    { g_model_profile_seed, 0x6cu, 0x3fe79581u },
    /* Tail source box. */
    { g_model_tail_source_box, 0x08u, 0x00000000u },
    { g_model_tail_source_box, 0x0cu, 0x00000000u },
    { g_model_tail_source_box, 0x28u, 0x00000000u },
    { g_model_tail_source_box, 0x2cu, 0x00000000u },
};

static const flight_seed_word shared_flight_state[] = {
    /* Curve seed. */
    { g_model_curve_seed, 0x10u, 0x00000000u },
    { g_model_curve_seed, 0x14u, 0x00000000u },
    { g_model_curve_seed, 0x28u, 0x00000000u },
    { g_model_curve_seed, 0x2cu, 0x00000000u },
    /* Motion seed. */
    { g_model_motion_seed, 0x00u, 0x00000000u },
    { g_model_motion_seed, 0x04u, 0x40c7d000u },
    { g_model_motion_seed, 0x40u, 0x47ae147bu },
    { g_model_motion_seed, 0x44u, 0x403e7ae1u },
    { g_model_motion_seed, 0x48u, 0x66666666u },
    { g_model_motion_seed, 0x4cu, 0x3fe66666u },
    { g_model_motion_seed, 0xd8u, 0x810624ddu },
    { g_model_motion_seed, 0xdcu, 0x40114395u },
    { g_model_motion_seed, 0xe0u, 0x9b3d07c8u },
    { g_model_motion_seed, 0xe4u, 0xbfeb9f55u },
    { g_model_motion_seed, 0x190u, 0x7f336528u },
    { g_model_motion_seed, 0x194u, 0x4012d97cu },
    { g_model_motion_seed, 0x1d0u, 0x00000000u },
    { g_model_motion_seed, 0x1d4u, 0x40000000u },
    { g_model_motion_seed, 0x270u, 0x00000000u },
    { g_model_motion_seed, 0x274u, 0x405e0000u },
    { g_model_motion_seed, 0x290u, 0x00000000u },
    { g_model_motion_seed, 0x294u, 0x40586000u },
    /* Control seed. */
    { g_model_control_seed, 0x00u, 0x00000000u },
    { g_model_control_seed, 0x04u, 0x40554000u },
    { g_model_control_seed, 0x08u, 0x00000000u },
    { g_model_control_seed, 0x0cu, 0x00000000u },
    { g_model_control_seed, 0x10u, 0x00000000u },
    { g_model_control_seed, 0x14u, 0x00000000u },
    { g_model_control_seed, 0x18u, 0x00000000u },
    { g_model_control_seed, 0x1cu, 0x00000000u },
    { g_model_control_seed, 0x20u, 0x66666666u },
    { g_model_control_seed, 0x24u, 0x40146666u },
    { g_model_control_seed, 0x28u, 0x66666666u },
    { g_model_control_seed, 0x2cu, 0x404ee666u },
    { g_model_control_seed, 0x40u, 0x00000000u },
    { g_model_control_seed, 0x44u, 0x4057c000u },
    { g_model_control_seed, 0x48u, 0x00000000u },
    { g_model_control_seed, 0x4cu, 0x40690000u },
    { g_model_control_seed, 0x50u, 0x00000000u },
    { g_model_control_seed, 0x54u, 0x40b19400u },
    { g_model_control_seed, 0xe8u, 0x9999999au },
    { g_model_control_seed, 0xecu, 0xc0029999u },
    { g_model_control_seed, 0xf0u, 0x51eb851fu },
    { g_model_control_seed, 0xf4u, 0xc01b1eb8u },
    { g_model_control_seed, 0xf8u, 0x00000000u },
    { g_model_control_seed, 0xfcu, 0x00000000u },
    { g_model_control_seed, 0x118u, 0x9999999au },
    { g_model_control_seed, 0x11cu, 0xc0029999u },
    { g_model_control_seed, 0x120u, 0x51eb851fu },
    { g_model_control_seed, 0x124u, 0x401b1eb8u },
    { g_model_control_seed, 0x128u, 0x00000000u },
    { g_model_control_seed, 0x12cu, 0x00000000u },
    { g_model_control_seed, 0x148u, 0x70a3d70au },
    { g_model_control_seed, 0x14cu, 0x40250a3du },
    { g_model_control_seed, 0x150u, 0x00000000u },
    { g_model_control_seed, 0x154u, 0x00000000u },
    { g_model_control_seed, 0x158u, 0x00000000u },
    { g_model_control_seed, 0x15cu, 0x00000000u },
    /* Power seed. */
    { g_model_power_seed, 0x08u, 0x00000000u },
    { g_model_power_seed, 0x0cu, 0x00000000u },
    { g_model_power_seed, 0x10u, 0x00000000u },
    { g_model_power_seed, 0x58u, 0x00000000u },
    { g_model_power_seed, 0x70u, 0x00000000u },
    { g_model_power_seed, 0x90u, 0x00000000u },
    { g_model_power_seed, 0x94u, 0x00000000u },
    { g_model_power_seed, 0xe0u, 0x00000000u },
    { g_model_power_seed, 0x100u, 0x00000000u },
    { g_model_power_seed, 0x104u, 0x00000000u },
    { g_model_power_seed, 0x108u, 0x00000000u },
    { g_model_power_seed, 0x10cu, 0x00000000u },
    { g_model_power_seed, 0x110u, 0x9999999au },
    { g_model_power_seed, 0x114u, 0xbfb99999u },
    { g_model_power_seed, 0x120u, 0x00000000u },
    { g_model_power_seed, 0x138u, 0x59d5895fu },
    { g_model_power_seed, 0x13cu, 0x4053a28cu },
    { g_model_power_seed, 0x140u, 0xcccccccdu },
    { g_model_power_seed, 0x144u, 0x3ff4ccccu },
    { g_model_power_seed, 0x148u, 0x00000000u },
    { g_model_power_seed, 0x14cu, 0x00000000u },
    { g_model_power_seed, 0x150u, 0xc28f5c29u },
    { g_model_power_seed, 0x154u, 0xbfe828f5u },
    { g_model_power_seed, 0x1a8u, 0x4ae79455u },
    { g_model_power_seed, 0x258u, 0x382daf40u },
    { g_model_power_seed, 0x25cu, 0x3fd0c152u },
    /* Aero seed. */
    { g_model_aero_seed, 0xf8u, 0xeb851eb8u },
    { g_model_aero_seed, 0xfcu, 0x3fbeb851u },
    { g_model_aero_seed, 0x118u, 0x00000000u },
    { g_model_aero_seed, 0x11cu, 0x00000000u },
    { g_model_aero_seed, 0x150u, 0x9999999au },
    { g_model_aero_seed, 0x154u, 0x3ff19999u },
    { g_model_aero_seed, 0x188u, 0x3e10655fu },
    { g_model_aero_seed, 0x18cu, 0x3f9b9301u },
};

#pragma pack(push, 1)
typedef struct {
    double lateral_origin;
    uint8_t reserved_08[0x18];
    double lateral_extent;
    uint8_t reserved_28[0x30];
    double tilt;
    uint8_t reserved_60[8];
    uint8_t active;
    ef_addr32 spring;
    uint8_t reserved_6d[0x68];
} model_contact;
#pragma pack(pop)

EF_STATIC_ASSERT(model_contact_size, sizeof(model_contact) == 0xd5);
EF_STATIC_ASSERT(model_contact_tilt, offsetof(model_contact, tilt) == 0x58);
EF_STATIC_ASSERT(model_contact_active, offsetof(model_contact, active) == 0x68);
EF_STATIC_ASSERT(model_contact_spring, offsetof(model_contact, spring) == 0x69);

static model_contact *contact_at(unsigned index)
{
    return ef_guest_memory_ptr(g_model_contacts + index * sizeof(model_contact));
}

static ef_addr32 flight_address(const void *pointer)
{
    return (ef_addr32)(uintptr_t)pointer;
}

static void make_contact(unsigned index, const uint32_t *source)
{
    initialize_packed_vector_record(flight_address(contact_at(index)),
        flight_address(source));
}

static void mirror_contact(model_contact *contact)
{
    contact->lateral_origin = -contact->lateral_origin;
    contact->lateral_extent = -contact->lateral_extent;
}

static void allocate_model_contacts(void)
{
    g_model_contact_count = 5u;
    alloc_records_11c020(5u);
    make_contact(0u, g_model_primary_source_box);
    contact_at(0u)->active = 0u;
    make_contact(1u, g_model_primary_source_box);
    contact_at(1u)->active = 0u;
    mirror_contact(contact_at(1u));
    make_contact(2u, g_model_secondary_source_box);
}

static void finish_model_contacts(void)
{
    contact_at(4u)->active = 0u;
    contact_at(4u)->tilt = 1.5707963268;
}

static void initialize_contact_spring(model_contact *contact, double position)
{
    ef_addr32 spring = contact->spring;

    EF_F64(spring) = 0.0;
    EF_F64(spring + 8u) = 0.91;
    EF_F64(spring + 16u) = position - contact->lateral_origin;
    EF_F64(spring + 24u) = 0.46;
}

/* 0x10b4e0, 3274 bytes. Install the model 4 geometry, initialize
 * its three reference inertias, then seed its flight and engine state.
 * This path preserves the existing packed contact-point allocation. */
void initialize_flight_model4_10b4e0(void)
{
    double third_inertia;

    g_model_mode_flags[0x1d] = 1u;
    g_model_mode_flags[0x1c] = 1u;
    apply_flight_seed(model4_before_inertia, FLIGHT_SEED_COUNT(model4_before_inertia));
    g_model_primary_inertia = guest_fn_a4470(g_model4_inertia_factors[0]) *
        g_model4_inertia_factors[1] * g_model4_inertia_factors[2] *
        g_model4_inertia_factors[3];
    g_model_secondary_inertia = guest_fn_a4470(g_model4_inertia_factors[4]) *
        g_model4_inertia_factors[5];
    third_inertia = g_model4_inertia_factors[5] *
        guest_fn_a4470(g_model4_inertia_factors[6]);

    apply_flight_seed(model4_geometry, FLIGHT_SEED_COUNT(model4_geometry));
    g_model_body_axis_bias = 6.899999999999999;
    g_model_tertiary_inertia = third_inertia;
    apply_flight_seed(shared_flight_state, FLIGHT_SEED_COUNT(shared_flight_state));
    apply_flight_seed(model4_state, FLIGHT_SEED_COUNT(model4_state));

    g_model_mode_flags[0x00] = 0u;
    g_model_mode_flags[0x02] = 1u;
    g_model_mode_flags[0x03] = 1u;
    g_model_mode_flags[0x04] = 1u;
    g_model_mode_flags[0x05] = 1u;
    g_model_mode_flags[0x07] = 1u;
    g_model_mode_flags[0x10] = 0u;
    g_model_mode_flags[0x12] = 1u;
    g_model_mode_flags[0x13] = 1u;
    g_model_mode_flags[0x16] = 1u;
}


/* 0x10c1b0, 3725 bytes. Build the default geometry and mirrored
 * contact pairs, then initialize the flight and engine coefficients. */
void initialize_default_flight_geometry_10c1b0(void)
{
    double third_inertia;

    g_model_mode_flags[0x1d] = 1u;
    g_model_mode_flags[0x1c] = 1u;
    apply_flight_seed(shared_contact_geometry, FLIGHT_SEED_COUNT(shared_contact_geometry));
    apply_flight_seed(default_geometry, FLIGHT_SEED_COUNT(default_geometry));

    allocate_model_contacts();
    contact_at(2u)->active = 0u;
    make_contact(3u, g_model_secondary_source_box);
    contact_at(3u)->active = 0u;
    mirror_contact(contact_at(3u));
    make_contact(4u, g_model_tail_source_box);
    finish_model_contacts();

    g_model_reference_seed[7] = 0x40490000u;
    g_model_primary_inertia = guest_fn_a4470(g_default_inertia_factors[0]) *
        g_default_inertia_factors[1] * g_default_inertia_factors[2] *
        g_default_inertia_factors[3];
    g_model_secondary_inertia = guest_fn_a4470(g_default_inertia_factors[4]) *
        g_default_inertia_factors[5];
    third_inertia = g_default_inertia_factors[5] *
        guest_fn_a4470(g_default_inertia_factors[6]);
    apply_flight_seed(default_reference, FLIGHT_SEED_COUNT(default_reference));
    g_model_body_axis_bias = 6.899999999999999;
    g_model_tertiary_inertia = third_inertia;

    apply_flight_seed(shared_flight_state, FLIGHT_SEED_COUNT(shared_flight_state));
    apply_flight_seed(default_state, FLIGHT_SEED_COUNT(default_state));
    g_model_mode_flags[0x00] = 0u;
    g_model_mode_flags[0x02] = 1u;
    g_model_mode_flags[0x03] = 1u;
    g_model_mode_flags[0x04] = 1u;
    g_model_mode_flags[0x05] = 1u;
    g_model_mode_flags[0x07] = 1u;
    g_model_mode_flags[0x08] = 0u;
    g_model_mode_flags[0x10] = 0u;
    g_model_mode_flags[0x12] = 1u;
    g_model_mode_flags[0x13] = 1u;
    g_model_mode_flags[0x16] = 1u;
}


/* 0x10a580, 3936 bytes. Model 3 installs independently allocated
 * spring subrecords for the secondary pair. */
void initialize_flight_model3_10a580(void)
{
    ef_addr32 spring;

    g_model_mode_flags[0x1d] = 1u;
    g_model_mode_flags[0x1c] = 0u;
    apply_flight_seed(shared_contact_geometry, FLIGHT_SEED_COUNT(shared_contact_geometry));
    apply_flight_seed(model3_geometry, FLIGHT_SEED_COUNT(model3_geometry));

    allocate_model_contacts();
    contact_at(2u)->active = 1u;
    spring = tail_jump_11c0a4(1u);
    contact_at(2u)->spring = spring;
    make_contact(3u, g_model_secondary_source_box);
    contact_at(3u)->active = 1u;
    mirror_contact(contact_at(3u));
    spring = tail_jump_11c0a4(1u);
    contact_at(3u)->spring = spring;
    make_contact(4u, g_model_tail_source_box);
    finish_model_contacts();

    initialize_contact_spring(contact_at(2u), g_model3_contact_reference[0]);
    apply_flight_seed(model3_reference, FLIGHT_SEED_COUNT(model3_reference));
    initialize_contact_spring(contact_at(3u), g_model3_contact_reference[1]);

    apply_flight_seed(shared_flight_state, FLIGHT_SEED_COUNT(shared_flight_state));
    apply_flight_seed(model3_state, FLIGHT_SEED_COUNT(model3_state));
    g_model_body_axis_bias = 6.899999999999999;
    g_model_primary_inertia = 200000.0;
    g_model_secondary_inertia = 400000.0;
    g_model_tertiary_inertia = 550000.0;
    g_model_mode_flags[0x03] = 0u;
    g_model_mode_flags[0x04] = 1u;
    g_model_mode_flags[0x05] = 0u;
    g_model_mode_flags[0x00] = 0u;
    g_model_mode_flags[0x02] = 0u;
    g_model_mode_flags[0x07] = 1u;
    g_model_mode_flags[0x08] = 1u;
    g_model_mode_flags[0x10] = 0u;
    g_model_mode_flags[0x12] = 1u;
    g_model_mode_flags[0x13] = 0u;
    g_model_mode_flags[0x16] = 1u;
}
