/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

static void apply_control_setting_82710(void)
{
    uint8_t value = g_tactical_indicator_source;
    EF_U8(0x001fcb30u) = value;
    EF_U8(0x00420960u) = value;
}

/* Watcom's scanf("%hd,%hd") uses 16-bit signed destinations here. Accept
 * only its unambiguous two-number subset; incomplete conversions (whose
 * uninitialized stack values are then read by the original callbacks) are
 * still unsupported by the native startup probe. */
static uint8_t parse_setting_integer_e882c(const char *source, uint32_t count,
                                          uint32_t *position, int32_t *result,
                                          uint8_t width)
{
    uint32_t pos = *position;
    uint32_t magnitude = 0u;
    uint32_t maximum;
    uint32_t digits = 0u;
    int negative = 0;
    while (pos < count && (source[pos] == ' ' || source[pos] == '\t'))
        pos++;
    if (pos < count && (source[pos] == '+' || source[pos] == '-')) {
        negative = source[pos] == '-';
        pos++;
    }
    maximum = width == 2u ? (negative ? 0x8000u : 0x7fffu)
                          : (negative ? 0x80000000u : 0x7fffffffu);
    while (pos < count && source[pos] >= '0' && source[pos] <= '9') {
        uint32_t digit = (uint32_t)source[pos++] - (uint32_t)'0';
        if (magnitude > (maximum - digit) / 10u)
            return 0u;
        magnitude = magnitude * 10u + digit;
        digits++;
    }
    if (!digits)
        return 0u;
    *position = pos;
    *result = (int32_t)(negative ? 0u - magnitude : magnitude);
    return 1u;
}

static uint8_t parse_setting_short_e882c(const char *source, uint32_t count,
                                        uint32_t *position, int16_t *result)
{
    int32_t value;
    if (!parse_setting_integer_e882c(source, count, position, &value, 2u))
        return 0u;
    *result = (int16_t)value;
    return 1u;
}

/* 0x8289c and 0x82814, the original MUSIC/SOUNDFX callbacks: parse two
 * signed shorts, clamp volume to [0,127], then update their runtime flags.
 * SOUNDFX additionally clamps its own just-written byte 0x15b7e5 via the
 * signed high byte of overlapping dword 0x15b7e2 (original aliasing). */
static void apply_sound_setting_82814_8289c(uint32_t callback,
                                            int16_t enabled, int16_t volume)
{
    uint8_t first = (uint8_t)enabled;
    uint8_t clamped = (uint8_t)(volume < 0 ? 0 : volume > 127 ? 127 : volume);
    if (callback == 0x0008289cu) {
        g_ui_status_flag_c = first;
        g_ui_status_flag_b = clamped;
    } else {
        g_ui_status_flag_a = clamped;
        g_mode_input_enabled_a = first;
        EF_U8(0x001a8581u) = first;
        EF_U8(0x0015b7e5u) = first ? first : 0xffu;
        if ((int32_t)EF_U32(0x0015b7e2u) >> 24 > 1)
            EF_U8(0x0015b7e5u) = 1u;
    }
}

/* 0x826f0 (31 bytes): nonzero decimal SPEECH input enables two byte flags. */
static void apply_speech_setting_826f0(int32_t value)
{
    uint8_t enabled = value != 0;
    g_mode_input_enabled_b = enabled;
    EF_U8(0x001a8580u) = enabled;
}

/* 0x82c34 (183 bytes): the ten-case VRHELMET switch, selecting a mode
 * and submode at 0x464470/0x464472. Index 0 maps both fields to zero. */
static void apply_vrhelmet_setting_82c34(int32_t value)
{
    uint16_t mode = 0u, submode = 0u;
    if (value == 1)
        mode = 1u;
    else if (value >= 2 && value <= 5) {
        mode = 2u;
        submode = (uint16_t)(value - 1);
    } else if (value >= 6 && value <= 9) {
        mode = 3u;
        submode = (uint16_t)(value - 5);
    }
    EF_U16(0x00464470u) = submode;
    EF_U16(0x00464472u) = mode;
}

/* 0x1c548, 40 bytes: compare signed 16-bit value +/- tolerance against
 * dword 0x15ba78; 0x828f8 uses the result to update 0x198432. */
static uint8_t joystick_center_matches_1c548(int16_t value, int16_t tolerance)
{
    int32_t center = (int32_t)EF_U32(0x0015ba78u);
    int32_t x = (int32_t)value;
    int32_t delta = (int32_t)tolerance;
    return (x + delta > center && x - delta < center) ? 1u : 0u;
}

/* 0x828f8. The ten %d destinations run from ESP+36 down to ESP
 * after the scanf call. The final %hd goes directly to 0x198432. */
static void apply_joystick_setting_828f8(const int32_t v[11])
{
    int32_t a, b;
    int32_t current;
    int16_t stick, tolerance;
    ef_gameport_cursor_calibration *cal = &g_gameport_cursor_calibration;

    EF_U16(0x00198432u) = (uint16_t)v[10];
    g_gameport_sample_limit = v[0] ? (uint32_t)v[0] : 1u;
    EF_U32(0x001fcba8u) = (uint32_t)v[1];
    cal->x_center = (int16_t)v[1];
    EF_U32(0x001fcba4u) = (uint32_t)v[3];
    cal->y_center = (int16_t)v[3];
    cal->x_span = (int16_t)(v[2] > 1 ? v[2] : 1);
    cal->y_span = (int16_t)(v[4] > 1 ? v[4] : 1);

    current = ((int32_t)EF_U32(0x00420d9cu) >> 16) * 2 / 100;
    EF_U16(0x00420d90u) = (uint16_t)(current >= 1 ? current : 1);
    current = ((int32_t)EF_U32(0x00420d94u) >> 16) * 2 / 100;
    EF_U16(0x00420d94u) = (uint16_t)(current >= 1 ? current : 1);

    EF_U16(0x00198450u) = (uint16_t)(v[5] < v[6] ? v[5] : v[6]);
    EF_U16(0x00198448u) = (uint16_t)(v[5] > v[6] ? v[5] : v[6]);
    a = v[9] - v[7];
    b = v[8] - v[9];
    EF_U16(0x00198446u) = (uint16_t)(a < b ? a : b);
    EF_U32(0x001fcba0u) = (uint32_t)v[9];
    EF_U16(0x0019844cu) = (uint16_t)v[9];

    poll_gameport_cursor_d6960();

    stick = (int16_t)((int32_t)EF_U32(0x00198430u) >> 16);
    tolerance = (int16_t)(stick / 11);
    if (joystick_center_matches_1c548(stick, tolerance))
        EF_U16(0x00198432u) = EF_U16(0x0015ba78u);
}

/* The native startup probe only accepts complete decimal conversions.
 * Other scanner formats stay at the parser boundary. */
static uint8_t native_decimal_setting(void)
{
    char source[CFG_LINE_LIMIT];
    uint32_t length = 0, pos = 0;
    int32_t value;
    while (length < CFG_LINE_LIMIT && cfg_text_char(CFG_AT(length))) {
        source[length] = (char)CFG_AT(length);
        ++length;
    }
    if (!parse_setting_integer_e882c(source, length, &pos, &value, 4u))
        return 0u;
    while (pos < length && (source[pos] == ' ' || source[pos] == '\t'))
        ++pos;
    if (pos != length)
        return 0u;
    g_cfg_value = (uint32_t)value;
    return 1u;
}

/* Watcom's sscanf("%lx"), restricted like the decimal case to a complete
 * conversion: optional sign, optional 0x prefix, hex digits. */
static uint8_t native_hex_setting(void)
{
    uint32_t pos = 0u, value = 0u, digits = 0u;
    int negative = 0;
    while (CFG_AT(pos) == ' ' || CFG_AT(pos) == '\t')
        pos++;
    if (CFG_AT(pos) == '+' || CFG_AT(pos) == '-')
        negative = CFG_AT(pos++) == '-';
    if (CFG_AT(pos) == '0' && (CFG_AT(pos + 1u) | 0x20u) == 'x')
        pos += 2u;
    for (;;) {
        uint8_t c = CFG_AT(pos);
        uint32_t digit;
        if (c >= '0' && c <= '9')
            digit = (uint32_t)(c - '0');
        else if ((c | 0x20u) >= 'a' && (c | 0x20u) <= 'f')
            digit = (uint32_t)((c | 0x20u) - 'a' + 10);
        else
            break;
        if (digits == 8u)
            return 0u;
        value = (value << 4) | digit;
        digits++;
        pos++;
    }
    if (!digits)
        return 0u;
    while (CFG_AT(pos) == ' ' || CFG_AT(pos) == '\t')
        pos++;
    if (pos < CFG_LINE_LIMIT && cfg_text_char(CFG_AT(pos)))
        return 0u;
    g_cfg_value = negative ? 0u - value : value;
    return 1u;
}

static int native_text_callback_known(ef_addr32 callback)
{
    return callback == 0x00082814u || callback == 0x0008289cu ||
           callback == 0x000828f8u || callback == 0x000826f0u ||
           callback == 0x00082c34u;
}

static uint8_t native_text_callback(ef_addr32 callback)
{
    const char *value = (const char *)g_cfg_text;
    uint32_t value_length = g_cfg_text_length, pos = 0;
    int16_t enabled = 0, volume = 0;
    int32_t scalar = 0, joystick[11];
    uint32_t i;

    if (callback != 0x00082814u && callback != 0x0008289cu &&
        callback != 0x000828f8u && callback != 0x000826f0u &&
        callback != 0x00082c34u)
        return 0u;
    if (callback == 0x000828f8u && EF_U32(0x0015bab8u) != 0x000d6960u)
        return 0u;

    if (callback == 0x00082814u || callback == 0x0008289cu) {
        if (!parse_setting_short_e882c(value, value_length, &pos, &enabled) ||
            pos >= value_length || value[pos++] != ',' ||
            !parse_setting_short_e882c(value, value_length, &pos, &volume))
            return 0u;
    } else if (callback == 0x000828f8u) {
        for (i = 0u; i < 11u; i++) {
            if (!parse_setting_integer_e882c(value, value_length, &pos,
                                             &joystick[i], i == 10u ? 2u : 4u))
                return 0u;
            if (i < 10u && (pos >= value_length || value[pos++] != ','))
                return 0u;
        }
    } else if (!parse_setting_integer_e882c(value, value_length, &pos,
                                            &scalar, 4u)) {
        return 0u;
    }
    while (pos < value_length && (value[pos] == ' ' || value[pos] == '\t'))
        pos++;
    if (pos != value_length)
        return 0u;

    if (callback == 0x00082814u || callback == 0x0008289cu)
        apply_sound_setting_82814_8289c(callback, enabled, volume);
    else if (callback == 0x000828f8u)
        apply_joystick_setting_828f8(joystick);
    else if (callback == 0x000826f0u)
        apply_speech_setting_826f0(scalar);
    else
        apply_vrhelmet_setting_82c34(scalar);
    return 1u;
}

/* 0x7ff60 / 0x81170. Both lists end with an extra empty descriptor.
 * Bound allocations to what the native text reader can supply. */
static uint8_t allocate_sample_table(int speech)
{
    uint32_t count = g_cfg_value;
    ef_addr32 table;
    if (!count || count > 65535u)
        return 0;
    table = allocate_cleared(count + 1u, sizeof(ef_addr32));
    if (!table)
        return 0;
    EF_U32(table + count * 4u) =
        create_entry_d7764(speech ? 0x188910u : 0x18878cu, 0, 0, 0, 0, 0, 0);
    if (speech) {
        g_speech_sample_limit = count;
        g_speech_sample_table = table;
    } else {
        g_ui_control_limit = (int32_t)count;
        g_ui_control_table = table;
    }
    return 1;
}

/* 0x7ffc0. Split the DOS basename from the six decimal SfxType fields. */
static uint8_t append_effect_sample(ef_addr32 name)
{
    const char *word = (const char *)g_cfg_text;
    uint32_t pos = 0;
    int32_t field[6];
    while (pos < g_cfg_text_length && word[pos] != ',')
        ++pos;
    if (!pos || pos > 12 || g_effect_sample_count >= (uint32_t)g_ui_control_limit)
        return 0;
    EF_U8(name + pos) = 0;
    for (unsigned i = 0; i < 6; ++i) {
        if (pos >= g_cfg_text_length || word[pos++] != ',' ||
            !parse_setting_integer_e882c(word, g_cfg_text_length, &pos, &field[i], 4))
            return 0;
    }
    if ((uint32_t)field[4] >= 8u)
        return 0;
    append_entry_7ff0c(name, field[0], field[1], field[2], field[3],
                       g_effect_distances[field[4]], field[5]);
    return 1;
}

/* 0x811d0. Speech uses a fixed sample rate and volume. */
static uint8_t append_speech_sample(ef_addr32 name)
{
    if (!g_cfg_text_length || g_cfg_text_length > 12 ||
        g_speech_sample_count >= g_speech_sample_limit)
        return 0;
    EF_U32(g_speech_sample_table + 4u * g_speech_sample_count) =
        create_entry_d7764(name, 1, 1, 22050, 127, 1, 0);
    ++g_speech_sample_count;
    return 1;
}
