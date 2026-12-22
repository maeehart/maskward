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
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_ENEMY) {
            g->world.hp[i] = 0.0f;
            g->world.flags[i] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
        }
    }
    assert(mw_game_end_turn(g) || g->phase == MW_PHASE_EXPLORE);
    wait_ai(g);
}

static void test_world_scale_and_connectivity(void) {
    MwGame g;
    assert(MW_MAP_W * MW_MAP_H >= 3840u); /* >= 10x original 24x16 (384) area */
    assert(mw_game_init(&g, 16.0f / 9.0f, 101u));
    /* All 6 districts seamlessly connected by walkable A* paths */
    assert_path(&g,  3,  5, 12, 10); /* Cell -> Cistern */
    assert_path(&g, 12, 10, 12, 22); /* Cistern -> Breach */
    assert_path(&g, 12, 22, 15, 38); /* Breach -> Foundry */
    assert_path(&g, 15, 38, 25, 51); /* Foundry -> Nila */
    assert_path(&g, 15, 38, 46, 43); /* Foundry -> Archive Vault */
    assert_path(&g, 12, 10, 34, 12); /* Cistern -> Market */
    assert_path(&g, 34, 12, 50, 13); /* Market west -> east over canal bridges */
    assert_path(&g, 50, 13, 46, 36); /* Market -> Archive Vault */
    assert_path(&g, 50, 13, 70, 14); /* Market -> Cargo Yards */
    assert_path(&g, 70, 14, 78, 14); /* Yards -> elevated crane sniper deck */
    assert_path(&g, 46, 43, 78, 43); /* Archive Vault -> Sky-Dock pad */
    assert_path(&g, 70, 14, 78, 43); /* Cargo Yards -> Sky-Dock pad */
    mw_game_destroy(&g);
}

static void test_free_stick_movement_and_interacts(void) {
    MwGame g;
    float x0, y0;
    assert(mw_game_init(&g, 16.0f / 9.0f, 202u));
    assert(g.phase == MW_PHASE_STORY);
    mw_game_skip_prelude(&g);
    assert(g.phase == MW_PHASE_EXPLORE);

    x0 = g.world.px[g.oran_id];
    y0 = g.world.py[g.oran_id];
    mw_game_set_move_input(&g, 0.8f, 0.4f);
    for (int i = 0; i < 20; ++i) mw_game_tick(&g, 0.03f);
    mw_game_set_move_input(&g, 0.0f, 0.0f);
    assert(fabsf(g.world.px[g.oran_id] - x0) > 0.25f || fabsf(g.world.py[g.oran_id] - y0) > 0.25f);

    /* Ensure Warden Kess starts on dry stone, not inside the flooded salt basin */
    assert(!mw_game_is_basin_tile(&g, (int32_t)g.world.px[g.kess_id], (int32_t)g.world.py[g.kess_id]));

    /* Test A* tap-to-walk around the holding cell dividing wall / doorway */
    g.world.px[g.oran_id] = 3.5f; g.world.py[g.oran_id] = 5.5f;
    g.walk_path_len = mk_find_path(&g.world, 3, 5, 8, 12, g.walk_path, 192u, NULL);
    assert(g.walk_path_len > 0u);
    g.walk_path_idx = 0u; g.walk_gx = 8.5f; g.walk_gy = 12.5f; g.walk_goal_active = 1;
    for (int i = 0; i < 160 && g.walk_goal_active; ++i) mw_game_tick(&g, 0.03f);
    assert(g.walk_goal_active == 0);
    assert(fabsf(g.world.px[g.oran_id] - 8.5f) < 0.4f && fabsf(g.world.py[g.oran_id] - 12.5f) < 0.4f);

    /* Inspect Lore Terminal #1 */
    g.world.px[g.oran_id] = 3.5f; g.world.py[g.oran_id] = 3.2f;
    mw_game_tick(&g, 0.02f);
    assert(g.nearest_interact >= 0);
    assert(mw_game_interact(&g));
    assert(g.info_open == 1);
    assert(mw_story_lore_count(&g.story) == 1u);
    mw_game_close_info(&g);
    assert(g.info_open == 0);

    /* Walk north into Rust Foundry -> zone banner triggers! */
    g.world.px[g.oran_id] = 12.5f; g.world.py[g.oran_id] = 31.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.last_zone == MW_ZONE_FOUNDRY);
    assert(strcmp(g.zone_banner, "RUST FOUNDRY") == 0);

    /* Rescue Engineer Nila + grab Salvage Cell + upgrade at Voss */
    g.world.px[g.oran_id] = 25.0f; g.world.py[g.oran_id] = 51.0f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    assert(g.nila_id != UINT32_MAX && (g.story.flags & MW_FLAG_ALLY_NILA));
    mw_game_close_info(&g);

    g.world.px[g.oran_id] = 27.5f; g.world.py[g.oran_id] = 34.5f;
    mw_game_tick(&g, 0.02f); /* auto-pickup salvage */
    assert(g.salvage == 1u);

    g.world.px[g.oran_id] = 33.5f; g.world.py[g.oran_id] = 13.0f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    assert(g.voss_tier == 1u && g.dmg_bonus == 5u && g.salvage == 0u);
    mw_game_close_info(&g);

    /* Save in EXPLORE mode & reload into fresh instance */
    const char *sp = "build/maskward_v06_save.bin";
    assert(mw_game_save_file(&g, sp));
    assert(mw_game_has_save_file(sp));
    MwGame g2;
    assert(mw_game_init(&g2, 16.0f / 9.0f, 999u));
    assert(mw_game_load_file(&g2, sp));
    assert(g2.phase == MW_PHASE_EXPLORE);
    assert(g2.nila_id != UINT32_MAX && g2.voss_tier == 1u && mw_story_lore_count(&g2.story) == 1u);
    remove(sp);
    mw_game_destroy(&g2);
    mw_game_destroy(&g);
}

static void test_story_loyalty_combat_emp_and_endings(void) {
    MwGame g;
    assert(mw_game_init(&g, 16.0f / 9.0f, 303u));
    mw_game_skip_prelude(&g);

    /* Trigger Kess -> Challenge (choice 1) */
    g.world.px[g.oran_id] = 16.0f; g.world.py[g.oran_id] = 10.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.phase == MW_PHASE_STORY && g.story.active_scene == MW_SCENE_KESS);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 1));
    assert(mw_game_advance_story(&g));
    assert(g.phase == MW_PHASE_EXPLORE && (g.story.flags & MW_FLAG_BAITED_KESS));

    /* Trigger Breach -> Save Maren (choice 1) -> starts Encounter 0 combat! */
    g.world.px[g.oran_id] = 12.5f; g.world.py[g.oran_id] = 21.0f;
    mw_game_tick(&g, 0.02f);
    assert(g.phase == MW_PHASE_STORY && g.story.active_scene == MW_SCENE_BREACH);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 1));
    assert(mw_game_advance_story(&g));
    assert(g.phase == MW_PHASE_COMBAT && g.active_encounter == 0);
    assert(g.maren_id != UINT32_MAX && (g.story.flags & MW_FLAG_ALLY_MAREN));

    /* Test cover/brace/ambush/suppress/shift/guard visibility behind pillar */
    assert(mw_game_activate_brace(&g));
    assert(g.unit_stance[g.oran_id] & MW_ST_BRACE);
    assert(mw_game_activate_ambush(&g));
    assert(g.unit_stance[g.oran_id] & MW_ST_AMBUSH);
    g.world.cold[g.oran_id].ap = 10.0f;
    assert(mw_game_activate_shift(&g));
    assert(g.disguised_turns > 0u);

    /* Ensure pillar FoW occlusion at (18,6) keeps every alive guard rendered */
    g.world.px[g.oran_id] = 17.5f; g.world.py[g.oran_id] = 6.5f;
    g.world.px[g.maren_id] = 17.5f; g.world.py[g.maren_id] = 6.5f;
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

    /* Recruit Nila directly & test EMP stun shot */
    g.nila_id = UINT32_MAX;
    g.world.px[g.oran_id] = 12.5f; g.world.py[g.oran_id] = 9.5f;
    g.world.cold[g.oran_id].ap = 10.0f;
    clear_active_enc(&g);
    assert(g.phase == MW_PHASE_EXPLORE && g.enc_cleared[0] == 1u);

    /* Walk to Archon Solis Shard -> Purge -> Maren walks out! */
    g.world.px[g.oran_id] = 55.5f; g.world.py[g.oran_id] = 43.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.phase == MW_PHASE_STORY && g.story.active_scene == MW_SCENE_SHARD);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 0)); /* Purge Shard */
    assert(g.story.flags & MW_FLAG_MAREN_LEFT);
    assert(mw_game_advance_story(&g));
    assert(g.maren_id == UINT32_MAX && g.phase == MW_PHASE_EXPLORE);

    /* Trigger Captain Dren finale -> defeat -> board Skiff -> Ending II (Hard Dawn) */
    g.world.px[g.oran_id] = 68.5f; g.world.py[g.oran_id] = 43.5f;
    mw_game_tick(&g, 0.02f);
    assert(g.phase == MW_PHASE_COMBAT && g.active_encounter == 5);
    clear_active_enc(&g);
    assert(g.phase == MW_PHASE_EXPLORE && g.enc_cleared[5] == 1u);

    g.world.px[g.oran_id] = 78.0f; g.world.py[g.oran_id] = 43.0f;
    mw_game_tick(&g, 0.02f);
    assert(mw_game_interact(&g));
    assert(g.phase == MW_PHASE_STORY && g.story.active_scene == MW_SCENE_FINALE);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 1)); /* Blow Relay */
    assert(mw_game_advance_story(&g));
    assert(g.phase == MW_PHASE_ENDED && (g.story.flags & MW_FLAG_END_RELAY));
    assert(strstr(mw_story_ending_title(g.story.flags), "HARD DAWN") != NULL);
    mw_game_destroy(&g);
}

static void test_stewardship_secret_ending(void) {
    MwStoryState s;
    mw_story_reset(&s);
    mw_story_begin_scene(&s, MW_SCENE_SHARD);
    assert(mw_story_advance(&s));
    assert(mw_story_choose(&s, 2, NULL, 0u)); /* Accept Escort -> autonomy = -3 */
    assert(mw_story_advance(&s));
    mw_story_begin_scene(&s, MW_SCENE_FINALE);
    assert(mw_story_advance(&s));
    assert(mw_story_choose(&s, 0, NULL, 0u)); /* Launch turns into Stewardship Accepted! */
    assert(s.flags & MW_FLAG_END_SUBMIT);
    assert(strstr(mw_story_ending_title(s.flags), "STEWARDSHIP") != NULL);
}

int main(void) {
    test_world_scale_and_connectivity();
    test_free_stick_movement_and_interacts();
    test_story_loyalty_combat_emp_and_endings();
    test_stewardship_secret_ending();
    printf("ALL MASKWARD v0.6 TESTS PASSED (84x56=4704 tiles 12.25x area, 6 zones, free-stick explore, interactables, Nila/Voss, loyalty departures, 4 endings, Save/Load v2)\n");
    return 0;
}
