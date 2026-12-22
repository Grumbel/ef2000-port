/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Saving the player's flight model into the flight record at 0x4330d9
 * (read back by the loader 0x7957c). */

#include <string.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Copy a double through the x87 like the original. */
static void fpu_copy(void *dst, const void *src);
#pragma aux fpu_copy = "fld qword ptr [eax]" "fstp qword ptr [edx]" \
    parm [edx] [eax] modify exact []
#ifdef EF_DECOMP_NATIVE
static void fpu_copy(void *dst, const void *src)
{
    memcpy(dst, src, 8);
}
#endif

static void copy_double(ef_addr32 dst, ef_addr32 src)
{
	fpu_copy(ef_guest_memory_ptr(dst), ef_guest_memory_ptr(src));
}

static void copy_dwords(ef_addr32 dst, ef_addr32 src, unsigned count)
{
	unsigned i;

	for (i = 0; i < count; ++i)
		EF_U32(dst + i * 4u) = EF_U32(src + i * 4u);
}

typedef struct {
	uint32_t dst;
	uint32_t src;
} copy_pair;

/* Integer copies of whole doubles (record, model). */
static const copy_pair raw_doubles[] = {
	{ 0x0043310bu, 0x00432378u }, { 0x00433113u, 0x00432380u }, { 0x0043311bu, 0x00432388u },
	{ 0x00433123u, 0x004322a8u }, { 0x0043312bu, 0x004322b0u }, { 0x00433133u, 0x004322b8u },
	{ 0x0043313bu, 0x00432338u }, { 0x00433143u, 0x00432340u }, { 0x0043314bu, 0x00432348u },
	{ 0x00433153u, 0x00432230u }, { 0x0043315bu, 0x00432298u }, { 0x00433163u, 0x004321f8u },
};

/* Doubles copied through the x87. */
static const copy_pair fpu_doubles[] = {
	{ 0x004331d3u, 0x00432c28u }, { 0x004331dbu, 0x00432c48u }, { 0x00433203u, 0x00432f40u },
	{ 0x004331ebu, 0x00432ad8u }, { 0x004331f3u, 0x00432f58u }, { 0x004331fbu, 0x004327e8u },
	{ 0x0043320bu, 0x004327e0u }, { 0x00433213u, 0x00432800u }, { 0x0043321bu, 0x00432810u },
	{ 0x00433279u, 0x00432460u }, { 0x00433282u, 0x004328b8u },
};

/* Switch and state bytes. */
static const copy_pair bytes[] = {
	{ 0x004330d9u, 0x00433993u }, { 0x004330dau, 0x00433994u }, { 0x00433273u, 0x0043398cu },
	{ 0x00433276u, 0x0043397cu }, { 0x00433277u, 0x0043398bu }, { 0x00433278u, 0x0043398au },
	{ 0x00433281u, 0x00433991u }, { 0x0043328au, 0x00433995u }, { 0x00433275u, 0x00433987u },
	{ 0x00433274u, 0x00433986u }, { 0x00433293u, 0x00433978u }, { 0x00433294u, 0x00433975u },
	{ 0x00433295u, 0x00433979u }, { 0x00433296u, 0x00433976u }, { 0x004332c7u, 0x0043399cu },
};

/* Products saved as one value (record, factor a, factor b). */
static const uint32_t products[][3] = {
	{ 0x00433243u, 0x00432990u, 0x00432968u },
	{ 0x0043324bu, 0x00432998u, 0x004328e0u },
	{ 0x00433253u, 0x00432948u, 0x00432908u },
	{ 0x00433233u, 0x00432828u, 0x00432818u },
};

/* 0xe4340, 1034 bytes. Save the player's flight model for the loader
 * 0x7957c: rates, velocities and position, the attitude matrix
 * (0x464480, nine doubles), the speed (0x432200, also saved scaled by
 * sqrt(0x432da0 / 0x432da8) through the checked square root 0xa4470),
 * engine and control values, four products and the switch bytes. */
void save_flight_e4340(void)
{
	unsigned i;

	copy_dwords(0x004330dbu, 0x00432320u, 6u);
	for (i = 0; i < sizeof raw_doubles / sizeof raw_doubles[0]; ++i)
		copy_dwords(raw_doubles[i].dst, raw_doubles[i].src, 2u);
	copy_dwords(0x0043316bu, 0x00464480u, 18u);
	copy_double(0x004331b3u, 0x00432200u);
	copy_dwords(0x004331bbu, 0x00432278u, 2u);
	copy_dwords(0x004331c3u, 0x00432218u, 2u);
	EF_F64(0x004331cbu) = g_control_speed * guest_fn_a4470(g_control_dynamic_pressure / EF_F64(0x00432da8u));
	for (i = 0; i < sizeof fpu_doubles / sizeof fpu_doubles[0]; ++i)
		copy_double(fpu_doubles[i].dst, fpu_doubles[i].src);
	for (i = 0; i < sizeof bytes / sizeof bytes[0]; ++i)
		EF_U8(bytes[i].dst) = EF_U8(bytes[i].src);
	for (i = 0; i < sizeof products / sizeof products[0]; ++i)
		EF_F64(products[i][0]) = EF_F64(products[i][1]) * EF_F64(products[i][2]);
	copy_dwords(0x0043325bu, 0x00433359u, 2u);
	copy_double(0x00433263u, 0x004333aau);
	copy_dwords(0x0043326bu, 0x004333fbu, 2u);
	copy_dwords(0x0043328bu, 0x004327f8u, 2u);
	copy_dwords(0x0043329fu, 0x004321d8u, 2u);
	copy_dwords(0x004332a7u, 0x00432198u, 2u);
}
