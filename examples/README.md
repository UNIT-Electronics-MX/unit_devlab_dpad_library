# DevLab_DPad examples

| Example | Purpose |
|---|---|
| `dpad/basic` | Print the four buttons every 200 ms; finds the module again if its address changes. |
| `dpad/readButtons` | Print the state of S1..S4 whenever it changes. |
| `dpad/buttonEvents` | Print one "pressed" / "released" event per button edge. |
| `dpad/individualControls` | Use S1..S4 as four independent controls (`if` blocks). |
| `dpad/combinedControls` | Use each exact combination of buttons as one control (`switch`). |
| `i2c/findModule` | Find the modules on the bus and reconnect if the address changes. |
| `i2c/changeAddress` | Serial commands `scan`, `use <hex>`, `change <hex>`, `reset`, `read`, `info`. |
| `digital/resetPin` | Reset the module from a digital pin wired to its RST pin. Type `r` in Serial. |
| `advanced/multiDPad` | Several D-Pad modules at once; every new module gets the next free address from `0x40`. |

All examples verify Device ID `0x0107` before sending any command. On
RP2040/RP2350 they use `Wire`, on GPIO24/25 (Pulsar) or GPIO12/13.

## Wiring (`Wire`)

| Master | SDA | SCL | RST pin of `digital/resetPin` |
|---|---|---|---|
| Pulsar RP2350A | GPIO24 | GPIO25 | D3 (GPIO16) |
| Other RP2040 / RP2350 | GPIO12 | GPIO13 | GPIO16 |
| ESP32 | GPIO6 | GPIO7 | GPIO4 |
| STM32 | board default `SDA` | board default `SCL` | PB0 |
| AVR (Uno, Nano, Mega, Leonardo) | fixed by the board | fixed by the board | D3 |

On AVR the examples use 100 kHz (400 kHz fails through the level shifter of the
UNO); on the others, 400 kHz. Connect the master's GND to the module's GND and
use Serial at 115200 baud.

The RST pin is optional: connect it only for `digital/resetPin`. The module
resets when RST goes **low**; a high pulse does nothing. Every example defines
`RST_PIN` in its board block and sets it as `INPUT` in `setup()`, so the wire can
stay connected while you run any of them. Do the same in your own sketches: an
unconfigured RP2040/RP2350 pin reads low at start and keeps the module in reset.
