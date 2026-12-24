/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#define EF_WINDOWS_IMPLEMENTATION
#define WIN32_LEAN_AND_MEAN
#include "posix_windows.h"

#include <windows.h>
#include <bcrypt.h>
#include <direct.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

enum { FIRST_DIRECTORY = 0x10000, MAX_DIRECTORIES = 32 };
static char *directories[MAX_DIRECTORIES];

static const char *directory_path(int fd)
{
    if (fd < FIRST_DIRECTORY || fd >= FIRST_DIRECTORY + MAX_DIRECTORIES ||
        !directories[fd - FIRST_DIRECTORY]) {
        errno = EBADF;
        return NULL;
    }
    return directories[fd - FIRST_DIRECTORY];
}

/* DIRECTORY/NAME, malloc'ed. */
static char *join_path(int directory, const char *name)
{
    const char *parent = directory_path(directory);
    char *path;
    size_t size;
    if (!parent)
        return NULL;
    if (strcmp(name, ".") == 0)
        return _strdup(parent);
    size = strlen(parent) + strlen(name) + 2;
    if ((path = (char *)malloc(size)) != NULL)
        snprintf(path, size, "%s/%s", parent, name);
    return path;
}

static int add_directory(const char *path)
{
    int i;
    for (i = 0; i < MAX_DIRECTORIES; i++)
        if (!directories[i]) {
            directories[i] = _strdup(path);
            return directories[i] ? FIRST_DIRECTORY + i : -1;
        }
    errno = EMFILE;
    return -1;
}

static int open_path(const char *path, int flags, int mode)
{
    DWORD attributes = GetFileAttributesA(path);
    int handle_flags = flags & ~(O_DIRECTORY | O_NOFOLLOW);
    if (attributes != INVALID_FILE_ATTRIBUTES) {
        if ((flags & O_NOFOLLOW) && (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
            errno = EMLINK;
            return -1;
        }
        if ((flags & O_DIRECTORY) && !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
            errno = ENOTDIR;
            return -1;
        }
    }
    if (!(flags & O_DIRECTORY))
        return _open(path, handle_flags | _O_BINARY | _O_NOINHERIT,
                     mode ? _S_IREAD | _S_IWRITE : 0);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        errno = ENOENT;
        return -1;
    }
    return add_directory(path);
}

int ef_win_open(const char *path, int flags, ...)
{
    int mode = 0;
    if (flags & O_CREAT) {
        va_list args;
        va_start(args, flags);
        mode = va_arg(args, int);
        va_end(args);
    }
    return open_path(path, flags, mode);
}

int ef_win_openat(int directory, const char *name, int flags, ...)
{
    char *path = join_path(directory, name);
    int mode = 0, result;
    if (!path)
        return -1;
    if ((flags & O_DIRECTORY) && strcmp(name, ".") == 0) { /* checked before */
        result = add_directory(path);
        free(path);
        return result;
    }
    if (flags & O_CREAT) {
        va_list args;
        va_start(args, flags);
        mode = va_arg(args, int);
        va_end(args);
    }
    result = open_path(path, flags, mode);
    free(path);
    return result;
}

int ef_win_close(int fd)
{
    if (fd < FIRST_DIRECTORY)
        return _close(fd);
    if (!directory_path(fd))
        return -1;
    free(directories[fd - FIRST_DIRECTORY]);
    directories[fd - FIRST_DIRECTORY] = NULL;
    return 0;
}

int ef_win_mkdir(const char *path, int mode)
{
    DWORD attributes = GetFileAttributesA(path);
    (void)mode;
    /* Drives such as "C:" exist but would report another error. */
    if (attributes != INVALID_FILE_ATTRIBUTES) {
        errno = EEXIST;
        return -1;
    }
    return _mkdir(path);
}

int ef_win_mkdirat(int directory, const char *name, int mode)
{
    char *path = join_path(directory, name);
    int result = path ? ef_win_mkdir(path, mode) : -1;
    free(path);
    return result;
}

int ef_win_renameat(int from, const char *name, int to, const char *new_name)
{
    char *source = join_path(from, name), *target = join_path(to, new_name);
    int result = -1;
    if (source && target) {
        if (MoveFileExA(source, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            result = 0;
        else
            errno = GetLastError() == ERROR_FILE_NOT_FOUND ? ENOENT : EACCES;
    }
    free(source);
    free(target);
    return result;
}

int ef_win_unlinkat(int directory, const char *name, int flags)
{
    char *path = join_path(directory, name);
    int result = path ? _unlink(path) : -1;
    (void)flags;
    free(path);
    return result;
}

int ef_win_fstatat(int directory, const char *name, struct stat *st, int flags)
{
    char *path = join_path(directory, name);
    DWORD attributes = path ? GetFileAttributesA(path) : INVALID_FILE_ATTRIBUTES;
    int result = -1;
    if (attributes == INVALID_FILE_ATTRIBUTES)
        errno = ENOENT;
    else if ((flags & AT_SYMLINK_NOFOLLOW) && (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
        errno = EACCES; /* neither a plain file nor a directory */
    else
        result = stat(path, st);
    free(path);
    return result;
}

/* Like the original, takes over the descriptor on success. */
DIR *ef_win_fdopendir(int directory)
{
    const char *path = directory_path(directory);
    DIR *result = path ? opendir(path) : NULL;
    if (result)
        ef_win_close(directory);
    return result;
}

/* The C runtime puts tmpfile() in the root directory of the drive, where
 * normal users cannot write. */
FILE *ef_win_tmpfile(void)
{
    char directory[PATH_MAX], path[MAX_PATH];
    DWORD length = GetTempPathA(sizeof(directory), directory);
    FILE *file;
    int fd;
    if (length == 0 || length >= sizeof(directory) ||
        !GetTempFileNameA(directory, "ef2", 0, path))
        return NULL;
    fd = _open(path, _O_RDWR | _O_CREAT | _O_TRUNC | _O_BINARY | _O_TEMPORARY | _O_NOINHERIT,
               _S_IREAD | _S_IWRITE);
    if (fd < 0)
        return NULL;
    if (!(file = _fdopen(fd, "w+b")))
        _close(fd);
    return file;
}

ssize_t ef_win_pread(int fd, void *data, size_t size, int64_t offset)
{
    HANDLE file = (HANDLE)_get_osfhandle(fd);
    size_t total = 0;
    while (total < size) {
        size_t rest = size - total;
        uint64_t position = (uint64_t)offset + total;
        OVERLAPPED at = { 0 };
        DWORD n = 0;
        at.Offset = (DWORD)position;
        at.OffsetHigh = (DWORD)(position >> 32);
        if (!ReadFile(file, (char *)data + total, rest > 0x100000 ? 0x100000u : (DWORD)rest,
                      &n, &at) && GetLastError() != ERROR_HANDLE_EOF) {
            errno = EIO;
            return -1;
        }
        if (n == 0)
            break;
        total += n;
    }
    return (ssize_t)total;
}

struct tm *ef_win_localtime_r(const time_t *when, struct tm *result)
{
    const struct tm *local = localtime(when); /* per thread on Windows */
    if (!local)
        return NULL;
    *result = *local;
    return result;
}

char *ef_win_realpath(const char *path, char *unused)
{
    HANDLE file = CreateFileA(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    char *result = NULL, *p;
    DWORD length;
    (void)unused;
    if (file == INVALID_HANDLE_VALUE) {
        errno = ENOENT;
        return NULL;
    }
    if ((result = (char *)malloc(PATH_MAX)) != NULL) {
        length = GetFinalPathNameByHandleA(file, result, PATH_MAX, FILE_NAME_NORMALIZED);
        if (length == 0 || length >= PATH_MAX) {
            free(result);
            result = NULL;
            errno = EIO;
        }
    }
    CloseHandle(file);
    if (result && strncmp(result, "\\\\?\\UNC\\", 8) == 0)
        memmove(result + 2, result + 8, strlen(result + 8) + 1);
    else if (result && strncmp(result, "\\\\?\\", 4) == 0)
        memmove(result, result + 4, strlen(result + 4) + 1);
    for (p = result; p && *p; p++)
        if (*p == '\\')
            *p = '/';
    return result;
}

void *ef_win_map_fixed(uintptr_t address, size_t size)
{
    return VirtualAlloc((void *)address, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
}

void ef_win_unmap(void *memory)
{
    VirtualFree(memory, 0, MEM_RELEASE);
}

/* switch_stack(fn, data, top): call FN(DATA) with the stack pointer at TOP. */
void ef_win_switch_stack(void (*fn)(void *), void *data, void *top);
#if defined(_WIN64)
enum { TEB_DEALLOCATION_STACK = 0x1478 };
__asm__(
    ".text\n"
    ".globl ef_win_switch_stack\n"
    ".def ef_win_switch_stack; .scl 2; .type 32; .endef\n"
    ".seh_proc ef_win_switch_stack\n"
    "ef_win_switch_stack:\n"
    "    pushq %rbp\n"
    "    .seh_pushreg %rbp\n"
    "    movq %rsp, %rbp\n"
    "    .seh_setframe %rbp, 0\n"
    "    .seh_endprologue\n"
    "    movq %rcx, %rax\n"
    "    movq %rdx, %rcx\n"
    "    movq %r8, %rsp\n"
    "    subq $32, %rsp\n"
    "    call *%rax\n"
    "    movq %rbp, %rsp\n"
    "    popq %rbp\n"
    "    ret\n"
    ".seh_endproc\n");
#else
enum { TEB_DEALLOCATION_STACK = 0xe0c };
__asm__(
    ".text\n"
    ".globl _ef_win_switch_stack\n"
    ".def _ef_win_switch_stack; .scl 2; .type 32; .endef\n"
    "_ef_win_switch_stack:\n"
    "    pushl %ebp\n"
    "    movl %esp, %ebp\n"
    "    movl 8(%ebp), %eax\n"
    "    movl 12(%ebp), %edx\n"
    "    movl 16(%ebp), %esp\n"
    "    subl $16, %esp\n"
    "    movl %edx, (%esp)\n"
    "    call *%eax\n"
    "    movl %ebp, %esp\n"
    "    popl %ebp\n"
    "    ret\n");
#endif

void ef_win_call_on_stack(void *stack, size_t size, void (*fn)(void *), void *data)
{
    /* Windows checks stack pointers against these limits, for example when
     * longjmp unwinds. The third field is TEB.DeallocationStack. */
    NT_TIB *tib = (NT_TIB *)NtCurrentTeb();
    void **deallocation = (void **)((char *)tib + TEB_DEALLOCATION_STACK);
    void *old_base = tib->StackBase, *old_limit = tib->StackLimit;
    void *old_deallocation = *deallocation;
    char *top = (char *)stack + size;
    tib->StackBase = top;
    tib->StackLimit = stack;
    *deallocation = stack;
    ef_win_switch_stack(fn, data, top - 64);
    tib->StackBase = old_base;
    tib->StackLimit = old_limit;
    *deallocation = old_deallocation;
}

int ef_win_sha256(const void *data, size_t size, unsigned char *digest)
{
    BCRYPT_ALG_HANDLE algorithm = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    int ok = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) >= 0 &&
             BCryptCreateHash(algorithm, &hash, NULL, 0, NULL, 0, 0) >= 0 &&
             BCryptHashData(hash, (PUCHAR)data, (ULONG)size, 0) >= 0 &&
             BCryptFinishHash(hash, digest, 32, 0) >= 0;
    if (hash)
        BCryptDestroyHash(hash);
    if (algorithm)
        BCryptCloseAlgorithmProvider(algorithm, 0);
    return ok ? 0 : -1;
}
