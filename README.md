# Maskward

**A branching-narrative tactical escape game** built in freestanding C99 on top of [`monokernel-iso`](https://github.com/maeehart/monokernel-iso) (included as the `engine/` git submodule).

*Current milestone: **v0.5 playable vertical slice — Tactical Combat, Firing VFX, Procedural Audio & Save/Load***

> **Original IP notice:** *Maskward* is a completely original sci-fi setting, cast, and script. It explores the broad genre question of whether humanity should yield self-rule to benevolent superintelligent AIs — with zero borrowed characters, factions, locations, terminology, or text.

## Screenshots (v0.5 + High-Poly Characters, Mali-G57 MC2 · 2388×1080 · 119–120 fps · Performance Game Mode)

| Sculpted Operative (Oran Close-Up) | Sculpted Heavy Guard (Close-Up) | Firing VFX Over High-Poly Units |
|---|---|---|
| ![Oran close-up](docs/phone_hp_oran_closeup.png) | ![Guard close-up](docs/phone_hp_guard_closeup.png) | ![Firing VFX](docs/phone_hp_firing.png) |

| Combat HUD & Sculpted Squad | Ambush Stance & Floating Popups | Prologue 1/3 with `LOAD SAVE` |
|---|---|---|
| ![Combat HUD](docs/phone_hp_combat.png) | ![Ambush set](docs/phone_v05_ambush.png) | ![Prologue load save](docs/phone_v05_prologue_load.png) |

## What's New in v0.5

- **Sculpted High-Poly Character Meshes (via `monokernel-iso` `a4ea2b6`):** Replaced the blocky 8–9 box characters (`118`/`106` tris) with smooth-shaded, articulated tactical figures: **Operative** (`MK_MESH_RANGER`: `2,872` verts, `4,142` tris — sleek helmet, wrap-around visor, comms pods, twin backpack canisters, whip antenna, sculpted torso/limbs/boots, two-handed carbine with optic & muzzle brake) and **Heavy Enforcer** (`MK_MESH_ENEMY`: `2,618` verts, `3,660` tris — riot helmet, cheek respirators, blast collar, heavy pauldrons, dual-exhaust power pack, tassets, drum-mag pulse rifle). Armor luminance stays `<= 0.68` so only visors, optics, and beacons glow while armor catches real directional sunlight, rim lighting, and dynamic point-light bounce.

- **Directional Cover & `BRACE` (`2 AP`):** Crates and cistern walls grant `LOW COV` or `FULL COV` pills directly above unit nameplates. Taking `BRACE` hunkers down (`-25%` enemy hit chance, `-35%` when already in cover, immune to crits; badge reads `BRACED` or `BRACE+COV`).
- **Three Attack Modes (cycle with `LB` or tap the top combat row):**
  - **`SNAP` (`3 AP`):** Fast close shot (`0.85×` dmg, `-5%` hit, `5%` base crit).
  - **`AIMED` (`5 AP`):** Deliberate shot (`1.30×` dmg, `+20%` hit, `+20%` crit, `1.5×` crit dmg).
  - **`SUPP` (`4 AP`):** 3-round staggered suppressing burst (`0.55×` dmg, `+15%` hit) — always applies **`PINNED`** (`-25%` hit, `-3 AP` on next turn).
- **`AMBUSH` Overwatch (`3 AP`, `X` button):** Arms a golden watch stance (`AMBUSH SET`). During the **tile-by-tile animated enemy turn**, moving guards trigger a mid-step reaction shot — cancelling the rest of their move if dropped.
- **Active Field Medicine (`MED +10`, `3 AP`):** When **Maren** is alive and within `4.5` tiles, she can actively patch an injured ally for `+10 HP`.
- **Visible Firing VFX & Dynamic Lighting:** Projected multi-layer glowing laser streaks + white-hot core + radial muzzle flash starbursts, hit-flash white tints, flying spark shards, breach crimson ring + camera shake, dynamic 3D point lights reflecting off the cistern water/walls, and lifted floating combat popups (`-12 PIN!`, `AMBUSH SET`).
- **Procedural Sound Bank (`SoundBank.java`, zero external assets):** Synthesizes 15 mono 22050 Hz 16-bit PCM effects into `SoundPool` on a background thread (`UI_TICK`, `UI_CONFIRM`, `SNAP`, `AIMED`, `SUPPRESS`, `AMBUSH`, `HIT`, `CRIT`, `MISS`, `MOVE`, `BRACE`, `SHIFT`, `HEAL`, `BREACH`, `TIDE`), with persisted `SFX` / `MUTE` toggle.
- **Versioned Quick-Save / Quick-Load (`SAV` / `LD`, `R3`):** Binary `MWSV` v1 blob with FNV-1a checksum covering story state, units, HP/AP/stances, tactical turn order, RNG, tide, flags, and combat log. Auto-saves on entering combat and at each new round; **`LOAD SAVE`** appears right beside `SKIP [Y]` on Prologue 1/3 when a save exists.

## Narrative & Branching Choices (Act I: "Should Machines Rule Us?")

- **Cinematic 10-beat book-like opening (`MW_PHASE_STORY`):**
  - **Full-screen Prologue (3 pages + Chapter Title Card)** over a slow-drifting 3D view of the Salt Cistern with clean typography, drop-shadowed contrast, chapter progress dots, **`LOAD SAVE`**, and **`SKIP [Y]`**. Covers the Winter Wars, why humanity willingly ceded rule to the superintelligent **Archons** (`Aurelian Concord` vs `Vaelor Covenant`), and who **Oran** is / why he woke up chained beneath Verkh harbor.
  - **Narration bridges** between every encounter (*Bootsteps on Iron*, *Smoke and Limestone*, *The Engine Dies*) that pan the camera smoothly and trigger live world events — spawning Tarek & Maren with a crimson alarm flash, shockwave ring, camera shake, and breach SFX when the north wall blows open.
  - **Dedicated consequence / outcome beats** after every choice, including dramatic squad-loss scenes (**`TAREK WALKS OUT`** removes Tarek from the 3D scene immediately; **`SHAKEN TRUST`** weakens Maren on Round 1).
  - **Spotless cinematic framing:** Floating 3D-to-2D labels stay hidden during Prologue, Title, Narration, and Outcome beats, clip cleanly above the lower choice card (`sy <= 0.48`) during `CHOICE` beats, and clamp inside the horizontal viewport so `ESCAPE PAD` never clips.
- **Start completely solo (`Oran`):** Allies are **gained** during Decision 2 (`Tarek` or `Maren`) and can be **lost or strained** during Decision 3:
  - **Decision 1/3 · Warden Kess:** `[BRIBE]` (R3 backup) · `[CHALLENGE]` (`-10 HP` exposed, flood R2) · `[SLIP OUT]` (`+2 AP` in cover, prisoner drowns).
  - **Decision 2/3 · The Breach:** `[JOIN TAREK]` (heavy fighter) · `[SAVE MAREN]` (medic: passive + active `MED +10`) · `[STAY ALONE]` (`-1` ramp guard, `+2 R1 AP`, solo).
  - **Decision 3/3 · Archon Solis:** `[DEFY IT]` (`+8 Max HP`, `+1` pier guard) · `[ADMIT DOUBT]` (delays flood & holds 1 guard, Tarek walks out!) · `[IGNORE IT]` (`+2 R1 AP`, Maren shaken R1).
- **Shapeshifting is a small, costly last resort (`SHIFT`):** Max `1` use per scene, costs **`3.0 AP` AND `6.0 HP` metabolic strain** (refuses at `<= 8 HP`), and is pierced up close (`4.5` tiles for regular guards, `7.0` tiles for Warden Kess).
- **Aftermath summary:** Outcome, survivors/departures, philosophical stance (`Fierce Human Autonomy` → `Sympathetic to Stewardship`), `Autonomy / Conscience / Alert`, and every trade-off.
- **Edge-to-edge 120 Hz Android APK (`dev.maskward.game` v0.5.0):** Zero-Gradle NDK r28 build (`232K` `libmaskward.so`, `273K` APK) with `android:isGame="true"`, `android:appCategory="game"`, `res/xml/game_mode_config.xml`, Android **Performance** Game Mode, and automatic **Moto Gametime** activation.

## Project Layout

```text
maskward/
├── engine/         # git submodule -> maeehart/monokernel-iso
├── game/           # pure C99 cinematic story + tactical combat + VFX/AI/audio queues + save/load
│   ├── story.h/.c
│   └── maskward.h/.c
├── tests/          # deterministic logic tests + headless EGL/llvmpipe shot check
│   ├── test_maskward.c
│   └── render_shots.c
├── android/        # thin zero-Gradle ARM64 shell (120Hz, Game Mode, LabelView, procedural audio)
│   ├── build_apk.sh
│   ├── res/xml/game_mode_config.xml
│   ├── jni/maskward_jni.c
│   └── java/dev/maskward/game/
│       ├── MainActivity.java
│       └── SoundBank.java
└── docs/           # verified phone screenshots
```

## Backbone One / Gamepad Controls

Full controller playability from Prologue → Title Card → Narration → Decisions → Combat → Aftermath (zero touch required):

| Input | Prologue / Title / Narration | Decision Beats | Combat | Ending |
|---|---|---|---|---|
| **D-Pad / Left Stick** | — | Move highlighted choice (`▶`) | Move camera-relative 3D tile cursor (auto-previews path / shot%) | — |
| **A / Start** | Advance page / Wake up / Continue | Confirm choice | Move / Fire (`Start` ends turn in combat) | Play Again |
| **B / Back** | Back | Back | Clear preview & focus active unit (or **`BRACE`** if cursor is already on unit) | — |
| **X** | — | — | Activate **`AMBUSH`** (`3 AP` overwatch reaction shot) | — |
| **Y** | **Skip Prologue** (jumps to Act I) | — | End Turn | — |
| **LB (`L1`)** | — | — | Cycle attack mode (`SNAP 3` / `AIMED 5` / `SUPP 4`) | — |
| **RB (`R1`)** | — | — | Cycle enemy targets with shot% preview | — |
| **L3 / R3** | — / Quick-Save | — / Quick-Save | **`SHIFT`** (`-3 AP`, `-6 HP`) / **Quick-Save** | — |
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

### Verified Test Results (v0.5)

- **Host C99 unit tests:** `ALL MASKWARD v0.5 TESTS PASSED` (10-beat cinematic story, gain/lose Tarek, Maren active/passive heal & shaken, bribe R3 backup, costly minor SHIFT, `SNAP`/`AIMED`/`SUPPRESS` + `PINNED`, `BRACE`, `AMBUSH` armed, dynamic point lights, beam/popup projection, `MWSV` v1 Save/Load round-trip + corrupt-checksum rejection, sequential AI completion, extraction).
- **Headless Mesa `llvmpipe` (`960×540`):** `SHOT prelude | draws=4 tris=4872 err=0x0`, `SHOT breach | draws=4 tris=4872 err=0x0`, `SHOT combat | draws=4 tris=4872 err=0x0`.
- **Android hardware (Mali-G57 MC2, `2388×1080`, `PERFORMANCE` Game Mode + Moto Gametime active):** `232K` `libmaskward.so`, `273K` `maskward-debug.apk`, cold launch **`254 ms`** (`308 ms` on restart), **`119–120 fps`** with sculpted high-poly meshes (`4,142` / `3,660` tris), `Procedural sound bank ready (15 effects)`, auto-save + manual `SAV`/`LD` + `LOAD SAVE` verified, and live screenshots verified (`docs/phone_hp_oran_closeup.png`, `docs/phone_hp_guard_closeup.png`, `docs/phone_hp_firing.png`, `docs/phone_hp_combat.png`, `docs/phone_v05_ambush.png`, `docs/phone_v05_prologue_load.png`) with zero crashes/GL errors.

## License

MIT — see [LICENSE](LICENSE).
