/*
 * ============================================================================
 *  TILT-CONTROLLED MARBLES  --  ESP32 (Wemos LOLIN32 Lite) + GC9A01 240x240
 *                              + ADXL345 accelerometer (shake-to-start)
 * ============================================================================
 *
 *  Real-time rigid-body marble physics inside a circular "bowl":
 *    - up to 20 marbles with gravity, wall bounces and marble-marble
 *      collisions, driven by the board's tilt (ADXL345)
 *    - tilt the board and the marbles roll; hold it flat and they settle
 *    - SHAKE the device to start a fresh ROUND. Most of the time it is the
 *      classic game: 5..20 marbles (random sizes) in a brand-new random color
 *      range, plus a random goal HOLE and 3..6 solid unmovable PEGS.
 *      Sometimes (MAZE_CHANCE_PERCENT) it is a MAZE round: a random perfect
 *      maze fills the bowl and a SINGLE ball must be guided by tilting to the
 *      green EXIT hole at the far side. Sometimes (SUMO_CHANCE_PERCENT) it is
 *      a SUMO round: one big immune "you" ball vs several enemy marbles, and
 *      a ring of red sink-holes around the rim -- the enemies ignore tilt
 *      entirely, so you must physically shove every one of them into a hole
 *      with your ball.
 *      Sometimes (RUSH_CHANCE_PERCENT) it is a RUSH round -- "The Wheel": one
 *      ball races inward through the gaps of three bead-chain rings toward the
 *      center goal. Red sink-holes cost 3.0 s each (respawn at the last
 *      checkpoint); cyan gems are cosmetic. Each round opens with the previous
 *      best time and a 5-second countdown before the clock starts. The red
 *      result banner shows your time and the best time persisted in NVS flash.
 *    - win the round (sink every marble / solve the maze / sink every enemy /
 *      reach the rush goal)
 *      and "WIN!!!" pops up for 2 s, then the next round starts automatically
 *    - rendered as filled circles on a pure-black background inside a thin
 *      light-gray circular border, pushed to the display in DMA bands
 *
 *  Required libraries (Arduino Library Manager):
 *    - TFT_eSPI          (v2.5.x)  -- display driver
 *    - Adafruit ADXL345  (v1.2.x)  -- accelerometer (pulls in Adafruit
 *                                     BusIO + Adafruit Unified Sensor)
 *
 *  IMPORTANT -- TFT_eSPI needs a User_Setup.h in its library folder.
 *  Copy the block below into  <Documents>/Arduino/libraries/TFT_eSPI/User_Setup.h
 *  (replace the existing file). This config matches the wiring below.
 *  ---------------------------------------------------------------------------
 *    #define GC9A01_DRIVER
 *    #define TFT_WIDTH   240
 *    #define TFT_HEIGHT  240
 *    #define TFT_MISO  -1
 *    #define TFT_MOSI  23
 *    #define TFT_SCLK  18
 *    #define TFT_CS     5
 *    #define TFT_DC     2
 *    #define TFT_RST    4
 *    #define TFT_BL    -1          // backlight tied to 3V3 on bare modules
 *    #define SPI_FREQUENCY  40000000
 *    #define TOUCH_CS   -1
 *    #define LOAD_GLCD
 *    #define LOAD_FONT2
 *    #define LOAD_FONT4
 *    #define LOAD_GFXFF
 *    #define SMOOTH_FONT
 *  ---------------------------------------------------------------------------
 *
 *  NOTE -- GC9A01 colour order: the stock TFT_eSPI GC9A01 rotation table
 *  (TFT_Drivers/GC9A01_Rotation.h) hard-codes the MADCTL BGR bit for every
 *  rotation. This panel is wired RGB, so that bit renders red as blue. The
 *  sketch therefore never calls tft.setRotation() directly -- it uses
 *  setRotationRGB(), which rewrites MADCTL with BGR cleared after each
 *  rotation change. No library patching required.
 *
 *  Wiring (LOLIN32 Lite, matches User_Setup.h above):
 *    GC9A01 display          ESP32
 *      SDA / MOSI  -->  GPIO23
 *      SCL / SCLK  -->  GPIO18
 *      CS          -->  GPIO5
 *      DC / A0     -->  GPIO2
 *      RES / RST   -->  GPIO4
 *      BL          -->  3V3 (or leave; sketch assumes it is on)
 *
 *    ADXL345 breakout        ESP32
 *      VCC         -->  3V3
 *      GND         -->  GND
 *      SDA         -->  GPIO13
 *      SCL         -->  GPIO22
 *      SDO         -->  GND   (address 0x53; tie to 3V3 for 0x54, auto-detected)
 *      CS          -->  GND   (I2C mode)
 *
 *    New round: SHAKE the device (no extra wiring). The ADXL345 samples run
 *    at 50 Hz; a slow low-pass tracks gravity and the high-pass remainder
 *    (motion-only acceleration) must spike above SHAKE_THRESHOLD_G several
 *    times within SHAKE_WINDOW_MS -- a single transient (fast tilt, setting
 *    the board down) does NOT trigger. The old touch button on GPIO33 is no
 *    longer used; that pin is free.
 *
 *    OTA mode (firmware update over WiFi): hold the board SCREEN-DOWN and
 *    shake hard -- roughly triple the normal shake. The game pauses, the
 *    board creates the open access point "marbles-ota" and shows its name +
 *    IP on screen. Connect a phone/laptop to it, browse to that IP and
 *    upload the app .bin (flash/app_write_at_0x010000.bin). Success reboots
 *    into the new firmware; 'x' over serial (or a 5 min timeout) cancels and
 *    resumes the game. The screen-down direction is calibrated at power-on:
 *    the board must lie FLAT, SCREEN UP while it boots. WiFi.h / WebServer.h
 *    / Update.h ship with the ESP32 core -- no Library Manager installs.
 *
 *  Serial monitor (115200 baud):
 *      r  = new round (random mode)         m  = force a maze round
 *      s  = force a classic marbles round   u  = force a sumo round
 *      c  = cycle color palette             +  = add one marble
 *      -  = remove one marble               0/1/3 = screen rotation
 *      h  = force a rush round
 *      x  = cancel OTA mode (back to the game)
 *
 *  Notes:
 *    - The frame is rendered and pushed in horizontal bands (48 rows each)
 *      so the whole 240x240 framebuffer never has to live in RAM.
 *    - GPIO1/GPIO3 (serial) and GPIO34..39 (input-only) are left untouched.
 * ============================================================================
 */

#include <SPI.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <WiFi.h>        // OTA mode: SoftAP + IP (ESP32 core built-in)
#include <WebServer.h>   // OTA mode: tiny upload web server (core built-in)
#include <Update.h>      // OTA mode: firmware streaming into the OTA slot
#include <Preferences.h> // rush mode: best time persisted in NVS flash

/* ============================== CONFIG ==================================== */

#define SCREEN_W      240
#define SCREEN_H      240

// Horizontal band height for flicker-free DMA pushes (240*48*2 = 23 KB buffer).
#define BAND_H        48
#define NUM_BANDS     (SCREEN_H / BAND_H)         // 5 bands of 48 rows

/* --- Marbles ---------------------------------------------------------------*/
#define MAX_BALLS     20          // hard cap (array size)
#define START_BALLS   20          // seeded at startup
#define BALL_R_MIN    3           // smallest marble radius, px
#define BALL_R_MAX    10          // largest marble radius, px (random per marble)
#define BALL_CX       119.5f      // screen center x
#define BALL_CY       119.5f      // screen center y
// Max reach of a marble EDGE from the screen center. The border ring's inner
// edge sits at 115.5 px, so every center is clamped to WALL_INNER - radius.
#define WALL_INNER    115.0f

/* --- Round: goal hole + static pegs -----------------------------------------*/
// Peg array: classic rounds use 3..6 big pegs; MAZE rounds reuse the same
// arrays for the maze's wall beads (a few hundred small circles), so the cap
// must cover the worst-case maze wall (49 cells -> 448 beads).
#define MAX_OBSTACLES 460         // hard cap on pegs / maze wall beads
#define OBS_MIN       3           // fewest pegs per round
#define OBS_MAX       6           // most pegs per round
#define OBS_R_MIN     5.0f        // smallest peg radius, px
#define OBS_R_MAX     12.0f       // largest peg radius, px
#define HOLE_R_MIN    9.0f        // smallest hole radius, px
#define HOLE_R_MAX    13.0f       // largest hole radius, px
#define WIN_HOLD_MS   2000        // "WIN!!!" banner duration, ms

/* --- Maze mode (random alternate round type) --------------------------------*/
#define MAZE_CHANCE_PERCENT 25    // % of shake/'r' resets that become a maze
#define MAZE_GRID_N     7         // maze grid: cells per side
#define MAZE_CELL       30        // maze cell size, px
#define MAZE_ORIGIN     ((SCREEN_W - MAZE_GRID_N * MAZE_CELL) / 2)   // grid offset = 15
#define MAZE_INCL_R     100       // cells whose center is within this radius of
                                  // the screen center belong to the (round) maze
#define MAZE_WALL_R     3.5f      // wall bead radius, px
#define MAZE_WALL_STEP  5.0f      // bead spacing along a wall (< 2*MAZE_WALL_R)
#define MAZE_BALL_R     6         // the single maze ball's radius, px
#define MAZE_EXIT_R_MIN 9.0f      // exit hole radius range, px
#define MAZE_EXIT_R_MAX 11.0f

/* --- Sumo mode (third alternate round type) ---------------------------------
 * One big immune "you" ball vs several enemy marbles. SUMO_HOLES sink-holes sit
 * around the rim; tilt to shove every enemy into a hole. Win = all enemies out. */
#define SUMO_CHANCE_PERCENT 25    // % of shake/'r' resets that become a sumo round
#define SUMO_HOLES        6       // number of rim sink-holes
#define SUMO_HOLE_R       9.0f    // sink-hole radius, px
#define SUMO_HOLE_DIST    98.0f   // sink-hole center distance from screen center, px
#define SUMO_ENEMIES      5       // enemy marbles to sink
#define SUMO_PLAYER_R     11      // the immune "you" ball's radius, px
#define SUMO_ENEMY_R_MIN  4       // enemy radius range, px
#define SUMO_ENEMY_R_MAX  7
#define SUMO_SPAWN_R      55.0f   // enemies spawn within this radius of center
#define SUMO_FRICTION     130.0f  // rolling friction on sumo enemies, px/s^2
                                  // (enemies ignore tilt; this stops a shove.
                                  //  Was 260 — halved so one solid hit travels
                                  //  ~2x as far and sinks enemies in 1-2 hits)

/* --- Rush mode (fourth alternate round type) -------------------------------
 * "The Wheel": one ball races inward through the gaps of three bead-chain
 * rings toward the center goal. Sink holes cost RUSH_FALL_PENALTY_MS each
 * (respawn at the last checkpoint); gems are cosmetic. Win = reach the goal;
 * the best time is persisted in NVS flash (namespace "rush", key "best"). */
#define RUSH_CHANCE_PERCENT 20      // % of rounds (shake/'r') that become rush
#define RUSH_RING1_R      88.0f     // ring 1 radius, px (outermost bead chain)
#define RUSH_RING2_R      60.0f     // ring 2 radius, px
#define RUSH_RING3_R      32.0f     // ring 3 radius, px (innermost)
#define RUSH_GAP1_DEG     90.0f     // gap center angle on ring 1, deg
#define RUSH_GAP2_DEG     210.0f    // gap center angle on ring 2, deg
#define RUSH_GAP3_DEG     330.0f    // gap center angle on ring 3, deg
#define RUSH_GAP_PX       26.0f     // arc length of every ring gap, px
#define RUSH_BALL_R       6         // the rush ball's radius, px
#define RUSH_HOLE_R       8.5f      // sink-hole radius, px
#define RUSH_GEM_R        5.0f      // cosmetic gem radius, px
#define RUSH_GOAL_R       10.0f     // center goal-hole radius, px
#define RUSH_FALL_PENALTY_MS 3000UL // time penalty added per fall, ms
#define RUSH_MAX_HOLES    5         // sink-hole table capacity
#define RUSH_MAX_GEMS     5         // gem table capacity
#define RUSH_CP1_DIST     88.0f     // crossing ring 1 inward arms checkpoint 1
#define RUSH_CP2_DIST     60.0f     // crossing ring 2 inward arms checkpoint 2
#define RUSH_GEM_COLOR    0x07FF    // cyan gem fill
#define OVERLAY_COLOR     0xF800    // red -- EVERY text overlay in every mode (banner, HUD, intro)
#define RUSH_INTRO_BEST_MS  1800UL  // round-start best-time card duration, ms
#define RUSH_INTRO_COUNT_MS 1000UL  // countdown digit duration (5..1), ms

/* --- Physics ---------------------------------------------------------------*/
#define G_PER_G       900.0f      // px/s^2 of lateral gravity at 1 g of tilt
#define SUBSTEPS      4           // physics substeps per frame (stability)
#define PHYS_DT       0.010f      // s per substep (4 x 10 ms = 1x real time)
#define E_WALL        0.70f       // wall restitution (energy kept on bounce)
#define E_BALL        0.82f       // marble-marble restitution
#define E_PEG         0.75f       // marble-peg restitution (pegs are immovable)
#define AIR_DRAG      0.18f       // velocity damping per second (1/s)
#define V_MAX         700.0f      // speed clamp, px/s (prevents tunneling)
#define TILT_DEADZONE 0.06f       // |tilt| below this (g) => no gravity force

/* --- Shake-to-start (ADXL345 high-pass detector) ----------------------------*/
#define SHAKE_THRESHOLD_G 1.20f   // high-pass accel magnitude (g) per burst
#define SHAKE_BURSTS      2       // bursts inside the window that count as a shake
#define SHAKE_WINDOW_MS   600     // max ms between bursts that still count
#define SHAKE_COOLDOWN_MS 1500    // minimum ms between two accepted shakes
#define SHAKE_LP_ALPHA    0.03f   // gravity-estimate low-pass coefficient (per sample)

/* --- OTA mode (firmware update over a self-created WiFi access point) -------
 * Trigger: hold the board SCREEN-DOWN (display facing the floor) and shake
 * hard -- OTA_SHAKE_BURSTS bursts, roughly triple a normal round shake. The
 * board then pauses the game, creates the open access point OTA_SSID and
 * serves a small upload page at the IP shown on screen. Upload the app .bin
 * (flash/app_write_at_0x010000.bin -- NOT the 4 MB merged image). Success
 * reboots into the new firmware. Screen-down orientation is auto-calibrated
 * at power-on: the board must lie FLAT, SCREEN UP when it boots. */
#define OTA_SSID          "marbles-ota"  // access-point name (open, no password)
#define OTA_SHAKE_BURSTS  6              // bursts for the OTA shake (round shake = SHAKE_BURSTS)
#define OTA_TIMEOUT_MS    300000UL       // leave OTA mode after 5 min without an upload
#define OTA_DOWN_DOT      0.5f           // min cos(angle) gravity-vs-screen-down to count as down

#define I2C_SDA       13
#define I2C_SCL       22
#define ADXL_ADDR     0x53

// Tilt sign flip: if the marbles roll in the mirrored direction for your
// module's orientation, set one of these to -1.
#define TILT_SIGN_X   (+1)
#define TILT_SIGN_Y   (+1)

// Screen rotation (TFT_eSPI setRotation values):
//   0 = portrait (original)
//   1 = landscape "Portrait + 90" = 90 degrees clockwise  <-- what the new case needs
//   3 = inverted landscape = 90 degrees counter-clockwise
// The board sits 90 degrees rotated in the newly printed case, so the display
// is rotated to match and tilt-down maps to screen-down. If tilting DOWN makes
// the marbles roll UP instead, the rotation went the wrong way: change this to
// 3 (or press '3' in the serial monitor -- it switches live, no reflash needed).
#define SCREEN_ROTATION 1

#define LPF_ALPHA     0.08f       // low-pass filter coefficient (sensor jitter removal)

/* Border ring: same geometry as the old sand border -- pixels whose distance
 * from the screen center is 115.5..118.5 px. Tested in 2x integer units:
 * dx = 2x-239, dy = 2y-239, ring where d2 is in [231^2, 237^2]. */
#define RING_D2_MIN   ((231 * 231))
#define RING_D2_MAX   ((237 * 237))

#define BG_COLOR      0x0000      // pure black background
#define FRAME_COLOR   0xBDF7      // light gray thin circular border
#define HOLE_FILL     0x4208      // dark gray hole floor (subtle on black)
#define HOLE_RIM      0x9452      // medium gray rim around the hole
#define EXIT_FILL     0x02A0      // maze mode: dark green exit-hole floor
#define EXIT_RIM      0x07E0      // maze mode: bright green exit-hole rim
#define SUMO_HOLE_FILL 0x8000     // sumo mode: dark red sink-hole floor
#define SUMO_HOLE_RIM  0xF800     // sumo mode: bright red sink-hole rim (danger)
#define SUMO_PLAYER_COLOR 0xFFFF // sumo mode: white "you" ball (distinct from palettes)
#define PEG_COLOR     0xFFFF      // white solid pegs

#if (BG_COLOR != 0x0000)
#error "BG_COLOR must be 0x0000: the band renderer clears the buffer with memset()."
#endif

/* ============================== GLOBALS =================================== */

TFT_eSPI tft = TFT_eSPI();
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);

/* ---- Display orientation helper (colour-order fix) ------------------------
 * The stock TFT_eSPI GC9A01 rotation table (TFT_Drivers/GC9A01_Rotation.h)
 * hard-codes the MADCTL BGR bit (0x08) for all four rotations. This panel is
 * physically wired RGB, so that bit swaps the red and blue channels: every
 * red overlay rendered blue. setRotation() cannot simply be avoided (it also
 * sets the scan direction), so every rotation change is followed by a MADCTL
 * rewrite carrying the same orientation bits but with BGR cleared. No library
 * patch needed -- writecommand()/writedata() are public in TFT_eSPI.
 * Orientation bits (MY=0x80, MX=0x40, MV=0x20, BGR=0x08), BGR stripped:
 *   0 portrait 0x00 | 1 landscape CW 0x60 | 2 inv portrait 0xC0 | 3 CCW 0xA0
 */
static const uint8_t MADCTL_NO_BGR[4] = { 0x00, 0x60, 0xC0, 0xA0 };

void setRotationRGB(uint8_t rot) {
  tft.setRotation(rot);                     // orientation + scan direction
  tft.writecommand(0x36);                    // MADCTL
  tft.writedata(MADCTL_NO_BGR[rot & 3]);     // ... same bits, BGR cleared
}

// Marble state (float positions/velocities in screen pixels).
float   bX[MAX_BALLS], bY[MAX_BALLS];
float   bVX[MAX_BALLS], bVY[MAX_BALLS];
uint8_t bShade[MAX_BALLS];        // 1..4 palette shade index
uint8_t bR[MAX_BALLS];            // marble radius, px (random per marble)
uint8_t ballCount = 0;

// One round's static geometry: immovable pegs + the goal hole. Regenerated
// by startRound() on every shake / 'r' / after "WIN!!!".
float   obsX[MAX_OBSTACLES], obsY[MAX_OBSTACLES], obsR[MAX_OBSTACLES];
uint16_t obsCount = 0;            // NB: maze walls need ~360 beads; must not overflow
float   holeX = 0.0f, holeY = 0.0f, holeR = 0.0f;

// Win state: set when the last marble drops into the hole; the banner shows
// for WIN_HOLD_MS, then a fresh round starts.
bool     winActive = false;
uint32_t winUntil  = 0;           // millis() deadline for the banner

// Game mode flags: classic = marbles+pegs, maze = single-ball maze,
// sumo = one immune "you" ball vs enemy marbles pushed into rim holes.
bool mazeMode = false;
bool sumoMode = false;

// Sumo mode: sink-holes around the rim (filled by startSumoRound()).
#define MAX_SUMO_HOLES 8
float   sumoHoleX[MAX_SUMO_HOLES], sumoHoleY[MAX_SUMO_HOLES], sumoHoleR[MAX_SUMO_HOLES];
uint8_t sumoHoleCount = 0;

// Rush mode ("The Wheel") state. Hole/gem/checkpoint tables store (distance
// from screen center, angle deg) pairs -- 0 deg = +x (right), angles grow
// toward +y (down on screen, i.e. clockwise as seen). startRushRound()
// converts them to x/y once per round.
//
// Tuning rule: a sink hole is 17 px across but each corridor only leaves the
// ball ~9-11.5 px of center freedom, so ANY hole centered in a corridor fully
// blocks it at its angle. Holes therefore stay OFF the clockwise forward
// route (outer 0->90 deg, middle 90->210, inner 210->330) and off the
// checkpoint respawns; they only punish overshooting a ring gap or going the
// wrong way around a corridor. Gems must sit in an arc the ball can reach.
static const int16_t RUSH_HOLE_TABLE[RUSH_MAX_HOLES][2] = {
  { 103, 140 },  // outer: catches overshoot past ring 1's gap (90 deg)
  { 103, 315 },  // outer: catches wrong-way from the start (0 deg)
  {  74, 250 },  // middle: catches overshoot past ring 2's gap (210 deg)
  {  74,  30 },  // middle: catches wrong-way around ring 1
  {  46,  30 }   // inner: catches overshoot past ring 3's gap (330 deg)
};
static const int16_t RUSH_GEM_TABLE[RUSH_MAX_GEMS][2] = {
  { 103, 340 },  // outer: wrong-way detour before the 315 deg hole
  {  74, 230 },  // middle: greedy overshoot past ring 2's gap, before the 250 deg hole
  {  74, 120 },  // middle: free pickup on the forward route
  {  46, 150 },  // inner: wrong-way detour (inner corridor has a single hole)
  {  46, 300 }   // inner: free pickup on the forward route
};
static const int16_t RUSH_CP_TABLE[3][2] = {
  { 103,   0 },    // cp 0: start, outside ring 1
  {  74,  90 },    // cp 1: just inside ring 1's gap
  {  46, 210 }     // cp 2: just inside ring 2's gap
};
float rushHoleX[RUSH_MAX_HOLES], rushHoleY[RUSH_MAX_HOLES];
float rushGemX[RUSH_MAX_GEMS], rushGemY[RUSH_MAX_GEMS];
bool  rushMode = false;
bool  rushFinished = false;         // goal reached this round
bool  rushNewBest = false;          // result banner flagged a new record
uint32_t rushStartMs = 0;           // millis() when the clock started (after intro)
bool  rushIntro = false;            // round-start intro running (best card + countdown)
uint32_t rushIntroMs = 0;           // millis() when the intro began
uint32_t rushPenaltyMs = 0;         // accumulated fall penalties
uint32_t rushFinalMs = 0;           // final time captured at the goal
uint32_t rushBestMs = 0;            // NVS best time, 0 = no record yet
uint8_t rushCp = 0;                 // highest checkpoint reached (0..2)
uint8_t rushFalls = 0;              // falls this round
uint8_t rushHoleCount = 0;          // sink holes placed this round
uint8_t rushGemCount = 0;           // gems placed this round
bool  rushGemTaken[RUSH_MAX_GEMS];
Preferences rushPrefs;              // NVS: namespace "rush", key "best"

// Maze state (filled by generateMaze()/buildMazeWalls() on a maze round).
#define M_N 1                     // cell connection bits (N/E/S/W)
#define M_E 2
#define M_S 4
#define M_W 8
uint8_t  mazeConn[MAZE_GRID_N * MAZE_GRID_N];   // connection bits per cell
uint8_t  mazeCells[MAZE_GRID_N * MAZE_GRID_N];  // indices of included cells
uint8_t  mazeNIncluded = 0;
uint16_t mazeStartCell = 0, mazeExitCell = 0;

// Horizontal band buffer (240 x 48 RGB565 = 23 KB), pushed band-by-band.
uint16_t fbBand[SCREEN_W * BAND_H];

// Precomputed border-ring pixel indices per band (filled once in setup()).
#define MAX_RING_PTS  1024
uint16_t ringPts[NUM_BANDS][MAX_RING_PTS];
uint16_t ringCnt[NUM_BANDS];

float filtGX = 0.0f;              // low-pass filtered tilt, in g
float filtGY = 0.0f;

uint8_t paletteIdx = 0;

// Shake detector state: slow gravity estimate + high-pass magnitude.
float   shakeGX = 0.0f, shakeGY = 0.0f, shakeGZ = 0.0f;  // gravity estimate, g
float   shakeAc = 0.0f;           // current high-pass magnitude (g), telemetry
bool    shakeInit = false;        // estimate seeded from the first sample
bool    shakeAbove = false;       // last sample above threshold (burst edges)
uint8_t shakeBursts = 0;          // bursts seen inside the window
uint32_t shakeBurstMs = 0;        // millis() of the latest burst start
uint32_t shakeLastMs = 0;         // millis() of the last accepted shake

// OTA mode state (see the OTA defines above). The web server exists only to
// hold the port; it is started/stopped by enterOtaMode()/exitOtaMode().
bool     otaActive   = false;     // true while the web uploader runs
bool     otaRequest  = false;     // OTA asked for (long shake / 'o' cmd); handled at top of loop()
bool     otaRestart  = false;     // upload finished -> reboot into the new firmware
uint32_t otaDeadline = 0;         // millis() at which OTA mode times out
float    otaDownVec[3] = { 0.0f, 0.0f, -1.0f };  // screen-down direction, sensor coords
WebServer otaServer(80);

uint32_t fpsCounter = 0;
uint32_t lastFpsMs  = 0;
uint32_t frameCount = 0;

/* RGB565 palettes: 4 warm/cool shades each, marbles get a random shade index */
const uint16_t PALETTES[4][4] = {
  { 0xFFE0, 0xF580, 0xD228, 0x9144 },  // 0: Desert Gold  (yellow/amber/tan/brown)
  { 0xF81F, 0x07FF, 0x881F, 0x07E0 },  // 1: Neon Cyber   (magenta/cyan/purple/lime)
  { 0x05FF, 0x043F, 0x021F, 0x001F },  // 2: Ocean Blue   (cyan/teal/medium/deep blue)
  { 0xFFE0, 0xFA00, 0xF800, 0x8000 },  // 3: Lava Red     (hot yellow/orange/red/dark red)
};
const char *PALETTE_NAMES[4] = { "Desert Gold", "Neon Cyber", "Ocean Blue", "Lava Red" };

// Colors currently in use: a copy of the fixed palette, or a rolled range.
uint16_t activePal[4];

// HSV (h: 0..360 deg, s/v: 0..1) -> RGB565, for procedural color ranges.
static uint16_t hsv565(float h, float s, float v) {
  float c = v * s;                              // chroma
  float hp = h / 60.0f;                         // hue sector 0..6
  float x = c * (1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f));
  float r = 0.0f, g = 0.0f, b = 0.0f;
  if      (hp < 1.0f) { r = c; g = x; }
  else if (hp < 2.0f) { r = x; g = c; }
  else if (hp < 3.0f) { g = c; b = x; }
  else if (hp < 4.0f) { g = x; b = c; }
  else if (hp < 5.0f) { r = x; b = c; }
  else                { r = c; b = x; }
  float m = v - c;
  int ri = (int)((r + m) * 255.0f + 0.5f);
  int gi = (int)((g + m) * 255.0f + 0.5f);
  int bi = (int)((b + m) * 255.0f + 0.5f);
  return (uint16_t)(((ri & 0xF8) << 8) | ((gi & 0xFC) << 3) | (bi >> 3));
}

// Roll a brand-new color range: 4 shades spread evenly over a random
// 50..180 degree window of the color wheel, vivid saturation/value.
// Called on every tap so each batch looks different.
static void rollPalette() {
  float h0 = (float)random(360);
  float span = (float)random(50, 181);          // 50..180 degrees
  for (int i = 0; i < 4; i++) {
    float h = fmodf(h0 + span * (float)i / 3.0f, 360.0f);
    float s = 0.70f + 0.30f * (float)random(100) / 100.0f;
    float v = 0.85f + 0.15f * (float)random(100) / 100.0f;
    activePal[i] = hsv565(h, s, v);
  }
}

/* ============================ BORDER RING ================================= */

// Precompute the circular border pixels per render band, so the frame loop
// only stamps points instead of testing the ring equation for every pixel.
void buildRing() {
  for (int b = 0; b < NUM_BANDS; b++) ringCnt[b] = 0;
  for (int y = 0; y < SCREEN_H; y++) {
    int dy = 2 * y - 239;
    int band = y / BAND_H;
    for (int x = 0; x < SCREEN_W; x++) {
      int dx = 2 * x - 239;
      int d2 = dx * dx + dy * dy;
      if (d2 >= RING_D2_MIN && d2 <= RING_D2_MAX) {
        if (ringCnt[band] < MAX_RING_PTS) {
          // Index LOCAL to the band: fbBand holds only BAND_H rows (11520 px),
          // so a global y*SCREEN_W+x index would write far past fbBand for
          // bands 1..4 and corrupt adjacent memory (FreeRTOS task stacks).
          ringPts[band][ringCnt[band]++] = (uint16_t)((y - band * BAND_H) * SCREEN_W + x);
        } else {
          Serial.println("[WARN] ring point overflow - border may be incomplete");
        }
      }
    }
  }
}

/* ============================ MARBLE SETUP ================================ */

// Place marble i at a random non-overlapping spot inside the circular wall,
// clear of the other marbles, the static pegs and the hole.
// vMax = magnitude of the initial random velocity (px/s).
void placeBall(uint8_t i, float vMax) {
  bR[i] = (uint8_t)random(BALL_R_MIN, BALL_R_MAX + 1);   // random size, px
  float rMax = WALL_INNER - (float)bR[i] - 1.0f;
  float x = BALL_CX, y = BALL_CY;
  bool ok = false;
  for (uint8_t tries = 0; tries < 80 && !ok; tries++) {
    float ang = random(360) * (PI / 180.0f);
    float rad = sqrtf((float)random(1000) / 1000.0f) * rMax;  // sqrt => uniform in disc
    x = BALL_CX + cosf(ang) * rad;
    y = BALL_CY + sinf(ang) * rad;
    ok = true;
    for (uint8_t j = 0; j < ballCount; j++) {
      if (j == i) continue;
      float dx = x - bX[j], dy = y - bY[j];
      float minD = (float)bR[i] + (float)bR[j] + 0.8f;
      if (dx * dx + dy * dy < minD * minD) { ok = false; break; }
    }
    // Never start on top of a peg or inside the hole.
    for (uint16_t j = 0; j < obsCount && ok; j++) {
      float dx = x - obsX[j], dy = y - obsY[j];
      float minD = (float)bR[i] + obsR[j] + 1.0f;
      if (dx * dx + dy * dy < minD * minD) ok = false;
    }
    if (ok) {
      float dx = x - holeX, dy = y - holeY;
      float minD = holeR + (float)bR[i] + 2.0f;
      if (dx * dx + dy * dy < minD * minD) ok = false;
    }
  }
  bX[i] = x;  bY[i] = y;
  bVX[i] = (2.0f * ((float)random(1000) / 1000.0f) - 1.0f) * vMax;
  bVY[i] = (2.0f * ((float)random(1000) / 1000.0f) - 1.0f) * vMax;
  bShade[i] = (uint8_t)(random(4) + 1);
}

// Seed n marbles at random positions (clear of pegs and the hole).
void seedBalls(uint8_t n) {
  if (n > MAX_BALLS) n = MAX_BALLS;
  ballCount = n;
  for (uint8_t i = 0; i < ballCount; i++) placeBall(i, 40.0f);
}

/* ======================= ROUND: HOLE + PEGS =============================== */

// Place the goal hole: a random spot inside the bowl (uniform over the disc,
// kept clear of the wall), radius HOLE_R_MIN..HOLE_R_MAX px.
void placeHole() {
  holeR = HOLE_R_MIN + (HOLE_R_MAX - HOLE_R_MIN) * ((float)random(1000) / 1000.0f);
  float reach = WALL_INNER - holeR - 5.0f;
  float ang = random(360) * (PI / 180.0f);
  float rad = sqrtf((float)random(1000) / 1000.0f) * reach;   // uniform in disc
  holeX = BALL_CX + cosf(ang) * rad;
  holeY = BALL_CY + sinf(ang) * rad;
}

// Place 3..6 static pegs (radius 5..12 px) at random spots that avoid the
// hole, the other pegs and the wall. Pegs are immovable obstacles: marbles
// bounce off them, which makes steering everything into the hole harder.
void placeObstacles() {
  obsCount = (uint16_t)random(OBS_MIN, OBS_MAX + 1);
  for (uint16_t i = 0; i < obsCount; i++) {
    obsR[i] = OBS_R_MIN + (OBS_R_MAX - OBS_R_MIN) * ((float)random(1000) / 1000.0f);
    float reach = WALL_INNER - obsR[i] - 4.0f;
    bool ok = false;
    float x = BALL_CX, y = BALL_CY;
    for (uint8_t tries = 0; tries < 120 && !ok; tries++) {
      float ang = random(360) * (PI / 180.0f);
      float rad = sqrtf((float)random(1000) / 1000.0f) * reach;
      x = BALL_CX + cosf(ang) * rad;
      y = BALL_CY + sinf(ang) * rad;
      ok = true;
      // Keep clear of the hole, with a margin marbles can roll through.
      float dx = x - holeX, dy = y - holeY;
      float minD = holeR + obsR[i] + 8.0f;
      if (dx * dx + dy * dy < minD * minD) { ok = false; continue; }
      // Keep clear of the already-placed pegs.
      for (uint8_t j = 0; j < i && ok; j++) {
        dx = x - obsX[j];  dy = y - obsY[j];
        minD = obsR[i] + obsR[j] + 4.0f;
        if (dx * dx + dy * dy < minD * minD) ok = false;
      }
    }
    if (!ok) { obsCount = i; break; }   // out of room: keep the pegs that fit
    obsX[i] = x;  obsY[i] = y;
  }
}

/* ============================== MAZE MODE ================================== */

// Is grid cell (r,c) part of the maze? Its center must fall inside the
// circular bowl (with margin), which gives the maze its round silhouette.
bool mazeCellIncluded(uint8_t r, uint8_t c) {
  float cx = MAZE_ORIGIN + (c + 0.5f) * MAZE_CELL;
  float cy = MAZE_ORIGIN + (r + 0.5f) * MAZE_CELL;
  float dx = cx - BALL_CX, dy = cy - BALL_CY;
  return (dx * dx + dy * dy) <= (MAZE_INCL_R * MAZE_INCL_R);
}

// BFS from the start cell over the carved passages; return the included cell
// with the greatest path distance, so the exit always sits at the far side.
uint16_t findFarthestCell(uint16_t start) {
  uint8_t  dist[MAZE_GRID_N * MAZE_GRID_N];
  uint16_t queue[MAZE_GRID_N * MAZE_GRID_N];
  uint8_t  qh = 0, qt = 0;
  memset(dist, 0xFF, sizeof(dist));
  dist[start] = 0;
  queue[qt++] = start;
  while (qh < qt) {
    uint16_t cur = queue[qh++];
    uint8_t r = cur / MAZE_GRID_N, c = cur % MAZE_GRID_N;
    uint8_t cn = mazeConn[cur];
    uint8_t nd = (uint8_t)(dist[cur] + 1);
    if ((cn & M_N) && r > 0)               { uint16_t nb = cur - MAZE_GRID_N; if (dist[nb] == 0xFF) { dist[nb] = nd; queue[qt++] = nb; } }
    if ((cn & M_E) && c < MAZE_GRID_N - 1) { uint16_t nb = cur + 1;           if (dist[nb] == 0xFF) { dist[nb] = nd; queue[qt++] = nb; } }
    if ((cn & M_S) && r < MAZE_GRID_N - 1) { uint16_t nb = cur + MAZE_GRID_N; if (dist[nb] == 0xFF) { dist[nb] = nd; queue[qt++] = nb; } }
    if ((cn & M_W) && c > 0)               { uint16_t nb = cur - 1;           if (dist[nb] == 0xFF) { dist[nb] = nd; queue[qt++] = nb; } }
  }
  uint16_t best = start;
  for (uint8_t i = 0; i < mazeNIncluded; i++)
    if (dist[mazeCells[i]] > dist[best]) best = mazeCells[i];
  return best;
}

// Iterative recursive-backtracker ("perfect maze") over the circle-masked
// grid: every included cell ends up reachable from every other by exactly
// one path. Carved passages set the connection bits in mazeConn[].
void generateMaze() {
  mazeNIncluded = 0;
  for (uint8_t r = 0; r < MAZE_GRID_N; r++)
    for (uint8_t c = 0; c < MAZE_GRID_N; c++)
      if (mazeCellIncluded(r, c)) mazeCells[mazeNIncluded++] = (uint8_t)(r * MAZE_GRID_N + c);
  memset(mazeConn, 0, sizeof(mazeConn));

  uint64_t visited = 0;
  uint8_t  stack[MAZE_GRID_N * MAZE_GRID_N];
  uint8_t  sp = 0;

  uint8_t start = mazeCells[random(mazeNIncluded)];
  visited |= (1ULL << start);
  stack[sp++] = start;

  while (sp > 0) {
    uint8_t cur = stack[sp - 1];
    uint8_t r = cur / MAZE_GRID_N, c = cur % MAZE_GRID_N;

    // Collect the unvisited included neighbors (directions N/E/S/W).
    uint8_t dirs[4], nd = 0;
    if (r > 0               && mazeCellIncluded(r - 1, c) && !(visited & (1ULL << (cur - MAZE_GRID_N)))) dirs[nd++] = 0;
    if (c < MAZE_GRID_N - 1 && mazeCellIncluded(r, c + 1) && !(visited & (1ULL << (cur + 1))))            dirs[nd++] = 1;
    if (r < MAZE_GRID_N - 1 && mazeCellIncluded(r + 1, c) && !(visited & (1ULL << (cur + MAZE_GRID_N))))  dirs[nd++] = 2;
    if (c > 0               && mazeCellIncluded(r, c - 1) && !(visited & (1ULL << (cur - 1))))            dirs[nd++] = 3;

    if (nd == 0) { sp--; continue; }          // dead end: backtrack

    uint8_t d = dirs[random(nd)];
    uint8_t nb, bitCur, bitNb;
    switch (d) {
      case 0:  nb = (uint8_t)(cur - MAZE_GRID_N); bitCur = M_N; bitNb = M_S; break;
      case 1:  nb = (uint8_t)(cur + 1);           bitCur = M_E; bitNb = M_W; break;
      case 2:  nb = (uint8_t)(cur + MAZE_GRID_N); bitCur = M_S; bitNb = M_N; break;
      default: nb = (uint8_t)(cur - 1);           bitCur = M_W; bitNb = M_E; break;
    }
    mazeConn[cur] |= bitCur;
    mazeConn[nb]  |= bitNb;
    visited |= (1ULL << nb);
    stack[sp++] = nb;
  }

  mazeStartCell = start;
  mazeExitCell  = findFarthestCell(start);
}

// Append a chain of overlapping beads along one wall segment. The beads live
// in the regular peg arrays, so the existing peg collision and rendering code
// handles maze walls with zero changes.
void addWallBeads(float x0, float y0, float x1, float y1) {
  float dx = x1 - x0, dy = y1 - y0;
  float len = sqrtf(dx * dx + dy * dy);
  if (len < 1e-3f) return;
  dx /= len; dy /= len;
  int n = (int)(len / MAZE_WALL_STEP) + 1;
  for (int i = 0; i < n; i++) {
    if (obsCount >= MAX_OBSTACLES) return;    // hard cap: keep what fits
    float t = (float)i * MAZE_WALL_STEP;
    if (t > len) t = len;
    obsX[obsCount] = x0 + dx * t;
    obsY[obsCount] = y0 + dy * t;
    obsR[obsCount] = MAZE_WALL_R;
    obsCount++;
  }
}

// Turn the maze's wall segments into bead chains. Each interior wall is
// emitted exactly once (north/west by the cell below/right of it, south/east
// only where the neighbor cell is outside the maze).
void buildMazeWalls() {
  obsCount = 0;
  for (uint8_t i = 0; i < mazeNIncluded; i++) {
    uint8_t cell = mazeCells[i];
    uint8_t r = cell / MAZE_GRID_N, c = cell % MAZE_GRID_N;
    uint8_t cn = mazeConn[cell];
    float x0 = MAZE_ORIGIN + c * MAZE_CELL;
    float y0 = MAZE_ORIGIN + r * MAZE_CELL;
    float x1 = x0 + MAZE_CELL, y1 = y0 + MAZE_CELL;

    if (!(cn & M_N)) addWallBeads(x0, y0, x1, y0);                                       // top edge
    if (!(cn & M_W)) addWallBeads(x0, y0, x0, y1);                                       // left edge
    if (r >= MAZE_GRID_N - 1 || !mazeCellIncluded(r + 1, c)) addWallBeads(x0, y1, x1, y1); // bottom
    if (c >= MAZE_GRID_N - 1 || !mazeCellIncluded(r, c + 1)) addWallBeads(x1, y0, x1, y1); // right
  }
}

// Start a maze round: fresh perfect maze as wall beads, a green exit hole at
// the farthest cell, and one ball at rest in a random start cell.
void startMazeRound() {
  rushMode = false;
  rollPalette();
  generateMaze();
  buildMazeWalls();

  uint8_t er = (uint8_t)(mazeExitCell / MAZE_GRID_N), ec = (uint8_t)(mazeExitCell % MAZE_GRID_N);
  holeR = MAZE_EXIT_R_MIN + (MAZE_EXIT_R_MAX - MAZE_EXIT_R_MIN) * ((float)random(1000) / 1000.0f);
  holeX = MAZE_ORIGIN + (ec + 0.5f) * MAZE_CELL;
  holeY = MAZE_ORIGIN + (er + 0.5f) * MAZE_CELL;

  uint8_t sr = (uint8_t)(mazeStartCell / MAZE_GRID_N), sc = (uint8_t)(mazeStartCell % MAZE_GRID_N);
  ballCount = 1;
  bR[0]    = MAZE_BALL_R;
  bX[0]    = MAZE_ORIGIN + (sc + 0.5f) * MAZE_CELL;
  bY[0]    = MAZE_ORIGIN + (sr + 0.5f) * MAZE_CELL;
  bVX[0]   = 0.0f;
  bVY[0]   = 0.0f;
  bShade[0] = (uint8_t)(random(4) + 1);

  mazeMode = true;
  sumoMode = false;
  winActive = false;
}

// Start a sumo round: a ring of red sink-holes around the rim, one big immune
// "you" ball parked at the center, and several enemy marbles to shove into the
// holes. No pegs -- a clean ring. Win = every enemy sunk (the player remains).
void startSumoRound() {
  rushMode = false;
  rollPalette();
  obsCount = 0;                       // clean ring: no pegs
  holeR = 0.0f;                       // single-hole capture path disabled

  sumoHoleCount = SUMO_HOLES;
  float baseAng = random(360) * (PI / 180.0f);
  for (uint8_t h = 0; h < sumoHoleCount; h++) {
    float ang = baseAng + h * (2.0f * PI / (float)sumoHoleCount);
    sumoHoleR[h] = SUMO_HOLE_R;
    sumoHoleX[h] = BALL_CX + cosf(ang) * SUMO_HOLE_DIST;
    sumoHoleY[h] = BALL_CY + sinf(ang) * SUMO_HOLE_DIST;
  }

  // The player: big, immune, at the center, drawn white (bShade kept valid but
  // unused -- the renderer special-cases ball 0 in sumo mode).
  ballCount = (uint8_t)(SUMO_ENEMIES + 1);
  bR[0] = SUMO_PLAYER_R;
  bX[0] = BALL_CX;  bY[0] = BALL_CY;
  bVX[0] = 0.0f;    bVY[0] = 0.0f;
  bShade[0] = (uint8_t)(random(4) + 1);

  // Enemies: random non-overlapping spots in the central area, away from the
  // rim. They spawn at rest -- sumo enemies ignore tilt, so every movement
  // comes from the player shoving them.
  for (uint8_t i = 1; i < ballCount; i++) {
    bR[i] = (uint8_t)random(SUMO_ENEMY_R_MIN, SUMO_ENEMY_R_MAX + 1);
    float x = BALL_CX, y = BALL_CY;
    bool ok = false;
    for (uint8_t tries = 0; tries < 80 && !ok; tries++) {
      float ang = random(360) * (PI / 180.0f);
      float rad = sqrtf((float)random(1000) / 1000.0f) * SUMO_SPAWN_R;
      x = BALL_CX + cosf(ang) * rad;
      y = BALL_CY + sinf(ang) * rad;
      ok = true;
      for (uint8_t j = 0; j < i; j++) {          // clear of player + placed enemies
        float dx = x - bX[j], dy = y - bY[j];
        float minD = (float)bR[i] + (float)bR[j] + 0.8f;
        if (dx * dx + dy * dy < minD * minD) { ok = false; break; }
      }
    }
    bX[i] = x;  bY[i] = y;
    bVX[i] = 0.0f;
    bVY[i] = 0.0f;
    bShade[i] = (uint8_t)(random(4) + 1);
  }

  sumoMode = true;
  mazeMode = false;
  winActive = false;
}

/* --- Rush round: "The Wheel" -------------------------------------------------
 * Three concentric bead-chain walls (reusing the obstacle array: MAZE_WALL_R
 * beads spaced MAZE_WALL_STEP apart along each ring) with one RUSH_GAP_PX arc
 * gap each, sink holes and gems from the tables above, and the goal hole at
 * the center. The ball starts at rest outside ring 1. */
static void rushPolar(float dist, float deg, float *px, float *py) {
  float a = deg * (PI / 180.0f);
  *px = BALL_CX + dist * cosf(a);
  *py = BALL_CY + dist * sinf(a);
}

static void rushAddRing(float radius, float gapDeg) {
  // Beads along the ring, skipping the arc gap centered on gapDeg.
  const float twoPi = 2.0f * PI;
  float gapCenter = gapDeg * (PI / 180.0f);
  float gapHalf = (RUSH_GAP_PX * 0.5f) / radius;   // half gap angle, rad
  float step = MAZE_WALL_STEP / radius;            // bead spacing, rad
  for (float a = 0.0f; a < twoPi; a += step) {
    float da = a - gapCenter;
    while (da >= PI) da -= twoPi;                 // wrap into [-pi, pi)
    while (da < -PI) da += twoPi;
    if (fabsf(da) < gapHalf) continue;             // inside the gap: no bead
    obsX[obsCount] = BALL_CX + radius * cosf(a);
    obsY[obsCount] = BALL_CY + radius * sinf(a);
    obsR[obsCount] = MAZE_WALL_R;
    obsCount++;
  }
}

void startRushRound() {
  mazeMode = false;
  sumoMode = false;
  rushMode = true;
  rushFinished = false;
  rushNewBest = false;
  rushCp = 0;
  rushFalls = 0;
  rushPenaltyMs = 0;
  rushFinalMs = 0;
  winActive = false;

  rollPalette();

  // The rush ball: start at (103 px, 0 deg), at rest.
  float sx, sy;
  rushPolar(103.0f, 0.0f, &sx, &sy);
  bX[0] = sx;  bY[0] = sy;
  bVX[0] = 0.0f;  bVY[0] = 0.0f;
  bR[0] = RUSH_BALL_R;
  bShade[0] = 1;
  ballCount = 1;

  // Three bead-chain rings with one gap each.
  obsCount = 0;
  rushAddRing(RUSH_RING1_R, RUSH_GAP1_DEG);
  rushAddRing(RUSH_RING2_R, RUSH_GAP2_DEG);
  rushAddRing(RUSH_RING3_R, RUSH_GAP3_DEG);

  // Goal hole at the center; sink holes and gems from the tables.
  holeX = BALL_CX;  holeY = BALL_CY;  holeR = RUSH_GOAL_R;
  rushHoleCount = RUSH_MAX_HOLES;
  for (uint8_t h = 0; h < rushHoleCount; h++) {
    rushPolar((float)RUSH_HOLE_TABLE[h][0], (float)RUSH_HOLE_TABLE[h][1],
              &rushHoleX[h], &rushHoleY[h]);
  }
  rushGemCount = RUSH_MAX_GEMS;
  for (uint8_t g = 0; g < rushGemCount; g++) {
    rushGemTaken[g] = false;
    rushPolar((float)RUSH_GEM_TABLE[g][0], (float)RUSH_GEM_TABLE[g][1],
              &rushGemX[g], &rushGemY[g]);
  }

  // Round-start intro: previous-best card, then a 5..1 countdown. The clock
  // starts when the intro ends (checked in loop()); physics stays frozen
  // until then (see physicsStep()).
  rushIntro = true;
  rushIntroMs = millis();
  rushStartMs = 0;
  Serial.println("[rush] Round start: best-time card, then 5 s countdown, then GO.");
}

/* ============================ ROUND DISPATCHER ============================= */

// Classic round: new color range, new hole, new peg layout and a new batch of
// 5..20 marbles (random sizes/shades).
void startClassicRound() {
  rushMode = false;
  mazeMode = false;
  sumoMode = false;
  rollPalette();
  placeHole();
  placeObstacles();
  uint8_t n = (uint8_t)random(5, MAX_BALLS + 1);   // 5..20 marbles
  seedBalls(n);
  winActive = false;
}

// Start a fresh round. Shaking the device, the 'r' command and the post-WIN
// restart all go through here: MAZE_CHANCE_PERCENT maze, SUMO_CHANCE_PERCENT
// sumo, RUSH_CHANCE_PERCENT rush, the rest classic marbles.
void startRound() {
  uint8_t roll = (uint8_t)random(100);
  if (roll < MAZE_CHANCE_PERCENT)                            startMazeRound();
  else if (roll < MAZE_CHANCE_PERCENT + SUMO_CHANCE_PERCENT) startSumoRound();
  else if (roll < MAZE_CHANCE_PERCENT + SUMO_CHANCE_PERCENT + RUSH_CHANCE_PERCENT) startRushRound();
  else                                                       startClassicRound();
}

// Human-readable current mode name (for serial logs).
static const char *modeName() {
  return rushMode ? "rush" : (sumoMode ? "sumo" : (mazeMode ? "maze" : "classic"));
}

// Rush mode per-substep events: sink holes (a fall respawns the ball at the
// last checkpoint and adds RUSH_FALL_PENALTY_MS to the clock), gem pickups
// (cosmetic), checkpoint crossings and the goal (win). Called from inside the
// physics substep loop so a fast ball cannot tunnel through the small holes.
static void rushSubstepEvents() {
  if (rushFinished || ballCount == 0) return;
  float bx = bX[0], by = bY[0];

  // --- Goal: reach the center hole -> finish the round ----------------------
  float gdx = bx - holeX, gdy = by - holeY;
  if (gdx * gdx + gdy * gdy < RUSH_GOAL_R * RUSH_GOAL_R) {
    rushFinished = true;
    rushFinalMs = millis() - rushStartMs + rushPenaltyMs;
    if (rushBestMs == 0 || rushFinalMs < rushBestMs) {
      rushNewBest = true;
      rushBestMs = rushFinalMs;
      rushPrefs.begin("rush", false);
      rushPrefs.putUInt("best", rushBestMs);
      rushPrefs.end();
    }
    winActive = true;
    winUntil = millis() + WIN_HOLD_MS;
    Serial.printf("[rush] GOAL! final %lu ms (%u falls, +%lu ms penalty)%s\n",
                  (unsigned long)rushFinalMs, (unsigned)rushFalls,
                  (unsigned long)rushPenaltyMs, rushNewBest ? " -- NEW BEST!" : "");
    return;
  }

  // --- Sink holes: a fall respawns at the last checkpoint + time penalty ----
  for (uint8_t h = 0; h < rushHoleCount; h++) {
    float hdx = bx - rushHoleX[h], hdy = by - rushHoleY[h];
    if (hdx * hdx + hdy * hdy < RUSH_HOLE_R * RUSH_HOLE_R) {
      rushFalls++;
      rushPenaltyMs += RUSH_FALL_PENALTY_MS;
      float rx, ry;
      rushPolar((float)RUSH_CP_TABLE[rushCp][0], (float)RUSH_CP_TABLE[rushCp][1], &rx, &ry);
      bX[0] = rx;  bY[0] = ry;
      bVX[0] = 0.0f;  bVY[0] = 0.0f;
      Serial.printf("[rush] FALL #%u -> respawn at cp%u, +%.1f s penalty\n",
                    (unsigned)rushFalls, (unsigned)rushCp, RUSH_FALL_PENALTY_MS / 1000.0f);
      return;
    }
  }

  // --- Gems: cosmetic pickups ------------------------------------------------
  float gemReach = RUSH_GEM_R + (float)bR[0];
  for (uint8_t g = 0; g < rushGemCount; g++) {
    if (rushGemTaken[g]) continue;
    float gdx = bx - rushGemX[g], gdy = by - rushGemY[g];
    if (gdx * gdx + gdy * gdy < gemReach * gemReach) {
      rushGemTaken[g] = true;
      Serial.printf("[rush] gem %u/%u collected (cosmetic)\n",
                    (unsigned)(g + 1), (unsigned)rushGemCount);
    }
  }

  // --- Checkpoints: crossing each ring inward arms the next respawn ---------
  float dx = bx - BALL_CX, dy = by - BALL_CY;
  float dist = sqrtf(dx * dx + dy * dy);
  if (rushCp == 0 && dist < RUSH_CP1_DIST) rushCp = 1;
  else if (rushCp == 1 && dist < RUSH_CP2_DIST) rushCp = 2;
}

/* ============================== PHYSICS =================================== */

// Rigid-body marble step: semi-implicit Euler in SUBSTEPS substeps.
// Per substep: integrate (gravity + drag + speed clamp), resolve pairwise
// marble-marble collisions (equal-mass impulse + positional separation),
// bounce off the static pegs, then clamp/reflect against the circular wall.
// After the substeps, any marble whose center is over the hole drops in.
// Sumo exception: enemy marbles (ball index >= 1) ignore tilt gravity and
// instead decelerate under constant rolling friction -- they only move when
// the player shoves them.
void physicsStep() {
  // Rush intro (best-time card + countdown): the ball is frozen at spawn and
  // the clock is not started. loop() ends the intro and releases both.
  if (rushMode && rushIntro) return;

  // Tilt -> lateral gravity vector (g -> px/s^2). Flat board => no force,
  // marbles coast to a stop via drag (physically correct for a level bowl).
  float mag = sqrtf(filtGX * filtGX + filtGY * filtGY);
  float gx = 0.0f, gy = 0.0f;
  if (mag >= TILT_DEADZONE) {
    gx = filtGX * G_PER_G;
    gy = filtGY * G_PER_G;
  }

  const float drag = 1.0f - AIR_DRAG * PHYS_DT;

  for (int s = 0; s < SUBSTEPS; s++) {
    if (rushMode) rushSubstepEvents();   // sinks/gems/checkpoints/goal: per-substep, no tunneling
    // --- Integrate ----------------------------------------------------------
    for (uint8_t i = 0; i < ballCount; i++) {
      if (sumoMode && i > 0) {
        // Sumo enemy: NO tilt gravity at all. Only constant rolling friction
        // acts on it, so it stays put until the player shoves it, then slides
        // a bounded distance and stops cleanly (no infinite wall pinball).
        float sp = sqrtf(bVX[i] * bVX[i] + bVY[i] * bVY[i]);
        if (sp > 0.0f) {
          float drop = SUMO_FRICTION * PHYS_DT;
          if (drop >= sp) { bVX[i] = 0.0f; bVY[i] = 0.0f; }
          else {
            float k = (sp - drop) / sp;
            bVX[i] *= k;  bVY[i] *= k;
          }
        }
      } else {
        bVX[i] += gx * PHYS_DT;
        bVY[i] += gy * PHYS_DT;
        bVX[i] *= drag;
        bVY[i] *= drag;
      }
      float sp2 = bVX[i] * bVX[i] + bVY[i] * bVY[i];
      if (sp2 > V_MAX * V_MAX) {
        float k = V_MAX / sqrtf(sp2);
        bVX[i] *= k;
        bVY[i] *= k;
      }
      bX[i] += bVX[i] * PHYS_DT;
      bY[i] += bVY[i] * PHYS_DT;
    }

    // --- Marble-marble collisions (equal mass) ------------------------------
    for (uint8_t i = 0; i < ballCount; i++) {
      for (uint8_t j = i + 1; j < ballCount; j++) {
        float dx = bX[j] - bX[i], dy = bY[j] - bY[i];
        float d2 = dx * dx + dy * dy;
        float minD = (float)bR[i] + (float)bR[j];   // sum of the two radii
        if (d2 >= minD * minD || d2 < 1e-9f) continue;
        float d = sqrtf(d2);
        float nx = dx / d, ny = dy / d;
        // Positional correction: push both apart to just-touching.
        float push = (minD - d) * 0.5f;
        bX[i] -= nx * push;  bY[i] -= ny * push;
        bX[j] += nx * push;  bY[j] += ny * push;
        // Normal impulse with restitution (only if approaching).
        float rvn = (bVX[j] - bVX[i]) * nx + (bVY[j] - bVY[i]) * ny;
        if (rvn < 0.0f) {
          float imp = -(1.0f + E_BALL) * rvn * 0.5f;
          bVX[i] -= imp * nx;  bVY[i] -= imp * ny;
          bVX[j] += imp * nx;  bVY[j] += imp * ny;
        }
      }
    }

    // --- Static pegs (immovable): bounce the marble off the peg surface -----
    for (uint8_t i = 0; i < ballCount; i++) {
      for (uint16_t j = 0; j < obsCount; j++) {
        float dx = bX[i] - obsX[j], dy = bY[i] - obsY[j];
        float minD = (float)bR[i] + obsR[j];
        float d2 = dx * dx + dy * dy;
        if (d2 >= minD * minD || d2 < 1e-9f) continue;
        float d = sqrtf(d2);
        float nx = dx / d, ny = dy / d;
        // Push the marble out to just-touching the peg ...
        bX[i] = obsX[j] + nx * minD;
        bY[i] = obsY[j] + ny * minD;
        // ... and reflect the incoming velocity component with restitution.
        float vn = bVX[i] * nx + bVY[i] * ny;
        if (vn < 0.0f) {
          bVX[i] -= (1.0f + E_PEG) * vn * nx;
          bVY[i] -= (1.0f + E_PEG) * vn * ny;
        }
      }
    }

    // --- Circular wall -------------------------------------------------------
    for (uint8_t i = 0; i < ballCount; i++) {
      float lim = WALL_INNER - (float)bR[i];   // center limit for this radius
      float dx = bX[i] - BALL_CX, dy = bY[i] - BALL_CY;
      float d2 = dx * dx + dy * dy;
      if (d2 <= lim * lim || d2 < 1e-9f) continue;
      float d = sqrtf(d2);
      float nx = dx / d, ny = dy / d;
      // Clamp back onto the wall ...
      bX[i] = BALL_CX + nx * lim;
      bY[i] = BALL_CY + ny * lim;
      // ... and reflect the outward velocity component with restitution.
      float vn = bVX[i] * nx + bVY[i] * ny;
      if (vn > 0.0f) {
        bVX[i] -= (1.0f + E_WALL) * vn * nx;
        bVY[i] -= (1.0f + E_WALL) * vn * ny;
      }
    }
  }

  // --- Hole capture: a marble whose CENTER passes over a hole drops in ------
  // (Swap-with-last removal keeps every parallel array consistent.) In sumo
  // mode ball 0 is the immune player (never sinks); enemies sink into any of
  // the rim holes. Classic/maze use the single goal hole.
  if (rushMode) return;   // rush: sinks/goal are handled per-substep in rushSubstepEvents()
  for (int i = (int)ballCount - 1; i >= 0; i--) {
    if (sumoMode && i == 0) continue;                 // the player is immune
    bool captured = false;
    if (sumoMode) {
      for (uint8_t h = 0; h < sumoHoleCount && !captured; h++) {
        float dx = bX[i] - sumoHoleX[h], dy = bY[i] - sumoHoleY[h];
        if (dx * dx + dy * dy < sumoHoleR[h] * sumoHoleR[h]) captured = true;
      }
    } else {
      float dx = bX[i] - holeX, dy = bY[i] - holeY;
      if (dx * dx + dy * dy < holeR * holeR) captured = true;
    }
    if (!captured) continue;
    int last = --ballCount;
    if (i != last) {
      bX[i] = bX[last];     bY[i] = bY[last];
      bVX[i] = bVX[last];   bVY[i] = bVY[last];
      bShade[i] = bShade[last];  bR[i] = bR[last];
    }
  }
}

/* ============================== WIN BANNER ================================ */

// "WIN!!!" drawn from embedded 5x7 bitmap glyphs (bit 4 = leftmost column),
// scaled WIN_SCALE x and centered. renderFrame() stamps it band by band.
#define WIN_SCALE  3
static const uint8_t GLYPH_W[7] = { 0b10001, 0b10001, 0b10001, 0b10101,
                                    0b10101, 0b11011, 0b10001 };
static const uint8_t GLYPH_I[7] = { 0b11111, 0b00100, 0b00100, 0b00100,
                                    0b00100, 0b00100, 0b11111 };
static const uint8_t GLYPH_N[7] = { 0b10001, 0b11001, 0b11001, 0b10101,
                                    0b10011, 0b10011, 0b10001 };
static const uint8_t GLYPH_X[7] = { 0b00100, 0b00100, 0b00100, 0b00100,
                                    0b00100, 0b00000, 0b00100 };
static const uint8_t *const WIN_GLYPHS[6] = {
  GLYPH_W, GLYPH_I, GLYPH_N, GLYPH_X, GLYPH_X, GLYPH_X
};

#define WIN_TEXT_W  ((5 * 6 + 5) * WIN_SCALE)   // 6 chars + 1 px gaps, scaled
#define WIN_TEXT_H  (7 * WIN_SCALE)
#define WIN_TX0     ((SCREEN_W - WIN_TEXT_W) / 2)
#define WIN_TY0     ((SCREEN_H - WIN_TEXT_H) / 2)

// Paint a solid black panel into the current band behind a text block, so the
// red overlay letters always sit on pure black instead of pegs, marbles, gems
// or hole rims. (x0, ty) = block top-left, (w, h) = block size; TEXT_PANEL_PAD
// px are added around it. Clipped to band and screen, exactly like stampText().
#define TEXT_PANEL_PAD 3
static void fillTextPanel(int y0, int x0, int ty, int w, int h) {
  int px0 = x0 - TEXT_PANEL_PAD;          if (px0 < 0) px0 = 0;
  int px1 = x0 + w + TEXT_PANEL_PAD;      if (px1 > SCREEN_W) px1 = SCREEN_W;
  int py0 = ty - TEXT_PANEL_PAD;          if (py0 < y0) py0 = y0;
  int py1 = ty + h + TEXT_PANEL_PAD;      if (py1 > y0 + BAND_H) py1 = y0 + BAND_H;
  if (px0 >= px1 || py0 >= py1) return;
  for (int yy = py0; yy < py1; yy++) {
    uint16_t *p = &fbBand[(yy - y0) * SCREEN_W];
    for (int xx = px0; xx < px1; xx++) p[xx] = 0x0000;   // pure black
  }
}

// Stamp the rows of "WIN!!!" that fall inside band [y0, y0+BAND_H).
static void drawWinText(int y0) {
  fillTextPanel(y0, WIN_TX0, WIN_TY0, WIN_TEXT_W, WIN_TEXT_H);
  for (uint8_t ci = 0; ci < 6; ci++) {
    const uint8_t *g = WIN_GLYPHS[ci];
    int cx0 = WIN_TX0 + ci * (5 + 1) * WIN_SCALE;
    for (int r = 0; r < 7; r++) {
      int sy0 = WIN_TY0 + r * WIN_SCALE;
      if (sy0 >= y0 + BAND_H || sy0 + WIN_SCALE <= y0) continue;
      uint8_t bits = g[r];
      for (int col = 0; col < 5; col++) {
        if (!(bits & (1 << (4 - col)))) continue;
        int sx0 = cx0 + col * WIN_SCALE;
        for (int dy = 0; dy < WIN_SCALE; dy++) {
          int sy = sy0 + dy;
          if (sy < y0 || sy >= y0 + BAND_H) continue;
          uint16_t *p = &fbBand[(sy - y0) * SCREEN_W];
          for (int dx = 0; dx < WIN_SCALE; dx++) {
            int sx = sx0 + dx;
            if (sx >= 0 && sx < SCREEN_W) p[sx] = OVERLAY_COLOR;
          }
        }
      }
    }
  }
}

/* ============================== RENDERING ================================= */

// Draw one hole (dark floor + 1px rim) if it overlaps band [y0, y0+BAND_H).
// Used for the classic/maze goal hole and the sumo mode's rim sink-holes.
static void drawHole(int y0, float hx, float hy, float hr, uint16_t fillC, uint16_t rimC) {
  float rIn = hr - 1.0f, rOut = hr + 1.0f;
  int x0 = (int)(hx - rOut) - 1;  if (x0 < 0) x0 = 0;
  int x1 = (int)(hx + rOut) + 1;  if (x1 > SCREEN_W - 1) x1 = SCREEN_W - 1;
  int yy0 = (int)(hy - rOut) - 1; if (yy0 < y0) yy0 = y0;
  int yy1 = (int)(hy + rOut) + 1; if (yy1 > y0 + BAND_H - 1) yy1 = y0 + BAND_H - 1;
  if (yy0 > yy1 || x0 > x1) return;
  for (int yy = yy0; yy <= yy1; yy++) {
    float dy = (float)yy - hy;
    uint16_t *p = &fbBand[(yy - y0) * SCREEN_W];
    for (int xx = x0; xx <= x1; xx++) {
      float dx = (float)xx - hx;
      float d2 = dx * dx + dy * dy;
      if (d2 <= rIn * rIn) p[xx] = fillC;
      else if (d2 <= rOut * rOut) p[xx] = rimC;
    }
  }
}

// --- Rush HUD glyphs: a minimal 5x7 set (digits, the letters the result and
// intro lines need, plus space / : / . / ! //). Bit 4 is the LEFTMOST column.
static const uint8_t RG_0[7] = { 0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110 };
static const uint8_t RG_1[7] = { 0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 };
static const uint8_t RG_2[7] = { 0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111 };
static const uint8_t RG_3[7] = { 0b01110, 0b10001, 0b00001, 0b01110, 0b00001, 0b10001, 0b01110 };
static const uint8_t RG_4[7] = { 0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010 };
static const uint8_t RG_5[7] = { 0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110 };
static const uint8_t RG_6[7] = { 0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110 };
static const uint8_t RG_7[7] = { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000 };
static const uint8_t RG_8[7] = { 0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110 };
static const uint8_t RG_9[7] = { 0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100 };
static const uint8_t RG_B[7] = { 0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110 };
static const uint8_t RG_E[7] = { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111 };
static const uint8_t RG_G[7] = { 0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01110 };
static const uint8_t RG_I[7] = { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111 };
static const uint8_t RG_M[7] = { 0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001 };
static const uint8_t RG_N[7] = { 0b10001, 0b11001, 0b10101, 0b10101, 0b10011, 0b10001, 0b10001 };
static const uint8_t RG_S[7] = { 0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110 };
static const uint8_t RG_T[7] = { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100 };
static const uint8_t RG_W[7] = { 0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001 };
static const uint8_t RG_SPACE[7] = { 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000 };
static const uint8_t RG_COLON[7] = { 0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b00000 };
static const uint8_t RG_DOT[7] = { 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00100, 0b00100 };
static const uint8_t RG_SLASH[7] = { 0b00001, 0b00010, 0b00010, 0b00100, 0b01000, 0b01000, 0b10000 };
static const uint8_t RG_BANG[7] = { 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00000, 0b00100 };
// Letters needed by the round-start intro lines (PREVIOUS BEST / NO BEST YET /
// GET READY); same 5x7 style as the set above.
static const uint8_t RG_A[7] = { 0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 };
static const uint8_t RG_D[7] = { 0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110 };
static const uint8_t RG_O[7] = { 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 };
static const uint8_t RG_P[7] = { 0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000 };
static const uint8_t RG_R[7] = { 0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001 };
static const uint8_t RG_U[7] = { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 };
static const uint8_t RG_V[7] = { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100 };
static const uint8_t RG_Y[7] = { 0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100 };

static const uint8_t *const RG_DIGITS[10] = {
  RG_0, RG_1, RG_2, RG_3, RG_4, RG_5, RG_6, RG_7, RG_8, RG_9
};

// Map one character to its 5x7 bitmap; unknown characters render as spaces.
static const uint8_t *rushGlyph(char c) {
  if (c >= '0' && c <= '9') return RG_DIGITS[c - '0'];
  switch (c) {
    case 'A': return RG_A;
    case 'B': return RG_B;
    case 'D': return RG_D;
    case 'E': return RG_E;
    case 'G': return RG_G;
    case 'I': return RG_I;
    case 'M': return RG_M;
    case 'N': return RG_N;
    case 'O': return RG_O;
    case 'P': return RG_P;
    case 'R': return RG_R;
    case 'S': return RG_S;
    case 'T': return RG_T;
    case 'U': return RG_U;
    case 'V': return RG_V;
    case 'W': return RG_W;
    case 'Y': return RG_Y;
    case ':': return RG_COLON;
    case '.': return RG_DOT;
    case '/': return RG_SLASH;
    case '!': return RG_BANG;
    default:  return RG_SPACE;
  }
}

// Pixel width of a string at scale sc (5 px glyph + 1 px gap per character).
static int textWidth(const char *s, int sc) {
  int n = 0;
  while (s[n]) n++;
  return n > 0 ? (n * 6 - 1) * sc : 0;
}

// Stamp a rushGlyph()-compatible string into the current render band, with the
// same band clipping the banner text uses. (tx, ty) = top-left pixel, sc = scale.
static void stampText(int y0, const char *s, int tx, int ty, int sc, uint16_t color) {
  const char *p = s;
  int cx = tx;
  while (*p) {
    const uint8_t *bits = rushGlyph(*p);
    for (int r = 0; r < 7; r++) {
      int sy0 = ty + r * sc;
      if (sy0 >= y0 + BAND_H || sy0 + sc <= y0) continue;   // glyph row outside band
      for (int dy = 0; dy < sc; dy++) {
        int sy = sy0 + dy;
        if (sy < y0 || sy >= y0 + BAND_H) continue;
        uint16_t *pRow = &fbBand[(sy - y0) * SCREEN_W];
        for (int col = 0; col < 5; col++) {
          if (!(bits[r] & (1 << (4 - col)))) continue;
          for (int dx = 0; dx < sc; dx++) {
            int sx = cx + col * sc + dx;
            if (sx >= 0 && sx < SCREEN_W) pRow[sx] = color;
          }
        }
      }
    }
    cx += (5 + 1) * sc;
    p++;
  }
}

// Format milliseconds as M:SS.T (tenths of a second), e.g. 75430 -> "1:15.4".
static void formatTime(uint32_t ms, char *buf) {
  uint32_t tenths = (ms + 50UL) / 100UL;
  uint32_t t = tenths % 10UL;
  uint32_t s = (tenths / 10UL) % 60UL;
  uint32_t m = tenths / 600UL;
  snprintf(buf, 12, "%lu:%02lu.%lu", (unsigned long)m, (unsigned long)s, (unsigned long)t);
}

// Draw a gem as a filled diamond (L1 norm) in the current band.
static void drawGemDiamond(int y0, float gx, float gy, float gr, uint16_t color) {
  int x0 = (int)(gx - gr) - 1;  if (x0 < 0) x0 = 0;
  int x1 = (int)(gx + gr) + 1;  if (x1 > SCREEN_W - 1) x1 = SCREEN_W - 1;
  int yy0 = (int)(gy - gr) - 1; if (yy0 < y0) yy0 = y0;
  int yy1 = (int)(gy + gr) + 1; if (yy1 > y0 + BAND_H - 1) yy1 = y0 + BAND_H - 1;
  if (yy0 > yy1 || x0 > x1) return;
  for (int yy = yy0; yy <= yy1; yy++) {
    float dy = (float)yy - gy;
    uint16_t *p = &fbBand[(yy - y0) * SCREEN_W];
    for (int xx = x0; xx <= x1; xx++) {
      float dx = (float)xx - gx;
      if (fabsf(dx) + fabsf(dy) <= gr) p[xx] = color;
    }
  }
}

// Rush result banner (replaces WIN!!! when a rush round is celebrated):
// red final time, best time, and either NEW BEST! or the gem tally -- all on
// a solid black panel so they stay readable over the busy game field.
static void drawRushResult(int y0) {
  char tbuf[12], bbuf[12], line[24], last[24];
  formatTime(rushFinalMs, tbuf);
  formatTime(rushBestMs, bbuf);

  // Lines: final time (y=72, sc3), BEST (y=104, sc2), NEW BEST!/GEMS (y=128,
  // sc2). The widest line sets the panel width; the block spans y 72..142.
  snprintf(line, sizeof(line), "BEST %s", bbuf);
  int wMax = textWidth(tbuf, 3);
  if (textWidth(line, 2) > wMax) wMax = textWidth(line, 2);
  if (rushNewBest) {
    snprintf(last, sizeof(last), "NEW BEST!");
  } else {
    uint8_t taken = 0;
    for (uint8_t g = 0; g < rushGemCount; g++) if (rushGemTaken[g]) taken++;
    snprintf(last, sizeof(last), "GEMS %u/%u", (unsigned)taken, (unsigned)rushGemCount);
  }
  if (textWidth(last, 2) > wMax) wMax = textWidth(last, 2);
  fillTextPanel(y0, (SCREEN_W - wMax) / 2, 72, wMax, 70);

  stampText(y0, tbuf, (SCREEN_W - textWidth(tbuf, 3)) / 2, 72, 3, OVERLAY_COLOR);
  stampText(y0, line, (SCREEN_W - textWidth(line, 2)) / 2, 104, 2, OVERLAY_COLOR);
  stampText(y0, last, (SCREEN_W - textWidth(last, 2)) / 2, 128, 2, OVERLAY_COLOR);
}

void renderFrame() {
  const uint16_t *pal = activePal;

  for (int b = 0; b < NUM_BANDS; b++) {
    int y0 = b * BAND_H;

    // 1) Clear the band to black (BG_COLOR == 0x0000) and stamp the
    //    precomputed border-ring points for this band.
    memset(fbBand, 0, sizeof(fbBand));
    uint16_t *row = fbBand;
    for (uint16_t k = 0; k < ringCnt[b]; k++) row[ringPts[b][k]] = FRAME_COLOR;

    // 2) Holes (drawn under the marbles, so a marble rolling over the edge
    //    stays visible). Classic/maze use the single goal hole (green exit in
    //    maze mode); sumo mode draws its ring of red rim sink-holes instead.
    if (!sumoMode && !rushMode && holeR > 0.0f) {
      uint16_t fillC = mazeMode ? EXIT_FILL : HOLE_FILL;
      uint16_t rimC  = mazeMode ? EXIT_RIM  : HOLE_RIM;
      drawHole(y0, holeX, holeY, holeR, fillC, rimC);
    }
    if (sumoMode) {
      for (uint8_t h = 0; h < sumoHoleCount; h++)
        drawHole(y0, sumoHoleX[h], sumoHoleY[h], sumoHoleR[h], SUMO_HOLE_FILL, SUMO_HOLE_RIM);
    }

    // 2b) Rush mode: the goal hole (green, center), the sink holes (red rim)
    //     and the cosmetic gems -- drawn under the pegs and marbles.
    if (rushMode) {
      drawHole(y0, holeX, holeY, holeR, EXIT_FILL, EXIT_RIM);
      for (uint8_t h = 0; h < rushHoleCount; h++)
        drawHole(y0, rushHoleX[h], rushHoleY[h], RUSH_HOLE_R, SUMO_HOLE_FILL, SUMO_HOLE_RIM);
      for (uint8_t g = 0; g < rushGemCount; g++)
        if (!rushGemTaken[g])
          drawGemDiamond(y0, rushGemX[g], rushGemY[g], RUSH_GEM_R, RUSH_GEM_COLOR);
    }

    // 3) The static pegs: solid white circles.
    for (uint16_t i = 0; i < obsCount; i++) {
      float r = obsR[i], r2 = r * r;
      int x0 = (int)(obsX[i] - r) - 1;  if (x0 < 0) x0 = 0;
      int x1 = (int)(obsX[i] + r) + 1;  if (x1 > SCREEN_W - 1) x1 = SCREEN_W - 1;
      int yy0 = (int)(obsY[i] - r) - 1; if (yy0 < y0) yy0 = y0;
      int yy1 = (int)(obsY[i] + r) + 1; if (yy1 > y0 + BAND_H - 1) yy1 = y0 + BAND_H - 1;
      if (yy0 > yy1 || x0 > x1) continue;
      for (int yy = yy0; yy <= yy1; yy++) {
        float dy = (float)yy - obsY[i];
        uint16_t *p = &fbBand[(yy - y0) * SCREEN_W];
        for (int xx = x0; xx <= x1; xx++) {
          float dx = (float)xx - obsX[i];
          if (dx * dx + dy * dy <= r2) p[xx] = PEG_COLOR;
        }
      }
    }

    // 4) Stamp this band's share of the marbles as filled circles.
    //    (Each center is clamped to WALL_INNER - radius, so edges reach at
    //     most 115 px -- never touching the ring at 115.5 px.)
    for (uint8_t i = 0; i < ballCount; i++) {
      // Sumo mode: ball 0 is the player -- draw it white so it stands out.
      uint16_t c = (sumoMode && i == 0) ? SUMO_PLAYER_COLOR : pal[bShade[i] - 1];
      float bx = bX[i], by = bY[i];
      float r = (float)bR[i], r2 = r * r;
      int x0 = (int)(bx - r) - 1;  if (x0 < 0) x0 = 0;
      int x1 = (int)(bx + r) + 1;  if (x1 > SCREEN_W - 1) x1 = SCREEN_W - 1;
      int yy0 = (int)(by - r) - 1; if (yy0 < y0) yy0 = y0;
      int yy1 = (int)(by + r) + 1; if (yy1 > y0 + BAND_H - 1) yy1 = y0 + BAND_H - 1;
      if (yy0 > yy1 || x0 > x1) continue;   // marble fully outside this band
      for (int yy = yy0; yy <= yy1; yy++) {
        float dy = (float)yy - by;
        uint16_t *p = &fbBand[(yy - y0) * SCREEN_W];
        for (int xx = x0; xx <= x1; xx++) {
          float dx = (float)xx - bx;
          if (dx * dx + dy * dy <= r2) p[xx] = c;
        }
      }
    }

    // 4b) Rush live timer (top center); hidden during the intro and while the
    //     result banner shows -- the clock has not started yet then.
    if (rushMode && !winActive && !rushIntro) {
      char tbuf[12];
      formatTime(millis() - rushStartMs + rushPenaltyMs, tbuf);
      int tw = textWidth(tbuf, 2);
      fillTextPanel(y0, (SCREEN_W - tw) / 2, 14, tw, 14);   // black card behind the clock
      stampText(y0, tbuf, (SCREEN_W - tw) / 2, 14, 2, OVERLAY_COLOR);
    }

    // 4c) Rush round-start intro: first the previous best time (or NO BEST
    //     YET), then a big 5..1 countdown. loop() ends it and starts the
    //     clock; the ball stays frozen at spawn until then.
    if (rushMode && rushIntro && !winActive) {
      int32_t el = (int32_t)(millis() - rushIntroMs);
      if (el < (int32_t)RUSH_INTRO_BEST_MS) {
        // Best-time layout: block spans y 84..158 (label, time, GET READY).
        if (rushBestMs > 0) {
          char bbuf[12];
          formatTime(rushBestMs, bbuf);
          int wMax = textWidth("PREVIOUS BEST", 2);
          if (textWidth(bbuf, 3) > wMax) wMax = textWidth(bbuf, 3);
          if (textWidth("GET READY", 2) > wMax) wMax = textWidth("GET READY", 2);
          fillTextPanel(y0, (SCREEN_W - wMax) / 2, 84, wMax, 74);
          stampText(y0, "PREVIOUS BEST", (SCREEN_W - textWidth("PREVIOUS BEST", 2)) / 2, 84, 2, OVERLAY_COLOR);
          stampText(y0, bbuf, (SCREEN_W - textWidth(bbuf, 3)) / 2, 106, 3, OVERLAY_COLOR);
        } else {
          // No-best layout: block spans y 96..158.
          int wMax = textWidth("NO BEST YET", 3);
          if (textWidth("GET READY", 2) > wMax) wMax = textWidth("GET READY", 2);
          fillTextPanel(y0, (SCREEN_W - wMax) / 2, 96, wMax, 62);
          stampText(y0, "NO BEST YET", (SCREEN_W - textWidth("NO BEST YET", 3)) / 2, 96, 3, OVERLAY_COLOR);
        }
        stampText(y0, "GET READY", (SCREEN_W - textWidth("GET READY", 2)) / 2, 144, 2, OVERLAY_COLOR);
      } else {
        uint8_t digit = 5 - (uint8_t)((el - (int32_t)RUSH_INTRO_BEST_MS) / (int32_t)RUSH_INTRO_COUNT_MS);
        if (digit > 5) digit = 5;
        if (digit < 1) digit = 1;
        char dbuf[2] = { (char)('0' + digit), 0 };
        // Countdown layout: block spans y 72..139 (GET READY + big digit).
        int wMax = textWidth("GET READY", 2);
        if (textWidth(dbuf, 5) > wMax) wMax = textWidth(dbuf, 5);
        fillTextPanel(y0, (SCREEN_W - wMax) / 2, 72, wMax, 67);
        stampText(y0, "GET READY", (SCREEN_W - textWidth("GET READY", 2)) / 2, 72, 2, OVERLAY_COLOR);
        stampText(y0, dbuf, (SCREEN_W - textWidth(dbuf, 5)) / 2, 104, 5, OVERLAY_COLOR);
      }
    }

    // 5) WIN!!! banner while the round is being celebrated.
    if (winActive) {
      if (rushMode && rushFinished) drawRushResult(y0);   // rush result banner
      else                          drawWinText(y0);
    }

    // 6) One continuous SPI DMA transfer per band -> zero flicker.
    tft.pushImage(0, y0, SCREEN_W, BAND_H, fbBand);
  }
}

/* ============================ SENSOR / SERIAL ============================= */

void readTilt() {
  sensors_event_t ev;
  if (accel.getEvent(&ev)) {
    // Acceleration is in m/s^2; convert to g and apply orientation signs.
    float ax = (ev.acceleration.x / 9.80665f) * TILT_SIGN_X;
    float ay = (ev.acceleration.y / 9.80665f) * TILT_SIGN_Y;
    float az =  ev.acceleration.z / 9.80665f;
    filtGX += (ax - filtGX) * LPF_ALPHA;   // low-pass: kills sensor jitter
    filtGY += (ay - filtGY) * LPF_ALPHA;

    // ---- Shake detector ----------------------------------------------------
    // A slow low-pass tracks the gravity vector; the high-pass remainder
    // (raw - gravity) is the motion-only acceleration. While the device is
    // still or slowly tilted it stays near 0 g; a shake spikes it above
    // SHAKE_THRESHOLD_G several times per second. The first sample seeds the
    // estimate so boot never reads as motion.
    if (!shakeInit) {
      shakeGX = ax; shakeGY = ay; shakeGZ = az;
      shakeInit = true;
    }
    shakeGX += (ax - shakeGX) * SHAKE_LP_ALPHA;
    shakeGY += (ay - shakeGY) * SHAKE_LP_ALPHA;
    shakeGZ += (az - shakeGZ) * SHAKE_LP_ALPHA;
    float dx = ax - shakeGX, dy = ay - shakeGY, dz = az - shakeGZ;
    shakeAc = sqrtf(dx * dx + dy * dy + dz * dz);

    // A real shake oscillates, so its magnitude crosses the threshold on
    // several separate bursts within SHAKE_WINDOW_MS. A single transient
    // (fast tilt change, setting the board down) is one burst and never
    // triggers -- important because tilting IS the gameplay.
    uint32_t now = millis();
    bool above = shakeAc >= SHAKE_THRESHOLD_G;
    if (above && !shakeAbove) {                     // rising edge: burst start
      shakeBursts = (now - shakeBurstMs <= SHAKE_WINDOW_MS) ? shakeBursts + 1 : 1;
      shakeBurstMs = now;
    }
    shakeAbove = above;

    if (shakeBursts >= SHAKE_BURSTS && now - shakeLastMs >= SHAKE_COOLDOWN_MS) {
      if (winActive && rushMode && rushFinished) {
        // Shake during the rush result banner: instant retry of the same course.
        shakeBursts = 0;
        shakeLastMs = now;
        startRushRound();
        Serial.printf("[shake] %.2f g -> rush retry: 'The Wheel' again!\n", shakeAc);
      } else if (otaScreenDown()) {
        // Screen-down shaking is reserved for OTA: only the LONG shake
        // (OTA_SHAKE_BURSTS bursts) does anything. Shorter screen-down shakes
        // just keep counting -- they never reset the round.
        if (shakeBursts >= OTA_SHAKE_BURSTS) {
          shakeBursts = 0;
          shakeLastMs = now;
          otaRequest = true;    // enter OTA at the top of loop(): full stack,
                                // never from inside the physics call chain
        }
      } else {
        shakeBursts = 0;
        shakeLastMs = now;
        startRound();                                 // maze, sumo, rush or classic round
        if (sumoMode) {
          Serial.printf("[shake] %.2f g -> new sumo round: %u enemies to sink into %u rim holes!\n",
                        shakeAc, (unsigned)(ballCount - 1), (unsigned)sumoHoleCount);
        } else {
          Serial.printf("[shake] %.2f g -> new %s round: %u marbles, %u pegs, hole r=%.1f px\n",
                        shakeAc, modeName(), ballCount, obsCount, holeR);
        }
      }
    }
  }
}

void handleSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    switch (c) {
      case 'r': case 'R': {
        startRound();
        if (rushMode) {
          Serial.printf("[cmd] Rush round 'The Wheel': %u sink holes (+%.1f s each), %u gems. Reach the center goal!\n",
                        (unsigned)rushHoleCount, RUSH_FALL_PENALTY_MS / 1000.0f, (unsigned)rushGemCount);
        } else if (sumoMode) {
          Serial.printf("[cmd] Sumo round: %u enemies to sink into %u rim holes. Shove them all out!\n",
                        (unsigned)(ballCount - 1), (unsigned)sumoHoleCount);
        } else {
          Serial.printf("[cmd] New %s round: %u marbles, %u pegs, hole r=%.1f px.\n",
                        modeName(), ballCount, obsCount, holeR);
        }
        break;
      }
      case 'm': case 'M': {
        startMazeRound();
        Serial.printf("[cmd] Maze round: %u wall beads, exit hole r=%.1f px. Guide the ball to the green hole!\n",
                      obsCount, holeR);
        break;
      }
      case 's': case 'S': {
        startClassicRound();
        Serial.printf("[cmd] Classic round: %u marbles, %u pegs, hole r=%.1f px.\n",
                      ballCount, obsCount, holeR);
        break;
      }
      case 'u': case 'U': {
        startSumoRound();
        Serial.printf("[cmd] Sumo round: %u enemies to sink into %u rim holes. Shove them all out!\n",
                      (unsigned)(ballCount - 1), (unsigned)sumoHoleCount);
        break;
      }
      case 'h': case 'H': {
        startRushRound();
        Serial.printf("[cmd] Rush round 'The Wheel': %u sink holes (+%.1f s each), %u gems, goal r=%.1f px. Reach the center!\n",
                      (unsigned)rushHoleCount, RUSH_FALL_PENALTY_MS / 1000.0f, (unsigned)rushGemCount, holeR);
        break;
      }
      case 'c': case 'C': {
        paletteIdx = (uint8_t)((paletteIdx + 1) & 3);
        memcpy(activePal, PALETTES[paletteIdx], sizeof(activePal));
        // Re-roll every marble's shade so the change is visible at once.
        for (uint8_t i = 0; i < ballCount; i++) bShade[i] = (uint8_t)(random(4) + 1);
        Serial.printf("[cmd] Palette: %s\n", PALETTE_NAMES[paletteIdx]);
        break;
      }
      case 'o': case 'O':
        Serial.println("[cmd] OTA requested -> entering on the next loop pass.");
        otaRequest = true;
        break;
      case '1': case '3': case '0': {
        // Live rotation switch, no reflash: 1 = 90 deg CW, 3 = 90 deg CCW,
        // 0 = portrait. setRotationRGB() rewrites MADCTL (orientation bits,
        // BGR cleared -- see its note above) for the next frame; the 240x240
        // square panel needs no geometry changes.
        uint8_t rot = (c == '1') ? 1 : ((c == '3') ? 3 : 0);
        setRotationRGB(rot);
        Serial.printf("[cmd] Screen rotation -> %u.\n", rot);
        break;
      }
      case '+':
        if (sumoMode) {
          Serial.println("[cmd] Sumo mode has a fixed roster (1 you + enemies).");
        } else if (mazeMode) {
          Serial.println("[cmd] Maze mode plays with a single ball.");
        } else if (rushMode) {
          Serial.println("[cmd] Rush mode plays with a single ball.");
        } else if (ballCount < MAX_BALLS) {
          placeBall(ballCount, 30.0f);
          ballCount++;
          Serial.printf("[cmd] Marbles: %u\n", ballCount);
        } else {
          Serial.printf("[cmd] Already at max (%u).\n", MAX_BALLS);
        }
        break;
      case '-':
        if (sumoMode) {
          Serial.println("[cmd] Sumo mode has a fixed roster (1 you + enemies).");
        } else if (mazeMode) {
          Serial.println("[cmd] Maze mode plays with a single ball.");
        } else if (rushMode) {
          Serial.println("[cmd] Rush mode plays with a single ball.");
        } else if (ballCount > 0) {
          ballCount--;
          Serial.printf("[cmd] Marbles: %u\n", ballCount);
        } else {
          Serial.println("[cmd] No marbles to remove.");
        }
        break;
      default:
        break;   // ignore anything else
    }
  }
}

/* =================================== OTA ===================================
 * Web-based firmware update. Entered by a long shake with the screen down, or
 * by the 'o' serial command. Serves an upload page on the open access point
 * OTA_SSID and streams the
 * uploaded .bin into the inactive OTA slot. The game loop is suspended while
 * OTA is active; 'x' over serial (or the timeout) cancels and resumes it. */

// The upload page: minimal HTML+JS with a progress bar. POSTs the selected
// file as multipart form-data field "update" to /update.
static const char OTA_PAGE[] =
  "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width'>"
  "<title>Marbles OTA</title><style>"
  "body{font-family:sans-serif;background:#111;color:#eee;text-align:center;padding-top:36px}"
  "input{margin:12px;padding:8px}button{padding:10px 26px;font-size:16px;cursor:pointer}"
  "#bar{width:80%;max-width:420px;height:18px;margin:18px auto;background:#333;border-radius:9px;display:none}"
  "#fill{height:100%;width:0;background:#4CAF50;border-radius:9px;transition:width .1s}"
  "</style></head><body>"
  "<h2>Marbles OTA</h2>"
  "<p>Firmware upload &mdash; choose the app <b>.bin</b> file.</p>"
  "<form id='f'><input type='file' id='file' accept='.bin'><br>"
  "<button type='submit'>Upload</button></form>"
  "<div id='bar'><div id='fill'></div></div><p id='st'></p>"
  "<script>"
  "document.getElementById('f').onsubmit=function(e){"
  "e.preventDefault();"
  "var f=document.getElementById('file').files[0];"
  "if(!f){alert('Choose a .bin file first');return false;}"
  "var fd=new FormData();fd.append('update',f,f.name);"
  "var bar=document.getElementById('bar'),fill=document.getElementById('fill'),st=document.getElementById('st');"
  "bar.style.display='block';fill.style.width='0';st.textContent='Uploading...';"
  "var x=new XMLHttpRequest();"
  "x.upload.onprogress=function(ev){if(ev.lengthComputable){fill.style.width=(100*ev.loaded/ev.total).toFixed(0)+'%';}};"
  "x.onload=function(){st.textContent=(x.status==200)?'Done - rebooting...':'Upload failed (HTTP '+x.status+')';};"
  "x.onerror=function(){st.textContent='Upload failed - is the board still on?';};"
  "x.open('POST','/update');x.send(fd);"
  "return false;};</script>"
  "</body></html>";

// Learn which way is "screen down" from the gravity vector. Assumes the board
// lies FLAT, SCREEN UP at power-on: the accelerometer then reads ~1 g along
// the screen normal, so the screen-down direction is simply its opposite.
// Called once from setup().
void calibrateScreenDown() {
  float ax = 0.0f, ay = 0.0f, az = 0.0f;
  int got = 0;
  for (int i = 0; i < 32; i++) {
    sensors_event_t ev;
    if (accel.getEvent(&ev)) {
      ax += (ev.acceleration.x / 9.80665f) * TILT_SIGN_X;
      ay += (ev.acceleration.y / 9.80665f) * TILT_SIGN_Y;
      az +=  ev.acceleration.z / 9.80665f;
      got++;
    }
    delay(10);
  }
  if (got == 0) return;                    // sensor dead: keep the default vector
  ax /= got; ay /= got; az /= got;
  float mag = sqrtf(ax * ax + ay * ay + az * az);
  if (mag < 0.6f) {
    // Board was not lying flat at boot (or was moved during calibration):
    // fall back to assuming the Z axis is the screen normal.
    otaDownVec[0] = 0.0f;
    otaDownVec[1] = 0.0f;
    otaDownVec[2] = (az >= 0.0f) ? -1.0f : 1.0f;
    Serial.println("[ota] WARNING: board was not flat at boot - screen-down assumed on the Z axis.");
  } else {
    otaDownVec[0] = -ax / mag;
    otaDownVec[1] = -ay / mag;
    otaDownVec[2] = -az / mag;
  }
  Serial.printf("[ota] Screen-down vector calibrated: (%+.2f, %+.2f, %+.2f); boot gravity (%+.2f, %+.2f, %+.2f) g.\n",
                otaDownVec[0], otaDownVec[1], otaDownVec[2], ax, ay, az);
}

// True when the low-pass gravity estimate points mostly along the calibrated
// screen-down direction -- i.e. the display faces the floor. Tells the OTA
// shake (screen down) apart from a normal round shake (any other orientation).
bool otaScreenDown() {
  float mag = sqrtf(shakeGX * shakeGX + shakeGY * shakeGY + shakeGZ * shakeGZ);
  if (mag < 1e-4f) return false;
  float dot = (shakeGX * otaDownVec[0] + shakeGY * otaDownVec[1] + shakeGZ * otaDownVec[2]) / mag;
  return dot >= OTA_DOWN_DOT;
}

// GET / -> the upload page.
void handleOtaRoot() {
  otaServer.send(200, "text/html", OTA_PAGE);
}

// POST /update upload callback: streams the firmware into the OTA slot.
void handleOtaUpload() {
  HTTPUpload& upload = otaServer.upload();
  if (upload.status == UPLOAD_FILE_START) {
    // NOTE: upload.totalSize is always 0 at UPLOAD_FILE_START - the WebServer
    // multipart parser fires this callback before any body bytes have been
    // read - and Update.begin(0) rejects the size (UPDATE_ERROR_SIZE), which
    // is what made every upload fail with HTTP 500. Reserve the whole OTA
    // slot instead; Update.end(true) finalises with the actual byte count.
    Serial.printf("[ota] Upload started: %s\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
      Serial.println("[ota] Update.begin() failed:");
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Serial.println("[ota] Update.write() failed:");
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!Update.end(true)) {
      Serial.println("[ota] Update.end() failed:");
      Update.printError(Serial);
    }
  }
}

// POST /update request handler: runs once the upload has finished; replies to
// the browser and flags the reboot into the new firmware.
void handleOtaUpdate() {
  if (Update.hasError()) {
    otaServer.send(500, "text/plain", "Update FAILED");
    Serial.println("[ota] Upload finished with errors; staying in OTA mode.");
  } else {
    otaServer.send(200, "text/plain", "Update OK - rebooting");
    Serial.printf("[ota] Update OK: %u bytes written to the OTA slot.\n",
                  (unsigned)Update.size());
    otaRestart = true;
  }
}

// One centered text line of the OTA status screen. GLCD font advance is
// 6 px per char, scaled by the text size.
void drawOtaLine(const char *s, int y, uint8_t size, uint16_t color) {
  tft.setTextColor(color);
  tft.setTextSize(size);
  int w = (int)strlen(s) * 6 * size;
  tft.drawString(s, (SCREEN_W - w) / 2, y);
}

// Static OTA status screen: title, access-point name, IP, hint. Drawn once on
// entry; the screen stays put while OTA runs (the game loop is suspended).
void drawOtaScreen(const char *l1, const char *l2, const char *l3) {
  tft.fillScreen(BG_COLOR);
  tft.drawCircle(SCREEN_W / 2, SCREEN_H / 2, 117, FRAME_COLOR);
  drawOtaLine(l1,  68, 2, 0xFFFF);   // "OTA MODE"
  drawOtaLine(l2, 102, 2, 0xFFE0);   // SSID
  drawOtaLine(l3, 132, 2, 0x07FF);   // IP address
  drawOtaLine("open the IP in a browser", 166, 1, 0x8410);
}

// Enters OTA mode: suspends the game, starts the access point + web server.
void enterOtaMode() {
  otaActive   = true;
  otaRestart  = false;
  otaDeadline = millis() + OTA_TIMEOUT_MS;
  Serial.println("[ota] OTA request accepted -> entering OTA mode.");
  Serial.printf("[ota] Free heap before WiFi init: %u bytes.\n", (unsigned)ESP.getFreeHeap());
  drawOtaScreen("OTA MODE", "starting wifi...", "");

  WiFi.mode(WIFI_AP);
  Serial.println("[ota] Radio in AP mode; starting the access point...");
  if (!WiFi.softAP(OTA_SSID)) {
    Serial.println("[ota] WiFi.softAP() failed -- returning to the game.");
    WiFi.mode(WIFI_OFF);
    otaActive = false;
    return;
  }
  IPAddress ip = WiFi.softAPIP();
  char ipStr[20];
  snprintf(ipStr, sizeof(ipStr), "%u.%u.%u.%u",
           (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);

  otaServer.on("/", HTTP_GET, handleOtaRoot);
  otaServer.on("/update", HTTP_POST, handleOtaUpdate, handleOtaUpload);
  otaServer.begin();
  Serial.printf("[ota] Web server listening on port 80 (free heap %u bytes).\n",
                (unsigned)ESP.getFreeHeap());

  drawOtaScreen("OTA MODE", OTA_SSID, ipStr);
  Serial.printf("[ota] Access point '%s' (open) live at http://%s\n", OTA_SSID, ipStr);
  Serial.println("[ota] Connect to it, browse there, upload the app .bin (app_write_at_0x010000.bin).");
  Serial.printf("[ota] Auto-cancels after %lu s; send 'x' over serial to cancel now.\n",
                (unsigned long)(OTA_TIMEOUT_MS / 1000));
}

// Leaves OTA mode: powers the radio down, resumes the game unchanged.
void exitOtaMode(const char *why) {
  otaActive   = false;
  otaRestart  = false;
  otaServer.stop();
  WiFi.mode(WIFI_OFF);
  shakeInit   = false;    // re-seed the gravity estimate from the next sample
  shakeAbove  = false;
  shakeBursts = 0;
  Serial.printf("[ota] Leaving OTA mode (%s) -- back to the game.\n", why);
}

// One OTA-mode iteration: serve the web client, watch for timeout/cancel.
void runOtaMode() {
  if (otaRestart) {
    delay(300);                    // let the HTTP reply finish flushing
    Serial.println("[ota] Rebooting into the new firmware...");
    ESP.restart();
  }
  if ((int32_t)(millis() - otaDeadline) >= 0) { exitOtaMode("timeout"); return; }
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == 'x' || c == 'X') { exitOtaMode("cancelled"); return; }
  }
  otaServer.handleClient();
  delay(2);
}

/* ================================ SETUP =================================== */

void setup() {
  Serial.begin(115200);
  delay(300);                       // let the USB-serial chip settle
  randomSeed(esp_random());

  Serial.println();
  Serial.println("=== Tilt Marbles - ESP32 + GC9A01 240x240 + ADXL345 (shake) ===");

  // ---- Display -------------------------------------------------------------
  tft.begin();
  setRotationRGB(SCREEN_ROTATION); // 90 deg CW: matches the new case orientation
                                   // (setRotationRGB also clears the MADCTL BGR
                                   //  bit the stock GC9A01 driver hard-codes --
                                   //  without it red renders blue on this panel)
  tft.fillScreen(BG_COLOR);
  Serial.println("[init] GC9A01 display OK (SPI: SCLK=18 MOSI=23 CS=5 DC=2 RST=4).");

  // ---- Accelerometer ---------------------------------------------------------
  Wire.begin(I2C_SDA, I2C_SCL, 400000);

  // Scan the whole I2C address space so a wrong wiring/address shows up
  // immediately instead of hanging silently.
  Serial.print("[init] Scanning I2C bus (SDA=13, SCL=22)... ");
  uint8_t found = 0;
  for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission(false) == 0) {
      Serial.printf("0x%02X ", addr);
      found++;
    }
  }
  Serial.println(found ? "" : "(none)");

  uint8_t accelAddr = ADXL_ADDR;
  Wire.beginTransmission(ADXL_ADDR);
  if (Wire.endTransmission() != 0) {
    Wire.beginTransmission(0x54);          // try the alternate address
    if (Wire.endTransmission() == 0) accelAddr = 0x54;
  }

  if (!accel.begin(accelAddr)) {
    Serial.println("[HALT] ADXL345 not found at 0x53/0x54.");
    Serial.println("[HALT] Check SDA=GPIO13, SCL=GPIO22, 3V3 power, and the");
    Serial.println("[HALT] Adafruit ADXL345 library. Reset after fixing.");
    while (true) { delay(500); }            // stop here; do not run blind
  }
  accel.setRange(ADXL345_RANGE_2_G);        // most sensitivity for tilt
  accel.setDataRate(ADXL345_DATARATE_50_HZ);
  Serial.printf("[init] ADXL345 OK at 0x%02X (±2 g, 50 Hz).\n", accelAddr);

  // ---- OTA trigger calibration ------------------------------------------------
  // Learn which way is "screen down" from the gravity vector. Leave the board
  // lying FLAT, SCREEN UP until the calibrated-vector line appears.
  calibrateScreenDown();

  // ---- Border ring ------------------------------------------------------------
  buildRing();
  uint16_t ringTotal = 0;
  for (int b = 0; b < NUM_BANDS; b++) ringTotal += ringCnt[b];
  Serial.printf("[init] Ring: %u border pixels precomputed across %d bands.\n",
                ringTotal, NUM_BANDS);

  // Shake detector needs no calibration: the gravity estimate seeds itself
  // from the first ADXL345 sample inside readTilt().
  Serial.printf("[init] Shake-to-start armed: %d bursts >= %.2f g within %d ms -> new round (%d ms cooldown).\n",
                SHAKE_BURSTS, SHAKE_THRESHOLD_G, SHAKE_WINDOW_MS, SHAKE_COOLDOWN_MS);
  Serial.printf("[init] OTA trigger: %d bursts with the screen DOWN -> open WiFi '%s' + web upload at the IP shown on screen ('x' over serial cancels).\n",
                OTA_SHAKE_BURSTS, OTA_SSID);

  // ---- Rush best time (NVS) ----------------------------------------------------
  rushPrefs.begin("rush", true);                  // read-only
  rushBestMs = rushPrefs.getUInt("best", 0);      // 0 = no record yet
  rushPrefs.end();
  if (rushBestMs > 0) {
    char bbuf[12];
    formatTime(rushBestMs, bbuf);
    Serial.printf("[init] Rush best time so far: %s.\n", bbuf);
  } else {
    Serial.println("[init] Rush best time: none yet -- beat 'The Wheel' to set one.");
  }

  // ---- First round: classic marbles (hole + pegs + marbles) ------------------
  memcpy(activePal, PALETTES[paletteIdx], sizeof(activePal));   // start: Desert Gold
  placeHole();
  placeObstacles();
  seedBalls(START_BALLS);
  Serial.printf("[init] Free heap: %u bytes.\n", (unsigned)ESP.getFreeHeap());
  Serial.printf("[init] Round 1: %u marbles, %u pegs, hole r=%.1f px. Tilt the marbles into the hole!\n",
                ballCount, obsCount, holeR);
  Serial.printf("[init] Shake the device for a new round: %d%% classic marbles, %d%% single-ball maze, %d%% sumo ring-out, %d%% rush 'The Wheel'.\n",
                100 - MAZE_CHANCE_PERCENT - SUMO_CHANCE_PERCENT - RUSH_CHANCE_PERCENT, MAZE_CHANCE_PERCENT, SUMO_CHANCE_PERCENT, RUSH_CHANCE_PERCENT);
  Serial.println("[init] Commands: 'r'=new round  'm'=maze  's'=marbles  'u'=sumo  'h'=rush  'c'=palette  '+'/'-'=marbles  '0'/'1'/'3'=rotation  'o'=OTA mode.");
  Serial.println("---------------------------------------------------------------");

  lastFpsMs = millis();
}

/* ================================= LOOP =================================== */

void loop() {
  // OTA requests (long screen-down shake, or the 'o' serial command) are handled
  // HERE, at full loop() stack depth -- never from inside the physics call chain,
  // and before any rendering, so the OTA screen is never overwritten by a game frame.
  if (otaRequest) { otaRequest = false; enterOtaMode(); }
  if (otaActive) { runOtaMode(); return; }   // OTA mode: web server only, game frozen
  handleSerial();
  readTilt();

  // Rush intro (best-time card + 5..1 countdown) ends -> release the ball and
  // start the clock. Physics stays frozen until then (see physicsStep()).
  if (rushIntro && (int32_t)(millis() - rushIntroMs) >=
                     (int32_t)(RUSH_INTRO_BEST_MS + 5 * RUSH_INTRO_COUNT_MS)) {
    rushIntro = false;
    rushStartMs = millis();
    Serial.println("[rush] Countdown done -- GO! Clock started.");
  }

  physicsStep();

  // Round won -> WIN!!! banner, then a fresh round with a random mode. Classic
  // and maze win when the last ball is sunk; in sumo the immune player stays
  // on the field, so sumo wins when only the player remains.
  bool roundWon = sumoMode ? (ballCount <= 1) : (ballCount == 0);
  if (!winActive && roundWon) {
    winActive = true;
    winUntil = millis() + WIN_HOLD_MS;
    if (sumoMode) Serial.println("[game] WIN!!! all enemies sunk -- new round in 2 s.");
    else if (mazeMode) Serial.println("[game] WIN!!! maze solved -- new round in 2 s.");
    else          Serial.println("[game] WIN!!! all marbles in the hole -- new round in 2 s.");
  }
  if (winActive && (int32_t)(millis() - winUntil) >= 0) startRound();

  renderFrame();
  frameCount++;
  fpsCounter++;

  uint32_t now = millis();
  if (now - lastFpsMs >= 1000) {
    float fps = (float)fpsCounter * 1000.0f / (float)(now - lastFpsMs);
    Serial.printf("FPS: %5.1f | tiltX: %+6.3f g | tiltY: %+6.3f g | balls: %u | ac: %5.2f g\n",
                  fps, filtGX, filtGY, ballCount, shakeAc);
    fpsCounter = 0;
    lastFpsMs = now;
  }
}