# Maskward

**A branching-narrative tactical escape game** built in freestanding C99 on top of [`monokernel-iso`](https://github.com/maeehart/monokernel-iso) (included as the `engine/` git submodule).

*Current milestone: **v0.2 playable vertical slice — Act I, Scene I: "The Rising Gate"***

> **Original IP notice:** *Maskward* is a completely original sci-fi setting, cast, and script. It takes broad genre inspiration from classic space-opera themes (a biological shapeshifter caught between a machine-stewarded confederation and an austere martial empire), with zero borrowed characters, factions, locations, terminology, or text.

## Screenshots (v0.1, Mali-G57 MC2 · 2388×1080 · 119–120 fps)

| Opening Interrogation (`1/3`) | Two-Tap A* Path Preview (`VEILED`) | Round 2 After Mimic Bluff |
|---|---|---|
| ![Opening dialogue](docs/phone_dialogue.png) | ![Path preview](docs/phone_path_preview.png) | ![Combat Round 2](docs/phone_combat_r2.png) |

## What's Playable in v0.2

- **Intro briefing screen (`MW_PHASE_INTRO`):** Explains who you are (**Oran**, a captured shapeshifter), what the conflict is (**machine-run Concord vs rebel Vaelor pilgrims**), your goal (**escape to the green `ESCAPE PAD` or defeat all guards**), and a color-coded cast legend over the live 3D Salt Cistern.
- **Plain-English 3-step branching choices** with speaker roles, camera focus panning to each speaker/objective, a `↳` consequence banner showing what just happened, and right-aligned effect hints on every button:
  - **Choice 1/3 · Warden Kess** *(your jailer, yellow figure)*:
    - `[DECEIVE]` → `-1 enemy guard`
    - `[TAUNT]` → `Kess rushes closer (-8 HP)`
    - `[SNEAK]` → `Start in dry cover (+2 AP)`
  - **Choice 2/3 · Brother Tarek** *(rebel prisoner, red figure)*:
    - `[FREE TAREK]` → `+1 Ally fighter`
    - `[STEAL KEY]` → `Start DISGUISED (1 turn)`
    - `[SAVE CLERK]` → `-1 enemy guard`
  - **Choice 3/3 · Envoy Lyra** *(Concord spy on the green boat pad, right)*:
    - `[DEFY HER]` → `+10 Max HP`
    - `[RUN SOLO]` → `+2 Max AP (faster)`
    - `[STALL HER]` → `+1 SHIFT disguise charge`
- **Floating 3D-to-2D world nameplates & HP bars:** Live projected pills directly over every character (**`ORAN (YOU)`**, **`TAREK (ALLY)`**, **`KESS (WARDEN)`**, **`GUARD`**) and the glowing **`ESCAPE PAD`** so you always know who is who and where to go.
- **First-turn combat quick-guide (`?` toggle):** Auto-shown at the start of combat, auto-hidden after your first move or shot, and toggleable anytime via top-right **`?`**.
- **Signature Mimic mechanic (`SHIFT`):** Spend `2.0 AP` + `1` charge to wear a Concord trooper's face. Enemies ignore you until you fire or end a turn within `2.5` tiles of a scanner. When Brother Tarek is alive, enemies divert toward him while you stay veiled.
- **Tactical escape combat (`24×16` multi-elevation Salt Cistern):**
  - Flooded basin (`z = -0.22`, `2×` AP wading), dry limestone causeway (`z = 0.00`), stepped ramp (`z = 0.36`), and raised extraction skiff pad (`z = 0.72`).
  - **Rising Tide Surge:** After Round 3, brine surges higher (`mk_renderer_set_tile_colors` dynamic re-bake) and deals `4` damage per round to anyone still standing in the basin.
  - **Win / Lose outcomes:** Reach the emerald **`ESCAPE PAD`** (`ESCAPED!`), clear all hostiles (`ALL GUARDS DEFEATED!`), or fall (`CAPTURED`), with full choice/faction summary and instant `PLAY AGAIN`.
- **Edge-to-edge 120 Hz Android APK (`dev.maskward.game` v0.2.0):** Zero-Gradle NDK r28 build (`157K` `libmaskward.so`, `185K` APK) with `android:isGame="true"`, `android:appCategory="game"`, and `res/xml/game_mode_config.xml` (Performance & Battery Game Modes, no forced downscaling/FPS cap).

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
| **X** | — | Activate **SHIFT** (Mimic Disguise) | — |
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

### Verified Test Results (v0.2)

- **Host C99 unit tests:** `ALL MASKWARD TESTS PASSED` (intro, projected labels, help toggle, dialogue branches, Mimic Shift, rising tide, gamepad controls).
- **Headless Mesa `llvmpipe` (`960×540`):** `SHOT dialogue | draws=4 tris=4872 err=0x0`, `SHOT combat | draws=4 tris=4872 err=0x0`.
- **Android APK (`make apk` + `aapt2`):** `157K` `libmaskward.so`, `185K` `maskward-debug.apk` (`versionCode=2`, `isGame=true`, `appCategory=0`, `android.game_mode_config` verified). *(On-device v0.2 install pending USB reconnect; v0.1 verified at `228 ms` cold launch, `117–120 fps` on Mali-G57 MC2.)*

## License

MIT — see [LICENSE](LICENSE).
