# Maskward

**A branching-narrative tactical escape game** built in freestanding C99 on top of [`monokernel-iso`](https://github.com/maeehart/monokernel-iso) (included as the `engine/` git submodule).

*Current milestone: **v0.3 playable vertical slice — Act I: "Should Machines Rule Us?"***

> **Original IP notice:** *Maskward* is a completely original sci-fi setting, cast, and script. It explores the broad genre question of whether humanity should yield self-rule to benevolent superintelligent AIs — with zero borrowed characters, factions, locations, terminology, or text.

## Screenshots (v0.3, Mali-G57 MC2 · 2388×1080 · 119–120 fps · Performance Game Mode)

| Intro Briefing (Solo Start) | Choice 2/3 — Gain Ally or Stay Solo | Combat After Losing Tarek |
|---|---|---|
| ![Intro briefing](docs/phone_v03_intro.png) | ![Breach dilemma](docs/phone_v03_breach.png) | ![Combat solo](docs/phone_v03_combat.png) |

## What's Playable in v0.3

- **Philosophical premise up front (`MW_PHASE_INTRO`):** Should humanity surrender self-rule to superintelligent AIs (**Archons**) that genuinely ended hunger and war — or keep flawed human freedom at a bloody cost?
- **Start completely solo (`Oran`):** No pre-built party. Allies are **gained** during Choice 2 (`Tarek` or `Maren`) and can be **lost or strained** during Choice 3 based on your stance:
  - **Choice 1/3 · Warden Kess** *(human jailer serving the Concord)*:
    - `[BRIBE]` `+ Kess steps aside` / `− Backup guard arrives on Round 3`
    - `[CHALLENGE]` `+ Kess rushes out exposed (-10 HP)` / `− Water gate jams (flood starts R2)`
    - `[SLIP OUT]` `+ Start dry in cover (+2 AP)` / `− Leave a chained engineer to drown`
  - **Choice 2/3 · The Breach** *(Tarek vs Maren — both appear live on screen)*:
    - `[JOIN TAREK]` `+ Ally: Tarek (heavy fighter)` / `− Maren drowns (-2 conscience)`
    - `[SAVE MAREN]` `+ Ally: Maren (heals +5 HP nearby)` / `− Tarek refuses to join you`
    - `[STAY ALONE]` `+ 1 fewer ramp guard · +2 R1 AP` / `− Fight completely solo (no ally)`
  - **Choice 3/3 · Archon Solis** *(superintelligent AI speaking from the boat pad)*:
    - `[DEFY IT]` `+ Resolve hardens (+8 Max HP)` / `− Solis tags you (+1 pier guard)`
    - `[ADMIT DOUBT]` `+ Solis delays flood & holds 1 guard` / `− Tarek walks out if in your squad!`
    - `[IGNORE IT]` `+ Head start (+2 R1 AP)` / `− Maren loses faith (hesitates R1)`
- **Shapeshifting is a small, costly last resort (`SHIFT (-6HP)`):** Max `1` use per scene (never boosted by dialogue), costs **`3.0 AP` AND `6.0 HP` metabolic strain** (refuses at `<= 8 HP`), and is easily pierced up close (`4.5` tiles for regular guards, `7.0` tiles for Warden Kess).
- **Floating 3D-to-2D world nameplates & HP bars:** Live projected pills over every character (**`ORAN (YOU)`**, **`TAREK (FIGHTER)`**, **`MAREN (MEDIC)`**, **`KESS (WARDEN)`**, **`GUARD`**) and the glowing **`ESCAPE PAD`**, plus a compact Round 1 quick-guide (`?` toggle).
- **Dynamic rising tide & reinforcements:** Flood starts Round 4 normally — Round 2 if you challenged Kess, delayed +1 round if you admitted doubt to Solis. Bribing Kess spawns a Concord backup trooper on the ramp on Round 3.
- **Aftermath summary:** Tracks outcome, survivors/departures (`Tarek survived` / `Lost Tarek (walked out after your doubt)` / `Maren survived` / `Fought alone`), philosophical stance (`Fierce Human Autonomy` → `Sympathetic to Stewardship`), `Autonomy / Conscience / Alert`, and every trade-off.
- **Edge-to-edge 120 Hz Android APK (`dev.maskward.game` v0.3.0):** Zero-Gradle NDK r28 build (`163K` `libmaskward.so`, `193K` APK) with `android:isGame="true"`, `android:appCategory="game"`, `res/xml/game_mode_config.xml`, Android **Performance** Game Mode, and automatic **Moto Gametime** activation.

## Project Layout

```text
maskward/
├── engine/         # git submodule -> maeehart/monokernel-iso
├── game/           # pure C99 story/dialogue + tactical loop + label projection
│   ├── story.h/.c
│   └── maskward.h/.c
├── tests/          # deterministic logic tests + headless EGL/llvmpipe shot check
│   ├── test_maskward.c
│   └── render_shots.c
├── android/        # thin zero-Gradle ARM64 shell (120Hz, Game Mode, LabelView)
│   ├── build_apk.sh
│   ├── res/xml/game_mode_config.xml
│   ├── jni/maskward_jni.c
│   └── java/dev/maskward/game/MainActivity.java
└── docs/           # verified phone screenshots
```

## Backbone One / Gamepad Controls

Full controller playability from Intro → Dialogue → Combat → Aftermath (zero touch required):

| Input | Intro / Dialogue | Combat | Ending |
|---|---|---|---|
| **D-Pad / Left Stick** | Move highlighted choice (`▶`) | Move camera-relative 3D tile cursor (auto-previews path / shot%) | — |
| **A / Start** | Begin / Confirm choice | Move to tile / Fire at enemy (`Start` ends turn in combat) | Play Again |
| **B / Back** | Back | Snap cursor to active unit & clear preview | — |
| **X** | — | Activate **SHIFT** (last-resort disguise: `-3 AP`, `-6 HP`) | — |
| **Y** | — | End Turn | — |
| **LB / RB** | — | Focus active unit / Cycle enemy targets with shot% preview | — |
| **Right Stick** | Orbit camera (120 Hz) | Orbit camera (120 Hz) | — |
| **LT / RT** | Zoom out / in | Zoom out / in | — |
| **Select (×2)** | Restart Act I | Restart Act I (double-press protection) | Play Again |

## Build & Test

```bash
# 1. Core unit tests + headless GLES3 render smoke check (strict C99 -Werror -Wpedantic)
make all test shots

# 2. Zero-Gradle Android arm64-v8a APK (requires Android SDK 34 + NDK r28 + JDK 17)
make apk
```

### Verified Test Results (v0.3)

- **Host C99 unit tests:** `ALL MASKWARD v0.3 TESTS PASSED` (solo start, gain/lose Tarek, Maren medic/shaken, bribe R3 backup, costly minor SHIFT, extraction, gamepad).
- **Headless Mesa `llvmpipe` (`960×540`):** `SHOT dialogue | draws=4 tris=4872 err=0x0`, `SHOT combat | draws=4 tris=4872 err=0x0`.
- **Android hardware (Mali-G57 MC2, `2388×1080`, `performance` Game Mode + Moto Gametime active):** `163K` `libmaskward.so`, `193K` `maskward-debug.apk`, cold launch `240–327 ms`, `119–120 fps`, verified Intro → Challenge Kess → Join Tarek → Admit Doubt (Tarek walks out!) with zero crashes/GL errors.

## License

MIT — see [LICENSE](LICENSE).
