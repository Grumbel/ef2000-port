/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Functions that do nothing or return zero. */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0x106a8, 1 bytes. Empty stub (single ret). */
void nop_106a8(void)
{
}

/* 0x151c4, 1 bytes. Empty stub (single ret). */
void nop_151c4(void)
{
}

/* 0x35218, 8 bytes. Send the request with key 0x44. The original loads the
 * key and runs on into 0x35220. */
void send_request_44_35218(void)
{
    send_key_request_35220(0x44u);
}

/* 0x392fc, 1 bytes. Empty stub (single ret). */
void nop_392fc(void)
{
}

/* 0x3930c, 1 bytes. Empty stub (single ret). */
void nop_3930c(void)
{
}

/* 0x3ce2c, 3 bytes. Always 1; stored in g_script_condition_automatic. */
uint8_t script_conditions_are_automatic(void)
{
    return 1;
}

/* 0x4b188, 3 bytes. */
uint8_t return_false_4b188(void)
{
    return 0;
}

/* 0x54008, 5 bytes. Tail jump to the empty stub 0x106a8. */
void nop_54008(void)
{
}

/* 0x54b9c, 1 bytes. Empty stub (single ret). */
void nop_54b9c(void)
{
}

/* 0x68a28, 1 bytes. Empty stub (single ret). */
void nop_68a28(void)
{
}

/* 0x76944, 1 bytes. Empty stub (single ret). */
void nop_76944(void)
{
}

/* 0x80d88, 1 bytes. Empty stub (single ret). */
void nop_80d88(void)
{
}

/* 0x81864, 1 bytes. Empty stub (single ret). */
void nop_81864(void)
{
}

/* 0x866d4, 1 bytes. Empty stub (single ret). */
void nop_866d4(void)
{
}

/* 0x8f3c0, 3 bytes. */
uint32_t return_zero_8f3c0(void)
{
    return 0;
}

/* 0x9be0c, 1 bytes. Empty stub (single ret). */
void nop_9be0c(void)
{
}

/* 0x9d770, 1 bytes. Empty stub (single ret). */
void nop_9d770(void)
{
}

/* 0x9d774, 3 bytes. Empty stub that pops two stack arguments (ret 8). */
void nop_9d774(uint32_t stack_a, uint32_t stack_b)
{
    (void)stack_a;
    (void)stack_b;
}

/* 0x9d778, 4 bytes. Return zero. */
uint8_t return_zero_9d778(void)
{
    return 0;
}

/* 0x9d77c, 1 byte. No-op. */
void nop_9d77c(void)
{
}

/* 0x9dddc, 1 byte. No-op. */
void nop_9dddc(void)
{
}

/* 0xd7760, 1 bytes. Empty stub (single ret). */
void nop_d7760(void)
{
}

/* 0xe5bfe, tail jump. Forward to 0x109e6c. */
uint32_t tail_jump_e5bfe(uint32_t a)
{
    return guest_tail_109e6c(a);
}

/* 0xe7a30, 1 bytes. Empty stub (single ret). */
void nop_e7a30(void)
{
}

/* 0xeb259, 1 bytes. Empty stub (single ret). */
void nop_eb259(void)
{
}

/* 0xfc8c0, 1 bytes. Empty stub (single ret). */
void nop_fc8c0(void)
{
}

/* 0xfd162, 1 bytes. Empty stub (single ret). */
void nop_fd162(void)
{
}

/* 0x10483c, 1 bytes. Empty stub (single ret). */
void nop_10483c(void)
{
}

/* 0x109e6c, 3 bytes. */
uint32_t return_zero_109e6c(void)
{
    return 0;
}

/* 0x10d9e0, 3 bytes. Always 0: the Cybermax headset is not supported in this
 * build. */
uint32_t find_cybermax_headset(void)
{
    return 0;
}

/* 0x1105c3, 3 bytes. Return zero. */
uint32_t return_zero_1105c3(void)
{
    return 0;
}

/* 0x1105d0, 3 bytes. Stub that discards three stack arguments. */
void discard_three_1105d0(uint32_t stack_a, uint32_t stack_b,
                          uint32_t stack_c)
{
    (void)stack_a;
    (void)stack_b;
    (void)stack_c;
}

/* 0x1105d4, 3 bytes. Stub that discards two stack arguments. */
void discard_two_1105d4(uint32_t stack_a, uint32_t stack_b)
{
    (void)stack_a;
    (void)stack_b;
}

/* 0x33618, 1 byte. Empty routine of the menus: gnNewParity and gnNewStopbits. */
void nop_33618(void)
{
}

/* 0xbc18, 1 byte. Empty routine of the menus: gpwLoadSaveCampaign. */
void nop_bc18(void)
{
}

/* 0x84dd8, 1 byte. Empty routine of the menus: the help routines of four menus. */
void nop_84dd8(void)
{
}

/* 0x699d0, 1 byte. Empty routine of the menus: gpwRedrawCurrentWeaponWindow. */
void nop_699d0(void)
{
}

/* 0x699f0, 1 byte. Empty routine of the menus: onopenBigCurrentWeapon. */
void nop_699f0(void)
{
}
