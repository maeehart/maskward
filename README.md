# Maskward

**A branching-narrative tactical escape game** built in freestanding C99 on top of [`monokernel-iso`](https://github.com/maeehart/monokernel-iso) (included as the `engine/` git submodule).

*Current milestone: **v0.4 playable vertical slice — Cinematic Prologue & Act I: "Should Machines Rule Us?"***

> **Original IP notice:** *Maskward* is a completely original sci-fi setting, cast, and script. It explores the broad genre question of whether humanity should yield self-rule to benevolent superintelligent AIs — with zero borrowed characters, factions, locations, terminology, or text.

## Screenshots (v0.4, Mali-G57 MC2 · 2388×1080 · 119–120 fps · Performance Game Mode)

| Prologue 1/3 (Backstory) | Chapter Title Card | Breach Narration Bridge |
|---|---|---|
| ![Prologue](docs/phone_v04_prelude.png) | ![Title Card](docs/phone_v04_title.png) | ![Breach narration](docs/phone_v04_narration.png) |

| Choice 2/3 — Gain Ally or Stay Solo | Dynamic Outcome — Tarek Walks Out | Combat After Losing Tarek |
|---|---|---|
| ![Breach dilemma](docs/phone_v04_breach.png) | ![Tarek walks out](docs/phone_v04_tarek_left.png) | ![Combat solo](docs/phone_v04_combat.png) |

## What's Playable in v0.4

- **Cinematic 10-beat book-like opening (`MW_PHASE_STORY`):** No more jumping straight into unexplained dialogue:
  - **Full-screen Prologue (3 pages + Chapter Title Card)** over a slow-drifting 3D view of the Salt Cistern with clean typography, drop-shadowed contrast, chapter progress dots, and **`SKIP [Y]`**. Covers the Winter Wars, why humanity willingly ceded rule to the superintelligent **Archons** (`Aurelian Concord` vs `Vaelor Covenant`), and who **Oran** is / why he woke up chained beneath Verkh harbor.
  - **Narration bridges** between every encounter (*Bootsteps on Iron*, *Smoke and Limestone*, *The Engine Dies*) that pan the camera smoothly and trigger live world events — spawning Tarek & Maren with a crimson alarm flash when the north wall blows open.
  - **Dedicated consequence / outcome beats** after every choice, including dramatic squad-loss scenes (**`TAREK WALKS OUT`** removes Tarek from the 3D scene immediately; **`SHAKEN TRUST`** weakens Maren on Round 1).
  - **Spotless cinematic framing:** Floating 3D-to-2D labels stay hidden during Prologue, Title, Narration, and Outcome beats, and clip cleanly above the lower choice card (`sy <= 0.48`) during `CHOICE` beats so pills never peek behind UI cards.
- **Start completely solo (`Oran`):** No pre-built party. Allies are **gained** during Decision 2 (`Tarek` or `Maren`) and can be **lost or strained** during Decision 3 based on your stance:
  - **Decision 1/3 · Warden Kess** *(human jailer holding you for payout)*:
    - `[BRIBE]` `+ Kess steps aside` / `− Radio ping brings backup on Round 3`
    - `[CHALLENGE]` `+ Kess rushes out exposed (-10 HP)` / `− Floodgate jams (surge starts R2)`
    - `[SLIP OUT]` `+ Start dry in cover (+2 AP)` / `− Leave a chained engineer to drown`
  - **Decision 2/3 · The Breach** *(Tarek vs Maren — both spawn live in the crimson breach)*:
    - `[JOIN TAREK]` `+ Ally: Tarek (heavy fighter)` / `− Maren drowns (-2 conscience)`
    - `[SAVE MAREN]` `+ Ally: Maren (heals +5 HP nearby)` / `− Tarek refuses to join you`
    - `[STAY ALONE]` `+ 1 fewer ramp guard · +2 R1 AP` / `− Fight completely solo (no ally)`
  - **Decision 3/3 · Archon Solis** *(superintelligent AI speaking from the green boat pad)*:
    - `[DEFY IT]` `+ Resolve hardens (+8 Max HP)` / `− Solis flags you (+1 pier guard)`
    - `[ADMIT DOUBT]` `+ Solis delays flood & holds 1 guard` / `− Tarek walks out if in your squad!`
    - `[IGNORE IT]` `+ Head start (+2 R1 AP)` / `− Maren loses faith (hesitates R1)`
- **Shapeshifting is a small, costly last resort (`SHIFT (-6HP)`):** Max `1` use per scene (never boosted by dialogue), costs **`3.0 AP` AND `6.0 HP` metabolic strain** (refuses at `<= 8 HP`), and is easily pierced up close (`4.5` tiles for regular guards, `7.0` tiles for Warden Kess).
- **Floating 3D-to-2D world nameplates & HP bars:** Live projected pills over every character (**`ORAN (YOU)`**, **`TAREK (FIGHTER)`**, **`MAREN (MEDIC)`**, **`KESS (WARDEN)`**, **`GUARD`**) and the glowing **`ESCAPE PAD`**, plus a compact Round 1 quick-guide (`?` toggle).
- **Dynamic rising tide & reinforcements:** Flood starts Round 4 normally — Round 2 if you challenged Kess, delayed +1 round if you admitted doubt to Solis. Bribing Kess spawns a Concord backup trooper on the ramp on Round 3.
- **Aftermath summary:** Tracks outcome, survivors/departures (`Tarek survived` / `Lost Tarek (walked out after your doubt)` / `Maren survived` / `Fought alone`), philosophical stance (`Fierce Human Autonomy` → `Sympathetic to Stewardship`), `Autonomy / Conscience / Alert`, and every trade-off.
- **Edge-to-edge 120 Hz Android APK (`dev.maskward.game` v0.4.0):** Zero-Gradle NDK r28 build (`174K` `libmaskward.so`, `205K` APK) with `android:isGame="true"`, `android:appCategory="game"`, `res/xml/game_mode_config.xml`, Android **Performance** Game Mode, and automatic **Moto Gametime** activation.

## Project Layout

```text
maskward/
├── engine/         # git submodule -> maeehart/monokernel-iso
├── game/           # pure C99 10-beat cinematic story + tactical loop + label projection
│   ├── story.h/.c
│   └── maskward.h/.c
├── tests/          # deterministic logic tests + headless EGL/llvmpipe shot check
│   ├── test_maskward.c
│   └── render_shots.c
├── android/        # thin zero-Gradle ARM64 shell (120Hz, Game Mode, LabelView, literary UI)
│   ├── build_apk.sh
│   ├── res/xml/game_mode_config.xml
│   ├── jni/maskward_jni.c
│   └── java/dev/maskward/game/MainActivity.java
└── docs/           # verified phone screenshots
```

## Backbone One / Gamepad Controls

Full controller playability from Prologue → Title Card → Narration → Decisions → Combat → Aftermath (zero touch required):

| Input | Prologue / Title / Narration | Decision Beats | Combat | Ending |
|---|---|---|---|---|
| **D-Pad / Left Stick** | — | Move highlighted choice (`▶`) | Move camera-relative 3D tile cursor (auto-previews path / shot%) | — |
| **A / Start** | Advance page / Wake up / Continue | Confirm choice | Move / Fire (`Start` ends turn in combat) | Play Again |
| **B / Back** | Back | Back | Snap cursor to active unit & clear preview | — |
| **X** | — | — | Activate **SHIFT** (last-resort disguise: `-3 AP`, `-6 HP`) | — |
| **Y** | **Skip Prologue** (jumps to Act I) | — | End Turn | — |
| **LB / RB** | — | — | Focus active unit / Cycle enemy targets with shot% preview | — |
| **Right Stick** | Orbit camera (120 Hz) | Orbit camera (120 Hz) | Orbit camera (120 Hz) | — |
| **LT / RT** | Zoom out / in | Zoom out / in | Zoom out / in | — |
| **Select (×2)** | Restart Act I | Restart Act I | Restart Act I (double-press protection) | Play Again |

## Build & Test

```bash
# 1. Core unit tests + headless GLES3 render smoke check (strict C99 -Werror -Wpedantic)
make all test shots

# 2. Zero-Gradle Android arm64-v8a APK (requires Android SDK 34 + NDK r28 + JDK 17)
make apk
```

### Verified Test Results (v0.4)

- **Host C99 unit tests:** `ALL MASKWARD v0.4 TESTS PASSED` (10-beat cinematic story, label suppression rules, breach flash + ally spawn, gain/lose Tarek, Maren medic/shaken, bribe R3 backup, costly minor SHIFT, extraction, full gamepad confirm path).
- **Headless Mesa `llvmpipe` (`960×540`):** `SHOT prelude | draws=4 tris=4872 err=0x0`, `SHOT breach | draws=4 tris=4872 err=0x0`, `SHOT combat | draws=4 tris=4872 err=0x0`.
- **Android hardware (Mali-G57 MC2, `2388×1080`, `PERFORMANCE` Game Mode + Moto Gametime active):** `174K` `libmaskward.so`, `205K` `maskward-debug.apk`, cold launch `239–288 ms`, `119–120 fps`, visually verified Prologue 1/3 & 3/3 → Title Card → Bootsteps → Warden Kess → Breach Narration → The Breach (zero occluded labels) → Solis Narration → `TAREK WALKS OUT` → solo Combat with zero crashes/GL errors.

## License

MIT — see [LICENSE](LICENSE).
