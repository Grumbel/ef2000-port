/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "ef_abi.h"
#include "ef_mem.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static uint8_t ram[0x500000];
struct Call { uint32_t address, eax, edx; };
static struct Call events[64];
static unsigned event_count;
static uint32_t availability;

void *ef_guest_memory_ptr(ef_addr32 addr)
{
    assert(addr < sizeof(ram));
    return &ram[addr];
}

static void record(uint32_t address, uint32_t eax, uint32_t edx)
{
    assert(event_count < sizeof(events) / sizeof(events[0]));
    events[event_count].address = address;
    events[event_count].eax = eax;
    events[event_count++].edx = edx;
}

uint32_t gpw_ui_guest_call_085(uint32_t entry, uint32_t eax, uint32_t edx)
{
    record(entry, eax, edx);
    if (entry == 0xa78bcu)
        return 0x1000u;
    return eax;
}

int32_t parse_int(ef_addr32 text)
{
    record(0x9d4cdu, text, 0);
    return 0x42;
}

uint32_t guest_callptr_eax_ret_x(ef_addr32 callback, uint32_t argument)
{
    record(callback, argument, 0);
    return availability;
}

ef_addr32 find_gui_window(ef_addr32 name)
{
    record(0xa46ccu, name, 0);
    return 0x1000u;
}

ef_addr32 find_gui_icon(ef_addr32 root, ef_addr32 name)
{
    record(0xa78bcu, root, name);
    if (name == 0x184388u)
        return 0x2030u;
    return name == 0x184384u ? 0x2010u : 0x1000u;
}

void clear_paired_object_marks(int16_t index)
{
    record(0x68c18u, (uint16_t)index, 0);
}

void close_all_gui_windows(void)
{
    record(0xa4c84u, 0, 0);
}

void refresh_campaign_view_c9fc4(void)
{
    record(0xc9fc4u, 0, 0);
}

void clear_word_41eeda(void)
{
    record(0xaca88u, 0, 0);
}

void select_gui_icon(ef_addr32 argument)
{
    record(0xa72d8u, argument, 0);
}

void unselect_gui_icon(ef_addr32 argument)
{
    record(0xa7380u, argument, 0);
}

void set_pending_name_ac7a8(ef_addr32 argument)
{
    record(0xac7a8u, argument, 0);
}

ef_addr32 open_named_gui_window(ef_addr32 argument)
{
    record(0xa4d90u, argument, 0);
    return argument;
}

ef_addr32 close_named_gui_window(ef_addr32 argument)
{
    record(0xa4db0u, argument, 0);
    return argument;
}

static void reset(void)
{
    memset(ram, 0, sizeof(ram));
    memset(events, 0, sizeof(events));
    event_count = 0;
    availability = 0;
}

static void clear_calls(void)
{
    event_count = 0;
    memset(events, 0, sizeof(events));
}

static void expect(unsigned i, uint32_t addr, uint32_t eax, uint32_t edx)
{
    assert(i < event_count);
    assert(events[i].address == addr);
    assert(events[i].eax == eax);
    assert(events[i].edx == edx);
}

static void test_campaign_mode(void)
{
    unsigned i;
    reset();
    gcPerformanceYes();
    assert(EF_U8(0x1a364cu) == 1u);
    assert(gcPerformanceNo(0x12345678u) == 0x12340078u);
    assert(EF_U8(0x1a364cu) == 0u);
    assert(gcSetDifficulty(0x300u) == 0x42);
    expect(0, 0x9d4cdu, 0x33fu, 0u);
    assert(EF_U8(0x1264e2u) == 0x42u);
    assert(EF_U8(0x12584au) == 0x42u);
    clear_calls();

    gcSetCampaignDifficulty();
    assert(EF_U8(0x1a364bu) == 0x32u);
    assert(EF_U8(0x1a364cu) == 1u);
    assert(EF_U8(0x12584au) == 6u);
    assert(event_count == 9);
    expect(0, 0xa4c84u, 0, 0);
    expect(1, 0xa4d90u, 0x18436cu, 0);
    expect(2, 0xa4d90u, 0x184374u, 0);
    expect(3, 0xa46ccu, 0x184374u, 0);
    expect(4, 0xa78bcu, 0x1000u, 0x184384u);
    expect(5, 0xa72d8u, 0x2010u, 0);
    expect(6, 0xa78bcu, 0x1000u, 0x184388u);
    expect(7, 0xa7380u, 0x2030u, 0);
    expect(8, 0xa72d8u, 0x2030u, 0);

    clear_calls();
    EF_U32(0x132ab4u) = 0xabcdfu;
    availability = 1;
    gpwClickCampaign();
    assert(event_count == 4);
    expect(0, 0xa4c84u, 0, 0);
    expect(1, 0xabcdfu, 0x18439cu, 0);
    expect(2, 0xa4d90u, 0x18436cu, 0);
    expect(3, 0xa4d90u, 0x1843a8u, 0);
    EF_U8(0x12584au) = 3;
    clear_calls();
    availability = 0;
    gpwClickCampaign();
    assert(event_count == 10);
    expect(2, 0xa4d90u, 0x184374u, 0);
    expect(9, 0xc9fc4u, 0, 0);
    assert(EF_U8(0x12584au) == 6u);

    reset();
    for (i = 0; i < 12; ++i) {
        EF_U8(0x184358u + i) = (uint8_t)(i + 0xa0u);
        EF_U8(0x18439cu + i) = (uint8_t)(i + 0x50u);
    }
    gcStartNewCampaign();
    assert(event_count == 3);
    expect(0, 0xa4c84u, 0, 0);
    expect(1, 0xa4d90u, 0x18438cu, 0);
    expect(2, 0xc9fc4u, 0, 0);
    assert(EF_U16(0x137992u) == 1u);
    assert(memcmp(&ram[0x41f30c], &ram[0x184358], 12) == 0);
    clear_calls();
    gcLoadfileAccepted();
    assert(event_count == 1);
    expect(0, 0xac7a8u, 0x184364u, 0);
    assert(EF_U16(0x137992u) == 0u);
    assert(EF_U16(0x137994u) == 1u);
    assert(memcmp(&ram[0x41f30c], &ram[0x18439c], 12) == 0);
    clear_calls();
    gcLoadOldCampaign();
    assert(event_count == 4);
    expect(0, 0xa4db0u, 0x18436cu, 0);
    expect(1, 0xac7a8u, 0x184364u, 0);
    expect(2, 0xaca88u, 0, 0);
    expect(3, 0xc9fc4u, 0, 0);
    assert(EF_U16(0x137992u) == 0u && EF_U16(0x137994u) == 1u);
    assert(memcmp(&ram[0x41f30c], &ram[0x18439c], 12) == 0);
}

static void test_view_presets(void)
{
    reset();
    gpwPlaneFrontOn();
    assert(EF_U16(0x1f6f48u) == 0x730u);
    assert(EF_U16(0x1f6f3cu) == 0x810u);
    assert(EF_U16(0x1f6f3eu) == 0x8001u);
    gpwPlaneSideOn();
    assert(EF_U16(0x1f6f48u) == 0xbe0u);
    assert(EF_U16(0x1f6f3cu) == 0x820u);
    assert(EF_U16(0x1f6f3eu) == 0x4000u);
    gpwPlaneUnderneath();
    assert(EF_U16(0x1f6f48u) == 0xe38u);
    assert(EF_U16(0x1f6f3cu) == 0x4000u);
    gpwShowCurrent();
    assert(EF_U16(0x1f6f48u) == 0xe38u);
    assert(EF_U16(0x1f6f3eu) == 0x4000u);
    gpwPlaneAngled();
    assert(EF_U16(0x1f6f48u) == 0xaf0u);
    assert(EF_U16(0x1f6f3cu) == 0x1920u);
    assert(EF_U16(0x1f6f3eu) == 0x66e0u);

    gpwPlaceMissile();
    assert(EF_U16(0x1282d8u) == 1u && EF_U16(0x1282dau) == 0u);
    gpwSetClearMissile();
    assert(EF_U16(0x1282d8u) == 0u && EF_U16(0x1282dau) == 1u);
    gpwCheckHitPylon();
    assert(EF_U16(0x12830eu) == 1u);
}

static void test_view_rotation_and_weapon(void)
{
    unsigned i;
    reset();
    assert(gpwSetClearAllMissiles() == 13u);
    assert(event_count == 13);
    for (i = 0; i < event_count; ++i)
        expect(i, 0x68c18u, i, 0);
    clear_calls();

    EF_U16(0x200u + 0xcu) = 0x1010u;
    EF_U16(0x1f6f3cu) = 0x1920u;
    gpwTurnXPlane(0x200u);
    assert(EF_U16(0x1f6f3cu) == 0x1920u); /* +0x600 then -0x600 */
    EF_U16(0x200u + 0xcu) = 0x0400u;
    gpwTurnXPlane(0x200u);
    assert(EF_U16(0x1f6f3cu) == 0x1f20u);
    EF_U16(0x200u + 0xcu) = 0x4000u;
    gpwTurnXPlane(0x200u);
    assert(EF_U16(0x1f6f3cu) == 0x1920u);
    EF_U16(0x200u + 0xcu) = 0;
    gpwTurnXPlane(0x200u);
    assert(EF_U16(0x1f6f3cu) == 0x1920u);

    EF_U16(0x1f6f3eu) = 0x0100u;
    EF_U16(0x200u + 0xcu) = 0x0400u;
    gpwTurnYPlane(0x200u);
    assert(EF_U16(0x1f6f3eu) == 0x0700u);
    EF_U16(0x200u + 0xcu) = 0x4000u;
    gpwTurnYPlane(0x200u);
    assert(EF_U16(0x1f6f3eu) == 0x0100u);

    EF_U32(0x1000u + 0x27u) = 0x2100u;
    EF_U8(0x2100u) = 0x7fu;
    EF_U16(0x1f6f4au) = 0x5555u;
    onopenCurrentWeapon(0x300u);
    assert(event_count == 1);
    expect(0, 0xa78bcu, 0x300u, 0x18630cu);
    assert(EF_U8(0x2100u) == 0u && EF_U16(0x1f6f4au) == 0u);
}

int main(void)
{
    test_campaign_mode();
    test_view_presets();
    test_view_rotation_and_weapon();
    return 0;
}
