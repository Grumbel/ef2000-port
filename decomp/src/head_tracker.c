/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The head tracker on the serial port. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xd9cb4, 256 bytes. Poll the attached device and convert its latest position sample to three scaled integers. */
uint32_t read_device_angles_d9cb4(ef_addr32 out1, ef_addr32 out2, ef_addr32 out3)
{
	const double f = 6.103515625e-05;
	double a, b, c;
	int32_t base1, base2, base3;

	if (EF_S32(0x0015bb4cu) == 0x7fffffff)
		read_stream_header_d9dc0();
	g_head_tracker_error = serial_read_packet_107070(0x00420f00u, (uint32_t)times_100(1));
	if (g_head_tracker_error != 0u) {
		g_head_tracker_error = poll_device_106d34(0x00420f00u, (uint32_t)times_100_div_10(1));
		if (g_head_tracker_error != 0u)
			return 0u;
	}
	send_command_107060(0x00420f00u);
	base1 = EF_S32(0x0015bb50u);
	base2 = EF_S32(0x0015bb4cu);
	base3 = EF_S32(0x0015bb54u);
	a = (double)(EF_S32(0x00420f1cu) - base1) * f;
	EF_S32(out1) = (int32_t)truncate_9d72c((360.0 - a) * 182.0);
	b = (double)(EF_S32(0x00420f18u) - base2) * f;
	EF_S32(out2) = (int32_t)truncate_9d72c((360.0 - b) * 192.0);
	c = (double)(EF_S32(0x00420f20u) - base3);
	EF_S32(out3) = (int32_t)truncate_9d72c(192.0 * (f * c));
	return 1u;
}

/* 0xe0b6c, 28 bytes. Opens the device named at 0x15f4fd, waits 0x96 ticks, then falls through into 0xe0b88 with EAX = 0x15f5bd (a second device open). */
void open_devices_e0b6c(void)
{
	open_device_e0b88(0x15f4fdu);
	wait_ticks_or_press_e115c(0x96u);
	open_device_e0b88(0x15f5bdu);
}

/* 0x106d00, 52 bytes. Optionally trace the string through printf (when 0x17d364 is set), then feed each byte to the handler 0x118428 of the object whose first word is at eax. */
void feed_string_106d00(uint32_t obj, uint32_t str)
{
    if (g_tracker_verbose != 0u)
        stdout_printf_cd12e(0x00194a60u, str);
    while (EF_U8(str) != 0u) {
        serial_put_byte(EF_U32(obj), EF_U8(str));
        str++;
    }
}

/* 0x106d34, 143 bytes. Send the string at 0x194a6c to the device record OBJ and poll its ring buffer: returns 0 when the byte 0x4f arrives, or 3 once DURATION (EDX) has elapsed overall; a shorter inner timeout re-sends the string. */
uint32_t poll_device_106d34(ef_addr32 obj, uint32_t duration)
{
	uint32_t start = tracker_clock(obj);
	uint32_t inner;

	for (;;) {
		feed_string_106d00(obj, 0x194a6c);
		inner = tracker_clock(obj);
		for (;;) {
			if (serial_receive_empty(EF_U32(obj)) == 0) {
				int32_t c = serial_get_byte(EF_U32(obj));
				if (g_tracker_verbose != 0)
					stdout_printf_cd12e(0x194a70, (uint32_t)c, (uint32_t)(uint8_t)c);
				if (c == 0x4f)
					return 0;
			}
			if (elapsed_at_least((int32_t)inner, (int32_t)guest_fn_106bfc_w(1)) != 0)
				break;
		}
		if (elapsed_at_least((int32_t)start, (int32_t)duration) != 0)
			return 3;
	}
}

#define TRACKER_RECORD_SIZE 0x58u
#define TRACKER_FIFO_SIZE   0x400u

/* 0x106f10, 244 bytes. Open the head tracker on COM(PORT+1): release
   any record already in *SLOT, allocate a cleared serial record, open
   the port with 1K receive and transmit buffers (0x117f68), set the
   baud rate, raise DTR and RTS, turn hardware flow control off and wait
   up to DURATION for the tracker's answer (0x106d34). Returns that
   answer (0 = found), 1 for a bad port, no memory or a failed open,
   and 9 for any other open error. */
uint8_t open_tracker_106f10(ef_addr32 slot, uint8_t port, uint32_t rate, uint32_t duration)
{
    int32_t result;

    if (EF_U32(slot) != 0)
        release_object_10703c(slot);
    if (port > 3u)
        return 1u;
    if (g_tracker_verbose != 0)
        stdout_printf_cd12e(0x00194a98u, (uint32_t)port + 1u); /* "Searching for Tracker on COM%d:\n" */
    EF_U32(slot) = allocate_cleared(1u, TRACKER_RECORD_SIZE);
    if (EF_U32(slot) == 0) {
        stdout_printf_cd12e(0x00194abcu); /* "No memory for serial data.\n" */
        return 1u;
    }
    result = open_serial_driver_117f68(EF_U32(slot), port, 1u, TRACKER_FIFO_SIZE, TRACKER_FIFO_SIZE);
    if (result == -1)
        return 1u;
    if (result != 0)
        return 9u;
    set_serial_rate_117e0c(EF_U32(slot), (int32_t)rate);
    serial_set_dtr_118694(EF_U32(slot), 1u);
    serial_set_rts_1186cc(EF_U32(slot), 1u);
    serial_set_flow_118664(EF_U32(slot), 0u);
    return (uint8_t)poll_device_106d34(slot, duration);
}

/* 0x107004, 56 bytes. Try 0x106f10 with the object A and the current slot index [0x464470] - 1, passing the rate and duration in EBX/ECX through: on success (0) store the index through OUT and return 0, otherwise release the object and return 2. */
uint8_t try_open_slot_107004(ef_addr32 a, ef_addr32 out, uint32_t rate, uint32_t duration)
{
    uint8_t r = (uint8_t)guest_fn_106f10_x(a, (uint8_t)(EF_U8(0x00464470u) - 1u), rate, duration);
    if (r == 0u) {
        EF_U8(out) = (uint8_t)(EF_U8(0x00464470u) - 1u);
        return r;
    }
    release_object_10703c(a);
    return 2u;
}

/* Big-endian 16-bit field of the serial packet; the high byte is sign-extended through 16 bits like the original's cwde. */
static int32_t serial_field_107070(const uint8_t *b, int idx)
{
	return (int32_t)(int16_t)(uint16_t)((uint32_t)b[idx] << 8) | (int32_t)b[idx + 1];
}

/* 0x107070, 281 bytes. Read a 12-byte packet from the serial ring record, verify its sum checksum and store the five decoded fields plus the three angle results into the record. Returns 0, 3 on timeout, 4 on checksum error. */
uint8_t serial_read_packet_107070(ef_addr32 rec, uint32_t timeout)
{
	uint8_t b[12];
	uint32_t o20, o24, o28;
	int32_t v30, v3, v34, v7, v2c;
	uint8_t sum = 0u;
	int i;
	if (read_ring_bytes_106cb0(rec, ef_guest_address(b), 0xcu, timeout) != 0u) {
		serial_reset_1185ec(EF_U32(rec));
		return 3u;
	}
	v30 = serial_field_107070(b, 1);
	v3 = serial_field_107070(b, 3);
	v34 = serial_field_107070(b, 5);
	v7 = serial_field_107070(b, 7);
	v2c = serial_field_107070(b, 9);
	for (i = 0; i < 11; i++)
		sum = (uint8_t)(sum + b[i]);
	if (sum != b[11]) {
		serial_reset_1185ec(EF_U32(rec));
		return 4u;
	}
	angles_from_vector_118770(v30, v3, v34, v7, v2c, ef_guest_address(&o24), ef_guest_address(&o28), ef_guest_address(&o20));
	EF_S32(rec + 8u) = v3;
	EF_S32(rec + 0x10u) = v7;
	EF_S32(rec + 4u) = v30;
	EF_S32(rec + 0xcu) = v34;
	EF_S32(rec + 0x14u) = v2c;
	EF_U32(rec + 0x18u) = o28;
	EF_U32(rec + 0x1cu) = o24;
	EF_U32(rec + 0x20u) = o20;
	return 0u;
}

/* 0xd9ba0, 106 bytes. Mouse-style call 0x33 (entry value ORed with 0x70); results through four pointers. */
uint32_t query_device_d9ba0(uint32_t code, uint32_t arg, ef_addr32 out_a, ef_addr32 out_b, ef_addr32 stack_out_c, ef_addr32 stack_out_d)
{
    EF_U32(0x00420edcu) = code | 0x70u;
    EF_U32(0x00420ed0u) = (arg << 8) | 1u;
    guest_fn_8b8(0x33, 0x00420ec0u);
    EF_U32(out_a) = EF_U32(0x00420ed0u) & 0xffffu;
    EF_U32(out_b) = EF_U32(0x00420ed8u) & 0xffffu;
    EF_U32(stack_out_c) = EF_U32(0x00420ed4u) & 0xffffu;
    EF_U32(stack_out_d) = EF_U32(0x00420edcu) & 0xffu;
    return (uint32_t)((int32_t)(EF_U32(0x00420edcu) & 0xffffu) >> 8);
}

/* 0xe0b88, 65 bytes. Open the device selected by value and report success. */
uint32_t open_device_e0b88(ef_addr32 value)
{
    guest_fn_e10e0();
    guest_fn_e10a0(value);
    guest_fn_e10a0(0x001905f4u);
    g_serial_command_pending = 1;
    g_serial_command_text = value;
    guest_fn_e1110(0x1e);
    return (guest_fn_e0b10(0x001905f8u) & 0xffu) != 0;
}

/* 0x106e2c, 19 bytes. Send a command string to the head tracker and wait for
 * the answer. */
void send_tracker_command(uint32_t object, uint32_t u1, uint32_t second)
{
    (void)u1;
    guest_fn_106d00_x(object);
    guest_fn_106dc4_x(object, second);
}

/* 0x10703c, 33 bytes. Release the object stored at *slot. */
void release_object_10703c(ef_addr32 slot)
{
    uint32_t object = EF_U32(slot);
    if (object != 0) {
        close_serial_driver_118290(object);
        guest_fn_fa9d2(EF_U32(slot));
        EF_U32(slot) = 0;
    }
}

/* 0x107060, 15 bytes. 0x118428(*EAX, 0x53). */
void send_command_107060(ef_addr32 slot)
{
    guest_fn_118428(EF_U32(slot), 0x53u);
}

/* 0xd9c30, 129 bytes. Open the I-glasses head tracker at 19200 baud and send
 * it the start command. Returns 1, or 0 with the tracker closed again when
 * either step fails. */
uint32_t open_iglasses(void)
{
    uint32_t h;

    EF_U32(0x00420f00u) = 0;
    h = times_100(1);
    g_head_tracker_error = guest_fn_107004_w(0x00420f00u, 0x00420f55u, 0x4b00, h);
    if (g_head_tracker_error != 0) {
        guest_fn_10703c_w(0x00420f00u);
        return 0;
    }
    h = times_100(2);
    g_head_tracker_error = guest_fn_106e2c_w(0x00420f00u, 0x0018fad4u, h);
    if (g_head_tracker_error != 0) {
        guest_fn_10703c_w(0x00420f00u);
        return 0;
    }
    return 1;
}

/* 0xd9dc0, 139 bytes. Read the stream header and latch the heading and position values. */
void read_stream_header_d9dc0(void)
{
    int32_t delta;
    int32_t rem;

    g_head_tracker_error = guest_fn_107070_w(0x00420f00u, times_100(1));
    if (g_head_tracker_error != 0)
        g_head_tracker_error = guest_fn_106d34_w(0x00420f00u, guest_fn_106bfc_w(1));
    guest_fn_107060_w(0x00420f00u);
    EF_U32(0x0015bb4cu) = EF_U32(0x00420f18u);
    delta = (int32_t)EF_U32(0x00420f18u) - 0x1554;
    rem = delta % 0xffff;
    if (rem < 0)
        rem = -rem;
    EF_U32(0x0015bb4cu) = (uint32_t)rem;
    EF_U32(0x0015bb50u) = EF_U32(0x00420f1cu);
    EF_U32(0x0015bb54u) = EF_U32(0x00420f20u);
}

/* 0x106cb0, 78 bytes. Read count bytes from a ring record into buf, waiting up to timeout; returns 0 when done or 3 on timeout. */
uint32_t read_ring_bytes_106cb0(ef_addr32 rec, ef_addr32 buf, uint32_t count, uint32_t timeout)
{
    uint32_t start = tracker_clock(rec);
    uint32_t n = 0u;
    for (;;) {
        if (serial_receive_empty(EF_U32(rec)) == 0u) {
            EF_U8(buf++) = (uint8_t)serial_get_byte(EF_U32(rec));
            n++;
            if (n == count)
                return 0u;
        } else if (elapsed_at_least((int32_t)start, (int32_t)timeout) != 0u) {
            return 3u;
        }
    }
}

/* 0xd9b30, 112 bytes. Look for the VFX1 headset: ask interrupt 0x33 with the
 * base values 0x6000 + n * 0x100 (n = 0..16) and return the first one whose
 * reply echoes 0x7fXX, or 0. */
uint32_t find_vfx1_headset(void)
{
    uint32_t ebx = 0x60u, ecx = 0x6000u;
    do {
        uint32_t esi = ecx | 0x7fu;
        uint32_t edi = ebx;
        EF_U32(0x00420ed8u) = 0u;
        EF_U32(0x00420ed4u) = 0u;
        EF_U32(0x00420ed0u) = 0u;
        EF_U32(0x00420edcu) = esi;
        guest_fn_8b8(0x33u, 0x00420ec0u);
        if ((EF_U32(0x00420edcu) & 0xffffu) == ((edi | 0x7f00u) & 0xffffu))
            return esi & 0xff00u;
        ebx++;
        ecx += 0x100u;
    } while ((int32_t)ebx <= 0x70);
    return 0u;
}
