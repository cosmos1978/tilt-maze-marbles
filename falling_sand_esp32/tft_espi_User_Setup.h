// ---------------------------------------------------------------------------
//  REFERENCE COPY — this file is NOT compiled as part of the sketch.
//
//  To rebuild from source, copy this file over
//  <user-libraries>/TFT_eSPI/User_Setup.h   (in this project's local
//  toolchain layout that is .arduino\user\libraries\TFT_eSPI\User_Setup.h),
//  then compile the sketch. The pins below are fixed by the hardware wiring.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
//   User_Setup.h — configured for Wemos LOLIN32 Lite + GC9A01 240x240 round
//   Generated for the "Tilt-Controlled Falling Sand" sketch.
// ---------------------------------------------------------------------------

#define USER_SETUP_INFO "GC9A01 240x240 round - LOLIN32 Lite"

#define GC9A01_DRIVER

#define TFT_WIDTH   240
#define TFT_HEIGHT  240

#define TFT_MISO  -1        // not connected
#define TFT_MOSI  23        // SDA / MOSI -> GPIO 23
#define TFT_SCLK  18        // SCL / SCLK -> GPIO 18
#define TFT_CS    5         // CS         -> GPIO 5
#define TFT_DC    2         // DC / A0    -> GPIO 2
#define TFT_RST   4         // RST / RES  -> GPIO 4
#define TFT_BL   -1         // backlight tied to 3V3 on bare modules

#define SPI_FREQUENCY       40000000   // 40 MHz for >30 FPS full-frame DMA pushes
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY  2500000

// No touch controller on this display
#define TOUCH_CS -1

// Font support: LOAD_GLCD compiles in the built-in 5x7 GLCD font (font 1,
// ~1820 bytes of flash). The OTA status screen draws its title / SSID / IP /
// browser hint with drawString(), which needs at least one font table: with
// neither LOAD_GLCD nor LOAD_GFXFF defined, TFT_eSPI's drawChar() silently
// returns without drawing (its "#ifndef LOAD_GFXFF / return 0" path) and
// every character comes out invisible. LOAD_GFXFF and SMOOTH_FONT stay
// undefined — this sketch uses no custom fonts.
#define LOAD_GLCD