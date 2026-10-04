#ifndef KEYPAD_H
#define KEYPAD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

// Returned by keypad_scan() and keypad_get_key() when no key is pressed.
// Equal to '\0' so you can treat the return value as a C-string character.
#define KEYPAD_KEY_NONE ((char)0)

// Configure the keypad pins as idle (rows input with pull-up, columns input
// with pull-up). Call once from main() after reset.
void keypad_init(void);

// Perform a single raw scan of the matrix and return the pressed key, or
// KEYPAD_KEY_NONE. No debounce. Do not call this while keypad_tick() runs in
// an ISR: both reconfigure the pins and will race.
char keypad_scan(void);

// Debounce sampler. Call from a periodic timer ISR (5-10 ms recommended).
// Internally runs keypad_scan() once and updates the stable-key state.
void keypad_tick(void);

// Return the current debounced key, or KEYPAD_KEY_NONE if none has been held
// for KEYPAD_DEBOUNCE_TICKS consecutive calls to keypad_tick().
char keypad_get_key(void);

// True if any key is currently debounced-pressed.
bool keypad_is_pressed(void);

// Block until the current debounced key is released (keypad_get_key() returns
// KEYPAD_KEY_NONE). Requires keypad_tick() to keep running, so interrupts must
// be enabled.
void keypad_wait_release(void);

#ifdef __cplusplus
}
#endif

#endif
