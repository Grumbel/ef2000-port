/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static uint8_t ram[0x500000];
static uint32_t check_addr, flushed, scene_calls, scene_error, scene_zero;
static uint32_t draw_addr, draw_extra, draw_pitch, draw_source, draw_dest;
uint8_t g_comms_initialized;
uint32_t g_serial_io_base;
const char g_modem_escape_command[4] = "+++";
char g_modem_number[12];

static uint32_t modem_ports[4], modem_write_ports[2];
static uint8_t modem_written[2];
static uint32_t modem_read_calls, modem_writes, modem_waited, modem_opened, modem_devices;

void *ef_guest_memory_ptr(ef_addr32 address)
{
    assert(address < sizeof(ram));
    return &ram[address];
}

void guest_callptr1_x(ef_addr32 target, uint32_t message)
{
    assert(target == EF_U32(0x00132a74u));
    scene_error = message;
}
void load_named_resource_e3cac(ef_addr32 location) { scene_zero = location; }
void guest_callptr_esi_frame_x(ef_addr32 target, ef_addr32 record, ef_addr32 scene)
{
    assert(target == 0xc4e3bu && scene == 0x200u);
    assert(record == 0x202u || record == 0x204u);
    ++scene_calls;
}

uint8_t guest_callptr_esi_carry_x(ef_addr32 target, uint32_t rectangle)
{
    assert(target == 0xfd518u);
    check_addr = rectangle;
    return (uint8_t)(rectangle != 0x4208e6u);
}
void forward_record_cf78c(void) { flushed = 1; }
void guest_callptr_esi_x(ef_addr32 target, uint32_t rectangle)
{
    assert(target == 0x10d188u && rectangle == 0x15908cu);
    ++flushed;
}

uint32_t guest_inp_x(uint32_t port)
{
    assert(port == 0x334u || port == 0x336u);
    return (uint8_t)modem_ports[modem_read_calls++];
}
void guest_outp_x(uint32_t port, uint32_t value)
{
    assert(modem_writes < 2u);
    modem_write_ports[modem_writes] = port;
    modem_written[modem_writes++] = value;
}
void wait_ticks_e1110(uint32_t ticks)
{
    assert(ticks == 0x46u);
    ++modem_waited;
}
void send_serial_text_e10a0(ef_addr32 name) { modem_opened = name; }
uint32_t open_device_e0b88(ef_addr32 name) { modem_devices = name; return 1u; }

void dig_output_converter_host(ef_addr32 target, uint32_t ebx,
                                    uint32_t ecx, uint32_t esi, uint32_t edi)
{
    draw_addr = target;
    draw_extra = ebx;
    draw_pitch = ecx;
    draw_source = esi;
    draw_dest = edi;
}

static void reset(void)
{
    memset(ram, 0, sizeof(ram));
    memset(modem_ports, 0, sizeof(modem_ports));
    check_addr = flushed = scene_calls = scene_error = scene_zero = 0;
    draw_addr = draw_extra = draw_pitch = draw_source = draw_dest = 0;
    modem_read_calls = modem_writes = modem_waited = modem_opened = modem_devices = 0;
}

static void test_scene_header(void)
{
    reset();
    EF_U16(0x220u) = 0x0400u;
    EF_U16(0x210u) = 0x1234u;
    EF_U16(0x200u) = 0x1122u;
    EF_U16(0x202u) = 0x3400u;
    EF_U16(0x204u) = 0xff7fu;
    renderer_normalize_scene_c4db4(0x200u);
    assert(scene_calls == 2u && scene_zero == 0x230u);
    assert(EF_U16(0x220u) == 4u);
    assert(EF_U32(0x15af8cu) == 0xc53b4u);
    assert(EF_U16(0x210u) == 0x3412u);
    assert(EF_U16(0x200u) == 0x2211u);
    assert(EF_U16(0x202u) == 0x0034u && EF_U16(0x204u) == 0x7fffu);
    reset();
    EF_U16(0x220u) = 0x0300u;
    renderer_normalize_scene_c4db4(0x200u);
    assert(scene_error == 0x158e92u && !scene_calls);
}

static void test_viewports(void)
{
    reset();
    renderer_viewport_five_c8ccc(1, 2, 3, 4, 5);
    assert(check_addr == 0x4208e6u && flushed == 1u);
    assert(EF_U16(0x4208e4u) == 5u && EF_U16(0x4208e6u) == 4u);
    assert(EF_U16(0x4208e8u) == 3u && EF_U16(0x4208eau) == 2u);
    assert(EF_U16(0x4208ecu) == 1u);
    reset();
    renderer_viewport_six_e7a34(1, 2, 3, 4, 5, 6);
    assert(check_addr == 0x15908cu && flushed == 0u);
    assert(EF_U16(0x159088u) == 5u && EF_U16(0x15908au) == 6u);
    assert(EF_U16(0x15908cu) == 4u && EF_U16(0x15908eu) == 3u);
    assert(EF_U16(0x159090u) == 2u && EF_U16(0x159092u) == 1u);
}

static void test_modem_restart(void)
{
    reset();
    g_serial_io_base = 0x330u;
    modem_ports[0] = 0x80u;
    g_comms_initialized = 0u;
    restart_modem_if_carrier_e0bcc();
    assert(!modem_read_calls);
    g_comms_initialized = 1u;
    modem_ports[1] = 0xabu;
    modem_ports[2] = 0x20u;
    modem_ports[3] = 0x80u;
    restart_modem_if_carrier_e0bcc();
    assert(modem_read_calls == 4u && modem_writes == 2u);
    assert(modem_write_ports[0] == 0x334u && modem_written[0] == 0xaau);
    assert(modem_write_ports[1] == 0x334u && modem_written[1] == 0x21u);
    assert(modem_waited == 2u);
    assert(modem_opened == (ef_addr32)(uintptr_t)g_modem_escape_command
           && modem_devices == (ef_addr32)(uintptr_t)g_modem_number);
}

static void test_dig_output_dispatch(void)
{
    reset();
    EF_U32(0x200u + 0x1cu) = 0x28u;
    EF_U32(0x200u + 0x18u) = 3u;
    EF_U32(0x200u + 0x64u) = 2u;
    EF_U32(0x200u + 0x10u) = 24u;
    EF_U32(0x200u + 0x2cu) = 0x800u;
    EF_U32(0x200u + 0x48u) = 120u;
    EF_U32(0x200u + 0x50u) = 0x900u;
    EF_U32(0x1159c8u + 0x78u * 4u) = 0xabcdefu;
    convert_dig_output_buffer_117a0f(0x200u, 3u);
    assert(EF_U32(0x17e270u) == 0x78u);
    assert(draw_addr == 0xabcdefu && draw_extra == 0x83cu);
    assert(draw_dest == 0x824u && draw_pitch == 120u && draw_source == 0x900u);
    /* Separate row-pointer mode: no +0x20 layout bit, indexed pointers. */
    EF_U32(0x200u + 0x1cu) = 0;
    EF_U32(0x200u + 0x18u) = 0;
    EF_U32(0x200u + 0x64u) = 0;
    EF_U32(0x200u + 0x34u) = 0x1230u; /* row index 2 */
    convert_dig_output_buffer_117a0f(0x200u, 2u);
    assert(EF_U32(0x17e270u) == 0u && draw_dest == 0x1230u);
}

int main(void)
{
    test_scene_header();
    test_viewports();
    test_modem_restart();
    test_dig_output_dispatch();
    return 0;
}
