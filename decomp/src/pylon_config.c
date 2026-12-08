/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Weapon pick screen: load the pylon stores of the twenty pylon slots. */

#include "ef_abi.h"
#include "ef_mem.h"

#define PYLON_SLOTS 20
#define STORE_NAMES 0x25
#define PYLON_RECORDS 0x001f6eacu /* 20 x {uint8_t store; uint16_t loaded} */
#define PYLON_RECORD_SIZE 3u
#define STORE_NAME_TABLE 0x001335a0u
#define CONNECTION_MODE 0x00125846u
#define SELECTED_GROUP 0x00125835u
#define SELECTED_AIRCRAFT 0x00125837u
#define CUSTOM_LOADOUT 0x00125935u
#define MISSION_NAME 0x00125828u
#define GROUP_LIST 0x00137960u
#define FILE_SIZE_HOOK 0x00132ab4u
#define FILE_LOAD_HOOK 0x00132ab8u
#define ERROR_HOOK 0x00132a74u
#define CUSTOM_CFG_TEXT 0x00186284u
#define EMPTY_TEXT 0x00186290u
#define CFG_DIR_TEXT 0x00186294u
#define LOAD_ERROR_TEXT 0x0018629cu
#define NO_MEMORY_TEXT 0x001862d0u
#define PYLON_TEXT 0x001862f8u
#define PYLON_FORMAT 0x00186300u
#define AIRCRAFT_SIZE 0x7cu
#define AIRCRAFT_STORES 0x55u

typedef uint32_t (*ef_file_size_hook)(ef_addr32 path);
typedef uint32_t (*ef_file_load_hook)(ef_addr32 path, ef_addr32 buffer);
typedef void (EF_CDECL *ef_error_hook)(ef_addr32 format, ...);

static void set_pylon(uint32_t slot, uint32_t store)
{
    ef_addr32 record = PYLON_RECORDS + slot * PYLON_RECORD_SIZE;

    EF_U16(record + 1u) = 0u;
    EF_U8(record) = (uint8_t)map_key_to_command_8ae6c(store);
    if (EF_U8(record) != 0u)
        EF_U16(record + 1u) = 1u;
}

/* 0x00069094, 645 bytes. Fill the pylon records at 0x1f6eac. In connection
 * mode 3 they come from the selected aircraft of the selected group; with
 * the custom loadout flag while the mission is custom.cfg itself they come from
 * the first aircraft of the freshly loaded custom.cfg. Otherwise the text
 * file NAME (first under \cfg\, then as given) is read and each of up to
 * twenty "PYLON <slot> <store name>" lines sets that slot from the store
 * name table at 0x1335a0. */
void load_pylon_config_69094(ef_addr32 name)
{
    char message[200];
    char path[100];
    char store[20];
    int32_t slot;
    uint32_t header;
    ef_addr32 aircraft;
    ef_addr32 text;
    ef_addr32 line;
    uint32_t size;
    int32_t row;
    int32_t i;

    if (EF_U8(CONNECTION_MODE) == 3u) {
        aircraft = list_nth(GROUP_LIST, (uint32_t)(int32_t)EF_S16(SELECTED_GROUP));
        for (i = 0; i < PYLON_SLOTS; i++)
            set_pylon((uint32_t)i, EF_U8(EF_U32(aircraft + 0x13u) +
                                         EF_U8(SELECTED_AIRCRAFT) * AIRCRAFT_SIZE +
                                         (uint32_t)i + AIRCRAFT_STORES));
        return;
    }
    if (EF_U8(CUSTOM_LOADOUT) != 0u && guest_strcmp(MISSION_NAME, CUSTOM_CFG_TEXT) == 0) {
        set_handler_9854c();
        load_data_file_f6a8(0x001a53c2u, GROUP_LIST, (ef_addr32)(uintptr_t)&header, 0x00137958u,
                            0x001f6f34u, 0x001f6f30u, 0x001f6f32u, 0x001f6f36u, CUSTOM_CFG_TEXT);
        aircraft = EF_U32(GROUP_LIST);
        for (i = 0; i < PYLON_SLOTS; i++)
            set_pylon((uint32_t)i, EF_U8(EF_U32(aircraft + 0x13u) + (uint32_t)i + AIRCRAFT_STORES));
        return;
    }
    build_path_with_name_e7cec(CFG_DIR_TEXT, name, EMPTY_TEXT, (ef_addr32)(uintptr_t)path);
    size = ((ef_file_size_hook)(uintptr_t)EF_U32(FILE_SIZE_HOOK))((ef_addr32)(uintptr_t)path);
    if (size == 0u) {
        copy_string_9d749((ef_addr32)(uintptr_t)path, name);
        size = ((ef_file_size_hook)(uintptr_t)EF_U32(FILE_SIZE_HOOK))((ef_addr32)(uintptr_t)path);
        if (size == 0u) {
            guest_fn_a4342_va((ef_addr32)(uintptr_t)message, LOAD_ERROR_TEXT,
                              (ef_addr32)(uintptr_t)path);
            ((ef_error_hook)(uintptr_t)EF_U32(ERROR_HOOK))((ef_addr32)(uintptr_t)message);
        }
    }
    size++;
    text = arena_alloc_e2a94(size);
    if (text == 0u)
        ((ef_error_hook)(uintptr_t)EF_U32(ERROR_HOOK))(NO_MEMORY_TEXT);
    ((ef_file_load_hook)(uintptr_t)EF_U32(FILE_LOAD_HOOK))((ef_addr32)(uintptr_t)path, text);
    EF_U8(text + size - 1u) = 0u;
    line = text;
    for (row = 0; row < PYLON_SLOTS; row++) {
        line = strstr_e7d27(line, PYLON_TEXT);
        if (line == 0u)
            break;
        guest_fn_df26f_x(line, PYLON_FORMAT, (ef_addr32)(uintptr_t)message,
                         (ef_addr32)(uintptr_t)&slot, (ef_addr32)(uintptr_t)store);
        for (i = 0; i < STORE_NAMES; i++) {
            EF_U16(PYLON_RECORDS + (uint32_t)slot * PYLON_RECORD_SIZE + 1u) = 0u;
            if (guest_strcmp((ef_addr32)(uintptr_t)store, EF_U32(STORE_NAME_TABLE + (uint32_t)i * 4u)) == 0) {
                set_pylon((uint32_t)slot, (uint32_t)i);
                break;
            }
        }
        line += 5u;
    }
    arena_free_e2af4(text);
}
