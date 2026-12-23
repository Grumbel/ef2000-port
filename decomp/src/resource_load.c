/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Named resources: lookup, load and stream. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9cc28, 143 bytes. Load the resource with key into buffer: try the two archive contexts at 0x40d1f0/0x40d1f4 (enabled by bits 0 and 1 of 0x132ab0), then fall back to opening the file through the archive lookup. Returns 1 on success. */
uint8_t load_resource_9cc28(uint32_t key, uint32_t buffer)
{
    uint32_t ctx = g_archive_first;
    uint32_t count;
    int32_t handle;
    if (ctx != 0u && (g_archive_enable_bits & 1u) && read_entry_block_ebb10(key, buffer, ctx) != 0u)
        return 1u;
    ctx = g_archive_second;
    if (ctx != 0u && (g_archive_enable_bits & 2u) && read_entry_block_ebb10(key, buffer, ctx) != 0u)
        return 1u;
    count = lookup_in_archives_9cb70(key);
    if (count == 0u)
        return 0u;
    handle = open_slot_a7900(key);
    if (handle == -1)
        return 0u;
    read_handle_a79d4((uint32_t)handle, count, buffer);
    close_handle_a7990((uint32_t)handle);
    return 1u;
}

/* 0x9ccb8, 303 bytes. Open the resource NAME: first through the archive handles 0x40d1f0 (option bit 1 of 0x132ab0, result | 0x10000) and 0x40d1f4 (bit 2, result | 0x20000) via 0xebb58, otherwise as a plain file. A file whose 8-byte header carries the packed-data magic 0x524a or 0x4152 is closed again and loaded whole into a fresh buffer (0x40d1e8, size + 0x10 for 0x524a; errors 0x18b178 when the buffer was still in use and 0x18b190 when it cannot be allocated) with the end at 0x40d1e4 and the read pointer at 0x40d1ec, returning handle | 0x40000; any other file is rewound by 8 bytes and its handle returned. */
uint32_t open_resource_9ccb8(uint32_t name)
{
    uint8_t hdr[8];
    int32_t h;
    uint32_t r;
    uint32_t magic;
    uint32_t size;
    if (g_archive_first != 0u && (g_archive_enable_bits & 1u) != 0u) {
        r = start_stream_ebb58(name, g_archive_first);
        if (r != 0xffffffffu)
            return r | 0x10000u;
    }
    if (g_archive_second != 0u && (g_archive_enable_bits & 2u) != 0u) {
        r = start_stream_ebb58(name, g_archive_second);
        if (r != 0xffffffffu)
            return r | 0x20000u;
    }
    h = open_slot_a7900(name);
    if (h == -1)
        return (uint32_t)h;
    read_handle_a79d4((uint32_t)h, 8u, (uint32_t)(uintptr_t)hdr);
    magic = (uint32_t)hdr[0] | ((uint32_t)hdr[1] << 8);
    size = (uint32_t)hdr[4] | ((uint32_t)hdr[5] << 8) | ((uint32_t)hdr[6] << 16) | ((uint32_t)hdr[7] << 24);
    if (magic != 0x524au && magic != 0x4152u) {
        guest_fn_a7ac8_x((uint32_t)h, 0xfffffff8u);
        return (uint32_t)h;
    }
    close_handle_a7990((uint32_t)h);
    if (g_unpacked_resource != 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018b178u);
    if (magic == 0x524au)
        size += 0x10u;
    g_unpacked_resource = tail_jump_c3f70(size);
    if (g_unpacked_resource == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018b190u);
    guest_callptr_eaxedx_x(g_resource_load_hook, name, g_unpacked_resource);
    g_unpacked_read_cursor = g_unpacked_resource;
    g_unpacked_read_end = g_unpacked_resource + size;
    return (uint32_t)h | 0x40000u;
}

/* 0x9cee8, 68 bytes. Seek: when flags carry bit 16 or 17 use the archive context at 0x40d1f0 (bit 16) or 0x40d1f4 and advance its cursor by amount with the remaining flags; otherwise fall back to the plain 0xa7ac8 seek. */
uint32_t seek_context_9cee8(uint32_t amount, uint32_t flags)
{
    if ((flags & 0x30000u) != 0u) {
        uint32_t rest = flags & 0xfffcffffu;
        uint32_t ctx = (flags & 0x10000u) ? g_archive_first : g_archive_second;
        return advance_cursor_ebcfc(amount, rest, ctx);
    }
    return seek_current_a7ac8(flags, amount);
}

/* 0x9dbf0, 149 bytes. Same lookup/insert as 0xde7d0 over the tables at 0x412fc0 (keys), 0x40f140 (signed child words) and 0x411080 (payload, node 0 receives the argument), new node numbers from the word at 0x132b10. */
uint32_t tree_find_or_insert_9dbf0(uint32_t text)
{
    uint32_t h;
    uint32_t cur = 0u;
    uint32_t prev;
    int32_t diff = 1;
    uint32_t idx;
    EF_U32(0x00411080u) = text;
    h = name_hash_ebfd0(text);
    EF_U32(0x00412fc0u) = h;
    do {
        prev = cur;
        cur = (uint32_t)(int32_t)EF_S16(0x0040f140u + cur * 4u + (diff >= 0 ? 2u : 0u));
        diff = (int32_t)(EF_U32(0x00412fc0u) - EF_U32(0x00412fc0u + cur * 4u));
    } while (diff != 0);
    if (cur != 0u)
        return cur;
    idx = (uint32_t)(int32_t)(int16_t)g_next_resource_slot;
    EF_U32(0x00411080u + idx * 4u) = (uint32_t)diff;
    EF_U16(0x0040f140u + idx * 4u) = 0u;
    EF_U16(0x0040f142u + idx * 4u) = 0u;
    diff = (int32_t)(EF_U32(0x00412fc0u) - EF_U32(0x00412fc0u + prev * 4u));
    EF_U16(0x0040f140u + prev * 4u + (diff >= 0 ? 2u : 0u)) = (uint16_t)idx;
    return 0xffffffffu;
}

/* 0x9dcf8, 228 bytes. Register the resource NAME (EAX) under the key string TEXT (EDX): obtain its data either from the cached chunk (0xea3ec on descriptor 0x16040c; size 0xea414, decode 0xea420) or by sizing it with the hook at 0x132ab4 (zero reports through 0x132a74) and loading it with 0x132ab8 into a fresh arena block; duplicate TEXT into an arena block, take the next slot (word 0x132b10, overflow at 0x7d0 reported), store the key hash (0xebfd0) at 0x412fc0, the key copy at 0x411080, the data at 0x40d200 and the end-of-data pointer (data + size - 2 when flag 2 of data byte +5 is set, else 0) at 0x414f00. Returns the slot number. */
uint32_t register_resource_9dcf8(uint32_t name, uint32_t text)
{
    uint32_t size, data, key, slot, off;
    if (refresh_cached_chunk_ea3ec(0x0016040cu, text) & 0xffu) {
        size = read_link_ea414();
        data = arena_take_e29e8(size);
        decode_chunk_ea420(data);
    } else {
        size = guest_callptr_eax_ret_x(g_resource_size_hook, name);
        if (size == 0u)
            guest_callptr2_x(g_gui_error_hook, 0x0018b2a8u, name);
        data = arena_take_e29e8(size);
        guest_callptr_eaxedx_ret_x(g_resource_load_hook, name, data);
    }
    key = arena_take_e29e8((uint32_t)((int32_t)(int16_t)strlen_ds(text) + 1));
    copy_string_9d749(key, text);
    slot = g_next_resource_slot;
    g_next_resource_slot = (uint16_t)(slot + 1u);
    if ((int16_t)g_next_resource_slot == 0x7d0)
        guest_callptr1_x(g_gui_error_hook, 0x0018b2c0u);
    off = (uint32_t)(int32_t)(int16_t)slot << 2;
    EF_U32(0x00412fc0u + off) = name_hash_ebfd0(key);
    EF_U32(0x00411080u + off) = key;
    EF_U32(0x0040d200u + off) = data;
    EF_U32(0x00414f00u + off) = 0u;
    if (EF_U8(data + 5u) & 2u)
        EF_U32(0x00414f00u + off) = size + data - 2u;
    return slot;
}

/* 0xb3c04, 252 bytes. Load a named file into a buffer, unpacking RJ/AR compressed payloads. */
uint8_t load_file_unpacked_b3c04(ef_addr32 name, ef_addr32 dest)
{
	uint32_t size = read_file_payload_size_b3b90(name);
	uint32_t h, tag, n, buf;

	if (size == 0u)
		return 0u;
	h = (uint32_t)open_slot_a7900(name);
	if (h == 0xffffffffu)
		return 0u;
	EF_U16(0x0041f360u) = 0u;
	guest_fn_a79d4(h, 8u, 0x0041f360u);
	seek_start_a7ab4(h, 0u);
	tag = EF_U16(0x0041f360u);
	if (tag == 0x524au) {
		n = seek_end_a7ae0(h, 0u) + 0x10u;
		buf = tail_jump_c3f70(n);
		if (buf == 0u) {
			buf = size + dest - n;
			guest_fn_a79d4(h, n, buf);
			guest_fn_f9ee0_x(dest, buf);
		} else {
			guest_fn_a79d4(h, n, buf);
			guest_fn_f9ee0_x(dest, buf);
			tail_jump_c3f80(buf);
		}
		close_handle_a7990(h);
		return 1u;
	}
	if (tag == 0x4152u) {
		guest_fn_fa02c_x(h, dest);
		close_handle_a7990(h);
		return 1u;
	}
	guest_fn_a79d4(h, size, dest);
	close_handle_a7990(h);
	return 1u;
}

/* 0xd5f0c, 154 bytes. Load a list of resource records (13 bytes each: name pointer dword +0, size dword +5, data pointer dword +9; ended by a zero name pointer) starting at LIST (EAX; nothing for 0, the list pointer is also kept in 0x420a60): for each record build the path default + 0x18f89c + name + 0x18f8a4, size it with the hook at 0x132ab4 (zero reported through 0x132a74 with 0x18f8ac), allocate the data (0xc3f70, failure reported with 0x18f8cc) and load it with the hook at 0x132ab8. */
void load_resource_list_d5f0c(uint32_t list)
{
    char path[0x50];
    uint32_t p = (uint32_t)(uintptr_t)path;
    uint32_t r = list;
    EF_U32(0x00420a60u) = list;
    if (list == 0u)
        return;
    while (EF_U32(r) != 0u) {
        build_default_path_9c980(p);
        strcat_9ca57(p, 0x0018f89cu);
        strcat_9ca57(p, EF_U32(r));
        strcat_9ca57(p, 0x0018f8a4u);
        EF_U32(r + 5u) = guest_callptr_eax_ret_x(g_resource_size_hook, p);
        if (EF_U32(r + 5u) == 0u)
            guest_callptr2_x(g_gui_error_hook, 0x0018f8acu, p);
        EF_U32(r + 9u) = tail_jump_c3f70(EF_U32(r + 5u));
        if (EF_U32(r + 9u) == 0u)
            guest_callptr1_x(g_gui_error_hook, 0x0018f8ccu);
        guest_callptr_eaxedx_ret_x(g_resource_load_hook, p, EF_U32(r + 9u));
        r += 0xdu;
        if (r == 0u)
            break;
    }
}

/* 0xde7d0, 147 bytes. Look up the hash of the name in the binary tree whose keys are at 0x426150 and child word pairs at 0x4270f0 (left/right by the sign of the key difference); return the node index when found, otherwise insert a new node numbered by the word at 0x15eea0 under the last visited node and return -1. The new node's key is not stored here. */
uint32_t tree_find_or_insert_de7d0(uint32_t text)
{
    uint32_t h = name_hash_ebfd0(text);
    uint32_t cur = 0u;
    uint32_t prev;
    int32_t diff = 1;
    uint32_t idx;
    g_shape_hashes[0] = h;
    do {
        prev = cur;
        cur = EF_U16(0x004270f0u + cur * 4u + (diff >= 0 ? 2u : 0u));
        diff = (int32_t)(h - EF_U32(0x00426150u + cur * 4u));
    } while (diff != 0);
    if (cur != 0u)
        return cur;
    idx = (uint32_t)(int32_t)g_shape_count;
    EF_U32(g_shape_names + idx * 4u) = (uint32_t)diff;
    EF_U16(0x004270f0u + idx * 4u) = 0u;
    EF_U16(0x004270f2u + idx * 4u) = 0u;
    diff = (int32_t)(h - EF_U32(0x00426150u + prev * 4u));
    EF_U16(0x004270f0u + prev * 4u + (diff >= 0 ? 2u : 0u)) = (uint16_t)idx;
    return 0xffffffffu;
}

/* 0xe3b7c, 158 bytes. Check a data file: open NAME, read a 2-byte header into 0x15f900 and a 4-byte length, and succeed (1) only when the length equals the file size (0xa7ae0) and the header word is nonzero. The handle is always closed. */
uint8_t check_data_file_e3b7c(uint32_t name)
{
    int32_t h = open_slot_a7900(name);
    uint32_t len;
    if (h == -1)
        return 0u;
    if (read_handle_a79d4((uint32_t)h, 2u, 0x0015f900u) != 2u) {
        close_handle_a7990((uint32_t)h);
        return 0u;
    }
    {
        uint32_t tmp = 0u;
        if (read_handle_a79d4((uint32_t)h, 4u, (uint32_t)(uintptr_t)&tmp) != 4u) {
            close_handle_a7990((uint32_t)h);
            return 0u;
        }
        len = tmp;
    }
    if (seek_end_a7ae0((uint32_t)h, 0u) != len) {
        close_handle_a7990((uint32_t)h);
        return 0u;
    }
    close_handle_a7990((uint32_t)h);
    return g_resource_entry_count != 0u ? 1u : 0u;
}

/* 0xe3cac, 396 bytes. Load a named resource into the cached list and fill the request record. */
void load_named_resource_e3cac(ef_addr32 p)
{
	uint8_t buf[0x90];
	ef_addr32 b = ef_guest_address(buf);
	ef_addr32 node, prev, blk;
	uint32_t r, len;
	if (EF_U8(p + 8u) != 0x21u && EF_U32(0x001590a4u) == 0u) {
		uint32_t sz = (uint32_t)EF_U16(0x001590a0u) * (uint32_t)EF_U16(0x001590a2u) + 5u;
		EF_U32(0x001590a4u) = arena_take_e29e8(sz);
		if (EF_U32(0x001590a4u) == 0u)
			return;
	}
	prev = 0;
	for (node = EF_U32(0x0015f90cu); node != 0; node = EF_U32(node)) {
		if (guest_strcmp(node + 6u, p + 8u) == 0u) {
			EF_U16(p + 6u) = 2;
			EF_U16(p + 4u) = EF_U16(node + 4u);
			return;
		}
		prev = node;
	}
	build_default_path_9c980(b);
	if (EF_U8(p + 8u) == 0x21u) {
		if (buf[0] != 0)
			strcat_9ca57(b, 0x0015f910u);
		strcat_9ca57(b, p + 9u);
		strcat_9ca57(b, 0x00190a54u);
	} else {
		if (buf[0] != 0)
			strcat_9ca57(b, 0x0015f920u);
		strcat_9ca57(b, p + 8u);
		strcat_9ca57(b, 0x00190a58u);
	}
	EF_U16(p + 6u) = 0;
	r = guest_callptr_eax_ret_x(g_resource_size_hook, b);
	if (r == 0u)
		guest_callptr2_x(g_gui_error_hook, 0x00190a60u, b);
	if (EF_U8(p + 8u) == 0x21u) {
		EF_U16(p + 4u) = (uint16_t)add_text_slot_cd754(b);
	} else {
		uint32_t id;
		EF_U16(p + 4u) = (uint16_t)take_pool_block_b3db0(r);
		id = lookup_id_b3f58((int16_t)(EF_S32(p + 2u) >> 16));
		guest_callptr_eaxedx_ret_x(g_resource_load_hook, b, id);
	}
	EF_U16(p + 6u) = 1;
	len = strlen_ds(p + 8u) + 7u;
	blk = arena_take_e29e8(len);
	EF_U32(blk) = 0;
	EF_U16(blk + 4u) = EF_U16(p + 4u);
	copy_string_9d749(blk + 6u, p + 8u);
	if (prev != 0)
		EF_U32(prev) = blk;
	else
		EF_U32(0x0015f90cu) = blk;
}

/* 0xea20c, 51 bytes. Hash the name TEXT (0xebfd0), place the hash in a 16-byte block (a callback address 0xea1e8 sits just below it on the stack) and run 0x10d9e3 on it with the object's fields at +0xc and +0x10. */
uint32_t hash_and_run_ea20c(ef_addr32 obj, ef_addr32 text)
{
    uint32_t block[4];
    block[0] = name_hash_ebfd0(text);
    return bsearch_10d9e3((uint32_t)(uintptr_t)block,
                          EF_U32(obj + 0x10u), EF_U32(obj + 0xcu),
                          0x10u, 0x000ea1e8u);
}

/* 0xebb58, 247 bytes. Start streaming KEY (EAX) into the stream object OBJ (EDX): look the key's record up (0xeb520) and seek it (0xeb698); for object types 0x524a and 0x4152 (dword +0x146 high half) allocate the buffer (size dword +0x14c, plus 0x10 for 0x524a) into +0x154 (reported with 0x191620 when one already exists), fill it (0xeba64), set the window +0x158/+0x15c and return 0x80000; for other types open the slot named at +4 (0xa7900), seek it (0xa7ab4), set the window to 0 .. record size and return the slot. Returns -1 for a missing object, record or slot. */
uint32_t start_stream_ebb58(uint32_t key, ef_addr32 obj)
{
    ef_addr32 rec;
    uint32_t pos;
    int32_t type;
    uint32_t size;
    uint32_t buf;
    uint32_t slot;
    if (obj == 0u)
        return 0xffffffffu;
    rec = lookup_name_entry_eb520(key, obj);
    if (rec == 0u)
        return 0xffffffffu;
    pos = EF_U32(rec + 4u);
    seek_record_eb698(pos, obj);
    type = (int32_t)EF_U32(obj + 0x146u) >> 16;
    if (type == 0x524a || type == 0x4152) {
        if (EF_U32(obj + 0x154u) != 0u)
            guest_callptr1_x(g_gui_error_hook, 0x00191620u);
        type = (int32_t)EF_U32(obj + 0x146u) >> 16;
        size = EF_U32(obj + 0x14cu);
        if (type == 0x524a)
            size += 0x10u;
        buf = alloc_block_checked_eb4a0(size);
        EF_U32(obj + 0x154u) = buf;
        (void)guest_fn_eba64_x(key, buf, obj);
        EF_U32(obj + 0x158u) = EF_U32(obj + 0x154u);
        EF_U32(obj + 0x15cu) = EF_U32(obj + 0x154u) + size;
        return 0x80000u;
    }
    slot = open_slot_a7900(obj + 4u);
    if (slot == 0xffffffffu)
        return slot;
    (void)seek_start_a7ab4(slot, pos);
    EF_U32(obj + 0x158u) = 0u;
    EF_U32(obj + 0x15cu) = EF_U32(rec + 8u);
    return slot;
}

/* 0xebc50, 133 bytes. Read count bytes into dst from the archive context ctx (position +0x158, end +0x15c): the part beyond the end is filled with 0xff; with bit 19 of flags the data is copied from memory (0xdc832), otherwise read from the handle in flags (0xa79d4). Returns the number of bytes read (0 without a context). */
uint32_t read_archive_ebc50(uint32_t dst, uint32_t count, uint32_t flags, uint32_t ctx)
{
    uint32_t remaining;
    if (ctx == 0u)
        return 0u;
    remaining = EF_U32(ctx + 0x15cu) - EF_U32(ctx + 0x158u);
    if ((int32_t)count > (int32_t)remaining) {
        fill_bytes_b3fb0(dst + remaining, 0xffu, count - remaining);
        count = remaining;
    }
    if ((flags >> 16) & 8u) {
        memcpy_dc832(dst, EF_U32(ctx + 0x158u), count);
        EF_U32(ctx + 0x158u) = EF_U32(ctx + 0x158u) + count;
        return count;
    }
    EF_U32(ctx + 0x158u) = EF_U32(ctx + 0x158u) + count;
    return read_handle_a79d4(flags, count, dst);
}

/* 0xb3b90, 114 bytes. Return a resource's payload length. JR includes its
 * sixteen-byte wrapper; RA stores the payload length at header offset four.
 * Other files use their actual length. The original ignores a short read. */
uint32_t read_file_payload_size_b3b90(ef_addr32 name)
{
    int32_t handle = open_slot_a7900(name);
    uint32_t size = 0;

    if (handle == -1)
        return 0;
    EF_U16(0x0041f360u) = 0;
    (void)read_handle_a79d4((uint32_t)handle, 8u, 0x0041f360u);
    if (EF_U16(0x0041f360u) == 0x524au)
        size = EF_U32(0x0041f364u) + 16u;
    else if (EF_U16(0x0041f360u) == 0x4152u)
        size = EF_U32(0x0041f364u);
    else
        size = seek_end_a7ae0((uint32_t)handle, 0);
    close_handle_a7990((uint32_t)handle);
    return size;
}

/* 0xb3d00, 96 bytes. Write a whole file; abort when it cannot be created or written. */
uint8_t write_whole_file_b3d00(ef_addr32 name, uint32_t buffer, uint32_t count)
{
    uint32_t handle = (uint32_t)open_slot_a7948(name);

    if (handle != 0xffffffffu) {
        if (write_handle_a7a1c(handle, count, buffer) == count) {
            close_handle_a7990(handle);
            return 0;
        }
        close_handle_a7990(handle);
        guest_fatal_arg(0x0018e734u, name);
    }
    guest_fatal_arg(0x0018e748u, name);
    return 0;
}

/* 0xe3c20, 63 bytes. Take the next 36-byte record of the 1000-record pool. */
ef_addr32 next_pool_record_e3c20(void)
{
    uint32_t index = EF_U32(0x0015f938u);
    ef_addr32 record = 0x00429230u + index * 36u;

    EF_U32(0x0015f938u) = index + 1u;
    if ((int32_t)(index + 1u) >= 0x3e8)
        ui_report_missing_record(0x00190a20u);
    return record;
}

/* 0xe3fbc, 61 bytes. Translate a value and append the non-zero result to the 32-entry list. */
void append_translated_e3fbc(uint32_t value)
{
    uint32_t input = value;
    uint32_t result = parse_decimal_1092b0(ef_guest_address(&input));

    if (result != 0) {
        uint32_t count = EF_U32(0x0015f93cu) + 1u;

        EF_U8(0x00431ecfu + count) = (uint8_t)result;
        EF_U32(0x0015f93cu) = count;
        if ((int32_t)count >= 0x20)
            ui_report_missing_record(0x00190ab8u);
    }
}

/* 0x9cb20, 78 bytes. Try the two open archives, then fall back to 0xb3b90. */
uint32_t find_in_archives_9cb20(uint32_t key)
{
    uint32_t r;
    if (g_archive_first != 0 && (g_archive_enable_bits & 1u)) {
        r = guest_fn_eb9f8(key, g_archive_first);
        if (r != 0)
            return r;
    }
    if (g_archive_second != 0 && (g_archive_enable_bits & 2u)) {
        r = guest_fn_eb9f8(key, g_archive_second);
        if (r != 0)
            return r;
    }
    return guest_fn_b3b90(key);
}

/* 0x9cb70, 84 bytes. As 0x9cb20 with 0xeba4c and 0xa7b3c; -1 becomes 0. */
uint32_t lookup_in_archives_9cb70(uint32_t key)
{
    uint32_t r;
    if (g_archive_first != 0 && (g_archive_enable_bits & 1u)) {
        r = lookup_field_eba4c(key, g_archive_first);
        if (r != 0)
            return r;
    }
    if (g_archive_second != 0 && (g_archive_enable_bits & 2u)) {
        r = lookup_field_eba4c(key, g_archive_second);
        if (r != 0)
            return r;
    }
    r = guest_fn_a7b3c(key);
    return r == 0xffffffffu ? 0 : r;
}

/* 0x9ce84, 98 bytes. Dispatch a close request by flag bits 0x10000/0x20000/0x40000. */
void close_request_9ce84(uint32_t flags)
{
    uint32_t rest = flags & 0xfffcffffu;
    if (flags & 0x30000u) {
        if (flags & 0x10000u)
            release_or_forward_ebcd8(rest, g_archive_first);
        else
            release_or_forward_ebcd8(rest, g_archive_second);
        return;
    }
    if (flags & 0x40000u) {
        guest_fn_c3f80(g_unpacked_resource);
        g_unpacked_resource = 0;
        return;
    }
    close_handle_a7990(flags);
}
