# Marble Rush — design sketch (proposal, not yet implemented)

A fourth game mode: a single-ball **time trial** on a fixed spiral course inside the
circular bowl. Tilt to thread the marble through ring corridors and the gaps between
them, dodge sink-holes, grab optional gems, and reach the goal hole at the center as
fast as you can. Your best time is stored on the board.

The point of this doc: show the full plan and effort **before** writing code.

---

## 1. Why this is cheap to build

Every mechanic Rush needs already exists and is proven in the sketch:

| Rush needs | Already in the sketch | Where |
|---|---|---|
| Solid walls the ball bounces off | Maze wall **bead chains** stored in the existing `obsX/obsY/obsR` peg arrays — the peg collision (E_PEG) and renderer work on them unchanged | walls built L582–589, collision L802–818, render L966–981 |
| Multiple sink-holes + capture | Sumo rim holes + the hole-capture path | holes L640–655, capture L843–866, `drawHole()` L921 |
| A goal hole | Classic/maze single goal hole (`holeX/holeY/holeR`) | L446–455 |
| Single-ball round | Maze round (one ball, r=6) | L614–637 |
| Finish banner + auto-advance | `winActive` / `WIN_HOLD_MS` / `startRound()` flow | L1478–1486 |
| In-game text | WIN!!! 5×7 bitmap glyphs stamped into the band framebuffer (zero flicker, no GLCD font needed) | L869–915 |
| Start input | Shake detector + serial commands | L1054–1077, L1081+ |

**No new physics primitives.** The physics integrator, collision solver, substep
loop, and band renderer are untouched except for small hooks (section 4). The course
walls are just bead chains with gaps — exactly how the maze builds walls.

Corridor widths below (21–23 px clear) match the maze's proven 23 px clear
(`MAZE_CELL 30` − 2×`MAZE_WALL_R`), and the ball radius is the maze's 6 px.

---

## 2. Course 1: "The Wheel"

Three concentric ring walls divide the bowl into corridors. Each ring has one gap at
a different angle, so the route spirals inward: start at the outer rim, cross ring 1
at 90°, ring 2 at 210°, ring 3 at 330°, then drop into the center goal.

```
                 arena wall (r=115, existing)
        ┌────────────────────────────────────────┐
        │   START ○ (r=103 @ 0°)                 │
        │      ╭──────────────────────────╮      │
        │      │  ring 1: r=88, gap @ 90° ▲      │
        │      │     ╭────────────────╮   │      │
        │      │     │ ring 2: r=60,  │   │      │
        │      │     │ gap @ 210° ●   │   │      │
        │      │     │   ╭────────╮   │   │      │
        │      │     │   │ring 3: │   │   │      │
        │      │     │   │r=32,   │   │   │      │
        │      │     │   │gap@330°■│  │   │      │
        │      │     │   ╰── GOAL ──╯  │   │      │
        │      │     ╰────────────────╯   │      │
        │      ╰──────────────────────────╯      │
        └────────────────────────────────────────┘
   ○ sink-holes   ◇ gems   (positions in the tables below — all TUNE)
```

### Geometry (all constants, all tunable on hardware)

| Element | Value | Notes |
|---|---|---|
| Ring walls | r = 88, 60, 32 px | bead chains: r=3.5 px beads, 5 px step (same as `MAZE_WALL_R/STEP`) |
| Gaps | 26 px wide @ 90°, 210°, 330° | bead chain simply skips the gap arc |
| Bead count | ≈ 106 + 71 + 36 = **213** | cap is `MAX_OBSTACLES` = 460 (L135) ✓ |
| Corridor clear widths | outer 23.5 px, middle 21 px, inner 21 px | maze precedent: 23 px works |
| Ball | r = 6 px | same as `MAZE_BALL_R` |
| Goal | center hole, r = 10 px | green (`EXIT_FILL`/`EXIT_RIM`) |
| Start | r = 103 px @ 0° | outer corridor, mid-line |

### Sink-holes (retuned 2026-12-09 after first playtest)

5 holes, r = 8.5 px, drawn red like sumo's (`SUMO_HOLE_FILL/RIM`). Placement
rules (learned the hard way): a hole is 17 px across but each corridor only
leaves the ball ~9–11.5 px of center freedom, so **any hole centered in a
corridor fully blocks it at its angle**. Holes therefore stay OFF the clockwise
forward route (outer 0→90°, middle 90→210°, inner 210→330°) and OFF the
checkpoint respawns; they only punish overshooting a ring gap or going the
wrong way around a corridor. Also: none within ~15 px of a gap mouth.

| # | Corridor | Position (r @ angle) | Role |
|---|---|---|---|
| H1 | outer | 103 @ 140° | catches overshoot past gap-1 (90°) |
| H2 | outer | 103 @ 315° | punishes wrong-way from the start |
| H3 | middle | 74 @ 250° | catches overshoot past gap-2 (210°) |
| H4 | middle | 74 @ 30° | punishes wrong-way around ring 1 |
| H5 | inner | 46 @ 30° | catches overshoot past gap-3 (330°) |

<details>
<summary>Original proposed table (superseded — trapped the spawn)</summary>

| # | Corridor | Position (r @ angle) |
|---|---|---|
| H1 | outer | 103 @ 45° |
| H2 | outer | 103 @ 315° |
| H3 | middle | 74 @ 150° |
| H4 | middle | 74 @ 30° |
| H5 | inner | 46 @ 270° |

</details>

### Gems (retuned 2026-12-09 with the hole table)

5 gems, r = 5 px sensor circles (no physics — touch = collect, drawn bright cyan,
skipped once collected). Rules: none within 12 px of a hole center or a gap
mouth, and — since holes split corridors into arcs — each gem must sit in an
arc the ball can actually reach.

| # | Position | |
|---|---|---|
| G1 | outer, r=103 @ 340° | wrong-way detour before H2 |
| G2 | middle, r=74 @ 230° | greedy overshoot past gap-2, before H3 |
| G3 | middle, r=74 @ 120° | free pickup on the forward route |
| G4 | inner, r=46 @ 150° | wrong-way detour (inner corridor has a single hole) |
| G5 | inner, r=46 @ 300° | free pickup on the forward route |

The first gem table (G1 103 @ 225°, G2 74 @ 330°) became unreachable once the
holes moved — G1 sat enclosed between H1/H2 and G2 between H3/H2.

**v1 scoring:** gems are shown on the finish banner ("GEMS 3/5") but do **not**
change the time. (Open question: −0.5 s per gem instead?)

### Checkpoints & falling

Checkpoints are fixed points at each corridor's mid-line, set by crossing a ring
radius (progress is monotonic — crossing back outward never downgrades):

| CP | Set when | Respawn point |
|---|---|---|
| cp0 | round start | start (r=103 @ 0°) |
| cp1 | ball dist-from-center < 88 | r=74 @ 90° (just inside gap 1) |
| cp2 | ball dist-from-center < 60 | r=46 @ 210° (just inside gap 2) |

Falling into a sink-hole: ball respawns at the current checkpoint with velocity
zeroed, **+3.0 s penalty** (`RUSH_FALL_PENALTY_MS`), serial log line. The ball is
*not* removed — the round only ends at the goal. No fall limit in v1 (open
question: end the round after N falls?).

### Timer & best time

- Timer starts when the round spawns; displayed as `M:SS.T` (minutes:seconds.tenths).
  **Update (2026-12-09 20:49 build):** every round now opens with an intro
  sequence — the previous best time card (~1.8 s; "NO BEST YET" when there
  is no record) followed by a big 5→1 countdown (~1 s per digit, "GET
  READY"). The ball stays frozen at spawn (`physicsStep()` returns early while
  `rushIntro`) and the clock only starts at GO (`rushIntro` / `rushIntroMs`).
  **(21:17 build: every overlay in every mode is red — single `OVERLAY_COLOR`;
  the 21:34 build clears the GC9A01 driver's hard-coded MADCTL BGR bit, so the
  reds render red instead of blue. The 22:03 build stamps a solid black padded
  panel (`fillTextPanel()`) behind the best-time card, the countdown card and
  the live timer, so the red text always sits on black.)**
- Final time = elapsed + 3 s × falls.
- Best time stored in **NVS** via `Preferences.h` (ESP32 core built-in — no new
  library). Namespace `"rush"`, key `"best"`, uint32 milliseconds, 0 = no record.
  Read once in `setup()`, written only when a new record lands (no flash wear).
  *Correction to the earlier proposal: the sketch currently persists nothing at all
  (WiFi is OTA SoftAP-only), so this is new — but it's ~15 lines.*

---

## 3. Finish & retry flow

1. Ball center over the goal hole → `rushPhase = FINISHED`, timer stops.
2. Banner for `WIN_HOLD_MS` (2 s), stamped into the band framebuffer like WIN!!!:
   big final time (`0:42.3`), small `BEST 0:39.8` line, `NEW BEST!` flash when
   applicable, `GEMS 3/5`. **Update (20:49 build):** all banner lines are red;
   **Update (21:17 build):** every text overlay in every mode is red (single
   `OVERLAY_COLOR 0xF800`) — including the other modes' WIN!!!. **Update
   (21:34 build):** the GC9A01 driver's hard-coded MADCTL BGR bit is cleared
   (the panel is RGB-wired), so these reds render red instead of blue.
   **Update (22:03 build):** the whole banner sits on a solid black padded
   panel (`fillTextPanel()`), restoring red-on-black contrast.
3. After 2 s → `startRound()` as usual (random mode), same as every other mode.
4. **Shake during the banner → instant `startRushRound()`** (retry loop without
   re-rolling the mode — a time trial needs a tight retry loop). One `if` in the
   shake handler (L1054–1077). The round-start intro (best time + countdown)
   re-runs on every retry.
5. Serial `'h'` → `startRushRound()` directly, anytime (letter is free; open
   question if you'd rather have something else).

---

## 4. Integration map (line refs = current sketch)

| Change | Where | Est. lines |
|---|---|---|
| `RUSH_*` constants + state (`rushMode`, `rushPhase`, timer, cp, gems, best) | constants block ~L144–172, state ~L260–280 | ~35 |
| `startRushRound()`: ring bead chains w/ gaps, holes, gems, checkpoints, ball spawn, timer reset — mirrors `startMazeRound`/`startSumoRound` | after L637 | ~90 |
| Physics hooks: sink-capture → respawn+penalty (branch in capture L843–866), goal → finish, gem sensor, checkpoint crossing | `physicsStep()` L735–866 | ~50 |
| Render: rush holes + goal via `drawHole()`, gems (peg-style stamp, cyan), HUD timer glyphs (extend the 5×7 glyph system: digits, `:`, `.` + a few letters for BEST/NEW/GEMS), finish banner variant | L869–1012 | ~110 |
| Dispatch: `RUSH_CHANCE_PERCENT` branch in `startRound()`, `modeName()`, shake-retry hook, serial `'h'`, title-screen percentage line | L713–723, L1054–1077, L1081+, L1455 | ~30 |
| NVS best time (`Preferences.h`) | setup + finish | ~15 |
| **Total new code** | | **≈ 330** |

Plus doc updates at implementation time: header comment (L7–25), `README.md` mode
list, `flash/README.md` percentages (L9–10).

Mode split proposal (was 40/30/30 classic/maze/sumo):

**classic 30 · maze 25 · sumo 25 · rush 20** — one-line change each in L145/L160 +
the dispatcher + the L1455 title print.

---

## 5. Risks & mitigations

| Risk | Mitigation |
|---|---|
| Fun/difficulty unknown until it's in hands | every knob is a `#define` (gap width, hole angles/sizes, penalty, ball r); the project already tunes on hardware (e.g. the `SUMO_FRICTION` halving commit) |
| Outer corridor tight (23.5 px vs 12 px ball) | same clear width the maze proves playable; widen rings if needed |
| 213 beads rendered per frame | maze renders a comparable count; FPS is logged every second (L1495) |
| HUD text flicker | stamped into `fbBand` like WIN!!! → zero flicker, no GLCD font in the game loop |
| RAM/heap | gems (5) + holes (5) are tiny arrays; beads reuse `obsX/Y/R`; no new buffers |

---

## 6. Build & test plan

1. Implement (~330 lines) → `arduino-cli compile` (ESP32 core 4.0.0, the established loop).
2. Commit `.ino` + updated `tilt_marbles_esp32-latest.bin` + docs, push.
3. You flash (OTA mode or COM10) and playtest; tuning pass on the constants table.
4. README / flash-README percentage updates in the same commit.

---

## 7. Open questions (defaults in bold)

1. Mode split: **30 classic / 25 maze / 25 sumo / 20 rush**?
2. Fall penalty: **3.0 s**?
3. Gems: **cosmetic only (v1)** or −0.5 s each?
4. Fall limit: **none** or round ends after N falls?
5. Shake-on-banner = instant rush retry: **yes**?
6. Serial letter for rush: **'h'** (or preference)?
7. Ship **one course ("The Wheel")** first — the geometry is a small table, so
   "The Spiral" / "The Cross" / randomized hole placement are cheap follow-ups.

## 8. Explicitly out of scope for v1

Leaderboards/online, sound, multiple lives, course editor, ghost replays.