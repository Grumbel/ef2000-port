/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Read-only DID index adapter for the native startup probe. The host checks
 * disk bounds before the recovered lookup sees any guest addresses. */
#define _POSIX_C_SOURCE 200809L
#include "decomp_files.h"
#include "decomp_image.h"
#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/archive_context.h"

#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include "windows/posix_windows.h"
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

/* Private guest frames below the startup probe's stack. The directory
 * needs at most 65535 name bytes, 510 terminators, 510 pointers and
 * 16384 12-byte entries. No pointers survive a lookup. */
enum {
    CONTEXT = EF_DECOMP_DID_BASE,
    LOOKUP_FRAME = CONTEXT + 0x160,
    PATH_BUFFER = LOOKUP_FRAME + 0x130,
    NAME_POINTERS = PATH_BUFFER + 0x90,
    NAME_DATA = NAME_POINTERS + 510 * 4,
    INDEX = NAME_DATA + 0x10200
};
_Static_assert(INDEX + 16384 * 12 <= EF_DECOMP_RAM_SIZE - 0x2000,
               "DID directory overlaps startup frames");

ef_addr32 ef_decomp_archive_frame(void)
{
    return LOOKUP_FRAME;
}

static uint32_t le32(const uint8_t *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int load_directory(int fd)
{
    struct stat st;
    uint8_t header[8];
    uint32_t start, count, dirs, exts, bytes, cursor = 0, dest = NAME_DATA;
    uint8_t *names;
    int valid = 0;
    ef_archive_context *archive = ef_guest_memory_ptr(CONTEXT);
    ef_archive_entry *entries = ef_guest_memory_ptr(INDEX);

    if (fstat(fd, &st) || pread(fd, header, 4, 0) != 4)
        return 0;
    start = le32(header);
    if (start < 8 || pread(fd, header, 8, start) != 8)
        return 0;
    count = header[0] | header[1] << 8;
    dirs = header[2] | header[3] << 8;
    exts = header[4] | header[5] << 8;
    bytes = header[6] | header[7] << 8;
    if (!count || count > 16384 || dirs > 255 || exts > 255 ||
        (uint64_t)start + 8 + bytes + count * 12 != (uint64_t)st.st_size)
        return 0;

    names = malloc(bytes + 1);
    if (!names)
        return 0;
    if (pread(fd, names, bytes, (off_t)start + 8) != (ssize_t)bytes)
        goto done;
    for (uint32_t i = 0; i < dirs + exts; ++i) {
        uint32_t length;
        if (cursor >= bytes)
            goto done;
        length = names[cursor++];
        if (!length || length > bytes - cursor || memchr(names + cursor, 0, length))
            goto done;
        EF_U32(NAME_POINTERS + i * 4) = dest;
        memcpy(ef_guest_memory_ptr(dest), names + cursor, length);
        EF_U8(dest + length) = 0;
        cursor += length;
        dest += length + 1;
    }
    if (cursor != bytes ||
        pread(fd, ef_guest_memory_ptr(INDEX), count * 12, (off_t)start + 8 + bytes) != (ssize_t)(count * 12))
        goto done;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t offset = entries[i].position;
        if ((i && entries[i - 1].hash >= entries[i].hash) ||
            offset < 4 || offset > start || entries[i].size > start - offset)
            goto done;
    }
    archive->prefix_length = 0;
    archive->entry_count = count;
    archive->directory_count = dirs;
    archive->extension_count = exts;
    archive->directories = NAME_POINTERS;
    archive->extensions = NAME_POINTERS + dirs * 4;
    archive->entries = INDEX;
    valid = 1;
done:
    free(names);
    return valid;
}

/* Return a private copy so reads and relative seeks cannot cross into the
 * next member. Title bitmaps exceed a single 16-bit stream read. */
uint8_t *ef_decomp_did_member(int fd, const char *path, uint32_t *size)
{
    uint32_t entry, length;
    const ef_archive_entry *member;
    uint8_t *data;
    for (;;) {
        while (*path == '/' || *path == '\\')
            ++path;
        if (path[0] != '.' || (path[1] != '/' && path[1] != '\\'))
            break;
        ++path;
    }
    length = strlen(path);
    if (!length || length >= 0x90 || strstr(path, "..") || strchr(path, ':') ||
        !load_directory(fd))
        return NULL;
    for (uint32_t i = 0; i <= length; ++i)
        EF_U8(PATH_BUFFER + i) = path[i] == '/' ? '\\' : (uint8_t)path[i];
    entry = lookup_name_entry_eb520(PATH_BUFFER, CONTEXT);
    if (!entry)
        return NULL;
    member = ef_guest_memory_ptr(entry);
    length = member->size;
    if (!length || length > EF_DECOMP_RAM_SIZE)
        return NULL;
    data = malloc(length);
    if (!data || pread(fd, data, length, member->position) != (ssize_t)length) {
        free(data);
        return NULL;
    }
    *size = length;
    return data;
}
