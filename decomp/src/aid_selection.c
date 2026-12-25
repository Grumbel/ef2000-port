/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The group and message the in-flight aid talks about. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x1ad8, 150 bytes. Reset the selection state block at 0x196fe8. */
void reset_selection_state_1ad8(void)
{
    g_aid_active = 0;
    g_aid_filter = 5;
    g_aid_group_timer_hold = 0;
    EF_U8(0x00196ff2u) = 0;
    g_aid_object = 0;
    g_aid_subject_kind = 0;
    g_aid_object_kind = 0;
    g_aid_player = 0;
    g_aid_weapon = 0;
    g_aid_target = 0;
    g_aid_group_companion = 0;
    g_aid_selector_ticks = 0;
    g_aid_situation = 0xff;
    g_aid_selector_interval = 0;
    g_aid_subject = 0;
    g_aid_priority_target = 0;
    g_aid_threat = 0;
    g_aid_priority = 0;
}

/* 0x1f64, 331 bytes. Select the active entry: a direct code match first, else the best flagged candidate. */
void select_active_entry_1f64(void)
{
    uint8_t code = g_aid_situation;
    static const uint32_t flags[7] = {
        0x00197061u, 0x00197065u, 0x00197069u, 0x0019706du, 0x00197079u, 0x00197071u, 0x00197075u
    };
    int16_t i;
    int16_t level;
    uint32_t found = 0;

    for (i = 0; i < 2; i++) {
        ef_addr32 rec = 0x00196190u + (uint32_t)i * 0x34u;

        if (EF_U8(rec) == code) {
            g_aid_rule_row = (uint8_t)guest_fn_f60_x(EF_U8(rec + 1u));
            g_aid_alternative_set = (uint8_t)i;
            g_aid_rule_set = 0xff;
            return;
        }
    }
    for (level = 10; level >= 0; level--) {
        uint32_t k;

        for (k = 0; k < 7; k++) {
            if (EF_U8(0x00196391u + k) == (uint16_t)level && EF_U32(flags[k]) != 0)
                found = k + 1;
        }
        if ((uint16_t)found != 0)
            break;
    }
    g_aid_rule_set = (uint8_t)found;
    g_aid_alternative_set = 0xff;
    g_aid_rule_row = (uint8_t)guest_fn_f60_x(EF_U8((uint32_t)(int32_t)(int16_t)found * 0x33u + 0x001961f8u));
}

/* 0x2d78, 117 bytes. True when both owner bytes of the 62-byte record match and the time is in range. */
uint8_t schedule_allows_2d78(uint8_t owner, uint8_t other, int16_t index, uint32_t time)
{
    ef_addr32 record = 0x001963cau + (uint32_t)((int32_t)index * 62);
    uint8_t first = EF_U8(record);
    uint8_t second = EF_U8(record + 1u);
    uint32_t end;

    if (first != owner && first != other && first != 0)
        return 0;
    if (second != owner && second != other && second != 0)
        return 0;
    if (time <= EF_U32(record + 4u))
        return 0;
    end = EF_U32(record + 8u);
    if (time < end || end == 0)
        return 1;
    return 0;
}

/* 0x3d74, 131 bytes. Refresh the selected state byte from the owner and report a change. */
uint8_t refresh_selection_3d74(void)
{
    uint8_t changed = 0; /* ORIGINAL BUG: the unchanged path returns an uninitialised DL. */
    uint32_t owner = (uint32_t)g_aid_group_index;
    ef_flight_group *record = EF_FLIGHT_GROUP(owner);
    uint8_t state = (uint8_t)map_code_3aa8(record->mode);

    record = EF_FLIGHT_GROUP(g_aid_group_index);
    if (record->mode == EF_MODE_DOGFIGHT)
        state = (uint8_t)map_code_3b1c(EF_UNIT(g_aid_player)->dogfight_mode);
    if (state != g_aid_situation) {
        g_aid_priority = EF_U8(0x00196fcau + state);
        g_aid_situation = state;
        changed = 1;
    }
    return changed;
}

/* 0x3df8, 91 bytes. Forget the tracked target (*current = 0) when the new position is missing or farther than limit * 32 from it. */
void drop_target_if_far_3df8(ef_addr32 position, ef_addr32 current, uint32_t limit)
{
    if (position == 0) {
        EF_U32(current) = 0;
        return;
    }
    if (EF_U32(current) != 0) {
        ef_addr32 other = EF_U32(current);
        uint32_t dz = abs_a28f2((int32_t)(EF_U32(position + 8u) - EF_U32(other + 8u)));
        uint32_t dy = abs_a28f2((int32_t)(EF_U32(position + 4u) - EF_U32(other + 4u)));
        uint32_t dx = abs_a28f2((int32_t)(EF_U32(position) - EF_U32(other)));

        if ((uint32_t)vector_length_3c74((int32_t)dx, (int32_t)dy, (int32_t)dz) > (limit << 5))
            EF_U32(current) = 0;
    }
}

/* 0x1ef8, 108 bytes. Every second call pick a byte from tables 0x1961f8 (stride 51) or 0x196191 (stride 52)
 * and store 0xf60 of it in byte 0x197086. */
void tick_selector_1ef8(void)
{
    uint32_t index;
    uint32_t value;
    g_aid_tick_divider = (uint8_t)(g_aid_tick_divider + 1u);
    if (g_aid_tick_divider < 2u)
        return;
    index = g_aid_rule_set;
    g_aid_tick_divider = 0;
    if (index != 0xffu) {
        value = EF_U8(0x001961f8u + index * 51u);
    } else {
        value = EF_U8(0x00196191u + (uint32_t)g_aid_alternative_set * 52u);
    }
    g_aid_rule_row = (uint8_t)random_modulo(value & 0xffu);
}

/* 0x3cf0, 129 bytes. Reset the selection state from the record at dword 0x197061. */
void reset_selection_3cf0(void)
{
    ef_addr32 record;
    g_aid_selector_ticks = 0;
    g_aid_subject_kind = 1;
    g_aid_reset_pending = 0;
    record = g_aid_player;
    g_aid_subject = record;
    copy_string_9d749(0x00196ffbu, EF_U32(0x00132d34u + (uint32_t)EF_UNIT(record)->aircraft * 4u));
    g_aid_selector_interval = 0x12c;
    g_aid_object_kind = 0;
    g_aid_object = 0;
    g_aid_rule = 0xffu;
    EF_U8(0x0019702du) = EF_U8(0x0017f5f8u);
    set_general_view_2fbc4(0x0017f630u);
}
