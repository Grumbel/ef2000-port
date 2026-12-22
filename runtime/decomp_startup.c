/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Minimal Linux bindings for the first game-owned startup call at 0xe29a0.
 * These are narrowly scoped host services; do not treat them as a complete
 * implementation of the original X-32 heap and Watcom C runtime. */

#include "decomp_startup.h"
#include "decomp_files.h"
#include "decomp_image.h"
#include "decomp_callbacks.h"
#include "ef_heap_services.h"
#include "ef_abi.h"
#include "ef_environment_090.h"
#include "ef_mem.h"
#include "ef_gui_options_096.h"
#include "ef_ui_thunks_089.h"

static int dispatch_gui_jump_thunk(ef_addr32 fn);
static int run_cockpit_slot_callback(ef_addr32 fn);

/* Generated fallback (decomp_callbacks.c) for register-argument indirect
 * calls without a hand-written case; RESULT may be NULL. Cockpit button
 * actions come first, as they are called through several shapes: by a
 * mouse click with the record offset in EAX, by keys without arguments. */
static int native_callback(ef_addr32 fn, unsigned available, uint32_t a, uint32_t b,
                           uint32_t c, uint32_t d, uint32_t *result)
{
    uint32_t registers[4] = { a, b, c, d };
    uint32_t ignored;

    if (run_cockpit_slot_callback(fn)) {
        if (result)
            *result = 0u;
        return 1;
    }
    return ef_native_callback(fn, available, registers, result ? result : &ignored);
}
#include "ef_platform.h"
#include "ef_native_audio.h"
#include "ef_native_x87.h"
#include "ef_native_clump.h"
#include "ef_native_menu.h"
#include "ef_structs/clump.h"

#include <iconv.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static uint32_t next_allocation;
static uint32_t requested_arena;
static uint32_t release_hook;
static uint32_t hook_registrations;
static uint32_t x32_cleanup_hook;
static uint32_t input_cleanup_hook;
static int probing;
static int arena_allocated;
static ef_addr32 stream_allocated;
static int initializing_pool;
static unsigned pool_handlers;
/* Cleanup handlers that C runtime initializers push before main: the pool
 * (0xb3e48) and the renderer texture window (0xe3e38 via 0xfc9b0). */
static unsigned renderer_handlers;
#define PRE_MAIN_HANDLERS (pool_handlers + renderer_handlers)
static uint32_t keyboard_led_bytes;
static int keyboard_ack_pending;
/* Scancode bytes from the host front end for the recovered IRQ 1 handler
 * 0xfe61f, which runs once the game has installed it on vector 9. */
static uint8_t keyboard_scan_queue[256];
static unsigned keyboard_scan_head, keyboard_scan_tail;
static int keyboard_irq_installed, keyboard_irq_running;
static jmp_buf main_boundary;
static uint32_t main_boundary_address;
static int main_probe_active;
/* 0: normal TACTCOM stop; 1: exit-handler entry; 2: channel-mode prefix. */
static int main_probe_depth;
static int x32_probe_active;
static int x32_virtual_vectors;
static int x32_virtual_traps;
static int x32_virtual_input;
static int x32_virtual_timer;
static int x32_virtual_tactcom;
static int x32_virtual_sound_timer;
static int x32_virtual_ail_init;
static int x32_virtual_ail_irq;
static int x32_virtual_ail_vectors;
static int x32_virtual_ail_callback;
static int x32_virtual_ail_module;
static int x32_virtual_ail_slot;
static int x32_virtual_ail_rate;
static int x32_virtual_ail_start;
static int x32_virtual_ail_finish;
static uint32_t ail_lock_count;
static uint32_t ail_setting_count;
static uint32_t ail_irq_critical_count;
static uint32_t ail_irq_vector_queries;
static uint32_t ail_irq_vector_registrations;
static uint32_t ail_pit_port_writes;
static uint32_t ail_irq_critical_exited;
static uint32_t ail_module_lock_count;
enum { AIL_DEFAULT_LOCK_COUNT = 16u, AIL_IRQ_LOCK_COUNT = 18u };
/* Cold AIL setup locks code and data before trying its first setting.
 * These exact exclusive-end arguments come from the recovered 0x101a90,
 * 0x103d80 and their 0x104908 wrapper, not an assumed extender result. */
static const struct {
    uint32_t first;
    uint32_t last;
} ail_cold_lock_ranges[] = {
    { 0x00101a90u, 0x00103d48u },
    { 0x004dd624u, 0x004dd628u },
    { 0x004dd628u, 0x004dd62cu },
    { 0x004dd620u, 0x004dd624u },
    { 0x004dd62cu, 0x004dd630u },
    { 0x004dd63cu, 0x004dd640u },
    { 0x004dd638u, 0x004dd63cu },
    { 0x004dd640u, 0x004dd644u },
    { 0x004dd630u, 0x004dd634u },
    { 0x00103d80u, 0x001046c4u },
    { 0x004dd670u, 0x004dd6b0u },
    { 0x004dd7ccu, 0x004dd818u },
    { 0x004dd6b0u, 0x004dd7b0u },
    { 0x004dd7b0u, 0x004dd7c8u },
    { 0x0017d2d0u, 0x0017d2d4u },
    { 0x004dd7c8u, 0x004dd7ccu },
    { 0x0017d624u, 0x0017e1d4u },
    { 0x00110dccu, 0x00111575u },
};
/* Two module locks in recovered 0xd6df0, then two timer-service locks in
 * recovered 0xe28e8. These are original 0x104908 exclusive-end requests. */
static const struct {
    uint32_t first;
    uint32_t last;
} ail_module_lock_ranges[] = {
    { 0x000d7108u, 0x000d7150u },
    { 0x001048b4u, 0x00104cb4u },
    { 0x000e28c4u, 0x000e28dcu },
    { 0x0015f73cu, 0x0015f750u },
};
static uint32_t x32_timer_registrations;
uint16_t native_x87_control_word;

/* Synthetic previous IRQ 13 vectors, like the keyboard values below.
 * Both protected-mode queries must see the same pre-installation value. */
#define FPE_REAL_VECTOR 0xf000ef75u
#define FPE_PROTECTED_VECTOR UINT64_C(0xabcd12345675)
static uint32_t x32_input_returns;
static uint32_t x32_request_count;
static struct {
    uint32_t address;
    uint32_t selector;
    uint32_t length;
} x32_requests[11];
static uint32_t x32_trap_count;
static struct {
    uint32_t vector;
    uint32_t handler;
} x32_traps[8];
static void stop_at_guest_boundary(uint32_t address);

/* The native probe uses private guest stack-shaped scratch frames, not an
 * emulated Watcom stack.  Keep it below native64's documented 0x3fff000
 * initial guest ESP, outside the loaded image, BSS and startup arena. */
enum { TACTCOM_PROBE_FRAME = EF_DECOMP_RAM_SIZE - 0x2000u,
       TACTCOM_LOG_FRAME = TACTCOM_PROBE_FRAME + 0x200u,
       TACTCOM_TEXT_FRAME = TACTCOM_PROBE_FRAME + 0x400u,
       TACTCOM_VIEW_FRAME = TACTCOM_PROBE_FRAME + 0x600u,
       TACTCOM_SEQ_FRAME = TACTCOM_PROBE_FRAME + 0x800u,
       TACTCOM_AID_FRAME = TACTCOM_PROBE_FRAME + 0xa00u,
       CLUMP_PATH = TACTCOM_PROBE_FRAME + 0xc00u,
       GUI_ARGV = TACTCOM_PROBE_FRAME + 0xd00u };

static void fatal_unexpected(const char *service)
{
    fprintf(stderr, "ef2000-decomp: unexpected startup service: %s\n", service);
    abort();
}

/* Original game strings are DOS CP437; diagnostics on Linux are UTF-8.
 * Only the host output is converted; guest RAM retains the original bytes. */
static void report_dos_message(const char *message)
{
    iconv_t converter = iconv_open("UTF-8", "CP437");
    char utf8[1024];
    char *src = (char *)message;
    char *dst = utf8;
    size_t from = strlen(message);
    size_t to = sizeof(utf8) - 1;
    if (converter != (iconv_t)-1) {
        if (iconv(converter, &src, &from, &dst, &to) != (size_t)-1) {
            *dst = 0;
            fprintf(stderr, "TACTCOM diagnostic: %s\n", utf8);
            iconv_close(converter);
            return;
        }
        iconv_close(converter);
    }
    fputs("TACTCOM diagnostic: ", stderr);
    while (*message) {
        unsigned char c = (unsigned char)*message++;
        fputc(c < 0x80 ? c : '?', stderr);
    }
    fputc('\n', stderr);
}


/* The two clumps each retain an index and packed data. Their temporary
 * manifests, three video buffers, two title pictures and a temporary
 * file buffer share the first-fit pool with the stack pool allocation
 * and every later game malloc (0xc3f70). Keep all blocks
 * below the DID directory and the emulated stack frames. */
static struct {
    ef_addr32 start;
    uint32_t bytes;
} startup_blocks[65536]; /* campaign loads keep tens of thousands live */
static unsigned clump_count, startup_block_count;
static ef_addr32 clump_descriptor;

/* Guest RAM for the C runtime heap (the X-32 break), between the startup
 * blocks and the DID area. */
#define NATIVE_HEAP_BASE 0x02000000u
#define NATIVE_HEAP_CEILING EF_DECOMP_DID_BASE
static uint32_t native_heap_end;

static ef_addr32 allocate_startup_block(uint32_t size)
{
    ef_addr32 start = (next_allocation + requested_arena + 3u) & ~3u;
    unsigned i;
    if (size > NATIVE_HEAP_BASE ||
        startup_block_count == sizeof(startup_blocks) / sizeof(startup_blocks[0])) {
        fprintf(stderr, "ef2000-decomp: startup heap: %u bytes requested, %u blocks in use\n",
                size, startup_block_count);
        stop_at_guest_boundary(0xc3f70u);
    }
    size = size ? (size + 3u) & ~3u : 4u;
    for (i = 0; i < startup_block_count; ++i) {
        if (size <= startup_blocks[i].start - start)
            break;
        start = startup_blocks[i].start + startup_blocks[i].bytes;
    }
    if (start > NATIVE_HEAP_BASE || size > NATIVE_HEAP_BASE - start) {
        fprintf(stderr, "ef2000-decomp: startup heap full: %u bytes requested at 0x%08x\n",
                size, start);
        stop_at_guest_boundary(0xc3f70u);
    }
    memmove(startup_blocks + i + 1, startup_blocks + i,
            (startup_block_count - i) * sizeof(*startup_blocks));
    ++startup_block_count;
    startup_blocks[i].start = start;
    startup_blocks[i].bytes = size;
    return start;
}

void guest_release_block(ef_addr32 block)
{
    if (block == 0u)
        return; /* free(NULL) */
    /* Game mallocs after startup come from the recovered Watcom heap
     * (0xfc795) above the startup pool. */
    if (block >= NATIVE_HEAP_BASE && block < NATIVE_HEAP_CEILING) {
        heap_free_find_fa9d2(block);
        return;
    }
    for (unsigned i = 0; i < startup_block_count; ++i) {
        if (startup_blocks[i].start == block) {
            --startup_block_count;
            memmove(startup_blocks + i, startup_blocks + i + 1,
                    (startup_block_count - i) * sizeof(*startup_blocks));
            return;
        }
    }
    fprintf(stderr, "ef2000-decomp: release of unknown block 0x%08x\n", block);
    fatal_unexpected("unknown startup allocation");
}

void guest_fn_c3f80(uint32_t block)
{
    guest_release_block(block);
}

/* 0xc3f80 tail-jumps to the heap release 0xfa9d2; its EAX is unused. */
uint32_t guest_tail_fa9d2(uint32_t block)
{
    guest_release_block(block);
    return 0u;
}

/* Animation teardown 0xeae10 closes the playback file. Only the plain
 * game DOS handle slot opened by 0xeaab0 is modeled. */
void guest_fn_9ce84(uint32_t handle)
{
    if (!probing || !main_probe_active)
        fatal_unexpected("resource close (0x9ce84)");
    if (handle == 100u && EF_U32(0x001371a4u) != 0u) {
        close_handle_a7990(handle);
        return;
    }
    close_request_9ce84(handle);
}

void guest_fn_d65e8(void) { set_black_palette_d65e8(); }
void guest_fn_fc534(void) { initialize_vesa_fc534(); }
uint8_t guest_fn_fc600(uint32_t mode) { return (uint8_t)set_video_mode_fc600(mode); }
void guest_fn_d1d40(uint32_t width, uint32_t height) { init_video_d1d40(width, height); }
void guest_fn_c3ae8(void) { configure_vesa_framebuffer_c3ae8(); }
void guest_fn_c3328(void) { release_mode_buffer_c3328(); }
uint8_t guest_fn_c3430(uint32_t a) { return (uint8_t)load_iff_file_c3430(a); }

/* Command-line options the main menu has not needed natively yet. Each
 * stops the probe at the original entry point. */
void check_data_file_283c8(void) { stop_at_guest_boundary(0x000283c8u); }
uint16_t guest_fn_27d18_x(ef_addr32 req) { (void)req; stop_at_guest_boundary(0x00027d18u); return 0; }
/* EDX is saved by 0xde648 and unused. */

/* 0xa4342 is the Watcom C library sprintf. Natively each conversion of the
 * guest format string is formatted with the host's snprintf; %s arguments
 * are guest string addresses. Watcom's int and long are both 32 bits. */
enum { GUEST_FORMAT_MAX = 0x1000 };

static size_t guest_vformat(char *out, ef_addr32 fmt, va_list ap)
{
    const char *format = ef_decomp_memory_string(fmt, 0x1000u);
    size_t length = 0;

    if (!format)
        fatal_unexpected("sprintf format outside guest memory");
    while (*format) {
        char spec[32];
        size_t n = 0;
        int written;

        if (*format != '%') {
            if (length + 1u >= GUEST_FORMAT_MAX)
                fatal_unexpected("sprintf result too long");
            out[length++] = *format++;
            continue;
        }
        spec[n++] = *format++;
        while (*format && strchr("-+ #0123456789.*hlL", *format)) {
            if (n + 2u >= sizeof spec)
                fatal_unexpected("sprintf conversion too long");
            if (*format == '*') {
                /* Width or precision argument, folded into the spec. */
                int value = va_arg(ap, int);
                int m = snprintf(spec + n, sizeof spec - n, "%d", value);
                if (m < 0 || (size_t)m >= sizeof spec - n)
                    fatal_unexpected("sprintf conversion too long");
                n += (size_t)m;
                format++;
                continue;
            }
            if (*format == 'h' || *format == 'l' || *format == 'L') {
                if (*format == 'L')
                    fatal_unexpected("sprintf long double conversion");
                format++;   /* 16-bit h still promotes; l is 32 bits */
                continue;
            }
            spec[n++] = *format++;
        }
        if (!*format)
            fatal_unexpected("sprintf format ends inside a conversion");
        spec[n++] = *format;
        spec[n] = 0;
        switch (*format++) {
        case '%':
            written = snprintf(out + length, GUEST_FORMAT_MAX - length, "%%");
            break;
        case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': case 'c':
            written = snprintf(out + length, GUEST_FORMAT_MAX - length, spec,
                               va_arg(ap, unsigned int));
            break;
        case 'p':
            spec[n - 1] = 'X';
            written = snprintf(out + length, GUEST_FORMAT_MAX - length, spec,
                               va_arg(ap, unsigned int));
            break;
        case 'e': case 'E': case 'f': case 'g': case 'G':
            written = snprintf(out + length, GUEST_FORMAT_MAX - length, spec,
                               va_arg(ap, double));
            break;
        case 's': {
            const char *text = ef_decomp_memory_string(va_arg(ap, ef_addr32), 0x1000u);
            if (!text)
                fatal_unexpected("sprintf %s argument outside guest memory");
            written = snprintf(out + length, GUEST_FORMAT_MAX - length, spec, text);
            break;
        }
        default:
            fatal_unexpected("unsupported sprintf conversion");
        }
        if (written < 0 || (size_t)written >= GUEST_FORMAT_MAX - length)
            fatal_unexpected("sprintf result too long");
        length += (size_t)written;
    }
    out[length] = 0;
    return length;
}

static uint32_t guest_vsprintf(ef_addr32 buf, ef_addr32 fmt, va_list ap)
{
    char out[0x1000];
    size_t length = guest_vformat(out, fmt, ap);
    {
        char *dest = (char *)ef_decomp_memory_span(buf, length + 1u);
        if (!dest)
            fatal_unexpected("sprintf buffer outside guest memory");
        memcpy(dest, out, length);
        dest[length] = 0;
    }
    return (uint32_t)length;
}

static size_t guest_format(char *out, ef_addr32 fmt, ...)
{
    va_list ap;
    size_t length;

    va_start(ap, fmt);
    length = guest_vformat(out, fmt, ap);
    va_end(ap);
    return length;
}

/* The game's message hook (0xeb2c0 through [0x132a74]) formats one
 * message, prints it with CR LF and leaves through the exit handler with
 * code -1. QuitEF2000Yes takes this path with an empty message, so an
 * empty message ends the run successfully; any other is an error. */
void guest_fatal_arg(ef_addr32 format, uint32_t value)
{
    char message[GUEST_FORMAT_MAX];

    guest_format(message, format, value);
    fflush(stdout);
    if (message[0] == 0) {
        puts("EF2000 quit.");
        fflush(stdout);
        _exit(0);
    }
    fprintf(stderr, "ef2000-decomp: game error: %s\n", message);
    _exit(1);
}

int32_t guest_sprintf_a4342(ef_addr32 buf, ef_addr32 fmt, ...)
{
    va_list ap;
    uint32_t length;

    va_start(ap, fmt);
    length = guest_vsprintf(buf, fmt, ap);
    va_end(ap);
    return (int32_t)length;
}

/* 0xcd12e is printf to the C library's stdout. */
int32_t stdout_printf_cd12e(ef_addr32 fmt, ...)
{
    char out[GUEST_FORMAT_MAX];
    va_list ap;
    size_t length;

    va_start(ap, fmt);
    length = guest_vformat(out, fmt, ap);
    va_end(ap);
    fwrite(out, 1, length, stdout);
    return (int32_t)length;
}

/* Format into a guest buffer from host varargs (each a 32-bit word). */
uint32_t ef_native_vsprintf(ef_addr32 buf, ef_addr32 fmt, va_list ap)
{
    return guest_vsprintf(buf, fmt, ap);
}

void guest_fn_a4342_va(ef_addr32 dest, ef_addr32 format, ...)
{
    va_list ap;

    va_start(ap, format);
    (void)guest_vsprintf(dest, format, ap);
    va_end(ap);
}
/* The DOS bank loader uses the normal localized archive hooks. */
void guest_fn_d6f90(ef_addr32 list)
{
    int effects = list == EF_U32(0x1f9078u);

    /* A short speech list leaves null pointers before the terminator. */
    if (!list || (!effects && EF_U32(0x12b110u) != EF_U32(0x12b10cu)))
        stop_at_guest_boundary(0xd6f90u);
    process_string_list(list);
}
void guest_fn_d7758(uint32_t a, uint32_t b) { set_dword_d7758(a, b); }
uint32_t guest_fn_d7764_7(uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                          uint32_t s1, uint32_t s2, uint32_t s3)
{
    return create_entry_d7764(a, b, c, d, s1, s2, s3);
}
void guest_fn_e93dc(uint32_t table, uint32_t flags)
{
    (void)parse_script_text_e93dc(table, flags);
}
uint32_t save_parser_state_ab324(uint32_t handle, uint32_t mode)
{ (void)handle; (void)mode; stop_at_guest_boundary(0x000ab324u); return 0; }
int16_t scan_save_slots_28224(uint8_t mode) { (void)mode; stop_at_guest_boundary(0x00028224u); return 0; }
void select_sound_slot_98050(uint8_t slot) { (void)slot; stop_at_guest_boundary(0x00098050u); }
uint32_t guest_fn_9c2d3(uint32_t name, uint32_t mode)
{
    (void)name; (void)mode;
    fatal_unexpected("physical memory mapping (0x9c2d3)");
    return 0u;
}
void guest_fn_dc2e0(void) { wait_vsync_dc2e0(); }
void guest_fn_de648_w(uint32_t palette) { fade_palette_out_de648(palette); }

/* Sound event polling 0xd7594 runs only with digital audio enabled. */
uint8_t guest_fn_d7594(uint32_t value)
{
    return device_state_is_2((uint8_t)value);
}

uint32_t guest_fn_c3f70(uint32_t size)
{
    uint32_t stream_address;
    if (initializing_pool || clump_descriptor || (x32_probe_active && clump_count == 2u))
        return allocate_startup_block(size);
    if (probing && main_probe_active && arena_allocated && !stream_allocated &&
        size == 0x56cu && requested_arena <= UINT32_MAX - next_allocation) {
        stream_address = allocate_startup_block(size);
        if (!ef_decomp_memory_span(stream_address, size))
            fatal_unexpected("Views stream allocation outside guest RAM");
        stream_allocated = stream_address;
        return stream_address;
    }
    if (!probing || arena_allocated || size != requested_arena ||
        !ef_decomp_memory_span(next_allocation, size))
        fatal_unexpected("arena allocation (0xc3f70)");
    arena_allocated = 1;
    return next_allocation;
}

/* The original registers 0xe2a50 as a cleanup handler for the arena. Keep
 * the guest offset, not a truncated host function pointer. */
void guest_fn_9c3cf(uint32_t handler)
{
    if (x32_probe_active && handler != 0xe2a50u) {
        if (!probing || !main_probe_active)
            fatal_unexpected("X-32 cleanup outside startup");
        if (handler == 0x8b260u && clump_count == 2u) {
            if (push_handler_9c3cf(handler) != 0)
                fatal_unexpected("clump cleanup stack full");
        } else if (handler == 0xad8u && !x32_cleanup_hook && !arena_allocated)
            x32_cleanup_hook = handler;
        else if (handler == 0x000cd554u && !input_cleanup_hook &&
                 x32_cleanup_hook == 0xad8u && x32_virtual_timer &&
                 x32_timer_registrations == 1u)
            input_cleanup_hook = handler;
        else if (input_cleanup_hook) {
            /* After startup the menu modules register their own handlers
             * (0xcd6cc, 0xe42d8, ...) on the original cleanup stack. */
            if (push_handler_9c3cf(handler) != 0)
                fatal_unexpected("cleanup stack full");
        } else
            fatal_unexpected("X-32 cleanup registration order");
        return;
    }
    if (!probing || handler != 0xe2a50u || hook_registrations)
        fatal_unexpected("cleanup registration (0x9c3cf)");
    release_hook = handler;
    hook_registrations++;
}

/* The original 0xcd414 sends 0xed and then the LED mask to the keyboard
 * controller, waiting for a 0xfa response after each byte. This strictly
 * bounded probe has no real keyboard controller or installed IRQ1 handler. */
static uint8_t video_mode, vga_palette[768];
static unsigned dac_cursor;

/* Virtual VBE 1.2 adapter: 640x400 and 640x480 in 256 colours, one
 * 64 KiB read/write window at A000h, no linear frame buffer. The window
 * in guest RAM is exchanged with banked video memory on 4F05h. */
#define VESA_WINDOW_BYTES 0x10000u
#define VESA_VRAM_BYTES 0x80000u
static uint16_t vesa_mode;
static uint32_t vesa_bank;
static uint8_t vesa_vram[VESA_VRAM_BYTES];
/* Conventional memory handed out by the virtual INT 21h/48h. */
#define VIRTUAL_DOS_FIRST_SEGMENT 0x2000u
#define VIRTUAL_DOS_END_SEGMENT 0x9f00u
static uint32_t virtual_dos_next_segment = VIRTUAL_DOS_FIRST_SEGMENT;

/* Only the unchained sequencer setup (0xc3b8f) writes words; the probe
 * drives one chained 256-colour page. */
void guest_outpw_x(uint32_t port, uint32_t value)
{
    (void)value;
    if (port != 0x3c4u)
        fatal_unexpected("unexpected word port write");
    stop_at_guest_boundary(0xc3c8cu);
}

void guest_outp_x(uint32_t port, uint32_t value)
{
    if ((video_mode == 0x13u || vesa_mode != 0u) && x32_probe_active) {
        if (port == 0x3c8u) {
            dac_cursor = (value & 255u) * 3u;
            return;
        }
        if (port == 0x3c9u) {
            vga_palette[dac_cursor] = value & 63u;
            dac_cursor = (dac_cursor + 1u) % sizeof(vga_palette);
            return;
        }
    }
    /* AIL mode programs channel zero in mode 3 (0x36, low, high).
     * Capture the *requests* only; Linux never receives an out instruction. */
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_ail_callback && ail_irq_critical_count == 1u &&
        EF_U32(0x0017d7bau) == 2u && ail_pit_port_writes < 3u &&
        port == (ail_pit_port_writes == 0u ? 0x43u : 0x40u) &&
        value == (ail_pit_port_writes == 0u ? 0x36u : 0u)) {
        ++ail_pit_port_writes;
        return;
    }
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_ail_rate && ail_irq_critical_count == 0u &&
        ail_irq_critical_exited == 1u &&
        EF_U32(0x0017d7bau) == 3u &&
        ail_pit_port_writes >= 3u && ail_pit_port_writes < 6u &&
        port == (ail_pit_port_writes == 3u ? 0x43u : 0x40u) &&
        value == (ail_pit_port_writes == 3u ? 0x36u :
                  ail_pit_port_writes == 4u ? 0x3au : 0x5du)) {
        ++ail_pit_port_writes;
        return;
    }
    if (keyboard_irq_running && port == 0x20u && value == 0x20u)
        return; /* end of interrupt */
    if (!probing || !main_probe_active || port != 0x60u ||
        keyboard_ack_pending || keyboard_led_bytes >= 2u ||
        value != (keyboard_led_bytes == 0u ? 0xedu : 0u))
        fatal_unexpected("keyboard LED command during TACTCOM init");
    ++keyboard_led_bytes;
    keyboard_ack_pending = 1;
}

/* Virtual time. Each VGA status read advances half a 70 Hz frame, so one
 * recovered retrace wait (two reads) is one frame. A present that follows
 * no retrace wait (free-running loops such as the menu animation) also
 * takes one frame. The PIT interrupt runs
 * AIL's timer dispatch (library code, emulated here) at the programmed
 * period, and the BIOS tick at 0x46c advances at 18.2 Hz. */
#define VIRTUAL_RETRACE_READ_US 7143u
#define VIRTUAL_BIOS_TICK_US 54925u
static uint64_t virtual_time_us;
static uint64_t virtual_motion_read_us = UINT64_MAX;
static uint64_t virtual_time_budget_us = 600000000u; /* 10 virtual minutes */
static uint32_t virtual_pit_us, virtual_bios_us;
static int virtual_retrace_waited;
static void (*virtual_frame_hook)(void *);
static void *virtual_frame_hook_data;
static void (*virtual_tick_hook)(void *);
static void *virtual_tick_hook_data;
static void (*virtual_limit_hook)(void *);
static void *virtual_limit_hook_data;

void ef_decomp_set_present_hook(void (*hook)(void *), void *data)
{
    virtual_frame_hook = hook;
    virtual_frame_hook_data = data;
}

void ef_decomp_set_tick_hook(void (*hook)(void *), void *data)
{
    virtual_tick_hook = hook;
    virtual_tick_hook_data = data;
}

void ef_decomp_key_scan(uint8_t byte)
{
    if (keyboard_scan_tail - keyboard_scan_head < sizeof(keyboard_scan_queue))
        keyboard_scan_queue[keyboard_scan_tail++ % sizeof(keyboard_scan_queue)] = byte;
}

/* Raise IRQ 1 while scancodes wait and the game's handler is installed.
 * The handler drains every pending byte in one interrupt. */
static void deliver_keyboard_irq(void)
{
    if (!keyboard_irq_installed || keyboard_irq_running ||
        keyboard_scan_head == keyboard_scan_tail)
        return;
    keyboard_irq_running = 1;
    keyboard_irq_fe61f();
    keyboard_irq_running = 0;
}

void ef_decomp_set_time_limit_hook(void (*hook)(void *), void *data)
{
    virtual_limit_hook = hook;
    virtual_limit_hook_data = data;
}

void ef_decomp_set_virtual_time_budget(uint64_t us)
{
    virtual_time_budget_us = us;
}

uint64_t ef_decomp_virtual_time_us(void)
{
    return virtual_time_us;
}

static void run_ail_timer_handler(ef_addr32 handler)
{
    switch (handler) {
    case 0x000e28c4u: timer_tick_e28c4(); break;
    default: stop_at_guest_boundary(handler);
    }
}

static void virtual_pit_interrupt(uint32_t elapsed_us)
{
    /* AIL timer slots: handler 0x17d624, state 0x17d664 (2 = running),
     * period 0x17d6e4 and elapsed accumulator 0x17d6a4. Slots 0..14 are
     * claimable; slot 15 chains to the previous INT 8 at 18.2 Hz, which
     * advance_virtual_time models directly as the BIOS tick. */
    for (uint32_t i = 0; i < 15u; ++i) {
        uint32_t period = EF_U32(0x0017d6e4u + 4u * i);
        if (EF_U32(0x0017d664u + 4u * i) != 2u || period == 0u)
            continue;
        EF_U32(0x0017d6a4u + 4u * i) += elapsed_us;
        if (EF_U32(0x0017d6a4u + 4u * i) >= period) {
            EF_U32(0x0017d6a4u + 4u * i) -= period;
            run_ail_timer_handler(EF_U32(0x0017d624u + 4u * i));
        }
    }
}

static void advance_virtual_time(uint32_t us)
{
    uint32_t pit = EF_U32(0x0017d7b2u);
    virtual_time_us += us;
    if (virtual_time_budget_us != 0u && virtual_time_us > virtual_time_budget_us) {
        if (virtual_limit_hook)
            virtual_limit_hook(virtual_limit_hook_data);
        fatal_unexpected("virtual time budget exhausted");
    }
    if (virtual_tick_hook)
        virtual_tick_hook(virtual_tick_hook_data);
    deliver_keyboard_irq();
    virtual_bios_us += us;
    while (virtual_bios_us >= VIRTUAL_BIOS_TICK_US) {
        virtual_bios_us -= VIRTUAL_BIOS_TICK_US;
        ++EF_U32(g_runtime_segment_base + 0x46cu);
    }
    if (pit == 0u || pit > 1000000u)
        return;
    virtual_pit_us += us;
    while (virtual_pit_us >= pit) {
        virtual_pit_us -= pit;
        virtual_pit_interrupt(pit);
    }
}

static uint8_t *vga_window(void)
{
    return (uint8_t *)ef_decomp_memory_span(g_runtime_segment_base + 0xa0000u,
                                            VESA_WINDOW_BYTES);
}

int ef_decomp_capture_vga(uint8_t rgb[EF_DECOMP_CAPTURE_MAX], unsigned *width,
                          unsigned *height)
{
    const uint8_t *pixels;
    uint32_t count;
    if (video_mode == 0x13u && vesa_mode == 0u) {
        *width = 320u; *height = 200u;
        pixels = vga_window();
    } else if (vesa_mode == 0x100u || vesa_mode == 0x101u) {
        *width = 640u; *height = vesa_mode == 0x100u ? 400u : 480u;
        memcpy(vesa_vram + vesa_bank * VESA_WINDOW_BYTES, vga_window(), VESA_WINDOW_BYTES);
        pixels = vesa_vram;
    } else
        return 0;
    count = *width * *height;
    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t *c = vga_palette + 3u * pixels[i];
        for (int k = 0; k < 3; ++k)
            rgb[3u * i + (uint32_t)k] = (uint8_t)((c[k] << 2) | (c[k] >> 4));
    }
    return 1;
}

const uint8_t *ef_decomp_vga_palette(void)
{
    return vga_palette;
}

uint32_t native_dos_alloc(uint32_t paragraphs)
{
    uint32_t segment = virtual_dos_next_segment;
    if (!x32_probe_active)
        fatal_unexpected("DOS allocation before X-32 reconstruction");
    if (paragraphs > VIRTUAL_DOS_END_SEGMENT - segment)
        return 0u;
    virtual_dos_next_segment += paragraphs;
    memset(ef_decomp_memory_span(g_runtime_segment_base + segment * 16u, paragraphs * 16u),
           0, paragraphs * 16u);
    return segment;
}

static uint8_t *real_mode_buffer(uint32_t segment, uint32_t offset, uint32_t length)
{
    uint8_t *buffer = (uint8_t *)ef_decomp_memory_span(
        g_runtime_segment_base + segment * 16u + offset, length);
    if (!buffer)
        fatal_unexpected("VESA buffer outside conventional memory");
    return buffer;
}

static void put16(uint8_t *p, uint32_t value) { p[0] = (uint8_t)value; p[1] = (uint8_t)(value >> 8); }

/* Returns the VBE status for AX; EBX/ECX/EDX results go through OUT/PARAM. */
static uint32_t virtual_vesa_bios(const uint32_t in[7], uint32_t out[7], uint32_t function)
{
    uint32_t param = in[3];
    uint32_t es = EF_U16(param + 4u), di = in[5] & 0xffffu;
    uint32_t cx = in[2] & 0xffffu;
    uint8_t *info;
    switch (function) {
    case 0x4f00u: /* controller information, mode list at +0x100 */
        info = real_mode_buffer(es, di, 0x200u);
        memset(info, 0, 0x200u);
        memcpy(info, "VESA", 4u);
        put16(info + 4u, 0x0102u);
        put16(info + 0x0eu, di + 0x100u);
        put16(info + 0x10u, es);
        put16(info + 0x12u, VESA_VRAM_BYTES >> 16);
        put16(info + 0x100u, 0x100u);
        put16(info + 0x102u, 0x101u);
        put16(info + 0x104u, 0xffffu);
        return 0x4fu;
    case 0x4f01u: /* mode information */
        if (cx != 0x100u && cx != 0x101u)
            return 0x14fu;
        info = real_mode_buffer(es, di, 0x100u);
        memset(info, 0, 0x100u);
        put16(info, 0x1bu);        /* supported, info, colour, graphics */
        info[2] = 7u;              /* window A: exists, readable, writable */
        put16(info + 4u, 64u);     /* granularity in KiB */
        put16(info + 6u, 64u);     /* window size in KiB */
        put16(info + 8u, 0xa000u);
        put16(info + 0x10u, 640u);
        put16(info + 0x12u, 640u);
        put16(info + 0x14u, cx == 0x100u ? 400u : 480u);
        info[0x16] = 8u; info[0x17] = 16u; info[0x18] = 1u;
        info[0x19] = 8u; info[0x1a] = 1u; info[0x1b] = 4u;
        info[0x1e] = 1u;
        return 0x4fu;
    case 0x4f02u: /* set mode; bit 15 keeps memory */
        if ((in[1] & 0x3fffu) != 0x100u && (in[1] & 0x3fffu) != 0x101u)
            return 0x14fu;
        vesa_mode = (uint16_t)(in[1] & 0x3fffu);
        vesa_bank = 0u;
        if (!(in[1] & 0x8000u)) {
            memset(vesa_vram, 0, sizeof(vesa_vram));
            memset(vga_window(), 0, VESA_WINDOW_BYTES);
        }
        return 0x4fu;
    case 0x4f05u: { /* window control, BH=0 set, BL=0 window A, DX bank */
        uint32_t bank = EF_U32(param + 14u) & 0xffffu;
        if ((in[1] & 0xffffu) != 0u || bank >= VESA_VRAM_BYTES / VESA_WINDOW_BYTES)
            return 0x14fu;
        memcpy(vesa_vram + vesa_bank * VESA_WINDOW_BYTES, vga_window(), VESA_WINDOW_BYTES);
        vesa_bank = bank;
        memcpy(vga_window(), vesa_vram + vesa_bank * VESA_WINDOW_BYTES, VESA_WINDOW_BYTES);
        return 0x4fu;
    }
    case 0x4f06u: /* logical scan line: BL=0 sets CX pixels */
        if ((in[1] & 0xffu) != 0u || vesa_mode == 0u)
            return 0x14fu;
        out[1] = (in[1] & 0xffff0000u) | cx;
        out[2] = (in[2] & 0xffff0000u) | cx;
        EF_U32(param + 14u) = VESA_VRAM_BYTES / cx;
        return 0x4fu;
    default:
        fatal_unexpected("unsupported VESA BIOS function");
    }
    return 0x14fu;
}

static void virtual_present(void)
{
    if (!virtual_retrace_waited)
        advance_virtual_time(2u * VIRTUAL_RETRACE_READ_US);
    virtual_retrace_waited = 0;
    if (virtual_frame_hook)
        virtual_frame_hook(virtual_frame_hook_data);
}

uint32_t guest_inp_x(uint32_t port)
{
    /* The headless display completes each presentation synchronously.
     * Report retrace with display-enable bit zero for both VGA polls. */
    if (probing && main_probe_active && port == 0x3dau) {
        advance_virtual_time(VIRTUAL_RETRACE_READ_US);
        virtual_retrace_waited = 1;
        return 8u;
    }
    if (keyboard_irq_running && (port == 0x60u || port == 0x64u)) {
        int pending = keyboard_scan_head != keyboard_scan_tail;
        if (port == 0x64u)
            return pending ? 1u : 0u;
        if (!pending)
            return 0u;
        return keyboard_scan_queue[keyboard_scan_head++ % sizeof(keyboard_scan_queue)];
    }
    if (!probing || !main_probe_active ||
        (port != 0x64u && port != 0x60u))
        fatal_unexpected("keyboard controller read during TACTCOM init");
    if (port == 0x64u)
        return keyboard_ack_pending ? 1u : 0u;
    if (!keyboard_ack_pending)
        fatal_unexpected("keyboard acknowledgement without pending byte");
    keyboard_ack_pending = 0;
    return 0xfau;
}

/* The X-32 probe uses synthetic CS/DS selectors. Normal TACTCOM's pool is
 * intentionally left uninitialized; these selectors are not real LDT IDs. */
uint32_t guest_seg_x(uint32_t which)
{
    /* segread order: ES, CS, SS, DS, FS, GS. In the flat model ES and SS
     * equal DS; FS and GS hold no selector the native build models. */
    if (!probing || !main_probe_active || which > 5u)
        fatal_unexpected("unmodeled protected-mode selector");
    if (which >= 4u)
        return 0u;
    return x32_probe_active ? (which == 1u ? 0x1234u : 0x5678u) : 0u;
}

/* Called only by native GCC's recovered 0x628, *before* its first write.
 * This preserves the normal main probe's pre-CRT halt at 0x628. */
void ef_decomp_x32_request_guard(uint32_t first, uint32_t second, int32_t third)
{
    if (x32_probe_active)
        return;
    if (!probing || !main_probe_active || first != 0x000fe61fu ||
        second != 0u || third != 0xd5 ||
        keyboard_led_bytes != 2u || keyboard_ack_pending ||
        EF_U32(0x00196144u) != 0u)
        fatal_unexpected("TACTCOM first request slot before CRT initialization");
    stop_at_guest_boundary(0x00000628u);
}

/* Start of the real pre-main sequence: X-32's block selector and a six-byte
 * far jump stub are represented by deterministic *guest* addresses. */
uint32_t guest_fn_a60(void)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        EF_U8(0x00132a98u) != 1u)
        fatal_unexpected("X-32 far-stub block selector (0xa60)");
    return 0x80u;
}

uint32_t guest_fn_510(uint32_t size)
{
    if (!probing || !main_probe_active || !x32_probe_active || size != 6u ||
        !ef_decomp_memory_span(0x00400100u, 6u))
        fatal_unexpected("X-32 far-stub allocation (0x510)");
    return 0x00400100u;
}

uint32_t guest_fn_604_x(uint32_t source)
{
    if (!probing || !main_probe_active || !x32_probe_active)
        fatal_unexpected("X-32 far-stub selector (0x604)");
    if (source == 0x00400100u)
        return 0x00034000u;
    if (source - g_runtime_segment_base >= EF_DECOMP_DOS_SIZE)
        fatal_unexpected("real-mode pointer outside conventional memory (0x604)");
    return encode_runtime_segment_offset(source);
}

void guest_fn_a9c(uint32_t block, uint32_t selector)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        block != 0x80u || selector != 0x00034000u)
        fatal_unexpected("X-32 far-stub selector assignment (0xa9c)");
}

/* Real 0x9c220 dispatches INT 21h, AX=0x252B, EBX=0x501. The default
 * probe halts after the first packed request write. Only the explicitly
 * selected virtual-registry probe acknowledges the remaining eight requests
 * in a private table; no DOS or host vectors are installed. */
static uint32_t read_x32_packed_dword(uint32_t address)
{
    return (uint32_t)EF_U8(address)
         | ((uint32_t)EF_U8(address + 1u) << 8)
         | ((uint32_t)EF_U8(address + 2u) << 16)
         | ((uint32_t)EF_U8(address + 3u) << 24);
}

uint32_t EF_CDECL guest_fn_9c220(uint32_t address, uint32_t selector,
                                 uint32_t length)
{
    static const uint32_t expected[11][3] = {
        { 0x000002b0u, 0x1234u, 0xb70u },
        { 0x0009be0du, 0x1234u, 0x1fu },
        { 0x0009c430u, 0x1234u, 0x1fu },
        { 0x0009c438u, 0x1234u, 0x1fu },
        { 0x0009c446u, 0x1234u, 0x1fu },
        { 0x0009c461u, 0x1234u, 0x1fu },
        { 0x0009c47au, 0x1234u, 0x1ffu },
        { 0x00000222u, 0x1234u, 0xfu },
        { 0x00120cd4u, 0x5678u, 2u },
        { 0x000fe61fu, 0x1234u, 0xd5u },
        { 0x0041f833u, 0x5678u, 0x118u },
    };
    uint32_t index = x32_request_count;
    uint32_t slot;
    if (!probing || !main_probe_active || !x32_probe_active ||
        index >= (x32_virtual_input ? 11u : 9u) ||
        address != expected[index][0] ||
        selector != expected[index][1] || length != expected[index][2])
        fatal_unexpected("X-32 vector request sequence (0x9c220)");
    slot = 15u - index;
    if (EF_U32(0x00196144u) != slot ||
        EF_U8(0x00195fb0u + slot) != slot ||
        read_x32_packed_dword(0x00196022u + slot * 10u) != address ||
        EF_U16(0x00196026u + slot * 10u) != selector ||
        read_x32_packed_dword(0x00196028u + slot * 10u) != length)
        fatal_unexpected("packed X-32 vector record (0x9c220)");
    x32_requests[index].address = address;
    x32_requests[index].selector = selector;
    x32_requests[index].length = length;
    ++x32_request_count;
    if (!x32_virtual_vectors)
        stop_at_guest_boundary(0x0009c220u);
    /* Explicitly opt-in virtual registry: no host IRQ/vector hook exists.
     * This is not evidence that DOS would accept AX=252Bh with these args. */
    return 0u;
}

void ef_decomp_x32_before_traps(void)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_vectors || x32_request_count != 9u)
        fatal_unexpected("unexpected X-32 trap setup entry");
    if (!x32_virtual_traps)
        stop_at_guest_boundary(0x0009c8b4u);
}

/* Original 0x9c8bd..0x9c8d1 copies ESP, SS and DS before switching DS to
 * CS. Native64 cannot obtain that 32-bit protected-mode caller context.
 * Values below are deliberately synthetic and have no host side effects. */
void ef_decomp_x32_trap_context(uint32_t *esp, uint16_t *ss, uint16_t *ds)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_vectors || !x32_virtual_traps ||
        x32_request_count != 9u || x32_trap_count != 0u)
        fatal_unexpected("X-32 trap context outside virtual-only probe");
    *esp = EF_DECOMP_RAM_SIZE - 0x1000u;
    *ss = 0x9abcu;
    *ds = 0x5678u;
}

/* This records the eight original AX=2533h descriptions; it never performs
 * INT 21h, changes the host's interrupt handlers, or reports DOS success. */
void ef_decomp_x32_virtual_trap(uint32_t vector, uint32_t handler)
{
    static const uint8_t expected[8] = { 3u, 6u, 9u, 10u, 11u, 12u, 13u, 14u };
    uint32_t index = x32_trap_count;
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_vectors || !x32_virtual_traps ||
        x32_request_count != 9u || index >= 8u ||
        vector != expected[index] ||
        handler != (index == 0u ? 0x0009c908u : 0x0009c909u) ||
        EF_U32(0x00132a9cu) != 0xd68u ||
        EF_U32(0x00132aa0u) != EF_DECOMP_RAM_SIZE - 0x1000u ||
        EF_U16(0x00132aa4u) != 0x9abcu ||
        EF_U16(0x00132aa6u) != 0x5678u)
        fatal_unexpected("X-32 virtual trap registration (0x9c8b4)");
    x32_traps[index].vector = vector;
    x32_traps[index].handler = handler;
    ++x32_trap_count;
}

void ef_decomp_x32_after_initializer(void)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_vectors || !x32_virtual_traps ||
        x32_request_count != 9u || x32_trap_count != 8u)
        fatal_unexpected("X-32 initializer returned without eight trap requests");
    if (!x32_virtual_input)
        stop_at_guest_boundary(0x00000f43u);
}

static int installing_fpe_vector(uint32_t source)
{
    return probing && main_probe_active && x32_probe_active &&
           x32_virtual_timer && x32_input_returns == 1u &&
           x32_timer_registrations == 1u && source == 0x75u &&
           EF_U32(0x00196140u) == 6u &&
           read_x32_packed_dword(0x001960c4u + 6u * 14u) == source;
}

uint64_t dos_call_2502_348(uint32_t vector)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_vectors || vector != 0x75u ||
        x32_timer_registrations != 1u || EF_U32(0x00196140u) != 7u)
        fatal_unexpected("X-32 floating-point vector query");
    return FPE_PROTECTED_VECTOR;
}

uint32_t x32_fpe_data_selector(void) { return guest_seg_x(3u); }
uint32_t x32_fpe_code_selector(void) { return guest_seg_x(1u); }

/* The strict cold-input continuation stops before the DOS AX=2503h call.
 * A separately opt-in timer probe feeds synthetic return values to the
 * recovered 0x734 source, without emulating an X-32 interrupt. */
uint32_t guest_fn_324(uint32_t source)
{
    if (installing_fpe_vector(source))
        return FPE_REAL_VECTOR;
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_input && x32_virtual_traps && x32_request_count == 11u &&
        x32_trap_count == 8u && source == 9u &&
        EF_U32(0x00196144u) == 5u &&
        EF_U32(0x00196140u) == 7u &&
        read_x32_packed_dword(0x001960c4u + 7u * 14u) == 9u &&
        EF_U32(0x0041f828u) == 6u &&
        EF_U32(0x0041f82cu) == 5u &&
        EF_U16(0x000fe624u) == 0x5678u &&
        keyboard_led_bytes == 2u && !keyboard_ack_pending) {
        if (x32_virtual_timer)
            return 0x2468u; /* synthetic AX=2503h result */
        stop_at_guest_boundary(0x00000324u);
    }
    fatal_unexpected("X-32 timer source (0x324)");
    return 0u;
}
uint64_t guest_fn_348(uint32_t source)
{
    if (installing_fpe_vector(source) &&
        read_x32_packed_dword(0x001960c8u + 6u * 14u) == FPE_REAL_VECTOR)
        return FPE_PROTECTED_VECTOR;
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_timer && x32_virtual_input && source == 9u &&
        read_x32_packed_dword(0x001960c8u + 7u * 14u) == 0x2468u &&
        x32_timer_registrations == 0u)
        return UINT64_C(0xabcd12345678); /* synthetic AX=2502h return */
    fatal_unexpected("X-32 timer source (0x348)");
    return 0u;
}
void guest_fn_484(uint32_t source, uint32_t high,
                  uint32_t flags, uint32_t selector)
{
    if (installing_fpe_vector(source) &&
        high == (FPE_PROTECTED_VECTOR >> 32) &&
        flags == 0x9c358u && selector == guest_seg_x(1u) &&
        g_fpe_handler_data_selector == guest_seg_x(3u) &&
        EF_U16(0x001960d0u + 6u * 14u) == high &&
        read_x32_packed_dword(0x001960ccu + 6u * 14u) ==
            (uint32_t)FPE_PROTECTED_VECTOR) {
        ++x32_timer_registrations;
        return;
    }
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_timer && x32_virtual_input &&
        x32_timer_registrations == 0u && source == 9u &&
        high == 0xabcdu && flags == 0x000fe61fu && selector == 0x1234u &&
        EF_U32(0x00196140u) == 7u &&
        read_x32_packed_dword(0x001960c4u + 7u * 14u) == 9u &&
        read_x32_packed_dword(0x001960c8u + 7u * 14u) == 0x2468u &&
        read_x32_packed_dword(0x001960ccu + 7u * 14u) == 0x12345678u &&
        EF_U16(0x001960d0u + 7u * 14u) == 0xabcdu) {
        ++x32_timer_registrations;
        keyboard_irq_installed = 1;
        return;
    }
    fatal_unexpected("X-32 timer installation (0x484)");
}

/* The real 0xcd4d4 returns at 0xcd550. Check its final guest writes only
 * in the virtual-timer mode; the other probes still stop at their original
 * unsupported guest boundaries. */
void ef_decomp_x32_after_input(void)
{
    if (!x32_probe_active)
        return;
    /* Main control re-enters with the keyboard already installed. */
    if (x32_input_returns == 1u && clump_count == 2u &&
        x32_timer_registrations == 2u && EF_U8(0x0015b72eu) == 1u)
        return;
    if (!probing || !main_probe_active || !x32_virtual_timer ||
        x32_timer_registrations != 1u ||
        x32_cleanup_hook != 0xad8u || input_cleanup_hook != 0x000cd554u ||
        EF_U8(0x0015b72eu) != 1u || EF_U32(0x0041f824u) != 7u)
        fatal_unexpected("completed X-32 cold input initializer");
    ++x32_input_returns;
    if (!x32_virtual_tactcom)
        stop_at_guest_boundary(0x000cd550u);
}

/* AH=1Ah/2Fh set and get the disk transfer area; AH=4Eh/4Fh find first and
 * next. The search state lives in the reserved first bytes of the area. */
static int guest_dos_find(uint32_t in, uint32_t out)
{
    static uint32_t transfer_area, search;
    const uint32_t function = EF_U32(in) & 0xff00u;
    char pattern[256];
    uint8_t *dta;
    uint32_t error = 0u, i;
    int count;

    if (function != 0x1a00u && function != 0x2f00u && function != 0x4e00u && function != 0x4f00u)
        return 0;
    memset(ef_decomp_memory_span(out, 28u), 0, 28u);
    EF_U32(out) = EF_U32(in);
    if (function == 0x1a00u) {
        transfer_area = EF_U32(in + 12u);
        return 1;
    }
    if (function == 0x2f00u) {
        EF_U32(out + 4u) = transfer_area;
        return 1;
    }
    if (!(dta = ef_decomp_memory_span(transfer_area, 43u)))
        fatal_unexpected("DOS disk transfer area");
    if (function == 0x4e00u) {
        const uint32_t name = EF_U32(in + 12u);
        for (i = 0u; i < sizeof(pattern) - 1u && EF_U8(name + i) != 0u; ++i)
            pattern[i] = (char)EF_U8(name + i);
        pattern[i] = 0;
        count = ef_decomp_files_find_first(pattern, EF_U32(in + 8u) & 0xffu);
        ++search;
        EF_U32(transfer_area) = search;
        EF_U32(transfer_area + 4u) = 0u;
        if (count < 0)
            error = 3u; /* path not found */
    } else if (EF_U32(transfer_area) != search) {
        error = 18u;
    }
    if (error == 0u && ef_decomp_files_find_entry((int)EF_U32(transfer_area + 4u), dta) != 0)
        error = 18u; /* no more files */
    if (error != 0u) {
        EF_U32(out) = error;
        EF_U32(out + 24u) = 1u;
    } else {
        ++EF_U32(transfer_area + 4u);
    }
    return 1;
}

void guest_dos_int_x(uint32_t interrupt, uint32_t in,
                     uint32_t out, uint32_t sregs)
{
    (void)sregs;
    /* X-32 AX=3508h heap growth (docs/x32-services.md): round ECX up to
     * a page, refuse requests at or above the ceiling, never shrink, and
     * return the heap end in ECX with carry clear. */
    if (interrupt == 0x21u && (EF_U32(in) & 0xffffu) == 0x3508u) {
        uint32_t requested = EF_U32(in + 8u);
        uint32_t rounded = requested > 0xfffff000u ? 0u : (requested + 0xfffu) & ~0xfffu;
        memset(ef_decomp_memory_span(out, 28u), 0, 28u);
        if (rounded == 0u || rounded >= NATIVE_HEAP_CEILING) {
            EF_U32(out + 24u) = 1u;
            return;
        }
        if (rounded > native_heap_end)
            native_heap_end = rounded;
        EF_U32(out) = 0xc0000000u;
        EF_U32(out + 8u) = native_heap_end;
        return;
    }
    /* AH=68h commit file (0xf44): host writes are not buffered by DOS,
     * so the flush always succeeds with carry clear. */
    if (interrupt == 0x21u && (EF_U32(in) & 0xff00u) == 0x6800u) {
        memset(ef_decomp_memory_span(out, 28u), 0, 28u);
        EF_U32(out) = EF_U32(in);
        return;
    }
    /* AH=2Ah get date and AH=2Ch get time from the host clock: CX year,
     * DH month, DL day, AL weekday; CH hour, CL minute, DH second, DL
     * hundredths. Both leave carry clear. */
    if (interrupt == 0x21u && ((EF_U32(in) & 0xff00u) == 0x2a00u ||
                               (EF_U32(in) & 0xff00u) == 0x2c00u)) {
        time_t now = time(NULL);
        const struct tm *host = localtime(&now);
        struct tm local;
        if (!host)
            fatal_unexpected("host clock for DOS date/time");
        local = *host;
        memset(ef_decomp_memory_span(out, 28u), 0, 28u);
        if ((EF_U32(in) & 0xff00u) == 0x2a00u) {
            EF_U32(out) = (EF_U32(in) & 0xffffff00u) | (uint32_t)local.tm_wday;
            EF_U32(out + 8u) = (uint32_t)(local.tm_year + 1900);
            EF_U32(out + 12u) = ((uint32_t)(local.tm_mon + 1) << 8) | (uint32_t)local.tm_mday;
        } else {
            EF_U32(out) = EF_U32(in);
            EF_U32(out + 8u) = ((uint32_t)local.tm_hour << 8) | (uint32_t)local.tm_min;
            EF_U32(out + 12u) = (uint32_t)local.tm_sec << 8;
        }
        return;
    }
    if (interrupt == 0x21u && ef_decomp_files_enabled() && guest_dos_find(in, out))
        return;
    fatal_unexpected("DOS interrupt services before X-32 reconstruction");
}

/* Bind the original call to the actually recovered C implementation. */
void guest_fn_e2a1c(void)
{
    if (!probing)
        fatal_unexpected("arena reset (0xe2a1c)");
    reset_buffer_e2a1c();
}

void guest_fn_b3fb0(uint32_t destination, uint32_t value, uint32_t count)
{
    void *span;
    if (!probing || !(span = ef_decomp_memory_span(destination, count)))
        fatal_unexpected("bounded guest fill (0xb3fb0)");
    memset(span, (int)(uint8_t)value, count);
}

static void stop_at_guest_boundary(uint32_t address)
{
    if (!main_probe_active)
        fatal_unexpected("game entry boundary outside a main probe");
    main_boundary_address = address;
    longjmp(main_boundary, 1);
}

void ef_native_boundary_stop(uint32_t address)
{
    stop_at_guest_boundary(address);
}

/* Probe-only X-32 350Bh memory accounting.  This models the remaining
 * bounded host-owned guest RAM after the recovered game arena; it is not
 * claimed to match the original extender's total heap or swap policy. */
/* X-32 selectors whose base the game sets with 3503h. Natively they
 * address flat guest RAM: FS-relative texture reads use the base of the
 * selector that platform_select_texture_window loaded. */
static struct { uint16_t selector; uint32_t base; } x32_selector_bases[8];
static unsigned x32_selector_base_count;
static uint32_t texture_window_base;

static int set_x32_selector_base(uint16_t selector, uint32_t base)
{
    unsigned i;
    for (i = 0; i < x32_selector_base_count; ++i)
        if (x32_selector_bases[i].selector == selector)
            break;
    if (i == x32_selector_base_count) {
        if (i == sizeof(x32_selector_bases) / sizeof(x32_selector_bases[0]))
            return 0;
        x32_selector_base_count++;
    }
    x32_selector_bases[i].selector = selector;
    x32_selector_bases[i].base = base;
    return 1;
}

void platform_select_texture_window(uint16_t selector)
{
    unsigned i;
    for (i = 0; i < x32_selector_base_count; ++i) {
        if (x32_selector_bases[i].selector == selector) {
            texture_window_base = x32_selector_bases[i].base;
            return;
        }
    }
    fatal_unexpected("texture window selector without a 3503h base");
}

/* Native stand-ins for the X-32 selector services. The flat native data
 * segment has base 0; new selectors are numbered from 0x100. */
#define NATIVE_DATA_SELECTOR 0x0017u
static uint16_t next_native_selector = 0x0100u;

uint16_t platform_data_selector(void)
{
    return NATIVE_DATA_SELECTOR;
}

/* 0xb98: allocate a selector (3501h), set its base (3503h) and limit
 * (3505h); the limit is not enforced natively. */
uint32_t guest_fn_b98(uint32_t base, uint32_t limit)
{
    uint16_t selector = next_native_selector;
    (void)limit;
    next_native_selector = (uint16_t)(next_native_selector + 8u);
    if (!set_x32_selector_base(selector, base))
        fatal_unexpected("too many X-32 selector bases (3501h)");
    return (uint32_t)(int32_t)(int16_t)selector;
}

/* 0xc4c: segment base (3504h). */
uint32_t guest_fn_c4c(int16_t selector)
{
    unsigned i;
    if ((uint16_t)selector == NATIVE_DATA_SELECTOR)
        return 0;
    for (i = 0; i < x32_selector_base_count; ++i)
        if (x32_selector_bases[i].selector == (uint16_t)selector)
            return x32_selector_bases[i].base;
    fatal_unexpected("X-32 3504h for an unknown selector");
    return 0;
}

/* 0xfcbb0 / 0xfcc20 hook the divide-error vector so a fault in the span
 * code resumes at a recovery address (remap_handler_c4310). The native
 * build installs no fault handler; both return their remover address. */
uint32_t guest_fn_fcbb0(void)
{
    EF_U16(0x0017bf74u) = 0;
    return 0x000fcbe6u;
}

uint32_t guest_fn_fcc20(void)
{
    EF_U16(0x0017bf74u) = 0;
    return 0x000fcc56u;
}

/* IDIV EBX for the texture span drawers: the quotient of EDX:EAX by
 * DIVISOR. The original raises a divide error when the divisor is zero or
 * the quotient does not fit; the native build stops there instead. */
uint32_t texture_idiv(uint32_t low, uint32_t high, uint32_t divisor)
{
    int64_t dividend = (int64_t)(((uint64_t)high << 32) | low);
    int64_t quotient;

    if (divisor == 0u || (dividend == INT64_MIN && (int32_t)divisor == -1))
        fatal_unexpected("texture span divide error");
    quotient = dividend / (int32_t)divisor;
    if (quotient < INT32_MIN || quotient > INT32_MAX)
        fatal_unexpected("texture span divide overflow");
    return (uint32_t)quotient;
}

uint8_t texture_byte_fs(uint32_t offset)
{
    return EF_U8(texture_window_base + offset);
}

/* Sound device helpers used by show_menu_value_8018c. */
uint8_t guest_fn_d70a0(uint32_t value)
{
    return (uint8_t)claim_device_slot_d70a0((uint8_t)value);
}

void ui_control_update(uint32_t arg_a, uint32_t arg_d, uint32_t arg_b, uint32_t arg_c)
{
    start_sample_d7158(arg_a, arg_d, arg_b, arg_c);
}

void ui_report_out_of_range(int32_t index)
{
    (void)index;
    stop_at_guest_boundary(EF_U32(0x00132a74u));
}

void guest_fn_2b0(ef_addr32 request, ef_addr32 result)
{
    uint32_t used = next_allocation + requested_arena;
    if (probing && main_probe_active && request == 0x00196148u &&
        result == request && EF_U32(request) == 0x3503u) {
        if (!set_x32_selector_base((uint16_t)EF_U32(0x0019614cu), EF_U32(0x00196150u)))
            fatal_unexpected("too many X-32 selector bases (3503h)");
        EF_U32(0x00196160u) = 0;
        return;
    }
    if (pool_handlers)
        used += startup_blocks[0].bytes;
    if (!probing || !main_probe_active || !arena_allocated ||
        request != 0x00196148u || result != request ||
        EF_U32(request) != 0x350bu || used > EF_DECOMP_RAM_SIZE)
        fatal_unexpected("X-32 350Bh (0x2b0)");
    EF_U32(result) = EF_DECOMP_RAM_SIZE - used;
    EF_U32(0x00196160u) = 0;
}

void ui_report_missing_record(ef_addr32 message)
{
    if (message == 0x191568u)
        stop_at_guest_boundary(0xeaaf4u);
    fatal_unexpected("X-32 350Bh returned an error");
}

void guest_report_parser_enum_error(ef_addr32 format, ef_addr32 token, uint32_t context)
{
    if (token == 0x4644f0u && !context) {
        if (format == 0x19158cu)
            stop_at_guest_boundary(0xeabe8u);
        if (format == 0x191550u)
            stop_at_guest_boundary(0xeaab0u);
    }
    {
        const char *text = (const char *)ef_decomp_memory_span(format, 0x80u);
        fprintf(stderr, "ef2000-decomp: game error 0x%08x \"%.*s\" (0x%08x, 0x%08x)\n",
                format, text && memchr(text, 0, 0x80u) ? (int)strlen(text) : 0,
                text ? text : "", token, context);
    }
    fatal_unexpected("game error report");
}

void guest_string_copy(ef_addr32 dest, ef_addr32 src)
{
    if (!probing || !main_probe_active)
        fatal_unexpected("guest string copy outside TACTCOM probe");
    (void)copy_string_9d749(dest, src);
}

void guest_fn_cd12e(ef_addr32 format, uint32_t string_arg, uint32_t unused)
{
    const char *fmt;
    const char *arg;
    const char *end;
    const char *percent;
    if (!probing || !main_probe_active || format != 0x0018a810u || unused != 0)
        fatal_unexpected("TACTCOM memory diagnostic (0xcd12e)");
    fmt = (const char *)ef_decomp_memory_span(format, 128);
    arg = (const char *)ef_decomp_memory_span(string_arg, 40);
    if (!fmt || !arg || !(end = memchr(fmt, 0, 128)) ||
        !(percent = memchr(fmt, '%', (size_t)(end - fmt))) ||
        percent + 1 >= end || percent[1] != 's' ||
        memchr(percent + 2, '%', (size_t)(end - percent - 2)) ||
        !memchr(arg, 0, 40))
        fatal_unexpected("unsupported TACTCOM diagnostic format");
    fwrite(fmt, 1, (size_t)(percent - fmt), stdout);
    fputs(arg, stdout);
    fwrite(percent + 2, 1, (size_t)(end - percent - 2), stdout);
}

uint32_t guest_tail_fa8a0(uint32_t stream)
{
    if (!probing || !main_probe_active || stream != 0x0016043eu)
        fatal_unexpected("TACTCOM stdout flush (0xfa8a0)");
    return fflush(stdout) == 0 ? 0 : UINT32_MAX;
}

int32_t guest_fn_10ddf7_s(void)
{
    return fflush(NULL) == 0 ? 0 : -1;
}

void guest_tactcom_low_memory_8b417(ef_addr32 required, ef_addr32 missing)
{
    (void)required;
    (void)missing;
    stop_at_guest_boundary(0x8b417u);
}

uint32_t guest_fn_9c858_arg(uint32_t name)
{
    const char *text = (const char *)ef_decomp_memory_span(name, 0x40u);
    if (!probing || !main_probe_active || !text || !memchr(text, 0, 0x40u))
        fatal_unexpected("getenv name (0x9c858)");
    return getenv_9c858(name);
}

void guest_fn_eb478(ef_addr32 text)
{
    /* In-place strlwr; pathnames and parser keys from the menu scripts. */
    const char *string = (const char *)ef_decomp_memory_span(text, 0x100u);
    if (!probing || !main_probe_active || !string || !memchr(string, 0, 0x100u))
        fatal_unexpected("TACTCOM pathname lowercase (0xeb478)");
    (void)lowercase_string(text);
}

uint32_t guest_tactcom_file_probe_8b45a(ef_addr32 path)
{
    const char *name;
    uint32_t size;
    if (!probing || !main_probe_active || path != TACTCOM_PROBE_FRAME + 0xa0u ||
        !(name = (const char *)ef_decomp_memory_span(path, 0x50u)) ||
        !memchr(name, 0, 0x50u))
        fatal_unexpected("TACTCOM resource pathname before file probe");
    printf("TACTCOM first resource pathname: %s\n", name);
    if (EF_U32(0x00132ab4u) != 0x0009cb20u)
        fatal_unexpected("unexpected startup file callback at 0x132ab4");
    size = find_in_archives_9cb20(path);
    printf("TACTCOM first resource payload size: %u bytes\n", size);
    return size;
}

void guest_tactcom_missing_resource_8b464(ef_addr32 message)
{
    const char *format;
    const char *end;
    if (message != 0x00132884u || EF_U32(0x00132a74u) != 0x000ea50cu)
        fatal_unexpected("unexpected TACTCOM missing-resource diagnostic");

    /* Original 0xea50c is a variadic formatter backed by Watcom's 32-bit
     * stack. This one call has no variadic arguments; copy the literal into
     * guest RAM and route its would-be file log to stderr (read-only host).
     * Preserve the original reentry latch and 0xeb448 message dispatcher. */
    format = (const char *)ef_decomp_memory_span(message, 256u);
    if (!probing || !main_probe_active || !format ||
        !(end = memchr(format, 0, 256u)) ||
        memchr(format, '%', (size_t)(end - format)) ||
        !ef_decomp_memory_span(TACTCOM_LOG_FRAME, 256u))
        fatal_unexpected("unsupported TACTCOM log format (0xea50c)");
    EF_U8(0x00160638u)++;
    if ((int8_t)EF_U8(0x00160638u) != 1)
        return;
    (void)copy_string_9d749(TACTCOM_LOG_FRAME, message);
    report_dos_message((const char *)ef_decomp_memory_span(TACTCOM_LOG_FRAME, 256u));
    enter_handler_eb448(TACTCOM_LOG_FRAME);
}

void guest_fn_eb25a(uint32_t page)
{
    if (!probing || !main_probe_active || page != UINT32_MAX ||
        EF_U32(0x00160a24u) != TACTCOM_LOG_FRAME)
        fatal_unexpected("TACTCOM diagnostic page switch (0xeb25a)");
    stop_at_guest_boundary(0x000eb25au);
}

void guest_fn_9cfdc_w(uint32_t name)
{
    if (!probing || !main_probe_active)
        fatal_unexpected("options handler selection outside main probe");
    select_handlers_9cfdc(name);
}

static size_t clump_string_length(ef_addr32 address);

void guest_fn_9ca57(ef_addr32 dst, ef_addr32 src)
{
    if (x32_probe_active && dst == 0x004644f0u) {
        const char *path = ef_decomp_memory_span(dst, 0x90u);
        const char *part = ef_decomp_memory_span(src, 0x90u);
        if (!path || !part || !memchr(path, 0, 0x90u) || !memchr(part, 0, 0x90u) ||
            strlen(path) + strlen(part) >= 0x90u)
            stop_at_guest_boundary(0xeabe8u);
        (void)strcat_9ca57(dst, src);
        return;
    }
    if (initializing_pool) {
        /* The renderer initializer builds the colour table path. */
        (void)strcat_9ca57(dst, src);
        return;
    }
    if (clump_descriptor && dst == CLUMP_PATH) {
        if (clump_string_length(dst) + clump_string_length(src) >= 80u)
            stop_at_guest_boundary(0xea270u);
        (void)strcat_9ca57(dst, src);
        return;
    }
    if (!probing || !main_probe_active)
        fatal_unexpected("path concatenation outside main probe (0x9ca57)");
    /* Before startup only the options path is built here; later code
     * appends to its own buffers, which must hold valid strings. */
    if (!input_cleanup_hook &&
        (dst != 0x0040d150u ||
         (src != 0x0018b1b4u && src != EF_U32(0x0012ddb0u))))
        fatal_unexpected("options path concatenation (0x9ca57)");
    if (!ef_decomp_memory_string(dst, 0x10000u) ||
        !ef_decomp_memory_string(src, 0x10000u))
        fatal_unexpected("invalid string concatenation (0x9ca57)");
    (void)strcat_9ca57(dst, src);
}

uint32_t guest_fn_d6694(void)
{
    if (!probing || !main_probe_active)
        fatal_unexpected("options input sampling outside main probe");
    return run_steps_d6694();
}

static struct {
    int connected;
    uint8_t buttons;
    uint32_t counts[4];
} joystick;

void ef_decomp_set_joystick(const int16_t axes[4], uint8_t buttons)
{
    joystick.connected = axes != NULL;
    joystick.buttons = buttons;
    if (axes) {
        /* Same discharge interval as the DOS port, minus the initial
         * read before the timing loop. Zero maps to the CFG center 63. */
        for (unsigned i = 0; i < 4; ++i)
            joystick.counts[i] = (uint32_t)(axes[i] + 32768) * 126u / 65535u;
    }
}

uint8_t platform_gameport_read(void)
{
    return joystick.connected ? (uint8_t)((joystick.buttons ^ 15u) << 4) : 0xffu;
}

uint32_t platform_gameport_time(uint32_t control, uint32_t limit, uint32_t *counts)
{
    uint32_t elapsed = 1;
    for (unsigned i = 0; i < 4; ++i)
        if ((control & (0x1000u << i)) && joystick.counts[i] >= elapsed)
            elapsed = joystick.counts[i] + 1;
    if (elapsed >= limit)
        return 0;
    memcpy(counts, joystick.counts, sizeof(joystick.counts));
    return UINT32_MAX;
}

uint32_t guest_fn_d66c2_x(void)
{
    return poll_gameport_d66c2();
}

uint8_t guest_fn_e94ec(ef_addr32 path, uint32_t flags)
{
    /* Any text file (the options, the network setup) loads through the
     * default size/read hooks; other hooks would need their own binding. */
    if (EF_U32(0x00132ab4u) != 0x0009cf74u || EF_U32(0x00132ab8u) != 0x0009cfa4u)
        fatal_unexpected("options text-file loader (0xe94ec)");
    return load_text_file_e94ec(path, flags);
}

/* Bind the game's localized size/read callbacks to recovered game C. The
 * additional frame is a private 0x90-byte guest scratch area replacing the
 * Watcom stack. Neither callback can access an arbitrary host pointer. */
static void validate_localized_name(ef_addr32 name)
{
    const char *filename = (const char *)ef_decomp_memory_span(name, 0x90u);
    const char *prefix = (const char *)ef_decomp_memory_span(0x0040d150u, 0x90u);
    if (!probing || !main_probe_active || !ef_decomp_files_enabled() ||
        !filename || !prefix || !memchr(filename, 0, 0x90u) ||
        !memchr(prefix, 0, 0x90u) ||
        strlen(filename) + strlen(prefix) >= 0x90u ||
        EF_U32(0x0040d1e0u) > strlen(filename) ||
        !ef_decomp_memory_span(TACTCOM_TEXT_FRAME, 0x90u))
        fatal_unexpected("localized file callback path");
}

/* Page-script hooks (0x132ad4..0x132af4). 0x9e5ac resets them to the
 * do-nothing routines at 0x9d770..0x9d780, and render_page_9e0c4 points
 * 0x132af4 at one of the orientation setters in the 0x132af8 table. A and B
 * are the EAX and EDX arguments. */
static int run_page_hook(ef_addr32 fn, uint32_t a, uint32_t b)
{
    switch (fn) {
    case 0x0009d770u: case 0x0009d774u: case 0x0009d77cu: return 1;
    case 0x0009d780u: copy_head_9d780(a, b); return 1;
    case 0x0009d794u: set_axis_9d794(a, b); return 1;
    case 0x0009d7acu: set_axis_9d7ac(a, b); return 1;
    case 0x0009d7d4u: set_clip_9d7d4((int32_t)a, (int32_t)b); return 1;
    case 0x0009d80cu: set_axis_9d80c(a, b); return 1;
    default: return 0;
    }
}

uint32_t guest_callptr_eax_ret_x(ef_addr32 fn, uint32_t name)
{
    if (fn == 0x000df21bu)
        return (uint32_t)read_stream_byte_df21b(name);
    if (fn == 0x000984f0u) /* object allocation hook (0x12dd9c) */
        return alloc_zeroed_984f0(name);
    if (fn == 0x0009850cu)
        return pool_alloc_zeroed_9850c(name);
    if (fn == 0x0000e744u) /* parser allocation hook (0x121ebc) */
        return alloc_cleared_e744(name);
    if (fn == 0x0000e764u)
        return log_alloc_e764(name);
    if (fn == 0x0009cb20u) /* plain file-size hook after the menus */
        return find_in_archives_9cb20(name);
    if (fn != 0x0009cf74u) {
        uint32_t result;
        if (native_callback(fn, 1u, name, 0, 0, 0, &result))
            return result;
        stop_at_guest_boundary(fn);
    }
    if (EF_U32(0x00132ab4u) != fn)
        fatal_unexpected("unbound localized file-size callback");
    validate_localized_name(name);
    return size_localized_file_in_frame(name, TACTCOM_TEXT_FRAME);
}

/* Cockpit MFD button callbacks (offset +25 of the 54 records at
 * 0x121fb4). They take the slot from 0x122880, so the EAX/EDX arguments
 * of reinitialize_runtime_slots are ignored. */
static int run_cockpit_slot_callback(ef_addr32 fn)
{
    switch (fn) {
    case 0x00012ec8u: sync_flag_12ec8(); return 1;
    case 0x00012f18u: select_cockpit_stores_panel(); return 1;
    case 0x00012f9cu: select_auto_range(); return 1;
    case 0x00012fecu: select_sea_eagle(); return 1;
    case 0x0001303cu: step_cockpit_range(); return 1;
    case 0x000130a0u: decrease_cockpit_range(); return 1;
    case 0x00013108u: select_air_to_air_missile(); return 1;
    case 0x00013148u: show_target_data(); return 1;
    case 0x00013188u: select_radar_priority(); return 1;
    case 0x000131d8u: select_height_radar(); return 1;
    case 0x00013234u: select_sector_radar(); return 1;
    case 0x0001328cu: select_view_up(); return 1;
    case 0x000132c0u: select_view_forward(); return 1;
    case 0x000132f8u: select_view_down(); return 1;
    case 0x0001332cu: select_mfd1_attitude_ball(); return 1;
    case 0x0001337cu: select_radar_zoom(); return 1;
    case 0x000133ccu: toggle_mfd2(); return 1;
    case 0x0001341cu: cycle_tiald_camera(); return 1;
    case 0x000134a0u: select_tiald_field_of_view(); return 1;
    case 0x00013510u: select_entry_lock_mode(); return 1;
    case 0x000135ccu: toggle_tiald_fine_tracking(); return 1;
    case 0x00013664u: select_tiald_laser(); return 1;
    case 0x00013854u: select_tiald(); return 1;
    case 0x00013988u: select_cockpit_map(); return 1;
    case 0x00013a00u: select_cockpit_map_zoom(); return 1;
    case 0x00013a50u: select_cockpit_map_centering(); return 1;
    case 0x00013abcu: increase_jtids_range(); return 1;
    case 0x00013b18u: decrease_jtids_range(); return 1;
    case 0x00013b6cu: select_jtids_ground_contacts(); return 1;
    case 0x00013bbcu: select_jtids_air_contacts(); return 1;
    case 0x00013c0cu: select_map_waypoints(); return 1;
    case 0x00013c5cu: select_map_target(); return 1;
    case 0x00013cacu: select_mfd2_attitude_ball(); return 1;
    case 0x00013cfcu: toggle_mfd3(); return 1;
    case 0x00013d4cu: show_stores_page(); return 1;
    case 0x00013d8cu: select_cockpit_text_panel(); return 1;
    case 0x00013dd4u: show_engine_page(); return 1;
    case 0x00013e14u: select_cockpit_radar_panel(); return 1;
    case 0x00013eb4u: increase_dass_range(); return 1;
    case 0x00013f08u: decrease_dass_range(); return 1;
    case 0x00013f5cu: show_fuel_page(); return 1;
    case 0x00013f9cu: show_autopilot_page(); return 1;
    case 0x00013ff0u: toggle_autopilot(); return 1;
    case 0x00014124u: cycle_autopilot_mode(); return 1;
    case 0x0001442cu: select_autopilot_axis(); return 1;
    case 0x00014504u: autopilot_higher(); return 1;
    case 0x00014830u: autopilot_lower(); return 1;
    case 0x00014ba0u: select_ecm(); return 1;
    case 0x00014c0cu: select_mfd3_attitude_ball(); return 1;
    default: return 0;
    }
}

void guest_callptr_eaxedx_x(ef_addr32 fn, uint32_t name, uint32_t dest)
{
    uint32_t result;
    if (run_page_hook(fn, name, dest))
        return;
    if (fn == 0x0007a338u) {
        ground_point_7a338(name, dest);
        return;
    }
    if (fn == 0x0007a2b0u) {
        terrain_normal_7a2b0((int32_t)name, (int32_t)dest);
        return;
    }
    if (fn == 0x000df244u) {
        scan_stream_unget_df244(name, dest);
        return;
    }
    if (fn == 0x000fa804u) {
        (void)format_stream_putc_fa804(name, dest);
        return;
    }
    if (fn == 0x000e300fu) {
        (void)format_buffer_putc_e300f(name, dest);
        return;
    }
    if (fn == 0x000a0b5cu) {
        store_page_text_a0b5c(name, dest);
        return;
    }
    if (fn == 0x0009cbc4u) { /* plain file-read hook after the menus */
        (void)try_handlers_9cbc4(name, dest);
        return;
    }
    if (fn != 0x0009cfa4u) {
        if (!native_callback(fn, 2u, name, dest, 0, 0, NULL))
            stop_at_guest_boundary(fn);
        return;
    }
    if (EF_U32(0x00132ab8u) != fn)
        fatal_unexpected("unbound localized file-read callback");
    validate_localized_name(name);
    result = load_localized_file_in_frame(name, dest, TACTCOM_TEXT_FRAME);
    if (result != 1u)
        stop_at_guest_boundary(0x000b3c04u);
}

/* 0xb3c04 runs as recovered code: plain files are read through the handle
 * layer, JR and RA members are unpacked by 0xf9ee0 and 0xfa02c. */
uint32_t guest_fn_b3c04_x(uint32_t name, uint32_t dest)
{
    if (!probing || !main_probe_active)
        fatal_unexpected("file loader outside startup probe");
    return load_file_unpacked_b3c04(name, dest);
}

void guest_fn_b3c04(uint32_t name, uint32_t dest)
{
    (void)guest_fn_b3c04_x(name, dest);
}

void guest_fn_ac980(int32_t a, int32_t b, int32_t c, int32_t d)
{
    set_view_words_and_update((uint16_t)a, (uint16_t)b, (uint16_t)c, (uint16_t)d);
}

int32_t guest_prefix_compare(ef_addr32 a, ef_addr32 b, uint32_t length)
{
    return compare_strings_e5c03(a, b, length);
}

/* Call shapes of the original sprintf (0xa4342). */
void format_ui_status_value(ef_addr32 destination, ef_addr32 format, uint32_t value)
{
    guest_sprintf_a4342(destination, format, value);
}

void format_ui_status_pair(ef_addr32 destination, ef_addr32 format,
                           uint32_t first, uint32_t second)
{
    guest_sprintf_a4342(destination, format, first, second);
}

void format_ui_status_float(ef_addr32 destination, ef_addr32 format, double value)
{
    guest_sprintf_a4342(destination, format, value);
}

uint32_t guest_fn_eba64_x(ef_addr32 name, ef_addr32 dest, ef_addr32 archive)
{
    (void)name;
    (void)dest;
    (void)archive;
    stop_at_guest_boundary(0x000eba64u);
    return 0;
}

/* The player's ways to quit also leave through the message hook: the
 * in-flight menu, the options page and the save-slot menu. */
static int is_quit_message(uint32_t format)
{
    return format == 0x00181848u ||  /* "Quit Program" */
           format == 0x0018611cu ||  /* "Quit to DOS" */
           format == 0x001822c4u;    /* "Returning to dos" */
}

/* Through the message hook at 0x132a74 (0xea50c, or 0xeb2c0 before the
 * menus) the game reports a fatal error such as Gui.c SetIconText's
 * "longer than old string" and leaves; the original exits there too.
 * Print the message and stop at the hook. Returns only when fn is not
 * that hook. */
static void report_game_error(ef_addr32 fn, uint32_t format, uint32_t a,
                              uint32_t b, uint32_t c)
{
    char message[GUEST_FORMAT_MAX];

    if (fn != EF_U32(0x00132a74u) || (fn != 0x000ea50cu && fn != 0x000eb2c0u))
        return;
    guest_format(message, format, a, b, c);
    fflush(stdout);
    if (is_quit_message(format)) {
        puts("EF2000 quit.");
        fflush(stdout);
        _exit(0);
    }
    fprintf(stderr, "ef2000-decomp: game error: %s\n", message);
    stop_at_guest_boundary(fn);
}

void guest_callptr1_x(ef_addr32 fn, ef_addr32 arg)
{
    if (fn == 0xd710cu) {
        finish_record_range_d710c(arg);
        return;
    }
    if (fn == 0xd7138u) {
        stack_range_104920(EF_U32(arg + 8u), EF_U32(arg + 0x10u) - 1u);
        return;
    }
    report_game_error(fn, arg, 0u, 0u, 0u);
    stop_at_guest_boundary(0x000ea50cu);
}

void guest_callptr4c_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    report_game_error(fn, a, b, c, d);
    stop_at_guest_boundary(fn);
}

uint8_t guest_fn_e93dc_r(uint32_t source, uint32_t flags)
{
    uint32_t config = EF_U32(0x001600a0u);
    uint32_t allocated;
    const char *contents;
    if (!probing || !main_probe_active || source != 0x0012b370u || flags != 0u ||
        EF_U8(0x001600a4u) != 1u || config < 4u ||
        !(allocated = EF_U32(config - 4u)) ||
        allocated < 0x25u ||
        !(contents = (const char *)ef_decomp_memory_span(config, allocated - 4u)) ||
        !memchr(contents, 0, allocated - 4u))
        fatal_unexpected("TACTCOM text parser input (0xe93dc)");
    return parse_script_text_e93dc(source, flags);
}

void native_config_boundary(void)
{
    stop_at_guest_boundary(0x000e882cu);
}

/* Probe-only adapter for the plain-file branch of 0x9ccb8. The slot
 * allocation, eight-byte read and relative rewind use recovered guest C;
 * only their read-only stream operations are provided by decomp_files.c.
 * Archive lookup and packed JR/RA decoding remain hard boundaries. */
uint32_t guest_fn_9ccb8(ef_addr32 path)
{
    const char *name;
    const char *suffix;
    size_t length, suffix_length;
    int32_t handle;
    uint32_t read_count;
    if (x32_probe_active && clump_count == 2u && path == 0x4644f0u)
        return open_slot_a7900(path);
    /* Other resources (mission configs and the like) use the recovered
     * opener; the TACTCOM frames keep the checked path below. */
    if (probing && main_probe_active && ef_decomp_files_enabled() &&
        path != TACTCOM_VIEW_FRAME && path != TACTCOM_SEQ_FRAME &&
        path != TACTCOM_AID_FRAME && ef_decomp_memory_string(path, 0x90u))
        return open_resource_9ccb8(path);
    const ef_addr32 header = path + (path == TACTCOM_VIEW_FRAME ? 0x98u :
                                    path == TACTCOM_AID_FRAME ? 0xa0u : 0x80u);
    const ef_addr32 suffix_addr = path == TACTCOM_VIEW_FRAME ? 0x00182794u :
                                  path == TACTCOM_AID_FRAME ? 0x0017f3c4u :
                                  0x00182714u;
    if (!probing || !main_probe_active ||
        (path != TACTCOM_VIEW_FRAME && path != TACTCOM_SEQ_FRAME &&
         path != TACTCOM_AID_FRAME) ||
        !(name = (const char *)ef_decomp_memory_span(path, 0x94u)) ||
        !(suffix = (const char *)ef_decomp_memory_span(suffix_addr, 0x30u)) ||
        !memchr(name, 0, 0x94u) || !memchr(suffix, 0, 0x30u))
        fatal_unexpected("Views/Aid resource-open path (0x9ccb8)");
    length = strlen(name);
    suffix_length = strlen(suffix);
    if (length < suffix_length ||
        memcmp(name + length - suffix_length, suffix, suffix_length) != 0)
        fatal_unexpected("Views/Aid resource-open suffix (0x9ccb8)");
    printf("TACTCOM sequence resource pathname: %s\n", name);
    if (!ef_decomp_files_enabled())
        stop_at_guest_boundary(0x0009ccb8u);
    if ((EF_U32(0x0040d1f0u) && (EF_U8(0x00132ab0u) & 1u)) ||
        (EF_U32(0x0040d1f4u) && (EF_U8(0x00132ab0u) & 2u)))
        stop_at_guest_boundary(0x000ebb58u);

    handle = open_slot_a7900(path);
    if (handle == -1)
        return UINT32_MAX;
    if (!ef_decomp_memory_span(header, 8u))
        fatal_unexpected("Views.c resource header buffer");
    read_count = read_handle_a79d4((uint32_t)handle, 8u, header);
    /* The original does not check short header reads and uses stack bytes
     * that may be uninitialized. No defined compressed/plain branch exists
     * for a short file, so stop rather than manufacture one. */
    if (read_count != 8u)
        stop_at_guest_boundary(0x0009ccb8u);
    if (EF_U16(header) == 0x524au || EF_U16(header) == 0x4152u) {
        close_handle_a7990((uint32_t)handle);
        stop_at_guest_boundary(0x0009cd53u);
    }
    if (seek_current_a7ac8((uint32_t)handle, (uint32_t)-8) != 0u)
        fatal_unexpected("Views.c plain-file rewind");
    return (uint32_t)handle;
}

void guest_callptr2_x(ef_addr32 fn, uint32_t format, uint32_t filename)
{
    /* The Views/Aid probes stop at their missing-file diagnostic. */
    if (probing && main_probe_active && fn == 0x000ea50cu &&
        EF_U32(0x00132a74u) == fn &&
        ((format == 0x001827a8u && filename == TACTCOM_VIEW_FRAME) ||
         (format == 0x00182724u && filename == TACTCOM_SEQ_FRAME) ||
         (format == 0x0017f3d4u && filename == TACTCOM_AID_FRAME)))
        stop_at_guest_boundary(0x000ea50cu);
    report_game_error(fn, format, filename, 0u, 0u);
    fatal_unexpected("Views/Aid missing-file diagnostic callback");
}

uint32_t guest_fn_9d060(uint32_t size)
{
    if (!probing || !main_probe_active || size != 0x56cu)
        fatal_unexpected("Views.c stream allocator request (0x9d060)");
    return alloc_or_abort_9d060(size);
}

uint32_t guest_fn_a7ac8(uint32_t handle, uint32_t offset)
{
    return seek_current_a7ac8(handle, offset);
}

void guest_fn_a7ac8_x(uint32_t handle, uint32_t offset)
{
    (void)seek_current_a7ac8(handle, offset);
}

uint32_t guest_fn_9cde8(ef_addr32 dest, uint32_t count, uint32_t owner)
{
    const uint32_t stream = stream_allocated;
    if (x32_probe_active && clump_count == 2u && !stream && owner == 100u) {
        uint32_t bytes = read_handle_a79d4(owner, count, dest);
        /* Short reads end buffered text files; only the clump loaders
         * treat them as errors. */
        if (bytes != count) {
            if (dest == 0x484160u)
                stop_at_guest_boundary(0xeaab0u);
            if (dest == 0x474368u || dest == native_playback_size_cell)
                stop_at_guest_boundary(0xeaaf4u);
        }
        return bytes;
    }
    if (probing && main_probe_active && (!stream_allocated || dest != stream + 0x451u))
        return read_bytes_9cde8(dest, count, owner);
    if (!probing || !main_probe_active || !stream_allocated ||
        dest != stream + 0x451u || count != 0x100u || owner != 100u ||
        !ef_decomp_memory_span(dest, count) ||
        EF_U32(0x001371a4u) == 0u)
        fatal_unexpected("Views.c uncompressed resource read (0x9cde8)");
    if (EF_U32(stream + 0x552u) == 0u &&
        EF_U32(stream + 0x558u) == 0u &&
        guest_fn_a7a64_r(0u, 1u, owner) != 0u)
        fatal_unexpected("Views.c resource was not rewound");
    /* The original dispatches through 0xa79d4 when handle flags 16..18
     * are clear; the recovered handle reader calls the read-only adapter. */
    return read_handle_a79d4(owner, count, dest);
}

static void check_view_parser_context(ef_addr32 stream)
{
    const uint32_t expected = stream_allocated;
    const char *line, *token;
    if (!probing || !main_probe_active || !stream_allocated ||
        stream != expected ||
        EF_U32(stream + 0x568u) != 0x0009d084u ||
        EF_U32(stream + 0x560u) != 100u)
        fatal_unexpected("Views.c parser context");
    line = (const char *)ef_decomp_memory_span(stream, 0x401u);
    token = (const char *)ef_decomp_memory_span(stream + 0x400u, 0x51u);
    if (!line || !token || !memchr(line, 0, 0x401u) ||
        !memchr(token, 0, 0x51u))
        fatal_unexpected("Views.c unterminated sequence line or token");
}

void guest_tactcom_view_name_guard_30407(ef_addr32 stream)
{
    const char *name;
    check_view_parser_context(stream);
    name = (const char *)ef_decomp_memory_span(stream + 0x400u, 0x51u);
    /* The original strcpy at 0x30407 is unchecked. Limit this host-only
     * probe to the 0x1e-byte name field, preserving its safe cases. */
    if (!name || strlen(name) >= 0x1eu)
        stop_at_guest_boundary(0x00030407u);
}

void guest_tactcom_view_string_guard_3053d(ef_addr32 stream, uint32_t capacity)
{
    const char *value;
    check_view_parser_context(stream);
    if (capacity != 0x1eu)
        fatal_unexpected("Views.c Name field capacity");
    value = (const char *)ef_decomp_memory_span(stream + 0x400u, 0x51u);
    if (!value || strlen(value) >= capacity)
        stop_at_guest_boundary(0x0003053du);
}

void guest_tactcom_view_string_guard_30577(ef_addr32 stream, uint32_t capacity)
{
    const char *value;
    check_view_parser_context(stream);
    if (capacity != 0x0fu)
        fatal_unexpected("Views.c Key field capacity");
    value = (const char *)ef_decomp_memory_span(stream + 0x400u, 0x51u);
    if (!value || strlen(value) >= capacity)
        stop_at_guest_boundary(0x00030577u);
}

/* Only the ordinary decimal syntax needed by the bounded Views probe is
 * supported. The original 0x9d55d also has uncommon partial/overflow/error
 * semantics; reject those cases at its address until that routine is fully
 * reconstructed and tested against the guest. */
static int view_ordinary_decimal(const char *p)
{
    int digits = 0;
    if (*p == '+' || *p == '-')
        ++p;
    while (*p >= '0' && *p <= '9') {
        ++digits;
        ++p;
    }
    if (*p == '.') {
        ++p;
        while (*p >= '0' && *p <= '9') {
            ++digits;
            ++p;
        }
    }
    if (digits == 0)
        return 0;
    if (*p == 'e' || *p == 'E') {
        int exp_digits = 0;
        ++p;
        if (*p == '+' || *p == '-')
            ++p;
        while (*p >= '0' && *p <= '9') {
            ++exp_digits;
            ++p;
        }
        if (!exp_digits)
            return 0;
    }
    return *p == 0;
}

double guest_tactcom_view_decimal_9d55d(ef_addr32 stream)
{
    const char *token;
    char *end;
    double value;
    check_view_parser_context(stream);
    token = (const char *)ef_decomp_memory_span(stream + 0x400u, 0x51u);
    if (!token || !view_ordinary_decimal(token))
        stop_at_guest_boundary(0x0009d55du);
    value = strtod(token, &end);
    if (*end != 0 || !isfinite(value))
        stop_at_guest_boundary(0x0009d55du);
    return value;
}

void guest_tactcom_view_unknown_option_boundary_310d8(ef_addr32 stream)
{
    check_view_parser_context(stream);
    stop_at_guest_boundary(0x000310d8u);
}

void guest_tactcom_view_count_boundary_31116(ef_addr32 stream)
{
    check_view_parser_context(stream);
    stop_at_guest_boundary(0x00031116u);
}

/* 0x3120b: the original releases the stream via 0x9d088 -> 0xc3f80.
 * This host probe owns only one stream allocation; memory remains readable
 * after free, as in the original allocator, until a subsequent allocation. */
void guest_tactcom_view_release_stream_9d088(ef_addr32 stream)
{
    check_view_parser_context(stream);
    guest_release_block(stream);
    stream_allocated = 0;
}

/* 0x31219 and 0x301ce: unflagged 0x9ce84 dispatches to 0xa7990, clearing
 * the game DOS handle slot. The bounded caller then continues to the next
 * recovered Views step; neither adapter imitates the original X-32 heap. */
void guest_tactcom_view_close_handle_9ce84(uint32_t handle)
{
    if (!probing || !main_probe_active || stream_allocated || handle != 100u ||
        (EF_U32(TACTCOM_VIEW_FRAME + 0x84u) != handle &&
         EF_U32(TACTCOM_SEQ_FRAME + 0x64u) != handle &&
         EF_U32(TACTCOM_AID_FRAME + 0x70u) != handle) ||
        EF_U32(0x001371a4u) == 0u)
        fatal_unexpected("Views.c completed resource close");
    close_handle_a7990(handle);
    if (EF_U32(0x001371a4u) != 0u)
        fatal_unexpected("Views.c handle remains open after close");
}

void guest_tactcom_view_invalid_index_boundary_3120b(ef_addr32 stream)
{
    check_view_parser_context(stream);
    stop_at_guest_boundary(0x0003120bu);
}

void guest_tactcom_sequence_missing_camera_300e6(ef_addr32 stream)
{
    check_view_parser_context(stream);
    stop_at_guest_boundary(0x000300e6u);
}

void guest_tactcom_sequence_entry_boundary_3010e(ef_addr32 stream)
{
    check_view_parser_context(stream);
    stop_at_guest_boundary(0x0003010eu);
}

/* Synthetic fixture safety only: original 0x9d749 uses unbounded strcpy.
 * The third name shares space with the ON flag at +0x4b. */
void guest_tactcom_sequence_string_guard_3001d(ef_addr32 stream,
                                               uint32_t capacity, uint32_t site)
{
    const char *name;
    check_view_parser_context(stream);
    if (!((capacity == 0x1eu && (site == 0x3001du || site == 0x3003cu)) ||
          (capacity == 0x0fu && site == 0x3005bu)))
        fatal_unexpected("Views.c seq2 text field bound");
    name = (const char *)ef_decomp_memory_span(stream + 0x400u, 0x51u);
    if (!name || strlen(name) >= capacity)
        stop_at_guest_boundary(site);
}

void guest_fn_30214_w(void)
{
    const char *source;
    const char *base = NULL;
    uint32_t base_addr;
    if (!probing || !main_probe_active ||
        !ef_decomp_memory_span(TACTCOM_VIEW_FRAME, 0x94u))
        fatal_unexpected("ReadGenSeqs outside TACTCOM main probe");
    /* Keep the original unchecked string append bounded in this host probe. */
    source = (const char *)ef_decomp_memory_span(0x00182794u, 0x30u);
    base_addr = EF_U32(0x00132aa8u);
    if (base_addr != 0u)
        base = (const char *)ef_decomp_memory_span(base_addr, 0x60u);
    if (!source || !memchr(source, 0, 0x30u) ||
        (base_addr != 0u && (!base || !memchr(base, 0, 0x60u))) ||
        strlen(source) + (base ? strlen(base) : 0u) >= 0x94u)
        fatal_unexpected("ReadGenSeqs pathname bounds");
    read_gen_sequences_prefix_30214(TACTCOM_VIEW_FRAME);
}
void guest_fn_2ff44_w(void)
{
    if (!probing || !main_probe_active ||
        !ef_decomp_memory_span(TACTCOM_SEQ_FRAME, 0x84u))
        fatal_unexpected("ReadSeqs outside TACTCOM main probe");
    read_sequence_lists_prefix_2ff44(TACTCOM_SEQ_FRAME);
}
void guest_tactcom_aid_row_guard_f80(ef_addr32 stream, uint32_t site)
{
    check_view_parser_context(stream);
    if (site != 0x00001171u && site != 0x000011cbu &&
        site != 0x0000120eu && site != 0x00001217u &&
        site != 0x00001238u && site != 0x00001244u &&
        site != 0x00001254u && site != 0x000014c9u &&
        site != 0x00001544u && site != 0x0000157cu &&
        site != 0x000015cbu && site != 0x00001633u &&
        site != 0x000016c2u && site != 0x000016ceu &&
        site != 0x000016deu && site != 0x00001953u &&
        site != 0x000019d4u && site != 0x00001a0cu &&
        site != 0x00001a58u)
        fatal_unexpected("Aid.c row-guard caller");
    if (EF_U8(stream) == 0u)
        stop_at_guest_boundary(site);
}

void guest_tactcom_aid_enum_boundary_f80(ef_addr32 stream, uint32_t site)
{
    check_view_parser_context(stream);
    if (site != 0x00001365u && site != 0x000014a7u &&
        site != 0x000017efu && site != 0x00001931u)
        fatal_unexpected("Aid.c relationship error site");
    stop_at_guest_boundary(site);
}

void guest_tactcom_aid_name_guard_f80(ef_addr32 stream, uint32_t site)
{
    const char *name;
    check_view_parser_context(stream);
    if (site != 0x000015a5u && site != 0x00001a32u)
        fatal_unexpected("Aid.c string-copy caller");
    name = (const char *)ef_decomp_memory_span(stream + 0x400u, 0x51u);
    if (!name || strlen(name) >= 0x32u)
        stop_at_guest_boundary(site);
}

void guest_tactcom_aid_count_guard_f80(ef_addr32 stream, uint32_t object_index,
                                      uint32_t row, uint32_t column, uint32_t site)
{
    check_view_parser_context(stream);
    if (site != 0x00001252u && site != 0x000016dcu)
        fatal_unexpected("Aid.c table-count caller");
    if (object_index >= 50u || row >= 5u || column >= 10u)
        stop_at_guest_boundary(site);
}

void guest_tactcom_aid_unknown_special_f80(ef_addr32 stream)
{
    check_view_parser_context(stream);
    stop_at_guest_boundary(0x00001687u);
}

void guest_fn_f80_w(void)
{
    if (!probing || !main_probe_active ||
        !ef_decomp_memory_span(TACTCOM_AID_FRAME, 0xacu))
        fatal_unexpected("ReadAidData outside TACTCOM main probe");
    read_aid_data_prefix_f80(TACTCOM_AID_FRAME);
}

void guest_fn_cd4d4_x(void)
{
    if (!probing || !main_probe_active)
        fatal_unexpected("keyboard input initializer outside TACTCOM");
    initialize_input_services_cd4d4();
}

void guest_tactcom_post_options_boundary_8b477(void)
{
    /* The recovered post-input slice reads the original 0xce08c global and
     * dispatches the conditional page/input handlers in source order. */
    if (!probing || !main_probe_active)
        fatal_unexpected("TACTCOM post-input outside main probe");
    tactcom_after_input_8b47c();
}

/* Effects and speech initialize AIL before the timer when enabled. */
static int sound_page_active(void)
{
    return x32_virtual_ail_module && EF_U8(0x0015f751u) == 0u &&
           (EF_U8(0x0015bac6u) || EF_U8(0x0015bac7u)) &&
           EF_U32(0x0015bac8u) == 0x001327d8u;
}

uint32_t guest_fn_d6e58_w(void)
{
    return init_sound_driver_d6e58();
}

static int audio_enabled;
static ef_addr32 audio_driver;

void ef_decomp_enable_audio(int enabled)
{
    audio_enabled = enabled;
    audio_driver = 0;
}

int ef_decomp_audio_block(int16_t *output)
{
    if (!audio_driver || !EF_U8(0x0015bac4u))
        return 0;
    ef_native_audio_mix(audio_driver, output);
    return 1;
}

uint32_t guest_fn_106514_t(uint32_t driver)
{
    if (!sound_page_active() || driver != 0x00420e0cu ||
        ail_module_lock_count != 2u || EF_U8(0x0015bac5u) != 1u)
        fatal_unexpected("digital driver lookup outside sound startup");
    if (!audio_enabled)
        stop_at_guest_boundary(0x00106514u);
    audio_driver = allocate_startup_block(EF_AUDIO_DRIVER_BYTES);
    ef_native_audio_install(audio_driver);
    EF_U32(driver) = audio_driver;
    return 0;
}

uint32_t guest_fn_104694_t(void)
{
    fatal_unexpected("AIL shutdown before driver lookup");
    return 0;
}

uint32_t guest_fn_1065c8_t(uint32_t driver)
{
    return find_open_entry_1065c8(driver);
}

void guest_fn_106644(uint32_t sample)
{
    reset_stream_block_106644(sample);
}

void guest_fn_106988(uint32_t driver, uint32_t volume)
{
    set_and_notify_106988(driver, volume);
}

/* AIL starts DMA when the first sample starts. SDL drains the build
 * buffer from the main thread, so no additional IRQ is needed. */
void guest_fn_1052f0(uint32_t driver)
{
    if (!audio_driver || driver != audio_driver)
        stop_at_guest_boundary(0x1052f0u);
}

void guest_fn_1048b4(uint32_t first, uint32_t last)
{
    if (!audio_driver || last < first || !ef_decomp_memory_span(first, last - first + 1u))
        stop_at_guest_boundary(0x1048b4u);
}

void guest_fn_82e40_w(void) { rewrite_status_file_82e40(); }
void guest_fn_80120_w(void) { reset_menu_80120(); }
void guest_fn_7fe8c_w(void) { ui_release_all_controls(); }
void guest_fn_810d0_w(uint32_t a) { (void)set_control_mode_b((uint8_t)a); }
void guest_fn_810f4_w(uint32_t a) { (void)set_control_mode_c((uint8_t)a); }

/* Both the digital driver and the timer enter 0xd6dc4, which calls
 * 0x101c54 before installing the module cleanup handler. */
void guest_fn_101c54(void)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_sound_timer || !x32_virtual_tactcom ||
        (EF_U8(0x0015f751u) != 1u && !sound_page_active()) ||
        EF_U8(0x0015bac5u) != 0u)
        fatal_unexpected("first sound module startup service (0x101c54)");
    if (x32_virtual_ail_init) {
        initialize_ail_trace_101c54();
        if (x32_virtual_ail_callback && ail_irq_critical_exited == 1u)
            return;
        fatal_unexpected("AIL debug initializer returned without AIL settings boundary");
    }
    stop_at_guest_boundary(0x00101c54u);
}

void guest_ail_trace_debug_path_101c87(uint32_t debug_file)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_init || debug_file == 0u)
        fatal_unexpected("AIL debug file branch (0x101c87)");
    stop_at_guest_boundary(0x00101c87u);
}

uint32_t EF_CDECL guest_fn_1041e4_t(uint32_t index, uint32_t value)
{
    if (probing && main_probe_active && x32_probe_active && sound_page_active() &&
        ail_module_lock_count == 2u && ail_setting_count == 19u && index < 19u)
        return exchange_slot_1041e4(index, value);
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_init || index != ail_setting_count || index >= 19u ||
        ail_lock_count != AIL_DEFAULT_LOCK_COUNT ||
        EF_U32(0x0017d2ccu) != 1u || EF_U32(0x0017d2d4u) != 1u ||
        EF_U32(0x004dd624u) != 0u || EF_U32(0x004dd628u) != 0u)
        fatal_unexpected("AIL default-setting service (0x1041e4)");
    ail_setting_count++;
    return exchange_slot_1041e4(index, value);
}

void guest_fn_110fd4_x(void)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_init || ail_setting_count != 19u ||
        EF_U32(0x0017d2ccu) != 1u || EF_U32(0x0017d2d4u) != 1u ||
        EF_U8(0x004dd6b0u) != 0u)
        fatal_unexpected("unimplemented AIL default-settings tail service (0x110fd4)");
    if (x32_virtual_ail_irq) {
        initialize_ail_irq_tables_110fd4();
        if (x32_virtual_ail_callback && ail_irq_critical_exited == 1u)
            return;
        fatal_unexpected("AIL IRQ table prefix returned without interrupt boundary");
    }
    stop_at_guest_boundary(0x00110fd4u);
}

uint16_t guest_ail_irq_enter_110fd9(void)
{
    /* Record the original pushf/CLI/DS->ES transition, without touching
     * host interrupt flags. The test X-32 services already captured DS. */
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_irq || ail_setting_count != 19u ||
        ail_lock_count != AIL_DEFAULT_LOCK_COUNT ||
        EF_U16(0x000fe624u) != 0x5678u || ail_irq_critical_count != 0u)
        fatal_unexpected("AIL IRQ critical-section entry (0x110fd9)");
    ail_irq_critical_count = 1u;
    return EF_U16(0x000fe624u);
}

uint64_t guest_ail_irq8_vector_query_11105b(uint32_t vector)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_irq || ail_irq_critical_count != 1u ||
        ail_lock_count != AIL_IRQ_LOCK_COUNT ||
        EF_U16(0x0017d7beu) != 0x5678u ||
        EF_U32(0x0017d7b6u) != 0u || EF_U32(0x0017d7bau) != 0u ||
        EF_U32(0x0017d7b2u) != UINT32_MAX ||
        EF_U32(0x0017d7c0u) != UINT32_MAX ||
        vector != 8u || ail_irq_vector_queries != 0u)
        fatal_unexpected("AIL IRQ 8 vector query (0x11105b)");
    if (!x32_virtual_ail_vectors)
        stop_at_guest_boundary(0x0011105bu);
    ++ail_irq_vector_queries;
    /* Synthetic protected-mode ES:EBX, not actual host or DOS state. */
    return UINT64_C(0xabcd12345678);
}

uint32_t guest_ail_irq8_realmode_query_111065(uint32_t vector)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_vectors || !x32_virtual_ail_irq ||
        ail_irq_critical_count != 1u || vector != 8u ||
        ail_irq_vector_queries != 1u || ail_irq_vector_registrations != 0u)
        fatal_unexpected("AIL IRQ 8 real-mode query (0x111065)");
    ++ail_irq_vector_queries;
    return 0x2468u; /* Synthetic real-mode EBX. */
}

uint16_t guest_ail_code_selector_111089(void)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_vectors || ail_irq_vector_queries != 2u ||
        EF_U16(0x000fe624u) != 0x5678u)
        fatal_unexpected("AIL protected-mode handler code selector (0x111089)");
    return 0x1234u; /* The existing probe-only synthetic CS. */
}

void guest_ail_irq8_install_111097(uint32_t vector, uint32_t handler,
                                   uint16_t selector)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_vectors || !x32_virtual_ail_irq ||
        ail_irq_vector_queries != 2u || ail_irq_vector_registrations != 0u ||
        vector != 8u || handler != 0x00110de6u || selector != 0x1234u ||
        EF_U32(0x0017d7a4u) != 0x12345678u ||
        EF_U16(0x0017d7a8u) != 0xabcdu ||
        EF_U32(0x0017d7aau) != 0x2468u)
        fatal_unexpected("AIL IRQ 8 protected-mode vector install (0x111097)");
    /* Record only; do not issue INT 21h AX=2506h or install host IRQs. */
    ++ail_irq_vector_registrations;
}

void guest_ail_timer_setup_1110ab(uint32_t slot_offset, uint32_t callback)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_vectors || !x32_virtual_ail_irq ||
        ail_irq_vector_queries != 2u || ail_irq_vector_registrations != 1u ||
        ail_irq_critical_count != 1u || slot_offset != 0x3cu ||
        callback != 0xd68du ||
        EF_U32(0x0017d6a0u) != 2u)
        fatal_unexpected("AIL first timer wrapper call (0x1110ab)");
    if (!x32_virtual_ail_callback)
        stop_at_guest_boundary(0x001110abu);
    /* The already recovered 0x1021f4 -> 0x1114c7 -> 0x110f6f source-C
     * chain performs all timer metadata writes and schedules PIT requests. */
    trace_call_1021f4(slot_offset, callback);
}

uint32_t guest_fn_101e70(void)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_callback ||
        !(ail_irq_critical_count == 1u ||
          (x32_virtual_ail_slot && ail_irq_critical_count == 0u &&
           ail_irq_critical_exited == 1u)) ||
        EF_U32(0x0017d7bau) >= (x32_virtual_ail_rate ? 3u : 2u))
        fatal_unexpected("AIL nested timer critical section (0x101e70)");
    increment_17d7ba();
    return EF_U32(0x0017d7bau);
}

void guest_fn_101e78(void)
{
    if (!probing || !main_probe_active || !x32_probe_active ||
        !x32_virtual_ail_callback ||
        !(ail_irq_critical_count == 1u ||
          (x32_virtual_ail_slot && ail_irq_critical_count == 0u &&
           ail_irq_critical_exited == 1u)) ||
        EF_U32(0x0017d7bau) == 0u ||
        EF_U32(0x0017d7bau) > (x32_virtual_ail_rate ? 3u : 2u))
        fatal_unexpected("AIL nested timer critical exit (0x101e78)");
    decrement_17d7ba();
}

void EF_CDECL guest_fn_1114c7(uint32_t slot, uint32_t value)
{
    if (!probing || !x32_virtual_ail_callback ||
        !((EF_U32(0x0017d7bau) == 0u &&
           slot == 0x3cu && value == 0xd68du) ||
          (x32_virtual_ail_rate && ail_irq_critical_exited == 1u &&
           EF_U32(0x0017d7bau) == 1u &&
           slot == 0u && value == 20000u &&
           EF_U32(0x0017d664u) == 1u)) ||
        EF_U32(0x0017d2c8u) != 0u)
        fatal_unexpected("AIL first timer callback slot (0x1114c7)");
    set_table_slot_value_1114c7(slot, value);
}

void guest_fn_110f6f_x(void)
{
    if (!probing || !x32_virtual_ail_callback ||
        !((EF_U32(0x0017d7bau) == 1u &&
           EF_U32(0x0017d7b2u) == UINT32_MAX) ||
          (x32_virtual_ail_rate && ail_irq_critical_exited == 1u &&
           EF_U32(0x0017d7bau) == 2u &&
           EF_U32(0x0017d7b2u) == 0xd68du &&
           EF_U32(0x0017d6e4u) == 20000u)) ||
        EF_U32(0x0017d720u) != 0xd68du ||
        EF_U32(0x0017d6a0u) != 2u)
        fatal_unexpected("AIL timer reprogram (0x110f6f)");
    timer_reprogram_110f6f();
}

uint32_t guest_fn_110f0c(uint32_t divisor)
{
    if (!probing || !x32_virtual_ail_callback ||
        !((EF_U32(0x0017d7bau) == 2u &&
           EF_U32(0x0017d7b2u) == 0xd68du &&
           divisor == 0u && ail_pit_port_writes == 0u) ||
          (x32_virtual_ail_rate && ail_irq_critical_exited == 1u &&
           EF_U32(0x0017d7bau) == 3u &&
           EF_U32(0x0017d7b2u) == 20000u &&
           divisor == 0x5d3au && ail_pit_port_writes == 3u)))
        fatal_unexpected("AIL timer divisor (0x110f0c)");
    set_timer_divisor_110f0c(divisor);
    return 0u; /* caller discards the original EAX */
}

void guest_ail_irq_exit_1110b3(void)
{
    if (!probing || !x32_virtual_ail_callback ||
        ail_irq_critical_count != 1u || ail_irq_critical_exited != 0u ||
        EF_U32(0x0017d7bau) != 0u ||
        EF_U32(0x0017d7b2u) != 0xd68du ||
        EF_U32(0x0017d720u) != 0xd68du ||
        EF_U32(0x0017d7aeu) != 0u ||
        ail_pit_port_writes != 3u)
        fatal_unexpected("AIL original IRQ flag restoration (0x1110b3)");
    /* Original popf/CLI/(optional STI)/popf; preserve a virtual IRQ state. */
    ail_irq_critical_count = 0u;
    ail_irq_critical_exited = 1u;
}

/* Other references from recovered timer/audio C are deliberately fail-closed.
 * The 0x104840 memory-lock adapter below is the sole exception: its exact
 * inert cold AIL probe sequence is checked explicitly. No sound/IRQ service
 * is assumed to succeed merely because the recovered source links. */
void guest_fn_d6df0(void)
{
    if (probing && x32_probe_active && x32_virtual_ail_callback &&
        ail_irq_critical_exited == 1u && ail_pit_port_writes == 3u &&
        EF_U8(0x0015bac5u) == 1u && (EF_U8(0x0015f751u) == 1u || sound_page_active())) {
        if (!x32_virtual_ail_module)
            stop_at_guest_boundary(0x000d6df0u);
        if (ail_module_lock_count != 0u)
            fatal_unexpected("AIL sound module locks entered twice (0xd6df0)");
        register_stack_ranges_d6df0();
        if (ail_module_lock_count != 2u)
            fatal_unexpected("AIL sound module lock order (0xd6df0)");
        return;
    }
    fatal_unexpected("unimplemented sound module lock setup (0xd6df0)");
}

void guest_fn_104840(uint32_t first, uint32_t last)
{
    if (audio_driver && ail_module_lock_count == 4u && first <= last &&
        ef_decomp_memory_span(first, last - first + 1u))
        return; /* guest sample memory stays mapped during playback */
    /* Only the precisely recovered page-lock sequence of the no-debug
     * cold AIL path is accepted, with no host memory lock installed. */
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_ail_init &&
        ail_lock_count < (unsigned)(x32_virtual_ail_irq ?
                                     AIL_IRQ_LOCK_COUNT : AIL_DEFAULT_LOCK_COUNT) &&
        first == ail_cold_lock_ranges[ail_lock_count].first &&
        last == ail_cold_lock_ranges[ail_lock_count].last &&
        first < last && ef_decomp_memory_span(first, last - first)) {
        ail_lock_count++;
        return;
    }
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_ail_module && ail_irq_critical_exited == 1u &&
        ail_lock_count == AIL_IRQ_LOCK_COUNT &&
        ail_module_lock_count < sizeof(ail_module_lock_ranges) /
                                 sizeof(ail_module_lock_ranges[0]) &&
        first == ail_module_lock_ranges[ail_module_lock_count].first &&
        last == ail_module_lock_ranges[ail_module_lock_count].last &&
        first < last && ef_decomp_memory_span(first, last - first)) {
        ++ail_module_lock_count;
        return;
    }
    fatal_unexpected("unimplemented DOS memory lock (0x104840)");
}

uint32_t EF_CDECL guest_fn_111365_t(uint32_t callback)
{
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_ail_module && ail_irq_critical_exited == 1u &&
        ail_module_lock_count == 4u && callback == 0x000e28c4u &&
        EF_U32(0x0040d0b0u) == 1u + PRE_MAIN_HANDLERS &&
        EF_U32(0x0040d030u + 4u * PRE_MAIN_HANDLERS) == 0x000d6da0u &&
        EF_U32(0x00160788u) == 0x0009c398u &&
        EF_U8(0x0015bac5u) == 1u &&
        EF_U8(0x0015f751u) == 1u &&
        EF_U32(0x0017d2c8u) == 0u) {
        if (x32_virtual_ail_slot) {
            if (EF_U32(0x0017d7bau) != 0u ||
                EF_U32(0x0017d664u) != 0u ||
                EF_U32(0x0017d6a0u) != 2u)
                fatal_unexpected("AIL cold timer slot preconditions (0x111365)");
            return claim_table_slot_111365(callback);
        }
        stop_at_guest_boundary(0x00111365u);
    }
    fatal_unexpected("unimplemented audio callback installation (0x111365)");
    return 0;
}

void EF_CDECL guest_fn_1114f7(uint32_t a, uint32_t b)
{
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_ail_slot && ail_irq_critical_exited == 1u &&
        ail_module_lock_count == 4u && a == 0u && b == 0x32u &&
        EF_U32(0x0017d664u) == 1u &&
        EF_U32(0x0017d624u) == 0x000e28c4u &&
        EF_U32(0x0015f74cu) == 0u &&
        EF_U32(0x0017d7bau) == 0u &&
        ail_pit_port_writes == 3u) {
        if (x32_virtual_ail_rate) {
            set_rate_1114f7(a, b);
            if (ail_pit_port_writes != 6u ||
                EF_U32(0x0017d7bau) != 0u)
                fatal_unexpected("AIL rate update not balanced (0x1114f7)");
            return;
        }
        stop_at_guest_boundary(0x001114f7u);
    }
    (void)a;
    (void)b;
    fatal_unexpected("unimplemented audio service (0x1114f7)");
}

void EF_CDECL guest_fn_11141f(uint32_t a)
{
    if (probing && main_probe_active && x32_probe_active &&
        x32_virtual_ail_rate && ail_irq_critical_exited == 1u &&
        ail_module_lock_count == 4u && a == 0u &&
        EF_U32(0x0015f74cu) == 0u &&
        EF_U32(0x0015b620u) == 0x000e28e0u &&
        EF_U32(0x0017d664u) == 1u &&
        EF_U32(0x0017d6e4u) == 20000u &&
        EF_U32(0x0017d7b2u) == 20000u &&
        EF_U32(0x0017d7aeu) == 0x5d3au &&
        EF_U32(0x0017d7bau) == 0u &&
        ail_pit_port_writes == 6u) {
        if (x32_virtual_ail_start) {
            table_slot_1_to_2_11141f(a);
            if (EF_U32(0x0017d664u) != 2u ||
                EF_U32(0x0017d7bau) != 0u)
                fatal_unexpected("AIL timer slot did not start (0x11141f)");
            return;
        }
        stop_at_guest_boundary(0x0011141fu);
    }
    (void)a;
    fatal_unexpected("unimplemented audio service (0x11141f)");
}

void guest_fn_bc400(uint32_t stream, uint32_t format, ...)
{
    (void)stream;
    (void)format;
    fatal_unexpected("unimplemented audio stream service (0xbc400)");
}

void guest_tactcom_unbound_service_8b47c(uint32_t address)
{
    /* Do not bypass unmodeled device or timer effects. The recovered
     * 0xe28e8 body immediately returns when its one-time guard is set;
     * entering that no-op arm does not require linking its hardware deps. */
    if (!probing || !main_probe_active)
        fatal_unexpected("TACTCOM post-input service outside main probe");
    if (x32_probe_active && x32_virtual_ail_module) {
        if (address == 0x7feb0u) {
            start_page_7feb0();
            return;
        }
        if (address == 0x81110u) {
            select_page_handler_81110();
            return;
        }
    }
    if (address == 0x000e28e8u && x32_probe_active &&
        x32_virtual_tactcom && x32_virtual_sound_timer &&
        EF_U8(0x0015f751u) == 0u) {
        start_timer_service_e28e8();
        if (x32_virtual_ail_start) {
            if (EF_U8(0x0015f751u) != 1u ||
                EF_U8(0x0015bac5u) != 1u ||
                EF_U32(0x0015b620u) != 0x000e28e0u ||
                EF_U32(0x0017d664u) != 2u ||
                EF_U32(0x0017d7bau) != 0u ||
                ail_pit_port_writes != 6u)
                fatal_unexpected("AIL first timer service did not return cleanly");
            if (!x32_virtual_ail_finish)
                stop_at_guest_boundary(0x0008b4c9u);
        }
        return;
    }
    if (address == 0x000e28e8u && EF_U8(0x0015f751u) != 0u) {
        return;
    }
    /* Original 0xe9ac0 is side-effect-free for modes 0 and >3. For the
     * other three modes stop before the actual hardware probe call. */
    if (address == 0x000e9ac0u) {
        uint16_t mode = EF_U16(0x00464472u);
        if (mode == 0u || mode > 3u)
            return;
        address = (mode == 1u) ? 0x000d9b30u :
                  (mode == 2u) ? 0x000d9c30u : 0x0010d9e0u;
    }
    if (address != 0x0007feb0u && address != 0x00081110u &&
         address != 0x000982a0u && address != 0x00097f90u &&
         address != 0x00098000u && address != 0x000e28e8u &&
         address != 0x000d9b30u && address != 0x000d9c30u &&
         address != 0x0010d9e0u)
        fatal_unexpected("unsupported TACTCOM post-input call");
    stop_at_guest_boundary(address);
}

uint32_t guest_fn_eb9f8(uint32_t file, uint32_t archive)
{
    (void)file;
    (void)archive;
    fatal_unexpected("archive lookup before archives open (0xeb9f8)");
    return 0;
}

uint32_t guest_fn_b3b90(uint32_t path)
{
    if (!ef_decomp_files_enabled())
        stop_at_guest_boundary(0xb3b90u);
    return read_file_payload_size_b3b90(path);
}

void guest_fn_8b39c(void)
{
    if (!probing || !main_probe_active ||
        !ef_decomp_memory_span(TACTCOM_PROBE_FRAME, 0xf0u))
        fatal_unexpected("TACTCOM prefix outside startup probe");
    tactcom_prefix_8b39c(TACTCOM_PROBE_FRAME);
    if (main_probe_depth >= 1) {
        if (EF_U8(0x0015f751u) != 1u ||
            EF_U16(0x00464472u) != 0u ||
            EF_U32(0x0019840cu) != 0u ||
            EF_U32(0x00198410u) != 0u)
            fatal_unexpected("unexpected TACTCOM state before exit-handler setup");
        return;
    }
    /* The recovered 402-byte TACTCOM body has returned on a synthetic
     * already-initialized path. Continue into main only after its separate
     * initialization and file/graphics services have been recovered. */
    stop_at_guest_boundary(0x0008b52du);
}
void guest_fn_8b2d8(void) { stop_at_guest_boundary(0x8b2d8u); }

/* These later entry points are deliberately *not* implemented as native
 * services. Reaching them before TACTCOM has been recovered is an error. */
void guest_fn_ea470(uint32_t mode)
{
    if (!probing || !main_probe_active || main_probe_depth < 1 ||
        mode != 1u || EF_U8(0x0015f751u) != 1u)
        fatal_unexpected("exit handler before TACTCOM (0xea470)");
    install_exit_handler_ea470(mode);
    if (!x32_probe_active || x32_timer_registrations != 2u ||
        g_x32_fpe_hook_slot != 6 ||
        g_previous_fpe_offset != (uint32_t)FPE_PROTECTED_VECTOR ||
        g_previous_fpe_selector != (FPE_PROTECTED_VECTOR >> 32))
        fatal_unexpected("exit handler returned without the FPE vector");
}

void guest_fn_10dc7f(uint32_t channel, uint32_t mode)
{
    if (!probing || !main_probe_active || main_probe_depth < 1 ||
        channel != 2u || mode != 0x0010dc40u)
        fatal_unexpected("unbound channel-mode service (0x10dc7f)");
    if (main_probe_depth == 2) {
        (void)set_channel_mode_10dc7f((int32_t)channel, (int32_t)mode);
        return;
    }
    stop_at_guest_boundary(0x0010dc7fu);
}

void guest_fn_11d24e_x(void)
{
    if (!probing || !main_probe_active || main_probe_depth != 2)
        fatal_unexpected("runtime-hook tail outside channel-mode probe (0x11d24e)");
    if (!x32_probe_active)
        stop_at_guest_boundary(0x0011d24eu);
    install_runtime_hook_120485();
}

void native_x87_vector_boundary(void)
{
    stop_at_guest_boundary(0x120746u);
}

void guest_fn_120800_x(void)
{
    if (!x32_probe_active || !main_probe_active)
        fatal_unexpected("x87 control word outside startup");
    x87_unmask_exceptions();
}

void guest_fn_ebe6d(uint32_t code)
{
    (void)code;
    fatal_unexpected("unbound invalid-channel report (0xebe6d)");
}

void guest_fn_11ce30_x(void) { fatal_unexpected("unbound channel 4 enter (0x11ce30)"); }
void guest_fn_11d01c_x(void) { fatal_unexpected("unbound channel 4 leave (0x11d01c)"); }
void guest_fn_11cfe4_x(void) { fatal_unexpected("unbound channel 7 enter (0x11cfe4)"); }
void guest_fn_11d135_x(void) { fatal_unexpected("unbound channel 7 leave (0x11d135)"); }

void guest_fn_81c(void)
{
    if (!x32_probe_active || main_probe_depth != 2 ||
        EF_U32(0x00160790u) != 0x1207a3u ||
        EF_U32(0x0017d3d4u) != 0x10dc40u ||
        native_x87_control_word != (g_x87_initial_control_word & ~0x000du))
        fatal_unexpected("FPE hook before channel setup");
    if (install_x32_fpe_hook_81c() != 0)
        fatal_unexpected("FPE cleanup stack full");
}

static size_t clump_string_length(ef_addr32 address)
{
    const char *s = ef_decomp_memory_span(address, 80u);
    const char *end = s ? memchr(s, 0, 80u) : NULL;
    if (!end)
        stop_at_guest_boundary(0xea270u);
    return (size_t)(end - s);
}

ef_addr32 native_clump_path(ef_addr32 descriptor)
{
    if (!descriptor || descriptor != clump_descriptor || stream_allocated)
        fatal_unexpected("invalid native clump frame");
    /* The two initial copies precede the checked appends at 0x9ca57. */
    const ef_clump *clump = ef_guest_memory_ptr(descriptor);
    (void)clump_string_length(clump->name);
    if (EF_U32(0x00132aa8u))
        (void)clump_string_length(EF_U32(0x00132aa8u));
    return CLUMP_PATH;
}

ef_addr32 native_clump_list(ef_addr32 path, uint32_t size)
{
    ef_addr32 list;
    if (size > 0xffffu)
        stop_at_guest_boundary(0xb3c04u);
    list = alloc_zeroed_checked_ea100(size + 1u);
    if (ef_decomp_files_read_plain(path, list, size) != 1)
        stop_at_guest_boundary(0xb3c04u);
    /* The original counts CRs but splits at LFs. Preserve LF-only and
     * trailing-CR files, while bounding its second pass over the names. */
    uint32_t returns = 0, lines = 1;
    for (uint32_t i = 0; i < size && EF_U8(list + i); ++i) {
        returns += EF_U8(list + i) == '\r';
        lines += EF_U8(list + i) == '\n';
    }
    if (returns > lines)
        stop_at_guest_boundary(0xea270u);
    return list;
}

void native_clump_missing(ef_addr32 path)
{
    fprintf(stderr, "Missing clump resource: %s\n", (char *)ef_guest_memory_ptr(path));
    stop_at_guest_boundary(0xea50cu);
}

void native_clump_read(ef_addr32 path, ef_addr32 data, uint32_t size)
{
    if (size < 2u || size > 0xffffu ||
        ef_decomp_files_read_raw(path, data, size) != 1)
        stop_at_guest_boundary(0x9cc28u);
    /* 0xea1a0 rejects JR, and reads the expanded size at RA + 4. */
    if (EF_U16(data) == 0x524au || (EF_U16(data) == 0x4152u && size < 8u))
        stop_at_guest_boundary(0xea1a0u);
}

uint32_t guest_fn_a7b3c(uint32_t path)
{
    int32_t size = file_size_a7b3c(path);
    if (size > 0xffff || size < -1)
        stop_at_guest_boundary(0xa7b3cu);
    return (uint32_t)size;
}

ef_addr32 guest_fn_eb520(uint32_t key, uint32_t index)
{
    return lookup_name_entry_eb520(key, index);
}

uint32_t guest_fn_9c858(ef_addr32 name)
{
    return guest_fn_9c858_arg(name);
}

uint32_t guest_callptr_eaxedx_ret_x(ef_addr32 fn, uint32_t a, uint32_t b)
{
    if (fn == 0x0009cfa4u && EF_U32(0x00132ab8u) == fn) {
        /* The menu's resource loads test the read hook's AL status. */
        validate_localized_name(a);
        return load_localized_file_in_frame(a, b, TACTCOM_TEXT_FRAME);
    }
    if (fn == 0x0009cf74u && EF_U32(0x00132ab4u) == fn) {
        /* hiscore_load_41fc passes a dead EDX to the size hook. */
        (void)b;
        validate_localized_name(a);
        return size_localized_file_in_frame(a, TACTCOM_TEXT_FRAME);
    }
    if (fn == 0xea1e8u)
        return (uint32_t)compare_dwords(a, b);
    if (fn == 0x0009cbc4u)
        return try_handlers_9cbc4(a, b);
    if (fn == 0x0009cb20u)
        return find_in_archives_9cb20(a);
    {
        uint32_t result;
        if (native_callback(fn, 2u, a, b, 0u, 0u, &result))
            return result;
    }
    stop_at_guest_boundary(fn);
    return 0u;
}

void guest_fn_dedde_x(uint32_t base, uint32_t count, uint32_t width, uint32_t compare)
{
    const ef_clump *clump = ef_guest_memory_ptr(clump_descriptor);
    if (!clump_descriptor || width != sizeof(ef_clump_entry) || compare != 0xea1e8u ||
        base != clump->index || count != (uint32_t)clump->count)
        fatal_unexpected("unexpected clump sort");
    sort_records_dedde(base, count, width, compare);
    for (uint32_t i = 1; i < count; ++i) {
        if (compare_dwords(base + (i - 1) * width, base + i * width) > 0)
            fatal_unexpected("clump index out of order");
    }
}

void guest_fn_ea270(ef_addr32 descriptor)
{
    if (!x32_probe_active || x32_timer_registrations != 2u || clump_count >= 2u ||
        descriptor != (clump_count ? EF_SPRITE_CLUMP : EF_SHAPE_CLUMP))
        fatal_unexpected("unexpected clump descriptor");
    clump_descriptor = descriptor;
    clump_load(descriptor);
    const ef_clump *clump = ef_guest_memory_ptr(descriptor);
    fprintf(stderr, "Clump %s: %d entries\n",
            (const char *)ef_guest_memory_ptr(clump->name), clump->count);
    clump_descriptor = 0;
    ++clump_count;
}

ef_addr32 find_assignment_e874b(ef_addr32 text, uint32_t character)
{
    return find_char(text, character);
}

int32_t put_environment_f4347(ef_addr32 assignment)
{
    (void)assignment;
    stop_at_guest_boundary(0xf4347u);
    return -1;
}

/* Virtual INT 33h mouse: a two-button driver whose position and buttons
 * come from the host front end (none in headless probes). */
static struct {
    int32_t x, y, min_x, max_x, min_y, max_y;
    uint32_t buttons;
    int32_t motion_x, motion_y; /* mickeys since the last function 0xb */
    uint32_t pressed; /* presses not yet seen by a function 3 read */
} virtual_mouse = { 0, 0, 0, 639, 0, 199, 0u, 0, 0, 0u };

static void place_virtual_mouse(int32_t x, int32_t y, uint32_t buttons)
{
    virtual_mouse.x = x < virtual_mouse.min_x ? virtual_mouse.min_x :
                      x > virtual_mouse.max_x ? virtual_mouse.max_x : x;
    virtual_mouse.y = y < virtual_mouse.min_y ? virtual_mouse.min_y :
                      y > virtual_mouse.max_y ? virtual_mouse.max_y : y;
    virtual_mouse.pressed |= buttons & ~virtual_mouse.buttons & 3u;
    virtual_mouse.buttons = buttons & 3u;
}

/* The host pointer is absolute, but GUI screens move their own cursor
 * (0x13725e/0x137260) by the motion counters 1:1 and clamp it to the
 * active window, so the two drift apart. Once the game has consumed all
 * motion and changed its cursor by itself, the next host motion is
 * measured from the game's cursor; the cursor then follows the pointer. */
static int32_t host_mouse_x, host_mouse_y;
static int host_mouse_known;
static int32_t game_cursor_seen_x = -1, game_cursor_seen_y = -1;

void ef_decomp_set_mouse(int32_t x, int32_t y, uint32_t buttons)
{
    int32_t cursor_x = (int16_t)EF_U16(0x0013725eu);
    int32_t cursor_y = (int16_t)EF_U16(0x00137260u);
    if (host_mouse_known && virtual_mouse.motion_x == 0 &&
        virtual_mouse.motion_y == 0 &&
        (cursor_x != host_mouse_x || cursor_y != host_mouse_y) &&
        (cursor_x != game_cursor_seen_x || cursor_y != game_cursor_seen_y)) {
        host_mouse_x = cursor_x;
        host_mouse_y = cursor_y;
    }
    game_cursor_seen_x = cursor_x;
    game_cursor_seen_y = cursor_y;
    /* One mickey per host pixel; motion counts even at the range edge. */
    if (host_mouse_known) {
        virtual_mouse.motion_x += x - host_mouse_x;
        virtual_mouse.motion_y += y - host_mouse_y;
    }
    host_mouse_x = x;
    host_mouse_y = y;
    host_mouse_known = 1;
    place_virtual_mouse(x, y, buttons);
}

void native_real_mode_call(const uint32_t in[7], uint32_t out[7])
{
    /* X-32 INT 21h/2511h forwards the real-mode interrupt in DS:EDX.
     * The parameter block holds the interrupt number, EAX at +10 and
     * EDX at +14; EBX, ECX, ESI and EDI travel in the call registers. */
    uint32_t function;
    if (!x32_probe_active || in[0] != 0x2511u || in[3] != 0x196170u ||
        (EF_U16(in[3]) != 0x33u && EF_U16(in[3]) != 0x10u))
        fatal_unexpected("unsupported real-mode interrupt");
    memcpy(out, in, 7u * sizeof(*out));
    function = EF_U32(in[3] + 10u) & 0xffffu;
    if (EF_U16(in[3]) == 0x10u) {
        out[0] = (EF_U32(in[3] + 10u) & 0xffff0000u) | virtual_vesa_bios(in, out, function);
        return;
    }
    switch (function) {
    case 0u: /* reset: driver present, two buttons */
        virtual_mouse.min_x = 0; virtual_mouse.max_x = 639;
        virtual_mouse.min_y = 0; virtual_mouse.max_y = 199;
        out[0] = 0xffffu;
        out[1] = 2u;
        break;
    case 3u: /* buttons in BX, position in CX/DX */
        /* Release-wait loops (0xac240) poll only this function. A read
         * with a button held costs 1 ms so virtual time advances, the
         * host front end pumps its events and the release arrives. */
        if (virtual_mouse.buttons != 0u)
            advance_virtual_time(1000u);
        out[0] = EF_U32(in[3] + 10u);
        /* A click shorter than one poll still shows as pressed once. */
        out[1] = virtual_mouse.buttons | virtual_mouse.pressed;
        virtual_mouse.pressed = 0u;
        out[2] = (uint32_t)virtual_mouse.x & 0xffffu;
        EF_U32(in[3] + 14u) = (uint32_t)virtual_mouse.y & 0xffffu;
        break;
    case 4u: /* set position CX/DX */
        out[0] = EF_U32(in[3] + 10u);
        place_virtual_mouse((int16_t)in[2], (int16_t)EF_U32(in[3] + 14u),
                            virtual_mouse.buttons);
        break;
    case 0xbu: /* motion counters in CX/DX, cleared by the read */
        /* The map page (0x2f040) waits for motion or a key with nothing
         * but this call. A second read in the same instant costs 1 ms, so
         * that events arrive; one read per frame stays free. */
        if (virtual_motion_read_us == virtual_time_us)
            advance_virtual_time(1000u);
        virtual_motion_read_us = virtual_time_us;
        out[0] = EF_U32(in[3] + 10u);
        out[2] = (uint32_t)virtual_mouse.motion_x & 0xffffu;
        EF_U32(in[3] + 14u) = (uint32_t)virtual_mouse.motion_y & 0xffffu;
        virtual_mouse.motion_x = 0;
        virtual_mouse.motion_y = 0;
        break;
    case 7u: /* horizontal range CX..DX */
    case 8u: /* vertical range CX..DX */
        out[0] = EF_U32(in[3] + 10u);
        if (function == 7u) {
            virtual_mouse.min_x = (int16_t)in[2];
            virtual_mouse.max_x = (int16_t)EF_U32(in[3] + 14u);
        } else {
            virtual_mouse.min_y = (int16_t)in[2];
            virtual_mouse.max_y = (int16_t)EF_U32(in[3] + 14u);
        }
        place_virtual_mouse(virtual_mouse.x, virtual_mouse.y, virtual_mouse.buttons);
        break;
    default:
        /* Mouse drivers ignore functions they do not know and return the
         * registers unchanged; the joystick probe at 0xd9b30 relies on it
         * (AX 0x607f..0x707f only change when its device driver answers). */
        out[0] = EF_U32(in[3] + 10u);
        break;
    }
}

uint32_t native_video_bios(uint32_t ax)
{
    if (ax == 0xf00u)
        return video_mode | (video_mode == 3u ? 80u : 40u) << 8;
    if (ax != 0x13u && ax != 3u)
        stop_at_guest_boundary(0xfe710u);
    video_mode = (uint8_t)ax;
    vesa_mode = 0u;
    return 0;
}

/* The 5-byte GUI jump thunks (0x84ac4..0x84c7c, gui_jump_thunks_089.c)
 * reached so far as window callbacks. Returns 0 for any other address. */
static int dispatch_gui_jump_thunk(ef_addr32 fn)
{
    switch (fn) {
    case 0x00084b74u: InitPickMiss(); return 1;
    case 0x00084b7cu: InitSim2(); return 1;
    case 0x00084b9cu: (void)gpwSimTypeSelected(); return 1;
    case 0x00084ba4u: onopenParams(); return 1;
    case 0x00084bc4u: arcNextDifficulty(); return 1;
    default: return 0;
    }
}

void guest_callptr_eax_x(ef_addr32 fn, uint32_t arg)
{
    /* Text-script line handlers (0x1093d8) take the line address. */
    switch (fn) {
    case 0x10922cu: select_table_entry_10922c(arg); return;
    /* GUI window callbacks (OnOpen etc.) take the window in EAX. */
    case 0x00084ddcu: gui_show_summary_info_84ddc(arg); return;
    /* Render object handlers (+0x20) take the object in EAX. */
    case 0x001016e0u: draw_polygon_spans_1016e0(arg); return;
    case 0x001018a0u: draw_polygon_spans_near_1018a0(arg); return;
    /* Object step handlers (+0x3c, run by 0x883cc), from the table at 0x12d7b4. */
    case 0x00089140u: adjust_record_scalar(arg); return;
    case 0x00089164u: scatter_scene_records_89164(arg); return;
    case 0x0008935cu: classify_scene_object_8935c(arg); return;
    case 0x000895bcu: select_object_895bc(arg); return;
    case 0x0008960cu: select_object_8960c(arg); return;
    case 0x0008965cu: activate_8965c(arg); return;
    case 0x000898d4u: force_select_898d4(arg); return;
    case 0x00089924u: recalculate_object_temporarily(arg); return;
    case 0x00089960u: finish_record_89960(arg); return;
    case 0x00089990u: activate_89990(arg); return;
    case 0x0008a318u: step_flight_object_8a318(arg); return;
    /* Default view-entry callback (0x41ed49 template). */
    case 0x000e1d14u: default_view_entry_e1d14(arg); return;
    /* Word callback registered by 0x84d94. */
    case 0x00084dbcu: show_word_menu_value_84dbc(arg); return;
    /* Quick-combat page widgets. */
    case 0x00004cf4u: gui_change_difficulty_4cf4(arg); return;
    case 0x00004d4cu: gpwAcceptHiscore(arg); return;
    /* Quit confirmation widgets. */
    case 0x00084ac4u: QuitEF2000Yes(); return;
    case 0x00084aecu: QuitEF2000No(); return;
    case 0x00084ad4u: close_quit_dialog_84ad4(arg); return;
    /* Simulator page: training-mission list. */
    case 0x0007c328u: gpwMissionSelected(arg); return;
    case 0x0007c574u: gpwMissionAccepted(arg); return;
    /* The bare RET ending onopenCurrentMission (0x7cad4), registered
     * as an empty window callback. */
    case 0x0007cb6cu: return;
    case 0x0007cad4u: (void)onopenCurrentMission(arg); return;
    /* Pattern-file sections (0xe4010, table 0x15f944). */
    case 0xe3e50u: define_text_slot_e3e50(arg); return;
    case 0xe3eecu: load_setup_supershape_e3eec(arg); return;
    case 0xe3ef8u: (void)preload_supershapes_e3ef8(arg); return;
    case 0xe3f00u: parse_path_setting_e3f00(arg); return;
    case 0xe3fbcu: append_translated_e3fbc(arg); return;
    case 0xe3ffcu: set_scratch_name_e3ffc(arg); return;
    /* GUI definition counting pass (table 0x161fb8). */
    case 0xf5fb0u: count_gui_window_f5fb0(); return;
    case 0xf5ffcu: store_gui_routine0_f5ffc(); return;
    case 0xf6024u: store_gui_routine1_f6024(); return;
    case 0xf604cu: store_gui_routine2_f604c(); return;
    case 0xf6074u: count_gui_entry_f6074(); return;
    case 0xf607cu: count_gui_title_f607c(); return;
    case 0xf60a8u: count_gui_text_f60a8(); return;
    case 0xf60ccu: count_gui_submenu_f60cc(); return;
    case 0xf60f0u: count_gui_scroll_f60f0(); return;
    case 0xf60fcu: report_gui_stray_parameter_f60fc(); return;
    case 0xa6a90u: report_gui_counts_a6a90(); return;
    case 0xabd2cu: set_gui_help_abd2c(); return;
    case 0xc8e44u: set_gui_palette_name_c8e44(); return;
    case 0xc909cu: set_gui_flic_fade_in_c909c(); return;
    case 0xc90a4u: set_gui_flic_fade_out_c90a4(); return;
    case 0xc90acu: fade_gui_screen_out_c90ac(); return;
    case 0xc90b8u: set_gui_picture_fade_in_c90b8(); return;
    case 0xc90ccu: set_gui_picture_name_c90cc(); return;
    /* GUI definition main pass (table 0x1621b4). */
    case 0xa61ecu: define_gui_window_a61ec(); return;
    case 0xa63a0u: define_gui_menu_a63a0(); return;
    case 0xa7604u: define_gui_icon_a7604(); return;
    case 0xf61a8u: set_gui_xpos_f61a8(); return;
    case 0xf61f0u: set_gui_ypos_f61f0(); return;
    case 0xf623cu: set_gui_xsize_f623c(); return;
    case 0xf62c8u: set_gui_work_xsize_f62c8(); return;
    case 0xf6324u: set_gui_ysize_f6324(); return;
    case 0xf63b0u: set_gui_work_ysize_f63b0(); return;
    case 0xf640cu: set_gui_background_f640c(); return;
    case 0xf653cu: set_gui_selected_background_f653c(); return;
    case 0xf6620u: set_gui_box_f6620(); return;
    case 0xf6718u: set_gui_selected_box_f6718(); return;
    case 0xf6804u: set_gui_line_width_f6804(); return;
    case 0xf6868u: set_gui_text_f6868(); return;
    case 0xf68e4u: set_gui_off_sprite_f68e4(); return;
    case 0xf6904u: set_gui_on_sprite_f6904(); return;
    case 0xf6924u: define_gui_title_f6924(); return;
    case 0xf6af4u: define_gui_close_f6af4(); return;
    case 0xf6bccu: define_gui_back_f6bcc(); return;
    case 0xf6c68u: define_gui_fullsize_f6c68(); return;
    case 0xf6d14u: define_gui_resize_f6d14(); return;
    case 0xf6e34u: define_gui_yscroll_f6e34(); return;
    case 0xf70a4u: define_gui_xscroll_f70a4(); return;
    case 0xf7314u: set_gui_offscreen_f7314(); return;
    case 0xf7330u: set_gui_no_overlap_f7330(); return;
    case 0xf734cu: set_gui_moveable_f734c(); return;
    case 0xf7368u: set_gui_open_f7368(); return;
    case 0xf7384u: set_gui_3d_f7384(); return;
    case 0xf73a0u: set_gui_no_jump_f73a0(); return;
    case 0xf73c0u: set_gui_jump_to_front_f73c0(); return;
    case 0xf73f0u: set_gui_style_f73f0(); return;
    case 0xf7424u: place_gui_in_front_f7424(); return;
    case 0xf74b4u: merge_gui_select_mask_f74b4(); return;
    case 0xf7518u: merge_pending_flags2_f7518(); return;
    case 0xf757cu: merge_gui_toggle_mask_f757c(); return;
    case 0xf75e0u: merge_pending_flags_f75e0(); return;
    case 0xf7658u: set_gui_routine_f7658(); return;
    case 0xf7694u: clear_gui_routine_f7694(); return;
    case 0xf76b0u: set_gui_redraw_routine_f76b0(); return;
    case 0xf76d8u: set_gui_update_routine_f76d8(); return;
    case 0xf7700u: set_gui_open_routine_f7700(); return;
    case 0xf7728u: set_gui_close_routine_f7728(); return;
    case 0xf7750u: set_gui_open_windows_f7750(); return;
    case 0xf7864u: set_gui_close_windows_f7864(); return;
    case 0xf79b0u: or_flag_mask_f79b0(); return;
    case 0xf79f0u: merge_gui_close_mask_f79f0(); return;
    case 0xf7a30u: set_gui_esg_f7a30(); return;
    case 0xf7a84u: set_gui_selected_f7a84(); return;
    case 0xf7aa0u: set_gui_disabled_f7aa0(); return;
    case 0xf7ac4u: set_gui_enabled_f7ac4(); return;
    case 0xf7b5cu: set_gui_data_f7b5c(); return;
    case 0xf7bc8u: set_gui_key_f7bc8(); return;
    case 0xf7ca4u: set_gui_shift_key_f7ca4(); return;
    case 0xf7cb8u: queue_gui_include_f7cb8(); return;
    case 0xf7d14u: set_gui_task_f7d14(); return;
    case 0xf7d84u: set_gui_editable_f7d84(); return;
    case 0xf7e88u: set_gui_text_length_f7e88(); return;
    case 0xf7f4cu: clear_gui_editable_f7f4c(); return;
    case 0xf7f70u: clear_gui_text_length_f7f70(); return;
    case 0xf7f8cu: set_gui_text_position_f7f8c(); return;
    case 0xf8010u: merge_flag_fields_f8010(); return;
    case 0xf8094u: set_gui_return_value_f8094(); return;
    case 0xf80bcu: set_gui_see_bits_drawn_f80bc(); return;
    case 0xf80c4u: set_gui_redraw_every_cycle_f80c4(); return;
    default: break;
    }
    if (dispatch_gui_jump_thunk(fn))
        return;
    /* The linear VGA drivers ignore the logical page; 0xdc280 cycles
     * three of them. */
    switch (fn) {
    case 0xc399cu: if (arg > 2u) break; select_buffer_15b758_both(); return;
    case 0xc3f1cu: if (arg > 2u) break; blit_screen_c3f1c(); virtual_present(); return;
    case 0xc3d7cu: if (arg > 2u) break; present_vesa_banked_c3d7c(); virtual_present(); return;
    case 0xc3a70u: if (arg > 2u) break; return;
    default:
        if (native_callback(fn, 1u, arg, 0u, 0u, 0u, NULL))
            return;
    }
    stop_at_guest_boundary(fn);
}

/* The parameter-context report of the GUI definition reader (0xf6124). */
void guest_fn_f6124(void)
{
    format_global_option_line();
}

void guest_fn_f6124_x(void)
{
    format_global_option_line();
}

void guest_fn_c37ec(void)
{
    free_buffers_c37ec();
}

void guest_fn_cdb20_x(void)
{
    init_video_mode_cdb20();
}

ef_addr32 native_palette_frame(void)
{
    /* Nested black and remapped RGB tables, including the final dword
     * fetch at byte 765. The earlier configuration frames are dead. */
    return TACTCOM_PROBE_FRAME;
}

ef_addr32 native_iff_frame(void)
{
    /* The 80-byte pathname expires before row decoding begins. */
    return TACTCOM_PROBE_FRAME;
}

/* IFF driver hooks installed by 0xc3430; the "war " format's set
 * (0xc3150, 0xc3170, 0xc31cc) is not recovered yet. */
void guest_callptr0_x(ef_addr32 fn)
{
    if (fn == 0x0009d770u || fn == 0x0009d77cu)
        return;
    switch (fn) {
    case 0x000d6960u: poll_gameport_cursor_d6960(); break; /* input poll hook 0x15bab8 */
    /* Flight key handlers (key binding tables, dispatch_pending_key_1a47c). */
    case 0x00003e54u: key_aid_group_mode_3e54(); break;
    case 0x00004010u: key_aid_group_hold_4010(); break;
    case 0x000175a0u: key_ignore_175a0(); break;
    case 0x000175a4u: key_bump_counter_175a4(); break;
    case 0x000175acu: key_cycle_highlight_175ac(); break;
    case 0x000175d4u: key_refresh_slots_175d4(); break;
    case 0x00017604u: key_pan_view_left_17604(); break;
    case 0x00017668u: key_pan_view_right_17668(); break;
    case 0x000176ccu: key_toggle_unit_marker_176cc(); break;
    case 0x00017724u: key_cockpit_mode6_17724(); break;
    case 0x00017754u: update_trigger_hold_17754(); break;
    case 0x0001795cu: key_digit0_1795c(); break;
    case 0x000179a0u: key_digit1_179a0(); break;
    case 0x000179e0u: key_digit2_179e0(); break;
    case 0x00017a20u: key_digit3_17a20(); break;
    case 0x00017a74u: key_digit4_17a74(); break;
    case 0x00017ac8u: key_digit5_17ac8(); break;
    case 0x00017b1cu: key_digit6_17b1c(); break;
    case 0x00017b70u: key_digit7_17b70(); break;
    case 0x00017bc4u: key_digit8_17bc4(); break;
    case 0x00017c18u: key_digit9_17c18(); break;
    case 0x00017cc4u: key_toggle_left_engine_17cc4(); break;
    case 0x00017d68u: key_toggle_right_engine_17d68(); break;
    case 0x00017e0cu: key_toggle_brakes_17e0c(); break;
    case 0x00017e4cu: key_tactical_map_17e4c(); break;
    case 0x00017eb4u: key_map_page_17eb4(); break;
    case 0x00017f38u: key_next_aam_17f38(); break;
    case 0x00018030u: key_select_gun_18030(); break;
    case 0x000180e8u: key_cockpit_mode2_180e8(); break;
    case 0x00018118u: toggle_hint_flag_18118(); break;
    case 0x000181b4u: key_next_agm_181b4(); break;
    case 0x00018258u: key_afterburner_on_18258(); break;
    case 0x000182f0u: key_afterburner_off_182f0(); break;
    case 0x00018358u: key_afterburner_toggle_18358(); break;
    case 0x000183a0u: key_eject_183a0(); break;
    case 0x000183fcu: key_drag_chute_183fc(); break;
    case 0x00018480u: key_toggle_hold_18480(); break;
    case 0x0001851cu: fire_idle_action_1851c(); break;
    case 0x0001857cu: key_toggle_map_grid_1857c(); break;
    case 0x0001858cu: key_decline_message_1858c(); break;
    case 0x0001859cu: key_accept_message_1859c(); break;
    case 0x000185acu: key_toggle_map_labels_185ac(); break;
    case 0x000185bcu: key_cycle_marker_185bc(); break;
    case 0x000185e8u: key_release_ground_stores_185e8(); break;
    case 0x0001872cu: key_release_cell_stores_1872c(); break;
    case 0x0001897cu: key_toggle_slow_clock_1897c(); break;
    case 0x000189ecu: key_screenshot_189ec(); break;
    case 0x00018b48u: key_aid_next_member_18b48(); break;
    case 0x00018b90u: key_aid_previous_member_18b90(); break;
    case 0x00018bc4u: key_nearest_target_18bc4(); break;
    case 0x00018d08u: key_next_target_18d08(); break;
    case 0x00018d44u: key_refresh_targets_18d44(); break;
    case 0x00018d80u: key_attack_tick_18d80(); break;
    case 0x00018db4u: key_damage_tick_18db4(); break;
    case 0x00018de8u: key_toggle_tactical_display_18de8(); break;
    case 0x00018e1cu: key_start_timer_18e1c(); break;
    case 0x00018e48u: key_toggle_autothrottle_18e48(); break;
    case 0x00018f48u: key_page12_18f48(); break;
    case 0x00018f8cu: key_page13_18f8c(); break;
    case 0x00018fc4u: key_page4_18fc4(); break;
    case 0x00018ffcu: key_next_waypoint_18ffc(); break;
    case 0x00019028u: key_previous_waypoint_19028(); break;
    case 0x00019054u: key_toggle_scene_overlay_19054(); break;
    case 0x0001908cu: key_camera_dir1_1908c(); break;
    case 0x0001912cu: key_camera_dir2_1912c(); break;
    case 0x000191ccu: key_camera_dir4_191cc(); break;
    case 0x0001926cu: key_camera_dir8_1926c(); break;
    case 0x0001930cu: key_camera_dir10_1930c(); break;
    case 0x000193acu: key_camera_dir20_193ac(); break;
    case 0x0001944cu: key_cycle_detail_1944c(); break;
    case 0x000194f0u: key_camera_centre_194f0(); break;
    case 0x00019574u: key_page1_19574(); break;
    case 0x000195acu: key_page1_off_195ac(); break;
    case 0x000195e0u: key_weapon_camera_195e0(); break;
    case 0x00019734u: key_target_camera_19734(); break;
    case 0x000197bcu: key_wingman_camera_197bc(); break;
    case 0x00019844u: key_toggle_view_label_19844(); break;
    case 0x0001987cu: key_pause_1987c(); break;
    case 0x000198f4u: key_skip_time_198f4(); break;
    case 0x000199e0u: key_camera_zoom_199e0(); break;
    case 0x00019a10u: key_flyby_camera_19a10(); break;
    case 0x00019a80u: run_flight_menu_19a80(); break;
    case 0x00056dc8u: send_map_message_56dc8(); break; /* map message prompt */
    case 0x00019bb8u: key_toggle_197257_19bb8(); break;
    case 0x00019bf0u: key_map_message_all_19bf0(); break;
    case 0x00019c2cu: key_map_message_team_19c2c(); break;
    case 0x00019c7cu: key_toggle_map_overlay_19c7c(); break;
    case 0x00019cb4u: key_layout_page_19cb4(); break;
    case 0x00019d00u: key_page2_off_19d00(); break;
    case 0x00019d34u: key_page3_off_19d34(); break;
    case 0x00019d68u: key_rotate_pages_19d68(); break;
    case 0x00019de0u: key_swap_pages_19de0(); break;
    case 0x00019e44u: key_page2_19e44(); break;
    case 0x00019e78u: key_page3_19e78(); break;
    case 0x00019eb0u: key_follow_camera_19eb0(); break;
    case 0x00019f48u: key_chase_camera_19f48(); break;
    case 0x00019fb8u: key_toggle_control_mode_19fb8(); break;
    case 0x00019fd8u: key_cycle_sound_19fd8(); break;
    case 0x0001a028u: key_none_1a028(); break;
    case 0x0001a02cu: key_music_1a02c(); break;
    case 0x0001a034u: key_music_1a034(); break;
    case 0x0001a03cu: key_music_1a03c(); break;
    case 0x0001a044u: key_rearm_1a044(); break;
    case 0x0001a0a0u: key_toggle_invulnerable_1a0a0(); break;
    case 0x0001a0e4u: key_attitude_freeze_1a0e4(); break;
    case 0x0001a0fcu: key_repeat_message_1a0fc(); break;
    case 0x0001a168u: key_toggle_197256_1a168(); break;
    case 0x0001a1a0u: key_toggle_1a6d1d_1a1a0(); break;
    case 0x0001a1d8u: key_scene_event30_1a1d8(); break;
    case 0x0001a1e4u: key_scene_event46_1a1e4(); break;
    case 0x0001a1f0u: key_scene_event47_1a1f0(); break;
    case 0x0001a1fcu: key_brighter_1a1fc(); break;
    case 0x0001a2b8u: key_darker_1a2b8(); break;
    case 0x0001ac80u: key_weapon_view_1ac80(); break;
    case 0x0001ad78u: key_orbit_view_1ad78(); break;
    case 0x0001ae6cu: key_tracking_view_1ae6c(); break;
    case 0x0001aef4u: key_cockpit_view_1aef4(); break;
    case 0x0001b004u: key_look_back_1b004(); break;
    case 0x0001b088u: key_wingman_view_1b088(); break;
    case 0x0001b22cu: key_drop_camera_1b22c(); break;
    case 0x0001b480u: key_follow_selection_1b480(); break;
    case 0x0001b49cu: key_scene_transition_1b49c(); break;
    case 0x0001b6b0u: target_view_1b6b0(); break;
    case 0x0001bb8cu: key_external_view_1bb8c(); break;
    case 0x0001bbf8u: key_flight_view_1bbf8(); break;
    case 0x0001bdf4u: key_launched_weapon_view_1bdf4(); break;
    case 0x0001be6cu: key_weapon_flight_view_1be6c(); break;
    case 0x0001c570u: key_rescale_clock_1c570(); break;
    case 0x00047efcu: key_radio_menu_47efc(); break;
    case 0x000fc8c0u: break; /* nop_fc8c0: default renderer frame callback */
    case 0x00058f1cu: draw_tactical_panel_58f1c(); break;
    case 0x00058f40u: draw_record_panel_58f40(); break;
    case 0x00058f50u: draw_full_tactical_map_58f50(); break;
    case 0x00059334u: draw_status_overlay_59334(); break;
    case 0x00058fa4u: draw_cockpit_panels_58fa4(); break;
    case 0x00076944u: nop_76944(); break;
    /* Game types (0x15bd40 table, env_game_type_da5cc). */
    case 0x000dbe28u: env_corridor_dbe28(); break; /* normal */
    case 0x000dbe30u: (void)env_planet2_dbe30(0u); break; /* corridor */
    case 0x000dbe54u: env_space_dbe54(); break; /* planet2 */
    case 0x000dbe5cu: (void)env_spacecorr_dbe5c(0u); break; /* space */
    case 0x000dbe80u: (void)env_rings_dbe80(0u); break; /* spacecorr */
    case 0x000dbeacu: (void)env_moon_dbeac(0u); break; /* rings */
    case 0x000dbedcu: env_inferno_dbedc(); break; /* moon */
    case 0x000dbee4u: env_shield_dbee4(); break; /* inferno */
    case 0x000dbeecu: env_city_dbeec(); break; /* shield */
    case 0x000dbef4u: break; /* city, building, cyber1: ret */
    case 0x000dbef8u: (void)env_day_dbef8(0u); break; /* night */
    case 0x000dbf24u: env_day_flag_dbf24(); break; /* day */
    case 0x000dbf2cu: env_unknown_game_type_dbf2c(); break; /* unknown */
    /* Level-text commands (0x15bb78 table, run_named_handler_da190). */
    case 0x000da1b4u: env_darkside_fade_da1b4(); break; /* fade_n_range */
    case 0x000da2b0u: (void)env_clouds_da2b0(0u); break; /* darkside_fade */
    case 0x000da2b8u: env_altitude_da2b8(); break; /* clouds */
    case 0x000da360u: env_altitude2_da360(); break; /* altitude */
    case 0x000da408u: env_ground_da408(); break; /* altitude2 */
    case 0x000da4b0u: env_ceiling_da4b0(); break; /* ground */
    case 0x000da518u: env_planet_number_da518(); break; /* ceiling */
    case 0x000da580u: env_game_type_da580(); break; /* planet_number */
    case 0x000da5ccu: env_game_type_da5cc(); break; /* game_type */
    case 0x000da644u: env_load_pal_da644(); break; /* load_pal */
    case 0x000da748u: env_load_cock_pal_da748(); break; /* load_cock_pal */
    case 0x000da7fcu: env_load_missile_palette_da7fc(); break; /* load_darkside_pal */
    case 0x000da8c4u: env_load_missile_pal_da8c4(); break; /* load_missile_pal */
    case 0x000da964u: env_world_name_da964(); break; /* set_darkside_values */
    case 0x000dabc8u: env_map_name_dabc8(); break; /* set_world_name */
    case 0x000da9d4u: env_xmap_name_da9d4(); break; /* set_map_name */
    case 0x000daa5cu: env_mmap_name_daa5c(); break; /* set_xmap_name */
    case 0x000dab40u: env_ref_point_dab40(); break; /* set_mmap_name */
    case 0x000dac2cu: env_ref_point_dac2c(); break; /* ref_point */
    case 0x000dad4cu: env_lightning_point_dad4c(); break; /* lightning_point */
    case 0x000dae40u: env_set_nb_craters_dae40(); break; /* set_nb_craters */
    case 0x000daef4u: env_load_craters_daef4(); break; /* load_craters */
    case 0x000db0b4u: env_load_player_virtual_db0b4(); break; /* load_smoke */
    case 0x000db16cu: env_load_player_db16c(); break; /* load_player_virtual */
    case 0x000db114u: env_load_player_sort_db114(); break; /* load_player */
    case 0x000db1c4u: env_set_flak_count_db1c4(); break; /* load_player_sort */
    case 0x000db21cu: env_load_flak_db21c(); break; /* set_nb_flak */
    case 0x000db808u: env_load_flak_db808(); break; /* load_flak */
    case 0x000db8a8u: env_unfix_horizon_db8a8(); break; /* fix_horizon */
    case 0x000db8b0u: (void)env_load_horizon_db8b0(0u); break; /* unfix_horizon */
    case 0x000db8bcu: env_load_horizon_db8bc(); break; /* load_horizon */
    case 0x000db28cu: env_heavenly_body_db28c(); break; /* heavenly_body */
    case 0x000db4d4u: env_sun_flare_db4d4(); break; /* sun_flare */
    case 0x000db654u: env_tmsun_flare_db654(); break; /* tmsun_flare */
    case 0x000db420u: env_cloud_fade_db420(); break; /* sun_texture */
    case 0x000db730u: env_cloud_fade_db730(); break; /* cloud_fade */
    case 0x000dba40u: env_missile_hit_dba40(); break; /* cannon_hit */
    case 0x000dbb70u: env_bomb_hit_dbb70(); break; /* missile_hit */
    case 0x000dbca0u: env_craft_hit_building_dbca0(); break; /* bomb_hit */
    case 0x000db9a8u: env_craft_hit_ground_db9a8(); break; /* craft_hit_building */
    case 0x000db95cu: env_craft_hit_water_db95c(); break; /* craft_hit_ground */
    case 0x000db9f4u: env_cannon_hit_concrete_db9f4(); break; /* craft_hit_water */
    case 0x000dbad8u: env_cannon_hit_ground_dbad8(); break; /* cannon_hit_concrete */
    case 0x000dba8cu: env_cannon_hit_water_dba8c(); break; /* cannon_hit_ground */
    case 0x000dbb24u: env_missile_hit_concrete_dbb24(); break; /* cannon_hit_water */
    case 0x000dbc08u: env_missile_hit_ground_dbc08(); break; /* missile_hit_concrete */
    case 0x000dbbbcu: env_missile_hit_water_dbbbc(); break; /* missile_hit_ground */
    case 0x000dbc54u: env_bomb_hit_concrete_dbc54(); break; /* missile_hit_water */
    case 0x000dbd38u: env_bomb_hit_ground_dbd38(); break; /* bomb_hit_concrete */
    case 0x000dbcecu: env_bomb_hit_water_dbcec(); break; /* bomb_hit_ground */
    case 0x000dbd84u: env_depth_fade_dbd84(); break; /* bomb_hit_water */
    case 0x000da224u: env_coltab_da224(); break; /* depth_fade */
    case 0x000dbff8u: env_coltab_dbff8(); break; /* coltab */
    case 0x000dc094u: env_init3d_file_dc094(); break; /* init3d_file */
    case 0x000dc124u: env_east_west_palettes_dc124(); break; /* east_west_palettes */
    case 0x000db32cu: parse_angle_line_db32c(); break; /* setsun */
    case 0x000dbdd0u: env_normal_dbdd0(); break; /* unknown command */
    /* Mission-file commands (0x127b34 table, dispatch_command_50f54). */
    case 0x00052128u: note_extension_52128(); break; /* unc_start */
    case 0x000511f8u: way_511f8(); break; /* way */
    case 0x000512a8u: world_512a8(); break; /* world */
    case 0x0005158cu: type_5158c(); break; /* type */
    case 0x00051180u: store_way_51180(); break; /* storeway */
    case 0x00051230u: store_world_51230(); break; /* storeworld */
    case 0x00051514u: store_type_51514(); break; /* storetype */
    case 0x0005154cu: over_type_5154c(); break; /* overtype */
    case 0x00051268u: over_world_51268(); break; /* overworld */
    case 0x000511b8u: over_way_511b8(); break; /* overway */
    case 0x000515acu: start_515ac(); break; /* start */
    case 0x00051628u: over_start_51628(); break; /* overstart */
    case 0x000519f0u: angles_519f0(); break; /* angles */
    case 0x00051a30u: speed_51a30(); break; /* speed */
    case 0x00051aa0u: target_51aa0(); break; /* targ */
    case 0x00051a48u: set_id_number_51a48(); break; /* setidnum */
    case 0x00051a60u: set_mobile_id_51a60(); break; /* setmobileid */
    case 0x00051d18u: timer_51d18(); break; /* timer */
    case 0x000516fcu: plane_516fc(); break; /* plane */
    case 0x00051740u: weapons_51740(); break; /* weapons */
    case 0x00051f60u: default_weapons_51f60(); break; /* default_weapons */
    case 0x00052160u: set_cruise_52160(); break; /* setcruise */
    case 0x00051a78u: countdown_51a78(); break; /* countdown */
    case 0x000517b0u: complete_517b0(); break; /* complete */
    case 0x00051d30u: set_bob_semaphore_51d30(); break; /* setbob */
    case 0x00051e6cu: set_global_semaphore_51e6c(); break; /* setglob */
    case 0x00051f68u: flak_51f68(); break; /* flak */
    case 0x0005202cu: message_5202c(); break; /* message */
    case 0x000520b0u: set_time_520b0(); break; /* settime */
    case 0x00051f58u: world_exit_51f58(); break; /* worldexit */
    case 0x00051c48u: store_start_51c48(); break; /* storestart */
    case 0x00051cc8u: restore_start_51cc8(); break; /* restorestart */
    case 0x00051958u: store_last_position_51958(); break; /* storelastpos */
    case 0x00051c88u: store_angles_51c88(); break; /* storeangles */
    case 0x00051cf0u: restore_angles_51cf0(); break; /* restoreangles */
    case 0x00051218u: sprite_num_51218(); break; /* sprite_num */
    case 0x000527c4u: if_527c4(); break; /* if */
    case 0x00052a70u: return_52a70(); break; /* return */
    case 0x000529dcu: set_parameter_529dc(); break; /* setpar */
    case 0x00052694u: misplaced_else_52694(); break; /* else */
    case 0x00051364u: add_shape_51364(); break; /* addshape */
    case 0x00051440u: add_exact_shape_51440(); break; /* xaddshape */
    /* Polygon edge steppers (0x486da0). */
    case 0x00101040u: advance_affine_edges_101040(); break;
    case 0x001011f8u: advance_depth_edges_1011f8(); break;
    case 0x001010f4u: advance_flat_depth_edges_1010f4(); break;
    /* Polygon span drawers (0x486da4). */
    case 0x000d3900u: draw_perspective_span_d3900(); break;
    case 0x000d3cb0u: draw_textured_span_d3cb0(); break;
    case 0x000d3e50u: draw_perspective_transparent_span_d3e50(); break;
    case 0x000d4250u: draw_transparent_span_d4250(); break;
    case 0x000d4370u: draw_masked_transparent_span_d4370(); break;
    case 0x000d53ffu: draw_atlas_texture_span_d53ff(); break;
    case 0x000d5a90u: draw_blended_texture_span_d5a90(); break;
    case 0x000ff498u: draw_masked_perspective_span_ff498(); break;
    case 0x000ff81cu: draw_masked_perspective_span_ff81c(); break;
    case 0x000ffdb0u: draw_wide_texture_span_ffdb0(); break;
    case 0x000d3c50u: redraw_wide_span_d3c50(); break;
    case 0x000d4430u: draw_dithered_span_d4430(); break;
    case 0x000d44b0u: draw_shaded_span_d44b0(); break;
    case 0x000d4510u: fill_span_d4510(); break;
    case 0x000ff3bcu: draw_textured_span_ff3bc(); break;
    case 0x000fef9cu: draw_probe_span_fef9c(); break;
    case 0x000feff4u: count_probe_span_feff4(); break;
    case 0x000ff054u: draw_stipple_span_ff054(); break;
    case 0x000ff0acu: draw_xor_span_ff0ac(); break;
    case 0x000ff0f4u: draw_and_span_ff0f4(); break;
    case 0x000ff13cu: draw_or_span_ff13c(); break;
    case 0x000ff184u: draw_shadow_span_ff184(); break;
    case 0x000ff1ccu: draw_translucent_span_ff1cc(); break;
    case 0x000ff214u: draw_shade_ramp_span_ff214(); break;
    case 0x000ff28cu: draw_ripple_span_ff28c(); break;
    case 0x000ffe78u: draw_displaced_span_ffe78(); break;
    case 0xc1d94u: read_ilbm_palette_c1d94(); break;
    case 0xc3000u: decode_iff_screen_c3000(); break;
    case 0x84c84u: play_queued_messages_84c84(); break;
    default:
        if (!native_callback(fn, 0u, 0u, 0u, 0u, 0u, NULL))
            stop_at_guest_boundary(fn);
    }
}

uint32_t guest_callptr0_ret_x(ef_addr32 fn)
{
    if (fn == 0x0009d778u)
        return return_zero_9d778();
    if (fn == 0xc1cbcu)
        return read_ilbm_header_c1cbc();
    if (fn == 0xe28e0u) {
        /* Clock callback: a read costs 1 ms so polling loops see time pass. */
        advance_virtual_time(1000u);
        return read_ticks_e28e0();
    }
    {
        uint32_t result;
        if (native_callback(fn, 0u, 0u, 0u, 0u, 0u, &result))
            return result;
    }
    stop_at_guest_boundary(fn);
    return 0;
}

uint32_t guest_fn_e2b54(void) { return get_global_e2b54(); }
uint32_t guest_fn_a7900(ef_addr32 name) { return (uint32_t)open_slot_a7900(name); }
uint32_t guest_fn_a7ae0(uint32_t handle, uint32_t flag) { return seek_end_a7ae0(handle, flag); }
/* 0xf9ee0 from 0xb3c04: the JR wrapper holds the unpacked length at +4 and
 * the stream at +8. The read buffer's end is not passed, so the input is
 * bounded only by guest RAM. */
void guest_fn_f9ee0_x(uint32_t dest, uint32_t packed)
{
    (void)native_decode_rj(dest, packed, EF_DECOMP_RAM_SIZE - (packed + 8u),
                           EF_U32(packed + 4u));
}

/* 0xfa02c decodes an RA member from the handle through its own buffer. The
 * native stand-in reads the whole member into a heap block and decodes it
 * with the recovered memory decoder 0x10da50, which shares the format. */
uint32_t guest_fn_fa02c_x(uint32_t handle, uint32_t dest)
{
    uint32_t bytes = seek_end_a7ae0(handle, 0);
    uint32_t block, result;
    (void)seek_start_a7ab4(handle, 0);
    block = tail_jump_c3f70(bytes);
    if (block == 0u)
        stop_at_guest_boundary(0x000fa02cu);
    (void)read_handle_a79d4(handle, bytes, block);
    result = unpack_ra_10da50(block, dest);
    (void)tail_jump_c3f80(block);
    return result;
}
void guest_callptr_esi_frame_x(ef_addr32 fn, uint32_t esi, uint32_t frame_arg)
{
    if (fn == 0x000c4e3bu) {
        normalize_scene_record_c4e3b(esi, frame_arg);
        return;
    }
    stop_at_guest_boundary(fn);
}

uint32_t guest_callptr_stack1_ret_x(ef_addr32 fn, uint32_t arg)
{
    /* Script record lookup hook 0x132b14. */
    switch (fn) {
    case 0x0016010eu: return (uint32_t)record_word_16010e(arg);
    case 0x0009e08cu: return EF_U32(0x0041714cu); /* the value 0x9e094 saved */
    default: break;
    }
    stop_at_guest_boundary(fn);
    return 0u;
}

/* Renderer object handlers (0xc3f88 table): EBX type, ESI object index. */
void guest_callptr_ebxesi_x(ef_addr32 fn, uint32_t kind, uint32_t index)
{
    (void)kind;
    switch (fn) {
    case 0x000c5551u: render_object_stream_a_c5551(index); return;
    case 0x000c5681u: render_object_stream_b_c5681(index); return;
    case 0x000c547fu: renderer_toggle_opcode_a_c547f(index); return;
    case 0x000c549eu: renderer_reset_opcode_a_c549e(index); return;
    case 0x000c54b7u: renderer_toggle_opcode_b_c54b7(index); return;
    case 0x000c54d6u: renderer_reset_opcode_b_c54d6(index); return;
    case 0x000c552eu: scale_entry_c552e(index); return;
    case 0x000c565eu: scale_entry_c565e(index); return;
    case 0x000c5518u: load_parameters_scale_entry_c5518(index); return;
    case 0x000c5648u: load_parameters_scale_entry_c5648(index); return;
    case 0x000c5764u: load_parameters_scale_entry_c5764(index); return;
    case 0x000c579du: render_object_stream_c_c579d(index); return;
    default: break;
    }
    stop_at_guest_boundary(fn);
}

/* Raster point hooks (0xfc894/0xfc898): EBX x, ESI y, CH colour. */
void guest_callptr_point_x(ef_addr32 fn, uint32_t x, uint32_t y, uint8_t colour)
{
    switch (fn) {
    case 0x000fedccu: put_pixel_fedcc(y, x, colour); return;
    case 0x000feddcu: put_block2_feddc(y, x, colour); return;
    default: stop_at_guest_boundary(fn);
    }
}

void guest_callptr3r_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c)
{
    if (run_page_hook(fn, a, b))
        return;
    if (!native_callback(fn, 3u, a, b, c, 0u, NULL))
        stop_at_guest_boundary(fn);
}

void guest_callptr4_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    if (run_page_hook(fn, a, b))
        return;
    if (!native_callback(fn, 4u, a, b, c, d, NULL))
        stop_at_guest_boundary(fn);
}

/* Polygon edge setup routines (0x486da8) for draw_polygon_spans_1016e0. */
uint32_t guest_callptr4_ret_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    switch (fn) {
    /* Clip-plane tests (plane records +0x14): EAX plane, EDX/EBX/ECX x/y/z. */
    case 0x000ce498u: return plane_eval_sign_ce498(a, (int32_t)b, (int32_t)c, (int32_t)d);
    case 0x000ce51cu: return plane_eval_yz_ce51c(a, (int32_t)b, (int32_t)c, (int32_t)d);
    case 0x000ce538u: return plane_eval_xz_ce538(a, (int32_t)b, (int32_t)c, (int32_t)d);
    case 0x000ce550u: return plane_eval_z_ce550(a, b, c, (int32_t)d);
    case 0x0010157cu: return (uint32_t)setup_affine_edge_10157c(a, b, c, d);
    case 0x001014a4u: return (uint32_t)setup_edge_step_1014a4(a, b, c, d);
    case 0x00101370u: return (uint32_t)setup_depth_edge_101370(a, b, c, d);
    /* UI record scans (0x20f428): EAX mode, EDX path, EBX suffix, ECX out. */
    case 0x0008b684u: return scan_directory_entry_8b684((int16_t)a, b, c, d);
    case 0x0008b6e0u: return next_list_token_8b6e0(a, b, d);
    default: {
        uint32_t result;
        if (native_callback(fn, 4u, a, b, c, d, &result))
            return result;
        stop_at_guest_boundary(fn);
    }
    }
    return 0;
}
uint8_t guest_fn_10da50(ef_addr32 a0, uint32_t a1) { return (uint8_t)unpack_ra_10da50(a0, a1); }
void guest_fn_16018a_x(void) { append_table_entry_16018a(); }
void guest_fn_160329_x(void) { append_rotated_script_entry_160329(); }
void guest_fn_9fe1c_x(int32_t a0) { unlink_record_9fe1c(a0); }
void guest_fn_a207c(ef_addr32 a0, ef_addr32 a1) { step_animation_script_a207c(a0, a1); }
void guest_fn_a2728(int32_t a0, int32_t a1, int32_t a2, int32_t a3) { start_coordinate_page_record_a2728(a0, a1, a2, a3); }
uint32_t guest_fn_b1b8b(ef_addr32 a0) { return (uint32_t)strlen_ds(a0); }
ef_addr32 guest_fn_b3f58(int32_t a0) { return (ef_addr32)lookup_id_b3f58(a0); }
void guest_fn_dc832(uint32_t a0, uint32_t a1, uint32_t a2) { (void)memcpy_dc832(a0, a1, a2); }
void guest_fn_e3cac(ef_addr32 a0) { load_named_resource_e3cac(a0); }
void guest_fn_e95c0(uint32_t a0, uint32_t a1, uint32_t a2) { build_rotation_matrix_e95c0(a0, a1, a2); }
void guest_fn_e977c(uint32_t a0, uint32_t a1, uint32_t a2) { build_rotation_matrix_e977c(a0, a1, a2); }
uint32_t guest_fn_ea20c_w(ef_addr32 a0, ef_addr32 a1) { return (uint32_t)hash_and_run_ea20c(a0, a1); }
void guest_fn_ea9a0(ef_addr32 a0, int32_t a1, int32_t a2, int32_t a3) { set_vector3_from_words(a0, a1, a2, a3); }
uint32_t call_page_point_request(ef_addr32 target, ef_addr32 request)
{
    (void)request;
    stop_at_guest_boundary(target);
    return 0u;
}

void guest_callptr4s2_x(ef_addr32 fn, int32_t a, int32_t b, int32_t c, int32_t d,
                        int32_t s0, int32_t s1)
{
    (void)c; (void)d; (void)s0; (void)s1;
    if (run_page_hook(fn, (uint32_t)a, (uint32_t)b))
        return;
    stop_at_guest_boundary(fn);
}
void guest_fn_107310_s(void) { load_colour_table_107310(); }
uint32_t guest_fn_1092b0(ef_addr32 a0) { return (uint32_t)parse_decimal_1092b0(a0); }
uint16_t guest_fn_9de08(ef_addr32 a0, uint32_t a1) { return (uint16_t)load_page_9de08(a0, a1); }
uint32_t guest_fn_a4380(ef_addr32 a, ef_addr32 b) { return (uint32_t)guest_strcmp(a, b); }
/* 0xfc795 and 0x10d80b pass the flat heap selector, which the heap ignores. */
uint32_t heap_data_selector(void) { return 0u; }
ef_addr32 heap_alloc_mode1_10d689(uint32_t size)
{
    (void)size;
    fatal_unexpected("DPMI/DOS heap allocation (0x10d689)");
    return 0u;
}
void ef_heap_allocate_extended(uint32_t size, ef_heap_extended_result *result)
{
    (void)size; (void)result;
    fatal_unexpected("X-32 extended heap allocation (INT 21h 0x80004800)");
}

/* The native heap never obtains DOS or DPMI blocks (see the allocators
 * above), so releasing one means the heap lists are corrupt. */
void ef_heap_release_dos(uint32_t selector)
{
    (void)selector;
    fatal_unexpected("DOS heap block release (INT 21h AH=49h)");
}

void ef_heap_release_dpmi(uint16_t handle_low, uint16_t handle_high)
{
    (void)handle_low; (void)handle_high;
    fatal_unexpected("DPMI heap block release (INT 31h AX=0502h)");
}

/* 0x10d1fd passes the flat DS selector, which the heap ignores. */
uint32_t heap_resize_data_selector(void) { return 0u; }

/* INT 31h AX=0503h: the native heap has no DPMI blocks, so report the
 * resize as failed (carry set); 0xe8651 then allocates and copies. */
void resize_dpmi_heap(uint32_t size, uint32_t handle, ef_heap_dpmi_result *result)
{
    (void)size; (void)handle;
    memset(result, 0, sizeof *result);
    result->carry = 1u;
}

uint32_t guest_fn_a45b3(void) { return step_generator_a45b3(); }

/* 0x10d63b reads the DS limit only when 0x132a60 is clear, which the
 * native startup never leaves it. */
uint32_t heap_segment_end(void)
{
    fatal_unexpected("segment-limit heap size (0x10d63b)");
    return 0u;
}
/* LSL DS + 1 in 0x10d80b; no native segment limit is modeled yet. */
uint32_t growth_segment_end(void)
{
    fatal_unexpected("heap growth through the DS limit (0x10d80b)");
    return 0u;
}

/* The view-entry text editor (view_entry_editor.c) is not in the native
 * build yet. */
void dispatch_extended_view_entry_e1958(ef_addr32 address)
{
    (void)address;
    fatal_unexpected("view entry text editor (0xe1958)");
}

uint32_t guest_fn_10f4df(uint32_t a0) { return (uint32_t)call_fa95f_from_start(a0); }
uint32_t guest_fn_1101be(uint32_t a0) { return (uint32_t)is_device_handle_1101be(a0); }
uint32_t guest_fn_110393_x(uint32_t a0, ef_addr32 a1, uint32_t a2) { return (uint32_t)dos_write_110393(a0, a1, a2); }
void guest_fn_a4cb4(uint32_t a0) { activate_widget_a4cb4(a0); }
ef_addr32 guest_fn_a46cc(ef_addr32 text) { return find_named_or_abort_a46cc(text); }
void guest_fn_a4d90(ef_addr32 text) { (void)apply_a4cb4_a4d90(text); }
void guest_fn_a4db0(ef_addr32 a) { (void)apply_a4b80_a4db0(a); }
void guest_fn_a73cc(ef_addr32 a, ef_addr32 b, uint32_t c) { (void)set_widget_bit6_a73cc(a, b, (uint8_t)c); }
void guest_fn_abe44(ef_addr32 a) { copy_last_token_abe44(a); }
uint8_t guest_fn_bc465_x(uint32_t a0) { return (uint8_t)digit_character(a0); }
uint32_t guest_fn_e284c(uint32_t a0, uint32_t a1) { return (uint32_t)text_width_e284c(a0, a1); }
void guest_fn_e5960(ef_addr32 a0) { compute_rect_e5960(a0); }
ef_addr32 guest_fn_ebd30(uint32_t a0) { (void)a0; return (ef_addr32)get_address_ebd30(); }
ef_addr32 guest_fn_ebd36(uint32_t a0) { (void)a0; return (ef_addr32)get_address_ebd36(); }
uint32_t guest_fn_fa89a_x(void) { return (uint32_t)get_global_fa89a(); }
uint32_t guest_fn_fa95f(uint32_t a0, uint32_t a1, uint32_t a2) { return (uint32_t)lseek_fa95f(a0, a1, a2); }
ef_addr32 guest_fn_fc795(uint32_t a0) { return (ef_addr32)allocate_heap_fc795(a0); }
uint32_t guest_tail_fa9a0(uint32_t a0) { return (uint32_t)close_handle_fa9a0(a0); }
uint32_t guest_tail_fe541(uint32_t a0) { return (uint32_t)delete_file_fe541(a0); }
/* 0x1104b8 ignores the selector the heap release passes. */
uint32_t release_data_selector(void) { return 0u; }
void guest_fn_a63c0_x(uint32_t a) { update_widget_metrics_a63c0(a); }
uint32_t guest_fn_bc4da(ef_addr32 key, uint32_t extra) { return close_stream_record_bc4da(key, extra); }
void guest_fn_ce830(ef_addr32 object, uint32_t value) { clip_polygon_ce830(object, value); }
uint32_t guest_fn_e588c_ret_x(ef_addr32 record) { return apply_record_e588c(record); }
void guest_fn_fc8cc(uint32_t first, uint32_t second) { project_vertices_fc8cc(first, second); }

/* Quick-combat page setup (enter_hiscore_screen_4e14). */
void guest_fn_40dc_x(uint32_t a) { hiscore_refresh_display_40dc(a); }
void guest_fn_41fc_x(void) { (void)hiscore_load_41fc(); }
void guest_fn_42a4_x(void) { (void)hiscore_save_42a4(); }
void guest_fn_7bee8_x(uint32_t a) { load_ui_mission_list_7bee8(a); }
void guest_fn_a72d8(ef_addr32 node) { enable_widget_a72d8(node); }
uint32_t guest_fn_105a4(ef_addr32 a, ef_addr32 b, ef_addr32 c, ef_addr32 d, ef_addr32 name)
{
    return read_four_words_105a4(a, b, c, d, name);
}
void guest_release_parser_buffer(ef_addr32 buffer) { (void)tail_jump_cc768(buffer); }

/* Indirect calls not yet reached by the native menu. */
void guest_callptr2r_x(ef_addr32 fn, int32_t a, int32_t b)
{
    if (run_page_hook(fn, (uint32_t)a, (uint32_t)b))
        return;
    switch (fn) {
    case 0x00084b74u: setup_dialog_41028(); return; /* InitPickMiss thunk */
    case 0x00084bc4u: enter_hiscore_screen_4e14(); return; /* arcNextDifficulty thunk */
    case 0x00084b7cu: show_main_widgets_7cc5c(); return; /* InitSim2 thunk */
    default:
        if (!dispatch_gui_jump_thunk(fn) &&
            !native_callback(fn, 2u, (uint32_t)a, (uint32_t)b, 0u, 0u, NULL))
            stop_at_guest_boundary(fn);
    }
}

void guest_callptr3_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c)
{
    report_game_error(fn, a, b, c, 0u);
    stop_at_guest_boundary(fn);
}

void guest_callptr3s_x(ef_addr32 fn, uint32_t a, uint32_t b, uint32_t c)
{
    switch (fn) {
    /* Pixel callbacks installed at 0x420950. */
    case 0x000fedfcu: plot_double_pixel_fedfc(a, (int32_t)b, (int32_t)c); return;
    case 0x000fee30u: plot_pixel_fee30(a, (int32_t)b, (int32_t)c); return;
    default: stop_at_guest_boundary(fn);
    }
}

void guest_callptr_esi_x(ef_addr32 fn, uint32_t esi)
{
    switch (fn) {
    /* Patterned line of the outline boxes (renderer_viewport_six_e7a34). */
    case 0x0010d188u: draw_patterned_line_10d188(esi); return;
    default: stop_at_guest_boundary(fn);
    }
}

uint8_t guest_callptr_esi_carry_x(ef_addr32 fn, uint32_t esi)
{
    switch (fn) {
    /* Line clipper: carry when the line lies outside the viewport. */
    case 0x000fd518u: return clip_line_to_viewport(esi);
    default: stop_at_guest_boundary(fn);
    }
    return 1u;
}
uint32_t guest_fn_9d524(ef_addr32 a, ef_addr32 b) { return (uint32_t)ascii_stricmp_9d524(a, b); }
uint32_t guest_string_length(ef_addr32 string) { return strlen_ds(string); }
uint64_t invoke_registered_clear(uint32_t offset, uint32_t index)
{
    guest_callptr0_x(EF_U32(0x0041e971u + offset));
    return ((uint64_t)index << 32) | offset;
}
uint32_t guest_tail_abec4(uint32_t a) { clear_registered_callbacks(); return a; }
void guest_fn_ac7c0_w(void) { (void)tail_jump_ac7c0(0u); }
void guest_fn_ac0e0_w(void) { reset_ui_state_ac0e0(); }
void guest_fn_ac408_w(uint32_t text) { show_text_ac408(text); }
uint32_t guest_fn_ac5f8_w(uint32_t a) { return run_frame_step_ac5f8(a); }
uint32_t guest_fn_11004b(void) { return dos_time_hundredths_11004b(); }
void guest_fn_a4a20(uint32_t value) { promote_entry_and_children_a4a20(value); }
void guest_fn_a4a94(uint32_t value) { remove_entry_and_children_a4a94(value); }
void guest_fn_a4b80(uint32_t index) { close_widget_a4b80(index); }
void guest_fn_a5ca4_x(uint32_t record) { draw_widget_frame_a5ca4(record); }
void guest_fn_a6038(void) { redraw_entries_a6038(); }
void guest_fn_a6d00(ef_addr32 widget) { draw_widget_a6d00(widget); }
void guest_fn_abb00_x(uint32_t a) { compute_view_window_abb00(a); }
void guest_fn_abde4(void) { run_entry_callbacks_abde4(); }
void guest_fn_acbe4_x(uint32_t a) { hit_test_pointer_acbe4(a); }
void guest_fn_acfb8_x(uint32_t a) { update_pointer_acfb8(a); }
uint32_t guest_fn_c382c(void) { return get_global_c382c(); }
void guest_fn_cd7a0(void) { free_table_blocks_cd7a0(); }
uint16_t guest_fn_ce064_x(void) { return (uint16_t)mouse_read_buttons_ce064(); }
void guest_fn_ce328_w(int32_t a, int32_t b, int32_t c, int32_t d) { latch_values_ce328((uint32_t)a, (uint32_t)b, (uint32_t)c, (uint32_t)d); }
void guest_fn_ce354(void) { rebuild_clip_planes_ce354(); }
void guest_fn_d663c(ef_addr32 a) { apply_palette_d663c(a); }
void guest_fn_dc2c0(void) { clear_buffer_dc2c0(); }
void guest_fn_dc3d5(void) { reset_scale_dc3d5(); }
void guest_fn_e4c9c_w(ef_addr32 unit) { draw_window_background_e4c9c(unit); }
uint8_t guest_fn_e5870_x(uint32_t record) { return apply_record_e5870(record); }
uint32_t guest_fn_f18a4_x(uint32_t a) { return dispatch_view_entry_transition_f18a4(a); }
uint32_t guest_fn_f1a70_x(void) { return dispatch_view_shortcut_f1a70(); }
uint32_t guest_tail_c9fc4(uint32_t a) { present_frame_c9fc4(); return a; }
void guest_tail_dc2c0(void) { clear_buffer_dc2c0(); }
void guest_fn_11f287_x(ef_addr32 a0, ef_addr32 a1) { (void)dos_regblock_int21_11f287(a0, a1); }
ef_addr32 guest_fn_a4678(ef_addr32 a0) { return (ef_addr32)find_registered_a4678(a0); }
void guest_fn_a499c(uint32_t a0) { append_entry_and_children_a499c(a0); }
void guest_fn_a4ec0(ef_addr32 a0) { init_widget_margins(a0); }
void guest_fn_a4eec(ef_addr32 a0) { update_loadout_maxima_a4eec(a0); }
void guest_fn_a51dc(ef_addr32 a0) { update_widget_child_a51dc(a0); }
void guest_fn_a54f0(ef_addr32 a0) { forward_widget_position(a0); }
void guest_fn_a5764(uint32_t a0) { layout_window_scrollbars_a5764(a0); }
void guest_fn_a59ac(ef_addr32 a0) { clear_child_words_a59ac(a0); }
void guest_fn_a66a0(ef_addr32 a0) { walk_children_a66a0(a0); }
void guest_fn_a6998(ef_addr32 a0) { refresh_children_a6998(a0); }
void guest_fn_a6a64(ef_addr32 a0) { walk_children_a6a64(a0); }
void guest_fn_a729c(ef_addr32 a0, ef_addr32 a1) { notify_group_a729c(a0, a1); }
void guest_fn_a7380(ef_addr32 a0) { clear_widget_dirty(a0); }
void guest_fn_ab47c(uint32_t a0) { restore_parser_state_ab47c(a0); }
void guest_fn_cc768(ef_addr32 a0) { (void)tail_jump_cc768(a0); }
void guest_fn_cf3a4(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) { draw_line_cf3a4(a0, a1, a2, a3, a4); }
void guest_fn_d1c54_x(ef_addr32 a0, uint32_t a1, uint32_t a2) { write_log_d1c54(a0, a1, a2); }
void guest_fn_e1e6c_3(uint32_t a0, uint32_t a1, uint32_t a2) { wrap_text_lines_e1e6c(a0, a1, a2); }
void guest_fn_e7a34_x(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5) { renderer_viewport_six_e7a34(a0, a1, a2, a3, a4, a5); }
/* Both resource read hooks (0x9cbc4, 0x9cfa4) preserve EBX and ECX, which
 * hold the buffer at the call. */
uint64_t read_page_names(ef_addr32 target, ef_addr32 name, ef_addr32 buffer)
{
    guest_callptr_eaxedx_x(target, name, buffer);
    return ((uint64_t)buffer << 32) | buffer;
}
uint64_t read_string_file(ef_addr32 target, ef_addr32 name, ef_addr32 buffer)
{
    guest_callptr_eaxedx_x(target, name, buffer);
    return ((uint64_t)buffer << 32) | buffer;
}
ef_addr32 guest_select_dialog_widget(ef_addr32 root, ef_addr32 name)
{
    return find_widget_checked_a78bc(root, name);
}
ef_addr32 guest_fn_a78bc_x(ef_addr32 root, ef_addr32 name) { return find_widget_checked_a78bc(root, name); }
void guest_blit_clip_ca290(ef_addr32 bitmap, ef_addr32 clip, uint32_t sx, uint32_t sy,
                           uint32_t width, uint32_t height, uint32_t x, uint32_t y,
                           uint32_t stride)
{
    blit_bitmap_clipped_ca290(bitmap, clip, sx, sy, width, height, x, y, stride);
}
void guest_masked_blit_cd82c(uint32_t y, uint32_t x, uint32_t height, uint32_t width,
                             uint32_t sy, uint32_t sx, ef_addr32 bitmap)
{
    blit_masked_cd82c(y, x, height, width, sy, sx, bitmap);
}
uint8_t dos_dispatch_int21_11f287(uint32_t *a, uint32_t *b, uint32_t *c,
                                  uint32_t *d, uint32_t *s, uint32_t *i)
{
    (void)b; (void)s; (void)i;
    if (((*a >> 8) & 0xffu) == 0x2cu) {
        /* Get time: CH hour, CL minute, DH second, DL hundredths, from the
         * virtual clock starting at 10:00. A query costs 1 ms so polling
         * loops see time pass. */
        advance_virtual_time(1000u);
        uint64_t cs = virtual_time_us / 10000u + 36000u * 100u;
        uint32_t hundredths = (uint32_t)(cs % 100u);
        uint32_t seconds = (uint32_t)((cs / 100u) % 60u);
        uint32_t minutes = (uint32_t)((cs / 6000u) % 60u);
        uint32_t hours = (uint32_t)((cs / 360000u) % 24u);
        *c = (*c & 0xffff0000u) | (hours << 8) | minutes;
        *d = (*d & 0xffff0000u) | (seconds << 8) | hundredths;
        *a &= 0xffffff00u;
        return 0u;
    }
    fatal_unexpected("DOS register-block INT 21h (0x11f287)");
    return 1u;
}
void dos_status_bridge_11f287(uint32_t context, uint32_t carry_mask)
{ (void)context; (void)carry_mask; }

/* Only the 3D overflow escape 0xc454a reloads this ESP; the native build
 * has no such escape (no caller jumps there), so the slot gets zero. */
uint32_t renderer_stream_saved_esp(void) { return 0u; }
uint32_t stack_take(uint32_t size)
{ (void)size; fatal_unexpected("image dump stack buffer"); return 0u; }
void guest_fn_a5484(ef_addr32 a0, int32_t a1, int32_t a2) { move_widget_a5484(a0, a1, a2); }
void guest_fn_a5ef8(uint32_t a0) { redraw_item_a5ef8(a0); }
void guest_fn_a60a8_x(uint32_t a0) { redraw_widget_a60a8(a0); }
void guest_fn_a6438(ef_addr32 a0, ef_addr32 a1) { position_widget_child_a6438(a0, a1); }
void guest_fn_a66cc(ef_addr32 a0, uint32_t a1) { compute_box_padding_a66cc(a0, a1); }
void guest_fn_a6808(ef_addr32 a0) { load_object_geometry_a6808(a0); }
void guest_fn_a69d0(ef_addr32 a0, ef_addr32 a1) { clamp_box_to_container_a69d0(a0, a1); }
ef_addr32 guest_fn_a788c(ef_addr32 a0, ef_addr32 a1) { return (ef_addr32)find_child_by_name_a788c(a0, a1); }
uint32_t guest_fn_a7948(ef_addr32 a0) { return (uint32_t)open_slot_a7948(a0); }
void guest_fn_a7990(uint32_t a0) { close_handle_a7990(a0); }
void guest_fn_a79d4(uint32_t a0, uint32_t a1, uint32_t a2) { (void)read_handle_a79d4(a0, a1, a2); }
uint32_t guest_fn_a79d4_ret(uint32_t a0, uint32_t a1, uint32_t a2) { return read_handle_a79d4(a0, a1, a2); }
uint32_t guest_fn_a7a1c_ret(uint32_t a0, uint32_t a1, uint32_t a2) { return write_handle_a7a1c(a0, a1, a2); }
uint32_t guest_fn_bc450_x(uint32_t a0, uint32_t a1) { return (uint32_t)release_by_key_bc450(a0, a1); }
void guest_fn_c24(int32_t a0, uint32_t a1) { dos_call_3503_c24(a0, a1); }
uint32_t guest_fn_c3f50(int32_t a0, int32_t a1) { return (uint32_t)read_buffer_byte(a0, a1); }
void guest_fn_c48dc(ef_addr32 a0, uint32_t a1) { load_vertices_c48dc(a0, a1); }
void guest_fn_c4b95_x(ef_addr32 a0) { render_texture_stream_c4b95(a0); }
void guest_fn_d16d0(uint32_t a0, uint32_t a1) { write_log_d16d0(a0, a1); }
void guest_fn_d16fc(ef_addr32 a0) { call_d16d0_d16fc(a0); }
void guest_fn_d170c(uint32_t a0) { write_log_dword_swapped_d170c(a0); }
void guest_fn_d175c(uint32_t a0) { log_value_d175c(a0); }
void guest_fn_d1860(uint32_t a0) { write_log_word_swapped_d1860(a0); }
void guest_fn_d2634(ef_addr32 a0, uint32_t a1) { build_textured_object_d2634(a0, a1); }
void guest_fn_d2704(ef_addr32 a0, uint32_t a1) { build_render_list_d2704(a0, a1); }
void guest_fn_d2a7c(ef_addr32 a0, uint32_t a1) { (void)build_atlas_textured_object_d2a7c(a0, a1); }
void guest_fn_d2d7c(ef_addr32 a0, uint32_t a1) { build_render_list_d2d7c(a0, a1); }
uint32_t guest_tail_c3f80(uint32_t a0) { return (uint32_t)tail_jump_c3f80(a0); }
uint32_t guest_fn_e2a94(uint32_t size) { return arena_alloc_e2a94(size); }
uint32_t guest_fn_e2af4(uint32_t block)
{
    arena_free_e2af4(block);
    return 0;
}

ef_addr32 native_menu_frame(void)
{
    return TACTCOM_PROBE_FRAME;
}

/* The three original sprintf formats at 0x18d7cc..0x18d7e8 only
 * interpolate strings. Never use guest data as a host format. */
void native_menu_path(ef_addr32 dest, uint32_t capacity, ef_addr32 name,
                      ef_addr32 base, ef_addr32 prefix)
{
    char *out = ef_decomp_memory_span(dest, capacity);
    const char *leaf = ef_guest_memory_ptr(name);
    const char *dir = base ? ef_guest_memory_ptr(base) : "";
    const char *lang = prefix ? ef_guest_memory_ptr(prefix) : "";
    int n = snprintf(out, capacity, "%s%s%s%s%s.par", dir, base ? "\\" : "",
                     lang, prefix ? "\\" : "", leaf);
    if (n < 0 || (uint32_t)n >= capacity)
        stop_at_guest_boundary(0xaad7cu);
}

uint16_t guest_fn_aa2f8(ef_addr32 node) { return (uint16_t)position_out_of_range_aa2f8(node); }
void guest_fn_aa198(ef_addr32 node) { resolve_link_at_1(node); }
void guest_fn_aa1c0(ef_addr32 node) { resolve_link_at_0(node); }

void guest_fn_eb35c(void) { check_error_flag_eb35c(); }
void guest_fn_cdf48(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    store_four_dwords_17cf9c(a, b, c, d);
}

void menu_call_b3f48(void) { (void)get_global_b3f48(); }
void menu_seed_a45e4(uint32_t seed) { set_patch_dword_a45e4(seed); }
void guest_fn_e9a24(uint32_t count, uint32_t source, uint32_t destination)
{
    (void)copy_blocks_e9a24(count, source, destination);
}

void menu_call_dc250(void) { toggle_page_dc250(); }
void menu_call_dcc10(void) { reset_clip_dcc10(); }
void menu_call_dcc54(void) { reset_clip_dcc54(); }
void menu_call_a9cd0(void) { update_mouse_request_a9cd0(); }
void menu_op_a983c(ef_addr32 op) { apply_operation_a983c(op); }
ef_addr32 guest_fn_a7ec4(ef_addr32 name) { return lookup_key_a7ec4(name); }
void guest_fn_9d749(ef_addr32 dest, ef_addr32 src) { copy_string_9d749(dest, src); }
int32_t guest_compare_parser_token(ef_addr32 token, ef_addr32 candidate)
{
    return guest_strcmp(token, candidate);
}

/* Menu-state services of the dispatcher 0xa9e70. */
void menu_call_a9d48(void) { toggle_view_state_a9d48(); }
void menu_call_a992c(void) { (void)restore_list_state_a992c(); }
void menu_call_28744(void) { open_named_file_28744(); }
void menu_call_a9990(void) { (void)restore_state_a9990(); }
void menu_call_b3f50(void) { (void)get_global_b3f50(); }
void menu_call_a9900(void) { restore_state_a9900(); }
/* Model a Pentium 90 (family 5, model 2) on every host. The game
 * probes AC and ID through their toggled bits, never native EFLAGS. */
uint32_t platform_toggle_eflags(uint32_t mask)
{
    return mask & 0x00240000u;
}

void platform_cpuid_vendor(ef_addr32 out)
{
    memcpy(ef_decomp_memory_span(out, 12u), "GenuineIntel", 12u);
}

uint32_t platform_cpuid_signature(void) { return 0x00000522u; }
void guest_fn_f2819(void) { detect_cpu_f2819(); }
uint32_t guest_tail_fc795(uint32_t size) { return guest_fn_c3f70(size); }

void native_menu_interval(ef_addr32 dest, int32_t interval)
{
    /* Guest format 0x18d6c4 is %d with a signed word argument. */
    char digits[7];
    int length = snprintf(digits, sizeof(digits), "%d", (int)(int16_t)interval);
    if (length < 0 || (size_t)length >= sizeof(digits))
        fatal_unexpected("animation interval formatting");
    memcpy(ef_guest_memory_ptr(dest), digits, (size_t)length + 1u);
}

void menu_op_a8bd4(ef_addr32 argument) { show_menu_animation_a8bd4(argument); }
void menu_op_a8a38(ef_addr32 argument) { show_menu_picture_a8a38(argument); }
void menu_op_a8958(ef_addr32 argument) { run_animation_loop_a8958(argument); }
void menu_op_a9130(ef_addr32 argument) { execute_script_branch_a9130(argument); }
void menu_op_a944c(void) { pop_table_entry_4191dc(); }
void menu_op_a9724(ef_addr32 argument) { parse_command_line_a9724(argument); }
void menu_op_a9878(ef_addr32 argument) { build_status_line_a9878(argument); }
void menu_op_a9bd0(void) { request_by_state(); }
void menu_op_a9bec(ef_addr32 argument) { clear_latch_and_notify(argument); }
void menu_op_a905c(ef_addr32 argument) { latch_order_target_a905c(argument); }
void menu_op_a9bbc(void) { clear_latch_if_idle(); }
void menu_op_a99c0(ef_addr32 argument) { load_saved_state_a99c0(argument); }
void menu_op_a9694(ef_addr32 argument) { run_script_conditions_a9694(argument); }
void menu_op_a9aa8(ef_addr32 argument) { report_fatal_text_a9aa8(argument); }
void guest_fn_de3b4(int32_t value) { send_mouse_requests_de3b4((uint32_t)value); }
ef_addr32 menu_select_a9d0c(void) { return select_list_node_a9d0c(); }

/* EF_DECOMP_SKIP_BOUNDARIES=1 is a survey aid: generated boundary stubs
 * report each unrecovered callee once and return zero instead of
 * stopping, so one run lists what a whole frame still needs. The game
 * state is wrong from the first skipped call on. */
void native_busy_wait(void)
{
    advance_virtual_time(1000u);
}

void native_menu_boundary(uint32_t address)
{
    static int skip = -1;
    static uint32_t seen[512];
    static unsigned seen_count;
    unsigned i;

    if (skip < 0) {
        const char *value = getenv("EF_DECOMP_SKIP_BOUNDARIES");
        skip = value != NULL && value[0] == '1';
    }
    if (!skip)
        stop_at_guest_boundary(address);
    for (i = 0; i < seen_count; ++i)
        if (seen[i] == address)
            return;
    if (seen_count < sizeof seen / sizeof seen[0])
        seen[seen_count++] = address;
    fprintf(stderr, "ef2000-decomp: skipped unrecovered function 0x%x\n", (unsigned)address);
}

uint32_t guest_fn_aaee8(uint32_t argc, ef_addr32 argv)
{
    if (clump_count != 2u || EF_U32(0x0040d0b0u) != 3u + PRE_MAIN_HANDLERS ||
        EF_U32(0x0040d038u + 4u * PRE_MAIN_HANDLERS) != 0x8b260u)
        fatal_unexpected("main control before clump cleanup registration");
    if (!x32_probe_active || argc != 2u || argv != GUI_ARGV)
        stop_at_guest_boundary(0xaaee8u);
    g_runtime_segment_base = EF_DECOMP_DOS_BASE;
    return main_control_loop((int32_t)argc, argv);
}

static int prepare_arena(uint32_t bss_end, char *reason, size_t reason_capacity)
{
    uint32_t arena_size, base;
    if (bss_end < 0x0015f76cu ||
        !ef_decomp_memory_span(0x001264d4u, sizeof(uint32_t))) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "guest RAM is not initialized");
        return -1;
    }
    arena_size = EF_U32(0x001264d4u);
    base = (bss_end + 0xfffu) & ~0xfffu;
    if (EF_U32(0x0015f75cu) != 0 || arena_size == 0 ||
        arena_size > EF_DECOMP_RAM_SIZE - base) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "arena startup preconditions not met");
        return -1;
    }
    /* C runtime heap state as the X-32 startup leaves it: extender mode 3,
     * break known (0x132a60), break and committed end at the heap base. */
    audio_driver = 0;
    native_heap_end = NATIVE_HEAP_BASE;
    EF_U8(0x00132a5eu) = 3u;
    EF_U8(0x00132a60u) = 1u;
    EF_U32(0x00132a30u) = NATIVE_HEAP_BASE;
    EF_U32(0x00120cd0u) = NATIVE_HEAP_BASE;
    video_mode = 3u;
    dac_cursor = 0;
    memset(vga_palette, 0, sizeof(vga_palette));
    clump_count = startup_block_count = clump_descriptor = 0;
    next_allocation = base;
    requested_arena = arena_size;
    hook_registrations = 0;
    release_hook = 0;
    initializing_pool = pool_handlers = renderer_handlers = 0;
    arena_allocated = 0;
    stream_allocated = 0;
    keyboard_led_bytes = 0;
    keyboard_irq_installed = 0;
    keyboard_scan_head = keyboard_scan_tail = 0;
    keyboard_ack_pending = 0;
    probing = 1;
    return 0;
}

static int check_arena(ef_decomp_arena_probe *probe,
                       char *reason, size_t reason_capacity)
{
    uint32_t base = next_allocation;
    uint32_t arena_size = requested_arena;
    uint32_t live_bytes = EF_U32(0x0015f764u);
    /* Startup may allocate the first config text after init_arena. Confirm
     * the recovered allocator's accounting instead of requiring an unused
     * arena at every later first-screen boundary.  arena_take_e29e8 hands
     * out headerless blocks from the top, which shrinks the free size
     * without counting live bytes. */
    if (!probe || !arena_allocated || hook_registrations != 1 ||
        release_hook != 0xe2a50u ||
        EF_U32(0x0015f75cu) != base || EF_U32(0x0015f760u) != arena_size ||
        live_bytes > arena_size ||
        EF_U32(0x0015f754u) != base + live_bytes ||
        EF_U32(0x0015f758u) > arena_size - live_bytes ||
        EF_U32(0x0015f768u) != live_bytes) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "recovered arena initialization mismatch");
        return -1;
    }
    probe->base = base;
    probe->size = arena_size;
    probe->release_hook = release_hook;
    probe->hook_registrations = hook_registrations;
    return 0;
}

int ef_decomp_probe_arena(uint32_t bss_end, ef_decomp_arena_probe *probe,
                          char *reason, size_t reason_capacity)
{
    int result;
    if (!probe || prepare_arena(bss_end, reason, reason_capacity) != 0)
        return -1;
    init_arena_e29a0();
    probing = 0;
    result = check_arena(probe, reason, reason_capacity);
    return result;
}

/* Both the isolated X-32 probes and full cold startup use the same
 * virtual registries. The arena owns a separate cleanup registration. */
static void reset_virtual_services(void)
{
    virtual_time_us = 0u;
    virtual_pit_us = virtual_bios_us = 0u;
    virtual_dos_next_segment = VIRTUAL_DOS_FIRST_SEGMENT;
    vesa_mode = 0u;
    vesa_bank = 0u;
    virtual_retrace_waited = 0;
    x32_cleanup_hook = 0u;
    input_cleanup_hook = 0u;
    x32_timer_registrations = 0u;
    native_x87_control_word = g_x87_initial_control_word; /* FLDCW at 0xedbe1 */
    ail_lock_count = 0u;
    ail_setting_count = 0u;
    ail_irq_critical_count = 0u;
    ail_irq_vector_queries = 0u;
    ail_irq_vector_registrations = 0u;
    ail_pit_port_writes = 0u;
    ail_irq_critical_exited = 0u;
    ail_module_lock_count = 0u;
    x32_input_returns = 0u;
    x32_request_count = 0u;
    memset(x32_requests, 0, sizeof(x32_requests));
    x32_trap_count = 0u;
    memset(x32_traps, 0, sizeof(x32_traps));
}

static void end_virtual_services(void)
{
    x32_probe_active = 0;
    x32_virtual_vectors = 0;
    x32_virtual_traps = 0;
    x32_virtual_input = 0;
    x32_virtual_timer = 0;
    x32_virtual_tactcom = 0;
    x32_virtual_sound_timer = 0;
    x32_virtual_ail_init = 0;
    x32_virtual_ail_irq = 0;
    x32_virtual_ail_vectors = 0;
    x32_virtual_ail_callback = 0;
    x32_virtual_ail_module = 0;
    x32_virtual_ail_slot = 0;
    x32_virtual_ail_rate = 0;
    x32_virtual_ail_start = 0;
    x32_virtual_ail_finish = 0;
}

static int run_x32_probe(uint32_t bss_end, ef_decomp_x32_probe *probe,
                         int virtual_vectors, int virtual_traps, int virtual_input,
                         int virtual_timer, int virtual_tactcom,
                         int virtual_sound_timer, int virtual_ail_init,
                         int virtual_ail_irq, int virtual_ail_vectors,
                         int virtual_ail_callback, int virtual_ail_module,
                         int virtual_ail_slot, int virtual_ail_rate,
                         int virtual_ail_start, int virtual_ail_finish,
                         char *reason, size_t reason_capacity)
{
    uint32_t stopped;
    unsigned i;
    if (!probe || bss_end <= 0x00400106u ||
        !ef_decomp_memory_span(0x00400100u, 6u)) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "guest RAM is not initialized for X-32");
        return -1;
    }
    memset(probe, 0, sizeof(*probe));
    release_hook = 0u;
    hook_registrations = 0u;
    reset_virtual_services();
    probing = 1;
    main_probe_active = 1;
    x32_probe_active = 1;
    x32_virtual_vectors = virtual_vectors;
    x32_virtual_traps = virtual_traps;
    x32_virtual_input = virtual_input;
    x32_virtual_timer = virtual_timer;
    x32_virtual_tactcom = virtual_tactcom;
    x32_virtual_sound_timer = virtual_sound_timer;
    x32_virtual_ail_init = virtual_ail_init;
    x32_virtual_ail_irq = virtual_ail_irq;
    x32_virtual_ail_vectors = virtual_ail_vectors;
    x32_virtual_ail_callback = virtual_ail_callback;
    x32_virtual_ail_module = virtual_ail_module;
    x32_virtual_ail_slot = virtual_ail_slot;
    x32_virtual_ail_rate = virtual_ail_rate;
    x32_virtual_ail_start = virtual_ail_start;
    x32_virtual_ail_finish = virtual_ail_finish;
    keyboard_led_bytes = 0u;
    keyboard_irq_installed = 0;
    keyboard_scan_head = keyboard_scan_tail = 0;
    keyboard_ack_pending = 0;
    main_boundary_address = 0u;
    if (setjmp(main_boundary) == 0) {
        initialize_x32_services_e20();
        if (virtual_input)
            initialize_input_services_cd4d4();
        if (virtual_tactcom) {
            if (x32_input_returns != 1u)
                fatal_unexpected("TACTCOM resumed before cold input returned");
            guest_tactcom_post_options_boundary_8b477();
            if (virtual_ail_finish)
                stop_at_guest_boundary(0x0008b52du);
        }
    }
    stopped = main_boundary_address;
    end_virtual_services();
    main_probe_active = 0;
    probing = 0;

    /* Preserve the first real 0x628's side effects. An INT 21h request
     * registration must not be silently assumed successful. */
    for (i = 0; i < 16u; ++i) {
        if (EF_U8(0x00195fb0u + i) != i)
            break;
    }
    if (stopped != (virtual_ail_finish ? 0x0008b52du :
                    virtual_ail_start ? 0x0008b4c9u :
                    virtual_ail_rate ? 0x0011141fu :
                    virtual_ail_slot ? 0x001114f7u :
                    virtual_ail_module ? 0x00111365u :
                    virtual_ail_callback ? 0x000d6df0u :
                    virtual_ail_vectors ? 0x001110abu :
                    virtual_ail_irq ? 0x0011105bu :
                    virtual_ail_init ? 0x00110fd4u :
                    virtual_sound_timer ? 0x00101c54u :
                    virtual_tactcom ? 0x000e28e8u :
                    virtual_timer ? 0x000cd550u :
                    virtual_input ? 0x00000324u :
                    virtual_traps ? 0x00000f43u :
                    virtual_vectors ? 0x0009c8b4u : 0x0009c220u) ||
        x32_request_count != (virtual_input ? 11u : virtual_vectors ? 9u : 1u) ||
        i != 16u ||
        x32_trap_count != (virtual_traps ? 8u : 0u) ||
        EF_U8(0x00132a98u) != 1u ||
        EF_U32(0x00120d24u) != 0x80u ||
        EF_U32(0x0019613cu) != 0x00400100u ||
        EF_U8(0x00400100u) != 0x9au ||
        EF_U8(0x00400105u) != 0xcfu ||
        EF_U32(0x00196144u) != (virtual_input ? 5u : virtual_vectors ? 7u : 15u) ||
        EF_U32(0x00196140u) != (virtual_input ? 7u : 8u) ||
        keyboard_led_bytes != (virtual_input ? 2u : 0u) || keyboard_ack_pending ||
        hook_registrations != 0u ||
        x32_cleanup_hook != 0xad8u ||
        x32_timer_registrations != (virtual_timer ? 1u : 0u) ||
        input_cleanup_hook != (virtual_timer ? 0x000cd554u : 0u) ||
        x32_input_returns != (virtual_timer ? 1u : 0u)) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "recovered X-32 pre-main state mismatch");
        return -1;
    }
    for (i = 0; i < 8u; ++i) {
        if (EF_U8(0x00196134u + i) != i) {
            if (reason && reason_capacity)
                snprintf(reason, reason_capacity, "recovered X-32 timer free list mismatch");
            return -1;
        }
    }
    probe->stop_address = stopped;
    probe->request_free = EF_U32(0x00196144u);
    probe->timer_free = EF_U32(0x00196140u);
    probe->first_address = EF_U32(0x00196022u + 15u * 10u);
    probe->first_selector = EF_U16(0x00196026u + 15u * 10u);
    probe->first_length = EF_U32(0x00196028u + 15u * 10u);
    probe->far_stub_address = EF_U32(0x0019613cu);
    probe->cleanup_hook = x32_cleanup_hook;
    probe->registered_requests = x32_request_count;
    probe->last_address = x32_requests[x32_request_count - 1u].address;
    probe->last_selector = x32_requests[x32_request_count - 1u].selector;
    probe->last_length = x32_requests[x32_request_count - 1u].length;
    probe->keyboard_led_bytes = keyboard_led_bytes;
    probe->registered_traps = x32_trap_count;
    if (virtual_traps) {
        probe->saved_trap_callback = EF_U32(0x00132a9cu);
        probe->saved_trap_esp = EF_U32(0x00132aa0u);
        probe->saved_trap_ss = EF_U16(0x00132aa4u);
        probe->saved_trap_ds = EF_U16(0x00132aa6u);
        probe->first_trap_vector = x32_traps[0].vector;
        probe->first_trap_handler = x32_traps[0].handler;
        probe->last_trap_vector = x32_traps[7].vector;
        probe->last_trap_handler = x32_traps[7].handler;
    }
    if (virtual_input) {
        probe->keyboard_code_slot = EF_U32(0x0041f828u);
        probe->keyboard_data_slot = EF_U32(0x0041f82cu);
        probe->pending_timer_source = read_x32_packed_dword(0x001960c4u + 7u * 14u);
        probe->stored_data_selector = EF_U16(0x000fe624u);
    }
    if (virtual_timer) {
        probe->timer_2503_result = read_x32_packed_dword(0x001960c8u + 7u * 14u);
        probe->timer_2502_result_low = read_x32_packed_dword(0x001960ccu + 7u * 14u);
        probe->timer_2502_result_high = EF_U16(0x001960d0u + 7u * 14u);
        probe->timer_registrations = x32_timer_registrations;
        probe->input_cleanup_hook = input_cleanup_hook;
        probe->input_initialized = EF_U8(0x0015b72eu);
        if (probe->timer_2503_result != 0x2468u ||
            probe->timer_2502_result_low != 0x12345678u ||
            probe->timer_2502_result_high != 0xabcdu ||
            probe->input_initialized != 1u || EF_U32(0x0041f824u) != 7u) {
            if (reason && reason_capacity)
                snprintf(reason, reason_capacity, "recovered cold timer/input state mismatch");
            return -1;
        }
    }
    if (virtual_tactcom) {
        /* Zero-flag/no-device startup goes through the recovered 0x8b47c
         * dispatch without taking any page/device handler branches.
         * 0xe28e8 is the first required timer/sound subsystem call. */
        if (EF_U8(0x0015bac6u) != 0u ||
            EF_U8(0x0015bac7u) != 0u ||
            EF_U8(0x00420a72u) != 0u ||
            EF_U8(0x0015f751u) != (virtual_sound_timer ? 1u : 0u) ||
            EF_U8(0x0015bac5u) != (virtual_ail_callback ? 1u : 0u) ||
            EF_U32(0x0041f824u) != 7u) {
            if (reason && reason_capacity)
                snprintf(reason, reason_capacity, "recovered cold TACTCOM tail state mismatch");
            return -1;
        }
        probe->timer_service_initialized = EF_U8(0x0015f751u);
        probe->sound_module_initialized = EF_U8(0x0015bac5u);
        if (virtual_ail_finish &&
            (EF_U16(0x00464472u) != 0u ||
             EF_U32(0x0019840cu) != 0u ||
             EF_U32(0x00198410u) != 0u ||
             EF_U8(0x0015ba2cu) != 0u ||
             EF_U8(0x0015ba2fu) != 0u)) {
            if (reason && reason_capacity)
                snprintf(reason, reason_capacity,
                         "recovered cold TACTCOM mode-zero return mismatch");
            return -1;
        }
        if (virtual_ail_init) {
            if (ail_lock_count != (unsigned)(virtual_ail_irq ?
                                            AIL_IRQ_LOCK_COUNT : AIL_DEFAULT_LOCK_COUNT) ||
                ail_setting_count != 19u ||
                EF_U32(0x0017d2ccu) != 1u || EF_U32(0x0017d2d4u) != 1u ||
                EF_U32(0x004dd624u) != 0u || EF_U32(0x004dd628u) != 0u ||
                EF_U32(0x004dd620u) != 0u) {
                if (reason && reason_capacity)
                    snprintf(reason, reason_capacity, "recovered cold AIL debug state mismatch");
                return -1;
            }
            probe->ail_locked_ranges = ail_lock_count;
            probe->ail_settings_written = ail_setting_count;
            probe->ail_trace_ranges_initialized = EF_U32(0x0017d2ccu);
            probe->ail_settings_ranges_initialized = EF_U32(0x0017d2d4u);
            if (virtual_ail_irq) {
                if (ail_irq_critical_count != (virtual_ail_callback ? 0u : 1u) ||
                    EF_U16(0x0017d7beu) != 0x5678u ||
                    EF_U32(0x0017d7b2u) != (virtual_ail_rate ? 20000u :
                                             virtual_ail_callback ? 0xd68du : UINT32_MAX) ||
                    EF_U32(0x0017d7c0u) != UINT32_MAX) {
                    if (reason && reason_capacity)
                        snprintf(reason, reason_capacity, "recovered cold AIL IRQ table state mismatch");
                    return -1;
                }
                probe->ail_irq_critical_entered = 1u;
                probe->ail_saved_ds_selector = EF_U16(0x0017d7beu);
                if (virtual_ail_vectors) {
                    if (ail_irq_vector_queries != 2u ||
                        ail_irq_vector_registrations != 1u ||
                        EF_U32(0x0017d7a4u) != 0x12345678u ||
                        EF_U16(0x0017d7a8u) != 0xabcdu ||
                        EF_U32(0x0017d7aau) != 0x2468u ||
                        EF_U32(0x0017d6a0u) != 2u) {
                        if (reason && reason_capacity)
                            snprintf(reason, reason_capacity,
                                     "recovered cold AIL saved IRQ vectors mismatch");
                        return -1;
                    }
                    probe->ail_irq_vector_queries = ail_irq_vector_queries;
                    probe->ail_irq_vector_registrations = ail_irq_vector_registrations;
                    probe->ail_irq_original_pm_offset = EF_U32(0x0017d7a4u);
                    probe->ail_irq_original_pm_selector = EF_U16(0x0017d7a8u);
                    probe->ail_irq_original_rm_offset = EF_U32(0x0017d7aau);
                    if (virtual_ail_callback) {
                        if (ail_irq_critical_exited != 1u ||
                            ail_pit_port_writes != (virtual_ail_rate ? 6u : 3u) ||
                            EF_U32(0x0017d720u) != 0xd68du ||
                            EF_U32(0x0017d6e0u) != 0u ||
                            EF_U32(0x0017d7aeu) != (virtual_ail_rate ? 0x5d3au : 0u) ||
                            EF_U32(0x0017d7bau) != 0u) {
                            if (reason && reason_capacity)
                                snprintf(reason, reason_capacity,
                                         "recovered cold AIL timer callback mismatch");
                            return -1;
                        }
                        probe->ail_timer_slot_value = EF_U32(0x0017d720u);
                        probe->ail_timer_reload = EF_U32(0x0017d7aeu);
                        probe->ail_pit_port_writes = ail_pit_port_writes;
                        probe->ail_irq_critical_exited = ail_irq_critical_exited;
                        if (virtual_ail_module) {
                            if (ail_module_lock_count != 4u ||
                                EF_U32(0x0040d0b0u) != 1u ||
                                EF_U32(0x0040d030u) != 0x000d6da0u ||
                                EF_U32(0x00160788u) != 0x0009c398u) {
                                if (reason && reason_capacity)
                                    snprintf(reason, reason_capacity,
                                             "recovered AIL sound module lock state mismatch");
                                return -1;
                            }
                            probe->ail_module_locked_ranges = ail_module_lock_count;
                            probe->ail_module_cleanup_handler = EF_U32(0x0040d030u);
                            probe->ail_module_cleanup_count = EF_U32(0x0040d0b0u);
                            if (virtual_ail_slot) {
                                if (EF_U32(0x0017d664u) !=
                                    (virtual_ail_start ? 2u : 1u) ||
                                    EF_U32(0x0017d624u) != 0x000e28c4u ||
                                    EF_U32(0x0015f74cu) != 0u ||
                                    EF_U32(0x0017d7bau) != 0u ||
                                    EF_U32(0x0017d6a0u) != 2u ||
                                    (virtual_ail_rate &&
                                     (EF_U32(0x0017d6e4u) != 20000u ||
                                      EF_U32(0x0017d7b2u) != 20000u ||
                                      EF_U32(0x0017d7aeu) != 0x5d3au ||
                                      EF_U32(0x0015b620u) != 0x000e28e0u ||
                                      ail_pit_port_writes != 6u))) {
                                    if (reason && reason_capacity)
                                        snprintf(reason, reason_capacity,
                                                 "recovered AIL timer slot state mismatch");
                                    return -1;
                                }
                                probe->ail_module_timer_slot = EF_U32(0x0015f74cu);
                                probe->ail_module_timer_handler = EF_U32(0x0017d624u);
                                probe->ail_module_timer_slot_state = EF_U32(0x0017d664u);
                                if (virtual_ail_rate) {
                                    probe->ail_module_timer_period = EF_U32(0x0017d6e4u);
                                    probe->ail_module_timer_reload = EF_U32(0x0017d7aeu);
                                    probe->ail_module_timer_callback_ptr = EF_U32(0x0015b620u);
                                    probe->ail_module_timer_port_writes = ail_pit_port_writes;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return 0;
}

int ef_decomp_probe_x32(uint32_t bss_end, ef_decomp_x32_probe *probe,
                        char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_vectors(uint32_t bss_end, ef_decomp_x32_probe *probe,
                                char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_traps(uint32_t bss_end, ef_decomp_x32_probe *probe,
                              char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_input(uint32_t bss_end, ef_decomp_x32_probe *probe,
                              char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_timer(uint32_t bss_end, ef_decomp_x32_probe *probe,
                              char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom(uint32_t bss_end, ef_decomp_x32_probe *probe,
                                char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_timer(uint32_t bss_end, ef_decomp_x32_probe *probe,
                                      char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail(uint32_t bss_end, ef_decomp_x32_probe *probe,
                                     char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail_irq(uint32_t bss_end, ef_decomp_x32_probe *probe,
                                         char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail_vectors(uint32_t bss_end,
                                             ef_decomp_x32_probe *probe,
                                             char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
                         reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail_callback(uint32_t bss_end,
                                             ef_decomp_x32_probe *probe,
                                             char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
                         reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail_module(uint32_t bss_end,
                                           ef_decomp_x32_probe *probe,
                                           char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,
                         reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail_slot(uint32_t bss_end,
                                         ef_decomp_x32_probe *probe,
                                         char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
                         reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail_rate(uint32_t bss_end,
                                         ef_decomp_x32_probe *probe,
                                         char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0,
                         reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail_start(uint32_t bss_end,
                                          ef_decomp_x32_probe *probe,
                                          char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
                         reason, reason_capacity);
}

int ef_decomp_probe_x32_tactcom_ail_finish(uint32_t bss_end,
                                           ef_decomp_x32_probe *probe,
                                           char *reason, size_t reason_capacity)
{
    return run_x32_probe(bss_end, probe, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                         reason, reason_capacity);
}

static int run_main_probe(uint32_t bss_end, uint32_t argc, uint32_t argv,
                          const char *data_dir,
                          ef_decomp_arena_probe *probe, uint32_t *stop_address,
                          char *reason, size_t reason_capacity,
                          int continuation_depth, int initialize_x32)
{
    uint32_t stopped;
    int result;
    if (!probe || !stop_address || prepare_arena(bss_end, reason, reason_capacity) != 0)
        return -1;
    if (ef_decomp_files_begin(data_dir) != 0) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "cannot open read-only data directory");
        probing = 0;
        return -1;
    }
    main_probe_active = 1;
    if (initialize_x32) {
        /* Reserve the archive directory below the existing probe frames,
         * beyond both the arena and the live Views stream. */
        if (next_allocation > EF_DECOMP_DID_BASE - 0x56cu ||
            requested_arena > EF_DECOMP_DID_BASE - 0x56cu - next_allocation) {
            probing = main_probe_active = 0;
            ef_decomp_files_end();
            if (reason && reason_capacity)
                snprintf(reason, reason_capacity, "arena overlaps archive scratch space");
            return -1;
        }
        ef_decomp_files_enable_archives();
        reset_virtual_services();
        x32_probe_active = 1;
        x32_virtual_vectors = 1;
        x32_virtual_traps = 1;
        x32_virtual_input = 1;
        x32_virtual_timer = 1;
        x32_virtual_tactcom = 1;
        x32_virtual_sound_timer = 1;
        x32_virtual_ail_init = 1;
        x32_virtual_ail_irq = 1;
        x32_virtual_ail_vectors = 1;
        x32_virtual_ail_callback = 1;
        x32_virtual_ail_module = 1;
        x32_virtual_ail_slot = 1;
        x32_virtual_ail_rate = 1;
        x32_virtual_ail_start = 1;
        x32_virtual_ail_finish = 1;
    }
    /* Full startup continues past the warm channel probe into the x87
     * hooks when the virtual X-32 services are available. */
    main_probe_depth = initialize_x32 ? 2 : continuation_depth;
    main_boundary_address = 0;
    if (setjmp(main_boundary) == 0) {
        if (initialize_x32)
            initialize_x32_services_e20();
        if (initialize_x32 && argc == 1u && !argv) {
            /* Mirror the launcher's DOS command line in guest RAM. */
            static const char program[] = "C:\\EF2000\\_EF2000.EXE";

            /* The launcher sets DID=. so the IFF search includes its
             * two subdirectories. Keep any supplied environment. */
            if (EF_U32(0x00160a18u) == 0u) {
                ef_addr32 env = GUI_ARGV + 0x40u;
                EF_U32(0x00160a18u) = env;
                EF_U32(env) = env + 12u;
                EF_U32(env + 4u) = env + 18u;
                EF_U32(env + 8u) = 0u;
                memcpy(ef_guest_memory_ptr(env + 12u), "DID=.\0quick_flag=1",
                       sizeof("DID=.\0quick_flag=1"));
            }
            EF_U32(GUI_ARGV) = GUI_ARGV + 12u;
            EF_U32(GUI_ARGV + 4u) = GUI_ARGV + 12u + sizeof(program);
            EF_U32(GUI_ARGV + 8u) = 0;
            memcpy(ef_guest_memory_ptr(EF_U32(GUI_ARGV)), program, sizeof(program));
            memcpy(ef_guest_memory_ptr(EF_U32(GUI_ARGV + 4u)), "gui", 4u);
            /* The priority-70 constructor 0x9ca90 stores the lowercased
             * DID directory and its length; 0x9cf2c strips that prefix and
             * inserts the language directory (".\\german\\supergui\\...").
             * The host file layer opens the archives itself, so only the
             * prefix is mirrored here. */
            if (EF_U32(0x00195ab6u) == 0x9ca90u && EF_U8(0x00195ab4u) != 2u) {
                build_default_path_9c980(0x0040d0c0u);
                EF_U32(0x0040d1e0u) = (uint32_t)strlen(
                    (const char *)ef_guest_memory_ptr(0x0040d0c0u));
                EF_U8(0x00160a28u) = 1u;
                EF_U8(0x00195ab4u) = 2u;
            }
            /* The pinned image registers this priority-80 constructor
             * before main. A synthetic image may omit the CRT table. */
            /* Synthetic test images have no initializer table. */
            if (EF_U32(0x00195a98u) == 0x000edba8u)
                install_float_text_hooks();
            if (EF_U32(0x00195ac2u) == 0xb3e48u && EF_U8(0x00195ac0u) != 2u) {
                initializing_pool = 1;
                init_stack_pool_b3e48();
                initializing_pool = 0;
                EF_U8(0x00195ac0u) = 2u;
                pool_handlers = 1;
            }
            /* The priority-200 constructor builds the renderer tables. */
            if (EF_U32(0x00195aceu) == 0xe3e38u && EF_U8(0x00195accu) != 2u) {
                initializing_pool = 1;
                renderer_crt_init_e3e38();
                initializing_pool = 0;
                renderer_handlers = 2u; /* 0xfc9a0 and the colour table's 0x1072f0 */
                EF_U8(0x00195accu) = 2u;
            }
            (void)candidate_game_main(2u, GUI_ARGV);
        } else {
            (void)candidate_game_main(argc, argv);
        }
    }
    if (initialize_x32)
        end_virtual_services();
    stopped = main_boundary_address;
    main_probe_depth = 0;
    main_probe_active = 0;
    probing = 0;
    ef_decomp_files_end();
    if (initialize_x32 &&
        (x32_cleanup_hook != 0xad8u || x32_trap_count != 8u ||
         x32_request_count != 9u + 2u * x32_input_returns ||
         x32_input_returns > 1u ||
         x32_timer_registrations != x32_input_returns + (clump_descriptor != 0u || clump_count != 0u) ||
         EF_U32(0x00196144u) != 16u - x32_request_count ||
         EF_U32(0x00196140u) != 8u - x32_timer_registrations)) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "inconsistent X-32 state after game main");
        return -1;
    }
    if ((continuation_depth == 1 && stopped != 0x0010dc7fu) ||
        (continuation_depth == 2 && stopped != 0x0011d24eu)) {
        if (reason && reason_capacity) {
            if (continuation_depth == 2)
                snprintf(reason, reason_capacity,
                         "warm game main stopped before the runtime-hook tail (0x11d24e)");
            else
                snprintf(reason, reason_capacity,
                         "warm game main stopped before the exit-handler service (0x10dc7f)");
        }
        return -1;
    }
    if (stopped != 0xb3b90u && stopped != 0xeb25au && stopped != 0xe882cu &&
        stopped != 0x9ccb8u && stopped != 0x9cd53u &&
        stopped != 0x30407u && stopped != 0x3053du && stopped != 0x30577u &&
        stopped != 0x310d8u && stopped != 0x31116u &&
        stopped != 0x300e6u && stopped != 0x3010eu &&
        stopped != 0x3001du && stopped != 0x3003cu && stopped != 0x3005bu &&
        stopped != 0x9d55du && stopped != 0x3120bu &&
        stopped != 0xebb58u && stopped != 0xf80u &&
        stopped != 0x1171u && stopped != 0x11cbu &&
        stopped != 0x120eu && stopped != 0x1217u &&
        stopped != 0x1238u && stopped != 0x1244u && stopped != 0x1254u &&
        stopped != 0x1365u && stopped != 0x14a7u &&
        stopped != 0x14c9u && stopped != 0x1544u &&
        stopped != 0x157cu && stopped != 0x15a5u && stopped != 0x15cbu &&
        stopped != 0x1252u && stopped != 0x16dcu && stopped != 0x1687u &&
        stopped != 0x1633u && stopped != 0x16c2u && stopped != 0x16ceu &&
        stopped != 0x16deu && stopped != 0x17efu && stopped != 0x1931u &&
        stopped != 0x1953u && stopped != 0x19d4u && stopped != 0x1a0cu &&
        stopped != 0x1a32u && stopped != 0x1a58u &&
        stopped != 0xb3c04u &&
        stopped != 0xeba64u && stopped != 0xea50cu && stopped != 0x628u &&
        stopped != 0x106514u && stopped != 0x101c87u &&
        stopped != 0x82e40u && stopped != 0x80120u && stopped != 0x7fe8cu &&
        stopped != 0x7feb0u && stopped != 0x81110u &&
        stopped != 0x982a0u && stopped != 0x97f90u &&
        stopped != 0x98000u && stopped != 0xe28e8u &&
        stopped != 0xd9b30u && stopped != 0xd9c30u &&
        stopped != 0x10d9e0u && stopped != 0x8b52du &&
        stopped != 0x120746u && stopped != 0xea270u && stopped != 0xaaee8u &&
        stopped != 0x9cc28u && stopped != 0xea1a0u && stopped != 0xa7b3cu &&
        stopped != 0xc3f70u && stopped != 0xc3430u && stopped != 0xc3714u &&
        stopped != 0xc3584u && stopped != 0xaad7cu &&
        stopped != 0xaa5c4u && stopped != 0xa7b98u &&
        stopped != 0xa9d48u && stopped != 0xa992cu && stopped != 0x28744u &&
        stopped != 0xa9990u && stopped != 0xb3f50u && stopped != 0xa9900u &&
        stopped != 0xa81e4u && stopped != 0xa80b0u && stopped != 0xa7d34u &&
        stopped != 0x80374u && stopped != 0xeabe8u &&
        stopped != 0xeaab0u && stopped != 0xeaaf4u && stopped != 0xf9ee0u &&
        stopped != 0xc38ccu && stopped != 0x10dfecu && stopped != 0xeac48u &&
        stopped != 0xeab44u && stopped != 0xd1da8u &&
        stopped != 0xa8a38u && stopped != 0xa8958u &&
        stopped != 0xa9130u && stopped != 0xa944cu && stopped != 0xa9724u &&
        stopped != 0xa9878u && stopped != 0xa9bd0u && stopped != 0xa9becu &&
        stopped != 0xa905cu && stopped != 0xa9bbcu && stopped != 0xa99c0u &&
        stopped != 0xa9694u && stopped != 0xa9aa8u && stopped != 0xde3b4u &&
        stopped != 0xa9d0cu && stopped != 0xcd554u &&
        stopped != 0xfc3d0u && stopped != 0xf4347u &&
        stopped != 0x10dc7fu && stopped != 0x11d24eu &&
        stopped != 0x8b417u && stopped != 0x8b2d8u && stopped != 0x84cfcu &&
        stopped != 0xc3000u && stopped != 0xc3150u && stopped != 0xc3170u &&
        stopped != 0xc31ccu) {
        if (reason && reason_capacity)
            snprintf(reason, reason_capacity, "game main stopped at unexpected boundary 0x%08x", stopped);
        return -1;
    }
    *stop_address = stopped;
    if (stopped == 0x8b2d8u) {
        /* The original playvideo branch skips arena initialization. */
        if (arena_allocated || hook_registrations)
            return -1;
        memset(probe, 0, sizeof(*probe));
        return 0;
    }
    result = check_arena(probe, reason, reason_capacity);
    if (result != 0)
        return -1;
    return 0;
}

int ef_decomp_probe_startup(uint32_t bss_end, uint32_t argc, uint32_t argv,
                         const char *data_dir,
                         ef_decomp_arena_probe *probe, uint32_t *stop_address,
                         char *reason, size_t reason_capacity)
{
    return run_main_probe(bss_end, argc, argv, data_dir, probe, stop_address,
                          reason, reason_capacity, 0, 1);
}

int ef_decomp_probe_main(uint32_t bss_end, uint32_t argc, uint32_t argv,
                         const char *data_dir,
                         ef_decomp_arena_probe *probe, uint32_t *stop_address,
                         char *reason, size_t reason_capacity)
{
    return run_main_probe(bss_end, argc, argv, data_dir, probe, stop_address,
                          reason, reason_capacity, 0, 0);
}

int ef_decomp_probe_main_exit_handler(uint32_t bss_end, uint32_t argc,
                                      uint32_t argv, const char *data_dir,
                                      ef_decomp_arena_probe *probe,
                                      uint32_t *stop_address,
                                      char *reason, size_t reason_capacity)
{
    return run_main_probe(bss_end, argc, argv, data_dir, probe, stop_address,
                          reason, reason_capacity, 1, 0);
}

int ef_decomp_probe_main_channel(uint32_t bss_end, uint32_t argc,
                                 uint32_t argv, const char *data_dir,
                                 ef_decomp_arena_probe *probe,
                                 uint32_t *stop_address,
                                 char *reason, size_t reason_capacity)
{
    return run_main_probe(bss_end, argc, argv, data_dir, probe, stop_address,
                          reason, reason_capacity, 2, 0);
}

/* Recovered modules that the standalone host build links but whose callees
 * are original guest code (or modules deliberately kept out of the host
 * build) are not available here; reaching one is a probe failure. */
void guest_fn_10e97f_x(ef_addr32 tm)
{
    (void)apply_daylight_time_10e97f(tm);
}

uint32_t guest_fn_10e97f_ret_x(ef_addr32 tm)
{
    return apply_daylight_time_10e97f(tm);
}

/* 0x1100d2 is localtime(timep EAX, tm EDX). */
uint32_t guest_fn_1100d2(uint32_t value, ef_addr32 buffer)
{
    return localtime_1100d2(value, buffer);
}

uint32_t guest_tail_110dcc(uint32_t a)
{
    (void)a;
    fatal_unexpected("guest AIL tail (0x110dcc)");
    return 0u;
}

uint32_t guest_tail_110dd9(uint32_t a)
{
    (void)a;
    fatal_unexpected("guest AIL tail (0x110dd9)");
    return 0u;
}

/* 0xbc36a is fopen; the host streams in decomp_files.c serve it. */
uint32_t run_if_available_bc36a(ef_addr32 name, ef_addr32 mode)
{
    return guest_fn_bc36a_w(name, mode);
}

int32_t stream_printf_bc400(ef_addr32 stream, ef_addr32 fmt, ...)
{
    (void)stream; (void)fmt;
    fatal_unexpected("stream_printf (0xbc400)");
    return 0;
}

int ef_decomp_replay_call(uint32_t address, const uint32_t registers[4],
                          const char *ram_path, const char *out_path,
                          const char *data_dir, uint32_t *result, uint32_t *stop)
{
    static uint8_t *snapshot;
    FILE *file;
    int ok;

    if (!snapshot && !(snapshot = malloc(EF_DECOMP_RAM_SIZE)))
        return -1;
    if (!(file = fopen(ram_path, "rb")))
        return -1;
    ok = fread(snapshot, 1, EF_DECOMP_RAM_SIZE, file) == EF_DECOMP_RAM_SIZE;
    fclose(file);
    if (!ok || ef_decomp_memory_load(snapshot, EF_DECOMP_RAM_SIZE, EF_DECOMP_RAM_SIZE) != 0)
        return -1;
    if (data_dir && ef_decomp_files_begin(data_dir) != 0)
        return -1;
    probing = 1;
    main_probe_active = 1;
    *result = 0u;
    *stop = 0u;
    if (setjmp(main_boundary) == 0) {
        if (!ef_native_callback(address, 4u, registers, result)) {
            main_probe_active = 0;
            return -1;
        }
    } else {
        *stop = main_boundary_address;
    }
    main_probe_active = 0;
    if (!(file = fopen(out_path, "wb")))
        return -1;
    ok = fwrite(ef_decomp_memory_span(0u, EF_DECOMP_RAM_SIZE), 1, EF_DECOMP_RAM_SIZE, file) ==
         EF_DECOMP_RAM_SIZE;
    return fclose(file) == 0 && ok ? 0 : -1;
}
