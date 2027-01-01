# Maskward

**A branching-narrative 3D tactical escape RPG** built in freestanding C99 on top of [`monokernel-iso`](https://github.com/maeehart/monokernel-iso) (included as the `engine/` git submodule).

*Current milestone: **v0.22.1 — 24-District Greater Verkh Harbor, 4-Act Story (9 Endings) & Detailed Humanoid Rig (120 fps native Mali-G57)***

> **Made for casual phone play & cheap hardware with family:** *Maskward* is part of a four-game open-source collection meant to be played casually on an everyday Android phone or on cheap mini-PCs/TV boxes with the family — zero heavy downloads, zero paywalls, zero external asset packs. Licensed under the [MIT License](LICENSE): anybody can take these games, fork them, remix them, and create great fun with them!
>
> **Companion games on [`monokernel-iso`](https://github.com/maeehart/monokernel-iso):** [Astral Breach](https://github.com/maeehart/astral-breach) (1–4P co-op alien shooter) · [Snowball Showdown](https://github.com/maeehart/snowball-showdown) (1–4P family snowball arcade) · [Bastion Breach](https://github.com/maeehart/bastion-breach) (1–4P co-op tower defense)

> **Original IP notice:** *Maskward* is a completely original sci-fi setting, cast, and script. It explores the broad genre question of whether humanity should yield self-rule to benevolent superintelligent AIs — with zero borrowed characters, factions, locations, terminology, or text.

## v0.20.0 — Lifelike Character Behavior & Visual Grounding (Mali-G57 MC2 · 2388×1080)

![v0.20 live Cistern on Moto G Power](docs/phone_v020_cistern.png)

- **Critical non-MDI rig fix (`monokernel-iso 20e4a6d`):** Fixed missing `baseInstance` offset on vertex attribute 8 (`aInstAnim2`) in `bind_inst_attribs_at()`. On non-MDI GPUs including Moto G Power (Mali-G57 MC2) and software GLES, every non-first mesh bucket (`Enemy`, `Civilian`, `Medic`, `Trader`) previously read instance 0's twist/clip/stride packet; all characters now animate with their own exact biomechanical pose.
- **Organic micro-motion & visual grounding:** Preserved per-actor `seed` across `mk_anim_state_snap()` so squads no longer breathe in lockstep; added slow ~12 s contrapposto weight shifts, saccadic look-and-hold idle glances, asymmetric breathing, live cover-crouch peering, relaxed asymmetric unarmed arm hang, natural foot toe-out, damped head/torso follow (`smooth_aim_yaw`), vestibular head stabilization, centripetal turn-in banking, double-support stop settling, per-vertex crevice AO (`aJoint.z`), material-aware skin/cloth/armor/weapon VS shading with fixed true-emissive gating, and soft FoW-aware analytical ground contact shadows.
- **Living world behaviors:** Neutral NPCs (Tomas, Voss, Pip, Nila) notice and track Oran on approach while unrecruited Tarek & Maren face each other in quiet conversation; dormant guards use smooth look-pause-look plateau watch sweeps instead of continuous sine oscillation and visibly raise rifles into `MK_STANCE_AIM` as suspicion rises; Oran glances toward spotting guards and nearby NPCs in peripheral view; recruited companions follow in a staggered natural flank formation with damped turns and watch corridors when halted.
- **Verified on-device & automated:** Installed `versionCode 22` / `versionName 0.20.0` on Moto G Power (Mali-G57 MC2), APK SHA-256 `649ff3abedf02fc6970560c73342ff3badd479233a109372c82324f27b74b855` (`libmaskward.so` `2a6759420600ea28de9fe37f3993c8084a797d4673562d6094a2e0d8a4e6e8e1`). Runtime logged `Initialized v0.20.0: ARM / Mali-G57 MC2 | map=84x56 | ready=1` with live visual verification. Strict C99 tests (including `test_v020_living_world_behaviors()`), ASan/UBSan, and all six biome renders pass with `err=0x0`.

## v0.19.0 — Calm Exploration & Verified Performance (Mali-G57 MC2 · 119 fps in Cell 1)

| Pre-Armor Civilian Details | Armed Low-Ready POI Glance |
|---|---|
| ![v0.19 civilian](docs/phone_v019_civilian.png) | ![v0.19 armed POI](docs/phone_v019_armed_poi.png) |

- **Connected, detailed humanoids (`monokernel-iso f16b236`):** Refined the pre-armor civilian torso, open collar/lapels, flush undershirt, flap pockets, rolled cuffs, natural forearms, wristwatch, and sculpted hands, alongside the existing welded two-bone arm IK and solid torso joints. Close-ups verify connected shoulders/arms rather than detached parts.
- **Calm POI head-look, not gun pointing:** Nearby points of interest now produce a restrained head glance with subtle shoulder follow while the weapon stays in relaxed low-ready carry. Moving characters only glance toward POIs ahead/beside them; a POI behind does not override forward look direction.
- **Position-driven bug fixed:** Exploration does not reliably set `world.vx/vy`, so the interrupted change could never enter its strolling branch. It now uses the animation controller's measured displacement speed. `test_v019_calm_poi_head_look()` covers both standing glances and the moving-behind case.
- **Two optimization passes:** Cheaper animation math, FoW dirty checks, shadow/prepass reductions, terrain chunk culling, vertex-shader fidelity work, branchless water effects, tile-coherent light-prefix early-out, and deferred offscreen animation updates for large crowds.
- **Fresh alternating N100 A/B:** Median frame time improved **8.7%** in Astral opening (`8.834 → 8.063 ms`), **8.5%** in sector 10 wave 3 (`9.143 → 8.367 ms`), and **13.0%** in Snowball (`8.732 → 7.601 ms`). Hardest-wave median is about `119.5 fps`, so no unconditional 120 fps claim is made there. Full method and runs: [`engine/docs/OPTIMIZATION_2026_12_28.md`](https://github.com/maeehart/monokernel-iso/blob/main/docs/OPTIMIZATION_2026_12_28.md).
- **Verified on-device & automated:** Installed `versionCode 21` / `versionName 0.19.0`, APK SHA-256 `4077c5cad497a3dc0e38b593531e3f05ca3bd84c669e55c7b8e16e2481bc0d8c`. Cell 1 remains about `119 fps`. Strict C99 tests, the new POI regression, ASan/UBSan, all six biomes, all four shader profiles, and ARM64 packaging pass with `err=0x0`.

## v0.18.0 — Seamless Rigging & Tactical Acrobatic Movement (Mali-G57 MC2 · 119.5–119.8 fps)

- **Zero disconnected arms or upper torso (`monokernel-iso 631bc46`):** Replaced detached weapon-arm pivots with analytical 2-bone arm IK (`mkArmIK`) keeping shoulders welded to the clavicle and hands locked on rifle grips/tablets in every pose, paired with 9–10 ring lumbar-to-thorax lofts, rigid thoracic bone weighting (`spT = smoothstep(0.0, 0.36, segT)`), overlapping hip/knee/deltoid/elbow spheres, and tucked pauldrons.
- **Deep cover crouch & crouched combat movement:** Combat units automatically synchronize `MK_ENT_IN_COVER` / `MK_ENT_FULL_COVER` on battle entry, move completion, and reserve arrival — hunkering deeply under low cover (`pelZ = -0.43 m`), peek-aiming when targeting a shot, and advancing crouched (`action2 = 1`) while continuously tracking the nearest threat with their weapon and upper torso.
- **Headfirst cover dive & parkour vault over low cover:** Marked waist-high tactical cover across all six zones with `MK_TILE_VAULTABLE` (strictly excluding locked prison bars, Nila's cage bars, tall steam valves, roofed market awnings, and shipping containers). Both squad and AI pathfind (`mk_find_path`) and vault athletically (`MK_ANIM_VAULT`, with midpoint Guard Zone ambush checks so enemies cannot leap past overwatch) over sandbags, pallets, pumps, consoles, handcarts, forge machinery, and blast shields — and leap headfirst (`MK_ANIM_DIVE_COVER`) on their final combat step into cover.
- **Verified on-device & automated:** Built ARM64 APK (`601 KiB`, `libmaskward.so` `551 KiB`, SHA-256 `49b68c53937db7042118c23abca7148f419a5264823e3ff04942cf0a789c2278`), installed as `versionCode 20` / `versionName 0.18.0` on Moto G Power (Mali-G57 MC2, `119.5–119.8 fps`). Strict C99 build, `test_v018_crouch_dive_and_vault()`, ASan/UBSan, and all 6 biome headless renders pass with `err=0x0`.

## Live Phone Verification (v0.17.0 · Mali-G57 MC2 · 2388×1080 · 102–119.5 fps)

| Live Moto G Power: Salt Cistern Opening (`119.5 fps`) | Cargo Yards: Unified Corrugated ISO Containers & Crane Blast Shields |
|---|---|
| ![v0.17 live cistern](docs/phone_v017_cistern.png) | ![v0.17 yards](docs/v017_biome_yards.png) |

| Archive Vault: Server Cabinets & Archon Core Spire | Sunken Market: Paired Bazaar Awning & Merchant Handcarts | Rust Foundry: Catwalk Machinery & Steam Valve |
|---|---|---|
| ![v0.17 vault](docs/v017_biome_vault.png) | ![v0.17 market](docs/v017_biome_market.png) | ![v0.17 foundry](docs/v017_biome_foundry.png) |

- **Realistic 7.3-head humanoids (`monokernel-iso ac44df4`):** Rebuilt all five humanoid meshes (`Ranger`, `Enemy`, `Civilian`, `Medic`, `Trader`) to ~1.68 m anatomical adult proportions (`hip=0.84 m`, `L1=L2=0.38 m`) with sculpted heads (jaw, chin, nose, brows, eyes, mouth, ears, hair/bun/beard), multi-part combat/work boots, tucked shoulders with zero detached ball joints, open-front split field trenchcoats/dusters showing striding legs underneath, FAST ballistic helmet + SAPI plate carrier + mag pouches (Ranger), and faceted riot helmet + respirator canisters + ceramic cuirass (Enemy).
- **Natural material contrast (`aJoint.w` bit 2):** Skin, hair, bare hands, boots, leather belts/holsters/satchels, hats, and packs preserve natural material colors while primary armor/jackets take team hue with a harmonious desaturated slate trim (no complementary-color smudge bands).
- **Zero "strange cubicles" — purposeful zone architecture (`MK_TSTYLE_*`):** Tagged every cover element across all six districts in [`world_gen.c`](game/world_gen.c) (preserving style bytes across weathering) and inherited surrounding walkable floor colors under every prop (`sample_neighbor_floor_rgb()`):
  - **Salt Cistern:** steel detention bunks in Cell 1 & Cell 2, recessed drain grate & breaker riser, cylindrical basin water pumps, concrete-and-sandbag warden barricades, slatted cargo pallets, steel-flanged columns, CRT console, med-chest, and iron cell bars.
  - **Rust Foundry:** spoked red steam-valve manifold, cooling pump, riveted catwalk furnace/transformer housings, flanged smelter pillars, salvage fuel-cell rack, and Nila's iron cage bars.
  - **Sunken Market:** connected wide bazaar awning stall, wheeled wooden merchant handcarts (replacing isolated 1×1 stalls), and Canal Bridge sandbag checkpoints.
  - **Archive Vault:** 24 obsidian server rack cabinets with glowing cyan blade LEDs, angled CRT consoles, and the glowing Solis Archon Core spire.
  - **Cargo Yards:** multi-tile unified corrugated steel ISO shipping containers with corner twist-lock castings, harbor freight pallets, and crane-deck blast shields.
  - **Sky-Dock Pier:** angled yellow-rimmed blast deflectors and armored deck pylons framing Captain Dren's landing apron.
- **Verified on-device:** Built ARM64 APK (`589 KiB`, `libmaskward.so` `540 KiB`, SHA-256 `8fc3cb37137d07d17d8572f3cc840e0fd2fb60acd6f2ab75f827c01d7e8c55d6`), installed as `versionCode 19` / `versionName 0.17.0` on Moto G Power (Mali-G57 MC2, `2388×1080`). Runtime logged `Initialized v0.17.0: ARM / Mali-G57 MC2 | map=84x56 | ready=1` with `101.7–119.5 fps` and zero GL errors.
- **Automated & trickle verification:** Strict `-std=c99 -Wall -Wextra -Werror -Wpedantic` builds, unit tests (including `test_v017_architectural_cover_styles()`), ASan/UBSan, all 4 GPU shader profiles (`generic`, `mali_g57`, `intel_uhd`, `amd_igpu`), all 6 Maskward biomes, plus [Astral Breach](https://github.com/maeehart/astral-breach) and [Snowball Showdown](https://github.com/maeehart/snowball-showdown) headless renders all pass with `err=0x0`.

## Live Phone Verification (v0.16.0 · Mali-G57 MC2 · 2388×1080 · 109–120 fps, scene-dependent)

| Round 1 Guard Zone Armed | Zone Consumed After Entry |
|---|---|
| ![v0.16 guard R1](docs/phone_v016_guard_r1.png) | ![v0.16 guard fired](docs/phone_v016_guard_fired.png) |

| Round 2 Armed Separately | Round 3 Expired | Round 3 Re-armed |
|---|---|---|
| ![v0.16 guard R2](docs/phone_v016_guard_r2.png) | ![v0.16 expired R3](docs/phone_v016_guard_expired_r3.png) | ![v0.16 re-armed R3](docs/phone_v016_guard_rearmed_r3.png) |

- **Visible targeted overwatch:** `X` arms a circular 3×3-tile zone centered on the selected visible tile. The center must be within weapon range and have a valid shot path; invalid centers are rejected without spending AP. A cyan ring and round label show the exact trigger area.
- **Sound trigger logic:** Enemies trigger the zone when starting or finishing a movement step inside it, including enemies that begin inside and try to leave. There is no shot outside the zone. Activation costs `3 AP` and includes one shot; there is no second AP charge.
- **Per-round lifecycle:** One shot consumes the activation. Every unused zone expires at round end, and the player must arm a new zone each round. Save/load never restores an active zone. The guard button becomes available again after firing or expiry.
- **Verified on-device:** Installed `versionCode 18` / `versionName 0.16.0`, APK SHA-256 `e8691810035c8a86681699ae7d4d996b825128932acf4d9a741a64b732648f31`. Live captures show R1 armed/fired, R2 armed, R3 expired, and R3 re-armed. An out-of-range center was also rejected correctly. [Invalid-range capture](docs/phone_v016_guard_invalid_range.png).
- **Automated verification:** Strict C99 tests cover outside-zone safety, entry, starting inside, exact AP accounting, round expiry, reactivation, ring metadata, and save/load clearing. ASan/UBSan, all six biomes, and ARM64 packaging pass with `err=0x0`.

## Live Phone Verification (v0.15.0 · Mali-G57 MC2 · 2388×1080 · 91–120 fps, scene-dependent)

| Detail-Preserving Cell 1 Palette (`120 fps`) | Directional Cover: `BRACE+LOW N -60%` (`91 fps`) |
|---|---|
| ![v0.15 cell](docs/phone_v015_cell.png) | ![v0.15 cover](docs/phone_v015_cover.png) |

| Covered Combat Target (`94 fps`) | Firing From Cover: `14` Damage (`93 fps`) |
|---|---|
| ![v0.15 combat](docs/phone_v015_combat.png) | ![v0.15 fire](docs/phone_v015_fire.png) |

- **Detailed character color (`monokernel-iso 31b109a`):** Replaced monochrome tint multiplication with material-aware coloring. Armor takes the character hue, secondary panels get a restrained complementary accent, and dark suits, natural heads, visors, trim, and weapons retain distinct colors. The shared shader improves Maskward, Astral Breach, Snowball, and the engine demo.
- **Directional cover:** Low cover reduces damage only from its covered side; full cover blocks that side but permits validated lean-out routes; attacks from other directions flank and avoid the penalty. Real-time projectile damage now follows the same rule in both SoA and AoS paths.
- **Clear direction UI:** Cursor and sight-line tags show `FULL W`, `LOW E`, `FLANK S`, `LEAN L`, and related directions. Nameplates show adjacent cover such as `BRACE+LOW N -60%`. Tracers originate at the actual lean position rather than passing through a wall from the character center.
- **Verified on-device:** Installed `versionCode 17` / `versionName 0.15.0`, APK SHA-256 `21091455c1313cd643c1b4376b2a26efe042cf4a95d3181e1d5c630d3d60f7c2`; runtime logged `Initialized v0.15.0 … ready=1`. Cell 1 measured `120 fps`, covered combat approximately `91–94 fps`, and a covered SNAP shot hit for `14` while preserving the directional badge.
- **Automated verification:** Strict C99 builds, directional/lean/flank and real-time damage tests, all game suites, ASan/UBSan, generic/Mali/Intel/AMD shader paths, all six Maskward biomes, and ARM64 packaging pass with `err=0x0`.

## Live Phone Verification (v0.14.0 · Mali-G57 MC2 · 2388×1080 · 86–120 fps, scene-dependent)

| Distance-Locked Mid-Stride Exploration (`120 fps`) | Independent Upper-Body Aim on Kess (`88 fps`) |
|---|---|
| ![v0.14 walk](docs/phone_v014_walk.png) | ![v0.14 aim](docs/phone_v014_aim.png) |

| Cell 1 Exploration (`119 fps`) | Tactical BRACE Kneel (`86 fps`) |
|---|---|
| ![v0.14 cell](docs/phone_v014_cell.png) | ![v0.14 brace](docs/phone_v014_brace.png) |

- **Shared engine rig (`monokernel-iso f3115c3`):** Two-bone analytical leg IK, scale-aware distance-locked gait, walk/jog/sprint/strafe/backpedal selection, independent lower-body heading and upper-body aim, smooth crouch, and 16 idle/action clips. The same standalone `MK_AnimState` API now also drives Astral Breach and Snowball overlay characters.
- **Gameplay-driven animation:** Drain stash/caches/valves/rescues use reach clips; snap/suppression fire, damage flinch, Maren's med-patch, Nila's EMP throw, and SHIFT dash have distinct clips. Enemies and squadmates keep smooth non-teleporting combat movement.
- **Clean state transitions:** Spawn, teleport, entity reuse, and `MWSV v3` save/load clear stale action, crouch, speed, and gait history while preserving intentional scale/stance. Load finalization may begin a fresh blend into a saved BRACE stance without resurrecting the old pose.
- **Verified on-device:** Installed `versionCode 16` / `versionName 0.14.0` (APK SHA-256 `ed5f3b9431e9b653ecd34c307627186301e6e7db1314d641873c7374e156371a`); drain-stash unlock, free walk, Kess dialogue/challenge, RB target selection (`75% · FLANK`), a `14`-damage SNAP hit, and BRACE all worked. Exploration measured `119–120 fps`; wide story/combat views measured approximately `86–108 fps` depending on framing and scene load. No crash or shader/GL error was observed.
- **Automated verification:** Strict C99 build, expanded distance-phase and save/load tests, ASan/UBSan, all six headless biomes with `err=0x0`, and ARM64 APK packaging all pass.

## Live Phone Verification (v0.12.0 · Mali-G57 MC2 · 2388×1080 · 92–120 fps · Real-Time Shadows)

| Cell 1: Real Iron Bars, Puddles & Shadows (`120 fps`) | Armed Mid-Stride & Cell 2 Tomas (`94 fps`) | Wide Breach: Streetlamps, Pipes, Med-Chest & Slag (`100 fps`) |
|---|---|---|
| ![v0.12 Cell 1](docs/phone_v012_cell1.png) | ![v0.12 Walk](docs/phone_v012_walk.png) | ![v0.12 Breach](docs/phone_v012_breach.png) |

| Combat Cover Crouch, Crimson Alarm & LoS (`93 fps`) | Sunken Market: Covered Bazaar Canopies & Canal | Sky-Dock Pier: `Kestrel-9` Hover-Skiff & Apron |
|---|---|---|
| ![v0.12 Combat](docs/phone_v012_combat.png) | ![v0.12 Market](docs/biome_v012_market.png) | ![v0.12 Sky-Dock](docs/biome_v012_skydock.png) |

## Live Phone Verification (v0.11.0 · Mali-G57 MC2 · 2388×1080 · 89–120 fps)

| Unarmed Oran & Sealed Cell 2 (`120 fps`) | Armed Oran After Drain Stash (`119 fps`) | Breach: Tarek (`RANGER`) & Maren (`MEDIC`) (`92 fps`) |
|---|---|---|
| ![v0.11 Locked cell](docs/phone_v011_cell_locked.png) | ![v0.11 Open cell](docs/phone_v011_cell_open.png) | ![v0.11 Breach](docs/phone_v011_breach.png) |

| Combat Cover Shield (`LOW -25%`) + Dashed LoS (`89 fps`) | Sunken Market: Wide-Hat Voss & Unarmed Pip |
|---|---|
| ![v0.11 Combat LoS](docs/phone_v011_combat_los.png) | ![v0.11 Market](docs/biome_v011_market.png) |

## Live Phone Verification (v0.10.0 · Mali-G57 MC2 · 2388×1080 · 113–119.5 fps)

| Prologue II: Both Halves of the Drive | Locked Cell 1, Cell 2 Bars & `NOTICE 411` Outside (`119 fps`) | Drain Stash Opens Cell 1 Live (`119 fps`) |
|---|---|---|
| ![v0.10 Prologue](docs/phone_v010_prologue.png) | ![v0.10 Locked cell](docs/phone_v010_cell_locked.png) | ![v0.10 Drain stash](docs/phone_v010_stash.png) |

| Open Cell 1, Locked Tomas Callout & Kess Cone (`113 fps`) | Updated `WHO` Dossier (`114 fps`) |
|---|---|
| ![v0.10 Open cell](docs/phone_v010_cell_open.png) | ![v0.10 WHO dossier](docs/phone_v010_who.png) |

## Live Phone Verification (v0.9.0 · Mali-G57 MC2 · 2388×1080 · 119 fps)

| Prologue launch | Opening exploration: only the initial fireteam is visible; reserves are hidden |
|---|---|
| ![v0.9 launch](docs/phone_v09_launch.png) | ![v0.9 exploration](docs/phone_v09_explore.png) |

## Live Phone Screenshots (v0.8.0 · Mali-G57 MC2 · 2388×1080 · 118–120 fps · Performance Game Mode)

| Cellmate, Grounded `LOG: NOTICE 411` & Water Caustics (`119 fps`) | Lore Terminal `+4% INTEL!` Reward (`120 fps`) | Cellmate Callout & Sight Cones (`118 fps`) |
|---|---|---|
| ![v0.8 Cell view](docs/phone_v08_cell.png) | ![v0.8 Lore modal](docs/phone_v08_lore.png) | ![v0.8 Callout and cones](docs/phone_v08_cones.png) |

| Rust Foundry: Swirling Slag Veins & Captive Nila | Sunken Market: Organic Canal & `LOG: VOTED YES` | Combat `MOVE` Tile-Edge Highlight (v0.7.1) |
|---|---|---|
| ![v0.8 Foundry](docs/biome_v08_foundry.png) | ![v0.8 Market](docs/biome_v08_market.png) | ![Move cursor](docs/phone_v071_move.png) |

## Live Phone Screenshots (v0.7.1 Combat & Cinematic Director)

| `BRACE` Square Highlight & Shield Icon (`111 fps`) | `MOVE` Edges, Dashed Path & Arrow (`106 fps`) | `FIRE` Reticle Highlight & Hit% (`105 fps`) |
|---|---|---|
| ![Brace cursor](docs/phone_v071_brace.png) | ![Move cursor](docs/phone_v071_move.png) | ![Fire cursor](docs/phone_v071_fire.png) |

| Opening Pan: Warden Kess & Sight Cones | Opening Pan: `[A]` North Breach Ring | Live Close-Only Cones & Rings (`114 fps`) |
|---|---|---|
| ![Opening pan Kess](docs/phone_v07_open_kess.png) | ![Opening pan Breach](docs/phone_v07_open_breach.png) | ![Explore cones](docs/phone_v07_explore_cones.png) |

## Live Phone Screenshots (v0.6.0 Baseline)

| Holding Cell Exit & 6-District Minimap (`119 fps`) | Dry Pier Confrontation & `[A]` Prompt (`113 fps`) | Choice 1/6 Trade-Off Card (`111 fps`) |
|---|---|---|
| ![Explore view](docs/phone_v06_explore.png) | ![Kess prompt](docs/phone_v06_kess.png) | ![Kess choice](docs/phone_v06_choice.png) |

## All 6 Harbor Environments (`84 × 56 = 4,704` tiles · `12.25×` original area)

| Salt Cistern (Detention Block B) | Rust Foundry (Slag & Catwalks) | Sunken Market (Canal & Bridges) |
|---|---|---|
| ![Salt Cistern](docs/v06_biome_cistern.png) | ![Rust Foundry](docs/v06_biome_foundry.png) | ![Sunken Market](docs/v06_biome_market.png) |

| Archive Vault (Solis Shard Dais) | Cargo Yards (Container Gauntlet) | Sky-Dock Pier (Extraction Skiff) |
|---|---|---|
| ![Archive Vault](docs/v06_biome_vault.png) | ![Cargo Yards](docs/v06_biome_yards.png) | ![Sky-Dock Pier](docs/v06_biome_skydock.png) |

### High-Poly Tactical Models & Firing VFX (`monokernel-iso` `a4ea2b6`)

| Sculpted Operative (Oran) | Sculpted Heavy Guard | Laser Tracer & Muzzle Flash VFX |
|---|---|---|
| ![Oran close-up](docs/phone_hp_oran_closeup.png) | ![Guard close-up](docs/phone_hp_guard_closeup.png) | ![Firing VFX](docs/phone_hp_firing.png) |

## Campaign Foundation in v0.6.0 (superseded by v0.9.0 below)

- **12.25× Larger Seamless Harbor (`game/world_gen.h/.c`):** Expanded from `24 × 16` (`384` tiles) to a single seamless **`84 × 56` (`4,704` tiles)** map connecting **6 visually distinct districts** via 4-tile-wide doorways, elevation ramps (`0.00 → 0.36 → 0.72`), and **53 static atmospheric lights** (leaving `11` slots for live muzzle/tracer glow up to `MK_MAX_LIGHTS = 64`):
  1. **Salt Cistern:** Holding cells (widened 4-tile exit), flooded turquoise basin, amber lanterns, crimson breach alcove.
  2. **Rust Foundry:** Oxidized iron/copper walkways, molten orange slag channels, elevated steel catwalk (`z=0.72`), steam sabotage valve, Engineer Nila's cage.
  3. **Sunken Market:** Warm sandstone bazaar, crimson/gold canopies, north–south teal canal with twin stone bridges, Merchant Voss's black-market stall, Dockhand Pip, dead-drop.
  4. **Archive Vault:** Obsidian & marble cathedral aisle, glowing sapphire server monoliths, Warden override console, Archon Solis Shard dais (`z=0.36`).
  5. **Cargo Yards:** Rain-slate concrete, ochre/crimson/steel-blue shipping containers, elevated crane sniper deck (`z=0.72`).
  6. **Sky-Dock Pier:** Brushed steel deck, blast shields, Captain Dren boss encounter (`1.16×` scale), emerald extraction skiff pad (`z=0.72`).
- **Real-Time Free-Stick Exploration (`MW_PHASE_EXPLORE`):**
  - Move freely outside combat using the **Left Stick** (camera-relative velocity, X/Y slide collision, ground-Z snapping, walk bob, throttled footsteps) or **D-Pad**.
  - **A\* Tap-to-Walk:** Touch taps compute a deterministic `mk_find_path()` waypoint path so Oran navigates smoothly around cell walls, doorframes, and crates.
  - **Trailing Squad:** Recruited allies (`Tarek`, `Maren`, `Nila`) smoothly follow Oran's breadcrumb trail across districts.
  - **Spatial Guidance UI:** Live **6-district minimap** (top-right, showing player, allies, guards, interactables, and objective star), top-left **`OBJ:` distance strip**, district arrival banners, and bottom-center **`[A]` interact prompt**.
  - **Seamless Encounter Transitions:** Dormant zone guards spawn neutral and flip hostile only when their district encounter begins. Clearing an encounter restores `+10 HP`, awards salvage/charges, and drops directly back into free exploration.
- **Expanded Branching Story, Allies & 4 Endings (`game/story.h/.c`):**
  - **6 double-edged in-world choices:** Warden Kess (`Bribe`/`Challenge`/`Slip Past`), The Breach (`Tarek`/`Maren`/`Solo`), Foreman Bram (`Shift Bluff`/`Pay Passage`/`Force Through`), Sunken Market (`Expose Dead-Drop`/`Bribe Drifters`/`Bridge Ambush`), Archon Solis Shard (`Purge`/`Copy & Spare`/`Accept Escort`), and the Sky-Dock Finale.
  - **27 world interactables & 6 Lore Terminals** exploring both sides of the AI-vs-humanity question (plus Oran's personal backstory as a former harbor voting-relay architect).
  - **Recruitable Ally #3 & Upgrades:** Free **Engineer Nila** in the Rust Foundry for **`EMP` (`3 AP`: `-6 HP`, `-6 AP`, `PINNED`)**; spend **Salvage Cells** at **Merchant Voss** in the Sunken Market (`+5 DMG` coil pack, then `+15 Max HP` composite armor + full heal).
  - **Dynamic Loyalty Departures:** Purging the Shard drives **Maren** away; copying with low autonomy or accepting Solis's escort drives **Tarek** out.
  - **4 Distinct Endings:** *Out Beyond the Breakwater*, *A Hard Dawn*, *Every Voice Heard*, and secret *Quiet Stewardship* (accepting Solis's escort with `autonomy <= -2`).
- **Tactical Combat, VFX, Audio & Save/Load v2 (retained & upgraded from v0.5):**
  - Cover pills (`LOW COV`/`FULL COV`), `BRACE` (`2 AP`), `SNAP` (`3 AP`) / `AIMED` (`5 AP`) / `SUPP` (`4 AP` + `PINNED`), `GUARD ZONE` (`3 AP`, visible target area, one shot per round), `MED +10` (Maren), `EMP` (Nila), costly minor `SHIFT` (`3 AP`, `-6 HP`), pillar-proof alive guard rendering, glowing laser streaks/muzzle bursts/popups, 15-effect procedural `SoundBank.java`, and **`MWSV` v2** FNV-1a checksummed Save/Load covering both `EXPLORE` and `COMBAT` across all 6 districts.

## Project Layout

```text
maskward/
├── engine/         # git submodule -> maeehart/monokernel-iso (31b109a)
├── game/           # freestanding C99 world gen, story, exploration, combat & Save v3
│   ├── world_gen.h/.c
│   ├── story.h/.c
│   └── maskward.h/.c       # combat, role AI, staged reserves & Save v3
├── tests/          # deterministic logic tests + headless EGL/llvmpipe 6-biome renders
│   ├── test_maskward.c
│   └── render_shots.c
├── android/        # zero-Gradle ARM64 shell (120Hz, Game Mode, minimap, LabelView, SoundBank)
│   ├── build_apk.sh
│   ├── res/xml/game_mode_config.xml
│   ├── jni/maskward_jni.c
│   └── java/dev/maskward/game/
│       ├── MainActivity.java
│       └── SoundBank.java
└── docs/           # verified phone & biome screenshots
```

## Backbone One / Gamepad Controls

Full controller playability from Prologue → Exploration → Lore/Shops → Decisions → Combat → Ending (zero touch required):

| Input | Prologue / Story / Choice | Exploration | Combat | Ending |
|---|---|---|---|---|
| **Left Stick / D-Pad** | Move highlighted choice (`▶`) | **Free camera-relative movement** | Move camera-relative 3D tile cursor | — |
| **A / Start** | Advance / Confirm choice | **Interact / Close modal** | Move / Fire (`Start` ends turn) | Play Again |
| **B / Back** | Back | Close info modal | Focus active unit (or **`BRACE`** on self) | — |
| **X** | — | — | **`GUARD ZONE`** (`3 AP`, current round only) | — |
| **Y** | **Skip Prologue** | — | End Turn | — |
| **LB (`L1`)** | — | — | Cycle attack mode (`SNAP`/`AIMED`/`SUPP`) | — |
| **RB (`R1`)** | — | — | Cycle enemy targets with shot% | — |
| **L3 / R3** | — / Quick-Save | — / Quick-Save | **`SHIFT`** (`-3 AP`, `-6 HP`) / **Quick-Save** | — |
| **Right Stick** | Orbit camera | Orbit camera | Orbit camera | — |
| **LT / RT** | Zoom out / in | Zoom out / in | Zoom out / in | — |
| **Select (×2)** | Restart | Restart | Restart (double-press protection) | Play Again |

## Build & Test

```bash
# 1. Core unit tests + headless GLES3 6-biome render check (strict C99 -Werror -Wpedantic)
make all test shots

# 2. Zero-Gradle Android arm64-v8a APK (requires Android SDK 34 + NDK r28 + JDK 17)
make apk
```

### What's New in v0.16.0

- Replaced sight-only, potentially persistent ambush with a visible targeted guard zone.
- Added entry/start-of-step triggers, one-shot AP accounting, round-end expiry, manual reactivation, and save/load clearing.
- Added cyan round-labeled zone rendering and rejected invalid centers without spending AP. Live R1/R2/R3 behavior and deterministic regression tests verified.

### What's New in v0.15.0

- Added detail-preserving character palettes and directional cover with explicit protected/flanked directions.
- Added validated lean-out firing with matching muzzle/tracer origins; long walls still block every route.
- Aligned real-time projectile damage with turn-based directional cover and added cross-game regression coverage. See `../iso-engine/docs/COVER_AND_COLOR.md`.

### What's New in v0.14.0

- Replaced Maskward's private time-based animation arrays with the engine-owned `MK_World.anim` controller, eliminating duplicate and conflicting pose state.
- Added the standalone engine animation API for overlay games, full pose-reset behavior, validated entity IDs, and complete clip/stride/travel-angle shadow invalidation.
- Added regression coverage for exact distance-to-gait phase conversion, independent aim, crouch, SHIFT, and save/load transient cleanup. See `../iso-engine/docs/ANIMATION.md` for the shared API and cross-game verification.

### What's New in v0.11.0

- **Internal Character Bible & show-don't-tell rewrite (`docs/CHARACTER_BIBLE.md`, `game/story.c`, `game/maskward.c`):** Gave all 11 characters private backstories, hidden pressures, and concrete motives that drive how they act without being spelled out as bio lectures. Removed `"WHO IS TAREK?"` / `"WHO IS MAREN?"` cards and Dren's exposition block; characters act from subtext (Kess folds a ferry receipt, Tarek wipes plaster off his sight, Maren tapes a leaking fever vial, Bram checks a text about Monday's ore truck, Dren clinks five brass life-vest tags). Trimmed the `WHO` button into terse field notes.
- **Sealed Cell 2 & Nila's Foundry cage (`game/world_gen.c`):** Fixed **two missing outer walls** — added the north wall closing Cell 2 (`x=1..6, y=13`) and the south wall closing Nila's cage (`x=21..30, y=49`) so neither locked inmate can be reached by walking around a corner.
- **3 new sculpted humanoid silhouettes (`monokernel-iso` `8b2ab96`):**
  - `MK_MESH_CIVILIAN` (13): unarmed, bare-headed short jacket silhouette (**pre-stash Oran**, **Tomas**, **captive Nila**, **Pip**). Oran swaps live to `MK_MESH_RANGER` when pulling his pistol from the Cell 1 drain grate; Nila swaps live to `MK_MESH_RANGER` on rescue.
  - `MK_MESH_MEDIC` (14): pale-teal flared clinic coat, tied hair bun, cross-body med satchel, glowing datapad (**Maren**).
  - `MK_MESH_TRADER` (15): heavy trenchcoat, wide-brimmed harbor hat, smuggler pack & hip lantern (**Voss**).
  - All mesh IDs persist/refresh cleanly across `MWSV` v3 save loads.
- **Crystal-clear battle LoS & cover benefits (`game/maskward.h/.c`, `maskward_jni.c`, `MainActivity.java`):**
  - Thick glowing **directional cover shield bars** + shield icons along the exact protected tile edges (`LOW -25%` amber, `FULL -45%` cyan), matching `monokernel.c` (`-0.25` / `-0.45`).
  - **Dashed LoS sightlines** rendered via `Path` (fixes HW `Canvas` ignoring `DashPathEffect` on `drawLine`) from hovered move tiles to active enemies (using unclamped projection so off-edge enemies stay visible!) — emerald clear shot + reticle, amber flank, crimson blocked stopping at the wall/pillar with an **`×`**.
  - Explicit cursor & unit badge reasons: `LOW -25% · 5.4AP`, `FULL -45%`, `BRACE -25%` / `BRACE+LOW -60%` / `BRACE+FULL -80%`, `72% · -25% COV`, `85% · FLANK!`, `NO LOS · WALL`.

### Verified Test Results (v0.11.0)

- **`monokernel-iso` (`8b2ab96`):** Strict C99 build + `ALL 3D TESTS PASSED` (pushed to `origin/main`).
- **Maskward unit tests:** `ALL MASKWARD v0.11.0 TESTS PASSED (sealed cells/cage, iceberg script, civilian/medic/trader meshes, LoS lines & cover edges)` — verifies `(8,5)->(3,10)` & `(4,10)` return `0`, `(15,38)->(25,51)` returns `0` before unlock, all new silhouettes + live swaps + `MWSV` v3 reload, `edge_cov[1] == 1`, and primary/preview LoS sightlines.
- **Headless GLES3:** All 6 biomes rendered with `err=0x0` (`tris=38608`).
- **Android hardware (Mali-G57 MC2, `2388×1080`, `PERFORMANCE`):** `libmaskward.so` **`396K`**, `maskward-debug.apk` **`445K`** (`versionCode 13`, `versionName 0.11.0`), **`119.5–120 fps`** in Cell 1 & Cistern, **`89–92 fps`** in the wide Breach/combat camera framing Cistern + Foundry slag lights simultaneously. Zero GL errors or crashes.

### What's New in v0.10.0

- **One concrete secret and goal:** The whole campaign now revolves around the **District Four glass drive** (proves Archon Solis dropped 1 in 6 "No" votes *and* carries the clinic logs showing winter deaths fell) and catching the **05:00 supply skiff `Kestrel-9`**.
- **Physically locked prison and Foundry cage:**
  - **Cell 1** starts sealed behind slate-iron bars (`6,4..7`). Pry the **loose drain grate** inside Cell 1 (`3,2`, `MW_INT_CELL_GATE`) to recover the drive and pistol and trip the dead magnetic latch, dynamically removing the 3D bars (`mk_renderer_set_tile_colors` → `terrain_dirty = 1`).
  - **Tomas** (`TOMAS · INMATE`) stays locked behind manual iron bars in **Cell 2** (`6,10`) and calls out `"Psst, Cell 1!"` once you step out.
  - **`LOG: NOTICE 411`** moved out of the holding cell into the public Cistern corridor (`8,17`).
  - **Engineer Nila** (`NILA · CAGED`) starts physically locked inside a Foundry cage (`21,52..53`) until unlocked.
- **Hidden black-market trader:** **Voss** (`VOSS · SMUGGLER`) moved out of the open Market plaza behind the shaded west awnings (`30,3`), waiting out the bridge curfew.
- **Plain-English story rewrite:** Rewrote `game/story.c` and in-world labels/modals in `game/maskward.c` (plus `WHO` dossier, straps, barks, endings, and 6 Lore logs) without slogans or em-dashes, while keeping staged encounters, round-3 reserves, role-based NPC AI + AP economy, Dren's radio arc, 5 endings, and `MWSV` v3 saves (restoring open gates from persisted flags).

### Verified Test Results (v0.10.0)

- **Strict C99 tests:** `ALL MASKWARD v0.10.0 TESTS PASSED (locked cells/cage, drive rewrite, Voss alley, role AI + AP, reserves/save v3, Dren arc, 5 endings)` under `-std=c99 -Wall -Wextra -Werror -Wpedantic`.
- **Headless GLES3:** All 6 biome renders (`cistern`, `foundry`, `market`, `vault`, `yards`, `skydock`) completed with `draws=4 tris=38032 err=0x0`; visually verified locked Cell 1/2 bars, `NOTICE 411` outside Block B, and Voss behind the west Market awnings.
- **Android hardware (Mali-G57 MC2, `2388×1080`, `PERFORMANCE` Game Mode):** `libmaskward.so` **`367K`**, `maskward-debug.apk` **`417K`** (`versionCode 12`, `versionName 0.10.0`), cold launch **`319 ms`**, **`119.5 fps`** idle (`113–114 fps` mid-walk with active sight cones and modals), zero GL errors.

### What's New in v0.9.0

- **Fairer opening and staged encounters:** The Salt Cistern now begins with **Kess + one trooper**, not four simultaneous enemies. Two hidden reserves arrive on **round 3** with an explicit warning. Later four-enemy encounters use the same staged pattern, preventing opening-round alpha strikes while preserving the campaign's total challenge.
- **Role-based NPC battle strategy:** Enemy nameplates now identify **Scouts** (flank), **Riflemen** (range/high ground), **Suppressors** (pin high-AP targets), and **Leaders** (focus wounded targets). A deterministic local utility search evaluates movement, cover, flanking, elevation, hit chance, damage, and role-specific range preferences—even when the guard already has a clear shot.
- **Consistent action economy:** NPC movement, attacks, and bracing now spend the same AP rules as the player. Guards can move → fire → brace in one turn, refresh AP each round, and no longer behave as stationary turrets. Suppression still imposes its AP penalty.
- **Dren's motivation and an expanded finale:** A new mandatory **Cargo Yards radio scene** explains Dren as a former rescue captain whose crew died in a rebel-caused blackout. Evacuation, exposure, or fuel sabotage changes squad healing, Dren/guard HP and damage, opening AP, and reserve timing. Combining **mercy + a copied Solis ledger + the final broadcast** unlocks the fifth ending, ***The Harbor Compact***.
- **Save v3:** `MWSV` version 3 stores each unit's reserve activation round and role. Older v2 saves are rejected rather than risking incompatible combat state.

### Verified Test Results (v0.9.0)

- Strict C99 `-Wall -Wextra -Werror -Wpedantic` build and all deterministic tests pass: **2 initial opening enemies**, 2 reserves on round 3, no premature victory while reserves are pending, suppressor movement and AP spending, role/attack selection, reserve save/load, Dren's stat consequences, the complete campaign, and the new compromise ending.
- Test output: `ALL MASKWARD v0.9.0 TESTS PASSED (staged opening, role AI + AP, reserves/save v3, Dren arc, 5 endings)`.
- **Headless GLES3:** all six district renders completed with `err=0x0` and 4 draw calls each.
- **Android hardware:** ARM64 APK builds at **413 KiB** (`libmaskward.so` 364 KiB), installs as version **0.9.0 (versionCode 11)**, and launches/plays the opening on the Moto G Power at **119–119.5 fps** with no crash or GL errors. Verified screenshots are linked above.

### What's New in v0.7.0

- **Character Role Clarity:** Prologue III now explicitly introduces **Warden Kess** as the corrupt Detention Block B jailer who sells captives to the highest bidder; world nameplates show roles (`KESS · JAILER`, `BRAM · FOREMAN`, `VOSS · TRADER`, `PIP · DOCKHAND`, `SOLIS · AI CORE`, `DREN · CAPTAIN`, `TAREK · REBEL`, `MAREN · MEDIC`, `NILA · EMP`); outer-ring warning barks announce confrontations before they fire.
- **Close-Only LoS-Clipped Guard Sight Cones & Floor Trigger Rings:** Drawn on `LabelView` Layer 0 (zero engine churn). Sight cones smoothly fade in **only when close by** (`<= 13.5` tiles, full `<= 9.5` tiles), clip directly against high-cover walls/pillars, sweep subtly during idle patrol, and shift amber → orange → red as the **`0.50 s` `? → !` alert meter** fills (stepping back cancels!).
- **`[A]` Neutral Triggers vs Hostile Sightlines:** Neutral story thresholds (`NORTH BREACH`, `SOLIS SHARD`, `SKIFF RAMP`) require pressing **`[A]`** inside gold dashed rings; hostile checkpoints & ambushes (`Kess`, `Bram`, `Market`, `Vault Wardens`, `Yard Ambush`, `Capt. Dren`) use crimson rings + sight cones (plus proactive `[A]` outside the ring).
- **Cinematic Director (`MW_PHASE_CINE`, transient — `MWSV` v2 compatible):** Adds cinema letterbox bars, lower-third speaker intro straps, opening establishing pan (*Cell → Kess & cones → North Breach → Oran*), camera swoops before scenes & combat, timed Breach explosion VFX, and animated loyalty walk-outs (`Tarek` / `Maren` physically walk off-screen). Every beat is skippable via **`[A]`**, **`[B]`**, **`[Y]`**, **`Start`**, or tap.

- **Combat Tile-Edge Highlight & Action Icons (v0.7.1):** Projected 4-side glowing square + white L-corner brackets + dashed A\* move polyline + vector icon badge (`MOVE` chevron, `LOW`/`FULL COVER` shield, `FIRE` crosshair + hit%, `NO LOS` slash-circle, `[B] BRACE` shield-plus, `BLOCKED`/`NEED AP` `✕`) on `LabelView` Layer 0c, clearing stale goals when hovering blocked tiles.

### What's New in v0.8.0

- **Visible NPCs (`CELLMATE`, Captive `NILA`):** Spawned visible 3D meshes for the chained Detention Block B cellmate (behind a lowered waist-high rail `x=2..4, y=8` so he's visible from frame 1) and pre-rescue captive Engineer Nila in the Rust Foundry (`NILA · CAPTIVE` converts in place to `MK_TEAM_SQUAD` `NILA · EMP` on rescue — zero duplicate ghost). `MWSV` v2 save compatibility preserved cleanly via automatic entity recovery on load.
- **All Floating Interactables Grounded:** Added `MK_TILE_LOW_COVER` 3D console pedestals, copper steam valve housing, green med-crates, and gold salvage crates across all 6 biomes (`LOG: NOTICE 411`, `LOG: QUOTA`, `LOG: VOTED YES`, `LOG: CASUALTIES`, `LOG: ORAN FILE`, `LOG: MANIFEST`, `STEAM VALVE`, 3 `MED-CACHE`s, 3 `SALVAGE`/`DEAD-DROP` crates), aligned `BRAM`, `OVERRIDE`, and `ARCHON SHARD` triggers, removed duplicate NPC interactable pills, and lowered marker diamonds cleanly onto prop tops.
- **Mandatory Story Beats, Tighter Cones & Lore INTEL Rewards:**
  - `NORTH BREACH` and the East Harbor Arch are gated until **Warden Kess** is confronted; the Cargo Yards South Ramp and `SKIFF RAMP` require facing **Archon Solis** in the Archive Vault.
  - Cellmate calls out `"Hey! Over here!"` as Oran exits his holding cell (`x >= 5.2`).
  - Expanded guard sight cones in Foundry / Market / Vault / Yards / Sky-Dock (`6.6–8.4` tiles, `0.55–0.66 rad`).
  - Each unique Lore Terminal decrypted grants **`+4% INTEL!` hit chance** for the squad (up to `+24%` at 6/6) plus a **`+1 SALVAGE`** milestone bonus at 3/6 logs.
- **Zero-FPS-Drop Visual Fidelity (`monokernel-iso` `1974198`):** Pure-ALU procedural surface shading in both Mali-G57 (`MALI_FWD_TERRAIN_FS`) and AMD/generic clustered (`AMD_IGPU_TERRAIN_FS`) + forward fallback shaders: domain-warped animated organic **water caustics** and **molten slag ember veins**, **brushed riveted metal decks**, **beveled weathered stone pavers** with grit, **staggered masonry brick courses** with lower grime and top lip, **armor specular coat**, plus deterministic per-tile RGB weathering and **damp dark shoreline rims** in `world_gen.c` — zero extra textures, draw calls, or VRAM bandwidth.

### Verified Test Results (v0.8.1)

- **Host C99 unit tests:** `ALL MASKWARD v0.8.1 TESTS PASSED` (verifies `TAREK · VAELOR REBEL` and `MAREN · CONCORD MEDIC` spawn visibly in the North Breach before Choice 2/6, 3-beat faction/character intros, `WHO` dossier modal, in-place ally promotion, grounded props, Lore INTEL bonus, Cellmate callout, and Kess/Solis gates).
- **Pre-choice clarity (`game/story.c`, `game/maskward.c`, `MainActivity.java`):** Prologue II explicitly contrasts **Aurelian Concord** (Archon Solis's AI-run harbor government) vs **Vaelor Covenant** (armed human-freedom rebels). Every decision scene now explains the characters and factions before the choice card appears — including 3 dedicated North Breach intro beats (`Smoke & Limestone` → `Tarek` → `Maren`) with both actors visibly standing in the breach and a 2-beat Archon Solis introduction. A compact **`WHO`** top-bar button opens a one-screen faction & character dossier anytime (touch or `[A]`/`[B]` close).
- **Android hardware (Mali-G57 MC2, `2388×1080`, `PERFORMANCE` Game Mode):** **`352K`** `libmaskward.so`, **`401K`** `maskward-debug.apk`, cold launch **`373 ms`**, **`119–120 fps`**, zero GL or runtime errors. Live shots archived in `docs/phone_v081_*.png`.

## License

MIT — see [LICENSE](LICENSE).
