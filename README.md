# Tilt Maze Marbles

A physics arcade game that lives in your hands: tilt the case to roll marbles
across a 240×240 round display, shake it to start a new round. Built around a
WEMOS LOLIN32 Lite (ESP32), a GC9A01 round SPI display and an ADXL345
accelerometer, in a snap-fit 3D-printed case. Firmware updates travel
wirelessly over an open WiFi access point — no USB cable needed after the
first flash.

- **Tilt physics** — marbles, pegs, mazes and holes all respond to gravity
  read from the ADXL345.
- **Three game modes** — classic marble-herding, a random maze, and sumo
  ring-out (below).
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
| **Classic** | ~40% | Herd the field of marbles into the hole. Win when all are gone. `+` / `-` change the marble count. |
| **Maze** | ~30% | A single marble and a randomly generated maze that fills the round screen. Guide the marble to the exit hole with the green rim. |
| **Sumo** | ~30% | You are the big white ball in the middle (immune to holes). Five enemy marbles sit near the centre, six red sink-holes around the rim. The enemies are **not** affected by tilting — only your ball moves with gravity — so you must shove every enemy into a hole. Win when all enemies are sunk. |

The three modes:

| Classic | Maze | Sumo |
|:---:|:---:|:---:|
| <img src="classic.jpg" width="240" alt="Classic mode"> | <img src="maze.jpg" width="240" alt="Maze mode"> | <img src="sumo.jpg" width="240" alt="Sumo mode"> |

### Serial commands (115200 baud)

| Key | Action |
|-----|--------|
| `r` | Reset / new round (random mode roll) |
| `m` / `s` / `u` | Force maze / classic / sumo next round |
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
(classic) should appear; tilt to play, shake for a new round.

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

`flash/` contains the latest build — 2026-12-09 sumo tuning (SUMO_FRICTION
halved so one solid hit slides an enemy ~2× as far; classic/maze physics
untouched). Built with the same documented toolchain; hardware verification
pending. The previous image (12:53 OTA-fix build, USB-flashed and
OTA-verified end-to-end on hardware) is documented in
[flash/README.txt](flash/README.txt).

| File | Size | SHA256 |
|------|------|--------|
| `app_write_at_0x010000.bin` (= `tilt_marbles_esp32.ino.bin` = `tilt_marbles_esp32-latest.bin`) | 1,063,600 B | `76E7903A6974684FFA8EF835E6A0F5CBE13BF6987D8099D67AC97042F7029BE6` |
| `tilt_marbles_esp32_FULL_4MB_write_at_0x00000.bin` (= `...merged.bin`) | 4,194,304 B | `B68EA6808AEA929639F2668F192C16DD81F5278C88A0476DB9D5A4EDF1D262C4` |

Bootloader, partition table and boot_app0 are stable across builds (their
hashes are listed in [flash/README.txt](flash/README.txt)).

## License

MIT — see [LICENSE](LICENSE).