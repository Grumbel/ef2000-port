/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_structs/camera_chain.h"

/* 0x97b18, 71 bytes. Advance the chain clock by the step (single-precision
 * x87 add, step + clock, stored as float), then apply every camera record
 * from the chain head while its depth is at least 2. Both exits use the
 * POP EDX/POP EBX/RET at 0x97a8e. EAX keeps the last sign-extended index
 * (-1 or the stopping record). Sole caller 0x3dd30@0x3e141. */
int32_t advance_camera_chain_97b18(void)
{
    int16_t index;

    g_camera_chain_clock = g_camera_chain_step + g_camera_chain_clock;
    index = g_camera_chain_head;
    while (index != -1) {
        if (g_camera_chain_records[index].depth < 2)
            break;
        apply_camera_record_97a94(index);
        index = g_camera_chain_records[index].next;
    }
    return index;
}

/* 0x974b8, 121 bytes. Advance the chain clock; once it exceeds 1.0
 * (unordered also continues: FLD1/FCOMPS/SAHF/JAE), subtract one through
 * the double constant -1.0 at 0x18ac52 and step every record's animation
 * with 0x97860. A record whose step returns nonzero makes its successor
 * the new head; the walk always continues with the successor reloaded
 * after the call. Exits use POP EDX/POP EBX/RET at 0x94a70; EAX scratch.
 * Sole caller draw_chain_97464. */
void step_camera_chain_974b8(void)
{
    int16_t index;

    g_camera_chain_clock = g_camera_chain_step + g_camera_chain_clock;
    if (1.0f >= g_camera_chain_clock)
        return;
    g_camera_chain_clock = (float)(g_camera_chain_clock + g_camera_chain_wrap);
    index = g_camera_chain_head;
    while (index != -1) {
        if (step_animation_97860(ef_guest_address(&g_camera_chain_records[index])) != 0)
            g_camera_chain_head = g_camera_chain_records[index].next;
        index = g_camera_chain_records[index].next;
    }
}

/* 0x97464, 81 bytes. Walk the 0x4e-byte chain of records from 0x12dc74 and draw those of depth >= 2. */
void draw_chain_97464(void)
{
    EF_U32(0x00132b20u) = 0x3e000000u;
    if (g_animation_step_due != 0) {
        int32_t index = g_camera_chain_head;

        while (index != -1) {
            ef_addr32 record = 0x00212270u + (uint32_t)(index * 0x4e);

            if ((int16_t)EF_U16(record + 8u) < 2)
                break;
            update_record_978e8(record);
            index = (int16_t)EF_U16(record + 4u);
        }
        step_camera_chain_974b8();
    }
}

/* 0x97a4c, 69 bytes. Load the pages "man" and "ejected" and empty the camera
 * chain. */
void init_ejection_chain(void)
{
    g_view_data_page = (uint16_t)load_page(0x0018ac78u);
    EF_U16(0x0021448eu) = (uint16_t)load_page(0x0018ac7cu);
    g_view_scene_camera = 1; /* DX is preserved across the calls and still holds the 1 loaded before the first. */
    g_camera_chain_head = 0xffffu;
    g_eject_key_presses = 0;
}

/* 0x97a94, 131 bytes. Apply a 78-byte camera record through 0xa0ea8 and 0x9e0c4. */
void apply_camera_record_97a94(int16_t index)
{
    int16_t view = (int16_t)((uint16_t)g_view_scene_camera == 0 ? EF_U16(0x0021448eu) : (uint16_t)g_view_data_page);
    ef_addr32 record = (ef_addr32)((int32_t)index * 78);

    set_record_words((int32_t)view,
                   (int32_t)(int16_t)EF_U16(record + 0x00212294u),
                   (int32_t)(int16_t)EF_U16(record + 0x00212298u),
                   (int32_t)(int16_t)EF_U16(record + 0x0021229cu));
    guest_fn_9e0c4((int32_t)view,
                   EF_U32(record + 0x0021227cu) << 8,
                   EF_U32(record + 0x00212280u) << 8,
                   EF_U32(record + 0x00212284u) << 8);
}

/* 0x97ca8, 102 bytes. Copy the current 78-byte camera record to six output pointers. */
void read_camera_record_97ca8(ef_addr32 out_x, ef_addr32 out_y, ef_addr32 out_z, ef_addr32 out_a,
                              ef_addr32 stack_b, ef_addr32 stack_c)
{
    ef_addr32 record = (ef_addr32)(g_camera_chain_head * 78);

    EF_U16(out_a) = EF_U16(record + 0x00212294u);
    EF_U16(stack_b) = EF_U16(record + 0x00212298u);
    EF_U16(stack_c) = EF_U16(record + 0x0021229cu);
    EF_U32(out_x) = EF_U32(record + 0x0021227cu);
    EF_U32(out_y) = EF_U32(record + 0x00212280u);
    EF_U32(out_z) = EF_U32(record + 0x00212284u);
}

/* 0x97d10, 125 bytes. Set the view origin to the centre of the box (x1, x2, y1, y2), latch its corners and run the 0xdc71b / 0xcdf48 box updates. */
void update_box_view_97d10(int16_t x1, int16_t x2, int16_t y1, int16_t y2)
{
    int32_t a = x1;
    int32_t b = x2;
    int32_t c = y1;
    int32_t d = y2;
    int32_t mid_x = (a + b) / 2;
    int32_t mid_y = (c + d) / 2;

    set_view_origin_dc21c((uint32_t)d, (uint32_t)b, (uint32_t)(int32_t)(int16_t)mid_y, (uint32_t)(int32_t)(int16_t)mid_x);
    guest_fn_ce328_w(a, b, c, d);
    guest_fn_dc71b_x((uint32_t)(int32_t)(int16_t)mid_y, (uint32_t)d, (uint32_t)c, (uint32_t)b, (uint32_t)a);
    store_four_dwords_17cf9c((uint32_t)a, (uint32_t)b, (uint32_t)c, (uint32_t)d);
}
