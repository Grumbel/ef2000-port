/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Mission-file script control flow: line scanning helpers (0x50de8-
 * 0x51090), the "if" condition terms and block runner (0x523c8-0x527c4)
 * and the "setpar", "else" and "return" commands. A condition is a chain
 * of terms joined by "and"/"or" and followed by one command or a "{"
 * block, with optional "else" blocks on the following lines. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define g_message_hook       EF_U32(0x00132a74u)

#define WORD                 0x001a5968u  /* current script word */
#define LINE                 0x001a5986u  /* current script line */
#define g_peeked_line        EF_U8(0x00127d30u)
#define g_script_returned    EF_U8(0x00127d00u)
#define g_return_value       EF_U32(0x001a58a4u)  /* where "return" stores */

#define g_target_count       EF_S16(0x001a5a86u)
#define TARGET_IDS           0x0012b268u  /* word in each 26-byte target */
#define TARGET_SIZE          26

#define STR_ELSE             0x001850c8u  /* "else" */
#define STR_CLOSE_BLOCK      0x00185124u  /* "}" */
#define STR_OPEN_BLOCK       0x001858d0u  /* "{" */
#define STR_TARG             0x00184fc0u  /* "targ" */
#define STR_ASSIGN           0x0018577cu  /* "==" */

#define IF_COMMANDS          2           /* command mask inside "if" */

enum { COMMAND_NOT_ALLOWED = 1, COMMAND_UNKNOWN = 2, COMMAND_BLOCK_END = 4 };
enum { COMPARE_LESS = 0, COMPARE_GREATER = 1, COMPARE_EQUAL = 2 };
enum { JOIN_AND = 0, JOIN_OR = 1 };

static void report(ef_addr32 message)
{
    guest_callptr1_x(g_message_hook, message);
}

static void report_word(ef_addr32 format)
{
    guest_callptr2_x(g_message_hook, format, WORD);
}

static int word_is(ef_addr32 text)
{
    return guest_fn_a4380(text, WORD) == 0;
}

/* Does the current line contain the character? */
uint8_t line_contains_char_50de8(uint8_t c)
{
    int16_t length = (int16_t)guest_fn_b1b8b(LINE);
    int16_t i;

    for (i = 0; i < length; i++) {
        if (EF_U8(LINE + (uint32_t)(int32_t)i) == c)
            return 1;
    }
    return 0;
}

/* Does the current line contain the text? The last possible position is
 * not checked. */
uint8_t line_contains_50e20(ef_addr32 text)
{
    int16_t last = (int16_t)(guest_fn_b1b8b(LINE) - guest_fn_b1b8b(text));
    int16_t length = (int16_t)guest_fn_b1b8b(text);
    int16_t i;

    for (i = 0; i < last; i++) {
        if (compare_strings_e5c03(LINE + (uint32_t)(int32_t)i, text, (uint32_t)(int32_t)length) == 0)
            return 1;
    }
    return 0;
}

/* Read the next command line, first passing over a peeked one. */
uint32_t next_script_line_50ecc(void)
{
    if (g_peeked_line != 0) {
        g_peeked_line = 0;
        wait_command_50e84();
    }
    return wait_command_50e84();
}

/* Look at the first word of the next command line without consuming it.
 * Returns 0 for a label, else 1 with the word lowercased. */
uint32_t peek_script_line_50eec(void)
{
    ef_addr32 cursor = g_text_scan_cursor;
    uint8_t line_count = g_text_line_count;

    do
        guest_fn_50ca4();
    while (EF_U8(LINE) == ';' || guest_fn_b1b8b(LINE) < 3u);
    next_token_50d04();
    g_text_scan_cursor = cursor;
    g_text_line_count = line_count;
    g_peeked_line = 1;
    if ((uint16_t)text_ends_with_colon_50dc8() != 0)
        return 0;
    guest_fn_50d9c();
    return 1;
}

/* Is the current word all digits? */
uint32_t word_is_number_51090(void)
{
    int16_t i;

    for (i = 0; (uint32_t)(int32_t)i < guest_fn_b1b8b(WORD); i++) {
        uint8_t c = EF_U8(WORD + (uint32_t)(int32_t)i);

        if (c < '0' || c > '9')
            return 0;
    }
    return 1;
}

/* "<n>": the unit id of mission target n. */
int16_t if_target_id_523c8(void)
{
    int16_t target;

    next_token_50d04();
    target = (int16_t)(guest_fn_9d4cd(WORD) - 1);
    if (target >= g_target_count)
        guest_callptr2_x(g_message_hook, 0x00185660u, (uint32_t)((int32_t)target + 1));
    return (int16_t)EF_U16(TARGET_IDS + (uint32_t)((int32_t)target * TARGET_SIZE));
}

/* "alive targ <n>" */
uint8_t if_alive_52418(void)
{
    next_token_50d04();
    if (!word_is(STR_TARG))
        report(0x0018569cu);  /* "missing 'targ' on IF ALIVE statement" */
    return guest_fn_a0e98(if_target_id_523c8()) == 0;
}

/* "dead targ <n>" */
uint8_t if_dead_52454(void)
{
    next_token_50d04();
    if (!word_is(STR_TARG))
        report(0x001856d0u);  /* "missing 'targ' on IF DEAD statement" */
    return guest_fn_a0e98(if_target_id_523c8()) != 0;
}

/* "exit_pixel <x> <y>": is the player in this 2048-unit map cell? */
uint8_t if_exit_pixel_52490(void)
{
    int32_t x = g_player_x / 2048;
    int32_t y = g_player_y / 2048;
    int32_t cell_x;
    int32_t cell_y;

    next_token_50d04();
    cell_x = (int32_t)guest_fn_9d4cd(WORD);
    next_token_50d04();
    cell_y = (int32_t)guest_fn_9d4cd(WORD);
    return cell_x == x && cell_y == y;
}

/* The value of the current word: a number, a mission counter or a
 * script variable. */
int32_t script_value_524f0(void)
{
    if ((uint16_t)word_is_number_51090() != 0)
        return parse_int_cc76d(WORD);
    if (word_is(0x00185704u))  /* "pairscore" */
        return (int32_t)EF_U32(0x00127d08u);
    if (word_is(0x00185710u))  /* "eairscore" */
        return (int32_t)EF_U32(0x00127d0cu);
    if (word_is(0x0018571cu))  /* "fairscore" */
        return (int32_t)EF_U32(0x00127d10u);
    if (word_is(0x00185728u))  /* "eplanes_down" */
        return (int32_t)EF_U32(0x00127d18u);
    if (word_is(0x00185738u))  /* "fplanes_down" */
        return (int32_t)EF_U32(0x00127d1cu);
    if (word_is(0x00185748u))  /* "completed" */
        return (int32_t)EF_U32(0x00127d24u);
    if (word_is(0x00185754u))  /* "targets_dead" */
        return (int32_t)EF_U32(0x00127d14u);
    if (word_is(0x00185764u))  /* "emobile_down" */
        return (int32_t)EF_U32(0x00127d20u);
    return (int32_t)EF_U32(lookup_key_a7ec4(WORD));
}

/* "<value> <|>|== <value>", compared as 16-bit numbers. */
uint8_t if_compare_525e8(void)
{
    int16_t left = (int16_t)script_value_524f0();
    int16_t right;
    int op = COMPARE_LESS;

    next_token_50d04();
    if (word_is(0x00185774u))  /* "<" */
        op = COMPARE_LESS;
    else if (word_is(0x00185778u))  /* ">" */
        op = COMPARE_GREATER;
    else if (word_is(STR_ASSIGN))
        op = COMPARE_EQUAL;
    else
        report_word(0x00185780u);  /* "Unknown comparison '%s' in IF statement." */
    next_token_50d04();
    right = (int16_t)script_value_524f0();
    if (op == COMPARE_LESS)
        return left < right;
    if (op == COMPARE_GREATER)
        return left > right;
    return left == right;
}

/* "else" outside an "if". */
void misplaced_else_52694(void)
{
    guest_callptr2_x(g_message_hook, 0x001857b8u, g_text_line_count);
}

/* Skip lines until the block opened depth levels up is closed. Returns 1
 * when an "else" follows, with its line read and its next word taken. */
uint8_t skip_block_526ac(uint8_t depth)
{
    for (;;) {
        if (line_contains_char_50de8('{'))
            depth++;
        if (word_is(STR_CLOSE_BLOCK) && depth > 0)
            depth--;
        if (depth == 0 || (uint16_t)next_script_line_50ecc() == 0)
            break;
    }
    if ((uint16_t)text_ends_with_colon_50dc8() != 0)
        report(0x001857e4u);  /* "Missing '}' in mission file." */
    if ((uint16_t)peek_script_line_50eec() != 0 && word_is(STR_ELSE)) {
        wait_command_50e84();
        next_token_50d04();
        return 1;
    }
    return 0;
}

/* Skip every following "else" block. */
void skip_else_blocks_52730(void)
{
    while (skip_block_526ac(0))
        ;
}

/* Run the commands of a "{" block up to its "}" or a "return". */
void run_block_5273c(void)
{
    uint8_t done = 0;

    while (g_script_returned == 0 && (uint16_t)wait_command_50e84() != 0) {
        switch (dispatch_command_50f54(IF_COMMANDS)) {
        case COMMAND_UNKNOWN:
            report_word(0x00185810u);  /* "Unknown command '%s' in IF statement" */
            break;
        case COMMAND_NOT_ALLOWED:
            report_word(0x00185844u);  /* "Invalid use of '%s' command in IF statement" */
            break;
        case COMMAND_BLOCK_END:
            peek_script_line_50eec();
            done++;
            break;
        }
        if (done != 0)
            break;
    }
    if ((uint16_t)text_ends_with_colon_50dc8() != 0)
        report(0x00185880u);  /* "Missing '}' in mission file." */
}

/* Run the single command after a condition. */
static void run_if_command(ef_addr32 unknown, ef_addr32 not_allowed)
{
    uint8_t status = dispatch_command_50f54(IF_COMMANDS);

    if (status == COMMAND_UNKNOWN)
        report_word(unknown);
    else if (status == COMMAND_NOT_ALLOWED)
        report_word(not_allowed);
}

/* Run the "else" part found by skip_block_526ac: a block or one command. */
static void run_else(ef_addr32 unknown, ef_addr32 not_allowed)
{
    if (word_is(STR_OPEN_BLOCK))
        run_block_5273c();
    else
        run_if_command(unknown, not_allowed);
}

/* "if <term> [and|or <term>]... {block}|<command>" with terms
 * "alive targ <n>", "dead targ <n>", "exit_pixel <x> <y>" and
 * "<value> <|>|== <value>". */
void if_527c4(void)
{
    uint8_t result = 0;
    uint8_t join = JOIN_OR;
    uint8_t done = 0;
    uint8_t skip_elses;

    do {
        uint8_t term;

        next_token_50d04();
        if (word_is(0x001858acu))  /* "alive" */
            term = if_alive_52418();
        else if (word_is(0x001858b4u))  /* "dead" */
            term = if_dead_52454();
        else if (word_is(0x001858bcu))  /* "exit_pixel" */
            term = if_exit_pixel_52490();
        else
            term = if_compare_525e8();
        if (join == JOIN_AND)
            result &= term;
        else if (join == JOIN_OR)
            result |= term;

        next_token_50d04();
        if (word_is(0x001858c8u))  /* "and" */
            join = JOIN_AND;
        else if (word_is(0x001858ccu))  /* "or" */
            join = JOIN_OR;
        else
            done = 1;
    } while (done == 0);

    skip_elses = line_contains_50e20(STR_ELSE) == 0;
    if (word_is(STR_OPEN_BLOCK)) {
        if (result != 0)
            run_block_5273c();
        else if (skip_block_526ac(0))
            run_else(0x001858d4u, 0x0018590cu);
    } else if (result != 0) {
        run_if_command(0x0018594cu, 0x00185984u);
    } else if (skip_block_526ac(0)) {
        run_else(0x001859c4u, 0x001859fcu);
    } else {
        g_script_returned = result;
        return;
    }
    if (skip_elses)
        skip_else_blocks_52730();
}

/* "setpar <variable> ==|+=|-= <value>" */
void set_parameter_529dc(void)
{
    ef_addr32 variable;

    next_token_50d04();
    variable = lookup_key_a7ec4(WORD);
    next_token_50d04();
    if (word_is(STR_ASSIGN)) {
        next_token_50d04();
        EF_U32(variable) = (uint32_t)script_value_524f0();
    } else if (word_is(0x00185a3cu)) {  /* "+=" */
        next_token_50d04();
        EF_U32(variable) += (uint32_t)script_value_524f0();
    } else if (word_is(0x00185a40u)) {  /* "-=" */
        next_token_50d04();
        EF_U32(variable) -= (uint32_t)script_value_524f0();
    } else {
        report_word(0x00185a44u);  /* "Syntax error in SETPAR command '%s'." */
    }
}

/* "return <value>": store the value and stop the script. */
void return_52a70(void)
{
    int32_t value;

    next_token_50d04();
    value = parse_int_cc76d(WORD);
    EF_U32(g_return_value) = (uint32_t)value;
    g_script_returned = 1;
}
