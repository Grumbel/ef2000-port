/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_RADIO_MESSAGE_H
#define EF_STRUCTS_RADIO_MESSAGE_H

#include <stddef.h>

#include "ef_types.h"

/* One record of the message history at 0x126690. */
typedef struct EF_PACKED radio_message {
    int16_t code;
    int16_t sender;
    uint32_t sequence;
    int32_t first;
    int32_t second;
    int32_t third;
} radio_message;

EF_STATIC_ASSERT(radio_message_size, sizeof(radio_message) == 20);
EF_STATIC_ASSERT(radio_message_second_offset, offsetof(radio_message, second) == 12);

#endif
