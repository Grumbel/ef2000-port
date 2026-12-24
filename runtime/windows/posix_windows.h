/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* The few POSIX calls of the native decomp runtime that MinGW-w64 lacks.
 * A directory descriptor is a private number for a path; everything else is
 * a descriptor of the C runtime, opened in binary mode. The program manifest
 * selects UTF-8, so the narrow file functions accept every name. */

#ifndef EF2000_POSIX_WINDOWS_H
#define EF2000_POSIX_WINDOWS_H

#include <dirent.h>
#include <fcntl.h>
#include <io.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define O_CLOEXEC 0
#define O_NONBLOCK 0
#define O_DIRECTORY 0x01000000
#define O_NOFOLLOW 0x02000000
#define AT_SYMLINK_NOFOLLOW 0x100
#undef PATH_MAX
#define PATH_MAX 4096
#undef NAME_MAX
#define NAME_MAX 255

int ef_win_openat(int directory, const char *name, int flags, ...);
int ef_win_open(const char *path, int flags, ...);
int ef_win_close(int fd);
int ef_win_mkdir(const char *path, int mode);
int ef_win_mkdirat(int directory, const char *name, int mode);
int ef_win_renameat(int from, const char *name, int to, const char *new_name);
int ef_win_unlinkat(int directory, const char *name, int flags);
int ef_win_fstatat(int directory, const char *name, struct stat *st, int flags);
DIR *ef_win_fdopendir(int directory);
FILE *ef_win_tmpfile(void);
/* Unlike the original, leaves the file position after the data. */
ssize_t ef_win_pread(int fd, void *data, size_t size, int64_t offset);
struct tm *ef_win_localtime_r(const time_t *when, struct tm *result);

/* The absolute name of the existing file or directory PATH with links
 * resolved and forward slashes, malloc'ed, or NULL. */
char *ef_win_realpath(const char *path, char *unused);

/* Run FN(DATA) on this thread with STACK as its stack. */
void ef_win_call_on_stack(void *stack, size_t size, void (*fn)(void *), void *data);

/* Map SIZE bytes of zeroed memory at the fixed ADDRESS; NULL on failure. */
void *ef_win_map_fixed(uintptr_t address, size_t size);
void ef_win_unmap(void *memory);

int ef_win_sha256(const void *data, size_t size, unsigned char *digest);

#ifndef EF_WINDOWS_IMPLEMENTATION
#define openat ef_win_openat
#define open ef_win_open
#define close ef_win_close
#define mkdir ef_win_mkdir
#define mkdirat ef_win_mkdirat
#define renameat ef_win_renameat
#define unlinkat ef_win_unlinkat
#define fstatat ef_win_fstatat
#define fdopendir ef_win_fdopendir
#define tmpfile ef_win_tmpfile
#define pread ef_win_pread
#define fsync _commit
#define localtime_r ef_win_localtime_r
#define realpath ef_win_realpath
#endif

#endif
