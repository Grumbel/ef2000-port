/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define CONTROLLED_SIDE      0x001f71ceu /* word compared with object +0x16 */
#define LINKED_SESSION       0x00127da8u /* byte */
#define WORLD_GRID_BASE      0x0019bb58u /* pointer to 0xca-byte records */
#define GRID_RECORD_SIZE     0xca

#define OBJ_X                0x00u /* 24.8 fixed point */
#define OBJ_Y                0x04u
#define OBJ_Z                0x08u
#define OBJ_SPEED            0x12u
#define OBJ_SIDE             0x16u /* word */
#define OBJ_TARGET           0x1cu
#define OBJ_PAGE             0x20u /* word */
#define OBJ_FLAGS24          0x24u
#define OBJ_FLAGS26          0x26u
#define OBJ_CELL             0x28u /* word, index into the world grid */
#define OBJ_SLOTS            0x18eu /* 12 bytes */

#define FLAG24_RESTART       0x10u
#define FLAG24_PENDING       0x04u

/* 0x8d11c, 531 bytes. Restart object index. An object of another side only gets its restart
 * flag; for the controlled side the view, pages and object state are reset, the scene is
 * re-entered with two 0xc events and the scene subject is placed at the object. */
void restart_object_8d11c(int16_t index)
{
    ef_addr32 obj = lookup_filtered_indexed_object(index);
    ef_addr32 cell;
    int16_t i;

    if (obj == 0)
        return;
    if (EF_U16(obj + OBJ_SIDE) != EF_U16(CONTROLLED_SIDE)) {
        EF_U8(obj + OBJ_FLAGS24) = (uint8_t)((EF_U8(obj + OBJ_FLAGS24) | FLAG24_RESTART) & ~FLAG24_PENDING);
        return;
    }

    EF_U8(0x001a363au) = 0;
    g_cockpit_update_view_target = 0;
    g_realism_option_3 = 0;
    set_runtime_phase_five();
    reset_working_state_e76c8();
    select_page_9e3f8((uint32_t)(int16_t)EF_U16(obj + OBJ_PAGE));
    run_page_text_9e508((int16_t)EF_U16(obj + OBJ_PAGE), 0);
    open_entry_cd150((int16_t)EF_U16(obj + OBJ_PAGE));
    script_store_step_cd20c(0);
    run_page_text_9e508((int16_t)EF_U16(obj + OBJ_PAGE), 3);
    clear_named_references_8ef38(obj);
    notify_record_action_8c988(obj);

    EF_U32(obj + OBJ_Y) = (uint32_t)-100;
    EF_U32(obj + OBJ_SPEED) = 0;
    for (i = 0; i < 12; i++)
        EF_U8(obj + OBJ_SLOTS + (uint32_t)i) = 0;
    EF_U8(obj + OBJ_FLAGS24) &= 0xe1u;
    EF_U8(obj + OBJ_FLAGS26) &= 0xbfu;

    if (EF_U8(LINKED_SESSION) != 0) {
        mark_ui_links_by_slot(index);
        EF_U16(0x001a823eu) = 0xffffu;
        EF_U16(0x001a8238u) = 0xffffu;
        EF_U32(obj + OBJ_TARGET) = 0;
        EF_U8(0x0012d7aau) = 0;
        reset_menu_7eec4();
        cell = EF_U32(WORLD_GRID_BASE) + (uint32_t)((int32_t)(int16_t)EF_U16(obj + OBJ_CELL) * GRID_RECORD_SIZE);
        place_unit_in_formation_7ee8(index, EF_U8(cell + 0x5fu));
        cell = EF_U32(WORLD_GRID_BASE) + (uint32_t)((int32_t)(int16_t)EF_U16(obj + OBJ_CELL) * GRID_RECORD_SIZE);
        /* The original compares the sign-extended side with the zero-extended owner word,
         * so a negative side never matches. Watcom folds the mixed-sign compare into a
         * 16-bit one, hence the explicit sign test. */
        if ((int16_t)EF_U16(obj + OBJ_SIDE) >= 0 && EF_U16(obj + OBJ_SIDE) == EF_U16(cell + 0x50u))
            EF_U8(cell + 0x8eu) = 0;
        reset_object_link_controls();
    }

    refresh_weapon_state_8cb60();
    reinit_screens_5fd8();
    EF_U8(0x001a8246u) = 0;
    refresh_for_mode_65a50();
    EF_U8(0x001a8246u) = 1;
    g_pending_view_entry_timer = 0x32;
    g_scene_transition_flags = 0;
    g_pending_view_entry_count = 0;
    record_scene_event(0xc);
    record_scene_event(0xc);
    EF_U16(0x00122c98u) = 0xc;
    guest_fn_913dc(0, 4);
    g_scene_query_pair[0] = (uint32_t)((int32_t)EF_U32(obj + OBJ_X) >> 8);
    g_scene_subject = obj;
    g_scene_gate_limit = (uint32_t)((int32_t)EF_U32(obj + OBJ_Y) >> 8);
    g_scene_query_pair[1] = (uint32_t)((int32_t)EF_U32(obj + OBJ_Z) >> 8);
    set_scene_input_triplet((int32_t)(EF_U32(obj + OBJ_X) << 8), (int32_t)(EF_U32(obj + OBJ_Y) << 8),
                            (int32_t)(EF_U32(obj + OBJ_Z) << 8));
}

#define PLAYER_SLOT          0x001f71c8u /* 16.16, index of the player object */
#define BANK_ANGLE           0x001a3088u /* double */
#define BANK_SCALE           0x0018a933u /* double 0.41010... */
#define BANK_UNITS           0x0018a93bu /* double 256.0 */

/* 0x8e494, 132 bytes. Rotate the scene matrix for page PAGE: when the
 * player object shows that page, its middle angle word is
 * trunc(-angle * scale * 256) from the double at 0x1a3088, otherwise zero.
 * The angles go through 0xc5c24, a zero rotation through 0xc5cd3, and the
 * id 0x1b is selected with 0xc5d8f. */
void tilt_page_matrix_8e494(int16_t page)
{
    uint16_t angles[3];
    uint16_t zero[3];
    ef_addr32 player = lookup_filtered_indexed_object(EF_S32(PLAYER_SLOT) >> 16);

    angles[0] = angles[1] = angles[2] = 0;
    zero[0] = zero[1] = zero[2] = 0;
    if (player != 0 && (int16_t)EF_U16(player + OBJ_PAGE) == page)
        angles[1] = (uint16_t)(int32_t)truncate_9d72c(-*(double *)ef_guest_memory_ptr(BANK_ANGLE) *
                                                      *(double *)ef_guest_memory_ptr(BANK_SCALE) *
                                                      *(double *)ef_guest_memory_ptr(BANK_UNITS));
    rotate_add_patch_c5c24(ef_guest_address(angles));
    rotate_matrix_c5cd3(ef_guest_address(zero));
    guest_fn_c5d8f(0x1b);
}

/* The handlers of opcode 0x86 (table at 0x158f4c, filled by 0x8f9e8)
 * draw one moving part of the player's aircraft: global shapes 0x15 to
 * 0x1d, turned by a flight-model angle when the player object shows the
 * page in EAX, else drawn at rest. Some parts slew toward their target
 * by a fixed step per simulation tick. */
#define F64(a)               (*(double *)ef_guest_memory_ptr(a))
#define SIM_TICK_STEP        0x00127d92u /* word */

static int player_shows_page(int16_t page)
{
    ef_addr32 player = lookup_filtered_indexed_object(EF_S32(PLAYER_SLOT) >> 16);

    return player != 0 && (int16_t)EF_U16(player + OBJ_PAGE) == page;
}

static int16_t angle_units(double value)
{
    return (int16_t)(int32_t)truncate_9d72c(value);
}

/* Move the word at STATE toward TARGET by RATE per tick and return it. */
static uint16_t slew_angle(ef_addr32 state, int16_t target, int16_t rate)
{
    int16_t step = (int16_t)(EF_S16(SIM_TICK_STEP) * rate);

    if (target > EF_S16(state))
        EF_U16(state) = (uint16_t)(EF_S16(state) + step);
    if (target < EF_S16(state))
        EF_U16(state) = (uint16_t)(EF_S16(state) - step);
    return EF_U16(state);
}

static void draw_turned_part(uint16_t angles[3], uint32_t shape)
{
    rotate_matrix_c5cd3(ef_guest_address(angles));
    guest_fn_c5d8f(shape);
}

static void draw_shifted_part(uint16_t offset[3], uint32_t shape)
{
    rotate_add_patch_c5c24(ef_guest_address(offset));
    guest_fn_c5d8f(shape);
}

/* 0x8e0f0, 188 bytes. */
void draw_part_8e0f0(int16_t page)
{
    uint16_t angles[3] = { 0, 0, 0 };

    if (player_shows_page(page))
        angles[0] = slew_angle(0x0012db62u, angle_units(F64(0x001a3050u) * F64(0x0018a903u) *
                                                        F64(0x0018a90bu)), 0xb6);
    draw_turned_part(angles, 0x15);
}

/* 0x8e1ac, 79 bytes. Shares the slewed angle of 0x8e0f0. */
void draw_part_8e1ac(int16_t page)
{
    uint16_t angles[3] = { 0, 0, 0 };

    if (player_shows_page(page))
        angles[0] = EF_U16(0x0012db62u);
    draw_turned_part(angles, 0x16);
}

/* 0x8e1fc, 188 bytes. */
void draw_part_8e1fc(int16_t page)
{
    uint16_t angles[3] = { 0, 0, 0 };

    if (player_shows_page(page))
        angles[0] = slew_angle(0x0012db64u, angle_units((F64(0x001a3038u) + F64(0x001a3000u)) *
                                                        F64(0x0018a913u)), 0x16c);
    draw_turned_part(angles, 0x17);
}

/* 0x8e2b8, 188 bytes. */
void draw_part_8e2b8(int16_t page)
{
    uint16_t angles[3] = { 0, 0, 0 };

    if (player_shows_page(page))
        angles[0] = slew_angle(0x0012db66u, angle_units((F64(0x001a3038u) - F64(0x001a3000u)) *
                                                        F64(0x0018a91bu)), 0x16c);
    draw_turned_part(angles, 0x18);
}

/* 0x8e374, 185 bytes. */
void draw_part_8e374(int16_t page)
{
    uint16_t angles[3] = { 0, 0, 0 };

    if (player_shows_page(page))
        angles[1] = slew_angle(0x0012db68u, angle_units(-F64(0x001a3060u) * F64(0x0018a923u)), 0x16c);
    draw_turned_part(angles, 0x19);
}

/* 0x8e430, 100 bytes. */
void draw_part_8e430(int16_t page)
{
    uint16_t angles[3] = { 0, 0, 0 };

    if (player_shows_page(page))
        angles[0] = (uint16_t)angle_units(-F64(0x001a2fc0u) * F64(0x0018a92bu));
    draw_turned_part(angles, 0x1a);
}

/* 0x8e518, 107 bytes. */
void draw_part_8e518(int16_t page)
{
    uint16_t offset[3] = { 0, 0, 0 };

    if (player_shows_page(page))
        offset[1] = (uint16_t)angle_units(-F64(0x001a3090u) * F64(0x0018a943u) * F64(0x0018a94bu));
    draw_shifted_part(offset, 0x1c);
}

/* 0x8e584, 107 bytes. */
void draw_part_8e584(int16_t page)
{
    uint16_t offset[3] = { 0, 0, 0 };

    if (player_shows_page(page))
        offset[1] = (uint16_t)angle_units(-F64(0x001a3098u) * F64(0x0018a953u) * F64(0x0018a95bu));
    draw_shifted_part(offset, 0x1d);
}
