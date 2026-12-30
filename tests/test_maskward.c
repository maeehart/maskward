#include "maskward.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void wait_ai(MwGame *g) {
    for (int i = 0; i < 400 && mw_game_is_animating(g); ++i) {
        mw_game_tick(g, 0.05f);
    }
    assert(!mw_game_is_animating(g));
}

static void assert_path(MwGame *g, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    int32_t path[512];
    float cost = 0.0f;
    uint32_t n = mk_find_path(&g->world, x0, y0, x1, y1, path, 256u, &cost);
    assert(n > 0u && cost > 0.0f);
}

static void clear_active_enc(MwGame *g) {
    int enc = g->active_encounter;
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if ((g->world.flags[i] & MK_ENT_ALIVE) &&
            (g->world.team[i] == MK_TEAM_ENEMY || (enc >= 0 && g->unit_enc[i] == (uint8_t)enc))) {
            g->world.hp[i] = 0.0f;
            g->world.flags[i] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
            g->unit_reserve[i] = 0u;
        }
    }
    assert(mw_game_end_turn(g) || g->phase == MW_PHASE_EXPLORE);
    wait_ai(g);
}

static void skip_to_explore(MwGame *g) {
    mw_game_skip_prelude(g);
    if (g->phase == MW_PHASE_CINE) mw_game_skip_cine(g);
    assert(g->phase == MW_PHASE_EXPLORE);
}

static void test_world_scale_and_connectivity(void) {
    MwGame g;
    int32_t fox, foy, mox, moy, vox, voy, yox, yoy, sox, soy;
    assert(MW_MAP_W * MW_MAP_H >= 18816u); /* >= 4.0x previous 84x56 (4,704) area! */
    assert(MW_ZONE_COUNT == 24u);
    assert(MW_SCENE_COUNT == 32u);
    assert(MW_LORE_COUNT == 24u);
    assert(MW_ENC_COUNT == 24u);
    assert(MW_END_COUNT == 9u);
    assert(mw_story_total_beats() >= 80u); /* >= 4.0x original 20 story beats! */
    assert(mw_game_init(&g, 16.0f / 9.0f, 101u));
    /* Prologue III introduces Kestrel-9, Warden Kess, and the Cell 1 drain grate stash */
    {
        MwStoryState s;
        mw_story_reset(&s);
        assert(mw_story_advance(&s));
        assert(mw_story_advance(&s));
        const MwStoryBeat *p3 = mw_story_current(&s);
        assert(p3 && strstr(p3->prose, "Warden Kess") != NULL &&
               strstr(p3->prose, "Kestrel-9") != NULL && strstr(p3->prose, "drain") != NULL);
    }
    mw_zone_origin(MW_ZONE_FOUNDRY, &fox, &foy);
    mw_zone_origin(MW_ZONE_MARKET,  &mox, &moy);
    mw_zone_origin(MW_ZONE_VAULT,   &vox, &voy);
    mw_zone_origin(MW_ZONE_YARDS,   &yox, &yoy);
    mw_zone_origin(MW_ZONE_SKYDOCK, &sox, &soy);

    /* Cell 1, Cell 2, and Nila's Foundry cage are physically sealed on all 4 sides */
    assert(!(mk_get_tile(&g.world, 6, 5) & MK_TILE_WALKABLE));
    assert(!(mk_get_tile(&g.world, 6, 10) & MK_TILE_WALKABLE));
    assert((mk_get_tile(&g.world, 3, 13) & MK_TILE_HIGH_COVER) != 0u);
    assert(!(mk_get_tile(&g.world, fox + 21, foy + 23) & MK_TILE_WALKABLE));
    assert((mk_get_tile(&g.world, fox + 25, foy + 21) & MK_TILE_HIGH_COVER) != 0u);
    {
        int32_t path[512];
        float cost = 0.0f;
        assert(mk_find_path(&g.world, 3, 5, 12, 10, path, 256u, &cost) == 0u);  /* Cell 1 locked */
        assert(mk_find_path(&g.world, 8, 5, 3, 10, path, 256u, &cost) == 0u);   /* Cell 2 sealed */
        assert(mk_find_path(&g.world, 8, 5, 4, 10, path, 256u, &cost) == 0u);   /* Cell 2 sealed */
        assert(mk_find_path(&g.world, fox + 15, foy + 10, fox + 25, foy + 24, path, 256u, &cost) == 0u); /* Nila cage sealed */
    }
    /* Full 24-district flood-fill connectivity proof: EVERY SINGLE DISTRICT is reachable from Cell 1 exterior! */
    {
        static uint8_t vis[MW_MAP_SZ];
        static int32_t qx[MW_MAP_SZ], qy[MW_MAP_SZ];
        uint32_t head = 0u, tail = 0u;
        uint32_t zone_walk[MW_ZONE_COUNT];
        memset(vis, 0, sizeof(vis));
        memset(zone_walk, 0, sizeof(zone_walk));
        vis[5u * MW_MAP_W + 8u] = 1u;
        qx[tail] = 8; qy[tail] = 5; tail++;
        while (head < tail) {
            static const int dx[4] = { 1, -1, 0, 0 };
            static const int dy[4] = { 0, 0, 1, -1 };
            int32_t cx = qx[head], cy = qy[head];
            head++;
            MwZoneId z = mw_world_zone_at(&g.wdata, cx, cy);
            if ((uint32_t)z < MW_ZONE_COUNT) zone_walk[z]++;
            for (int d = 0; d < 4; ++d) {
                int32_t nx = cx + dx[d], ny = cy + dy[d];
                if (nx < 0 || ny < 0 || (uint32_t)nx >= MW_MAP_W || (uint32_t)ny >= MW_MAP_H) continue;
                uint32_t idx = (uint32_t)ny * MW_MAP_W + (uint32_t)nx;
                if (vis[idx]) continue;
                if (!(mk_get_tile(&g.world, nx, ny) & MK_TILE_WALKABLE)) continue;
                /* Respect max step-up height */
                float dz = fabsf(g.world.tile_height[idx] - g.world.tile_height[(uint32_t)cy * MW_MAP_W + (uint32_t)cx]);
                if (dz > 0.45f) continue;
                vis[idx] = 1u;
                qx[tail] = nx; qy[tail] = ny; tail++;
            }
        }
        for (uint32_t z = 0u; z < MW_ZONE_COUNT; ++z) {
            assert(zone_walk[z] >= 250u); /* Every one of the 24 districts is reachable & spacious! */
        }
    }
    /* Local A* sanity checks across iconic district landmarks */
    assert_path(&g,  8,  5, 12, 10); /* Cell exterior -> Cistern */
    assert_path(&g, 12, 10, 12, 22); /* Cistern -> Breach */
    assert_path(&g, fox + 15, foy + 10, fox + 20, foy + 23); /* Foundry -> Nila's locked cage door */
    assert_path(&g, mox + 8, moy + 12, mox + 20, moy + 12);  /* Market west -> east over canal bridges */
    assert_path(&g, vox + 8, voy + 14, vox + 23, voy + 14);  /* Vault nave -> Solis dais */
    assert_path(&g, yox + 8, yoy + 14, yox + 22, yoy + 14);  /* Yards -> elevated crane deck */
    assert_path(&g, sox + 8, soy + 14, sox + 22, soy + 14);  /* Sky-Dock -> Kestrel-9 pad */
    mw_game_destroy(&g);
}

static void test_opening_cine_and_close_only_cones(void) {
    MwGame g;
    MwConeScreen cones[MW_MAX_CONES];
    MwRingScreen rings[MW_MAX_RINGS];
    MwLabel lbls[MW_MAX_LABELS];
    uint32_t cn, rn, ln;
    int saw_kess_role = 0;

    assert(mw_game_init(&g, 16.0f / 9.0f, 151u));
    assert(g.phase == MW_PHASE_STORY);
    mw_game_skip_prelude(&g);
    assert(g.phase == MW_PHASE_CINE && g.cine_mode == MW_CINE_OPENING);

    /* Advance into Kess segment of opening establishing shot -> Cistern cones appear */
    for (int i = 0; i < 36; ++i) mw_game_tick(&g, 0.04f); /* ~1.44s */
    assert(g.phase == MW_PHASE_CINE && strstr(g.cine_strap_title, "KESS") != NULL);
    cn = mw_game_build_cones(&g, cones, MW_MAX_CONES);
    assert(cn > 0u);
    ln = mw_game_build_labels(&g, lbls, MW_MAX_LABELS);
    for (uint32_t i = 0u; i < ln; ++i) {
        if (strstr(lbls[i].text, "KESS") && strstr(lbls[i].text, "JAILER")) saw_kess_role = 1;
    }
    assert(saw_kess_role);

    /* Advance into Breach pan -> gold neutral [A] ring shown */
    for (int i = 0; i < 40; ++i) mw_game_tick(&g, 0.04f); /* ~3.04s */
    assert(strstr(g.cine_strap_title, "BREACH") != NULL);
    rn = mw_game_build_rings(&g, rings, MW_MAX_RINGS);
    assert(rn >= 1u && rings[0].kind == 0u && strstr(rings[0].label, "[A]") != NULL);

    /* Skip completes cleanly into EXPLORE */
    mw_game_skip_cine(&g);
    assert(g.phase == MW_PHASE_EXPLORE);

    /* From Oran's far holding cell (3.5, 5.5), distant Kess/guards show NO cones (> 13.5m) */
    g.world.px[g.oran_id] = 3.5f; g.world.py[g.oran_id] = 5.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_build_cones(&g, cones, MW_MAX_CONES) == 0u);

    /* Walking closer (11.5, 10.5) smoothly brings Kess's cone into view */
    g.world.px[g.oran_id] = 11.5f; g.world.py[g.oran_id] = 10.5f;
    g.world.cam.target[0] = 14.5f; g.world.cam.target[1] = 10.5f;
    mw_game_tick(&g, 0.02f);
    cn = mw_game_build_cones(&g, cones, MW_MAX_CONES);
    assert(cn > 0u && cones[0].alpha > 0.3f);

    /* LoS clipping: pillar at (18, 6) blocks Kess (placed at 19.5, 6.5 facing west) from seeing (16.5, 6.5) */
    g.world.px[g.kess_id] = 19.5f; g.world.py[g.kess_id] = 6.5f;
    g.world.yaw[g.kess_id] = MK_PI_F;
    assert(!mw_game_point_in_guard_cone(&g, g.kess_id, 16.5f, 6.5f));
    /* Clear shot west of pillar is seen cleanly */
    g.world.px[g.kess_id] = 17.5f; g.world.py[g.kess_id] = 10.5f;
    g.world.yaw[g.kess_id] = MK_PI_F;
    assert(mw_game_point_in_guard_cone(&g, g.kess_id, 13.0f, 10.5f));
    mw_game_destroy(&g);
}

static void test_free_stick_movement_and_interacts(void) {
    MwGame g;
    int32_t fox, foy, mox, moy;
    float x0, y0;
    assert(mw_game_init(&g, 16.0f / 9.0f, 202u));
    assert(g.phase == MW_PHASE_STORY);
    skip_to_explore(&g);
    mw_zone_origin(MW_ZONE_FOUNDRY, &fox, &foy);
    mw_zone_origin(MW_ZONE_MARKET,  &mox, &moy);

    x0 = g.world.px[g.oran_id];
    y0 = g.world.py[g.oran_id];
    mw_game_set_move_input(&g, 0.8f, 0.4f);
    for (int i = 0; i < 20; ++i) mw_game_tick(&g, 0.03f);
    mw_game_set_move_input(&g, 0.0f, 0.0f);
    assert(fabsf(g.world.px[g.oran_id] - x0) > 0.25f || fabsf(g.world.py[g.oran_id] - y0) > 0.25f);

    /* Ensure Warden Kess starts on dry stone, not inside the flooded salt basin */
    assert(!mw_game_is_basin_tile(&g, (int32_t)g.world.px[g.kess_id], (int32_t)g.world.py[g.kess_id]));

    /* Inspect grounded prop consoles & distinct NPC silhouettes (all 16 cast members alive!) */
    assert(g.cellmate_id != UINT32_MAX && (g.world.flags[g.cellmate_id] & MK_ENT_ALIVE));
    assert(g.nila_npc_id != UINT32_MAX && (g.world.flags[g.nila_npc_id] & MK_ENT_ALIVE));
    assert(g.soren_npc_id != UINT32_MAX && (g.world.flags[g.soren_npc_id] & MK_ENT_ALIVE));
    assert(g.katja_id != UINT32_MAX && (g.world.flags[g.katja_id] & MK_ENT_ALIVE));
    assert(g.yara_id != UINT32_MAX && (g.world.flags[g.yara_id] & MK_ENT_ALIVE));
    assert(g.vance_id != UINT32_MAX && (g.world.flags[g.vance_id] & MK_ENT_ALIVE));
    assert(g.halen_id != UINT32_MAX && (g.world.flags[g.halen_id] & MK_ENT_ALIVE));
    assert(g.world.mesh_id[g.oran_id] == MK_MESH_CIVILIAN);
    assert(g.world.mesh_id[g.cellmate_id] == MK_MESH_CIVILIAN);
    assert(g.world.mesh_id[g.nila_npc_id] == MK_MESH_CIVILIAN);
    assert(g.world.mesh_id[g.voss_id] == MK_MESH_TRADER);
    assert(g.world.mesh_id[g.pip_id] == MK_MESH_CIVILIAN);
    assert(mk_get_tile(&g.world, 3, 2) & MK_TILE_LOW_COVER);
    assert(mk_get_tile(&g.world, 8, 17) & MK_TILE_LOW_COVER);
    assert(mk_get_tile(&g.world, mox + 7, moy + 22) & MK_TILE_LOW_COVER);
    assert(mk_get_tile(&g.world, fox + 8, foy + 20) & MK_TILE_LOW_COVER);
    assert(mk_get_tile(&g.world, fox + 26, foy + 6) & MK_TILE_LOW_COVER);

    /* Cell 1 starts locked until Oran pries the drain grate (recovers pistol -> RANGER mesh!) */
    assert(!(mk_get_tile(&g.world, 6, 5) & MK_TILE_WALKABLE));
    g.world.px[g.oran_id] = 3.5f; g.world.py[g.oran_id] = 3.2f;
    mw_game_tick(&g, 0.02f);
    assert(g.nearest_interact >= 0 && g.interacts[g.nearest_interact].kind == MW_INT_CELL_GATE);
    assert(mw_game_interact(&g));
    assert(g.info_open == 1 && (g.story.flags & MW_FLAG_CELL_UNLOCKED));
    assert(g.world.mesh_id[g.oran_id] == MK_MESH_RANGER);
    assert(mk_get_tile(&g.world, 6, 5) & MK_TILE_WALKABLE);
    assert(!(mk_get_tile(&g.world, 6, 10) & MK_TILE_WALKABLE)); /* Tomas stays locked in Cell 2 */
    mw_game_close_info(&g);

    /* Exiting unlocked holding cell triggers Tomas callout */
    g.world.px[g.oran_id] = 6.2f; g.world.py[g.oran_id] = 5.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.cellmate_called == 1);

    /* Test A* tap-to-walk out of unlocked Cell 1 into the Cistern */
    g.world.px[g.oran_id] = 3.5f; g.world.py[g.oran_id] = 5.5f;
    g.walk_path_len = mk_find_path(&g.world, 3, 5, 8, 12, g.walk_path, 192u, NULL);
    assert(g.walk_path_len > 0u);
    g.walk_path_idx = 0u; g.walk_gx = 8.5f; g.walk_gy = 12.5f; g.walk_goal_active = 1;
    for (int i = 0; i < 160 && g.walk_goal_active; ++i) mw_game_tick(&g, 0.03f);
    assert(g.walk_goal_active == 0);
    assert(fabsf(g.world.px[g.oran_id] - 8.5f) < 0.4f && fabsf(g.world.py[g.oran_id] - 12.5f) < 0.4f);

    /* Inspect Lore Terminal #1 outside Block B and verify +2% INTEL accuracy bonus */
    g.world.px[g.oran_id] = 8.5f; g.world.py[g.oran_id] = 16.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.nearest_interact >= 0 && g.interacts[g.nearest_interact].kind == MW_INT_LORE);
    assert(mw_game_interact(&g));
    assert(g.info_open == 1);
    assert(mw_story_lore_count(&g.story) == 1u);
    mw_game_close_info(&g);
    assert(g.info_open == 0);
    {
        MwShotInfo s0, s1;
        g.world.px[g.oran_id] = 12.5f; g.world.py[g.oran_id] = 10.5f;
        g.world.team[g.kess_id] = MK_TEAM_ENEMY;
        assert(mw_game_calc_shot(&g, g.oran_id, g.kess_id, MW_ATK_SNAP, &s1));
        uint64_t saved_mask = g.story.lore_read_mask;
        g.story.lore_read_mask = 0u;
        assert(mw_game_calc_shot(&g, g.oran_id, g.kess_id, MW_ATK_SNAP, &s0));
        g.story.lore_read_mask = saved_mask;
        g.world.team[g.kess_id] = MK_TEAM_NEUTRAL;
        assert(s1.hit_chance > s0.hit_chance + 0.015f);
    }

    /* Enter Rust Foundry -> zone banner triggers! */
    g.world.px[g.oran_id] = (float)fox + 12.5f; g.world.py[g.oran_id] = (float)foy + 4.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.last_zone == MW_ZONE_FOUNDRY);
    assert(strcmp(g.zone_banner, "RUST FOUNDRY") == 0);

    /* Rescue Engineer Nila via MW_SCENE_NILA_CAGE (unlocks iron cage + recruits armed RANGER!) */
    assert(!(mk_get_tile(&g.world, fox + 21, foy + 23) & MK_TILE_WALKABLE));
    g.world.px[g.oran_id] = (float)fox + 20.5f; g.world.py[g.oran_id] = (float)foy + 23.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    if (g.phase == MW_PHASE_CINE) mw_game_skip_cine(&g);
    assert(g.phase == MW_PHASE_STORY && g.story.active_scene == MW_SCENE_NILA_CAGE);
    while (g.phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g.story);
        if (b && b->kind == MW_BEAT_CHOICE && !g.story.showing_outcome) {
            assert(mw_game_choose_dialogue(&g, 0)); /* Recruit Nila into squad */
        } else {
            assert(mw_game_advance_story(&g));
        }
    }
    assert(g.nila_id == g.nila_npc_id && (g.story.flags & MW_FLAG_ALLY_NILA));
    assert(g.world.team[g.nila_id] == MK_TEAM_SQUAD && g.world.mesh_id[g.nila_id] == MK_MESH_RANGER);
    assert(mk_get_tile(&g.world, fox + 21, foy + 23) & MK_TILE_WALKABLE);
    assert_path(&g, fox + 15, foy + 10, fox + 25, foy + 24);

    /* Auto-pickup salvage in Foundry */
    g.world.px[g.oran_id] = (float)fox + 26.5f; g.world.py[g.oran_id] = (float)foy + 6.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.salvage == 1u);

    /* Visit Smuggler Voss tucked under the west Sunken Market awnings */
    g.world.px[g.oran_id] = (float)mox + 4.5f; g.world.py[g.oran_id] = (float)moy + 3.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    assert(g.voss_tier == 1u && g.dmg_bonus == 5u && g.salvage == 0u);
    mw_game_close_info(&g);

    /* Save in EXPLORE mode & reload into fresh instance (MWSV v4 intact, unlocked gates & meshes preserved!) */
    const char *sp = "build/maskward_v022_save.bin";
    assert(mw_game_save_file(&g, sp));
    assert(mw_game_has_save_file(sp));
    MwGame g2;
    assert(mw_game_init(&g2, 16.0f / 9.0f, 999u));
    assert(mw_game_load_file(&g2, sp));
    assert(g2.phase == MW_PHASE_EXPLORE && g2.opening_cine_done == 1);
    assert(g2.nila_id != UINT32_MAX && g2.cellmate_id != UINT32_MAX && g2.voss_tier == 1u && mw_story_lore_count(&g2.story) == 1u);
    assert((mk_get_tile(&g2.world, 6, 5) & MK_TILE_WALKABLE) && (mk_get_tile(&g2.world, fox + 21, foy + 23) & MK_TILE_WALKABLE));
    assert(!(mk_get_tile(&g2.world, 6, 10) & MK_TILE_WALKABLE));
    assert(g2.world.mesh_id[g2.oran_id] == MK_MESH_RANGER && g2.world.mesh_id[g2.cellmate_id] == MK_MESH_CIVILIAN);
    assert(g2.world.mesh_id[g2.voss_id] == MK_MESH_TRADER && g2.world.mesh_id[g2.nila_id] == MK_MESH_RANGER);
    assert(g2.world.light_count > 0u && g2.world.light_count <= MK_MAX_LIGHTS);
    remove(sp);
    mw_game_destroy(&g2);
    mw_game_destroy(&g);
}

static void play_scene_choice(MwGame *g, uint32_t choice_idx) {
    if (g->phase == MW_PHASE_CINE) mw_game_skip_cine(g);
    assert(g->phase == MW_PHASE_STORY);
    while (g->phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g->story);
        if (b && b->kind == MW_BEAT_CHOICE && !g->story.showing_outcome) {
            assert(mw_game_choose_dialogue(g, choice_idx));
        } else {
            assert(mw_game_advance_story(g));
        }
    }
}

static void test_story_tension_neutral_A_walkout_and_endings(void) {
    MwGame g;
    int32_t vox, voy, rox, roy, sox, soy;
    float mx0, ty0;
    assert(mw_game_init(&g, 16.0f / 9.0f, 303u));
    skip_to_explore(&g);
    mw_zone_origin(MW_ZONE_VAULT,   &vox, &voy);
    mw_zone_origin(MW_ZONE_RAMPART, &rox, &roy);
    mw_zone_origin(MW_ZONE_SKYDOCK, &sox, &soy);

    /* Tarek & Maren are ALREADY physically waiting in the North Breach alcove at init (no pop-in!) */
    assert(g.tarek_id != UINT32_MAX && g.maren_id != UINT32_MAX);
    assert((g.world.flags[g.tarek_id] & MK_ENT_ALIVE) && g.world.team[g.tarek_id] == MK_TEAM_NEUTRAL);
    assert((g.world.flags[g.maren_id] & MK_ENT_ALIVE) && g.world.team[g.maren_id] == MK_TEAM_NEUTRAL);
    assert(g.world.mesh_id[g.tarek_id] == MK_MESH_RANGER && g.world.mesh_id[g.maren_id] == MK_MESH_MEDIC);

    /* Enter Kess detection ring -> fills tension gradually (does NOT snap instantly!), step back cancels */
    g.world.px[g.oran_id] = 16.0f; g.world.py[g.oran_id] = 10.5f;
    for (int i = 0; i < 6; ++i) mw_game_tick(&g, 0.03f); /* 0.18s < 0.50s */
    assert(g.phase == MW_PHASE_EXPLORE && g.alert_active > 0.2f && g.alert_active < 1.0f);
    g.world.px[g.oran_id] = 3.5f; g.world.py[g.oran_id] = 5.5f;
    for (int i = 0; i < 20; ++i) mw_game_tick(&g, 0.04f);
    assert(g.alert_active == 0.0f && g.phase == MW_PHASE_EXPLORE);

    /* Stay inside Kess ring until alert fills -> cinematic swoop -> MW_SCENE_KESS -> Challenge -> IMMEDIATE COMBAT! */
    {
        float kess_x0 = g.world.px[g.kess_id], kess_y0 = g.world.py[g.kess_id];
        g.world.px[g.oran_id] = 16.0f; g.world.py[g.oran_id] = 10.5f;
        for (int i = 0; i < 25 && g.phase == MW_PHASE_EXPLORE; ++i) mw_game_tick(&g, 0.04f);
        assert(g.phase == MW_PHASE_CINE && g.cine_mode == MW_CINE_SCENE);
        play_scene_choice(&g, 1u); /* CHALLENGE */
        assert(g.phase == MW_PHASE_COMBAT && g.active_encounter == 0 && (g.story.flags & MW_FLAG_BAITED_KESS));
        /* Kess fights right where she stood (zero teleporting, zero disappearing!) */
        assert((g.world.flags[g.kess_id] & MK_ENT_ALIVE) && g.world.team[g.kess_id] == MK_TEAM_ENEMY);
        assert(fabsf(g.world.px[g.kess_id] - kess_x0) < 0.05f && fabsf(g.world.py[g.kess_id] - kess_y0) < 0.05f);
    }

    /* Test combat cursor highlight: directional cover shields, LoS sightlines & explicit hit reasons */
    {
        MwCursorScreen cur;
        g.world.px[g.oran_id] = 12.5f; g.world.py[g.oran_id] = 16.5f;
        g.world.cam.target[0] = g.world.px[g.oran_id];
        g.world.cam.target[1] = g.world.py[g.oran_id];
        mk_cam_update(&g.world.cam);
        g.cursor_active = 1;
        g.cursor_tx = (int32_t)floorf(g.world.px[g.oran_id]);
        g.cursor_ty = (int32_t)floorf(g.world.py[g.oran_id]);
        assert(mw_game_build_cursor(&g, &cur) && cur.action == MW_TILEACT_BRACE);

        g.cursor_tx = 12; g.cursor_ty = 18; /* open tile */
        assert(mw_game_build_cursor(&g, &cur) && cur.action == MW_TILEACT_MOVE && cur.path_count >= 2u);

        g.cursor_tx = 12; g.cursor_ty = 15; /* adjacent to crate at (13, 15) (+X => edge_cov[1]) */
        assert(mw_game_build_cursor(&g, &cur) && cur.action == MW_TILEACT_COVER &&
               cur.cover_tier == 1u && cur.edge_cov[1] == 1u && strstr(cur.label, "-25%") != NULL &&
               cur.sight_count >= 1u);

        g.cursor_tx = 16; g.cursor_ty = 19; /* cistern high wall pillar (in camera view) */
        assert(mw_game_build_cursor(&g, &cur) && cur.action == MW_TILEACT_BLOCKED);

        /* Put cursor on an alive enemy -> primary LoS sightline emitted */
        for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
            if ((g.world.flags[i] & MK_ENT_ALIVE) && g.world.team[i] == MK_TEAM_ENEMY) {
                g.cursor_tx = (int32_t)floorf(g.world.px[i]);
                g.cursor_ty = (int32_t)floorf(g.world.py[i]);
                break;
            }
        }
        assert(mw_game_build_cursor(&g, &cur) &&
               (cur.action == MW_TILEACT_FIRE || cur.action == MW_TILEACT_NOLOS) &&
               cur.sight_count == 1u && cur.sight[0].primary == 1u);
    }

    /* Test cover/brace/ambush/suppress/shift/guard visibility behind pillar */
    assert(mw_game_activate_brace(&g));
    assert(g.unit_stance[g.oran_id] & MW_ST_BRACE);
    assert(mw_game_activate_ambush(&g));
    assert(g.unit_stance[g.oran_id] & MW_ST_AMBUSH);
    g.world.cold[g.oran_id].ap = 10.0f;
    assert(mw_game_activate_shift(&g));
    assert(g.disguised_turns > 0u);

    g.world.px[g.oran_id] = 17.5f; g.world.py[g.oran_id] = 6.5f;
    for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
        if ((g.world.flags[i] & MK_ENT_ALIVE) && g.world.team[i] == MK_TEAM_ENEMY) {
            g.world.px[i] = 20.5f; g.world.py[i] = 6.5f;
            break;
        }
    }
    g.world.cam.target[0] = 18.5f; g.world.cam.target[1] = 6.5f; g.world.cam.distance = 28.0f;
    mw_game_tick(&g, 0.02f);
    assert(!mk_bitset_test(g.world.visible_bits, 6u * MW_MAP_W + 20u));
    for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
        if ((g.world.flags[i] & MK_ENT_ALIVE) && g.world.team[i] == MK_TEAM_ENEMY) {
            assert(g.world.flags[i] & MK_ENT_VISIBLE);
        }
    }

    /* Defeating Kess's squad clears Encounter 0 AND surfaces the Cell 2 padlock key! */
    g.world.px[g.oran_id] = 12.5f; g.world.py[g.oran_id] = 9.5f;
    g.world.cold[g.oran_id].ap = 10.0f;
    clear_active_enc(&g);
    assert(g.phase == MW_PHASE_EXPLORE && g.enc_cleared[0] == 1u);
    assert((g.story.flags & MW_FLAG_CELL2_KEY) != 0u);

    /* Return to Cell 2 with Kess's key -> unlocks iron bars at (6,10), frees Tomas, +1 Salvage! */
    assert(!(mk_get_tile(&g.world, 6, 10) & MK_TILE_WALKABLE));
    g.world.px[g.oran_id] = 6.5f; g.world.py[g.oran_id] = 10.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    assert(g.info_open == 1 && (g.story.flags & MW_FLAG_CELL_OPENED) != 0u);
    assert((mk_get_tile(&g.world, 6, 10) & MK_TILE_WALKABLE) != 0u);
    assert(g.world.px[g.cellmate_id] > 6.5f && g.salvage >= 1u);
    mw_game_close_info(&g);

    /* Neutral scene (NORTH BREACH): talk to already-present Tarek & Maren; Kess NEVER reappears! */
    g.world.px[g.oran_id] = 12.5f; g.world.py[g.oran_id] = 22.2f;
    for (int i = 0; i < 25; ++i) mw_game_tick(&g, 0.04f);
    assert(g.phase == MW_PHASE_EXPLORE);
    assert(mw_game_interact(&g));
    assert(g.phase == MW_PHASE_CINE && g.cine_mode == MW_CINE_SCENE);
    for (int i = 0; i < 40 && g.phase == MW_PHASE_CINE; ++i) mw_game_tick(&g, 0.04f);
    assert(g.phase == MW_PHASE_STORY && g.story.active_scene == MW_SCENE_BREACH);
    assert(g.tarek_id != UINT32_MAX && g.maren_id != UINT32_MAX);
    {
        MwLabel bl[MW_MAX_LABELS];
        uint32_t bn = mw_game_build_labels(&g, bl, MW_MAX_LABELS);
        int saw_t = 0, saw_m = 0;
        for (uint32_t i = 0u; i < bn; ++i) {
            if (strstr(bl[i].text, "TAREK") && strstr(bl[i].text, "VAELOR")) saw_t = 1;
            if (strstr(bl[i].text, "MAREN") && strstr(bl[i].text, "CONCORD")) saw_m = 1;
        }
        assert(saw_t && saw_m);
        mw_game_show_dossier(&g);
        assert(g.info_open == 1 && strstr(g.info_body, "Act ") && strstr(g.info_body, "DRIVE:") && strstr(g.info_body, "Soren"));
        mw_game_close_info(&g);
    }
    play_scene_choice(&g, 1u); /* Go with Maren -> Tarek physically walks north! */
    assert(g.phase == MW_PHASE_CINE && g.cine_mode == MW_CINE_WALKOUT && g.cine_walkout_unit != UINT32_MAX);
    ty0 = g.world.py[g.cine_walkout_unit];
    mw_game_tick(&g, 0.05f);
    assert(g.world.py[g.cine_walkout_unit] > ty0); /* Tarek physically walks north, not vanishing! */
    mw_game_skip_cine(&g);
    assert(g.phase == MW_PHASE_EXPLORE && g.active_encounter == -1);
    assert(!(g.world.flags[g.kess_id] & MK_ENT_ALIVE));
    assert(g.maren_id != UINT32_MAX && g.world.team[g.maren_id] == MK_TEAM_SQUAD && g.tarek_id == UINT32_MAX);
    assert(g.world.mesh_id[g.maren_id] == MK_MESH_MEDIC);
    assert(g.story.flags & MW_FLAG_ALLY_MAREN);

    /* Neutral scene (SOLIS SHARD in Archive Vault) -> Purge without backup -> animated Maren walk-out! */
    g.world.px[g.oran_id] = (float)vox + 23.0f; g.world.py[g.oran_id] = (float)voy + 14.5f;
    for (int i = 0; i < 10; ++i) mw_game_tick(&g, 0.04f);
    assert(g.phase == MW_PHASE_EXPLORE);
    assert(mw_game_interact(&g));
    play_scene_choice(&g, 1u); /* Purge Solis Core -> Maren walks out */
    assert(g.story.flags & MW_FLAG_SHARD_PURGED);
    assert(g.story.flags & MW_FLAG_MAREN_LEFT);
    assert(g.phase == MW_PHASE_CINE && g.cine_mode == MW_CINE_WALKOUT && g.cine_walkout_unit != UINT32_MAX);
    mx0 = g.world.px[g.cine_walkout_unit];
    mw_game_tick(&g, 0.05f);
    assert(g.world.px[g.cine_walkout_unit] < mx0);
    mw_game_skip_cine(&g);
    assert(g.maren_id == UINT32_MAX && g.phase == MW_PHASE_EXPLORE);

    /* Sea-Wall Rampart radio: Dren Channel 4 exposes Osprey record and weakens Dren */
    g.world.px[g.oran_id] = (float)rox + 16.5f; g.world.py[g.oran_id] = (float)roy + 14.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    {
        float old_hp = g.world.hp[g.dren_id];
        play_scene_choice(&g, 1u); /* Expose Osprey log */
        assert(g.phase == MW_PHASE_EXPLORE && (g.story.flags & MW_FLAG_DREN_EXPOSE));
        assert(g.world.hp[g.dren_id] < old_hp);
    }

    /* Sky-Dock Pier: confront Captain Dren -> Combat -> Clear -> Board Kestrel-9 -> Finale! */
    g.world.px[g.oran_id] = (float)sox + 11.5f; g.world.py[g.oran_id] = (float)soy + 14.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    play_scene_choice(&g, 1u); /* Fight Dren on pier */
    assert(g.phase == MW_PHASE_COMBAT && g.active_encounter == (int)MW_ZONE_SKYDOCK);
    clear_active_enc(&g);
    assert(g.phase == MW_PHASE_EXPLORE && g.enc_cleared[MW_ZONE_SKYDOCK] == 1u);

    g.world.px[g.oran_id] = (float)sox + 22.5f; g.world.py[g.oran_id] = (float)soy + 14.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    play_scene_choice(&g, 1u); /* Complete Finale */
    assert(g.phase == MW_PHASE_ENDED);
    assert(strlen(mw_story_ending_title((MwEndingId)g.story.ending_id)) > 3u);
    mw_game_destroy(&g);
}

static void test_all_nine_endings_resolution(void) {
    /* Verify every single one of the 9 endings resolves deterministically with unique title & prose! */
    assert(mw_story_resolve_ending(0u, 1) == MW_END_COLD_CONTINUITY);
    assert(mw_story_resolve_ending(MW_FLAG_SHARD_SUBMIT, 0) == MW_END_COLD_CONTINUITY);
    assert(mw_story_resolve_ending(MW_FLAG_SHARD_REWRITE | MW_FLAG_VANCE_EXPOSED, 0) == MW_END_CIVIC_CHARTER);
    assert(mw_story_resolve_ending(MW_FLAG_DREN_STOOD_DOWN | MW_FLAG_KATJA_ALLIED, 0) == MW_END_COMMON_HARBOR);
    assert(mw_story_resolve_ending(MW_FLAG_SPIRE_RAW, 0) == MW_END_RAW_BROADCAST);
    assert(mw_story_resolve_ending(MW_FLAG_SHARD_PURGED | MW_FLAG_HALEN_BROKEN, 0) == MW_END_BLACKOUT_REVOLT);
    assert(mw_story_resolve_ending(0u, 0) == MW_END_QUIET_EXTRACTION);
    assert(mw_story_resolve_ending(MW_FLAG_LOCK_GHOST_RUN, 0) == MW_END_GHOST_DIVER);
    assert(mw_story_resolve_ending(MW_FLAG_VANCE_DEAL, 0) == MW_END_SEALED_LEDGER);
    assert(mw_story_resolve_ending(MW_FLAG_SHARD_PURGED | MW_FLAG_MAREN_LEFT, 0) == MW_END_IRON_RECEIVERSHIP);
    for (uint32_t e = 0u; e < MW_END_COUNT; ++e) {
        const char *t = mw_story_ending_title((MwEndingId)e);
        const char *p = mw_story_ending_prose((MwEndingId)e, MW_FLAG_KATJA_ALLIED | MW_FLAG_ALLY_SOREN);
        assert(t && strlen(t) > 5u);
        assert(p && strlen(p) > 40u);
    }
}

static void begin_cistern_fight(MwGame *g) {
    skip_to_explore(g);
    /* Recruit Maren at North Breach first (Tarek walks north cleanly) */
    g->world.px[g->oran_id] = 12.5f; g->world.py[g->oran_id] = 22.2f;
    mw_game_tick(g, 0.02f);
    assert(mw_game_interact(g));
    play_scene_choice(g, 1u); /* Maren */
    assert(g->phase == MW_PHASE_CINE && g->cine_mode == MW_CINE_WALKOUT);
    mw_game_skip_cine(g);
    assert(g->phase == MW_PHASE_EXPLORE);
    /* Now confront Warden Kess -> Challenge -> immediate Encounter 0 combat! */
    g->world.px[g->oran_id] = 16.0f; g->world.py[g->oran_id] = 10.5f;
    for (int i = 0; i < 25 && g->phase == MW_PHASE_EXPLORE; ++i) mw_game_tick(g, 0.04f);
    play_scene_choice(g, 1u); /* CHALLENGE */
    assert(g->phase == MW_PHASE_COMBAT && g->active_encounter == 0);
}

static void test_staged_opening_and_role_ai(void) {
    MwGame g;
    uint32_t uid = UINT32_MAX, initial = 0u, reserves = 0u;
    int saw_move = 0, saw_suppress = 0, saw_ap_spent = 0, saw_smooth_enemy_step = 0, saw_enemy_stride = 0;
    float old_x, old_y, prev_x, prev_y;
    assert(mw_game_init(&g, 16.0f / 9.0f, 404u));
    begin_cistern_fight(&g);

    for (uint32_t i = 0u; i < g.world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (g.unit_enc[i] != 0u || !(g.world.flags[i] & MK_ENT_ALIVE)) continue;
        if (g.world.team[i] == MK_TEAM_ENEMY) {
            ++initial;
            if (i != g.kess_id) uid = i;
        } else if (g.unit_reserve[i] == 3u) {
            ++reserves;
            assert(!(g.world.flags[i] & MK_ENT_ACTIVE));
        }
    }
    assert(initial == 2u && reserves == 2u && uid != UINT32_MAX);
    assert(g.unit_role[g.kess_id] == MW_ROLE_LEADER);
    assert(g.unit_role[uid] == MW_ROLE_TROOPER);

    /* MWSV v4 preserves hidden reserves and their activation round. */
    {
        const char *sp = "build/maskward_v022_combat_save.bin";
        MwGame loaded;
        assert(mw_game_save_file(&g, sp));
        assert(mw_game_init(&loaded, 16.0f / 9.0f, 999u));
        assert(mw_game_load_file(&loaded, sp));
        remove(sp);
        initial = reserves = 0u;
        for (uint32_t i = 0u; i < loaded.world.entity_count && i < MW_MAX_ENTITIES; ++i) {
            if (loaded.unit_enc[i] != 0u || !(loaded.world.flags[i] & MK_ENT_ALIVE)) continue;
            if (loaded.world.team[i] == MK_TEAM_ENEMY) ++initial;
            if (loaded.unit_reserve[i] == 3u) ++reserves;
        }
        assert(loaded.phase == MW_PHASE_COMBAT && initial == 2u && reserves == 2u);
        mw_game_destroy(&loaded);
    }

    /* Isolated suppressor has a clear shot but should still reposition smoothly (NO teleporting!) toward cover. */
    g.world.hp[g.kess_id] = 0.0f;
    g.world.flags[g.kess_id] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
    g.world.flags[g.maren_id] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
    {
        int32_t mox, moy;
        mw_zone_origin(MW_ZONE_MARKET, &mox, &moy);
        g.world.px[g.oran_id] = (float)mox + 7.5f; g.world.py[g.oran_id] = (float)moy + 7.5f;
        g.world.pz[g.oran_id] = mk_sample_ground_z(&g.world, g.world.px[g.oran_id], g.world.py[g.oran_id]);
        g.world.px[uid] = (float)mox + 7.5f; g.world.py[uid] = (float)moy + 12.5f;
        g.world.pz[uid] = mk_sample_ground_z(&g.world, g.world.px[uid], g.world.py[uid]);
    }
    mk_anim_snap_pose(&g.world, uid);
    g.unit_role[uid] = MW_ROLE_SUPPRESSOR;
    g.world.cold[uid].ap = g.world.cold[uid].max_ap = 8.0f;
    g.world.cold[g.oran_id].ap = 10.0f;
    old_x = prev_x = g.world.px[uid];
    old_y = prev_y = g.world.py[uid];
    assert(mw_game_end_turn(&g));
    for (uint32_t q = g.ai_q_tail; q != g.ai_q_head; q = (q + 1u) % MW_MAX_AI_Q) {
        const MwAiStep *st = &g.ai_q[q];
        if (st->unit_id != uid) continue;
        if (st->op == MW_AI_MOVE_TILE) saw_move = 1;
        if (st->op == MW_AI_FIRE && st->attack_mode == MW_ATK_SUPPRESS) saw_suppress = 1;
    }
    assert(saw_move && saw_suppress);
    for (int i = 0; i < 600 && mw_game_is_animating(&g); ++i) {
        mw_game_tick(&g, 0.025f);
        float dstep = sqrtf((g.world.px[uid] - prev_x) * (g.world.px[uid] - prev_x) +
                            (g.world.py[uid] - prev_y) * (g.world.py[uid] - prev_y));
        assert(dstep < 0.35f); /* Never teleports a whole tile in one frame! */
        if (dstep > 0.04f && dstep < 0.30f) saw_smooth_enemy_step = 1;
        for (uint32_t j = 0u; j < g.world.instance_count; ++j) {
            if (g.world.instances[j].entity_id == uid) {
                uint16_t hq = g.world.instances[j].height_q8;
                if (((hq >> 8) & 63u) > 12u && (((hq >> 14) & 3u) <= 2u)) saw_enemy_stride = 1;
            }
        }
        prev_x = g.world.px[uid]; prev_y = g.world.py[uid];
        if (g.world.cold[uid].ap < 7.99f) saw_ap_spent = 1;
    }
    assert(!mw_game_is_animating(&g) && saw_ap_spent && saw_smooth_enemy_step && saw_enemy_stride);
    assert(fabsf(g.world.px[uid] - old_x) > 0.1f || fabsf(g.world.py[uid] - old_y) > 0.1f);
    assert(g.phase == MW_PHASE_COMBAT && g.world.tactical.round_index == 2u);

    /* Dropping the initial fireteam cannot end the encounter before reserves arrive. */
    for (uint32_t i = 0u; i < g.world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (g.unit_enc[i] == 0u && g.unit_reserve[i] == 3u && (g.world.flags[i] & MK_ENT_ALIVE)) {
            g.world.px[g.oran_id] = g.world.px[i]; /* Force a crowded arrival-tile check. */
            g.world.py[g.oran_id] = g.world.py[i];
            break;
        }
    }
    g.world.hp[uid] = 0.0f;
    g.world.flags[uid] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
    assert(mw_game_end_turn(&g));
    wait_ai(&g);
    initial = reserves = 0u;
    for (uint32_t i = 0u; i < g.world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (g.unit_enc[i] != 0u || !(g.world.flags[i] & MK_ENT_ALIVE)) continue;
        if (g.world.team[i] == MK_TEAM_ENEMY) ++initial;
        if (g.unit_reserve[i] > 0u) ++reserves;
    }
    assert(g.phase == MW_PHASE_COMBAT && g.world.tactical.round_index == 3u);
    assert(initial == 2u && reserves == 0u && !g.enc_cleared[0]);
    for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
        if (!(g.world.flags[i] & MK_ENT_ALIVE) || g.world.team[i] != MK_TEAM_ENEMY) continue;
        assert((int32_t)floorf(g.world.px[i]) != (int32_t)floorf(g.world.px[g.oran_id]) ||
               (int32_t)floorf(g.world.py[i]) != (int32_t)floorf(g.world.py[g.oran_id]));
    }
    clear_active_enc(&g);
    assert(g.phase == MW_PHASE_EXPLORE && g.enc_cleared[0]);
    mw_game_destroy(&g);
}

static void test_v012_anim_and_props(void) {
    MwGame g;
    MK_Instance ov[256];
    uint32_t ov_n;
    int32_t sox, soy;
    int saw_idle = 0, saw_walk = 0, saw_brace = 0, saw_lamp = 0, saw_skiff = 0;

    assert(mw_game_init(&g, 16.0f / 9.0f, 512u));
    skip_to_explore(&g);
    mw_game_tick(&g, 0.03f);

    /* Idle breathing packs amp6 == 4 (act == 0), never colliding with static 256 */
    for (uint32_t i = 0u; i < g.world.instance_count; ++i) {
        if (g.world.instances[i].entity_id == g.oran_id) {
            uint16_t hq = g.world.instances[i].height_q8;
            uint32_t amp6 = (hq >> 8) & 63u;
            uint32_t act  = (hq >> 14) & 3u;
            assert(hq != 256u && act == 0u && amp6 <= 8u && amp6 >= 2u);
            saw_idle = 1;
        }
    }
    assert(saw_idle);

    /* Free movement drives walking stride amp6 > 12 */
    mw_game_set_move_input(&g, 0.0f, 1.0f);
    for (int t = 0; t < 18; ++t) mw_game_tick(&g, 0.025f);
    for (uint32_t i = 0u; i < g.world.instance_count; ++i) {
        if (g.world.instances[i].entity_id == g.oran_id) {
            uint16_t hq = g.world.instances[i].height_q8;
            if (((hq >> 8) & 63u) > 12u && ((hq >> 14) & 3u) == 0u) saw_walk = 1;
        }
    }
    assert(saw_walk);
    mw_game_set_move_input(&g, 0.0f, 0.0f);

    /* Cistern viewport emits environmental streetlamps / pipes via overlay */
    ov_n = mw_game_build_overlay(&g, ov, 256u);
    for (uint32_t i = 0u; i < ov_n; ++i) {
        if (ov[i].mesh_id == MK_MESH_LAMP_POST) saw_lamp = 1;
    }
    assert(saw_lamp);

    /* Sky-Dock camera + explored pad emits Kestrel-9 extraction hover-skiff on the apron */
    mw_zone_origin(MW_ZONE_SKYDOCK, &sox, &soy);
    g.world.px[g.oran_id] = (float)sox + 21.5f; g.world.py[g.oran_id] = (float)soy + 14.5f;
    g.world.pz[g.oran_id] = mk_sample_ground_z(&g.world, g.world.px[g.oran_id], g.world.py[g.oran_id]);
    g.world.cam.target[0] = (float)sox + 22.5f; g.world.cam.target[1] = (float)soy + 14.5f; g.world.cam.target[2] = 1.2f;
    g.follow_cam_dirty = 0;
    mk_cam_update(&g.world.cam);
    mw_game_tick(&g, 0.02f);
    ov_n = mw_game_build_overlay(&g, ov, 256u);
    for (uint32_t i = 0u; i < ov_n; ++i) {
        if (ov[i].mesh_id == MK_MESH_SKIFF) saw_skiff = 1;
    }
    assert(saw_skiff);

    /* Combat BRACE stance packs crouch act == 1 */
    begin_cistern_fight(&g);
    for (int t = 0; t < 12; ++t) mw_game_tick(&g, 0.04f);
    assert(mw_game_activate_brace(&g));
    for (int t = 0; t < 10; ++t) mw_game_tick(&g, 0.02f);
    for (uint32_t i = 0u; i < g.world.instance_count; ++i) {
        if (g.world.instances[i].entity_id == g.oran_id) {
            uint16_t hq = g.world.instances[i].height_q8;
            if (((hq >> 14) & 3u) == 1u && ((hq >> 8) & 63u) >= 40u) saw_brace = 1;
        }
    }
    assert(saw_brace);
    mw_game_destroy(&g);
}

static void test_v013_coherence_key_and_smooth_combat(void) {
    MwGame g;

    /* 1. Bribe Kess -> drops Cell 2 key, clears Encounter 0, walks east visibly (zero vanishing!) */
    assert(mw_game_init(&g, 16.0f / 9.0f, 613u));
    skip_to_explore(&g);
    g.world.px[g.oran_id] = 16.0f; g.world.py[g.oran_id] = 10.5f;
    for (int i = 0; i < 25 && g.phase == MW_PHASE_EXPLORE; ++i) mw_game_tick(&g, 0.04f);
    assert(g.phase == MW_PHASE_CINE);
    mw_game_skip_cine(&g);
    assert(g.phase == MW_PHASE_STORY && g.story.active_scene == MW_SCENE_KESS);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 0)); /* BRIBE */
    assert(mw_game_advance_story(&g));
    assert((g.story.flags & MW_FLAG_CELL2_KEY) != 0u && g.enc_cleared[0] == 1u);
    assert(g.phase == MW_PHASE_CINE && g.cine_mode == MW_CINE_WALKOUT && g.cine_walkout_unit == g.kess_id);
    {
        float kx0 = g.world.px[g.kess_id];
        mw_game_tick(&g, 0.05f);
        assert(g.world.px[g.kess_id] > kx0 + 0.1f); /* Walking east visibly! */
        mw_game_skip_cine(&g);
        assert(g.phase == MW_PHASE_EXPLORE);
    }

    /* 2. Go Solo at North Breach -> BOTH Tarek AND Maren walk north together via dual walkout! */
    g.world.px[g.oran_id] = 12.5f; g.world.py[g.oran_id] = 22.2f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    mw_game_skip_cine(&g);
    assert(g.phase == MW_PHASE_STORY && g.story.active_scene == MW_SCENE_BREACH);
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 2)); /* GO ALONE */
    assert(mw_game_advance_story(&g));
    assert(g.phase == MW_PHASE_CINE && g.cine_mode == MW_CINE_WALKOUT);
    assert(g.cine_walkout_unit != UINT32_MAX && g.cine_walkout_unit2 != UINT32_MAX);
    {
        uint32_t u1 = g.cine_walkout_unit, u2 = g.cine_walkout_unit2;
        float y1 = g.world.py[u1], y2 = g.world.py[u2];
        mw_game_tick(&g, 0.05f);
        assert(g.world.py[u1] > y1 && g.world.py[u2] > y2);
        mw_game_skip_cine(&g);
        assert(g.phase == MW_PHASE_EXPLORE && g.tarek_id == UINT32_MAX && g.maren_id == UINT32_MAX);
    }
    mw_game_destroy(&g);

    /* 3. Slip Past Kess -> Kess stays visibly on post + manual FIGHT KESS + player smooth combat walk! */
    assert(mw_game_init(&g, 16.0f / 9.0f, 614u));
    skip_to_explore(&g);
    g.world.px[g.oran_id] = 16.0f; g.world.py[g.oran_id] = 10.5f;
    for (int i = 0; i < 25 && g.phase == MW_PHASE_EXPLORE; ++i) mw_game_tick(&g, 0.04f);
    mw_game_skip_cine(&g);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 2)); /* SLIP PAST */
    assert(mw_game_advance_story(&g));
    assert(g.phase == MW_PHASE_EXPLORE && (g.world.flags[g.kess_id] & MK_ENT_ALIVE) != 0u);
    assert(!g.enc_cleared[0] && !(g.story.flags & MW_FLAG_CELL2_KEY));

    /* Come back and engage Kess via [A] FIGHT KESS -> enters Combat -> player walks smoothly tile-by-tile! */
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    assert(g.phase == MW_PHASE_CINE && g.cine_mode == MW_CINE_COMBAT);
    mw_game_skip_cine(&g);
    assert(g.phase == MW_PHASE_COMBAT && g.active_encounter == 0);
    {
        uint32_t act = mk_tactical_active_unit(&g.world);
        int saw_mid = 0, saw_stride = 0;
        assert(act == g.oran_id);
        g.world.px[act] = 12.5f; g.world.py[act] = 16.5f;
        mk_anim_snap_pose(&g.world, act);
        g.goal_tx = 12; g.goal_ty = 19; /* 3 tiles north */
        g.selected_enemy = UINT32_MAX;
        assert(mw_game_cursor_confirm(&g));
        assert(mw_game_is_animating(&g) == 1); /* Did NOT teleport instantly! */
        assert(fabsf(g.world.py[act] - 16.5f) < 0.05f);
        for (int i = 0; i < 120 && mw_game_is_animating(&g); ++i) {
            mw_game_tick(&g, 0.025f);
            if (g.world.py[act] > 17.0f && g.world.py[act] < 19.0f) saw_mid = 1;
            for (uint32_t j = 0u; j < g.world.instance_count; ++j) {
                if (g.world.instances[j].entity_id == act) {
                    uint16_t hq = g.world.instances[j].height_q8;
                    if (((hq >> 8) & 63u) > 12u && (((hq >> 14) & 3u) <= 1u)) saw_stride = 1;
                }
            }
        }
        assert(!mw_game_is_animating(&g) && saw_mid && saw_stride);
        assert(fabsf(g.world.px[act] - 12.5f) < 0.05f && fabsf(g.world.py[act] - 19.5f) < 0.05f);
    }
    mw_game_destroy(&g);
}

static void test_v014_biomechanical_movement_and_aim(void) {
    MwGame g;
    uint32_t oid, kess;
    assert(mw_game_init(&g, 16.0f / 9.0f, 1414u));
    skip_to_explore(&g);
    assert(g.phase == MW_PHASE_EXPLORE);
    oid = g.oran_id;
    kess = g.kess_id;

    /* Drain stash interact triggers MK_ANIM_HEAL_USE reach */
    g.world.px[oid] = 3.6f; g.world.py[oid] = 3.0f;
    mk_anim_snap_pose(&g.world, oid);
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    mw_game_close_info(&g);
    mw_game_tick(&g, 0.02f);
    assert(g.world.anim[oid].active_clip == MK_ANIM_HEAL_USE);

    /* Free movement advances distance-locked gait_phase with zero slip */
    for (int i = 0; i < 30; ++i) mw_game_tick(&g, 0.02f);
    g.world.px[oid] = 9.0f; g.world.py[oid] = 5.5f;
    mk_anim_snap_pose(&g.world, oid);
    {
        float expected_phase = 0.0f;
        for (int i = 0; i < 20; ++i) {
            float old_x = g.world.px[oid], old_y = g.world.py[oid];
            float ds, stride;
            mw_game_set_move_input(&g, 1.0f, 0.0f);
            mw_game_tick(&g, 0.02f);
            ds = sqrtf((g.world.px[oid] - old_x) * (g.world.px[oid] - old_x) +
                       (g.world.py[oid] - old_y) * (g.world.py[oid] - old_y));
            stride = mk_anim_stride_cycle(g.world.anim[oid].stride_q) * g.world.anim[oid].scale;
            expected_phase = fmodf(expected_phase + ds / stride, 1.0f);
        }
        assert(fabsf(g.world.anim[oid].gait_phase - expected_phase) < 1e-4f);
    }
    assert(g.world.anim[oid].active_clip == MK_ANIM_JOG || g.world.anim[oid].active_clip == MK_ANIM_WALK);
    assert(g.world.anim[oid].move_speed > 2.5f);
    mw_game_set_move_input(&g, 0.0f, 0.0f);

    /* Enter Kess combat: selecting enemy aims torso directly at Kess while feet stay planted */
    g.world.px[oid] = 16.0f; g.world.py[oid] = 10.5f;
    mk_anim_snap_pose(&g.world, oid);
    for (int i = 0; i < 25 && g.phase == MW_PHASE_EXPLORE; ++i) mw_game_tick(&g, 0.04f);
    mw_game_skip_cine(&g);
    mw_game_advance_story(&g);
    mw_game_choose_dialogue(&g, 1); /* CHALLENGE -> Combat! */
    mw_game_advance_story(&g);
    mw_game_skip_cine(&g);
    assert(g.phase == MW_PHASE_COMBAT);

    /* Face south while aiming east at Kess -> upper-body torso twists onto Kess */
    g.world.px[oid] = 13.5f; g.world.py[oid] = 10.5f;
    g.world.yaw[oid] = -1.1f;
    mk_anim_snap_pose(&g.world, oid);
    g.selected_enemy = kess;
    for (int i = 0; i < 10; ++i) mw_game_tick(&g, 0.02f);
    assert(g.world.anim[oid].active_clip == MK_ANIM_AIM);
    assert(fabsf(g.world.anim[oid].torso_twist) > 0.25f);

    /* Brace transitions cleanly into tactical one-knee crouch */
    assert(mw_game_activate_brace(&g));
    for (int i = 0; i < 25; ++i) mw_game_tick(&g, 0.02f);
    assert(g.world.anim[oid].active_clip == MK_ANIM_CROUCH && g.world.anim[oid].crouch_w > 0.75f);

    /* SHIFT drives a real game action; save/load must not resurrect transient pose state. */
    {
        const char *sp = "build/mw14_anim_save.bin";
        MwGame loaded;
        g.shift_charges = 1u;
        g.disguised_turns = 0u;
        g.world.cold[oid].ap = 10.0f;
        assert(mw_game_activate_shift(&g));
        mw_game_tick(&g, 0.02f);
        assert(g.world.anim[oid].active_clip == MK_ANIM_DASH);
        assert(mw_game_save_file(&g, sp));
        assert(mw_game_init(&loaded, 16.0f / 9.0f, 1415u));
        assert(mw_game_load_file(&loaded, sp));
        remove(sp);
        assert(loaded.world.anim[loaded.oran_id].action_clip == 0u);
        /* Load finalization takes one 16 ms tick: saved BRACE may begin a fresh blend,
           but the old 0.8+ crouch/action/movement history must never be resurrected. */
        assert(loaded.world.anim[loaded.oran_id].crouch_w < 0.25f);
        assert(loaded.world.anim[loaded.oran_id].move_speed == 0.0f);
        mw_game_destroy(&loaded);
    }

    mw_game_destroy(&g);
}

static void test_v015_directional_cover_and_labels(void) {
    MwGame g;
    MwShotInfo s;
    MK_ShotPreview p;
    MwCursorScreen cur;
    uint32_t a, t;
    int found_kess_mask = 0;

    assert(mw_game_init(&g, 16.0f / 9.0f, 1515u));
    begin_cistern_fight(&g);
    a = g.oran_id;
    t = g.kess_id;
    for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
        if (i != a && i != t) g.world.flags[i] &= (uint8_t)~(MK_ENT_ACTIVE | MK_ENT_ALIVE);
    }
    for (uint32_t y = 37u; y <= 43u; ++y) {
        for (uint32_t x = 38u; x <= 42u; ++x) mk_set_tile(&g.world, x, y, MK_TILE_WALKABLE);
    }
    g.world.px[a] = 39.5f; g.world.py[a] = 40.5f;
    g.world.px[t] = 41.5f; g.world.py[t] = 40.5f;
    g.world.pz[a] = mk_sample_ground_z(&g.world, 39.5f, 40.5f);
    g.world.pz[t] = mk_sample_ground_z(&g.world, 41.5f, 40.5f);
    g.world.cold[a].weapon_range = 20.0f;
    g.world.cold[a].ap = 10.0f;
    mk_set_tile(&g.world, 40u, 40u, MK_TILE_HIGH_COVER);

    /* A single full-cover tile can be leaned around; the caption exposes how. */
    assert(mk_cover_direction_mask(&g.world, 41, 40) == MK_COVER_WEST);
    assert(mw_game_calc_shot(&g, a, t, MW_ATK_SNAP, &s));
    assert(s.has_los && s.lean_dir != 0 && fabsf(s.muzzle_y - 40.5f) > 0.50f);
    assert(s.cover_tier == 2 && s.cover_dir == 1);
    g.cursor_active = 1;
    g.cursor_tx = 41; g.cursor_ty = 40;
    g.world.cam.target[0] = 41.0f; g.world.cam.target[1] = 40.0f;
    mk_cam_update(&g.world.cam);
    assert(mw_game_build_cursor(&g, &cur) && cur.action == MW_TILEACT_FIRE);
    assert(strstr(cur.label, "LEAN") != NULL && strstr(cur.label, "FULL W") != NULL);
    assert(cur.sight_count == 1u && cur.sight[0].lean != 0u && cur.sight[0].dir == 2u);

    /* A long wall still blocks every direct and lean route. */
    mk_set_tile(&g.world, 40u, 39u, MK_TILE_HIGH_COVER);
    mk_set_tile(&g.world, 40u, 41u, MK_TILE_HIGH_COVER);
    assert(!mk_calc_shot_preview(&g.world, a, t, &p) && !p.has_los);

    /* Attacking from the south flanks the western wall and reports that direction. */
    g.world.px[a] = 41.5f; g.world.py[a] = 37.5f;
    g.world.pz[a] = mk_sample_ground_z(&g.world, 41.5f, 37.5f);
    assert(mw_game_calc_shot(&g, a, t, MW_ATK_SNAP, &s));
    assert(s.has_los && s.lean_dir == 0 && s.cover_tier == 0 && s.flanked == 1 && s.cover_dir == -1);
    assert(mw_game_build_cursor(&g, &cur) && strstr(cur.label, "FLANK S") != NULL);

    /* Nameplates carry the adjacent cover mask for FULL N/E/S/W badges. */
    {
        MwLabel labels[MW_MAX_LABELS];
        uint32_t n = mw_game_build_labels(&g, labels, MW_MAX_LABELS);
        for (uint32_t i = 0u; i < n; ++i) {
            if (strncmp(labels[i].text, "KESS", 4u) == 0 && (labels[i].cover_mask & MK_COVER_WEST)) {
                found_kess_mask = 1;
            }
        }
    }
    assert(found_kess_mask);
    mw_game_destroy(&g);
}

static void queue_one_enemy_step(MwGame *g, uint32_t enemy, int32_t tx, int32_t ty) {
    memset(g->ai_q, 0, sizeof(g->ai_q));
    g->ai_q[0].op = MW_AI_MOVE_TILE;
    g->ai_q[0].unit_id = enemy;
    g->ai_q[0].target_id = g->oran_id;
    g->ai_q[0].tx = tx;
    g->ai_q[0].ty = ty;
    g->ai_q[0].attack_mode = MW_ATK_SNAP;
    g->ai_q[1].op = MW_AI_END_ENEMY; /* Keep the round open for AP assertions. */
    g->ai_q[1].unit_id = enemy;
    g->ai_q[1].target_id = g->oran_id;
    g->ai_q[1].delay = 0.10f;
    g->ai_q_head = 2u;
    g->ai_q_tail = 0u;
    g->ai_turn_running = 1;
    g->ai_timer = 0.0f;
}

static void test_v016_guard_zone_rounds(void) {
    MwGame g;
    uint32_t a, e, round;
    float hp_before;
    assert(mw_game_init(&g, 16.0f / 9.0f, 1616u));
    begin_cistern_fight(&g);
    a = g.oran_id;
    e = g.kess_id;
    for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
        if (i != a && i != e) g.world.flags[i] &= (uint8_t)~(MK_ENT_ACTIVE | MK_ENT_ALIVE);
    }
    for (uint32_t y = 37u; y <= 43u; ++y) {
        for (uint32_t x = 38u; x <= 44u; ++x) mk_set_tile(&g.world, x, y, MK_TILE_WALKABLE);
    }
    g.world.px[a] = 39.5f; g.world.py[a] = 40.5f;
    g.world.px[e] = 43.5f; g.world.py[e] = 40.5f; /* Outside the zone initially. */
    g.world.pz[a] = mk_sample_ground_z(&g.world, 39.5f, 40.5f);
    g.world.pz[e] = mk_sample_ground_z(&g.world, 43.5f, 40.5f);
    g.world.cold[a].weapon_range = 20.0f;
    g.world.cold[a].ap = g.world.cold[a].max_ap = 10.0f;
    g.world.cold[e].max_hp = g.world.hp[e] = 1000.0f;
    g.cursor_active = 1;
    g.cursor_tx = 41; g.cursor_ty = 40;
    g.world.cam.target[0] = 41.0f; g.world.cam.target[1] = 40.0f;
    mk_cam_update(&g.world.cam);
    round = g.world.tactical.round_index;

    /* Activation spends 3 AP and exposes the exact visible zone. */
    assert(mw_game_activate_ambush(&g));
    assert(g.world.cold[a].ap == 7.0f && (g.unit_stance[a] & MW_ST_AMBUSH));
    assert(g.guard_tx[a] == 41 && g.guard_ty[a] == 40);
    {
        MwRingScreen rings[MW_MAX_RINGS];
        char expected[32];
        uint32_t n = mw_game_build_rings(&g, rings, MW_MAX_RINGS);
        snprintf(expected, sizeof(expected), "GUARD R%u", round);
        assert(n == 1u && rings[0].kind == 2u && rings[0].pt_count == MW_RING_SEG);
        assert(strcmp(rings[0].label, expected) == 0);
    }

    /* The first step enters the zone and consumes exactly one overwatch shot. */
    hp_before = g.world.hp[e];
    queue_one_enemy_step(&g, e, 42, 40);
    mw_game_tick(&g, 0.03f); /* Start the queued step before checking movement completion. */
    for (int i = 0; i < 20 && g.combat_move.active; ++i) mw_game_tick(&g, 0.03f);
    assert(!(g.unit_stance[a] & MW_ST_AMBUSH));
    assert(g.guard_tx[a] == -1 && g.guard_ty[a] == -1);
    assert(g.world.cold[a].ap == 7.0f); /* Activation includes the shot; no second AP charge. */
    assert(strstr(g.event_log, "AMBUSH") != NULL);
    (void)hp_before;
    g.ai_q_head = g.ai_q_tail = 0u;
    g.ai_turn_running = 0;
    g.combat_move.active = 0;

    /* Unused zones expire at round end and can be activated again next round. */
    g.world.px[e] = 43.5f; g.world.py[e] = 40.5f;
    assert(mw_game_activate_ambush(&g));
    assert(g.unit_stance[a] & MW_ST_AMBUSH);
    g.active_encounter = -1; /* Avoid encounter-victory shortcuts in this isolated expiry test. */
    g.world.flags[e] &= (uint8_t)~(MK_ENT_ACTIVE | MK_ENT_ALIVE);
    assert(mw_game_end_turn(&g));
    assert(g.world.tactical.round_index == round + 1u);
    assert(!(g.unit_stance[a] & MW_ST_AMBUSH) && g.guard_tx[a] == -1);
    assert(g.world.cold[a].ap == g.world.cold[a].max_ap);

    /* Starting inside the new round's zone triggers before the enemy steps out. */
    g.world.flags[e] |= MK_ENT_ACTIVE | MK_ENT_ALIVE;
    g.world.px[e] = 41.5f; g.world.py[e] = 40.5f;
    g.world.pz[e] = mk_sample_ground_z(&g.world, 41.5f, 40.5f);
    g.cursor_tx = 41; g.cursor_ty = 40; /* Round-end focus must not move the chosen zone. */
    assert(mw_game_activate_ambush(&g));
    queue_one_enemy_step(&g, e, 42, 40);
    mw_game_tick(&g, 0.03f);
    assert(!(g.unit_stance[a] & MW_ST_AMBUSH));
    assert(strstr(g.event_log, "AMBUSH") != NULL);
    g.ai_q_head = g.ai_q_tail = 0u;
    g.ai_turn_running = 0;
    g.combat_move.active = 0;

    /* Save/load never restores an active overwatch zone. */
    assert(mw_game_activate_ambush(&g));
    {
        const char *sp = "build/mw16_guard_zone_save.bin";
        MwGame loaded;
        assert(mw_game_save_file(&g, sp));
        assert(mw_game_init(&loaded, 16.0f / 9.0f, 1617u));
        assert(mw_game_load_file(&loaded, sp));
        remove(sp);
        assert(!(loaded.unit_stance[loaded.oran_id] & MW_ST_AMBUSH));
        assert(loaded.guard_tx[loaded.oran_id] == -1 && loaded.guard_ty[loaded.oran_id] == -1);
        mw_game_destroy(&loaded);
    }
    mw_game_destroy(&g);
}

static void test_v017_architectural_cover_styles(void) {
    MwGame g;
    int32_t fox, foy, mox, moy, vox, voy, yox, yoy, sox, soy;
    assert(mw_game_init(&g, 16.0f / 9.0f, 1701u));
    mw_zone_origin(MW_ZONE_FOUNDRY, &fox, &foy);
    mw_zone_origin(MW_ZONE_MARKET,  &mox, &moy);
    mw_zone_origin(MW_ZONE_VAULT,   &vox, &voy);
    mw_zone_origin(MW_ZONE_YARDS,   &yox, &yoy);
    mw_zone_origin(MW_ZONE_SKYDOCK, &sox, &soy);
    #define TSTYLE(x,y) ((uint8_t)(g.tile_colors[(uint32_t)(y) * MW_MAP_W + (uint32_t)(x)] >> 24))
    /* District [00] Salt Cistern */
    assert(TSTYLE(2, 2)  == MK_TSTYLE_BUNK);
    assert(TSTYLE(3, 2)  == MK_TSTYLE_DRAIN_STASH);
    assert(TSTYLE(2, 11) == MK_TSTYLE_BUNK);
    assert(TSTYLE(6, 5)  == MK_TSTYLE_BARS);
    assert(TSTYLE(10, 3) == MK_TSTYLE_PUMP);
    assert(TSTYLE(18, 9) == MK_TSTYLE_SANDBAG_WALL);
    assert(TSTYLE(9, 19) == MK_TSTYLE_PALLET);
    assert(TSTYLE(18, 6) == MK_TSTYLE_PILLAR);
    assert(TSTYLE(8, 17) == MK_TSTYLE_CONSOLE);
    assert(TSTYLE(21,22) == MK_TSTYLE_MEDCHEST);
    /* District [12] Rust Foundry */
    assert(TSTYLE(fox + 8,  foy + 20) == MK_TSTYLE_STEAM_VALVE);
    assert(TSTYLE(fox + 13, foy + 9)  == MK_TSTYLE_FORGE_MACH);
    assert(TSTYLE(fox + 26, foy + 6)  == MK_TSTYLE_SALVAGE);
    assert(TSTYLE(fox + 21, foy + 23) == MK_TSTYLE_BARS);
    /* District [07] Sunken Market */
    assert(TSTYLE(mox + 4,  moy + 5)  == MK_TSTYLE_STALL);
    assert(TSTYLE(mox + 5,  moy + 5)  == MK_TSTYLE_STALL);
    assert(TSTYLE(mox + 19, moy + 9)  == MK_TSTYLE_SANDBAG_WALL);
    assert(TSTYLE(mox + 24, moy + 7)  == MK_TSTYLE_SALVAGE);
    /* District [20] Archive Vault */
    assert(TSTYLE(vox + 6,  voy + 6)  == MK_TSTYLE_SERVER_RACK);
    assert(TSTYLE(vox + 25, voy + 14) == MK_TSTYLE_ARCHON_CORE);
    assert(TSTYLE(vox + 8,  voy + 8)  == MK_TSTYLE_CONSOLE);
    /* District [23] Sky-Dock Pier */
    assert(TSTYLE(sox + 8,  soy + 8)  == MK_TSTYLE_BLAST_SHIELD);
    assert(TSTYLE(sox + 8,  soy + 12) == MK_TSTYLE_PILLAR);
    /* Walkable floor remains default 0xFF (AUTO) after weathering */
    assert(TSTYLE(3, 4)  == MK_TSTYLE_AUTO);
    #undef TSTYLE
    (void)yox; (void)yoy;
    mw_game_destroy(&g);
}

static void test_v018_crouch_dive_and_vault(void) {
    MwGame g;
    uint32_t oid, kess;
    int32_t fox, foy, mox, moy, sox, soy;
    int32_t path[64 * 2];
    float cost = 0.0f;
    uint32_t steps;

    assert(mw_game_init(&g, 16.0f / 9.0f, 1801u));
    mw_zone_origin(MW_ZONE_FOUNDRY, &fox, &foy);
    mw_zone_origin(MW_ZONE_MARKET,  &mox, &moy);
    mw_zone_origin(MW_ZONE_SKYDOCK, &sox, &soy);

    /* 1. Prison bars & Nila's cage bars MUST NEVER be vaultable; waist-high tactical cover MUST be vaultable */
    assert(!mk_can_vault_between(&g.world, 5, 5, 7, 5));     /* Cell 1 iron bars */
    assert(!mk_can_vault_between(&g.world, 3, 7, 3, 9));     /* Cell 1/2 divider bars */
    assert(!mk_can_vault_between(&g.world, fox + 20, foy + 23, fox + 22, foy + 23)); /* Nila's locked cage bars */
    assert(!mk_can_vault_between(&g.world, fox + 7,  foy + 20, fox + 9,  foy + 20)); /* Tall Foundry steam valve */
    assert(!mk_can_vault_between(&g.world, mox + 4,  moy + 4,  mox + 4,  moy + 6));  /* Roofed bazaar awning stall */
    assert(mk_can_vault_between(&g.world, 17, 9, 19, 9));    /* Cistern sandbag barricade */
    assert(mk_can_vault_between(&g.world, sox + 7, soy + 8, sox + 9, soy + 8));      /* Sky-Dock blast shield */

    /* Pathfinding routes directly over sandbag (18,9) in a single 2-tile vault step */
    steps = mk_find_path(&g.world, 17, 9, 19, 9, path, 64u, &cost);
    assert(steps == 1u && path[0] == 19 && path[1] == 9 && cost > 2.0f && cost < 2.3f);

    /* 2. Combat cover crouch, crouched battle movement, vault, and headfirst cover dive */
    begin_cistern_fight(&g);
    oid = g.oran_id;
    kess = g.kess_id;
    for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
        if (i != oid && i != kess) g.world.flags[i] &= (uint8_t)~(MK_ENT_ACTIVE | MK_ENT_ALIVE);
    }
    g.world.px[kess] = 22.5f; g.world.py[kess] = 9.5f;
    g.world.pz[kess] = mk_sample_ground_z(&g.world, 22.5f, 9.5f);
    g.world.cold[kess].max_hp = g.world.hp[kess] = 1000.0f;
    g.world.cold[oid].ap = g.world.cold[oid].max_ap = 20.0f;

    /* Standing behind Cistern sandbag (17,9) immediately hunkers deep into cover crouch while watching Kess */
    g.world.px[oid] = 17.5f; g.world.py[oid] = 9.5f;
    g.world.pz[oid] = mk_sample_ground_z(&g.world, 17.5f, 9.5f);
    g.world.yaw[oid] = 1.57f; /* Legs facing north while Kess is east */
    mk_anim_snap_pose(&g.world, oid);
    g.selected_enemy = UINT32_MAX;
    for (int i = 0; i < 30; ++i) mw_game_tick(&g, 0.025f);
    assert((g.world.flags[oid] & MK_ENT_IN_COVER) != 0u);
    assert(g.world.anim[oid].active_clip == MK_ANIM_CROUCH && g.world.anim[oid].crouch_w > 0.75f);

    /* Vaulting over sandbag (18,9) from (17,9) to (19,9) triggers MK_ANIM_VAULT (wire clip=15, act=2) */
    {
        int saw_vault = 0;
        g.goal_tx = 19; g.goal_ty = 9;
        assert(mw_game_cursor_confirm(&g));
        assert(g.combat_move.active && g.combat_move.is_vault_step);
        for (int i = 0; i < 40 && g.combat_move.active; ++i) {
            mw_game_tick(&g, 0.025f);
            if (g.world.anim[oid].active_clip == MK_ANIM_VAULT &&
                ((g.world.anim[oid].packed_h >> 14) & 3u) == 2u) {
                saw_vault = 1;
            }
        }
        assert(saw_vault && !g.combat_move.active);
        assert(fabsf(g.world.px[oid] - 19.5f) < 0.05f && fabsf(g.world.py[oid] - 9.5f) < 0.05f);
    }

    /* Moving in open combat -> crouched combat movement (act=1) + headfirst dive into cover on final step! */
    {
        int saw_crouch_move = 0, saw_dive_cover = 0;
        g.world.px[oid] = 17.5f; g.world.py[oid] = 13.5f;
        g.world.pz[oid] = mk_sample_ground_z(&g.world, 17.5f, 13.5f);
        mk_anim_snap_pose(&g.world, oid);
        g.world.cold[oid].ap = 20.0f;
        g.goal_tx = 17; g.goal_ty = 9; /* Open run south -> final step lands in cover behind sandbag (18,9)! */
        assert(mw_game_cursor_confirm(&g));
        for (int i = 0; i < 120 && g.combat_move.active; ++i) {
            mw_game_tick(&g, 0.025f);
            uint8_t act2 = (uint8_t)((g.world.anim[oid].packed_h >> 14) & 3u);
            uint8_t cl = g.world.anim[oid].active_clip;
            if (cl >= MK_ANIM_WALK && cl <= MK_ANIM_BACKPEDAL && act2 == 1u) saw_crouch_move = 1;
            if (cl == MK_ANIM_DIVE_COVER && act2 == 1u) saw_dive_cover = 1;
        }
        assert(saw_crouch_move && saw_dive_cover);
        for (int i = 0; i < 10; ++i) mw_game_tick(&g, 0.025f);
        assert((g.world.flags[oid] & MK_ENT_IN_COVER) != 0u && g.world.anim[oid].crouch_w > 0.70f);
    }

    /* 3. Enemy vaulting over sandbag triggers player Guard Zone overwatch (cannot vault past ambush!) */
    {
        g.world.px[oid] = 15.5f; g.world.py[oid] = 9.5f;
        g.world.pz[oid] = mk_sample_ground_z(&g.world, 15.5f, 9.5f);
        g.world.px[kess] = 19.5f; g.world.py[kess] = 9.5f;
        g.world.pz[kess] = mk_sample_ground_z(&g.world, 19.5f, 9.5f);
        g.world.cold[oid].ap = 10.0f;
        g.world.cold[oid].weapon_range = 20.0f;
        g.world.cold[kess].ap = 10.0f;
        g.cursor_active = 1;
        g.cursor_tx = 18; g.cursor_ty = 9;
        assert(mw_game_activate_ambush(&g));
        queue_one_enemy_step(&g, kess, 17, 9); /* Vault west across sandbag (18,9) */
        mw_game_tick(&g, 0.03f);
        assert(g.combat_move.active && g.combat_move.is_vault_step);
        for (int i = 0; i < 30 && g.combat_move.active; ++i) mw_game_tick(&g, 0.03f);
        assert(!(g.unit_stance[oid] & MW_ST_AMBUSH));
        assert(strstr(g.event_log, "AMBUSH") != NULL);
    }

    mw_game_destroy(&g);
}

static void test_v019_calm_poi_head_look(void) {
    MwGame g;
    uint32_t oid;
    int poi = -1;
    float expected;
    assert(mw_game_init(&g, 16.0f / 9.0f, 1919u));
    skip_to_explore(&g);
    oid = g.oran_id;
    for (uint32_t i = 0u; i < g.interact_count; ++i) {
        if (g.interacts[i].kind == MW_INT_CELL_GATE) { poi = (int)i; break; }
    }
    assert(poi >= 0);
    mw_game_set_move_input(&g, 0.0f, 0.0f);
    g.walk_goal_active = 0;

    /* Standing near a POI: calm head-look turns toward it without combat stance. */
    g.world.px[oid] = 3.6f; g.world.py[oid] = 3.0f;
    g.world.yaw[oid] = 0.0f;
    g.world.vx[oid] = g.world.vy[oid] = 0.0f;
    mk_anim_snap_pose(&g.world, oid);
    g.nearest_interact = poi;
    mw_game_tick(&g, 0.02f);
    expected = atan2f(g.interacts[poi].wy - 3.0f, g.interacts[poi].wx - 3.6f);
    assert(fabsf(g.world.anim[oid].aim_yaw - expected) < 0.02f);
    assert(g.world.anim[oid].stance == MK_STANCE_CALM);

    /* Moving with the POI behind: position-driven speed must suppress the glance. */
    g.world.px[oid] = 4.5f; g.world.py[oid] = 2.5f;
    g.world.yaw[oid] = 0.0f;
    g.world.vx[oid] = g.world.vy[oid] = 0.0f;
    mk_anim_snap_pose(&g.world, oid);
    g.world.anim[oid].move_speed = 3.0f;
    g.nearest_interact = poi;
    mw_game_tick(&g, 0.02f);
    assert(g.world.anim[oid].move_speed > 0.16f);
    assert(fabsf(g.world.anim[oid].aim_yaw) < 0.02f);
    mw_game_destroy(&g);
}

static void test_v020_living_world_behaviors(void) {
    MwGame g;
    uint32_t oid, voss, tarek, maren, kess;
    float exp_voss, exp_pair;
    assert(mw_game_init(&g, 16.0f / 9.0f, 2020u));
    mw_game_skip_prelude(&g);
    mw_game_skip_cine(&g);
    oid = g.oran_id;
    voss = g.voss_id;
    tarek = g.tarek_id;
    maren = g.maren_id;
    kess = g.kess_id;

    /* 1. Unrecruited Tarek & Maren face each other in quiet conversation when Oran is far away */
    mw_game_tick(&g, 0.02f);
    exp_pair = atan2f(g.world.py[maren] - g.world.py[tarek], g.world.px[maren] - g.world.px[tarek]);
    assert(fabsf(g.world.anim[tarek].aim_yaw - exp_pair) < 0.05f);
    assert(g.world.anim[tarek].stance == MK_STANCE_CALM);

    /* 2. Approaching Voss turns Voss's calm gaze toward Oran */
    g.world.px[oid] = g.world.px[voss] + 2.2f;
    g.world.py[oid] = g.world.py[voss] + 1.4f;
    mk_anim_snap_pose(&g.world, oid);
    mw_game_tick(&g, 0.02f);
    exp_voss = atan2f(g.world.py[oid] - g.world.py[voss], g.world.px[oid] - g.world.px[voss]);
    assert(fabsf(g.world.anim[voss].aim_yaw - exp_voss) < 0.05f);
    assert(g.world.anim[voss].stance == MK_STANCE_CALM);

    /* 3. Rising guard suspicion visually telegraphs by raising rifle into MK_STANCE_AIM */
    g.world.px[oid] = g.world.px[kess] - 3.0f;
    g.world.py[oid] = g.world.py[kess];
    mk_anim_snap_pose(&g.world, oid);
    g.unit_alert[kess] = 0.35f;
    mw_game_tick(&g, 0.02f);
    assert(g.world.anim[kess].stance == MK_STANCE_AIM);
    assert(g.world.anim[kess].active_clip == MK_ANIM_AIM);

    mw_game_destroy(&g);
}

static void test_v021_ui_controls_and_stairs(void) {
    MwGame g;
    uint32_t oid, e1, e2;
    int32_t fox, foy, t1x, t1y, t2x, t2y;
    assert(mw_game_init(&g, 16.0f / 9.0f, 2121u));
    mw_zone_origin(MW_ZONE_FOUNDRY, &fox, &foy);
    /* 1. Controls/field guide is strictly hidden by default and toggles on demand */
    assert(g.show_help == 0);
    skip_to_explore(&g);
    assert(g.show_help == 0);
    mw_game_toggle_help(&g);
    assert(g.show_help == 1);
    mw_game_cursor_cancel(&g);
    assert(g.show_help == 0);

    /* 2. Continuous stair ground height & stair-climbing animation packing on Foundry stairs */
    oid = g.oran_id;
    assert(mk_is_stair_edge(&g.world, fox + 15, foy + 6, fox + 15, foy + 5));
    assert(!mk_is_stair_edge(&g.world, fox + 15, foy + 5, fox + 15, foy + 6));
    {
        float z_lo  = mk_sample_ground_z(&g.world, (float)fox + 15.5f, (float)foy + 5.5f);
        float z_mid = mk_sample_ground_z(&g.world, (float)fox + 15.5f, (float)foy + 5.92f);
        float z_hi  = mk_sample_ground_z(&g.world, (float)fox + 15.5f, (float)foy + 6.5f);
        assert(fabsf(z_lo - 0.36f) < 0.01f);
        assert(z_mid > 0.38f && z_mid < 0.70f);
        assert(fabsf(z_hi - 0.72f) < 0.01f);
    }
    g.world.px[oid] = (float)fox + 15.5f; g.world.py[oid] = (float)foy + 5.55f;
    g.world.pz[oid] = mk_sample_ground_z(&g.world, g.world.px[oid], g.world.py[oid]);
    mk_anim_snap_pose(&g.world, oid);
    {
        int saw_climb = 0;
        for (int i = 0; i < 18; ++i) {
            g.world.py[oid] += 0.045f;
            g.world.pz[oid] = mk_sample_ground_z(&g.world, g.world.px[oid], g.world.py[oid]);
            g.world.yaw[oid] = MK_PI_F * 0.5f;
            mw_game_tick(&g, 0.025f);
            if (((g.world.anim[oid].packed_h >> 14) & 3u) == 3u && g.world.anim[oid].climb_slope > 0.18f) {
                saw_climb = 1;
            }
        }
        assert(saw_climb);
    }

    /* 3. Promote Maren into squad, enter Cistern combat & verify LB/RB target cycling + live shot-mode preview */
    g.world.team[g.maren_id] = MK_TEAM_SQUAD;
    g.world.flags[g.maren_id] |= (MK_ENT_ALIVE | MK_ENT_ACTIVE);
    g.world.px[oid] = 15.8f; g.world.py[oid] = 10.5f;
    g.world.pz[oid] = mk_sample_ground_z(&g.world, 15.8f, 10.5f);
    for (int i = 0; i < 25 && g.phase == MW_PHASE_EXPLORE; ++i) mw_game_tick(&g, 0.04f);
    play_scene_choice(&g, 1u);
    assert(g.phase == MW_PHASE_COMBAT && g.show_help == 0);

    mw_game_cursor_next_enemy(&g);
    assert(g.cursor_active == 1 && strstr(g.event_log, "TGT 1/") != NULL);
    t1x = g.cursor_tx; t1y = g.cursor_ty;
    mw_game_cursor_next_enemy(&g);
    assert(strstr(g.event_log, "TGT 2/") != NULL);
    t2x = g.cursor_tx; t2y = g.cursor_ty;
    assert(t2x != t1x || t2y != t1y);
    /* Prev enemy cycles cleanly back to target #1 */
    mw_game_cursor_prev_enemy(&g);
    assert(g.cursor_tx == t1x && g.cursor_ty == t1y && strstr(g.event_log, "TGT 1/") != NULL);

    /* Changing attack mode immediately refreshes target preview log */
    mw_game_set_attack_mode(&g, MW_ATK_AIMED);
    assert(strstr(g.event_log, "AIMED") != NULL);

    /* 4. Signature skill (L3) & R3 squad cycling */
    e1 = mk_tactical_active_unit(&g.world);
    assert(e1 == oid || e1 == g.maren_id);
    if (e1 != oid) {
        assert(mw_game_cycle_squad_unit(&g));
        e1 = mk_tactical_active_unit(&g.world);
    }
    assert(e1 == oid);
    g.world.cold[oid].ap = 10.0f;
    assert(mw_game_activate_special(&g));
    assert(g.disguised_turns > 0u);

    assert(mw_game_cycle_squad_unit(&g));
    e2 = mk_tactical_active_unit(&g.world);
    assert(e2 == g.maren_id && e2 != e1);
    assert(mw_game_cycle_squad_unit(&g));
    assert(mk_tactical_active_unit(&g.world) == oid);

    mw_game_destroy(&g);
}

static void test_v022_four_x_story_soren_and_streaming(void) {
    MwGame g;
    int32_t dox, doy, cox, coy, qox, qoy, sox, soy;
    assert(mw_game_init(&g, 16.0f / 9.0f, 2222u));
    skip_to_explore(&g);
    mw_zone_origin(MW_ZONE_DRYDOCK,    &dox, &doy);
    mw_zone_origin(MW_ZONE_CLINIC,     &cox, &coy);
    mw_zone_origin(MW_ZONE_QUARANTINE, &qox, &qoy);
    mw_zone_origin(MW_ZONE_SKYDOCK,    &sox, &soy);

    /* 1. Nearest-50 dynamic light streaming stays bounded across opposite corners of the 176x116 harbor */
    assert(g.wdata.light_count >= 120u);
    assert(g.world.light_count == MW_STREAM_STATIC_LIGHTS && g.world.light_count <= MK_MAX_LIGHTS);
    float sw_l0_x = g.world.lights[0].wx;
    g.world.px[g.oran_id] = (float)sox + 15.0f;
    g.world.py[g.oran_id] = (float)soy + 14.0f;
    g.world.cam.target[0] = g.world.px[g.oran_id];
    g.world.cam.target[1] = g.world.py[g.oran_id];
    mw_game_tick(&g, 0.02f);
    assert(g.world.light_count == MW_STREAM_STATIC_LIGHTS && g.world.light_count <= MK_MAX_LIGHTS);
    assert(g.world.lights[0].wx > sw_l0_x + 80.0f); /* Lights streamed smoothly to northeast Sky-Dock! */

    /* 2. Meet Sister Katja at East Salt Clinic & ally with the clinic */
    g.world.px[g.oran_id] = (float)cox + 15.5f;
    g.world.py[g.oran_id] = (float)coy + 14.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.last_zone == MW_ZONE_CLINIC && mw_game_interact(&g));
    play_scene_choice(&g, 0u); /* Ally with Katja */
    assert((g.story.flags & MW_FLAG_KATJA_ALLIED) && g.enc_cleared[MW_ZONE_CLINIC]);

    /* 3. Recruit Diver Soren in Deep Drydock 3 -> joins squad as 78 HP breacher! */
    g.world.px[g.oran_id] = (float)dox + 14.5f;
    g.world.py[g.oran_id] = (float)doy + 14.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.last_zone == MW_ZONE_DRYDOCK && mw_game_interact(&g));
    play_scene_choice(&g, 0u); /* Recruit Soren */
    assert(g.soren_id != UINT32_MAX && (g.story.flags & MW_FLAG_ALLY_SOREN));
    assert(g.world.team[g.soren_id] == MK_TEAM_SQUAD && g.world.cold[g.soren_id].max_hp >= 78.0f);

    /* 4. Bloodless Harbor Coalition stand-down on Sky-Dock Pier (requires Katja/coalition flags!) */
    g.world.px[g.oran_id] = (float)sox + 11.5f;
    g.world.py[g.oran_id] = (float)soy + 14.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    play_scene_choice(&g, 0u); /* Call Dren to stand down with Katja allied */
    assert((g.story.flags & MW_FLAG_DREN_STOOD_DOWN) != 0u);
    assert(g.phase == MW_PHASE_EXPLORE && g.enc_cleared[MW_ZONE_SKYDOCK] == 1u);

    /* 5. Verify Quarantine Lock Ghost Diver ending works cleanly! */
    g.world.px[g.oran_id] = (float)qox + 14.5f;
    g.world.py[g.oran_id] = (float)qoy + 14.5f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    play_scene_choice(&g, 1u); /* Choice 1: SOREN'S SKIFF RUN -> Ghost Diver under the sea-gate! */
    assert(g.phase == MW_PHASE_ENDED && g.story.ending_id == MW_END_GHOST_DIVER);
    assert(strstr(mw_story_ending_title((MwEndingId)g.story.ending_id), "GHOST DIVER") != NULL);

    /* 6. Verify all 24 lore logs exist and are non-empty */
    for (uint32_t i = 0u; i < MW_LORE_COUNT; ++i) {
        const MwLoreEntry *le = mw_story_get_lore(i);
        assert(le && le->kicker && le->title && le->body && strlen(le->body) > 30u);
    }
    mw_game_destroy(&g);
}

int main(void) {
    test_world_scale_and_connectivity();
    test_opening_cine_and_close_only_cones();
    test_free_stick_movement_and_interacts();
    test_story_tension_neutral_A_walkout_and_endings();
    test_all_nine_endings_resolution();
    test_staged_opening_and_role_ai();
    test_v012_anim_and_props();
    test_v013_coherence_key_and_smooth_combat();
    test_v014_biomechanical_movement_and_aim();
    test_v015_directional_cover_and_labels();
    test_v016_guard_zone_rounds();
    test_v017_architectural_cover_styles();
    test_v018_crouch_dive_and_vault();
    test_v019_calm_poi_head_look();
    test_v020_living_world_behaviors();
    test_v021_ui_controls_and_stairs();
    test_v022_four_x_story_soren_and_streaming();
    printf("ALL MASKWARD v0.22.0 TESTS PASSED (176x116 4.34x 24-district harbor, 32 scenes / %u beats, 24 lore, 9 endings, 16-character cast + Soren, nearest-50 light streaming, MWSV v4)\n",
           mw_story_total_beats());
    return 0;
}
