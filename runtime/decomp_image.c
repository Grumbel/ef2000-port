/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#define _GNU_SOURCE
#include "decomp_image.h"
#include "ef_guest_memory.h"
#include "ef_english_layout.h"

#include <errno.h>
#if defined(_WIN32)
#include "windows/posix_windows.h"
#else
#include <openssl/sha.h>
#include <pthread.h>
#include <sys/mman.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *guest_ram;
static int english_image;

static uint16_t read_u16(const uint8_t *src)
{
    return (uint16_t)((uint16_t)src[0] | (uint16_t)src[1] << 8);
}

static uint32_t read_u32(const uint8_t *src)
{
    return (uint32_t)src[0] | (uint32_t)src[1] << 8 |
           (uint32_t)src[2] << 16 | (uint32_t)src[3] << 24;
}

int ef_decomp_decode_layout(const uint8_t *exe, size_t length,
                            ef_decomp_image_info *info)
{
    const uint32_t module = 0x30u;
    uint32_t source, stage2_size, data_offset, code_offset, payload_offset;
    uint32_t initialized_size, bss_end;
    if (!exe || !info || length < 0x60u || memcmp(exe, "MZ", 2) != 0 ||
        read_u16(exe + 8) != 3u || memcmp(exe + 0x28, "B23X", 4) != 0)
        return -1;
    source = read_u16(exe + module);
    stage2_size = read_u16(exe + module + 2);
    data_offset = (uint32_t)read_u16(exe + module + 0x12) * 16u;
    code_offset = (uint32_t)read_u16(exe + module + 8) * 16u;
    payload_offset = source + stage2_size;
    if (source <= module || payload_offset > length ||
        data_offset < 0x0cu || data_offset + 12u > stage2_size ||
        code_offset < data_offset || code_offset >= stage2_size ||
        (uint64_t)source + data_offset + 12u > length)
        return -1;
    initialized_size = read_u32(exe + source + data_offset + 4);
    bss_end = read_u32(exe + source + data_offset + 8);
    if (initialized_size != length - payload_offset ||
        initialized_size <= 0x86u || initialized_size > bss_end ||
        bss_end > EF_DECOMP_RAM_SIZE)
        return -1;
    info->payload_file_offset = payload_offset;
    info->initialized_size = initialized_size;
    info->bss_end = bss_end;
    return 0;
}

int ef_decomp_memory_load(const uint8_t *bytes, size_t length, uint32_t bss_end)
{
    uint8_t *replacement;
    if (!bytes || length == 0 || length > bss_end || bss_end > EF_DECOMP_RAM_SIZE)
        return -1;
    replacement = (uint8_t *)calloc(EF_DECOMP_RAM_SIZE + EF_DECOMP_DOS_SIZE, 1);
    if (!replacement)
        return -1;
    memcpy(replacement, bytes, length);
    free(guest_ram);
    guest_ram = replacement;
    english_image = 0;
    return 0;
}

void ef_decomp_memory_release(void)
{
    free(guest_ram);
    guest_ram = NULL;
    english_image = 0;
}

/* Keep the English text pool intact. The order and lengths of the strings
 * differ, so a direct reference in recovered C needs its own translation.
 * Return the actual guest address before any string traversal or copying. */
ef_addr32 ef_decomp_localized(ef_addr32 address)
{
    size_t lo = 0, hi = sizeof(localized_addresses) / sizeof(localized_addresses[0]);
    if (!english_image)
        return address;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (address == localized_addresses[mid].german)
            return localized_addresses[mid].english;
        if (address < localized_addresses[mid].german)
            hi = mid;
        else
            lo = mid + 1;
    }
    fprintf(stderr, "ef2000-decomp: missing English address for 0x%08x\n", address);
    abort();
}

/* Keep the recovered addresses for globals, callbacks and the arena.
 * The shorter English text pool shifts the CRT data. Alignment changes
 * again before the name tables, and English omits the language directory
 * name at 0x18b14c. Its last eight bytes are padding before BSS. */
int ef_decomp_load_english_payload(const uint8_t *payload, ef_decomp_image_info *layout)
{
    size_t i;
    if (!layout || layout->initialized_size != 0x195630 || layout->bss_end != 0x4dd970)
        return -1;

    /* Load the common prefix and English text into zeroed guest memory.
     * Copy the remaining sections directly from the read-only input. */
    if (ef_decomp_memory_load(payload, 0x132070, layout->bss_end) != 0)
        return -1;
    memcpy(guest_ram + 0x1329ec, payload + 0x132070, 0x1321e4 - 0x132070);
    memcpy(guest_ram + 0x132b64, payload + 0x1321e4, 0x18a7cc - 0x1321e4);
    memcpy(guest_ram + 0x18b154, payload + 0x18a7cc, 0x195628 - 0x18a7cc);

    /* Apply only known pointer fixups. Packed records can be unaligned. */
    for (i = 0; i < sizeof(english_relocations) / sizeof(english_relocations[0]); ++i) {
        uint32_t pos = english_relocations[i].first;
        uint32_t j;
        for (j = 0; j < english_relocations[i].count; ++j) {
            uint32_t value = read_u32(guest_ram + pos) + english_relocations[i].displacement;
            guest_ram[pos] = (uint8_t)value;
            guest_ram[pos + 1] = (uint8_t)(value >> 8);
            guest_ram[pos + 2] = (uint8_t)(value >> 16);
            guest_ram[pos + 3] = (uint8_t)(value >> 24);
            pos += english_relocations[i].stride;
        }
    }
    layout->initialized_size += 0x980;
    layout->bss_end += 0x980;
    english_image = 1;
    return 0;
}

static int guest_stack_mapped;

typedef struct guest_stack_call {
    int (*fn)(int, char **);
    int argc;
    char **argv;
    int result;
} guest_stack_call;

#if defined(_WIN32)
static void run_guest_stack_call(void *data)
{
    guest_stack_call *call = (guest_stack_call *)data;
    call->result = call->fn(call->argc, call->argv);
}

int ef_decomp_run_on_guest_stack(int (*fn)(int, char **), int argc, char **argv)
{
    guest_stack_call call = { fn, argc, argv, -1 };
    void *stack = ef_win_map_fixed(EF_DECOMP_STACK_BASE, EF_DECOMP_STACK_SIZE);
    if (!stack) {
        fprintf(stderr, "ef2000-decomp: cannot map the guest stack at 0x%08x\n",
                EF_DECOMP_STACK_BASE);
        return -1;
    }
    guest_stack_mapped = 1;
    ef_win_call_on_stack(stack, EF_DECOMP_STACK_SIZE, run_guest_stack_call, &call);
    guest_stack_mapped = 0;
    ef_win_unmap(stack);
    return call.result;
}
#else
static void *run_guest_stack_call(void *data)
{
    guest_stack_call *call = (guest_stack_call *)data;
    call->result = call->fn(call->argc, call->argv);
    return NULL;
}

int ef_decomp_run_on_guest_stack(int (*fn)(int, char **), int argc, char **argv)
{
    guest_stack_call call = { fn, argc, argv, -1 };
    pthread_attr_t attributes;
    pthread_t thread;
    void *stack = mmap((void *)(uintptr_t)EF_DECOMP_STACK_BASE, EF_DECOMP_STACK_SIZE,
                       PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    int error;
    if (stack == MAP_FAILED || stack != (void *)(uintptr_t)EF_DECOMP_STACK_BASE) {
        fprintf(stderr, "ef2000-decomp: cannot map the guest stack at 0x%08x: %s\n",
                EF_DECOMP_STACK_BASE, strerror(errno));
        if (stack != MAP_FAILED)
            munmap(stack, EF_DECOMP_STACK_SIZE);
        return -1;
    }
    guest_stack_mapped = 1;
    error = pthread_attr_init(&attributes);
    if (error == 0)
        error = pthread_attr_setstack(&attributes, stack, EF_DECOMP_STACK_SIZE);
    if (error == 0)
        error = pthread_create(&thread, &attributes, run_guest_stack_call, &call);
    if (error == 0)
        error = pthread_join(thread, NULL);
    pthread_attr_destroy(&attributes);
    guest_stack_mapped = 0;
    munmap(stack, EF_DECOMP_STACK_SIZE);
    if (error != 0) {
        fprintf(stderr, "ef2000-decomp: cannot run on the guest stack: %s\n", strerror(error));
        return -1;
    }
    return call.result;
}
#endif

void *ef_decomp_memory_span(uint32_t address, size_t length)
{
    if (guest_stack_mapped && address >= EF_DECOMP_STACK_BASE &&
        address - EF_DECOMP_STACK_BASE < EF_DECOMP_STACK_SIZE &&
        length <= EF_DECOMP_STACK_SIZE - (address - EF_DECOMP_STACK_BASE))
        return (void *)(uintptr_t)address;
    if (guest_ram && address >= EF_DECOMP_DOS_BASE) {
        uint32_t offset = address - EF_DECOMP_DOS_BASE;
        if (offset >= EF_DECOMP_DOS_SIZE || length > EF_DECOMP_DOS_SIZE - offset)
            return NULL;
        return guest_ram + EF_DECOMP_RAM_SIZE + offset;
    }
    if (!guest_ram || address > EF_DECOMP_RAM_SIZE ||
        length > (size_t)EF_DECOMP_RAM_SIZE - address)
        return NULL;
    return guest_ram + address;
}

const char *ef_decomp_memory_string(uint32_t address, size_t max_length)
{
    const char *string;
    size_t length = 0;
    /* Spans never cross regions, so the bytes up to a terminator found one
     * at a time are also one valid span. */
    while (length < max_length) {
        string = (const char *)ef_decomp_memory_span(address + (uint32_t)length, 1u);
        if (!string || address + (uint32_t)length < address)
            return NULL;
        if (*string == 0)
            return (const char *)ef_decomp_memory_span(address, length + 1u);
        length++;
    }
    return NULL;
}

/* Translate HOST when it lies in the guest stack or RAM mappings. */
int ef_guest_pointer_lookup(uintptr_t host, ef_addr32 *address)
{
    uintptr_t ram = (uintptr_t)guest_ram;

    if (guest_stack_mapped && host >= EF_DECOMP_STACK_BASE &&
        host - EF_DECOMP_STACK_BASE < EF_DECOMP_STACK_SIZE) {
        *address = (ef_addr32)host;
        return 1;
    }
    if (guest_ram && host >= ram && host - ram < EF_DECOMP_RAM_SIZE) {
        *address = (ef_addr32)(host - ram);
        return 1;
    }
    return 0;
}

ef_addr32 ef_guest_pointer_address(const void *pointer)
{
    uintptr_t host = (uintptr_t)pointer;
    uintptr_t ram = (uintptr_t)guest_ram;

    if (guest_stack_mapped && host >= EF_DECOMP_STACK_BASE &&
        host - EF_DECOMP_STACK_BASE < EF_DECOMP_STACK_SIZE)
        return (ef_addr32)host;
    if (guest_ram && host >= ram && host - ram < EF_DECOMP_RAM_SIZE)
        return (ef_addr32)(host - ram);
    if (guest_ram && host >= ram + EF_DECOMP_RAM_SIZE &&
        host - ram - EF_DECOMP_RAM_SIZE < EF_DECOMP_DOS_SIZE)
        return (ef_addr32)(EF_DECOMP_DOS_BASE + (host - ram - EF_DECOMP_RAM_SIZE));
    fprintf(stderr, "ef2000-decomp: host pointer %p is not in guest memory\n", pointer);
    abort();
}

void *ef_guest_memory_ptr(ef_addr32 address)
{
    /* EF_U32's lvalue access needs four bytes. Reject the final few bytes
     * even for byte accesses; current game data resides far below this. */
    void *pointer = ef_decomp_memory_span(address, 8u);
    if (!pointer) {
        fprintf(stderr, "ef2000-decomp: invalid guest RAM offset 0x%08x\n", address);
        abort();
    }
    return pointer;
}

enum { DIGEST_LENGTH = 32 };

static int sha256(const uint8_t *bytes, size_t size, unsigned char *digest)
{
#if defined(_WIN32)
    return ef_win_sha256(bytes, size, digest);
#else
    return SHA256(bytes, size, digest) ? 0 : -1;
#endif
}

static void set_reason(char *reason, size_t capacity, const char *message)
{
    if (reason && capacity)
        snprintf(reason, capacity, "%s", message);
}

int ef_decomp_load_executable(const char *path, ef_decomp_image_info *info,
                              char *reason, size_t reason_capacity)
{
    static const char german_digest[] =
        "f21a72d82d768f8990f14a3af9e98caa06c0c08457ab1898ca8d2b50badd7afd";
    static const char english_digest[] =
        "ff245c9f812d4113c4a2a8fe60fb9a0e45687bc6ae73c19e4c23c32bccd2ec49";
    int english;
    FILE *input;
    long file_size;
    uint8_t *bytes;
    unsigned char digest[DIGEST_LENGTH];
    char actual_digest[DIGEST_LENGTH * 2 + 1];
    ef_decomp_image_info layout;
    int result = -1;
    unsigned int i;
    if (!path || !info) {
        set_reason(reason, reason_capacity, "missing image path or result");
        return -1;
    }
    input = fopen(path, "rb");
    if (!input) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "cannot open original executable: %s",
                     strerror(errno));
        return -1;
    }
    if (fseek(input, 0, SEEK_END) != 0 ||
        (file_size = ftell(input)) < 0 || file_size > 8 * 1024 * 1024 ||
        fseek(input, 0, SEEK_SET) != 0) {
        set_reason(reason, reason_capacity, "cannot determine executable size");
        fclose(input);
        return -1;
    }
    bytes = (uint8_t *)malloc((size_t)file_size);
    if (!bytes) {
        set_reason(reason, reason_capacity, "out of memory reading executable");
        fclose(input);
        return -1;
    }
    if (fread(bytes, 1, (size_t)file_size, input) != (size_t)file_size ||
        ferror(input)) {
        set_reason(reason, reason_capacity, "cannot read original executable");
        goto finish;
    }
    if (sha256(bytes, (size_t)file_size, digest) != 0) {
        set_reason(reason, reason_capacity, "cannot compute the executable's SHA-256");
        goto finish;
    }
    for (i = 0; i < DIGEST_LENGTH; ++i)
        snprintf(actual_digest + i * 2, 3, "%02x", digest[i]);
    english = strcmp(actual_digest, english_digest) == 0;
    if (!english && strcmp(actual_digest, german_digest) != 0) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity,
                     "unsupported executable SHA-256 %s. Expected German or English "
                     "TACTCOM (see docs/executable.md)", actual_digest);
        goto finish;
    }
    if (ef_decomp_decode_layout(bytes, (size_t)file_size, &layout) != 0 ||
        (english ? ef_decomp_load_english_payload(bytes + layout.payload_file_offset, &layout)
                 : ef_decomp_memory_load(bytes + layout.payload_file_offset,
                                         layout.initialized_size, layout.bss_end)) != 0) {
        set_reason(reason, reason_capacity, "invalid X-32 layout or memory allocation");
        goto finish;
    }
    *info = layout;
    result = 0;
finish:
    free(bytes);
    fclose(input);
    return result;
}
