/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The receive side of the network serial link: a packet starts with a
 * four-byte sync pattern, then its header, data and CRC segments follow. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_S8(a) (*(int8_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PORT_BASE EF_U32(0x0015eed0u)
#define UART_DATA 0u
#define UART_LSR 5u
#define LSR_DATA_READY 0x01u
#define LSR_FRAME_ERRORS 0x0cu /* parity or framing */
#define LSR_BREAK 0x10u
#define LSR_FIFO_ERROR 0x80u

#define USE_FIFO EF_U8(0x0015f099u)
#define FRAMED EF_U8(0x0015f0a2u)
#define LINK_UP EF_U8(0x0015f088u)
#define LINK_EVENT EF_U32(0x0015f084u)
#define LINK_DETAIL EF_U32(0x0015f080u)
#define LINE_ERRORS EF_U16(0x0015f0a0u)
#define ERROR_RUN EF_U16(0x0015f09cu)
#define PACKET_ERRORS EF_U16(0x001357d4u)
#define PACKET_STATUS EF_U8(EF_U32(0x001368e0u))

/* After a FIFO error, the next 128 bytes are dropped into a scratch ring. */
#define DISCARDING EF_U8(0x0015f685u)
#define DISCARD_COUNT EF_U8(0x0015f684u)
#define DISCARD_RING 0x0015f5fdu
#define DISCARD_LIMIT 0x80u

#define RX_STATE EF_U8(0x0015f089u)
#define STATE_IDLE 0u
#define STATE_SYNC 2u
#define STATE_DATA 3u
#define SYNC_PATTERN(n) EF_U8(0x0015f089u + (uint32_t)(n)) /* bytes 1 to 4 */
#define SYNC_MATCH EF_U8(0x0015f08fu)
#define SYNC_LENGTH 4
#define SYNC_TIMEOUT EF_U16(0x0015f090u)
#define SYNC_PATIENCE 0x0eu
#define RX_FLAG EF_U8(0x0015f092u)

#define RX_SEGMENT EF_S8(0x0015ef60u)
#define RX_POINTER EF_U32(0x0015ef58u)
#define RX_LEFT EF_S32(0x0015ef5cu)
#define RX_CRC EF_U32(0x0015ef68u)
#define RX_SAVED_CRC EF_U32(0x0015ef6cu)
#define RX_SENT_CRC EF_U32(0x0015ef64u)
#define RX_HEADER EF_U32(0x0015ef54u)
#define HEADER_LENGTH 9u /* word */
#define HEADER_KIND 0xdu /* low nibble 0: a control packet */
#define MAX_DATA 0x1f6u
#define CRC_TABLE 0x0015f0f8u

/* Segment pointer and length pairs. */
#define RX_SEGMENTS 0x0015ef34u
#define SEGMENT_POINTER(n) EF_U32(RX_SEGMENTS + (uint32_t)(int32_t)(n) * 8u)
#define SEGMENT_LENGTH(n) EF_U32(RX_SEGMENTS + (uint32_t)(int32_t)(n) * 8u + 4u)

/* The packet being received and the lists finished packets go to. */
#define RX_PACKET EF_U8(0x0015eff5u)
#define QUEUE_RECORD(n) EF_U32(0x00135870u + (uint32_t)(int32_t)(n) * 32u)
#define PACKET_RECEIVING 2u
#define PACKET_RECEIVED 4u
#define CONTROL_LIST EF_U32(0x00136b6cu)
#define CONTROL_COUNT EF_U8(0x0015f697u)
#define DATA_LIST EF_U32(0x00136b7cu)
#define DATA_COUNT EF_U8(0x0015f698u)

/* Status codes left in the packet status byte. */
#define STATUS_CRC 1u
#define STATUS_TOO_LONG 2u
#define STATUS_BAD_SEGMENT 4u

static void line_status(uint8_t status)
{
	if (USE_FIFO == 0u || (status & LSR_FIFO_ERROR) == 0u)
		return;
	DISCARDING = 0;
	if ((status & LSR_BREAK) != 0u) {
		if (RX_STATE == 1u) {
			SYNC_MATCH = 1u;
			SYNC_TIMEOUT = SYNC_PATIENCE;
			RX_STATE = STATE_SYNC;
		}
		ERROR_RUN = 0;
		LINE_ERRORS++;
	} else if ((status & LSR_FRAME_ERRORS) != 0u && RX_STATE == STATE_DATA && LINK_UP != 0u) {
		LINK_EVENT = 5u;
		latch_menu_entry_df65c();
	}
}

static void receive_sync(uint8_t value)
{
	if (--SYNC_TIMEOUT == 0xffffu) {
		LINK_EVENT = 1u;
		latch_menu_entry_df65c();
		return;
	}
	if (value != SYNC_PATTERN(SYNC_MATCH)) {
		SYNC_MATCH = 1u;
		return;
	}
	SYNC_MATCH++;
	if (SYNC_MATCH <= SYNC_LENGTH)
		return;
	RX_CRC = 0xffffffffu;
	PACKET_STATUS = 0;
	RX_FLAG = 0;
	EF_U8(QUEUE_RECORD((int8_t)RX_PACKET) + 1u) = PACKET_RECEIVING;
	RX_STATE = STATE_DATA;
	if (FRAMED == 0u) {
		ERROR_RUN = 0;
		LINE_ERRORS++;
	}
}

static void finish_packet(void)
{
	RX_STATE = STATE_IDLE;
	EF_U8(QUEUE_RECORD((int8_t)RX_PACKET) + 1u) = PACKET_RECEIVED;
	if ((EF_U8(RX_HEADER + HEADER_KIND) & 0x0fu) == 0u) {
		EF_U8(CONTROL_LIST + CONTROL_COUNT) = RX_PACKET;
		CONTROL_COUNT++;
	} else {
		EF_U8(DATA_LIST + DATA_COUNT) = RX_PACKET;
		DATA_COUNT++;
	}
	RX_PACKET = 0xffu;
	RX_STATE = STATE_IDLE;
	RX_SEGMENT = 0;
	if (LINK_UP != 0u)
		menu_step_back_df4f4();
}

/* A segment is complete: check it and move to the next. */
static void next_segment(void)
{
	uint32_t length;

	switch ((uint8_t)++RX_SEGMENT) {
	case 1:
		length = EF_U16(RX_HEADER + HEADER_LENGTH);
		if (length <= MAX_DATA) {
			SEGMENT_LENGTH(1) = length;
		} else {
			LINK_DETAIL = (LINK_DETAIL << 8) + 0x25u;
			PACKET_STATUS = STATUS_TOO_LONG;
			PACKET_ERRORS++;
			latch_menu_entry_df65c();
		}
		break;
	case 2:
		RX_SAVED_CRC = RX_CRC;
		break;
	case 3:
		if (RX_SAVED_CRC != RX_SENT_CRC) {
			PACKET_STATUS = STATUS_CRC;
			LINK_EVENT = 2u;
			PACKET_ERRORS++;
			latch_menu_entry_df65c();
		} else {
			finish_packet();
		}
		break;
	default:
		PACKET_STATUS = STATUS_BAD_SEGMENT;
		if (LINK_UP != 0u) {
			LINK_DETAIL = 0x40u;
			LINK_EVENT = 0x60u;
			PACKET_ERRORS++;
			latch_menu_entry_df65c();
		}
		break;
	}
	RX_POINTER = SEGMENT_POINTER(RX_SEGMENT);
	RX_LEFT = (int32_t)SEGMENT_LENGTH(RX_SEGMENT);
}

static void receive_data(uint8_t value)
{
	RX_CRC = (RX_CRC << 8) ^ EF_U32(CRC_TABLE + ((value ^ (RX_CRC >> 24)) & 0xffu) * 4u);
	EF_U8(RX_POINTER) = value;
	RX_POINTER++;
	if (--RX_LEFT <= 0)
		next_segment();
}

/* 0xdfac8, 1008 bytes. UART receive handler: while data is ready, take
 * the line status (with the FIFO, a break restarts the sync search and
 * counts a line error; a framing or parity error inside a packet is
 * reported), then the byte: dropped after a FIFO error, matched against
 * the sync pattern while syncing (a timeout is reported), stored and
 * added to the CRC inside a packet. Completed packets with a good CRC go
 * to the control or data list. */
void receive_serial_dfac8(void)
{
	uint8_t status;
	uint8_t value;

	status = (uint8_t)inp_9c430(PORT_BASE + UART_LSR);
	do {
		line_status(status);
		value = (uint8_t)inp_9c430(PORT_BASE + UART_DATA);
		if (DISCARDING != 0u) {
			EF_U8(DISCARD_RING + DISCARD_COUNT) = value;
			DISCARD_COUNT++;
			if (DISCARD_COUNT >= DISCARD_LIMIT)
				DISCARDING = 0;
		} else if (RX_STATE == STATE_SYNC) {
			receive_sync(value);
		} else if (RX_STATE == STATE_DATA) {
			receive_data(value);
		}
		status = (uint8_t)inp_9c430(PORT_BASE + UART_LSR);
	} while ((status & LSR_DATA_READY) != 0u);
}
