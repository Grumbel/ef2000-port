/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Read-only host bindings for the original game's five file-handle slots.
 * DOS paths are resolved under an explicit data root; guest pointers never
 * become native pointers, and no original game asset can be modified here.
 * Files the game writes live in an in-memory overlay for the session, and
 * in a separate saves directory when the caller names one. */

#define _POSIX_C_SOURCE 200809L

#include "decomp_files.h"
#include "decomp_image.h"
#include "ef_abi.h"
#include "ef_mem.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#if defined(_WIN32)
#include "windows/posix_windows.h"
#else
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

enum { MAX_DOS_PATH = 512, FILE_SLOTS = 5, OVERLAY_FILES = 32 };

/* An in-memory file that shadows the data directory. */
typedef struct overlay_file {
    char name[MAX_DOS_PATH];
    uint8_t *data;
    size_t size;
} overlay_file;

static int root_fd = -1;
static FILE *streams[FILE_SLOTS];
/* An archive member open in a slot is read from memory, without a stream. */
static uint8_t *members[FILE_SLOTS];
static uint32_t member_sizes[FILE_SLOTS], member_positions[FILE_SLOTS];
static char write_names[FILE_SLOTS][MAX_DOS_PATH];
static int archives_enabled;
static overlay_file overlay[OVERLAY_FILES];
static char saves_path[PATH_MAX];
static ef_decomp_save_filter saves_filter;
static int saves_warned;

void ef_decomp_files_enable_archives(void)
{
    archives_enabled = 1;
}

static int overlay_store(const char *name, const void *data, size_t size);
static void save_file(const char *key, const void *data, size_t size);

/* When the game closes a write stream, its contents are kept. A run that
 * stops in the middle of a write discards them, so that a partial file
 * never replaces a good one. */
static void close_stream(unsigned int index, int keep)
{
    if (streams[index] && write_names[index][0] && keep) {
        FILE *stream = streams[index];
        long size;
        uint8_t *data = NULL;
        if (fflush(stream) == 0 && fseek(stream, 0, SEEK_END) == 0 &&
            (size = ftell(stream)) >= 0 && fseek(stream, 0, SEEK_SET) == 0 &&
            (size == 0 || (data = (uint8_t *)malloc((size_t)size)) != NULL) &&
            fread(data, 1, (size_t)size, stream) == (size_t)size) {
            (void)overlay_store(write_names[index], data, (size_t)size);
            save_file(write_names[index], data, (size_t)size);
        }
        free(data);
    }
    write_names[index][0] = 0;
    if (streams[index])
        fclose(streams[index]);
    streams[index] = NULL;
    free(members[index]);
    members[index] = NULL;
}

static void invalid_file_service(const char *name)
{
    fprintf(stderr, "ef2000-decomp: unexpected guest file service: %s\n", name);
    abort();
}

void ef_decomp_files_end(void)
{
    unsigned int index;
    for (index = 0; index < FILE_SLOTS; index++)
        close_stream(index, 0);
    archives_enabled = 0;
    if (root_fd >= 0)
        close(root_fd);
    root_fd = -1;
}

int ef_decomp_files_begin(const char *directory)
{
    ef_decomp_files_end();
    if (!directory)
        return 0;
    root_fd = open(directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    return root_fd >= 0 ? 0 : -1;
}

int ef_decomp_files_enabled(void)
{
    return root_fd >= 0;
}

static int ascii_same_name(const char *a, const char *b)
{
    while (*a && *b) {
        unsigned char x = (unsigned char)*a++;
        unsigned char y = (unsigned char)*b++;
        if (x >= 'A' && x <= 'Z') x = (unsigned char)(x + 32);
        if (y >= 'A' && y <= 'Z') y = (unsigned char)(y + 32);
        if (x != y) return 0;
    }
    return *a == *b;
}

/* DOS names are case-insensitive; prefer the exact name if present. */
static int open_component(int directory, const char *name, int last)
{
    const int flags = O_RDONLY | O_CLOEXEC | O_NOFOLLOW |
                      (last ? O_NONBLOCK : O_DIRECTORY);
    int result = openat(directory, name, flags);
#if !defined(_WIN32) /* where opening a file ignores case already */
    DIR *entries;
    struct dirent *entry;
    if (result >= 0)
        return result;

    /* dup() shares the directory read cursor; readdir() must not advance
     * our root's cursor and make later case-folded opens mysteriously fail. */
    entries = fdopendir(openat(directory, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    if (!entries)
        return -1;
    while ((entry = readdir(entries)) != NULL) {
        if (ascii_same_name(name, entry->d_name)) {
            result = openat(directory, entry->d_name, flags);
            break;
        }
    }
    closedir(entries);
#endif
    return result;
}

/* The overlay key: no drive prefix or leading separators, backslashes. */
static const char *overlay_key(const char *path, char *key)
{
    size_t i;
    if (isalpha((unsigned char)path[0]) && path[1] == ':')
        path += 2;
    while (*path == '/' || *path == '\\')
        path++;
    for (i = 0; path[i] && i < MAX_DOS_PATH - 1; i++)
        key[i] = path[i] == '/' ? '\\' : path[i];
    key[i] = 0;
    return path[i] ? NULL : key;
}

static overlay_file *overlay_find(const char *key)
{
    unsigned int i;
    for (i = 0; i < OVERLAY_FILES; i++)
        if (overlay[i].name[0] && ascii_same_name(overlay[i].name, key))
            return &overlay[i];
    return NULL;
}

static int overlay_store(const char *name, const void *data, size_t size)
{
    char key[MAX_DOS_PATH];
    overlay_file *file;
    uint8_t *copy = NULL;
    unsigned int i;
    if (!overlay_key(name, key) || !key[0])
        return -1;
    if (size && !(copy = (uint8_t *)malloc(size)))
        return -1;
    if (size)
        memcpy(copy, data, size);
    if (!(file = overlay_find(key))) {
        for (i = 0; i < OVERLAY_FILES && overlay[i].name[0]; i++) {}
        if (i == OVERLAY_FILES) {
            free(copy);
            return -1;
        }
        file = &overlay[i];
        strcpy(file->name, key);
    }
    free(file->data);
    file->data = copy;
    file->size = size;
    return 0;
}

int ef_decomp_files_override(const char *name, const void *data, size_t size)
{
    unsigned int i;
    if (name)
        return overlay_store(name, data, size);
    for (i = 0; i < OVERLAY_FILES; i++) {
        free(overlay[i].data);
        overlay[i].data = NULL;
        overlay[i].size = 0;
        overlay[i].name[0] = 0;
    }
    return 0;
}

/* A file from the overlay: each open gets its own unlinked temporary
 * copy, so seeks on one handle never move another. */
static int open_override(const char *path)
{
    char key[MAX_DOS_PATH];
    const overlay_file *file;
    FILE *copy;
    int fd;
    if (!overlay_key(path, key) || !(file = overlay_find(key)))
        return -2;
    if (!(copy = tmpfile()))
        return -1;
    if ((file->size && fwrite(file->data, 1, file->size, copy) != file->size) ||
        fflush(copy) != 0 || (fd = dup(fileno(copy))) < 0) {
        fclose(copy);
        return -1;
    }
    fclose(copy);
    if (lseek(fd, 0, SEEK_SET) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

/* Skip a DOS drive prefix, but never permit '..', alternate streams or
 * symlinks to escape the explicitly selected directory. */
static int open_under(int root, const char *path)
{
    const char *cursor = path;
    int directory, result = -1;
    if (isalpha((unsigned char)cursor[0]) && cursor[1] == ':')
        cursor += 2;
    directory = openat(root, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (directory < 0)
        return -1;

    for (;;) {
        char name[256];
        size_t length = 0;
        int last, next;
        while (*cursor == '/' || *cursor == '\\')
            cursor++;
        if (*cursor == 0)
            break;
        while (cursor[length] && cursor[length] != '/' &&
               cursor[length] != '\\') {
            unsigned char c = (unsigned char)cursor[length];
            if (c < 32 || c == ':' || length >= sizeof(name) - 1)
                goto finish;
            length++;
        }
        memcpy(name, cursor, length);
        name[length] = 0;
        if (strcmp(name, "..") == 0)
            goto finish;
        cursor += length;
        if (strcmp(name, ".") == 0)
            continue;
        last = 1;
        for (const char *p = cursor; *p; p++)
            if (*p != '/' && *p != '\\') { last = 0; break; }
        next = open_component(directory, name, last);
        if (next < 0)
            goto finish;
        close(directory);
        directory = next;
        if (last) {
            struct stat st;
            if (fstat(directory, &st) == 0 && S_ISREG(st.st_mode)) {
                result = directory;
                directory = -1;
            }
            break;
        }
    }
finish:
    if (directory >= 0)
        close(directory);
    return result;
}

/* "a\\b" or "a/b": copy the next component; 0 at the end, -1 if invalid. */
static int next_component(const char **path, char *name, size_t capacity)
{
    size_t length = 0;
    while (**path == '\\' || **path == '/')
        ++*path;
    for (; **path && **path != '\\' && **path != '/'; ++*path) {
        unsigned char c = (unsigned char)**path;
        if (c < 32 || c == ':' || length + 1 >= capacity)
            return -1;
        name[length++] = (char)c;
    }
    name[length] = 0;
    if (strcmp(name, "..") == 0 || strcmp(name, ".") == 0)
        return -1;
    return length != 0;
}

/* The spelling already used in DIRECTORY, else upper case as on DOS. */
static void stored_name(int directory, char *name)
{
    DIR *entries = fdopendir(openat(directory, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    struct dirent *entry;
    int found = 0;
    while (entries && !found && (entry = readdir(entries)) != NULL)
        if (ascii_same_name(name, entry->d_name)) {
            strcpy(name, entry->d_name);
            found = 1;
        }
    if (entries)
        closedir(entries);
    for (; !found && *name; name++)
        if (*name >= 'a' && *name <= 'z')
            *name = (char)(*name - 32);
}

/* Open the saves directory, creating it and its parents if asked. */
static int open_saves(int create)
{
    const int flags = O_RDONLY | O_DIRECTORY | O_CLOEXEC;
    char path[PATH_MAX];
    char *slash;
    int fd;
    if (!saves_path[0]) {
        errno = ENOENT;
        return -1;
    }
    fd = open(saves_path, flags);
    if (fd >= 0 || errno != ENOENT || !create)
        return fd;
    strcpy(path, saves_path);
    for (slash = path + 1; (slash = strchr(slash, '/')) != NULL; slash++) {
        *slash = 0;
        if (mkdir(path, 0700) != 0 && errno != EEXIST)
            return -1;
        *slash = '/';
    }
    if (mkdir(path, 0700) != 0 && errno != EEXIST)
        return -1;
    return open(path, flags);
}

/* Replace the file in one step: a full disk or a crash leaves the old one. */
static int replace_file(int directory, const char *name, const void *data, size_t size)
{
    static const char temporary[] = ".ef2000-save.tmp";
    const uint8_t *bytes = (const uint8_t *)data;
    size_t written = 0;
    int failed, error;
    int fd = openat(directory, temporary,
                    O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd < 0)
        return -1;
    while (written < size) {
        ssize_t n = write(fd, bytes + written, size - written);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;
        written += (size_t)n;
    }
    failed = written != size || fsync(fd) != 0;
    error = errno;
    if (close(fd) != 0 && !failed) {
        failed = 1;
        error = errno;
    }
    if (!failed && renameat(directory, temporary, directory, name) == 0)
        return 0;
    if (!failed)
        error = errno;
    unlinkat(directory, temporary, 0);
    errno = error;
    return -1;
}

static int write_save(const char *key, const void *data, size_t size)
{
    char name[NAME_MAX + 1], next[NAME_MAX + 1];
    int more, result = -1, directory = open_saves(1);
    if (directory < 0)
        return -1;
    errno = EINVAL;
    if (next_component(&key, name, sizeof(name)) != 1) {
        close(directory);
        return -1;
    }
    while ((more = next_component(&key, next, sizeof(next))) == 1) {
        int child;
        stored_name(directory, name);
        if (mkdirat(directory, name, 0700) != 0 && errno != EEXIST)
            break;
        child = openat(directory, name, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
        if (child < 0)
            break;
        close(directory);
        directory = child;
        strcpy(name, next);
    }
    if (more == 0) {
        stored_name(directory, name);
        result = replace_file(directory, name, data, size);
    } else if (more < 0) {
        errno = EINVAL;
    }
    more = errno;
    close(directory);
    errno = more;
    return result;
}

static void save_file(const char *key, const void *data, size_t size)
{
    void *replacement = NULL;
    if (!saves_path[0])
        return;
    if (saves_filter)
        replacement = saves_filter(key, data, &size);
    if (write_save(key, replacement ? replacement : data, size) != 0 && !saves_warned) {
        fprintf(stderr, "ef2000-decomp: cannot save %s in %s: %s "
                "(kept only until the game ends)\n", key, saves_path, strerror(errno));
        saves_warned = 1;
    }
    free(replacement);
}

int ef_decomp_files_saves(const char *directory, ef_decomp_save_filter filter)
{
    saves_path[0] = 0;
    saves_filter = NULL;
    saves_warned = 0;
    if (!directory)
        return 0;
    if (!directory[0] || strlen(directory) >= sizeof(saves_path))
        return -1;
    strcpy(saves_path, directory);
    saves_filter = filter;
    return 0;
}

/* One directory listing, kept from find-first until the next one. */
enum { MAX_FOUND = 512, DTA_ATTRIBUTE = 0x15, DTA_TIME = 0x16, DTA_DATE = 0x18,
       DTA_SIZE = 0x1a, DTA_NAME = 0x1e };
static struct found_file {
    char name[13];
    uint8_t attribute;
    uint32_t size;
    time_t modified;
} found[MAX_FOUND];
static int found_count;

/* "NAME.EXT" as eleven upper-case, blank-padded characters; a '*' fills its
 * field with '?'. Returns 0 for names that are not 8.3. */
static int short_name(const char *name, int wildcards, char *out)
{
    int position = 0, end = 8;
    memset(out, ' ', 11);
    for (; *name; name++) {
        unsigned char c = (unsigned char)*name;
        if (c == '.') {
            if (end != 8 || position == 0)
                return 0;
            position = 8;
            end = 11;
        } else if (c == '*' && wildcards) {
            while (position < end)
                out[position++] = '?';
        } else {
            if (c <= ' ' || c >= 127 || position >= end || (c == '?' && !wildcards))
                return 0;
            out[position++] = (char)toupper(c);
        }
    }
    return position != 0;
}

static void add_found(const char *name, const char *pattern, uint8_t attribute,
                      uint32_t size, time_t modified)
{
    char fields[11];
    struct found_file *file;
    int i;
    if (!short_name(name, 0, fields))
        return;
    for (i = 0; i < 11; i++)
        if (pattern[i] != '?' && pattern[i] != fields[i])
            return;
    for (i = 0; i < found_count; i++)
        if (ascii_same_name(found[i].name, name))
            return;
    if (found_count == MAX_FOUND)
        return;
    file = &found[found_count++];
    for (i = 0; name[i]; i++)
        file->name[i] = (char)toupper((unsigned char)name[i]);
    file->name[i] = 0;
    file->attribute = attribute;
    file->size = size;
    file->modified = modified;
}

/* Add the matches in the directory PATH under ROOT; -1 if it is missing. */
static int find_under(int root, const char *path, const char *pattern, unsigned int attributes)
{
    const int flags = O_RDONLY | O_DIRECTORY | O_CLOEXEC;
    char name[NAME_MAX + 1];
    int more, directory = openat(root, ".", flags);
    DIR *entries;
    struct dirent *entry;
    while (directory >= 0 && (more = next_component(&path, name, sizeof(name))) != 0) {
        int next = more > 0 ? open_component(directory, name, 0) : -1;
        close(directory);
        directory = next;
    }
    if (directory < 0)
        return -1;
    if (!(entries = fdopendir(directory))) {
        close(directory);
        return -1;
    }
    while ((entry = readdir(entries)) != NULL) {
        struct stat st;
        if (fstatat(directory, entry->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0)
            continue;
        if (S_ISREG(st.st_mode))
            add_found(entry->d_name, pattern, 0x20u, (uint32_t)st.st_size, st.st_mtime);
        else if (S_ISDIR(st.st_mode) && (attributes & 0x10u))
            add_found(entry->d_name, pattern, 0x10u, 0, st.st_mtime);
    }
    closedir(entries);
    return 0;
}

static int compare_found(const void *a, const void *b)
{
    return strcmp(((const struct found_file *)a)->name, ((const struct found_file *)b)->name);
}

int ef_decomp_files_find_first(const char *pattern, unsigned int attributes)
{
    char key[MAX_DOS_PATH], fields[11];
    char *separator, *mask = key;
    const char *directory = "";
    size_t length;
    unsigned int i;
    int saves, exists;

    found_count = 0;
    if (root_fd < 0 || !overlay_key(pattern, key))
        return -1;
    while (strncmp(mask, ".\\", 2) == 0)
        mask += 2;
    if ((separator = strrchr(mask, '\\')) != NULL) {
        *separator = 0;
        directory = mask;
        mask = separator + 1;
    }
    if (!short_name(mask, 1, fields))
        return 0;
    /* The order in which files are opened: session, saves, original data. */
    length = strlen(directory);
    for (i = 0; i < OVERLAY_FILES; i++) {
        const char *last = strrchr(overlay[i].name, '\\');
        char parent[MAX_DOS_PATH];
        if (!overlay[i].name[0] || (last ? (size_t)(last - overlay[i].name) : 0u) != length)
            continue;
        memcpy(parent, overlay[i].name, length);
        parent[length] = 0;
        if (ascii_same_name(parent, directory))
            add_found(last ? last + 1 : overlay[i].name, fields, 0x20u,
                      (uint32_t)overlay[i].size, time(NULL));
    }
    exists = found_count > 0;
    if ((saves = open_saves(0)) >= 0) {
        exists |= find_under(saves, directory, fields, attributes) == 0;
        close(saves);
    }
    exists |= find_under(root_fd, directory, fields, attributes) == 0;
    qsort(found, (size_t)found_count, sizeof(found[0]), compare_found);
    return exists ? found_count : -1;
}

int ef_decomp_files_find_entry(int index, uint8_t *dta)
{
    const struct found_file *file;
    struct tm local = { 0 };
    uint16_t stamp;
    if (index < 0 || index >= found_count)
        return -1;
    file = &found[index];
    dta[DTA_ATTRIBUTE] = file->attribute;
    (void)localtime_r(&file->modified, &local);
    stamp = (uint16_t)(local.tm_hour << 11 | local.tm_min << 5 | local.tm_sec / 2);
    memcpy(dta + DTA_TIME, &stamp, sizeof(stamp));
    stamp = (uint16_t)((local.tm_year < 80 ? 0 : local.tm_year - 80) << 9 |
                       (local.tm_mon + 1) << 5 | local.tm_mday);
    memcpy(dta + DTA_DATE, &stamp, sizeof(stamp));
    memcpy(dta + DTA_SIZE, &file->size, sizeof(file->size));
    memset(dta + DTA_NAME, 0, sizeof(file->name));
    strcpy((char *)dta + DTA_NAME, file->name);
    return 0;
}

/* This session's files first, then earlier saves, then the original data. */
static int open_dos_path(const char *path)
{
    int saves, result = open_override(path);
    if (result != -2)
        return result;
    if ((saves = open_saves(0)) >= 0) {
        result = open_under(saves, path);
        close(saves);
        if (result >= 0)
            return result;
    }
    return open_under(root_fd, path);
}

/* Keep loose files as overrides in the native data directory. */
static uint8_t *archive_member(const char *path, uint32_t *size)
{
    static const char *const archives[] = { "DID1ST.DAT", "DID.DAT" };
    if (!archives_enabled)
        return NULL;
    for (unsigned i = 0; i < sizeof(archives) / sizeof(archives[0]); ++i) {
        int fd = open_dos_path(archives[i]);
        if (fd >= 0) {
            uint8_t *data = ef_decomp_did_member(fd, path, size);
            close(fd);
            if (data)
                return data;
        }
    }
    return NULL;
}

static int free_slot(void)
{
    int i;
    for (i = 0; i < FILE_SLOTS && (streams[i] || members[i]); i++) {}
    return i;
}

/* The stream of an open slot, NULL for an archive member. */
static FILE *get_stream(uint32_t id)
{
    if (id == 0 || id > FILE_SLOTS || (!streams[id - 1] && !members[id - 1]))
        invalid_file_service("unknown stream handle");
    return streams[id - 1];
}

/* Both reads require the exact measured length. Manifests must be
 * plain text, while clump entries retain their original packed bytes. */
static int read_exact(uint32_t name, uint32_t dest, uint32_t length, int packed)
{
    const char *path;
    void *data;
    uint8_t header[2];
    size_t read_total = 0;
    size_t header_length = length < sizeof(header) ? length : sizeof(header);
    struct stat st;
    int fd, result = -1;
    if (root_fd < 0 || !(data = ef_decomp_memory_span(dest, length)))
        invalid_file_service("invalid resource read bounds");
    path = ef_decomp_memory_string(name, MAX_DOS_PATH);
    if (!path)
        invalid_file_service("invalid resource path");
    fd = open_dos_path(path);
    if (fd < 0) {
        uint32_t bytes;
        uint8_t *member = archive_member(path, &bytes);
        if (!member)
            return 0;
        if (bytes == length && (packed || bytes < 2 ||
            (memcmp(member, "JR", 2) && memcmp(member, "RA", 2)))) {
            memcpy(data, member, length);
            result = 1;
        }
        free(member);
        return result;
    }
    if (fstat(fd, &st) != 0 || st.st_size != (off_t)length ||
        pread(fd, header, header_length, 0) != (ssize_t)header_length ||
        (!packed && header_length == 2 && header[0] == 'J' && header[1] == 'R') ||
        (!packed && header_length == 2 && header[0] == 'R' && header[1] == 'A'))
        goto done;
    while (read_total < length) {
        ssize_t n = pread(fd, (uint8_t *)data + read_total, length - read_total,
                          (off_t)read_total);
        if (n <= 0)
            goto done;
        read_total += (size_t)n;
    }
    result = 1;
done:
    close(fd);
    return result;
}

int ef_decomp_files_read_plain(uint32_t name, uint32_t dest, uint32_t length)
{
    return read_exact(name, dest, length, 0);
}

int ef_decomp_files_read_raw(uint32_t name, uint32_t dest, uint32_t length)
{
    return read_exact(name, dest, length, 1);
}

/* 0xbc36a: Watcom fopen wrapper, EAX pathname and EDX mode. Reads use
 * 'rb' (at the game's read-mode constant 0x18d52c). The data directory is
 * read-only: 'wb' (0x18d530: EF2000.CFG on quit, the custom mission
 * files, campaigns, high scores) writes to an anonymous temporary file whose
 * contents go to the session overlay and the saves directory on close, and
 * any other write mode fails like a write-protected DOS disk. */
uint32_t guest_fn_bc36a_w(uint32_t name, uint32_t mode)
{
    const char *dos_path, *access;
    int fd, i;
    FILE *stream;
    if (root_fd >= 0 && mode != 0x0018d52cu) {
        access = ef_decomp_memory_string(mode, 8u);
        if (!access || !ef_decomp_memory_string(name, MAX_DOS_PATH))
            invalid_file_service("invalid DOS filename or open mode");
        if (mode == 0x0018d530u && strcmp(access, "wb") == 0) {
            i = free_slot();
            if (i == FILE_SLOTS || !overlay_key(ef_decomp_memory_string(name, MAX_DOS_PATH), write_names[i]) ||
                !(streams[i] = tmpfile())) {
                if (i < FILE_SLOTS)
                    write_names[i][0] = 0;
                return 0;
            }
            return (uint32_t)i + 1u;
        }
        if (strchr("wa", access[0]) || strchr(access, '+'))
            return 0;
    }
    if (root_fd < 0 || mode != 0x0018d52cu)
        invalid_file_service("open without read-only data root");
    access = (const char *)ef_decomp_memory_span(mode, 3u);
    dos_path = ef_decomp_memory_string(name, MAX_DOS_PATH);
    if (!access || memcmp(access, "rb", 3) != 0 || !dos_path)
        invalid_file_service("invalid DOS filename or open mode");

    i = free_slot();
    if (i == FILE_SLOTS)
        return 0;
    fd = open_dos_path(dos_path);
    if (fd < 0) {
        members[i] = archive_member(dos_path, &member_sizes[i]);
        member_positions[i] = 0;
        return members[i] ? (uint32_t)i + 1u : 0u;
    }
    stream = fdopen(fd, "rb");
    if (!stream) {
        close(fd);
        return 0;
    }
    streams[i] = stream;
    return (uint32_t)i + 1u;
}

uint32_t guest_fn_f1d90(uint32_t dest, uint32_t size, uint32_t count, uint32_t stream)
{
    FILE *input = get_stream(stream);
    void *buffer;
    size_t bytes;
    if (size && count > SIZE_MAX / size)
        invalid_file_service("read multiplication overflow");
    bytes = (size_t)size * count;
    buffer = ef_decomp_memory_span(dest, bytes);
    if (!buffer)
        invalid_file_service("read outside guest memory");
    if (!input) {
        uint32_t rest = member_sizes[stream - 1] - member_positions[stream - 1];
        if (bytes > rest)
            bytes = rest;
        memcpy(buffer, members[stream - 1] + member_positions[stream - 1], bytes);
        member_positions[stream - 1] += (uint32_t)bytes;
        return size ? (uint32_t)(bytes / size) : 0u;
    }
    return (uint32_t)fread(buffer, size, count, input);
}

/* 0xf1f5a: Watcom fwrite (EAX source, EDX size, EBX count, ECX stream).
 * Only the overlay 'wb' streams above are ever writable. */
uint32_t guest_fn_f1f5a(uint32_t source, uint32_t size, uint32_t count, uint32_t stream)
{
    FILE *output = get_stream(stream);
    const void *buffer;
    size_t bytes;
    if (size && count > SIZE_MAX / size)
        invalid_file_service("write multiplication overflow");
    bytes = (size_t)size * count;
    buffer = ef_decomp_memory_span(source, bytes);
    if (!buffer)
        invalid_file_service("write outside guest memory");
    if (!output)
        return 0;
    return (uint32_t)fwrite(buffer, size, count, output);
}

/* 0xa7a64's EAX/EDX/EBX arguments are seek offset, origin, handle. */
uint32_t guest_fn_a7a64_r(uint32_t offset, uint32_t origin, uint32_t handle)
{
    FILE *input;
    long position;
    uint32_t stream;
    /* a7a64 takes a game handle (100..104), not its backing stream ID. */
    if (handle < 100u || handle >= 100u + FILE_SLOTS ||
        EF_U32(0x001371a4u + (handle - 100u) * 4u) == 0)
        invalid_file_service("seek outside game file slots");
    stream = EF_U32(0x001371a4u + (handle - 100u) * 4u);
    input = get_stream(stream);
    if (!input) {
        int64_t target = (int32_t)offset;
        if (origin == SEEK_CUR)
            target += member_positions[stream - 1];
        else if (origin == SEEK_END)
            target += member_sizes[stream - 1];
        if (origin > 2 || target < 0 || target > member_sizes[stream - 1])
            return UINT32_MAX;
        return member_positions[stream - 1] = (uint32_t)target;
    }
    if (origin > 2 || fseek(input, (int32_t)offset, (int)origin) != 0 ||
        (position = ftell(input)) < 0 || (unsigned long)position > UINT32_MAX)
        return UINT32_MAX;
    return (uint32_t)position;
}

void guest_fn_bc421(uint32_t stream)
{
    uint32_t index = stream - 1u;

    if (index >= FILE_SLOTS)
        invalid_file_service("close mismatch");
    (void)get_stream(stream);
    close_stream(index, 1);
}
