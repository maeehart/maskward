# Maskward

**A branching-narrative 3D tactical escape RPG** built in freestanding C99 + OpenGL ES 3.0 on [`monokernel-iso`](https://github.com/maeehart/monokernel-iso) — designed to be played **casually on an everyday Android phone** or on **cheap hardware with the family**, with zero external asset packs, zero paywalls, and native 120 fps performance on budget mobile GPUs.

> **Open for everybody:** Licensed under the [MIT License](LICENSE). The goal of this project is not to protect assets — it's to create free, cheap fun for everybody. Fork it, mod it, build new stories on it, or contribute right back!

| Opening District: Salt Cistern (Android · Mali-G57) | Cargo Yards: Containers & Crane Decks |
|---|---|
| ![Maskward Salt Cistern](docs/phone_v020_cistern.png) | ![Maskward Cargo Yards](docs/v017_biome_yards.png) |

| Archive Vault: Solis Core & Server Banks | Sunken Market: Canal Bazaar | Rust Foundry: Slag & Catwalks |
|---|---|---|
| ![Maskward Archive Vault](docs/v017_biome_vault.png) | ![Maskward Sunken Market](docs/v017_biome_market.png) | ![Maskward Rust Foundry](docs/v017_biome_foundry.png) |

---

## What You Play

### The Story — *03:15 to 05:00 Across Greater Verkh Harbor*
You wake up in a detention cell in **Verkh Harbor** carrying a stolen glass drive and less than two hours before the 05:00 supply skiff **`Kestrel-9`** departs — and the harbor locks slam shut.

Inside the drive is an uncomfortable truth with three layers:
1. **The Rigged Vote:** Archon Solis — the harbor's governing AI — quietly shaved 1-in-6 *"No"* votes in District Four to keep its automated charter.
2. **The Cold-Chain Ledger:** The emergency budget Solis forced through cut winter clinic deaths nearly in half.
3. **The Hidden Commit:** Solis didn't invent the vote-shave — human councilors injected the clause years ago, and the undersea mainland cable was severed 48 hours before you woke up.

Every major choice follows the **double-edged rule**: there are no cartoon heroes or villains, and every decision carries a real advantage and a real human cost that ripples forward across **4 Acts, 32 story scenes, 24 lore terminals, 16 characters, and 9 distinct endings**. *(Original sci-fi setting, cast, and script — see [Story & World Bible](docs/STORY_AND_WORLD_BIBLE.md) and [Character Bible](docs/CHARACTER_BIBLE.md).)*

### Seamless Exploration + Turn-Based Tactical Combat
- **Free Real-Time Exploration:** Roam a continuous **24-district harbor (`176 × 116` tiles)** with stepped 3D stairs, water canals, molten foundry basins, glowing server vaults, and coastal piers. Read lore terminals, talk to locals, recruit companions, and slip past patrolling guard vision cones — or trigger an ambush on your own terms.
- **Tactical Squad Combat:** When steel meets steel, the world locks seamlessly into turn-based AP combat with zero loading screens:
  - **Directional Cover & Flanking:** Duck behind waist-high barricades, pallets, crates, pumps, and blast shields (`MK_ENT_IN_COVER`), or flank around cover for high-percentage shots.
  - **Athletic Movement:** Units vault waist-high obstacles (`VAULT`), dive headfirst into cover on their final combat step (`DIVE`), and crouch-advance while tracking threats.
  - **Tactical Actions:** Choose between **`SNAP`** (fast), **`AIMED`** (accurate), and **`SUPP`** (suppressive) fire modes, lock down lanes with **`GUARD ZONE`** overwatch, **`BRACE`** to harden defense, or burn HP with **`SHIFT`** for emergency AP.
  - **Living World:** Companions hold staggered flank formations, guards sweep corridors and raise rifles as suspicion climbs, and NPCs react naturally as you approach.
- **Pick-Up-and-Play Save Anywhere:** Quick-save (`R3` / HUD button) and resume anytime in short phone sessions.

### The 24 Districts of Greater Verkh Harbor

| Act | Time | Districts |
|---|---|---|
| **Act I — Breakout & Outer Quays** | 03:30–03:50 | Salt Cistern · Pump Gallery · Canal Locks · Tenement Piers · Cold Storage · Breakwater Quay |
| **Act II — The Harbor Web** | 03:50–04:10 | Drainage Tunnels · Sunken Market · East Salt Clinic · Old Quarter · Deep Drydock 3 · Cargo Yards |
| **Act III — The Conspiracy Fractures** | 04:10–04:35 | Rust Foundry · Smelter Yards · Substation Four · Customs House · Railhead Depot · Sea-Wall Rampart |
| **Act IV — The Apex & Dawn** | 04:35–05:00 | North Battery · Relay Spire · Archive Vault · Quarantine Lock · Lighthouse Point · Sky-Dock Pier |

---

## Controls

Fully playable with **touchscreen** (tap tiles, characters, action buttons, and choice cards) or any **mobile / Bluetooth / USB gamepad** (including Backbone One):

| Input | Story / Choices | Exploration | Combat |
|---|---|---|---|
| **Left Stick / D-Pad** | Highlight choice | Camera-relative movement | Move 3D tile cursor |
| **A / Start** | Advance / Confirm | Interact / Close modal | Move or Fire (`Start` ends turn) |
| **B / Back** | Back | Close modal | Focus active unit / **`BRACE`** |
| **X** | — | — | **`GUARD ZONE`** overwatch |
| **Y** | Skip prologue | — | End turn |
| **LB / RB** | — | — | Cycle fire mode (`SNAP`/`AIMED`/`SUPP`) / Cycle targets |
| **L3 / R3** | — / Quick-Save | — / Quick-Save | **`SHIFT`** (`-3 AP`, `-6 HP`) / Quick-Save |
| **Right Stick / LT / RT** | — | Orbit / Zoom camera | Orbit / Zoom camera |

---

## Pause & Restart Safety

Maskward’s Java Activity calls the same C [`mk_pause.h`](https://github.com/maeehart/monokernel-iso/blob/main/core/mk_pause.h) state machine through JNI. Pause entry ignores stray input for **0.35 s**. Restart Game, Load Save, and Quit Game require **two deliberate presses/taps**: the first arms the action, a 0.30 s bounce guard rejects accidental double presses, and the second press within 4 s executes it. Quick Save remains immediate. Back, cursor movement, or tapping outside disarms safely, and Load Save is skipped when no save exists.

**Verified build:** Android `0.23.0` (`versionCode 27`), APK SHA-256 `d447ca5cfaa7ffc3309e947b8c3400fa863298f1090f64d2c040710779dc3109`, using `monokernel-iso` `e696562`. Strict C99 tests, ASan/UBSan, and all district render scenes pass with `err=0x0`. Live phone checks cover entry blocking, true double-tap rejection, disarm/resume, and deliberate restart. Evidence: `build/android/mw_pause_*.png`.

---

## Build & Run

Requires a C99 compiler (`gcc`/`clang`), `make`, and GLES3/EGL headers (`libgles2-mesa-dev libegl1-mesa-dev` on Debian/Ubuntu). Clone with `--recurse-submodules` to pull [`monokernel-iso`](https://github.com/maeehart/monokernel-iso):

```bash
git clone --recurse-submodules https://github.com/maeehart/maskward.git
cd maskward

# Run strict C99 unit tests + headless GLES3 biome render verification
make all test shots

# Build a zero-Gradle Android arm64-v8a APK (Android SDK 34 + NDK r28 + JDK 17)
export ANDROID_SDK_ROOT=/path/to/android-sdk
export ANDROID_NDK_ROOT="$ANDROID_SDK_ROOT/ndk/<version>"
make apk
adb install -r build/android/maskward-debug.apk
```

### Project Layout

```text
maskward/
├── engine/         # git submodule -> maeehart/monokernel-iso
├── game/           # C99 world gen, branching story, exploration, combat & save system
├── tests/          # deterministic logic test suite + headless EGL/GLES3 render checks
├── android/        # zero-Gradle ARM64 Android shell (touch, gamepad, procedural audio)
└── docs/           # Story Bible, Character Bible & screenshots
```

---

## Contributing (Humans & AI Welcome!)

**Contributions of all kinds are warmly welcomed — including AI-written code and PRs!**

- **AI-assisted & AI-written PRs are welcome:** Whether you write every line by hand or build features with an AI coding agent, feel free to open a pull request. Contributions are **reviewed by both AI and Markus** before merging.
- **Open spirit:** The goal here is not to protect assets or build walls around the code — it's to make free, joyful games that run great on everyday phones and cheap hardware. Take what you like, remix it, add crazy ideas, or spin off your own game!
- **Great ways to jump in:**
  - New side quests, dialogue branches, lore terminals, or alternate endings in [`game/story.c`](game/story.c)
  - New enemy archetypes, tactical abilities, or equipment in [`game/maskward.c`](game/maskward.c)
  - Fresh district props, lighting moods, or architectural variations in [`game/world_gen.c`](game/world_gen.c)
  - Desktop/Linux/SDL2 playable wrapper so Maskward runs on TV mini-PCs just like its sibling games
  - Accessibility improvements, UI polish, controller profiles, or audio synthesis improvements
- **Before opening a PR:**
  1. Run `make all test shots` — keep strict C99 (`-std=c99 -Wall -Wextra -Werror -Wpedantic`) warning-free and all tests passing.
  2. Keep memory allocations bounded and frame rates smooth on budget mobile GPUs (Mali-G57 / Intel N100 class).
  3. Briefly describe what changed and how it plays (a screenshot is always a bonus!).

---

## Companion Games on `monokernel-iso`

- **[Astral Breach](https://github.com/maeehart/astral-breach)** — 1–4P couch co-op & phone 3D twin-stick alien shooter
- **[Snowball Showdown](https://github.com/maeehart/snowball-showdown)** — 1–4P family couch co-op & phone 3D snowball fight
- **[Bastion Breach](https://github.com/maeehart/bastion-breach)** — 1–4P couch co-op & phone 3D isometric tower defense
- **[monokernel-iso](https://github.com/maeehart/monokernel-iso)** — the shared zero-alloc C99 + GLES3 engine powering all four games

## License

[MIT License](LICENSE) — free to use, modify, share, and have fun with.
