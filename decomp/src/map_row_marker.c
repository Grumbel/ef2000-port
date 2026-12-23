/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_U8(a)  (*(uint8_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define ROW_STRIDE   0x45
#define ROW_X        0x07   /* int32, 1/2048 map pixels */
#define ROW_Y        0x0f   /* int32, 1/2048 map pixels, north up */
#define ROW_HEADING  0x14   /* int16 */
#define ROW_COMMAND  0x1c   /* uint8 command code */
#define ROW_SIDE     0x1d   /* int16 */

#define MAP_SIZE     400

#define HEADING_SCALE EF_F64(0x0018448au)
#define HEADING_MUL_A EF_F64(0x00184492u)
#define HEADING_MUL_B EF_F64(0x0018449au)

enum {
	COLOR_IDLE = 4,
	COLOR_COMMAND = 5,
	COLOR_COMMAND_OTHER = 6,
	IDLE_FLAGS = 0x1fff
};

static int16_t clamp_map(int16_t value)
{
	if (value < 0)
		value = 0;
	if (value > MAP_SIZE - 1)
		value = MAP_SIZE - 1;
	return value;
}

/* Draw the campaign-map marker for network row ROW.  The marker colour shows
 * whether the row carries a group command; its symbol shows the side. */
void draw_map_row_41b98(int16_t row)
{
	ef_addr32 rec = g_ground_sites + (uint32_t)((int32_t)row * ROW_STRIDE);
	int16_t x = clamp_map((int16_t)(EF_S32(rec + ROW_X) >> 11));
	int16_t y = clamp_map((int16_t)(MAP_SIZE - (EF_S32(rec + ROW_Y) >> 11)));
	int16_t symbol;
	int32_t color;
	uint32_t flags;

	/* ORIGINAL: the heading is converted and then never used. */
	(void)truncate_9d72c(((double)EF_S16(rec + ROW_HEADING) * HEADING_SCALE + 1.0)
		* HEADING_MUL_A * HEADING_MUL_B);

	if (command_code_is_group_1b(EF_U8(rec + ROW_COMMAND)) != 0u) {
		color = code_is_26_or_27(EF_U8(rec + ROW_COMMAND)) == 0u
			? COLOR_COMMAND_OTHER : COLOR_COMMAND;
		flags = 0;
	} else {
		color = COLOR_IDLE;
		flags = IDLE_FLAGS;
	}

	switch (EF_S16(rec + ROW_SIDE)) {
	case 1:
		symbol = 3;
		break;
	case 2:
		symbol = 5;
		break;
	default:
		symbol = 1;
		break;
	}
	guest_fn_4110c(color, symbol, x, y, flags);
}

/* 0x41ec8, 54 bytes. Is the kind in 3..10? */
uint32_t is_kind_3_to_10_41ec8(uint32_t kind)
{
    kind &= 0xffu;
    return kind >= 3 && kind <= 10;
}

/* 0x41f24, 63 bytes. Clear the 20 seven-byte slots and rebuild the screen buffer. */
void clear_slots_41f24(void)
{
    int16_t i;

    for (i = 0; i < 0x14; i++) {
        uint32_t record = (uint32_t)i * 7u;

        EF_U8(0x001a4a0cu + record) = 0;
        EF_U16(0x001a4a0du + record) = 0;
        EF_U16(0x001a4a0fu + record) = 0;
        EF_U8(0x001a4a12u + record) = 0;
    }
    g_tactical_ring_cursor = 0;
    guest_fn_413b0();
}

/* 0x41df4, 24 bytes. AL is 0x0b or 0x0c. */
uint32_t code_is_0b_or_0c(uint8_t code)
{
    return code == 0x0b || code == 0x0c;
}

/* 0x41e0c, 24 bytes. AL is 0x26 or 0x27. */
uint32_t code_is_26_or_27(uint8_t code)
{
    return code == 0x26 || code == 0x27;
}

/* 0x41e84, 28 bytes. AL is 0, 0x16 or 2. */
uint32_t code_is_0_16_or_2(uint8_t code)
{
    return code == 0 || code == 0x16 || code == 2;
}

/* 0x41ea0, 38 bytes. AL is 0, 1, 5, 6 or 7. */
uint32_t code_is_0_1_5_6_7(uint8_t code)
{
    return code == 0 || code == 1 || code == 5 || code == 6 || code == 7;
}

/* 0x41f00, 34 bytes. AL is 2, 3, 0x18 or 0x19. */
uint32_t code_is_2_3_18_19(uint8_t code)
{
    return code == 3 || code == 0x18 || code == 2 || code == 0x19;
}

/* 0x41da4, 0x4f bytes. Thirteen consecutive command codes, full EAX result. */
uint32_t command_code_is_group_1b(uint8_t code)
{
    return code >= 0x1bu && code <= 0x27u ? 1u : 0u;
}

/* 0x41e24, 93 bytes. */
uint32_t code_in_set_41e24(uint32_t code)
{
    code &= 0xffu;
    if (code == 8 || code == 9 || code == 10 || code == 12 || code == 13 || code == 14 || code == 15)
        return 1;
    if (code >= 0x11 && code <= 0x17)
        return 1;
    return code == 0x1a;
}
