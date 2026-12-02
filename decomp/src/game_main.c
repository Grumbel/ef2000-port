/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

#define PLAYVIDEO_OPTION  0x0018a7e8u
#define SHAPE_CLUMP       0x001603f4u
#define SS_CLUMP          0x0016040cu
#define RELEASE_CLUMPS    0x0008b260u

/* 0x8b274, 100 bytes. Watcom __CMain enters here with argc and argv.
 * Guest entry calls also serve as boundaries in the native startup probe. */
uint32_t candidate_game_main(uint32_t argc, ef_addr32 argv)
{
    if (argc == 2u &&
        ascii_stricmp_9d524(PLAYVIDEO_OPTION, EF_U32(argv + 4u)) == 0) {
        guest_fn_8b2d8();
        return 0;
    }

    init_arena_e29a0();
    guest_fn_8b39c();
    guest_fn_ea470(1u);
    guest_fn_ea270(SHAPE_CLUMP);
    guest_fn_ea270(SS_CLUMP);
    guest_fn_9c3cf(RELEASE_CLUMPS);
    return guest_fn_aaee8(argc, argv);
}
