# avr-keypad

Matrix keypad driver for AVR microcontrollers.

[![ci](https://github.com/efthymios-ks/avr-keypad/actions/workflows/ci.yml/badge.svg)](https://github.com/efthymios-ks/avr-keypad/actions/workflows/ci.yml)

## Features

- 1-4 rows and 1-4 columns, any combination.
- Row and column pins are freely assignable; defaults match the ATmega328P DIP-28 pinout.
- Debounce by a counter in a periodic timer tick, 2 bytes of RAM total.
- Raw single-shot scan available for applications that debounce elsewhere.
- Keys returned as plain `char` (`'0'..'9'`, `'A'..'F'`, or `KEYPAD_KEY_NONE`).
- Builds clean at `-Wall -Wextra -Werror` on both `-Os` and `-O0`.
- Host-side Unity tests with fake AVR registers.

## Supported MCUs and toolchain

Verified on ATmega328P (default, DIP-28) and ATmega32.  
Any AVR with `PORTx`/`DDRx`/`PINx` registers will work for the driver;  
the demo also needs USART0 (328P) or USART (ATmega32) and Timer0 CTC.  
Toolchain: avr-gcc with `-std=gnu99`.

## Wiring (default demo, 4x4 keypad, ATmega328P DIP-28)

| Signal | Keypad pin | AVR pin | DIP-28 | Config                        | Description               |
|--------|------------|---------|--------|-------------------------------|---------------------------|
| ROW0   | 1          | PD4     | 6      | `#define KEYPAD_PIN_R0 D, 4`  | Driven low during scan    |
| ROW1   | 2          | PD5     | 11     | `#define KEYPAD_PIN_R1 D, 5`  | Driven low during scan    |
| ROW2   | 3          | PD6     | 12     | `#define KEYPAD_PIN_R2 D, 6`  | Driven low during scan    |
| ROW3   | 4          | PD7     | 13     | `#define KEYPAD_PIN_R3 D, 7`  | Driven low during scan    |
| COL0   | 5          | PB0     | 14     | `#define KEYPAD_PIN_C0 B, 0`  | Input with pull-up        |
| COL1   | 6          | PB1     | 15     | `#define KEYPAD_PIN_C1 B, 1`  | Input with pull-up        |
| COL2   | 7          | PB2     | 16     | `#define KEYPAD_PIN_C2 B, 2`  | Input with pull-up        |
| COL3   | 8          | PB3     | 17     | `#define KEYPAD_PIN_C3 B, 3`  | Input with pull-up        |
| UART TX| —          | PD1     | 3      | demo-only                     | To USB-serial RX at 9600  |
| GND    | —          | GND     | 8, 22  | —                             | Shared with the serial adapter |

Default keymap:

```
[1] [2] [3] [A]
[4] [5] [6] [B]
[7] [8] [9] [C]
[E] [0] [F] [D]
```

Override `KEYPAD_KEYMAP` in `keypad_config.h` (or on the compile line) for any other layout.

## Quick start

```c
#include <avr/interrupt.h>
#include "keypad.h"

ISR(TIMER0_COMPA_vect)
{
    // Sample the matrix on every timer tick.
    keypad_tick();
}

int main(void)
{
    keypad_init();
    // Configure Timer0 CTC for ~5 ms and enable OCIE0A here.
    sei();

    while (1) {
        char key = keypad_get_key();
        if (key != KEYPAD_KEY_NONE) {
            // Act on the pressed key.
            keypad_wait_release();
        }
    }
}
```

See [`examples/demo.c`](examples/demo.c) for a complete working program that prints each new keypress over UART.

## API

### Key constants

- `#define KEYPAD_KEY_NONE ((char)0)`
- Does: sentinel value returned when no key is pressed.
- Notes: equals `'\0'`, so the return value is safe to treat as a one-character C string.

### keypad_init
- `void keypad_init(void)`
- Does: configures the keypad pins to the idle state (rows input with pull-up, columns input with pull-up).
- Notes: call once from `main()` after reset.

### keypad_scan
- `char keypad_scan(void)`
- Does: performs a single raw scan of the matrix with no debounce.
- Returns: the pressed key, or `KEYPAD_KEY_NONE` when nothing is held.
- Notes: do not call while `keypad_tick()` runs in an ISR — both reconfigure the pins and will race.

### keypad_tick
- `void keypad_tick(void)`
- Does: runs one debounce sample by calling `keypad_scan()` and updating the stable-key state.
- Notes: call from a periodic timer ISR, 5-10 ms recommended.

### keypad_get_key
- `char keypad_get_key(void)`
- Does: returns the current debounced key.
- Returns: the key held for `KEYPAD_DEBOUNCE_TICKS` consecutive ticks, or `KEYPAD_KEY_NONE`.

### keypad_is_pressed
- `bool keypad_is_pressed(void)`
- Does: reports whether any key is currently debounced-pressed.
- Returns: `true` when a key is held, `false` otherwise.

### keypad_wait_release
- `void keypad_wait_release(void)`
- Does: blocks until `keypad_get_key()` returns `KEYPAD_KEY_NONE`.
- Notes: requires `keypad_tick()` to keep running, so interrupts must stay enabled.

## Configuration

### KEYPAD_ROWS
- `#define KEYPAD_ROWS 4`
- Does: number of active rows, 1-4.

### KEYPAD_COLS
- `#define KEYPAD_COLS 4`
- Does: number of active columns, 1-4.

### KEYPAD_PIN_R0 .. KEYPAD_PIN_R3
- `#define KEYPAD_PIN_R0 D, 4` (defaults `D,4`..`D,7`)
- Does: row pin assignments as `(PORT_LETTER, BIT)` tokens compatible with `io_macros.h`.

### KEYPAD_PIN_C0 .. KEYPAD_PIN_C3
- `#define KEYPAD_PIN_C0 B, 0` (defaults `B,0`..`B,3`)
- Does: column pin assignments.

### KEYPAD_SETTLE_US
- `#define KEYPAD_SETTLE_US 5`
- Does: microseconds to wait between driving a row low and sampling the columns.
- Notes: lets internal pull-ups settle before the read.

### KEYPAD_DEBOUNCE_TICKS
- `#define KEYPAD_DEBOUNCE_TICKS 3`
- Does: consecutive matching samples required before `keypad_get_key()` reports a key.

### KEYPAD_KEYMAP
- `#define KEYPAD_KEYMAP { { '1','2','3','A' }, ... }`
- Does: row-major character map returned by the driver.
- Notes: entries outside `KEYPAD_ROWS x KEYPAD_COLS` are ignored.

### KEYPAD_FAST_PATH
- `#define KEYPAD_FAST_PATH 0`
- Does: opt-in single-port scan optimization when every row and column pin lives on the same AVR port.
- Notes: enable with `-DKEYPAD_FAST_PATH=1` only after confirming the wiring.

## Memory usage

`Build.ps1` writes the measured size to `build/size.txt`;  
Before/after comparison on ATmega32 (v1's historical target).

| Build | Flash / RAM |
|-------|------------:|
| v1 (ATmega32, -Os) | 804 B / 11 B |
| v2 (ATmega32, -Os) | 696 B / 3 B |

## Build, test, simulate

```powershell
.\Build.ps1
.\Build.ps1 -AllMcus -DebugBuild
.\Build.ps1 -Test
.\Simulate.ps1
.\Simulate.ps1 -NoLaunch
```

`Build.ps1` installs the AVR toolchain (and host gcc for `-Test`) into a per-user cache on first run,  
with no admin and no system-wide `PATH` changes.  
Add `-RemoveTools` to uninstall only what the script installed;  
pass `-NoInstall` to fail loudly instead of downloading.

## Limitations

- Scan function (`keypad_scan`) and tick function (`keypad_tick`) share pin configuration; do not call `keypad_scan` from main while `keypad_tick` runs in an ISR.
- `KEYPAD_FAST_PATH` requires every row and column pin to live on the same AVR port.
- Keys are returned as `char`, so multi-key chords are not reported.

## Changelog and license

See [CHANGELOG.md](CHANGELOG.md).  
MIT — see [LICENSE](LICENSE).
