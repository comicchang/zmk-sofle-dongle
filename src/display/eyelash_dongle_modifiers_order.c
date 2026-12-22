/*
 * SPDX-License-Identifier: MIT
 *
 * Reorder dongle_display Mac modifier icons from default (Ctrl Opt Cmd Shift)
 * to Shift Ctrl Opt Cmd (⇧ ⌃ ⌥ ⌘) before zmk_display_init() runs in main().
 */

#include <zephyr/init.h>

struct modifier_symbol;

extern struct modifier_symbol ms_shift;
extern struct modifier_symbol ms_control;
extern struct modifier_symbol ms_opt;
extern struct modifier_symbol ms_cmd;
extern struct modifier_symbol *modifier_symbols[4];

static int eyelash_dongle_modifiers_order_init(void) {
    modifier_symbols[0] = &ms_shift;
    modifier_symbols[1] = &ms_control;
    modifier_symbols[2] = &ms_opt;
    modifier_symbols[3] = &ms_cmd;
    return 0;
}

SYS_INIT(eyelash_dongle_modifiers_order_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
