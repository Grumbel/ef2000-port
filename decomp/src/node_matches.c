/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Finding the campaign nodes that match keys and kinds. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb0554, 69 bytes. True when the list holds a node with the same two keys and the hash of b. */
uint32_t list_has_match_b0554(ef_addr32 a, ef_addr32 b, ef_addr32 list)
{
    uint32_t hash = guest_fn_ca9fc(EF_U32(b + 0x11u), EF_U32(b + 0x15u));
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        if (EF_U32(node + 9u) == EF_U32(a + 0x11u) && EF_U32(node + 0xdu) == EF_U32(a + 0x15u)
            && (uint16_t)hash == EF_U16(node + 0x1cu))
            return 1;
        node = EF_U32(node + 4u);
    }
    return 0;
}

/* 0xb4c20, 91 bytes. Find a kind-0x31 child (following the first link) that passes the check. */
ef_addr32 find_child_b4c20(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_U16(parent + 9u) == EF_U16(key + 9u)) {
            for (;;) {
                ef_addr32 child = EF_U32(parent);

                if (child == 0)
                    return 0;
                if (EF_U8(child + 0xcu) == 0x31
                    && ((uint16_t)group_flag_negative_cc1ac(kind, EF_U8(child + 0xbu), context) & 0xffffu) != 0)
                    return child;
                parent = EF_U32(parent);
            }
        }
        parent = EF_U32(parent + 4u);
    }
    return 0;
}

/* 0xb4c7c, 93 bytes. Find a kind-0x31 sibling (following the second link) that passes the check. */
ef_addr32 find_sibling_b4c7c(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_U16(parent + 9u) == EF_U16(key + 9u)) {
            for (;;) {
                ef_addr32 child = EF_U32(parent + 4u);

                if (child == 0)
                    return 0;
                if (EF_U8(child + 0xcu) == 0x31
                    && ((uint16_t)group_flag_negative_cc1ac(kind, EF_U8(child + 0xbu), context) & 0xffffu) != 0)
                    return child;
                parent = EF_U32(parent + 4u);
            }
        }
        parent = EF_U32(parent + 4u);
    }
    return 0;
}

/* 0xb4cdc, 91 bytes. As find_child_b4c20 with the 0xcc22c check. */
ef_addr32 find_child_b4cdc(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_U16(parent + 9u) == EF_U16(key + 9u)) {
            for (;;) {
                ef_addr32 child = EF_U32(parent);

                if (child == 0)
                    return 0;
                if (EF_U8(child + 0xcu) == 0x31
                    && (guest_fn_cc22c(kind, EF_U8(child + 0xbu), context) & 0xffffu) != 0)
                    return child;
                parent = EF_U32(parent);
            }
        }
        parent = EF_U32(parent + 4u);
    }
    return 0;
}

/* 0xb4d38, 93 bytes. As find_sibling_b4c7c with the 0xcc22c check. */
ef_addr32 find_sibling_b4d38(ef_addr32 key, uint8_t kind, ef_addr32 list, uint32_t context)
{
    ef_addr32 parent = EF_U32(list);

    while (parent != 0) {
        if (EF_U16(parent + 9u) == EF_U16(key + 9u)) {
            for (;;) {
                ef_addr32 child = EF_U32(parent + 4u);

                if (child == 0)
                    return 0;
                if (EF_U8(child + 0xcu) == 0x31
                    && (guest_fn_cc22c(kind, EF_U8(child + 0xbu), context) & 0xffffu) != 0)
                    return child;
                parent = EF_U32(parent + 4u);
            }
        }
        parent = EF_U32(parent + 4u);
    }
    return 0;
}

/* 0xb55f8, 69 bytes. Find the list node matching two key pairs and a kind byte. */
ef_addr32 find_node_b55f8(ef_addr32 list, ef_addr32 a, ef_addr32 b, uint8_t kind)
{
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        if (EF_U32(node + 9u) == EF_U32(a + 0x11u) && EF_U32(node + 0xdu) == EF_U32(a + 0x15u)
            && EF_U16(node + 0x15u) == EF_U16(b + 0x11u) && EF_U16(node + 0x17u) == EF_U16(b + 0x15u)
            && EF_U8(node + 0x1bu) == kind)
            return node;
        node = EF_U32(node + 4u);
    }
    return 0;
}

/* 0xbd8c8, 100 bytes. True when the list's index-th node matching the criteria exists. */
uint32_t nth_match_exists_bd8c8(uint8_t kind, int16_t index, uint8_t sub, ef_addr32 target, ef_addr32 stack_list)
{
    ef_addr32 node = EF_U32(stack_list);
    uint16_t seen = 0;

    while (node != 0) {
        if (EF_U8(node + 0xcu) == kind && EF_U8(node + 0xdu) == 0 && EF_U16(node + 9u) == 0
            && EF_U8(node + 0xeu) == sub && EF_U32(node + 0x3bu) == EF_U32(target + 0x11u)
            && EF_U32(node + 0x3fu) == EF_U32(target + 0x15u))
            seen++;
        if (seen == (uint16_t)index)
            return 1;
        node = EF_U32(node + 4u);
    }
    return 0;
}

/* 0xbe438, 69 bytes. Find the kind-2 node of the list whose target matches the two keys and is valid. */
ef_addr32 find_target_be438(uint32_t key_a, uint32_t key_b, ef_addr32 list)
{
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        ef_addr32 target = EF_U32(node + 0x13u);

        if (key_a == EF_U32(target + 8u) && key_b == EF_U32(target + 0xcu) && EF_U8(node + 9u) == 2
            && (is_kind_bcbc0(EF_U8(target)) & 0xffffu) != 0)
            return node;
        node = EF_U32(node + 4u);
    }
    return 0;
}

/* 0xcc468, 74 bytes. True when the first node of this kind has a negative flag byte. */
uint32_t node_has_negative_flag_cc468(uint8_t kind, ef_addr32 list)
{
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        if (EF_U8(node + 0xbu) == kind) {
            int16_t i;

            for (i = 0; i < (int16_t)EF_U16(node + 9u); i++) {
                if ((int8_t)EF_U8(EF_U32(node + 0xcu) + (uint32_t)(int32_t)i) < 0)
                    return 1;
            }
            return 0;
        }
        node = EF_U32(node + 4u);
    }
    return 0;
}
