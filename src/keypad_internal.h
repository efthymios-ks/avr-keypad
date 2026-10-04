#ifndef KEYPAD_INTERNAL_H
#define KEYPAD_INTERNAL_H

// Internal API for keypad. Not for application code — subject to change
// without notice. Included only by src/keypad.c and tests/test_keypad.c.

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

// Look up a key in the configured keymap. Returns KEYPAD_KEY_NONE when row or
// col is outside KEYPAD_ROWS x KEYPAD_COLS.
char keypad_decode(uint8_t row, uint8_t col);

// Feed a single sampled key into the debounce state machine. Replaces the
// internal call to keypad_scan() in keypad_tick(), so tests can drive the
// debouncer without the pin hardware.
void keypad_tick_sampled(char sampled_key);

#ifdef __cplusplus
}
#endif

#endif
