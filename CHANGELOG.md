# Changelog

## v2.0.0 — 2026-10-04

Complete rewrite.  
All public symbols are renamed — this release is a hard break with v1.  
Portfolio project, no backward-compatibility shims.  
See the migration plan §3.5 for the full rename table.

### Renames

| v1                                                                 | v2                                                        |
|--------------------------------------------------------------------|-----------------------------------------------------------|
| `KP_Setup()`                                                       | `keypad_init()`                                           |
| `KP_GetKey()`                                                      | `keypad_scan()` (raw, no debounce)                        |
| `KP_ISR()`                                                         | `keypad_tick()`                                           |
| `KP_GetKeyISR()`                                                   | `keypad_get_key()`                                        |
| `KP_KeyPressedISR()`                                               | `keypad_is_pressed()`                                     |
| `KP_WaitReleaseISR()`                                              | `keypad_wait_release()`                                   |
| `KP_KeyPressed()`, `KP_WaitRelease()`                              | removed — use `keypad_scan()` directly if you want raw    |
| `enum KeypadKey_t` (`Key_0`..`Key_F`, `Key_None`, `Key_Pressed`)   | plain `char`; sentinel `KEYPAD_KEY_NONE` (= `'\0'`)       |
| `Keypad_Size 44`                                                   | `KEYPAD_ROWS 4`, `KEYPAD_COLS 4`                          |
| `Keypad_R0`..`Keypad_C3`                                           | `KEYPAD_PIN_R0`..`KEYPAD_PIN_C3`                          |
| `Keypad_ISR_Max`                                                   | `KEYPAD_DEBOUNCE_TICKS`                                   |

### Fixes

- Scan now continues to the next row if driving a row low does not pull any column low.  
  The v1 code returned the key at column 0 for a row that saw a contact bounce but no actual column reading,  
  producing phantom `'1'`/`'4'`/`'7'`/`'E'` keys.
- Added a configurable `KEYPAD_SETTLE_US` (default 5 us) delay between driving a row and sampling the columns,  
  so the internal pull-ups have time to settle.
- `keypad_scan()` and `keypad_tick()` now share one scan function;  
  the v1 pair `KP_GetKey()` + `KP_ISR()` both reconfigured pins and corrupted each other when main called one while the other ran in a timer ISR.  
  The new header documents "do not call `keypad_scan()` while `keypad_tick()` runs".
- Fixed the default keymap comment showing `[E]` where the map actually used `D` in the bottom-right.

### Optimizations

- Debounce state collapsed from an N-byte ring buffer (default 10) to a 2-byte "last sample + stable counter" pair,  
  O(1) per tick instead of O(N).
- Dropped `volatile` from all local variables; kept only on the three ISR-shared globals where correctness requires it.

### Project changes

- Repo renamed `AVR-Keypad` → `avr-keypad`.
- Restructured to `src/ examples/ tests/ sim/ docs/ scripts/`.
- Added `Build.ps1`, `Simulate.ps1`, `scripts/Common.psm1` for Windows + Linux build/test automation.
- Added host-side Unity-style unit tests under `tests/` with fake AVR registers.
- Added GitHub Actions CI running the matrix build + tests on Ubuntu.
- Added README template (features, wiring table, quick start, API table, memory usage, build steps).
- Images moved to `docs/images/`, Proteus projects to `docs/proteus/`, all with lowercase filenames.

## v1 — initial release

Original `KP_*` API with the `KeypadKey_t` enum and the 10-slot ISR ring buffer.
