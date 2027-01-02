/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#ifndef EF2000_DECOMP_STARTUP_H
#define EF2000_DECOMP_STARTUP_H

#include <stddef.h>
#include <stdint.h>

typedef struct ef_decomp_arena_probe {
    uint32_t base;
    uint32_t size;
    uint32_t release_hook;
    uint32_t hook_registrations;
} ef_decomp_arena_probe;

/* Execute the original pre-main initializer 0xe20 with synthetic selectors
 * and a bounded six-byte far-stub allocation. Stop at the first real X-32
 * DOS INT 21h vector-registration call 0x9c220. No interrupts are installed.
 * The fields capture the recovered guest-RAM writes *before* that call.
 * In virtual mode, they instead include all nine request records and the
 * stop address of the next unsupported trap-installation service. */
typedef struct ef_decomp_x32_probe {
    uint32_t stop_address;
    uint32_t request_free;
    uint32_t timer_free;
    uint32_t first_address;
    uint32_t first_selector;
    uint32_t first_length;
    uint32_t far_stub_address;
    uint32_t cleanup_hook;
    uint32_t registered_requests;
    uint32_t last_address;
    uint32_t last_selector;
    uint32_t last_length;
    uint32_t registered_traps;
    uint32_t saved_trap_callback;
    uint32_t saved_trap_esp;
    uint32_t saved_trap_ss;
    uint32_t saved_trap_ds;
    uint32_t first_trap_vector;
    uint32_t first_trap_handler;
    uint32_t last_trap_vector;
    uint32_t last_trap_handler;
    uint32_t keyboard_led_bytes;
    uint32_t keyboard_code_slot;
    uint32_t keyboard_data_slot;
    uint32_t pending_timer_source;
    uint32_t stored_data_selector;
    uint32_t timer_2503_result;
    uint32_t timer_2502_result_low;
    uint32_t timer_2502_result_high;
    uint32_t timer_registrations;
    uint32_t input_cleanup_hook;
    uint32_t input_initialized;
    uint32_t timer_service_initialized;
    uint32_t sound_module_initialized;
    uint32_t ail_locked_ranges;
    uint32_t ail_settings_written;
    uint32_t ail_trace_ranges_initialized;
    uint32_t ail_settings_ranges_initialized;
    uint32_t ail_irq_critical_entered;
    uint32_t ail_saved_ds_selector;
    uint32_t ail_irq_vector_queries;
    uint32_t ail_irq_vector_registrations;
    uint32_t ail_irq_original_pm_offset;
    uint32_t ail_irq_original_pm_selector;
    uint32_t ail_irq_original_rm_offset;
    uint32_t ail_timer_slot_value;
    uint32_t ail_timer_reload;
    uint32_t ail_pit_port_writes;
    uint32_t ail_irq_critical_exited;
    uint32_t ail_module_locked_ranges;
    uint32_t ail_module_cleanup_handler;
    uint32_t ail_module_cleanup_count;
    uint32_t ail_module_timer_slot;
    uint32_t ail_module_timer_handler;
    uint32_t ail_module_timer_slot_state;
    uint32_t ail_module_timer_period;
    uint32_t ail_module_timer_reload;
    uint32_t ail_module_timer_callback_ptr;
    uint32_t ail_module_timer_port_writes;
} ef_decomp_x32_probe;

int ef_decomp_probe_x32(uint32_t bss_end, ef_decomp_x32_probe *probe,
                        char *reason, size_t reason_capacity);

/* Opt-in registry-only continuation: store nine X-32 request descriptions
 * in an inert host table and return success to the game-owned allocator.
 * Stop before the next trap-installation service. No vector is activated. */
int ef_decomp_probe_x32_vectors(uint32_t bss_end, ef_decomp_x32_probe *probe,
                                char *reason, size_t reason_capacity);

/* Additional opt-in test-only model for the eight AX=2533h trap requests.
 * Captures synthetic ESP/SS/DS and stops at return 0xf43, without invoking
 * a DOS interrupt or installing anything on the host. */
int ef_decomp_probe_x32_traps(uint32_t bss_end, ef_decomp_x32_probe *probe,
                              char *reason, size_t reason_capacity);

/* Continue after the recovered pre-main initializer into keyboard setup,
 * two additional X-32 request records and the original 0x734 timer pool.
 * Stop at the first unsupported INT 21h AX=2503h call at 0x324, with only
 * the timer source field staged. Keyboard port and vector services are
 * strictly bounded virtual hardware doubles. */
int ef_decomp_probe_x32_input(uint32_t bss_end, ef_decomp_x32_probe *probe,
                              char *reason, size_t reason_capacity);

/* Complete the same recovered cold input C path after opt-in synthetic
 * AX=2503h/2502h results and an inert AX=2506h registration receipt.
 * Stop at the original 0xcd550 return. No DOS call or timer is executed. */
int ef_decomp_probe_x32_timer(uint32_t bss_end, ef_decomp_x32_probe *probe,
                              char *reason, size_t reason_capacity);

/* Resume the recovered TACTCOM 0x8b47c post-input source after the complete
 * virtual-only cold X-32 keyboard/timer initializer. Stop at first-time
 * timer/sound service 0xe28e8, before installing a real OS timer. This
 * deliberately does not simulate the preceding TACTCOM file/options phase. */
int ef_decomp_probe_x32_tactcom(uint32_t bss_end, ef_decomp_x32_probe *probe,
                                char *reason, size_t reason_capacity);

/* Enter original source-C 0xe28e8/0xd6dc4 on first-time cold TACTCOM
 * startup. Observe the 0x15f751 guard write and stop before sound-system
 * service 0x101c54. No actual sound driver or timer is installed. */
int ef_decomp_probe_x32_tactcom_timer(uint32_t bss_end,
                                      ef_decomp_x32_probe *probe,
                                      char *reason, size_t reason_capacity);

/* Follow the no-AIL_DEBUG environment branch through 19 recovered default
 * AIL settings. Inertly record exact memory-lock requests and stop before
 * interrupt-sensitive runtime init 0x110fd4 (CLI), not a sound driver. */
int ef_decomp_probe_x32_tactcom_ail(uint32_t bss_end,
                                    ef_decomp_x32_probe *probe,
                                    char *reason, size_t reason_capacity);

/* Additional opt-in table initialization under a virtual-only IRQ-disabled
 * region. Record two more code/data locks, clear AIL timer tables, then stop
 * before the first live INT 21h AX=2502h vector query for IRQ 8. */
int ef_decomp_probe_x32_tactcom_ail_irq(uint32_t bss_end,
                                        ef_decomp_x32_probe *probe,
                                        char *reason, size_t reason_capacity);

/* Advance the opt-in IRQ table prefix using synthetic DOS AX=2502h/2503h
 * responses and an inert AX=2506h request. Stop before the timer wrapper
 * call at 0x1110ab. No interrupt vectors or PIT timers are actually set. */
int ef_decomp_probe_x32_tactcom_ail_vectors(uint32_t bss_end,
                                            ef_decomp_x32_probe *probe,
                                            char *reason, size_t reason_capacity);

/* Continue the original AIL timer registration, including its recovered
 * source-C nested lock/reprogram routines and three *inert* PIT write
 * requests. Restore virtual IRQ flags and stop at the next sound module
 * lock setup 0xd6df0. No host port IO or IRQ changes are performed. */
int ef_decomp_probe_x32_tactcom_ail_callback(uint32_t bss_end,
                                             ef_decomp_x32_probe *probe,
                                             char *reason, size_t reason_capacity);

/* In a separate opt-in continuation execute recovered 0xd6df0 and its
 * caller's two additional timer-service memory locks. Confirm the
 * original module cleanup registration; stop before 0x111365 allocates a
 * callback slot. All locks are inert and no audio/timer is activated. */
int ef_decomp_probe_x32_tactcom_ail_module(uint32_t bss_end,
                                           ef_decomp_x32_probe *probe,
                                           char *reason, size_t reason_capacity);

/* Continue past the original 0x111365 timer slot allocator using its
 * recovered source C. The free slot becomes state 1 with callback 0xe28c4;
 * stop before 0x1114f7 programs the interval. No hardware is touched. */
int ef_decomp_probe_x32_tactcom_ail_slot(uint32_t bss_end,
                                         ef_decomp_x32_probe *probe,
                                         char *reason, size_t reason_capacity);

/* Run recovered source C 0x1114f7 through the nested slot/period selector,
 * record the second three inert PIT requests, and stop before 0x11141f
 * promotes the newly configured timer slot to running state. */
int ef_decomp_probe_x32_tactcom_ail_rate(uint32_t bss_end,
                                         ef_decomp_x32_probe *probe,
                                         char *reason, size_t reason_capacity);

/* Promote the configured AIL timer slot 0 from state 1 to 2 using recovered
 * 0x11141f source C, return from the first TACTCOM service initializer and
 * stop at 0x8b4c9. PIT writes, locks and IRQs remain virtual/inert. */
int ef_decomp_probe_x32_tactcom_ail_start(uint32_t bss_end,
                                          ef_decomp_x32_probe *probe,
                                          char *reason, size_t reason_capacity);

/* Continue the cold-start mode-zero tail past 0x8b4c9: run recovered
 * no-device probe, remap the mode word, select tables and scale words,
 * then stop at TACTCOM return 0x8b52d. No hardware probe is bypassed. */
int ef_decomp_probe_x32_tactcom_ail_finish(uint32_t bss_end,
                                           ef_decomp_x32_probe *probe,
                                           char *reason, size_t reason_capacity);

/* First recovered game-owned startup call (0xe29a0), in isolation. The
 * subset of X-32 services required by this call is implemented in the host.
 * This does not initialize Watcom libc, game state or any video device. */
int ef_decomp_probe_arena(uint32_t bss_end, ef_decomp_arena_probe *probe,
                          char *reason, size_t reason_capacity);

/* Run recovered game main (0x8b274), its arena call and the first TACTCOM
 * memory diagnostic, using synthetic X-32 heap accounting.  The normal
 * path enters the 0x9cb20 archive/disk lookup callback and (when data_dir
 * is supplied) its recovered 0xb3b90 file reader. A missing file enters
 * its read-only logger adapter and stops at the 0xeb25a page switch; a
 * found file enters recovered 0x82cec options, samples a synthetic detached
 * joystick (0xd66c2), and executes the 0xe94ec text loader and 0xe93dc
 * line parser. Unrecognized setting syntax stops at token handler 0xe882c;
 * blank/comment-only or supported config enters ReadGenSeqs at 0x30214,
 * initializes its 40 slots and opens the Views resource through the bounded
 * plain-file portion of 0x9ccb8. An absent resource stops at the diagnostic
 * callback 0xea50c; a synthetic plain resource constructs the 0x9d114
 * stream context, reads text lines and tokens with 0x9d170/0x9d1e8/0x9d278,
 * initializes successive '#' records, copies bounded record names, dispatches
 * six first-line camera mode labels, and processes Name/Key/Location text
 * options, scalar damping/minimum-altitude values and RollLock before
 * reading three dword vectors, LookAtObj, LookAt/Dist word vectors, X/Y
 * clamps, two HUD coordinates, Insts and Cockpit. END validates coordinate
 * counts, computes mode-two angles and distance, then advances through
 * subsequent '#' records.
 * Unknown options stop at 0x310d8, invalid coordinate counts at 0x31116,
 * and successful EOF releases the stream and closes the file, then the
 * original caller 0x82cec continues into the 0x2ff44 sequence-list parser.
 * With supported plain resources both readers return, then Aid.c's
 * ReadAidData (0xf80) initializes 27/8 mapping bytes, 50 default objects,
 * eight 0x33-byte records and two 0x34-byte records. Its plain-file reader
 * parses both mapping tables and the ordinary and special association
 * groups. Missing aid2.dat stops at 0xea50c. A complete cold run reaches
 * the first keyboard request at 0x628 without pre-main initialization.
 * The 0x9d55d numeric converter
 * has a bounded ordinary-decimal host adapter; malformed input stops at
 * 0x9d55d. Oversized name/key strings stop at guarded copy sites. Non-record
 * input is skipped like the original. Packed resources and archive lookups remain
 * explicit boundaries. Without a directory the
 * legacy boundary remains at 0xb3b90. Low memory stops
 * at 0x8b417, and playvideo at 0x8b2d8.
 * Never executes any original x86 or the full game main loop. */
int ef_decomp_probe_main(uint32_t bss_end, uint32_t argc, uint32_t argv,
                         const char *data_dir,
                         ef_decomp_arena_probe *probe, uint32_t *stop_address,
                         char *reason, size_t reason_capacity);

/* Start with the recovered 0xe20 initializer, then run game main in the
 * same guest RAM. Selectors, vectors, traps and timers are virtual. */
int ef_decomp_probe_startup(uint32_t bss_end, uint32_t argc, uint32_t argv,
                         const char *data_dir,
                         ef_decomp_arena_probe *probe, uint32_t *stop_address,
                         char *reason, size_t reason_capacity);

/* Called after each frame the game presents to VGA memory (guest
 * 0xa0000); a front end shows the frame and paces real time here. */
void ef_decomp_set_present_hook(void (*hook)(void *), void *data);
uint64_t ef_decomp_virtual_time_us(void);
/* Fail the probe once this much virtual time has passed (0 = unlimited). */
void ef_decomp_set_virtual_time_budget(uint64_t us);
/* Called when the budget runs out instead of failing the probe; the
 * hook must not return (a front end reports and exits). */
void ef_decomp_set_time_limit_hook(void (*hook)(void *), void *data);
/* Called each time virtual time advances; a front end pumps its events
 * and paces real time here. */
void ef_decomp_set_tick_hook(void (*hook)(void *), void *data);
/* Queue one PC/XT set-1 scancode byte for the game's IRQ 1 handler. */
void ef_decomp_key_scan(uint8_t byte);
/* Skip intro animations/pictures until InitMainMenu (0x84b74) runs. */
void ef_decomp_set_skip_intro(int enabled);

/* Convert the current 320x200 mode 0x13 screen (guest 0xa0000 through the
 * virtual DAC) to RGB24. Returns 0 when no 256-colour mode is active. */
/* Largest capture: 640x480 RGB. */
#define EF_DECOMP_CAPTURE_MAX (640u * 480u * 3u)
int ef_decomp_capture_vga(uint8_t rgb[EF_DECOMP_CAPTURE_MAX], unsigned *width,
                          unsigned *height);
/* The DAC: 256 RGB triples of 6 bits per channel. */
const uint8_t *ef_decomp_vga_palette(void);

/* The native mixer runs on the game thread. Returns zero until the
 * driver has been installed. OUTPUT holds EF_AUDIO_SAMPLES values. */
void ef_decomp_enable_audio(int enabled);
int ef_decomp_audio_block(int16_t *output);

/* Four signed SDL axes and a pressed-button mask. NULL disconnects. */
void ef_decomp_set_joystick(const int16_t axes[4], uint8_t buttons);
/* Host input for the virtual INT 33h mouse (clamped to its range). */
void ef_decomp_set_mouse(int32_t x, int32_t y, uint32_t buttons);

/* Opt-in warm path: after the recovered TACTCOM no-device return, enter
 * the next recovered game-main call, install_exit_handler_ea470(1).
 * Stops before its first unbound channel-mode service at 0x10dc7f.
 * Requires a prepared synthetic no-device/timer-initialized memory state;
 * does not install an exit handler or modify a real channel. */
int ef_decomp_probe_main_exit_handler(uint32_t bss_end, uint32_t argc,
                                      uint32_t argv, const char *data_dir,
                                      ef_decomp_arena_probe *probe,
                                      uint32_t *stop_address,
                                      char *reason, size_t reason_capacity);

/* Resume the same synthetic warm path one source-C function further:
 * set_channel_mode_10dc7f(2, 0x10dc40) writes the original mode-change
 * callback pointer, then stops before channel-2's 0x11d24e tail helper.
 * No channel slot or actual runtime hook is changed. */
int ef_decomp_probe_main_channel(uint32_t bss_end, uint32_t argc,
                                 uint32_t argv, const char *data_dir,
                                 ef_decomp_arena_probe *probe,
                                 uint32_t *stop_address,
                                 char *reason, size_t reason_capacity);

/* Lockstep replay: load the 64 MiB guest RAM snapshot RAM_PATH, call the
 * native C for ADDRESS with the Watcom register arguments REGISTERS (EAX,
 * EDX, EBX, ECX) and write the resulting guest RAM to OUT_PATH. DATA_DIR,
 * when given, serves the game's file reads. Stores EAX in RESULT, or the
 * boundary address the call stopped at in STOP (0 when it returned).
 * Returns 0 when the call returned or stopped, -1 on setup errors and when
 * no native C is linked for ADDRESS. */
int ef_decomp_replay_call(uint32_t address, const uint32_t registers[4],
                          const char *ram_path, const char *out_path,
                          const char *data_dir, uint32_t *result, uint32_t *stop);

#endif
