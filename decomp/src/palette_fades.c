/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Palettes sent to the display, and fades to and from black. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* 0xd65e8, 34 bytes. Upload an all-zero (black) 0x300-byte palette. */
void set_black_palette_d65e8(void)
{
#ifdef EF_DECOMP_NATIVE
    ef_addr32 buf = native_palette_frame();
    fill_bytes_b3fb0(buf, 0, 0x300);
    apply_palette_d663c(buf);
#else
    uint8_t buf[0x300];

    fill_bytes_b3fb0((uint32_t)(uintptr_t)buf, 0, 0x300);
    apply_palette_d663c((uint32_t)(uintptr_t)buf);
#endif
}

/* 0xd660c, 46 bytes. Remap the 256-entry palette at the stack argument and compare the result with the 0x300 bytes at 0x420a90 (cdecl; returns the memcmp result). */
int32_t compare_remapped_palette_d660c(ef_addr32 palette)
{
#ifdef EF_DECOMP_NATIVE
    ef_addr32 table = native_palette_frame();
#else
    uint8_t buf[0x300];
    ef_addr32 table = ef_guest_address(buf);
#endif
    remap_palette_d65a8(table, palette);
    return guest_memcmp(table, 0x00420a90u, 0x300u);
}

/* 0xe9a24 takes three stack arguments and removes them on return. */
static void palette_copy_e9a24(uint32_t length, ef_addr32 source, ef_addr32 destination)
{
#ifdef EF_DECOMP_NATIVE
    copy_blocks_e9a24(length, source, destination);
#else
    __asm {
        push destination
        push source
        push length
        mov eax, 0x000e9a24
        call eax
    }
#endif
}

/* 0xd663c, 53 bytes. Remap a 256-entry palette, upload it to the VGA DAC and keep a copy of the source at 0x420a90. */
void apply_palette_d663c(ef_addr32 palette)
{
#ifdef EF_DECOMP_NATIVE
    ef_addr32 buf = native_palette_frame() + 0x304u;
    remap_palette_d65a8(buf, palette);
    upload_vga_palette_feec8(buf);
#else
    uint8_t buf[0x300];
    remap_palette_d65a8((uint32_t)(uintptr_t)buf, palette);
    upload_vga_palette_feec8((uint32_t)(uintptr_t)buf);
#endif
    palette_copy_e9a24(0x300u, palette, 0x00420a90u);
}

/* Scale the 0x300-byte palette at src by level/denominator into a stack buffer and upload it. */
static void fade_step(ef_addr32 src, uint8_t level, uint32_t denominator)
{
#ifdef EF_DECOMP_NATIVE
    ef_addr32 frame = native_palette_frame();
    uint8_t *buf = ef_guest_memory_ptr(frame);
#else
    uint8_t buf[0x300];
#endif
    uint32_t i;

    for (i = 0; i < 0x300; i++)
        buf[i] = (uint8_t)((uint32_t)EF_U8(src + i) * level / denominator);
#ifdef EF_DECOMP_NATIVE
    wait_vsync_dc2e0();
    apply_palette_d663c(frame);
#else
    wait_vsync_dc2e0();
    apply_palette_d663c((uint32_t)(uintptr_t)buf);
#endif
}

/* 0xde580, 113 bytes. Fade the palette in from black over 40 steps. */
void fade_palette_in_de580(ef_addr32 palette)
{
    uint8_t level = 1;

    do {
        fade_step(palette, level, 0x28);
        level++;
    } while (level <= 0x28);
}

/* 0xde5f4, 84 bytes. Fade the palette in from black over 80 steps. */
void fade_palette_in_slow_de5f4(ef_addr32 palette)
{
#ifdef EF_DECOMP_NATIVE
    ef_addr32 frame = native_palette_frame();
    uint8_t *buf = ef_guest_memory_ptr(frame);
#else
    uint8_t buf[0x300];
#endif
    uint32_t level;
    uint32_t i;

    for (level = 1; level <= 0x50; level++) {
        for (i = 0; i < 0x300; i++)
            buf[i] = (uint8_t)((uint32_t)EF_U8(palette + i) * level / 0x50u);
#ifdef EF_DECOMP_NATIVE
        wait_vsync_dc2e0();
        apply_palette_d663c(frame);
#else
        wait_vsync_dc2e0();
        apply_palette_d663c((uint32_t)(uintptr_t)buf);
#endif
    }
}

/* 0xde648, 121 bytes. Fade the palette out to black over 40 steps, then clear and reset it. */
void fade_palette_out_de648(ef_addr32 palette)
{
    uint8_t level = 0x28;

    do {
        fade_step(palette, level, 0x28);
        level--;
    } while (level > 0);
    clear_screen_buffer();
    set_black_palette_d65e8();
}

/* 0xde6c4, 121 bytes. Same as de648 but over 80 steps. */
void fade_palette_out_slow_de6c4(ef_addr32 palette)
{
    uint8_t level = 0x50;

    do {
        fade_step(palette, level, 0x50);
        level--;
    } while (level > 0);
    clear_screen_buffer();
    set_black_palette_d65e8();
}

/* 0xfeec8, 94 bytes. Upload a 256-entry RGB palette to the VGA DAC (ports 0x3c8/0x3c9), sending only entries that differ from the shadow copy at 0x17cfc0 and moving the write index only when needed. */
void upload_vga_palette_feec8(ef_addr32 palette)
{
    ef_addr32 shadow = 0x0017cfc0u;
    uint8_t index = 0;
    uint8_t dac = 0;

    outp_117b0c(0x3c8u, 0);
    do {
        uint32_t src = EF_U32(palette);
        uint32_t diff = (EF_U32(shadow) ^ src) & 0x00ffffffu;
        if (diff != 0) {
            EF_U32(shadow) ^= diff;
            if (index != dac) {
                outp_117b0c(0x3c8u, index);
                dac = index;
            }
            outp_117b0c(0x3c9u, src & 0xffu);
            outp_117b0c(0x3c9u, (src >> 8) & 0xffu);
            outp_117b0c(0x3c9u, (src >> 16) & 0xffu);
            dac++;
        }
        palette += 3u;
        shadow += 3u;
        index++;
    } while (index != 0);
}

/* 0x11082c, 101 bytes. Scale 8-bit palette chunks down to 6 bits in place (count byte, then per chunk a skipped byte, a colour count and 3 bytes per colour). */
void palette_8_to_6bit_11082c(ef_addr32 data)
{
    ef_addr32 p = data + 2u;
    int32_t count = EF_U8(data);
    int16_t e = 0;

    if ((int16_t)count <= 0)
        return;
    do {
        int16_t n;
        int16_t k = 0;

        p++;
        n = (int16_t)EF_U8(p);
        p++;
        if (n == 0)
            n = 0x100;
        while ((int32_t)k < (int32_t)n * 3) {
            EF_U8(p) = (uint8_t)(EF_U8(p) >> 2);
            p++;
            k++;
        }
        e++;
    } while (e < (int16_t)count);
}

/* 0xd6410, 26 bytes. Sum of the first three bytes. */
uint32_t sum_three_bytes(ef_addr32 bytes)
{
    return (uint32_t)EF_U8(bytes) + EF_U8(bytes + 1u) + EF_U8(bytes + 2u);
}

/* 0xd65a8, 62 bytes. Remap a 256-entry RGB palette through three 64-byte tables. */
void remap_palette_d65a8(ef_addr32 destination, ef_addr32 source)
{
    uint32_t i;

    for (i = 0; i < 0x100u; i++) {
        EF_U8(destination + i * 3u) = EF_U8(0x0015b96cu + EF_U8(source + i * 3u));
        EF_U8(destination + i * 3u + 1u) = EF_U8(0x0015b9acu + EF_U8(source + i * 3u + 1u));
        EF_U8(destination + i * 3u + 2u) = EF_U8(0x0015b9ecu + EF_U8(source + i * 3u + 2u));
    }
}

/* 0xfef26, 27 bytes. Fill 192 dwords at 0x17cfc0 with -1. */
void fill_table_fef26(void)
{
    uint32_t i;
    for (i = 0; i != 0x300u; i += 4u)
        EF_U32(0x0017cfc0u + i) = 0xffffffffu;
}
