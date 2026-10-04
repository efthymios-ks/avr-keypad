#include "keypad.h"
#include "keypad_config.h"
#include "keypad_internal.h"
#include "io_macros.h"

#include <avr/pgmspace.h>
#include <util/delay.h>

// Default character map lives in flash. Users override KEYPAD_KEYMAP in
// keypad_config.h; this file always stores a full 4x4 and bounds-checks on
// lookup so the active KEYPAD_ROWS x KEYPAD_COLS submatrix is what gets used.
static const char keypad_keymap[4][4] PROGMEM = KEYPAD_KEYMAP;

// Debounce state. Shared between keypad_tick() (ISR context) and the
// get/is_pressed/wait_release accessors (main-loop context), so volatile is
// required for correctness even though the plan asks us to drop volatile on
// LOCAL variables. On AVR an 8-bit read is atomic, so no critical section
// is needed around the single-byte accesses.
static volatile char keypad_candidate_key = KEYPAD_KEY_NONE;
static volatile uint8_t keypad_candidate_count = 0;
static volatile char keypad_stable_key = KEYPAD_KEY_NONE;

// Row and column pin accessors. Keeping these as macros that expand IO_* keeps
// the generated code single-instruction when the pin tokens are compile-time
// constants.
static inline void row_idle(uint8_t row)
{
    // Idle = input with pull-up enabled.
    switch (row) {
        case 0:
            IO_MODE(KEYPAD_PIN_R0, IO_INPUT);
            IO_WRITE(KEYPAD_PIN_R0, IO_HIGH);
            break;
#if (KEYPAD_ROWS >= 2)
        case 1:
            IO_MODE(KEYPAD_PIN_R1, IO_INPUT);
            IO_WRITE(KEYPAD_PIN_R1, IO_HIGH);
            break;
#endif
#if (KEYPAD_ROWS >= 3)
        case 2:
            IO_MODE(KEYPAD_PIN_R2, IO_INPUT);
            IO_WRITE(KEYPAD_PIN_R2, IO_HIGH);
            break;
#endif
#if (KEYPAD_ROWS >= 4)
        case 3:
            IO_MODE(KEYPAD_PIN_R3, IO_INPUT);
            IO_WRITE(KEYPAD_PIN_R3, IO_HIGH);
            break;
#endif
        default:
            break;
    }
}

static inline void row_drive_low(uint8_t row)
{
    // Drive this row's pin low to pull the row rail down.
    switch (row) {
        case 0:
            IO_WRITE(KEYPAD_PIN_R0, IO_LOW);
            IO_MODE(KEYPAD_PIN_R0, IO_OUTPUT);
            break;
#if (KEYPAD_ROWS >= 2)
        case 1:
            IO_WRITE(KEYPAD_PIN_R1, IO_LOW);
            IO_MODE(KEYPAD_PIN_R1, IO_OUTPUT);
            break;
#endif
#if (KEYPAD_ROWS >= 3)
        case 2:
            IO_WRITE(KEYPAD_PIN_R2, IO_LOW);
            IO_MODE(KEYPAD_PIN_R2, IO_OUTPUT);
            break;
#endif
#if (KEYPAD_ROWS >= 4)
        case 3:
            IO_WRITE(KEYPAD_PIN_R3, IO_LOW);
            IO_MODE(KEYPAD_PIN_R3, IO_OUTPUT);
            break;
#endif
        default:
            break;
    }
}

static inline bool col_is_low(uint8_t col)
{
    switch (col) {
        case 0:  return !IO_READ(KEYPAD_PIN_C0);
#if (KEYPAD_COLS >= 2)
        case 1:  return !IO_READ(KEYPAD_PIN_C1);
#endif
#if (KEYPAD_COLS >= 3)
        case 2:  return !IO_READ(KEYPAD_PIN_C2);
#endif
#if (KEYPAD_COLS >= 4)
        case 3:  return !IO_READ(KEYPAD_PIN_C3);
#endif
        default: return false;
    }
}

static inline void col_init(void)
{
    // Columns are inputs with pull-ups. Idle reads high; pressed row pulls low.
    IO_MODE(KEYPAD_PIN_C0, IO_INPUT);
    IO_WRITE(KEYPAD_PIN_C0, IO_HIGH);
#if (KEYPAD_COLS >= 2)
    IO_MODE(KEYPAD_PIN_C1, IO_INPUT);
    IO_WRITE(KEYPAD_PIN_C1, IO_HIGH);
#endif
#if (KEYPAD_COLS >= 3)
    IO_MODE(KEYPAD_PIN_C2, IO_INPUT);
    IO_WRITE(KEYPAD_PIN_C2, IO_HIGH);
#endif
#if (KEYPAD_COLS >= 4)
    IO_MODE(KEYPAD_PIN_C3, IO_INPUT);
    IO_WRITE(KEYPAD_PIN_C3, IO_HIGH);
#endif
}

static inline void rows_init(void)
{
    for (uint8_t r = 0; r < KEYPAD_ROWS; r++) {
        row_idle(r);
    }
}

void keypad_init(void)
{
    rows_init();
    col_init();
    keypad_candidate_key = KEYPAD_KEY_NONE;
    keypad_candidate_count = 0;
    keypad_stable_key = KEYPAD_KEY_NONE;
}

char keypad_decode(uint8_t row, uint8_t col)
{
    if (row >= KEYPAD_ROWS || col >= KEYPAD_COLS) {
        return KEYPAD_KEY_NONE;
    }
    return (char)pgm_read_byte(&keypad_keymap[row][col]);
}

char keypad_scan(void)
{
    char found = KEYPAD_KEY_NONE;

    for (uint8_t r = 0; r < KEYPAD_ROWS; r++) {
        row_drive_low(r);
        _delay_us(KEYPAD_SETTLE_US);

        for (uint8_t c = 0; c < KEYPAD_COLS; c++) {
            if (col_is_low(c)) {
                found = keypad_decode(r, c);
                break;
            }
        }

        row_idle(r);

        if (found != KEYPAD_KEY_NONE) {
            break;
        }
    }

    return found;
}

void keypad_tick_sampled(char sampled_key)
{
    if (sampled_key == keypad_candidate_key) {
        if (keypad_candidate_count < 0xFF) {
            keypad_candidate_count++;
        }
    } else {
        keypad_candidate_key = sampled_key;
        keypad_candidate_count = 1;
    }

    if (keypad_candidate_count >= KEYPAD_DEBOUNCE_TICKS) {
        keypad_stable_key = keypad_candidate_key;
    }
}

void keypad_tick(void)
{
    keypad_tick_sampled(keypad_scan());
}

char keypad_get_key(void)
{
    return keypad_stable_key;
}

bool keypad_is_pressed(void)
{
    return keypad_stable_key != KEYPAD_KEY_NONE;
}

void keypad_wait_release(void)
{
    while (keypad_stable_key != KEYPAD_KEY_NONE) {
        // Spin; keypad_tick() running in a timer ISR will clear it.
    }
}
