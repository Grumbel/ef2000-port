/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */
#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* 0xa7b98, 21 bytes. Return the old cursor, then advance without alignment
 * or bounds checks. Unsigned addition preserves the original wraparound. */
ef_addr32 menu_allocate_a7b98(uint32_t size)
{
    ef_addr32 result = EF_U32(0x004191c8u);
#ifdef EF_DECOMP_NATIVE
    if (!result || result < g_menu_pool_base ||
        result > g_state_pool_base || size > g_state_pool_base - result)
        native_menu_boundary(0xa7b98u);
#endif
    EF_U32(0x004191c8u) = result + size;
    return result;
}

/* 0xa7bbc, 21 bytes. The same bump allocator over the cursor at 0x4191c4. */
ef_addr32 state_allocate_a7bbc(uint32_t size)
{
    ef_addr32 result = EF_U32(0x004191c4u);
    EF_U32(0x004191c4u) = result + size;
    return result;
}

/* 0xa7b80, 10 bytes. Value of the environment variable "langdir". */
uint32_t getenv_langdir(void)
{
    return guest_fn_9c858_arg(0x0018d57cu);
}

/* 0xa7b8c, 11 bytes. Dword 0x4191c8 = result of 0xb3f48. */
void latch_b3f48(void)
{
    EF_U32(0x004191c8u) = get_menu_pool_base();
}

/* 0xa7bb0, 11 bytes. Dword 0x4191c4 = 0xb3f50(). */
void latch_b3f50(void)
{
    EF_U32(0x004191c4u) = get_state_pool_base();
}

/* 0xab8b0, 17 bytes. Latch the pool global (0xc382c) into 0x41ec14; all registers but EAX preserved. */
void latch_c382c(void)
{
    EF_U32(0x0041ec14u) = get_work_frame_b();
}

/* 0xab8c4, 28 bytes. Rewind the UI pool cursor 0x137270 to its base 0x13726c and clear the pool (byte size 0x41ecd4). */
void clear_pool_ab8c4(void)
{
    ef_addr32 base = g_ui_pool_base;

    g_ui_pool_cursor = base;
    fill_bytes_b3fb0(base, 0u, g_ui_pool_size);
}

/* 0xab8e0, 38 bytes. Take SIZE bytes from the arena as the UI pool: base and cursor 0x13726c/0x137270, size 0x41ecd4, end 0x137274; then clear it. */
void init_pool_ab8e0(uint32_t size)
{
    ef_addr32 base = arena_take_e29e8(size);

    g_ui_pool_base = base;
    g_ui_pool_cursor = base;
    g_ui_pool_size = size;
    g_ui_pool_end = base + size;
    clear_pool_ab8c4();
}
