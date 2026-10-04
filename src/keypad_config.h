#ifndef KEYPAD_CONFIG_H
#define KEYPAD_CONFIG_H

// Compile-time configuration for the keypad driver. Override any symbol by
// defining it before including this header (or passing -D on the compiler
// command line).

#ifndef KEYPAD_ROWS
#define KEYPAD_ROWS 4
#endif

#ifndef KEYPAD_COLS
#define KEYPAD_COLS 4
#endif

// Row pins. Each pin is a (PORT_LETTER, BIT) token, same format as io_macros.h.
// Defaults: ATmega328P DIP-28, rows on PD4..PD7.
#ifndef KEYPAD_PIN_R0
#define KEYPAD_PIN_R0 D, 4
#endif

#ifndef KEYPAD_PIN_R1
#define KEYPAD_PIN_R1 D, 5
#endif

#ifndef KEYPAD_PIN_R2
#define KEYPAD_PIN_R2 D, 6
#endif

#ifndef KEYPAD_PIN_R3
#define KEYPAD_PIN_R3 D, 7
#endif

// Column pins. Defaults: columns on PB0..PB3.
#ifndef KEYPAD_PIN_C0
#define KEYPAD_PIN_C0 B, 0
#endif

#ifndef KEYPAD_PIN_C1
#define KEYPAD_PIN_C1 B, 1
#endif

#ifndef KEYPAD_PIN_C2
#define KEYPAD_PIN_C2 B, 2
#endif

#ifndef KEYPAD_PIN_C3
#define KEYPAD_PIN_C3 B, 3
#endif

// Microseconds to wait between driving a row low and sampling the columns.
// Lets internal pull-ups settle before we read.
#ifndef KEYPAD_SETTLE_US
#define KEYPAD_SETTLE_US 5
#endif

// Debounce: a key must read the same value for this many consecutive ticks
// before keypad_get_key() reports it.
#ifndef KEYPAD_DEBOUNCE_TICKS
#define KEYPAD_DEBOUNCE_TICKS 3
#endif

// Default character map, row-major. Override by defining KEYPAD_KEYMAP before
// including this header. Entries outside KEYPAD_ROWS x KEYPAD_COLS are ignored.
#ifndef KEYPAD_KEYMAP
#define KEYPAD_KEYMAP { \
    { '1', '2', '3', 'A' }, \
    { '4', '5', '6', 'B' }, \
    { '7', '8', '9', 'C' }, \
    { 'E', '0', 'F', 'D' }  \
}
#endif

// Opt-in fast path: when every row and column pin lives on the same AVR port,
// scan it as a single byte instead of pin-by-pin. Default off; enable with
// -DKEYPAD_FAST_PATH=1 after confirming your wiring.
#ifndef KEYPAD_FAST_PATH
#define KEYPAD_FAST_PATH 0
#endif

#if (KEYPAD_ROWS < 1) || (KEYPAD_ROWS > 4) || (KEYPAD_COLS < 1) || (KEYPAD_COLS > 4)
#error "KEYPAD_ROWS and KEYPAD_COLS must be in 1..4"
#endif

#endif
