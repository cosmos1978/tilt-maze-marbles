# Tilt Maze Marbles

A physics arcade game that lives in your hands: tilt the case to roll marbles
across a 240×240 round display, shake it to start a new round. Built around a
WEMOS LOLIN32 Lite (ESP32), a GC9A01 round SPI display and an ADXL345
accelerometer, in a snap-fit 3D-printed case. Firmware updates travel
wirelessly over an open WiFi access point — no USB cable needed after the
first flash.

- **Tilt physics** — marbles, pegs, mazes and holes all respond to gravity
  read from the ADXL345.
- **Four game modes** — classic marble-herding, a random maze, sumo ring-out,
  and Rush: a timed run around "The Wheel" (below).
- **Shake to reset** — any shake starts a new round with a random mode.
- **OTA updates** — a long screen-down shake opens the `marbles-ota` access
  point; upload the new firmware from any browser. Dual-slot layout, so a
  failed update can never brick the board. *(Verified working end-to-end on
  2026-12-09.)*
- **Printable case** — OpenSCAD source and exported mesh included.

## How to play

Gravity follows the tilt of the case. The screen is rotated 90° clockwise to
match the printed case (tilt the case down → marbles roll toward the bottom
of the screen); if it ever feels wrong, press `3` / `1` in the serial monitor
to flip the rotation live.

The round the board boots into is always **classic**. Every **shake** (in any
orientation) starts a new round with a random mode:

| Mode | Chance | Goal |
|------|--------|------|
| **Classic** | ~30% | Herd the field of marbles into the hole. Win when all are gone. `+` / `-` change the marble count. |
| **Maze** | ~25% | A single marble and a randomly generated maze that fills the round screen. Guide the marble to the exit hole with the green rim. |
| **Sumo** | ~25% | You are the big white ball in the middle (immune to holes). Five enemy marbles sit near the centre, six red sink-holes around the rim. The enemies are **not** affected by tilting — only your ball moves with gravity — so you must shove every enemy into a hole. Win when all enemies are sunk. |
| **Rush** | ~20% | A timed solo run around "The Wheel" (rules below). Reach the green goal at the centre as fast as you can; every sink-hole costs a 3-second penalty. Your best time is saved to flash. |

Three of the four modes:

| Classic | Maze | Sumo |
|:---:|:---:|:---:|
| <img src="classic.jpg" width="240" alt="Classic mode"> | <img src="maze.jpg" width="240" alt="Maze mode"> | <img src="sumo.jpg" width="240" alt="Sumo mode"> |

**Rush — "The Wheel"** is the odd one out: a *timed run*, not a
last-marble-alive fight. Your ball starts near the rim, outside the outermost
bead ring. Three bead-chain rings stand between you and the green goal hole at
the centre — radii 88, 60 and 32 px — each with a single 26 px gap (staggered
at 90°, 210° and 330°). Red sink-holes scattered around the rings drop you
back at your last checkpoint and add a **3-second penalty** to the clock; a
checkpoint is claimed each time you pass a ring. The cyan gems are pure
decoration — they score nothing. The clock starts when the round begins and
stops when the ball drops into the goal, penalties included. Your best time is
persisted in flash (NVS); beat it and the banner says **NEW BEST!**. Shake
during the banner to retry immediately, or send `h` over serial to start a
Rush round at any time.

### Serial commands (115200 baud)

| Key | Action |
|-----|--------|
| `r` | Reset / new round (random mode roll) |
| `m` / `s` / `u` | Force maze / classic / sumo next round |
| `h` | Start a Rush round ("The Wheel") |
| `c` | Cycle colour palette |
| `+` / `-` | More / fewer marbles (classic) |
| `1` / `3` / `0` | Screen rotation: 90° CW / 90° CCW / portrait (live, no reflash) |
| `o` | Enter OTA mode (same as the long screen-down shake) |
| `x` | Cancel OTA mode |

## Hardware

| Part | Notes |
|------|-------|
| WEMOS LOLIN32 Lite | ESP32-D0WDQ6, 4 MB flash, USB-C |
| 1.28" GC9A01 breakout | 240×240 round SPI TFT (jxl V1.1 PCB). Tie the BLK/backlight pin to 3V3 or the panel stays dark |
| GY-291 ADXL345 | I²C accelerometer at address 0x53 |
| SS12D10 slide switch | Modelled into the case design |
| 350 mAh Li-ion cell + switch | Repurposed from a disposable vape; wired per *Power* below |
| 3D-printed case | `marbles.scad` (OpenSCAD source) + `roundscreen_case.3mf` (mesh) |

### Wiring (verified on hardware)

**GC9A01 round TFT**

| Pin | ESP32 |
|-----|-------|
| VCC | 3V3 |
| GND | GND |
| SCLK | GPIO18 |
| MOSI | GPIO23 |
| CS | GPIO5 |
| DC | GPIO2 |
| RST | GPIO4 |
| BLK (backlight) | 3V3 |

**ADXL345**

| Pin | ESP32 |
|-----|-------|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO13 |
| SCL | GPIO22 |
| CS | 3V3 (selects I²C mode) |
| SDO | GND (address 0x53) |

> Never use GPIO2 for anything else — it is the display's DC line.

### Power

A small 350 mAh lithium-ion cell repurposed from a disposable vape powers the
board. Its positive lead passes through a small switch button wired in series,
then to one pin of the LOLIN32 Lite's battery connector; the cell's negative
lead goes to the connector's other pin.

## Getting started

### 1. Flash the firmware over USB

Two options, both documented in detail in [flash/README.txt](flash/README.txt):

- **Option A (single file):** write
  `flash/tilt_marbles_esp32_FULL_4MB_write_at_0x00000.bin` at address `0x00000`.
- **Option B (individual files):** bootloader @ `0x1000`, partition table @
  `0x8000`, boot_app0 @ `0xE000`, app @ `0x10000`.

Flash settings: **DIO / 80 MHz / 4 MB**. With esptool use **115200 baud**
(921600 fails on this board):

```
esptool --port COM4 --baud 115200 write_flash --flash-mode dio --flash-freq 80m --flash-size 4MB 0x1000 flash\bootloader_write_at_0x001000.bin 0x8000 flash\partitions_write_at_0x008000.bin 0xE000 flash\boot_app0_write_at_0x00E000.bin 0x10000 flash\app_write_at_0x010000.bin
```

### 2. Power on and play

Power-cycle the board **lying flat, screen up** — that calibrates the
"screen-down" direction used by the OTA shake gesture. The boot round
(classic) should appear; tilt to play, shake for a new round — classic, maze,
sumo or rush. Rush rounds open with the previous best time and a 5-second
countdown before the clock starts; shake during the Rush result banner to
retry immediately.

### 3. Update wirelessly (OTA)

1. Trigger OTA mode: hold the board **screen-down** and shake hard (about 3×
   a normal shake) — or send `o` over serial.
2. Connect to the open WiFi access point **`marbles-ota`**.
3. Browse to **http://192.168.4.1** and upload the app image
   (`flash/app_write_at_0x010000.bin`, or the identical
   `tilt_marbles_esp32-latest.bin` — any filename works).
4. The board reboots into the new firmware.

Notes:

- The upload lands in the **inactive** OTA slot and the boot slot flips on
  success; a failed update falls back to the intact slot, so the board never
  bricks mid-upload.
- App images must stay under **1.25 MB** (the OTA partition size).
- **Never** upload the 4 MB merged/full image over OTA — it is rejected.
- Cancel with `x` over serial, or wait 5 minutes for auto-cancel. The WiFi
  radio is powered off whenever OTA mode is not active.

## Repository layout

| Path | Contents |
|------|----------|
| `tilt_marbles_esp32/tilt_marbles_esp32.ino` | Firmware source (the live sketch) |
| `tilt_marbles_esp32/tft_espi_User_Setup.h` | Reference copy of the TFT_eSPI panel/pin configuration (see *Building from source*) |
| `tilt_marbles_esp32/bootloader.bin` | Copy of the verified bootloader (identical to `flash/bootloader_write_at_0x001000.bin`) |
| `MARBLE_RUSH.md` | Design spec for the Rush mode ("The Wheel") — implemented in the current build |
| `flash/` | Prebuilt flash images and the full flashing guide ([README.txt](flash/README.txt)) |
| `tilt_marbles_esp32-latest.bin` | Convenience copy of the current app image, handy for OTA uploads |
| `marbles.scad` | OpenSCAD source of the 3D-printed case |
| `roundscreen_case.3mf` | Exported mesh of the case |

The toolchain folders used locally (`.arduino/`, `.tools/`, `.tmp/`) and
build caches are gitignored — clone the repo and flash straight from `flash/`,
or rebuild from source (below).

## Building from source

- **Toolchain:** Arduino CLI (or the Arduino IDE) with the ESP32 core
  **4.0.0** — board *esp32:esp32:esp32*, generic ESP32 profile; every pin is
  fixed in the sketch and in TFT_eSPI's `User_Setup.h`.
- **Libraries:** TFT_eSPI, Adafruit ADXL345, Adafruit BusIO, Adafruit
  Unified Sensor (`SPI`, `Wire`, `WiFi`, `WebServer` and `Update` ship with
  the core):

```
arduino-cli lib install "TFT_eSPI" "Adafruit ADXL345" "Adafruit BusIO" "Adafruit Unified Sensor"
```

- **Panel setup:** copy [`tilt_marbles_esp32/tft_espi_User_Setup.h`](tilt_marbles_esp32/tft_espi_User_Setup.h)
  over `TFT_eSPI/User_Setup.h` in your libraries folder (GC9A01 driver, 240×240,
  the pins from the wiring table above, 40 MHz SPI, `LOAD_GLCD`).
- **Compile:**

```
arduino-cli compile --fqbn esp32:esp32:esp32 --output-dir build tilt_marbles_esp32
```

The exact command used for the verified build (local config file, TEMP/TMP
handling) is documented in [flash/README.txt](flash/README.txt) → *Rebuilding
from Source*.

## Current prebuilt firmware

`flash/` contains the latest build — 2026-12-09 22:03: **black text panels —
every overlay now sits on a solid black card** (readability fix), **flashed &
verified on hardware 2026-12-09 ~22:35 via OTA** — the user confirmed every
overlay shows its black panel: "everything works". The 21:34
colour-order fix made the text red again, but the red letters still fought
with the busy field behind them (white pegs, marbles, gems, hole rims): a
`fillTextPanel()` pass now paints a padded pure-black panel into the band
framebuffer behind the WIN!!! banner, the Rush live timer, the Rush intro and
the Rush result banner, restoring red-on-black contrast while the game stays
visible around the text. Mode split is Classic 30% / Maze 25% / Sumo 25% /
Rush 20%; serial `h` starts a Rush round and shaking during the Rush result
banner retries it. Built with the same documented toolchain; it carries the
21:34 colour-order fix as well. The previous images (21:34 colour-order fix, 21:17 all-red overlays, 20:49 Rush
intro, 20:14 Rush retune, 19:30 Rush build) are documented in
[flash/README.txt](flash/README.txt).

| File | Size | SHA256 |
|------|------|--------|
| `app_write_at_0x010000.bin` (= `tilt_marbles_esp32.ino.bin` = `tilt_marbles_esp32-latest.bin`) | 1,069,568 B | `80E4A9779DBE93033560571A64878DFCAC583FDA53AD73F722E5475CF25D4D37` |
| `tilt_marbles_esp32_FULL_4MB_write_at_0x00000.bin` (= `...merged.bin`) | 4,194,304 B | `D143F1FBCCE3F1B78213B46B164B88B8BE0245B3971B61AE345146FCE8522309` |

Bootloader, partition table and boot_app0 are stable across builds (their
hashes are listed in [flash/README.txt](flash/README.txt)).

## License

MIT — see [LICENSE](LICENSE).