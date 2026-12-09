TILT MAZE MARBLES — ESP32 (WEMOS LOLIN32 Lite) FLASH FILES
==========================================================
Target: ESP32-D0WDQ6, 4 MB SPI flash, GC9A01 240x240 round display.
App image built 2026-12-09 22:03 (black text panels behind every overlay —
readability fix on top of the 21:34 colour-order fix; FLASHED & VERIFIED
on hardware 2026-12-09 ~22:35 via OTA — panels confirmed working),
Arduino ESP32 core 4.0.0,
FQBN esp32:esp32:esp32 (generic ESP32 profile; the board is a WEMOS LOLIN32
Lite but every pin/setting is fixed in the sketch + TFT_eSPI User_Setup.h),
-Os, DIO / 80 MHz / 4 MB flash. Bootloader, partition table and boot_app0 are
unchanged since the first working flash (hash-verified identical across builds).
(Game: shake the case for a new round — classic many-marbles + pegs, a one-ball
random maze, a sumo ring-out, or a timed Rush run around "The Wheel".
~30% classic / ~25% maze / ~25% sumo / ~20% rush per shake.)
(OTA mode — a long shake with the screen DOWN (or the 'o' serial command)
opens the WiFi access point "marbles-ota" for wireless firmware uploads.
OTA IS VERIFIED WORKING END-TO-END as of 2026-12-09 — see the OTA section.)
(Screen rotated 90 deg CW via SCREEN_ROTATION=1 to match the new printed case.)
(I2C pins: ADXL345 on SDA=GPIO13, SCL=GPIO22 - verified working, sensor at 0x53.)


CURRENT BUILD — 2026-12-09 22:03 (black text panels behind every overlay —
readability fix; FLASHED & VERIFIED on hardware via OTA 2026-12-09 ~22:35)
--------------------------------------------------------------------------------
  User report after the 21:34 colour fix was published: "the text is very
  hard to read ... the background is contrasting very bad with the letters".
  The background is pure black, but game elements are drawn BEHIND the red
  overlay text — white pegs, coloured marbles, gems and hole rims — so the
  red letters lost their contrast wherever the field was busy. Chosen fix
  (the user's "show only a black background whenever text is shown"): every
  overlay text block now gets a solid black padded panel stamped behind it.
  - New fillTextPanel() helper paints TEXT_PANEL_PAD (3 px) of pure black
    (0x0000) into the band framebuffer around a text block, clipped to the
    band and the screen exactly like stampText(); the game stays visible
    around the panel.
  - Wired into every overlay site: the classic/maze/sumo WIN!!! banner, the
    Rush live timer (top card), the Rush intro (PREVIOUS BEST / NO BEST YET
    card and the GET READY + countdown card) and the Rush result banner
    (time / BEST / NEW BEST! / GEMS).
  - Full-screen dimming was rejected: TFT_eSPI has no alpha blending, so a
    dim pass would need dithering; the panel approach restores red-on-black
    contrast with one filled rect per text block.
  Sketch uses 1,069,416 bytes (81%); globals 92,136 bytes (28%). Built with
  the documented toolchain; bootloader / partitions / boot_app0 hash-verified
  UNCHANGED.

  App image — identical copies (exactly what the board runs now):
    flash\app_write_at_0x010000.bin
      = flash\tilt_marbles_esp32.ino.bin
      = ..\tilt_marbles_esp32-latest.bin      (project-root convenience copy)
    size:   1,069,568 bytes
    SHA256: 80E4A9779DBE93033560571A64878DFCAC583FDA53AD73F722E5475CF25D4D37

  Full 4 MB image — bootloader + partition table + boot_app0 + app merged:
    flash\tilt_marbles_esp32_FULL_4MB_write_at_0x00000.bin
      = flash\tilt_marbles_esp32.ino.merged.bin
    size:   4,194,304 bytes (0xFF-filled outside the four segments)
    SHA256: D143F1FBCCE3F1B78213B46B164B88B8BE0245B3971B61AE345146FCE8522309
    USB flashing ONLY — never upload this file over OTA.

  Flashed on hardware 2026-12-09 ~22:35 via OTA — shake hard with the screen
  down (or serial 'o'), join the "marbles-ota" access point, browse to
  http://192.168.4.1 and upload the APP image above (never the merged image).
  User confirmed every text overlay now sits on a solid black panel:
  "everything works". The image carries BOTH the 21:34 colour-order fix and
  this readability fix; flash\tilt_marbles_esp32.ino_flashed.bin now mirrors
  it (refreshed from the 21:17 image, 0AA482A4...8D7A).


PREVIOUS BUILD — 2026-12-09 21:34 (GC9A01 colour-order fix — red text
renders red; was on the board until the 22:03 OTA flash ~22:35 — red text
confirmed ~22:25 but panels absent; superseded by the 22:03 build)
--------------------------------------------------------------------------------
  The 21:17 all-red build was flashed and EVERY text overlay came up blue:
  the stock TFT_eSPI GC9A01 rotation table (TFT_Drivers\GC9A01_Rotation.h)
  hard-codes the MADCTL BGR bit (0x08) for all four rotations, and this
  panel is physically wired RGB, so the bit swaps red and blue. Diagnosis
  confirmed by the symptom: with BGR=1 red (0xF800) displays as blue while
  white (0xFFFF) is symmetric and unaffected — only the red overlays looked
  wrong ("all text is blue instead of red").
  Fix (sketch-level; library and User_Setup.h untouched): the new
  setRotationRGB() helper follows every tft.setRotation() call with a raw
  MADCTL rewrite (writecommand 0x36 + writedata) carrying the same
  orientation bits but with BGR cleared: rot0 0x00, rot1 0x60, rot2 0xC0,
  rot3 0xA0. Covers BOTH call sites — setup() (SCREEN_ROTATION 1, 90 deg
  CW) and the live serial '1'/'3'/'0' rotation switch. Orientation and
  mirroring are unchanged; only the BGR bit is dropped.
  Sketch uses 1,069,120 bytes (81%); globals 92,136 bytes (28%). Built with
  the documented toolchain; bootloader / partitions / boot_app0 hash-verified
  UNCHANGED.

  App image — identical copies (was on the board until the 22:03 flash):
    flash\app_write_at_0x010000.bin
      = flash\tilt_marbles_esp32.ino.bin
      = ..\tilt_marbles_esp32-latest.bin      (project-root convenience copy)
    size:   1,069,280 bytes
    SHA256: E8AD18726F1932709AE069B542267840B5A66638AA755A5B4F7D8A32F3CB6B3D

  Full 4 MB image — bootloader + partition table + boot_app0 + app merged:
    flash\tilt_marbles_esp32_FULL_4MB_write_at_0x00000.bin
      = flash\tilt_marbles_esp32.ino.merged.bin
    size:   4,194,304 bytes (0xFF-filled outside the four segments)
    SHA256: CB10C2BF43B23C4213019F9B5DBB5B2BD1F99F86FA0E14F701C96E540D535BDC
    USB flashing ONLY — never upload this file over OTA.

  To put it on the board: OTA — shake hard with the screen down (or serial
  'o'), join the "marbles-ota" access point, browse to http://192.168.4.1 and
  upload the APP image above (never the merged image). Until then the board
  keeps running the 21:17 build, preserved as
  flash\tilt_marbles_esp32.ino_flashed.bin.


PREVIOUS BUILD — 2026-12-09 21:17 (ALL text overlays red in every mode;
FLASHED — red rendered BLUE, root cause fixed by the 21:34 build above)
--------------------------------------------------------------------------------
  Follow-up to the 20:49 build after the first hardware look at the Rush
  intro. The countdown DIGITS were already red in the 20:49 build, but the
  text around them was not: the "GET READY" and "PREVIOUS BEST" labels were
  white, as were the classic/maze/sumo WIN!!! banner and the Rush live
  timer. User request: make ALL text overlays in ALL games red for better
  contrast against the black background.
  - WIN_COLOR (0xFFFF) and RUSH_RESULT_COLOR (0xF800) are consolidated into
    a single OVERLAY_COLOR (0xF800 red); WIN_COLOR is gone.
  - Every text site now stamps OVERLAY_COLOR: the WIN!!! banner of
    classic/maze/sumo (drawWinText), the Rush live timer, the intro labels
    ("PREVIOUS BEST", "NO BEST YET", both "GET READY" lines), the best time
    and the big countdown digit, and the whole result banner (time / BEST /
    NEW BEST! / GEMS).
  - Deliberately NOT text overlays, left white: the OTA status screen (a
    boot-time utility), the sumo player ball and the maze pegs (game pieces,
    not text).
  Sketch uses 1,069,052 bytes (81%); globals 92,136 bytes (28%). Built with
  the documented toolchain.
  Hardware outcome: the all-red code was correct, but every overlay rendered
  BLUE — the stock GC9A01 rotation table hard-codes the MADCTL BGR bit,
  which swaps red/blue on this RGB-wired panel. Fixed by the 21:34 build
  above (setRotationRGB()); this image is kept for reference only.

  App image — the copy the board ran, preserved as
  flash\tilt_marbles_esp32.ino_flashed.bin:
    size:   1,069,216 bytes
    SHA256: 0AA482A4EB96A08FA46686221EED910F80B539EF8A5ECD9E7C2F60F96C8E8D7A

  Flashed to the board by the user after this build was published. User
  report: "all text is blue instead of red" → root-caused to the driver's
  hard-coded BGR bit; fix shipped in the 21:34 build.


PREVIOUS BUILD — 2026-12-09 20:49 (Rush intro sequence + red result banner;
FLASHED & VERIFIED — superseded on the board by the 21:17 and 21:34 builds)
--------------------------------------------------------------------------------
  Rush-mode polish on top of the verified 20:14 retune (course geometry,
  physics and all game logic unchanged):
  - Every Rush round now opens with an intro sequence: the previous best time
    is shown first ("PREVIOUS BEST" + the time in red, or "NO BEST YET" on the
    first run) for ~1.8 s, then a big red 5..1 countdown ("GET READY"), and
    only when the countdown ends does the clock start. The ball stays frozen
    at the spawn point during the whole intro (physics is skipped) and the
    live timer is hidden until GO. Shake-retry during the result banner
    re-runs the intro automatically.
  - The Rush result banner (final time, BEST line, NEW BEST! / GEMS line) is
    now red (RUSH_RESULT_COLOR 0xF800) instead of white. (The 21:17 build
    extends red to every overlay in every mode.)
  - The rush HUD font gained the glyphs A D O P R U V Y needed by the intro
    wording ("PREVIOUS BEST", "NO BEST YET", "GET READY").
  Sketch uses 1,069,068 bytes (81%); globals 92,136 bytes (28%). Built with
  the documented toolchain; bootloader / partitions / boot_app0 hash-verified
  UNCHANGED.

  App image — the copy the board ran at the time, preserved as
  flash\tilt_marbles_esp32.ino_flashed.bin (that file now holds the 21:17
  image; the 20:49 image is rebuildable from git commit 9cc5703):
    size:   1,069,232 bytes
    SHA256: B8BC9F475CD0FA944B15A9E2EC8932F7C63208C48E46BC054F4C86CC706466DE

  Its 4 MB merged image (SHA256 EAC580A4...C5F9) was overwritten by the 21:17
  build's merged image in flash\; it is rebuildable from the 20:49 source
  (git commit 9cc5703) if ever needed.

  Flashed to the board via OTA on 2026-12-09 (~21:05) and confirmed working —
  the Rush intro countdown runs on hardware. User follow-up: the intro read
  as "not red" because the labels around the digits (GET READY, PREVIOUS
  BEST) and the other modes' banners were white — fixed by the 21:17
  all-red build above.


SUPERSEDED BUILD — 2026-12-09 20:14 (Rush hole/gem retune; FLASHED &
PLAYTESTED OK; replaced on the board by the 20:49 build)
--------------------------------------------------------------------------------
  Retune of the Rush course after the first hardware playtest of the 19:30
  build: the ball spawned TRAPPED — the sink hole at (103 px, 45 deg) plus
  the one at (103 px, 315 deg) blocked BOTH directions of the outer
  corridor, and a 17 px hole fully blocks a corridor that only leaves the
  ball ~9-11.5 px of center freedom. The middle/inner forward routes were
  blocked the same way (74@150, 46@270). Holes were moved OFF the clockwise
  forward route (outer 0->90, middle 90->210, inner 210->330) and OFF the
  checkpoint respawns so they only punish overshooting a ring gap or going
  the wrong way; two gems that had become unreachable (enclosed between
  holes) were moved to reachable spots. New hole table: (103,140) (103,315)
  (74,250) (74,30) (46,30); new gem table: (103,340) (74,230) (74,120)
  (46,150) (46,300). Everything else is identical to the 19:30 Rush build.
  Built with the documented toolchain; bootloader / partitions / boot_app0
  hash-verified UNCHANGED. The OTA spot-check marker is present (fixed
  form, no byte count; broken form absent).

  App image (1,068,384 bytes, SHA256
  99F141C51D7556A63DE5E3474DAD2EE397FD4FA3993993106041A7B3DAFA6BD2) and its
  4 MB merged image (SHA256 F9A6CFC2...D58) are NO LONGER on disk — flash\
  was refreshed with the 20:49 and 21:17 builds. Rebuildable from the 20:14
  source (git commit 61f337c) if ever needed.

  Flashed to the board via OTA on 2026-12-09 (~20:25) and playtested OK —
  the retuned course plays as intended: spawn clear, forward route winnable,
  holes only punish overshoot/wrong-way, gems reachable. The board ran this
  build from 20:27 until the 20:49 build was OTA-flashed (~21:05).


SUPERSEDED BUILD — 2026-12-09 19:30 (Rush game mode; flashed, spawn-trap bug)
-----------------------------------------------------------------------------
  Rush build: adds the fourth game mode "Rush" ("The Wheel"; spec in
  ..\MARBLE_RUSH.md) — a timed solo run through three bead-chain rings
  (radii 88/60/32 px, one 26 px gap each at 90/210/330 deg) into a green
  goal at the centre. Red sink-holes cost a 3-second penalty and respawn
  you at the last checkpoint; cyan gems are cosmetic; the best time is
  persisted in NVS (namespace "rush", key "best"). Mode roll reworked to
  ~30% classic / ~25% maze / ~25% sumo / ~20% rush. Serial 'h' starts a
  Rush round; shaking during the Rush result banner retries it.
  BUG FOUND IN PLAYTEST: the ball spawned trapped between sink holes at
  (103,45) and (103,315) with no way out; the middle/inner forward routes
  were blocked the same way. Fixed by the 20:14 retune above.
  For reference: app bin 1,068,384 B,
  SHA256 F006F3C1190D008355B9D3D47EA8A23A3462333A1FFB4E8C5A7A660989C9AA54;
  merged 4 MB image SHA256
  7C86E38E10B9F97A954A1B75E274083A9015393981E3400E72615397786A9B15.


SUPERSEDED BUILD — 2026-12-09 17:06 (sumo friction tuning; never flashed)
--------------------------------------------------------------------------
  SUMO_FRICTION halved (260 -> 130 px/s^2) so a solid shove slides an enemy
  roughly twice as far. Superseded by the 19:30 Rush build above, which
  includes this tuning. For reference: app bin 1,063,600 B,
  SHA256 76E7903A6974684FFA8EF835E6A0F5CBE13BF6987D8099D67AC97042F7029BE6;
  merged 4 MB image SHA256
  B68EA6808AEA929639F2668F192C16DD81F5278C88A0476DB9D5A4EDF1D262C4.


PREVIOUS FIRMWARE — VERIFIED ON HARDWARE (2026-12-09 12:53, OTA-fix build)
--------------------------------------------------------------------------
  App image — this is exactly what the board was running (superseded by
  later builds — see the sections above):
    flash\app_write_at_0x010000.bin
      = flash\tilt_marbles_esp32.ino.bin
      = flash\tilt_marbles_esp32.ino_flashed.bin
      = ..\tilt_marbles_esp32-latest.bin      (project-root convenience copy)
    size:   1,063,600 bytes
    SHA256: 5CE6E1D00E37D785A2E6430B2FEA997923C939FF4AFA58DF33142B2BBC8FD7A7
    Proof:  flashed to 0x10000 over USB with esptool at 115200 baud and read
            back byte-identical; the very same image was then uploaded over
            OTA from the marbles-ota web page — upload succeeded, board came
            back healthy (~35 FPS, live tilt; capture in .tmp\serial-check.log)
            and the user confirmed "OTA works 100%".

  Full 4 MB image — bootloader + partition table + boot_app0 + app merged:
    flash\tilt_marbles_esp32_FULL_4MB_write_at_0x00000.bin
      = flash\tilt_marbles_esp32.ino.merged.bin
    size:   4,194,304 bytes (0xFF-filled outside the four segments)
    SHA256: 91690181CD69D80792EC4DDE7A27498F3F74EEE599B62AEEB05362160D607CF2
    USB flashing ONLY — never upload this file over OTA (the updater rejects
    anything larger than the 1.25 MB app slot).

  Unchanged support files (hash-verified identical in every build since
  2026-12-05, no need to regenerate them):
    bootloader_write_at_0x001000.bin   23,536 B
      SHA256 E81751780C46FFFDDF6DEEB4C9A1C01C169952AEFD114C6AE3086A9B9C5D0198
    partitions_write_at_0x008000.bin    3,072 B
      SHA256 148B959CBFF1C38AA8E1D5C0BA9D612C54997B945E56A63F41223EEF650653A1
    boot_app0_write_at_0x00E000.bin     8,192 B
      SHA256 F94C5D786A7A8FAB06AC5D10E33BF37711A6697636DC037559EA19CC410A17F0

  Spot-check marker: the fixed app image contains the string
  "[ota] Upload started: %s\n" (no byte count). Older broken builds contain
  "[ota] Upload started: %s (%u bytes)" — if you see that, you have a
  pre-fix image.


PARTITION MAP (partitions_write_at_0x008000.bin — standard Arduino 4 MB OTA)
----------------------------------------------------------------------------
  Name      Type  SubType   Offset     Size       Notes
  nvs       data  nvs       0x009000   0x005000   WiFi AP config lives here
  otadata   data  ota       0x00E000   0x002000   selects which app slot boots
  ota_0     app   ota_0     0x010000   0x140000   1.25 MB — USB-flash slot
  ota_1     app   ota_1     0x150000   0x140000   1.25 MB — OTA writes here
  spiffs    data  spiffs    0x290000   0x160000
  coredump  data  coredump  0x3F0000   0x010000
  (ends exactly at 0x400000 = 4 MB; app images must stay <= 0x140000)

  Boot-slot rules:
    - otadata erased/invalid -> the bootloader boots ota_0 (this is why a
      fresh USB flash of 0x10000 works out of the box).
    - A successful OTA writes the INACTIVE slot and otadata flips the boot
      slot on reboot; a failed/aborted update leaves the intact slot
      bootable, so the board never bricks mid-upload.
    - After a successful OTA the slots alternate on the next update.
    - Gotcha: USB-writing 0x10000 only refreshes ota_0. If otadata points at
      ota_1, the board keeps booting ota_1. If a USB flash "does not take
      effect", either flash the same image to BOTH slots, or (only after
      confirming ota_0 holds the image you want to boot) reset the selection
      with:  esptool --port COM4 erase_region 0xE000 0x2000


WIRING (final, verified on hardware)
------------------------------------
GC9A01 round TFT:  VCC->3V3   GND->GND   SCLK->GPIO18   MOSI->GPIO23
                   CS->GPIO5  DC->GPIO2  RST->GPIO4
                   (if the module has a BLK / LED-A backlight pin, tie it to 3V3,
                    otherwise the panel stays dark even though the ESP32 renders)
ADXL345:           VCC->3V3   GND->GND   SDA->GPIO13    SCL->GPIO22
                   CS->3V3 (I2C mode)    SDO->GND (address 0x53)
Never use GPIO2 for anything else - it is the display's DC line.


OPTION A — SINGLE FILE (simplest)
---------------------------------
  File: tilt_marbles_esp32_FULL_4MB_write_at_0x00000.bin
  Address: 0x00000

  This is a complete 4 MB image (bootloader + partition table + boot_app0 +
  app merged, 0xFF elsewhere). One write, done. Use this if your flasher
  supports it (Espressif Flash Download Tool: add this file with addr
  0x00000, or esptool: write_flash 0x00000 <this file>).
  USB flashing only — never send this file to the OTA web page.


OPTION B — INDIVIDUAL FILES
---------------------------
  File                                   Address
  ------------------------------------   --------
  bootloader_write_at_0x001000.bin       0x001000
  partitions_write_at_0x008000.bin       0x008000
  boot_app0_write_at_0x00E000.bin        0x00E000
  app_write_at_0x010000.bin              0x010000

  esptool equivalent (paths relative to this folder):
  ..\.arduino\data\packages\esp32\tools\esptool_py\5.3.1\esptool.exe `
    --port COM4 --baud 115200 write_flash `
    --flash-mode dio --flash-freq 80m --flash-size 4MB `
    0x1000 bootloader_write_at_0x001000.bin `
    0x8000 partitions_write_at_0x008000.bin `
    0xE000 boot_app0_write_at_0x00E000.bin `
    0x10000 app_write_at_0x010000.bin

  (Only the app line ever changes between builds — the other three files are
  hash-stable, see CURRENT FIRMWARE above.)


FLASH SETTINGS (if your tool asks)
----------------------------------
  SPI mode:    DIO
  Flash freq:  80 MHz
  Flash size:  4 MB
  (Espressif Flash Download Tool usually auto-detects all three.)


ENTERING DOWNLOAD MODE
----------------------
Via the board's USB port (CH340 / COM4 or COM5):
  1. Jumper IO0 (GPIO0) to GND.
  2. Pulse RST while IO0 is held (or unplug/replug USB while holding).
  3. Keep IO0 held until the flash starts.
  4. Remove the jumper when done.
(Not needed for normal re-flashing: esptool's automatic reset usually gets
the board into download mode by itself — that is how the 2026-12-09 verify
write was done.)

With an external USB-TTL adapter (3.3 V logic!):
  Adapter TX  ->  ESP32 RX (GPIO3)
  Adapter RX  ->  ESP32 TX (GPIO1)
  Adapter GND ->  ESP32 GND
  GPIO0 -> GND during reset, then release.
  Do NOT connect anything to GPIO1/GPIO3 while the CH340 is also attached.


USB FLASHING — PRACTICAL NOTES (learned the hard way, 2026-12-09)
-----------------------------------------------------------------
  - esptool binary (no global install needed):
      ..\.arduino\data\packages\esp32\tools\esptool_py\5.3.1\esptool.exe
  - ALWAYS use --baud 115200. At 921600 this board's CH340 link fails with
    "Unable to verify flash chip connection"; 115200 is rock solid.
  - One esptool subcommand per invocation (a single write_flash address/file
    pair, or a single read_flash) — bundling several into one call exits 2.
  - COM4 can only be held by ONE program at a time: close the Arduino Serial
    Monitor (or any serial capture) before running esptool.
  - esptool's default --after hard_reset boots the board when the write ends.
  - Verify a write before trusting it:
      <esptool> --port COM4 --baud 115200 read_flash 0x10000 0x1000 head.bin
    then compare head.bin with the first 4 KB of the local image (fc /b on
    matching-size slices, or CertUtil -hashfile on both). The app image
    starts with 0xE9 and the fixed build's marker string sits at file offset
    ~0x1FB. Keep every offset+size within the detected 4 MB (0x400000).
  - Set TEMP and TMP to <project>\.tmp before running arduino-cli or esptool
    if the system temp directory is not writable for your user.
  - arduino-cli upload was observed once (2026-12-09) to not take effect on
    this board; esptool write_flash to 0x10000 + read-back verification is
    the proven USB path. (See also the otadata gotcha in PARTITION MAP.)


AFTER FLASHING
--------------
  1. Remove the IO0 jumper and press RST (or power-cycle).
  2. The round display should light up: the boot round is always the classic
     mode (many marbles + random pegs + one hole). Shake the board to start a
     new round - each shake randomly picks a mode (~30% classic / ~25% maze /
     ~25% sumo / ~20% rush):
       - CLASSIC: a field of marbles to herd into the hole; win = all gone.
       - MAZE: a single marble and a randomly generated maze that fills the
         whole round screen; guide the marble to the green-rimmed exit hole.
       - SUMO: you are the big white ball in the middle (immune to the holes);
         5 enemy marbles sit around the center and 6 red sink-holes sit around
         the rim. The enemies are NOT affected by tilting - only your ball
         moves with gravity - so you must physically shove every enemy into a
         hole; win = all enemies sunk.
       - RUSH: a timed solo run around "The Wheel" - three bead rings with
         one gap each between your ball (starting outside the outer ring)
         and the green goal at the centre. Red sink-holes drop you back at
         the last checkpoint and add a 3-second penalty; gems are cosmetic;
         win = reach the goal. Best time is saved to flash; shake during
         the result banner to retry immediately.
     Gravity is tilt-controlled via the ADXL345. The screen is rotated 90 deg
     CW to match the new case: tilting the case down should roll the marbles
     toward the bottom of the screen. If they roll UP instead, the rotation
     went the wrong way - press '3' in the serial monitor to flip it live
     (no reflash needed).
  3. Serial monitor at 115200 baud shows startup diagnostics, then periodic
     FPS + filtered tilt values. Expected boot lines (grep-friendly):
       === Tilt Marbles - ESP32 + GC9A01 240x240 + ADXL345 (shake) ===
       [init] GC9A01 display OK...
       [init] ADXL345 OK at 0x53        (or [HALT] ADXL345 not found)
       [init] Free heap: ... bytes
     Commands over serial:
       r  = reset / new round (random mode roll)
       m  = force maze mode next round
       s  = force classic mode next round
       u  = force sumo mode next round
       h  = start a Rush round ("The Wheel")
       c  = cycle color palette
       +  = more balls (classic mode)
       -  = fewer balls (classic mode)
       1  = screen rotation 90 deg clockwise (live, no reflash)
       3  = screen rotation 90 deg counter-clockwise (live, no reflash)
       0  = screen rotation portrait (live, no reflash)
       o  = enter OTA mode (same as the long screen-down shake gesture)
       x  = cancel OTA mode (back to the game)


OTA MODE — WIRELESS FIRMWARE UPDATE   (VERIFIED WORKING 2026-12-09)
-------------------------------------------------------------------
The board can update its own firmware over WiFi — no USB cable needed.
History: the first OTA build (2026-12-09 10:51) failed every upload with
HTTP 500 and a black OTA screen (root cause: Update.begin(0) plus GLCD/font
drawing while the upload streamed). The 12:53 build fixes it with
Update.begin(UPDATE_SIZE_UNKNOWN) and filename-only upload logging, and the
fix is confirmed on hardware — see CURRENT FIRMWARE above.

TRIGGER (gesture):
  Hold the board SCREEN-DOWN (display facing the floor) and shake HARD —
  roughly triple the normal shake. A short screen-down shake never resets
  the round; only the long shake counts. Normal shakes in any other
  orientation still start new rounds as before.
  The screen-down direction is calibrated when the board boots, so it must
  lie FLAT, SCREEN UP while it powers on. If it was not flat, the serial
  monitor prints a warning and falls back to assuming the Z axis.
  Alternative trigger (no shaking): send 'o' over the serial monitor.

WHAT HAPPENS:
  - The screen shows "OTA MODE", the WiFi name and the board's IP address.
  - The board creates an open WiFi access point named:  marbles-ota
    (no password — connect your phone or laptop to it)
  - Browse to the IP shown on the screen (default 192.168.4.1) and an
    upload page appears.
  - Choose the app image and press Upload. ANY file name works — the board
    only checks that it is an app image that fits the 1.25 MB slot. Easiest
    picks from this folder:  app_write_at_0x010000.bin  (or the identical
    ..\tilt_marbles_esp32-latest.bin at the project root).
    IMPORTANT: upload the app .bin — NEVER the 4 MB
    tilt_marbles_esp32_FULL_4MB image and never a bootloader image
    (the updater rejects them).
  - The upload streams into the INACTIVE OTA slot; on success otadata flips
    and the board reboots into the new firmware. If the upload fails midway,
    the board reboots into the intact previous slot instead of bricking.
    After a successful OTA the slots swap roles: the next update writes the
    other slot (a later USB flash to 0x1000 still lands in ota_0 — see the
    otadata gotcha in PARTITION MAP).
  - When the upload finishes the board reboots into the new firmware and
    the game carries on as usual.
  - Serial log lines during an upload start with "[ota]"; the fixed build
    prints "[ota] Upload started: <filename>" (no byte count).

CANCEL / TIMEOUT:
  - Send 'x' over the serial monitor to cancel and return to the game.
  - Or just wait: OTA mode auto-cancels after 5 minutes.
  - The WiFi radio is powered off again whenever OTA mode ends — it is only
    on during an actual update (battery friendly).

NOTES:
  - The firmware image is ~1.0 MB; over the open access point the upload
    typically takes a few seconds.
  - The app partition is 1.25 MB (0x140000), so future sketches must stay
    below that.


REBUILDING FROM SOURCE
----------------------
  Sketch:    ..\tilt_marbles_esp32\tilt_marbles_esp32.ino  (the LIVE source).
             ..\tilt_marbles_esp32.ino at the project root is an older,
             smaller pre-OTA copy (2026-12-06) — do NOT compile or ship it.
  Toolchain: .tools\arduino-cli.exe with config .arduino\arduino-cli.yaml
             (esp32 core 4.0.0, libraries in .arduino\user, ccache in .tmp).
  Compile (from the project root, PowerShell):
    $env:TEMP = "$PWD\.tmp"; $env:TMP = "$PWD\.tmp"
    .tools\arduino-cli.exe --config-file .arduino\arduino-cli.yaml compile `
      --fqbn esp32:esp32:esp32 --build-property "build.partitions=default" `
      --build-property "build.opt=-Os" --output-dir .tmp\build tilt_marbles_esp32
  Output: .tmp\build\tilt_marbles_esp32.ino.bin (plus .partitions.bin,
    .bootloader.bin, boot_app0.bin, .elf, .map). Refresh the flash\ folder
    from these using the target names in the sections above.
  Optional merged 4 MB image (if the build dir has no .merged.bin):
    <esptool> --chip esp32 merge_bin -o merged.bin --flash_mode dio `
      --flash_freq 80m --flash_size 4MB 0x1000 <bootloader.bin> `
      0x8000 <partitions.bin> 0xE000 <boot_app0.bin> 0x10000 <app.bin>


CHANGELOG
---------
2026-12-09 22:03  Black text panels behind every overlay (readability fix;
    CURRENT firmware; FLASHED & VERIFIED on hardware ~22:35):
    * User report: text very hard to read — the pure-black background
      contrasts badly with the red letters because busy game elements
      (white pegs, coloured marbles, gems, hole rims) are drawn BEHIND the
      overlays.
    * fillTextPanel() helper: solid black (0x0000) padded panel (3 px,
      TEXT_PANEL_PAD) stamped into the band framebuffer behind each text
      block, clipped to band + screen like stampText(). Wired into
      drawWinText, the Rush live timer, the Rush intro (best-time card +
      countdown card) and the Rush result banner. Full-screen dimming
      rejected: TFT_eSPI has no alpha blending (would need dithering).
    * Rebuilt with the documented toolchain. App bin 1,069,568 B
      (SHA256 80E4A977...5D37); merged 4 MB image SHA256
      D143F1FB...2309. Bootloader / partitions / boot_app0 hash-verified
      UNCHANGED. Sketch 1,069,416 B (81%), globals 92,136 B (28%).
    * flash\ app/merged/FULL images, .elf, .map and ..\tilt_marbles_esp32-latest.bin
      refreshed (hash-checked after copy). This image carries both the
      colour-order fix and the readability fix. Promoted in the sections above.
    * Flashed on hardware 2026-12-09 ~22:35 via OTA (app image at
      http://192.168.4.1): panels confirmed behind every overlay — user:
      "everything works". flash\..._flashed.bin refreshed from the 21:17
      image (0AA482A4...8D7A) to this image (80E4A977...5D37).
2026-12-09 21:34  GC9A01 colour-order fix
    (superseded by the 22:03 readability build; was on the board until the
    22:03 OTA flash ~22:35 — red text confirmed ~22:25, panels absent):
    * The 21:17 all-red build was flashed; every text overlay rendered
      BLUE. Root cause: the stock TFT_eSPI GC9A01 rotation table
      (TFT_Drivers\GC9A01_Rotation.h) hard-codes the MADCTL BGR bit (0x08)
      for all four rotations; the panel is wired RGB, so red <-> blue
      swapped (white unaffected — symmetric).
    * Sketch-level fix, library untouched: setRotationRGB() follows every
      tft.setRotation() with a raw MADCTL rewrite (0x36) carrying the same
      orientation bits with BGR cleared (rot0 0x00 / rot1 0x60 / rot2 0xC0 /
      rot3 0xA0). Both call sites covered: setup() and the live '1'/'3'/'0'
      serial switch. Orientation/mirroring unchanged.
    * Rebuilt with the documented toolchain. App bin 1,069,280 B
      (SHA256 E8AD1872...B3D); merged 4 MB image SHA256
      CB10C2BF...5BDC. Bootloader / partitions / boot_app0 hash-verified
      UNCHANGED. Sketch 1,069,120 B (81%), globals 92,136 B (28%).
      flash\..._flashed.bin now mirrors the 21:17 image the board runs.

2026-12-09 21:17  All-red text overlays build
    (superseded by the 21:34 colour fix — red rendered blue on hardware):
    * User request: ALL text overlays in ALL games red for better contrast
      with the black background. Diagnosis: the 20:49 countdown digits were
      already red; what read as "not red" was the white GET READY /
      PREVIOUS BEST labels around them, plus the white classic/maze/sumo
      WIN!!! banner and the Rush live timer.
    * WIN_COLOR (0xFFFF) and RUSH_RESULT_COLOR (0xF800) consolidated into a
      single OVERLAY_COLOR (0xF800 red); WIN_COLOR deleted. All 12 stampText
      call sites + drawWinText now use OVERLAY_COLOR (grep-verified: zero
      remaining WIN_COLOR / RUSH_RESULT_COLOR matches).
    * Untouched (not text overlays): OTA status screen, SUMO_PLAYER_COLOR,
      PEG_COLOR.
    * Rebuilt with the documented toolchain. App bin 1,069,216 B
      (SHA256 0AA482A4...8D7A); merged 4 MB image SHA256
      69D69005...364D. Bootloader / partitions / boot_app0 hash-verified
      UNCHANGED. Sketch 1,069,052 B (81%), globals 92,136 B (28%).
    * flash\ app/merged/FULL images, .elf, .map and ..\tilt_marbles_esp32-latest.bin
      refreshed (hash-checked after copy). flash\tilt_marbles_esp32.ino_flashed.bin
      updated to the 20:49 image (B8BC9F47...66DE) — that is what the board
      runs until the 21:17 build is OTA-flashed; the 20:14 image is gone from
      disk (rebuildable from git 61f337c). Promoted in the sections above.
2026-12-09 20:49  Rush intro sequence + red result banner build
    (superseded 21:17; flashed via OTA & countdown confirmed working; still
    on the board until the 21:17 build is flashed):
    * User request: (a) the Rush win/result popup in red, (b) at Rush round
      start show the previous best time first, then a countdown from 5 before
      the timer starts, (c) the Rush end popup in red as well.
    * Round-start intro added: "PREVIOUS BEST" + best time (red) or "NO BEST
      YET" (red) for 1.8 s (RUSH_INTRO_BEST_MS), then "GET READY" with a big
      red 5..1 digit (1 s each, RUSH_INTRO_COUNT_MS). loop() ends the intro
      after 6.8 s, clears rushIntro and stamps rushStartMs = millis() -- the
      clock starts only at GO. physicsStep() returns early while
      rushMode && rushIntro so the ball stays frozen at spawn; the live
      timer is hidden during the intro. Shake-retry re-runs the intro
      (startRushRound()).
    * drawRushResult() now stamps all lines with RUSH_RESULT_COLOR (0xF800
      red) instead of WIN_COLOR; drawWinText() (classic/maze/sumo WIN!!!)
      stays white, as does the Rush live timer.
    * rushGlyph font extended with A D O P R U V Y (5x7, same style) so the
      intro wording renders; switch cases added in alphabetical order.
    * Rebuilt with the documented toolchain. App bin 1,069,232 B
      (SHA256 B8BC9F47...66DE); merged 4 MB image SHA256
      EAC580A4...C5F9. Bootloader / partitions / boot_app0 hash-verified
      UNCHANGED. Sketch 1,069,068 B (81%), globals 92,136 B (28%).
    * flash\ app/merged/FULL images, .elf, .map and ..\tilt_marbles_esp32-latest.bin
      refreshed (hash-checked after copy); ..\tilt_marbles_esp32.ino_flashed.bin
      left as the 20:14 image -- the board still runs it until the new build
      is flashed (OTA). Promoted in the sections above.
2026-12-09 20:14  Rush hole/gem retune build (superseded 20:49; flashed &
    verified; no longer on the board; image gone from disk):
    * First hardware playtest of the 19:30 build found the Rush spawn TRAPPED:
      holes at (103,45) + (103,315) blocked both directions of the outer
      corridor (a 17 px hole fully blocks a corridor leaving ~9-11.5 px of
      center freedom); (74,150) and (46,270) blocked the middle/inner forward
      routes the same way, and gems (103,225) / (74,330) were enclosed
      between holes (unreachable).
    * RUSH_HOLE_TABLE retuned to (103,140) (103,315) (74,250) (74,30) (46,30)
      and RUSH_GEM_TABLE to (103,340) (74,230) (74,120) (46,150) (46,300):
      holes stay OFF the clockwise forward route and the checkpoint respawns
      (overshoot/wrong-way punishment only); every gem sits in a reachable
      corridor arc. Tuning rule documented in the sketch and in
      ..\MARBLE_RUSH.md (with the superseded tables kept for reference).
    * Rebuilt with the documented toolchain. App bin 1,068,384 B
      (SHA256 99F141C5...6BD2); merged 4 MB image SHA256
      F9A6CFC2...D58. OTA spot-check marker present (fixed form), broken
      form absent. Bootloader / partitions / boot_app0 hash-verified
      UNCHANGED - left as-is.
    * flash\ app/merged/FULL images, .elf, .map and ..\tilt_marbles_esp32-latest.bin
      refreshed (hash-checked after copy).
    * Flashed via OTA ~20:25; playtest passed — the retuned Rush course works
      as intended. Promoted in the sections above.
2026-12-09 19:30  Rush game mode build (superseded 20:14; flashed, spawn-trap bug):
    * Fourth game mode "Rush" ("The Wheel") implemented per ..\MARBLE_RUSH.md
      section 7: three bead rings (radii 88/60/32 px, one 26 px gap each at
      90/210/330 deg), centre goal, red sink-holes (3 s penalty + checkpoint
      respawn), cosmetic gems, live timer, result banner with NEW BEST, NVS
      best-time persistence (namespace "rush", key "best"), serial 'h' start,
      shake-during-banner retry.
    * Mode roll reworked to <25 maze / <50 sumo / <70 rush / else classic
      (~25 / ~25 / ~20 / ~30).
    * Rebuilt with the documented toolchain. App bin 1,068,384 B
      (SHA256 F006F3C1...AA54); merged 4 MB image SHA256
      7C86E38E...9B15. OTA spot-check marker present (fixed form), broken
      form absent.
    * flash\ app/merged/FULL images, .elf, .map and ..\tilt_marbles_esp32-latest.bin
      refreshed (hash-checked after copy). Bootloader / partitions / boot_app0
      hash-verified UNCHANGED - left as-is.
    * Flashed to the board the same evening; the playtest found the Rush
      spawn-trap bug (see 20:14 above).
2026-12-09 17:06  Sumo friction tuning build (superseded 19:30; never flashed):
    * SUMO_FRICTION 260 -> 130 px/s^2 in the sketch (sumo mode only): a solid
      shove now travels ~2x as far, so enemies reach the rim holes in 1-2
      hits instead of 3-4. Classic/maze physics untouched.
    * Rebuilt with the documented toolchain (arduino-cli, esp32 core 4.0.0).
      App bin 1,063,600 B (SHA256 76E7903A...29BE6). The build produced the
      merged 4 MB image (SHA256 B68EA680...2C4); region-checked against the
      previous FULL image — support segments identical, app segment matches,
      tail 0xFF. OTA spot-check marker present, broken marker absent.
    * flash\ app/merged images, .elf, .map and ..\tilt_marbles_esp32-latest.bin
      refreshed (hash-checked after copy). Bootloader / partitions / boot_app0
      hash-verified UNCHANGED — left as-is.
    * Board not connected at build time (COM4/COM5 absent): the 12:53 OTA-fix
      build is still what the board runs. Flash the new app image (USB or
      OTA), playtest sumo, then promote it in the sections above.
2026-12-09 ~14:20  Documentation + artifact refresh (this revision):
    * flash\ app image, .elf, .map, merged and FULL 4 MB images replaced
      with the verified 12:53 build (hash-checked after copy).
    * Bootloader / partitions / boot_app0 confirmed unchanged (hash-identical
      to the 12:53 build) — left as-is.
    * README rewritten: verified-firmware section, partition map, otadata
      slot rules, esptool practical notes, rebuild instructions, changelog.
2026-12-09 12:53  OTA fix build (superseded same day):
    * Update.begin(UPDATE_SIZE_UNKNOWN) instead of Update.begin(0) — fixes
      the HTTP 500 / black OTA screen.
    * No GLCD/GFX font rendering during the upload stream.
    * Upload log simplified to "[ota] Upload started: %s".
    * Flashed to 0x10000 via esptool @115200, read back byte-identical
      (SHA256 5CE6E1D0...), then OTA-uploaded successfully — "OTA works 100%".
2026-12-09 10:51  First OTA-mode build; OTA uploads broken (HTTP 500).
2026-12-05..08    Bring-up and game development: GC9A01 + ADXL345 wiring
                  verified (0x53, SDA13/SCL22), classic/maze/sumo rounds,
                  90 deg CW case rotation, OTA gesture trigger, partition
                  table + boot_app0 finalized.