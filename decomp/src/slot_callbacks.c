/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The callback slots of the cockpit windows. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static uint8_t read8(ef_addr32 address)
{
    return *(const uint8_t *)ef_guest_memory_ptr(address);
}

static uint16_t read16(ef_addr32 address)
{
    return (uint16_t)(read8(address) | (uint16_t)(read8(address + 1u) << 8));
}

static uint32_t read32(ef_addr32 address)
{
    return (uint32_t)read16(address) | ((uint32_t)read16(address + 2u) << 16);
}

static void write8(ef_addr32 address, uint8_t value)
{
    *(uint8_t *)ef_guest_memory_ptr(address) = value;
}

static void write16(ef_addr32 address, uint16_t value)
{
    write8(address, (uint8_t)value);
    write8(address + 1u, (uint8_t)(value >> 8));
}

/* 0x12160, 84 bytes. Visit all 54 callback records (stride 29) with the
 * refresh flag 0x122882 set: a record with a callback gets it called with
 * EAX = its byte offset and EDX = its index (also stored at 0x122880),
 * one without has its flag cleared; then the slot's button is redrawn
 * (0x11e7c). Preserves EBX and EDX only. */
void reinitialize_runtime_slots(void)
{
    write8(0x00122882, 1);
    write16(0x0012288a, 0);
    for (int16_t i = 0; i < 54; ++i) {
        ef_addr32 record = 0x00121fb4u + (uint32_t)i * 29u;
        ef_addr32 callback = read32(record + 25u);
        if (callback != 0) {
            write16(0x00122880, (uint16_t)i);
            guest_callptr_eaxedx_x(callback, (uint32_t)i * 29u, (uint32_t)i);
        } else {
            write8(record, 0);
        }
        draw_button_11e7c(i);
    }
    write8(0x00122882, 0);
}

/* 0x121cc, 33 bytes, verified: replays+diff. A signed AX subindex and the
 * signed high word of an overlapping dword at 0x121ec6 + 2*DX select a slot. */
uint8_t read_runtime_slot_flag(int16_t subindex, int16_t group)
{
#if defined(__WATCOMC__)
#pragma pack(push, 1)
    struct unaligned_u32 { uint32_t value; };
#pragma pack(pop)
    uint32_t packed = ((const struct unaligned_u32 *)(uintptr_t)
                       (0x00121ec6u + (uint32_t)(int32_t)group * 2u))->value;
    int32_t base = (int32_t)packed >> 16;
    int32_t index = base + subindex;
    return *(const volatile uint8_t *)(uintptr_t)
           (0x00121fb4u + (uint32_t)index * 29u);
#else
    uint32_t packed = read32(0x00121ec6u + (uint32_t)(int32_t)group * 2u);
    int32_t base = (int32_t)packed >> 16;
    int32_t index = base + subindex;
    return read8(0x00121fb4u + (uint32_t)index * 29u);
#endif
}

#if defined(__WATCOMC__)
static void encoder_timing_nop(void);
#pragma aux encoder_timing_nop = 0x90 __modify []
static void set_runtime_probe_latch(void);
#pragma aux set_runtime_probe_latch = \
    0x66 0xc7 0x05 0xd0 0x1e 0x12 0x00 0x96 0x00 __modify []
#endif

/* 0x121f0, 29 bytes, verified: exact-body+replay. The mouse helper writes
 * two scratch words; the original discards them and sets the global latch. */
void initialize_runtime_probe_latch(void)
{
#if defined(__WATCOMC__)
    uint16_t output_at_esp;
    uint16_t output_at_esp_plus_4;
    mouse_read_motion_ce02c(ef_guest_address(&output_at_esp_plus_4),
                            ef_guest_address(&output_at_esp));
    set_runtime_probe_latch();
#else
    uint32_t output_at_esp_plus_4;
    uint32_t output_at_esp;
    guest_query_runtime_pair(&output_at_esp_plus_4, &output_at_esp);
    write16(0x00121ed0, 0x96);
#endif
}

/* 0x12ec8, 80 bytes. Mirror byte 0x123790 with the flag at 0x121fb4 + 29*index. */
void sync_flag_12ec8(void)
{
#if defined(__WATCOMC__)
    int32_t index = *(volatile const int32_t *)(uintptr_t)0x0012287eu >> 16;
    volatile uint8_t *record = (volatile uint8_t *)(uintptr_t)
        (0x00121fb4u + (uint32_t)index * 29u);
    volatile uint8_t *mirror = (volatile uint8_t *)(uintptr_t)0x00123790u;
    if (*(volatile const uint8_t *)(uintptr_t)0x00122882u == 0) {
        *mirror = *record;
    } else {
        *mirror = 1;
        *record = 1;
    }
#else
    int32_t index = (int16_t)g_current_button;
    uint32_t address = 0x00121fb4u + (uint32_t)index * 29u;
    if (g_runtime_reinitializing_slots == 0) {
        g_left_display_enabled = EF_U8(address);
    } else {
        g_left_display_enabled = 1;
        EF_U8(address) = 1;
    }
#endif
}
