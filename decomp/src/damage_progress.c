/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Per-frame damage progression of an aircraft. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FRAME_DAMAGE_SCALE 0x00186beeu

#define OBJ_X 0x00u
#define OBJ_Z 0x08u
#define OBJ_PAGE 0x20u
#define OBJ_POSITION 0x49u
#define OBJ_FUEL 0x177u
#define OBJ_DAMAGE 0x18eu           /* 12 damage percentages */
#define OBJ_LEFT_ENGINE 0x190u
#define OBJ_RIGHT_ENGINE 0x191u
#define OBJ_LEFT_INTAKE 0x192u
#define OBJ_RIGHT_INTAKE 0x193u
#define OBJ_FIRE_A 0x194u
#define OBJ_FIRE 0x195u
#define OBJ_FUEL_LEAK 0x196u
#define OBJ_FIRE_B 0x199u

#define DAMAGE_COUNT 12u
#define DESTROYED 100u
#define WORSENING 30u
#define DESTROYED_PROGRESS 100u

static int is_nonzero_double(ef_addr32 address)
{
    return (EF_U32(address + 4u) & 0x7fffffffu) != 0u || EF_U32(address) != 0u;
}

static int32_t random_below(int32_t limit)
{
    return (int32_t)(uint16_t)guest_random_word() % limit;
}

/* A damaged part above WORSENING gets worse at random while ENABLED. */
static void worsen(ef_addr32 part, uint8_t enabled, int32_t step, int need_afterburner)
{
    if (EF_U8(part) <= WORSENING || enabled == 0u)
        return;
    if (need_afterburner && g_player_afterburner == 0.0)
        return;
    EF_U8(part) = (uint8_t)(EF_U8(part) + random_below(step));
}

/* 0x00074fb4, 794 bytes. Advance the damage of object SLOT for one
 * frame. For the player aircraft, about once per second engines and
 * intakes that are more than 30% damaged and still running get worse,
 * fires grow and a fuel leak drains fuel faster. When an engine or
 * intake is destroyed, the aircraft is lost (unless the mission is
 * already over). All damage percentages are then clamped to 100. */
void progress_damage_74fb4(int16_t slot)
{
    ef_addr32 aircraft;
    uint32_t i;
    uint8_t leak;

    aircraft = lookup_filtered_indexed_object(slot);
    if (aircraft == 0u)
        return;
    g_ai_frame_seconds = (double)(int32_t)g_simulation_tick_step * EF_F64(FRAME_DAMAGE_SCALE);
    if (slot == g_watched_unit &&
        random_below(200 / (int32_t)g_simulation_tick_step) == 1) {
        worsen(aircraft + OBJ_LEFT_ENGINE, g_left_engine_running, 2, 0);
        worsen(aircraft + OBJ_RIGHT_ENGINE, g_right_engine_running, 2, 0);
        worsen(aircraft + OBJ_RIGHT_INTAKE, g_right_engine_running, 10, 1);
        worsen(aircraft + OBJ_LEFT_INTAKE, g_left_engine_running, 10, 1);
        if (EF_U8(aircraft + OBJ_FIRE_A) != 0u && aircraft + OBJ_POSITION < 0xfffff63cu)
            EF_U8(aircraft + OBJ_FIRE_A) = (uint8_t)(EF_U8(aircraft + OBJ_FIRE_A) + 1u);
        if (EF_U8(aircraft + OBJ_FIRE_B) != 0u && aircraft + OBJ_POSITION < 0xfffff448u)
            EF_U8(aircraft + OBJ_FIRE_B) = (uint8_t)(EF_U8(aircraft + OBJ_FIRE_B) + 1u);
        if (EF_U8(aircraft + OBJ_FIRE) != 0u)
            EF_U8(aircraft + OBJ_FIRE) = (uint8_t)(EF_U8(aircraft + OBJ_FIRE) + random_below(2));
        if (EF_U8(aircraft + OBJ_FUEL_LEAK) != 0u && is_nonzero_double(aircraft + OBJ_FUEL)) {
            leak = (uint8_t)(EF_U8(aircraft + OBJ_FUEL_LEAK) + 2u);
            EF_F64(aircraft + OBJ_FUEL) =
                EF_F64(aircraft + OBJ_FUEL) - (double)(int16_t)leak * g_ai_frame_seconds;
            EF_U8(aircraft + OBJ_FUEL_LEAK) = leak;
        }
        if ((EF_U8(aircraft + OBJ_LEFT_ENGINE) >= DESTROYED ||
             EF_U8(aircraft + OBJ_RIGHT_ENGINE) >= DESTROYED ||
             EF_U8(aircraft + OBJ_LEFT_INTAKE) >= DESTROYED ||
             EF_U8(aircraft + OBJ_RIGHT_INTAKE) >= DESTROYED) &&
            g_linked_session == 0u) {
            open_entry_cd150(EF_S16(aircraft + OBJ_PAGE));
            if (add_progress_cd2e8(DESTROYED_PROGRESS) != 0u) {
                pack_runtime_position(-1, EF_S32(aircraft + OBJ_X) >> 8,
                                      EF_S32(aircraft + OBJ_Z) >> 8, 0u);
                release_object_74584(slot);
                if (g_network_game != 0u)
                    send_unit_options_56444(slot, DESTROYED, 0xffffu);
            }
        }
    }
    for (i = 0u; i < DAMAGE_COUNT; ++i) {
        if (EF_U8(aircraft + OBJ_DAMAGE + i) > DESTROYED)
            EF_U8(aircraft + OBJ_DAMAGE + i) = DESTROYED;
    }
}

/* 0x6322c, 206 bytes. Step the damage level down when the weakest live part dropped far enough. */
void step_damage_level_6322c(void)
{
    uint16_t count = g_active_unit_record_count;

    if (g_cockpit_range_toggle_enabled != 0) {
        if (g_hostile_contact_count == 0) {
            if (g_cockpit_range_index != 4)
                g_cockpit_range_index = (uint8_t)((uint8_t)g_cockpit_range_index + 1u);
        } else {
            int32_t lowest = (int32_t)g_cockpit_range_squared;
            int16_t i;

            for (i = 0; i < (int16_t)count; i++) {
                uint32_t offset = (uint32_t)((int32_t)i * 0x17);
                uint8_t kind = EF_U8(offset + 0x001a7d33u);

                if (kind != 3 && kind != 4 && EF_U8(offset + 0x001a7d31u) == 0) {
                    int32_t value = EF_S32(offset + 0x001a7d36u);

                    if (lowest > value)
                        lowest = value;
                }
            }
            if (lowest < (int32_t)g_cockpit_range_squared && (uint8_t)g_cockpit_range_index != 0) {
                int32_t level = g_cockpit_range_index;
                int32_t base = EF_S32(0x0012823cu + (uint32_t)(level * 4));

                base = (int32_t)((uint32_t)base * (uint32_t)base);
                if (lowest < (int32_t)((uint32_t)base * 9u) / 10)
                    g_cockpit_range_index = (uint8_t)((uint8_t)g_cockpit_range_index - 1u);
            }
        }
    }
    g_active_unit_record_count = count;
}
