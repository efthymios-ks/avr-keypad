# sim/

SimulIDE circuit for the keypad demo.

## Setup (one-time, Windows)

1. Run `.\Build.ps1 -Mcu atmega328p -OutDir build/sim` from the repo root.
2. Open SimulIDE and build the circuit:
   - MCU: ATmega328P at 8 MHz.
   - 4x4 matrix keypad.
     - Rows (keypad pins 1-4) to PD4..PD7.
     - Columns (keypad pins 5-8) to PB0..PB3.
   - Serial terminal connected to PD1 (TXD) at 9600 8N1.
3. Load the firmware: right-click the MCU, *Load firmware*, pick `build/sim/demo.hex`.
4. Save the circuit as `demo.sim1` here.

After that, `.\Simulate.ps1` builds and opens the circuit automatically.

## Expected behavior

Each new keypress prints the matching character to the serial terminal
followed by `\r\n`. Holding a key emits exactly one line.
