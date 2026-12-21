# Maskward

**A branching-narrative tactical escape game** built in freestanding C99 on top of [`monokernel-iso`](https://github.com/maeehart/monokernel-iso) (included as the `engine/` git submodule).

*Current milestone: **v0.1 playable vertical slice — Act I, Scene I: "The Rising Gate"***

> **Original IP notice:** *Maskward* is a completely original sci-fi setting, cast, and script. It takes broad genre inspiration from classic space-opera themes (a biological shapeshifter caught between a machine-stewarded confederation and an austere martial empire), with zero borrowed characters, factions, locations, terminology, or text.

## Screenshots (Mali-G57 MC2 · 2388×1080 · 119–120 fps)

| Opening Interrogation (`1/3`) | Two-Tap A* Path Preview (`VEILED`) | Round 2 After Mimic Bluff |
|---|---|---|
| ![Opening dialogue](docs/phone_dialogue.png) | ![Path preview](docs/phone_path_preview.png) | ![Combat Round 2](docs/phone_combat_r2.png) |

## What's Playable in v0.1

- **3-step branching interrogation** before combat starts — every choice sets real story flags, faction meters (`Covenant`, `Concord Suspicion`, `Humanity`), and directly alters the 3D tactical encounter:
  - **I · The Rising Gate (Warden Kess):**
    - `[DECEIVE]` Rattles Kess (`-1` pad trooper).
    - `[DEFY]` Enrages Kess forward off cover (`-8` Kess HP).
    - `[OBSERVE]` Start on dry stone beside cover (`+2` Round 1 AP).
  - **II · The Breach (Brother Tarek):**
    - `[ALLY]` Free Brother Tarek — fights on your squad (`+1` ally unit).
    - `[PRAGMATIC]` Take the cipher & wear a guard's face (starts combat **Veiled**).
    - `[MERCY]` Pull the choking Concord clerk onto dry stone (`-1` ramp guard).
  - **III · The Archon's Offer (Envoy Lyra):**
    - `[COVENANT]` Resolve hardens (`+10` max HP).
    - `[DRIFTER]` Travel light for extraction (`+2` max AP).
    - `[STALL]` Bank another pulse for your disguise (`+1` **Shift** charge).
- **Signature Mimic mechanic (`SHIFT`):** Spend `2.0 AP` + `1` charge to wear a Concord trooper's face. Enemies ignore you until you fire or end a turn within `2.5` tiles of a scanner. When Brother Tarek is alive, enemies divert toward him while you stay veiled.
- **Tactical escape combat (`24×16` multi-elevation Salt Cistern):**
  - Flooded basin (`z = -0.22`, `2×` AP wading), dry limestone causeway (`z = 0.00`), stepped ramp (`z = 0.36`), and raised extraction skiff pad (`z = 0.72`).
  - **Rising Tide Surge:** After Round 3, brine surges higher (`mk_renderer_set_tile_colors` dynamic re-bake) and deals `4` damage per round to anyone still standing in the basin.
  - **Win / Lose outcomes:** Reach the emerald skiff pad (`EXTRACTED`), clear all hostiles (`CISTERN CLEARED`), or fall (`CAPTURED`), with full choice/faction summary and instant `PLAY AGAIN`.
- **Edge-to-edge 120 Hz Android APK (`dev.maskward.game`):** Zero-Gradle NDK r28 build (`143 KB` `libmaskward.so`, `165 KB` APK).

## Project Layout

```text
maskward/
├── engine/         # git submodule -> maeehart/monokernel-iso
├── game/           # pure C99 story/dialogue + tactical loop (no GL/Android deps)
│   ├── story.h/.c
│   └── maskward.h/.c
├── tests/          # deterministic logic tests + headless EGL/llvmpipe shot check
│   ├── test_maskward.c
│   └── render_shots.c
├── android/        # thin zero-Gradle ARM64 shell (120Hz, cutout-safe UI)
│   ├── build_apk.sh
│   ├── jni/maskward_jni.c
│   └── java/dev/maskward/game/MainActivity.java
└── docs/           # verified phone screenshots
```

## Build & Test

```bash
# 1. Core unit tests + headless GLES3 render smoke check (strict C99 -Werror -Wpedantic)
make all test shots

# 2. Zero-Gradle Android arm64-v8a APK (requires Android SDK 34 + NDK r28 + JDK 17)
make apk
```

### Verified Test Results (v0.1)

- **Host C99 unit tests:** `ALL MASKWARD TESTS PASSED` (dialogue branches, A\* extraction path, Mimic Shift disguise, rising tide surge, overlay markers).
- **Headless Mesa `llvmpipe` (`960×540`):** `SHOT dialogue | draws=4 tris=4872 err=0x0`, `SHOT combat | draws=4 tris=4872 err=0x0`.
- **Android hardware (Mali-G57 MC2, `2388×1080`):** Cold launch `401 ms`, `117–120 fps`, verified interactive choice progression (`0x1 -> 0x11 -> 0x51`), two-tap A\* preview + basin move (`4t, 9.7 AP`), Mimic bluff (`Guards fooled by your borrowed face`), zero crashes/GL errors.

## License

MIT — see [LICENSE](LICENSE).
