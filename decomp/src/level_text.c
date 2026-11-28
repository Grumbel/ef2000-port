/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Loading a level's 3D initialisation text: resetting the parser state,
 * reading the text file whole and running each line through the command
 * table (0xd9e50). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef uint32_t (*ef_text_size)(ef_addr32);
typedef uint32_t (*ef_text_load)(ef_addr32, ef_addr32);
typedef void (EF_CDECL *ef_text_error)(ef_addr32, ...);

#define FILE_SIZE_HOOK       EF_U32(0x00132ab4u)
#define FILE_LOAD_HOOK       EF_U32(0x00132ab8u)
#define ERROR_HOOK           EF_U32(0x00132a74u)

#define LEVEL_DIR            0x0018fee0u  /* "\lev\" */
#define TEXT_EXTENSION       0x0018fedcu  /* "txt" */
#define MSG_CANNOT_LOAD      0x0018fee8u  /* "READCOLS ERROR: Unable to load '%s'" */
#define MSG_NO_MEMORY        0x0018ff0cu  /* "READCOLS ERROR: no mem for textfile" */
#define MSG_NO_GAME_TYPE     0x0018ff30u  /* "READCOLS ERROR: No valid game type defin..." */
#define COLOUR_TABLE_NAME    0x0018fec4u  /* "coltab.dat" */
#define INIT_TEXT_NAME       0x0018fed0u  /* "init3d.txt" */

#define COMMAND_TABLE        0x0015bb78u
#define TEXT_CURSOR          EF_U32(0x00425af8u)  /* next line; commands may advance it */
#define LINE_START           EF_U32(0x00425af0u)
#define GAME_TYPE_SET        EF_U16(0x00425bc4u)
#define SLOT_COUNT           5
#define SLOT_SIZE            0x19u

#define PALETTE_TABLE        0x00421720u  /* 12 pointers */
#define PALETTE_FIRST        0x00464060u
#define PALETTE_REST         0x00422a60u  /* 0x300-byte palettes */
#define PALETTE_SIZE         0x300u

static void copy_name(ef_addr32 destination, ef_addr32 source)
{
	uint32_t i;

	for (i = 0; i < 11u; i++) /* both names are ten characters */
		EF_U8(destination + i) = EF_U8(source + i);
}

static void reset_parser_state(void)
{
	int16_t i;

	EF_U16(0x00425bb8u) = 0;
	EF_U32(0x0015bb60u) = 0;
	EF_U32(0x00425b88u) = 0;
	EF_U32(0x00425b24u) = 0;
	EF_U32(0x00425b18u) = 0;
	EF_U8(0x0015bb5fu) = 1;
	EF_U32(0x0017d3c4u) = 0x10;
	EF_U16(0x00425bc8u) = 0;
	EF_U16(0x00425ba6u) = 0;
	EF_U16(0x00425bcau) = 0;
	EF_U16(0x00425ba0u) = 0;
	EF_U16(0x00425bbeu) = 0;
	EF_U16(0x00425bc0u) = 0;
	EF_U16(0x00425ba4u) = 0x10;
	EF_U32(0x00425b20u) = 0;
	EF_U16(0x0012afd8u) = 0x10;
	EF_U16(0x00425ba2u) = 10000;
	copy_name(0x0017d368u, COLOUR_TABLE_NAME);
	EF_U8(0x0015bb5cu) = 0;
	EF_U8(0x0015bb5eu) = 0;
	EF_U8(0x0015bb5du) = 0;
	EF_U32(0x00425ae4u) = 0xffffffffu;
	EF_U32(0x00425afcu) = 0xffffffffu;
	copy_name(0x0015bb64u, INIT_TEXT_NAME);
	EF_U8(0x00425c86u) = 0;
	EF_U8(0x0015bb74u) = 0;
	for (i = 0; i < SLOT_COUNT; i++)
		EF_U8(0x00425bf0u + (uint32_t)i * SLOT_SIZE) = 0;
	EF_U8(0x00421750u) = 0xff;
	EF_U8(0x00425c6du) = 0;
	EF_U8(0x00425c89u) = 0;
	EF_U16(0x00425bbcu) = 0;
	GAME_TYPE_SET = 0;
}

/* Split TEXT at newlines (dropping the character before each, the CR) and
 * run every line until an empty one starts. A last line without a newline
 * loses its final character and the scan continues past the terminator. */
static void run_lines(ef_addr32 text)
{
	ef_addr32 cursor = text, line;

	TEXT_CURSOR = cursor;
	while (EF_U8(cursor) != 0u) {
		line = cursor;
		LINE_START = cursor;
		while (EF_U8(cursor) != 0u && EF_U8(cursor) != '\n')
			cursor++;
		EF_U8(cursor) = 0;
		cursor++;
		EF_U8(cursor - 2u) = 0;
		TEXT_CURSOR = cursor;
		run_named_handler_da190(COMMAND_TABLE, line);
		cursor = TEXT_CURSOR;
	}
}

static void set_palette_tables(void)
{
	uint32_t i;

	EF_U32(PALETTE_TABLE) = PALETTE_FIRST;
	for (i = 1; i < 12u; i++)
		EF_U32(PALETTE_TABLE + 4u * i) = PALETTE_REST + (i - 1u) * PALETTE_SIZE;
	EF_U32(0x00420f60u) = 0x00424b60u;
	EF_U32(0x00420f64u) = 0x00422460u;
	EF_U32(0x00420f68u) = 0x004257e0u;
	EF_U32(0x00420f6cu) = 0x004254e0u;
	EF_U32(0x00420f70u) = 0x00424e90u;
}

/* 0xd9e50, 829 bytes. Load "\lev\NAME.txt": reset the parser state and the
 * scale (0xc486c with 9), read the file (an error when it is empty or there
 * is no memory; the error hook may return), keep a copy of 0x425490 at
 * 0x422348, run the lines, free the text and set the palette tables. A file
 * that sets no game type is an error. */
void load_level_text_d9e50(ef_addr32 name)
{
	char path_text[100];
	char message_text[200];
	ef_addr32 path = (ef_addr32)(uintptr_t)path_text;
	ef_addr32 message = (ef_addr32)(uintptr_t)message_text;
	ef_addr32 text;
	uint32_t size;

	set_scale_pair_c486c(0, 0, 0, 0, 9);
	reset_parser_state();
	build_path_with_name_e7cec(LEVEL_DIR, name, TEXT_EXTENSION, path);
	size = ((ef_text_size)(uintptr_t)FILE_SIZE_HOOK)(path);
	if (size == 0u) {
		guest_sprintf_a4342(message, MSG_CANNOT_LOAD, path);
		((ef_text_error)(uintptr_t)ERROR_HOOK)(message);
	}
	text = arena_alloc_e2a94(size + 1u);
	if (text == 0u)
		((ef_text_error)(uintptr_t)ERROR_HOOK)(MSG_NO_MEMORY);
	((ef_text_load)(uintptr_t)FILE_LOAD_HOOK)(path, text);
	EF_U8(text + size) = 0;
	copy_string_9d749(0x00422348u, 0x00425490u);
	run_lines(text);
	arena_free_e2af4(text);
	set_palette_tables();
	if (GAME_TYPE_SET == 0u)
		((ef_text_error)(uintptr_t)ERROR_HOOK)(MSG_NO_GAME_TYPE);
}
