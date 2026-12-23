/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The game's side of the sound library: samples and music. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x81394, 179 bytes. Reserve cost from the budget dword 0x12b118 for the entries of the word list LIST (first word = count, then entry indices terminated by 0xffff): each entry's cost comes from 0xd7754 on the record in the table at dword 0x1fca00; the entry is accepted (index appended to the list at 0x1fc97e, counter 0x1fc9f8, at most 0x14) only while the cost fits the remaining budget. Returns the running total SUM plus the accepted costs; returns 0 when byte 0x12b104 is clear and SUM unchanged when SUM or LIST is null. */
uint32_t reserve_entries_81394(uint32_t unused, uint32_t list, uint32_t sum)
{
    uint32_t p = list;
    int16_t i = 1;
    (void)unused;
    if (g_speech_on == 0u)
        return 0u;
    if (sum == 0u || list == 0u)
        return sum;
    if (!((int16_t)i <= (int16_t)EF_U16(list)))
        return sum;
    p = list + 2u;
    for (;;) {
        uint32_t cost, slot;
        if (EF_U16(p) == 0xffffu)
            return sum;
        if ((int32_t)EF_U32(0x001fc9f8u) >= 0x14)
            return sum;
        cost = get_dword_d7754(EF_U32(g_speech_sample_table + (uint32_t)(int32_t)(int16_t)EF_U16(p) * 4u));
        if ((int32_t)cost > (int32_t)g_speech_buffer_remaining - 1)
            return sum;
        slot = EF_U32(0x001fc9f8u) + 1u;
        EF_U16(0x001fc97eu + slot * 2u) = EF_U16(p);
        EF_U32(0x001fc9f8u) = slot;
        g_speech_buffer_remaining = g_speech_buffer_remaining - cost;
        sum += cost;
        i++;
        p += 2u;
        if (!((int16_t)i <= (int16_t)EF_U16(list)))
            return sum;
    }
}

/* 0x98198, 230 bytes. Pick the music/sound mode for the selected object (high word of 0x1f71c8, 0x7489c) and switch to it: only while byte 0x420a72 is set and byte 0x420a70 is 1. The mode follows the object's state byte +0x16c minus one (0 for unknown states, 1 for 1/2/4/5/16, 3 for 8/13, 2 when there is no object or for 3/7/11/12/14, and for 0/6/9/10/15 1 + ... 2 when byte 0x12dd0e or word 0x1a81ce is set, else 0, clearing byte 0x12dd0e). Unless the mode equals byte 0x12dd0d: when the pair from 0xd5fa8 is (0, multiple of 8) or byte 0x12dd0c is clear, reset the old slot (0x980e8), select the new (0x98050) and remember it in 0x12dd0d with 0x12dd0c set. */
void update_sound_mode_98198(void)
{
    static const uint8_t modes[17] = {4, 1, 1, 2, 1, 1, 4, 2, 3, 4, 4, 2, 2, 3, 2, 4, 1};
    ef_addr32 obj;
    uint32_t pair[2];
    uint8_t mode;
    if (g_ui_status_flag_c == 0u || g_sound_slot_mode != 1u)
        return;
    obj = lookup_filtered_indexed_object(g_watched_unit);
    guest_fn_d5fa8_x(ef_guest_address(&pair[1]), ef_guest_address(&pair[0]));
    if (obj == 0u) {
        mode = 2u;
    } else {
        uint8_t k = (uint8_t)(EF_U8(obj + 0x16cu) - 1u);
        if (k > 0x10u) {
            mode = 0u;
        } else {
            switch (modes[k]) {
            case 1: mode = 1u; break;
            case 2: mode = 2u; break;
            case 3: mode = 3u; break;
            default:
                mode = (g_map_marker_alternate != 0u || g_hostile_contact_count != 0u) ? 2u : 0u;
                g_map_marker_alternate = 0u;
                break;
            }
        }
    }
    if (mode == g_active_sound_slot)
        return;
    if (!(pair[1] == 0u && pair[0] != 0u && (int32_t)pair[0] % 8 == 0) && g_sound_slot_selected != 0u)
        return;
    reset_sound_slot_980e8(g_active_sound_slot);
    select_sound_slot_98050(mode);
    g_active_sound_slot = mode;
    g_sound_slot_selected = 1u;
}

/* 0xd5d18, 188 bytes. Start the trace layer once (returns -1 when already started): set the started flag 0x15b968, configure it with A, initialise the module, open the trace file named at 0x420a6c (undoing the start and reporting through 0x132a74 when that fails), obtain the handle 0x420a64, note the level byte 0x420a71, register the handler 0xd5cc4 and finish with 0x1034b0. */
uint32_t start_trace_d5d18(uint32_t a)
{
    if (g_midi_driver_ready != 0u)
        return 0xffffffffu;
    g_midi_driver_ready = 1u;
    trace_call_103504(a);
    init_module_d6dc4();
    if (trace_call_102f60(0x00420a6cu) != 0u) {
        trace_call_101ddc();
        g_midi_driver_ready = 0u;
        EF_U8(0x0015bac5u) = 0u;
        guest_callptr2_x(g_gui_error_hook, 0x0018f858u, EF_U32(0x0015b964u));
    }
    g_midi_sequence = trace_call_10303c(g_midi_driver);
    if (g_midi_sequence == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x0018f868u, 0x004dd6b0u);
    note_value_d5fc8(g_ui_status_flag_b);
    push_handler_9c3cf(0x000d5cc4u);
    return trace_call_1034b0(g_midi_driver);
}

/* 0xd5e0c, 179 bytes. Register the block REC (size at +5, address at +9) with the trace layer: touch each of its pages, mark the range (0x104908), start tracing the handle 0x420a64 on it (error through 0x132a74 when that fails), and remember REC at 0x420a68. Returns 1 for a null REC, 0 otherwise (and when tracing is disabled via 0x15b968). */
uint32_t register_trace_block_d5e0c(ef_addr32 rec)
{
    uint32_t off;
    if (g_midi_driver_ready == 0u)
        return 0u;
    if (rec == 0u)
        return 1u;
    for (off = 0u; (int32_t)off < (int32_t)EF_U32(rec + 5u); off += 0x1000u)
        (void)EF_U8(EF_U32(rec + 9u) + off);
    stack_range_104908(EF_U32(rec + 9u), EF_U32(rec + 5u));
    if ((int32_t)trace_call_1030bc(g_midi_sequence, EF_U32(rec + 9u), 0u) <= 0)
        guest_callptr1_x(g_gui_error_hook, 0x0018f880u);
    trace_call_103244(g_midi_sequence, 0u);
    trace_call_10311c(g_midi_sequence);
    EF_U32(0x00420a68u) = rec;
    return 0u;
}

/* 0xd6e58, 303 bytes. Initialise the sound driver. When both configuration bytes 0x15bac6 and 0x15bac7 are zero clear the three state bytes (0x15bac4, 0x15bac6, 0x15bac7) and return -1. Otherwise, unless already initialised (byte 0x15bac4), initialise the module (0xd6dc4), program the driver settings (0x101e14: 1/0x5622, 0/0x64, 8/0, 7/1, 4/0xe), open the device description at 0x420e0c (0x1024b4; a failure shuts down 0x101ddc, clears the state bytes and reports 0x18f938 with dword 0x15bac8) and create, check (report 0x18f950 when missing) and reset the 14 voice handles in dword table 0x420dd0 (0x102a98, 0x102590, 0x102670), then set byte 0x15bac4. Returns 0 on success. */
uint32_t init_sound_driver_d6e58(void)
{
    uint32_t i;
    if (g_mode_input_enabled_b == 0u && g_mode_input_enabled_a == 0u) {
        g_mode_input_enabled_a = 0u;
        g_sfx_driver_ready = 0u;
        g_mode_input_enabled_b = 0u;
        return 0xffffffffu;
    }
    if (g_sfx_driver_ready != 0u)
        return 0u;
    init_module_d6dc4();
    (void)trace_call_101e14(1u, 0x5622u);
    (void)trace_call_101e14(0u, 0x64u);
    (void)trace_call_101e14(8u, 0u);
    (void)trace_call_101e14(7u, 1u);
    (void)trace_call_101e14(4u, 0xeu);
    if (trace_call_1024b4(0x00420e0cu) != 0u) {
        (void)trace_call_101ddc();
        g_sfx_driver_ready = 0u;
        g_mode_input_enabled_a = 0u;
        g_mode_input_enabled_b = 0u;
        guest_callptr2_x(g_gui_error_hook, 0x0018f938u, EF_U32(0x0015bac8u));
    }
    for (i = 0u; i != 0x38u; i += 4u) {
        trace_call_102a98(g_sfx_driver_handle, g_ui_status_flag_a);
        EF_U32(0x00420dd0u + i) = trace_call_102590(g_sfx_driver_handle);
        if (EF_U32(0x00420dd0u + i) == 0u)
            guest_callptr1_x(g_gui_error_hook, 0x0018f950u);
        trace_call_102670(EF_U32(0x00420dd0u + i));
    }
    g_sfx_driver_ready = 1u;
    return 0u;
}

/* 0xd6ffc, 65 bytes. Walk a list of record pointers until one whose first byte is zero; for each, release the range (+0x1c, +0x18) when both are set and clear +0x1c. */
void release_record_ranges_d6ffc(uint32_t list)
{
    for (;;) {
        uint32_t rec = EF_U32(list);
        uint32_t base;
        uint32_t length;
        if (EF_U8(rec) == 0u)
            return;
        base = EF_U32(rec + 0x1cu);
        length = EF_U32(rec + 0x18u);
        if (base != 0u && length != 0u) {
            stack_range_104920(base, length);
            tail_jump_c3f80(EF_U32(EF_U32(list) + 0x1cu));
        }
        rec = EF_U32(list);
        list += 4u;
        EF_U32(rec + 0x1cu) = 0u;
    }
}

/* 0xd7158, 348 bytes. Start sample channel CHAN (< 0xe, else report through the callback at 0x132a74 with string 0x18f998) playing the sound record REC (data pointer +0x1c, length +0x18, volume word +0xf, flag byte +0xd; nothing unless the data exists, byte 0x15bac4 is set and REC flag +0xd is set; a zero length falls back to the record at +0x1c): touch every 4 KiB page of the data, lock the range, then program the channel handle (table 0x420dd0): reset, set data/length, parameter 0x5622, volume (VOL, or the record's byte +0x11), word +0xf, the second argument PAN, the completion callback 0xd710c, count the playing sound (dword 0x15bad0) and start. */
void start_sample_d7158(uint32_t chan, uint32_t pan, uint32_t rec, uint32_t vol)
{
    uint32_t r = rec;
    uint32_t len, i, h, v;
    uint8_t c = (uint8_t)chan;
    if (EF_U32(r + 0x1cu) == 0u || g_sfx_driver_ready == 0u || EF_U8(r + 0xdu) == 0u)
        return;
    if (c >= 0xeu)
        guest_callptr2_x(g_gui_error_hook, 0x0018f998u, c);
    if (EF_U32(r + 0x18u) == 0u)
        r = EF_U32(r + 0x1cu);
    len = EF_U32(r + 0x18u);
    for (i = 0u; (int32_t)i < (int32_t)len; i += 0x1000u)
        (void)EF_U8(EF_U32(r + 0x1cu) + i);
    stack_range_104908(EF_U32(r + 0x1cu), EF_U32(r + 0x18u) - 1u);
    h = EF_U32(0x00420dd0u + c * 4u);
    trace_call_102738(h, 0u, 0u);
    trace_call_1026fc(h, EF_U32(r + 0x1cu), EF_U32(r + 0x18u));
    trace_call_102824(h, 0x5622u);
    v = vol != 0u ? vol : (uint32_t)((int32_t)EF_U32(r + 0xfu) >> 16);
    trace_call_102858(h, v & 0xffu);
    trace_call_102824(h, EF_U16(r + 0xfu));
    trace_call_1028c0(h, pan);
    trace_call_102dbc(h, 0x000d710cu);
    EF_U32(0x0015bad0u) = EF_U32(0x0015bad0u) + 1u;
    trace_call_102774(h);
}

/* 0xd72b4, 259 bytes. Start the sample OBJ (EDX; data pointer at +0x1c) of SIZE bytes (EBX) on voice IDX (AL): nothing happens (returns 0) unless byte 0x15bac4 is set, OBJ is non-null and 0xd7594 accepts the voice. Touch one byte per 0x1000 of the data, lock the range (0x104908), then program the voice handle from dword table 0x420dd0 (0x102670 reset, 0x102738 clear, 0x102824 rate 0x5622, 0x102858 volume 0x78, 0x102dbc callback 0xd7138, 0x1026fc data and length, 0x102774 start) and return 1. */
uint32_t start_voice_sample_d72b4(uint32_t idx, ef_addr32 obj, uint32_t size)
{
    uint32_t voice = idx & 0xffu;
    uint32_t off;
    uint32_t p;
    volatile uint8_t touch;
    if (g_sfx_driver_ready == 0u || obj == 0u)
        return 0u;
    if ((uint8_t)device_state_is_2(voice) == 0u)
        return 0u;
    off = 0u;
    if ((int32_t)size > 0) {
        p = EF_U32(obj + 0x1cu);
        do {
            touch = EF_U8(p);
            off += 0x1000u;
            p += 0x1000u;
        } while ((int32_t)off < (int32_t)size);
    }
    (void)touch;
    stack_range_104908(obj, size - 1u);
    trace_call_102670(EF_U32(0x00420dd0u + voice * 4u));
    (void)trace_call_102738(EF_U32(0x00420dd0u + voice * 4u), 0u, 0u);
    trace_call_102824(EF_U32(0x00420dd0u + voice * 4u), 0x5622u);
    trace_call_102858(EF_U32(0x00420dd0u + voice * 4u), 0x78u);
    (void)trace_call_102dbc(EF_U32(0x00420dd0u + voice * 4u), 0x000d7138u);
    (void)trace_call_1026fc(EF_U32(0x00420dd0u + voice * 4u), EF_U32(obj + 0x1cu), size);
    trace_call_102774(EF_U32(0x00420dd0u + voice * 4u));
    return 1u;
}

/* 0xd7764, 118 bytes. (ret 12) Allocate and clear a 0x25-byte entry, copy the name from EAX into it and fill in the bytes/words at +0x0d, +0x0e, +0x0f, +0x11, +0x13 and +0x17 from EDX, EBX, ECX and the three stack arguments. Reports an error through 0x132a74 when allocation fails. */
uint32_t create_entry_d7764(uint32_t name, uint32_t b13, uint32_t b14, uint32_t w15, uint32_t w17, uint32_t d19, uint32_t b23)
{
    uint32_t rec = allocate_heap_fc795(0x25u);
    if (rec == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018fa70u);
    fill_bytes_b3fb0(rec, 0u, 0x25u);
    copy_string_9d749(rec, name);
    EF_U16(rec + 0xfu) = (uint16_t)w15;
    EF_U8(rec + 0xdu) = (uint8_t)b13;
    EF_U8(rec + 0xeu) = (uint8_t)b14;
    EF_U16(rec + 0x11u) = (uint16_t)w17;
    EF_U32(rec + 0x13u) = d19;
    EF_U8(rec + 0x17u) = (uint8_t)b23;
    return rec;
}

/* 0xd6df0, 49 bytes. Register the stack ranges 0xd7108 (0x48 bytes) and 0x1048b4 (0x400 bytes). */
void register_stack_ranges_d6df0(void)
{
    stack_range_104908(0x000d7108u, 0x000d7150u - 0x000d7108u);
    stack_range_104908(0x001048b4u, 0x400u);
}

/* 0xd710c, 44 bytes. If a record's mode (+0x30) is 1, register its stack range (+8, length +0x10 minus 1) and set its field to 0x40 (cdecl, record on the stack). */
void finish_record_range_d710c(ef_addr32 rec)
{
    if (EF_U32(rec + 0x30u) == 1u) {
        stack_range_104920(EF_U32(rec + 8u), EF_U32(rec + 0x10u) - 1u);
        set_field_1067cc(rec, 0x40u);
    }
}

/* 0xd5ec0, 75 bytes. Tear down a loaded block record: trace-call 0x1031a0 with the handle at 0x420a64, release its range (+9 pointer, +5 length - 1), reset the MIDI channels and forget it if it is the current block at 0x420a68. */
void release_block_d5ec0(ef_addr32 block)
{
    if (g_midi_driver_ready == 0u)
        return;
    trace_call_1031a0(g_midi_sequence);
    stack_range_104920(EF_U32(block + 9u), EF_U32(block + 5u) - 1u);
    midi_reset_channels_d6024();
    if (block == EF_U32(0x00420a68u))
        EF_U32(0x00420a68u) = 0u;
}

/* 0xd605c, 23 bytes. Forward three register values to the AIL trace call 0x103c28 with the global handle at 0x420a6c. */
void forward_trace_call_d605c(uint32_t a, uint32_t b, uint32_t c)
{
    trace_call_103c28(g_midi_driver, 0u, a, b, c);
}

/* 0xd6f88, 8 bytes. */
uint32_t read_byte_d6f88(void)
{
    return g_sfx_driver_ready;
}

/* 0xd6d5c, 26 bytes. When bit 1 of byte 0x15bac0 is set store dword 0x420da0 at EAX; return whether it was. */
uint8_t store_handle_if_enabled(ef_addr32 destination)
{
    if (g_joystick_axes_present & 2u) {
        EF_U32(destination) = EF_U32(0x00420da0u);
        return 1;
    }
    return 0;
}

/* 0xd6dc4, 43 bytes. One-time module init; registers the exit handler at 0xd6da0. */
void init_module_d6dc4(void)
{
    if (EF_U8(0x0015bac5u) == 0) {
        guest_fn_101c54();
        EF_U8(0x0015bac5u) = 1;
        guest_fn_d6df0();
        push_handler_9c3cf(0xd6da0u);
    }
}

/* 0xd6f90, 22 bytes. For each pointer in the array at EAX whose string is nonempty run 0xd6fa8. */
void process_string_list(ef_addr32 list)
{
    while (EF_U8(EF_U32(list)) != 0) {
        alloc_object_text_d6fa8(EF_U32(list));
        list += 4u;
    }
}
