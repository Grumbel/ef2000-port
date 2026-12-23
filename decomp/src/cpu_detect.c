/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_platform.h"

#define CPU_VENDOR        0x0016114au /* 12 bytes, CPUID leaf 0 */
#define CPU_INTEL_VENDOR  0x0016115du /* "GenuineIntel" */

#define EFLAGS_AC 0x00040000u
#define EFLAGS_ID 0x00200000u

/* 0xf2819, 185 bytes: classify the CPU. A CPU that cannot toggle EFLAGS.AC
 * is a 386; one that cannot toggle EFLAGS.ID is a 486 without CPUID. With
 * CPUID the vendor string, the signature and its family, model and stepping
 * are stored. The vendor test compares only the first byte ("G"), as the
 * original REPZ CMPSB runs with a count of one. */
void detect_cpu_f2819(void)
{
	uint32_t signature;

	g_cpu_family = 3;
	if (platform_toggle_eflags(EFLAGS_AC) == 0)
		return;
	g_cpu_family = 4;
	if (platform_toggle_eflags(EFLAGS_ID) == 0)
		return;
	g_cpu_has_cpuid = 1;
	platform_cpuid_vendor(CPU_VENDOR);
	if (EF_U8(CPU_VENDOR) == EF_U8(CPU_INTEL_VENDOR))
		g_cpu_is_intel = 1;
	signature = platform_cpuid_signature();
	g_cpu_signature = signature;
	g_cpu_family = (uint8_t)((signature & 0xf00u) >> 8);
	g_cpu_stepping = (uint8_t)(signature & 0x0fu);
	g_cpu_model = (uint8_t)((signature & 0xf0u) >> 4);
}

/* 0x11016c, 82 bytes. Pentium FDIV bug probe: when the CPU level 0x13719d is at least 3, compute 4195835 - (4195835 / 3145727) * 3145727 and set bit 0 of 0x1631f0 (use the FPU emulation) when the residue exceeds the constant at 0x1952cc. */
void fdiv_bug_probe_11016c(void)
{
    volatile double a = 4195835.0;
    volatile double b = 3145727.0;
    if (EF_U8(0x0013719du) >= 3u) {
        double residue = a - (a / b) * b;
        if (residue > 1e-08)
            EF_U8(0x001631f0u) = (uint8_t)(EF_U8(0x001631f0u) | 1u);
    }
}
