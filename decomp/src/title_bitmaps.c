/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#define g_title_slots ((ef_title_slot *)ef_guest_memory_ptr(0x001621beu))
#define TITLE_WORDS 0x0041eab0u
#define g_title_word_count EF_U16(0x0041eecau)
#define g_registered_callback_count EF_U16(0x0041eeccu)
#define g_selected_title_bitmap EF_U32(0x0041ec1cu)
#define g_unselected_title_bitmap EF_U32(0x0041ec24u)
#define g_ui_pointer_device_enabled EF_U8(0x0041f2e1u)
#define g_optional_word_callback EF_U32(0x0041ed80u)
#define g_title_lookup_hook EF_U32(0x0041ec20u)
#define g_title_bitmap_bytes EF_U32(0x0041ec10u)
#define g_title_theme EF_U8(0x0041f2dfu)
#define g_title_initialized EF_U8(0x00137254u)
#define g_title_state_flag EF_U8(0x00137255u)
#define g_title_redraw_pending EF_U8(0x0013727du)
#define g_title_selection_flag EF_U8(0x0041f2e3u)
#define g_title_frame_state EF_U32(0x00137258u)
#define g_selected_title_width EF_S16(0x0041eeb4u)
#define g_selected_title_height EF_S16(0x0041eebeu)
#define g_unselected_title_width EF_S16(0x0041eeb8u)
#define g_unselected_title_height EF_S16(0x0041eebcu)
#else
#define TITLE_WORDS ((ef_addr32)(uintptr_t)g_title_words)
typedef void (EF_CDECL *TitleErrorHandler)(ef_addr32);
#endif

static void load_title_bitmap(ef_addr32 name, ef_addr32 missing_message,
                              int16_t *width, int16_t *height, ef_addr32 *bitmap)
{
#ifdef EF_DECOMP_NATIVE
    ef_addr32 dimensions = native_iff_frame();
    if (!query_driver_words_c3714(name, dimensions, dimensions + 2u))
        native_menu_boundary(0xc3714u);
    *width = EF_S16(dimensions);
    *height = EF_S16(dimensions + 2u);
    (void)missing_message;
#else
    if (!query_driver_words_c3714(name, (ef_addr32)(uintptr_t)width,
                                 (ef_addr32)(uintptr_t)height))
        ((TitleErrorHandler)(uintptr_t)g_gui_error_hook)(missing_message);
#endif

    g_title_bitmap_bytes = (uint32_t)((int32_t)*width * (int32_t)*height);
    *bitmap = guest_fn_c3f70(g_title_bitmap_bytes);
    draw_iff_to_buffer_c36b4(name, 0, 0, (uint32_t)(int32_t)*width,
                             (uint32_t)(int32_t)*height, *bitmap);
}

/* 0xabe24. Sixteen 21-byte text slots and their count. */
void clear_block_abe24(void)
{
    fill_bytes_b3fb0(TITLE_WORDS, 0, sizeof(g_title_words));
    g_title_word_count = 0;
}

/* 0xabf24. Leave the eight existing pointers in place for a null input. */
void set_eight_pointers(uint32_t value)
{
    unsigned i;
    if (value)
        for (i = 0; i < 8u; ++i)
            g_title_slots[i].shared = value;
}

/* 0xabf8c. Initialize the title controls and load both frame bitmaps. */
void initialize_title_bitmaps_abf8c(uint8_t theme, ef_addr32 shared_pointers,
                                     ef_addr32 lookup)
{
    if (g_title_initialized != 0)
        return;

    g_title_lookup_hook = lookup;
    g_title_theme = theme;
    g_optional_word_callback = 0;
    set_eight_pointers(shared_pointers);
    g_ui_pointer_device_enabled = (uint16_t)mouse_button_count_cdf60() != 0;
    clear_block_e17a0();

    g_title_redraw_pending = 0;
    g_title_state_flag = 0;
    g_title_frame_state = 0;
    clear_block_abe24();

    g_title_selection_flag = 0;
    g_registered_callback_count = 0;
    g_title_initialized = 1;

    load_title_bitmap(0x0018db18u, 0x0018db28u, &g_selected_title_width,
                      &g_selected_title_height, &g_selected_title_bitmap);
    load_title_bitmap(0x0018db54u, 0x0018db64u, &g_unselected_title_width,
                      &g_unselected_title_height, &g_unselected_title_bitmap);
    push_handler_9c3cf(0x000abf54u);
}

/* 0x84d94, 37 bytes. Register the 0x84dbc callback through 0xab838 after 0xabf8c. */
void register_callback_84d94(void)
{
    initialize_title_bitmaps_abf8c(EF_U8(0x0012ddacu), 0x0012b4ccu, 0x000a7ec4u);
    set_global_ab838(0x00084dbcu);
}
