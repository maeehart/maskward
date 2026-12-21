#include "maskward.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int count_team_alive(const MwGame *g, uint8_t team) {
    int n = 0;
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if (g->world.team[i] == team && (g->world.flags[i] & MK_ENT_ALIVE)) n++;
    }
    return n;
}

static void test_story_branches_and_connectivity(void) {
    MwGame g;
    char buf[256];
    int32_t path[256];
    float cost = 0.0f;
    uint32_t steps;

    assert(mw_game_init(&g, 16.0f / 9.0f, 12345u));
    assert(g.phase == MW_PHASE_DIALOGUE);
    assert(mw_story_get_node(0u) != NULL);

    /* Branch A: Deceive + Ally (Tarek) + Covenant Oath (+10 HP) */
    assert(mw_game_choose_dialogue(&g, 0u)); /* KESS_RATTLED (-1 enemy) */
    assert(g.phase == MW_PHASE_DIALOGUE);
    assert(mw_game_choose_dialogue(&g, 0u)); /* TAREK_FREED (+1 ally) */
    assert(g.phase == MW_PHASE_DIALOGUE);
    assert(mw_game_choose_dialogue(&g, 0u)); /* DEFIANT_OATH (+10 max HP) */
    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.tarek_id != UINT32_MAX);
    assert(count_team_alive(&g, MK_TEAM_SQUAD) == 2);
    assert(count_team_alive(&g, MK_TEAM_ENEMY) == 4); /* 5 base - 1 rattled */
    assert(fabsf(g.world.cold[g.oran_id].max_hp - 62.0f) < 0.01f);
    assert(g.story.covenant_trust == 3);
    assert(strlen(mw_story_flag_summary(g.story.flags, buf, sizeof(buf))) > 0u);

    /* Verify A* path from Oran start (4,7) to Extraction Pad (21,6) exists! */
    steps = mk_find_path(&g.world, (int32_t)g.world.px[g.oran_id], (int32_t)g.world.py[g.oran_id],
                         21, 6, path, 128u, &cost);
    assert(steps > 0u && cost > 0.0f);

    /* Verify Branch B: Defy + Pragmatic (Cipher/Disguise) + Stall (+1 Shift) */
    mw_game_reset(&g, 99u);
    assert(mw_game_choose_dialogue(&g, 1u)); /* KESS_ENRAGED */
    assert(mw_game_choose_dialogue(&g, 1u)); /* CIPHER_TAKEN */
    assert(mw_game_choose_dialogue(&g, 2u)); /* STALLED_LYRA */
    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.tarek_id == UINT32_MAX);
    assert(count_team_alive(&g, MK_TEAM_SQUAD) == 1);
    assert(count_team_alive(&g, MK_TEAM_ENEMY) == 5);
    assert(fabsf(g.world.hp[g.kess_id] - 38.0f) < 0.01f);
    assert(g.disguised_turns == 1u);
    assert(g.shift_charges == 2u);

    /* Verify Branch C: Observe (dry spawn +2 R1 AP) + Mercy (-1 guard) + Drifter (+2 max AP) */
    mw_game_reset(&g, 777u);
    assert(mw_game_choose_dialogue(&g, 2u)); /* BOLT_LOOSE */
    assert(mw_game_choose_dialogue(&g, 2u)); /* CLERK_SPARED */
    assert(mw_game_choose_dialogue(&g, 1u)); /* FREE_AGENT */
    assert(g.phase == MW_PHASE_COMBAT);
    assert(count_team_alive(&g, MK_TEAM_ENEMY) == 4);
    assert(fabsf(g.world.pz[g.oran_id]) < 0.01f); /* Dry limestone walkway */
    assert(fabsf(g.world.cold[g.oran_id].max_ap - 12.0f) < 0.01f);
    assert(fabsf(g.world.cold[g.oran_id].ap - 14.0f) < 0.01f);

    mw_game_destroy(&g);
}

static void test_mimic_disguise_and_tide(void) {
    MwGame g;
    float hp0;
    assert(mw_game_init(&g, 16.0f / 9.0f, 42u));
    /* CIPHER_TAKEN starts Oran disguised in the flooded west pit with no Tarek */
    assert(mw_game_choose_dialogue(&g, 0u));
    assert(mw_game_choose_dialogue(&g, 1u)); /* CIPHER_TAKEN */
    assert(mw_game_choose_dialogue(&g, 2u)); /* STALLED_LYRA (+1 charge) */
    assert(g.disguised_turns == 1u);
    assert(mw_game_is_basin_tile((int32_t)g.world.px[g.oran_id], (int32_t)g.world.py[g.oran_id]));

    hp0 = g.world.hp[g.oran_id];
    /* Ending turn while disguised far from enemies keeps Oran unharmed! */
    assert(mw_game_end_turn(&g));
    assert(g.world.tactical.round_index == 2u);
    assert(fabsf(g.world.hp[g.oran_id] - hp0) < 0.01f);
    assert(g.disguised_turns == 0u);

    /* Re-activate Shift manually */
    assert(mw_game_activate_shift(&g));
    assert(g.disguised_turns == 1u);
    assert(g.shift_charges == 1u);
    assert(g.entity_tints[g.oran_id] != 0u);

    /* Advance to Round 4 while keeping Oran in the flooded basin -> tide surge triggers (-4 HP)! */
    assert(mw_game_end_turn(&g)); /* R2 -> R3 */
    assert(mw_game_activate_shift(&g));
    assert(mw_game_end_turn(&g)); /* R3 -> R4 */
    assert(g.world.tactical.round_index == 4u);
    assert(g.tide_level >= 1u);
    assert(g.world.hp[g.oran_id] <= hp0 - 4.0f + 0.01f);
    assert(g.tile_colors_dirty == 1);

    mw_game_destroy(&g);
}

static void test_extraction_victory_and_overlay(void) {
    MwGame g;
    MK_Instance ov[128];
    uint32_t n;
    assert(mw_game_init(&g, 16.0f / 9.0f, 7u));
    assert(mw_game_choose_dialogue(&g, 2u));
    assert(mw_game_choose_dialogue(&g, 1u));
    assert(mw_game_choose_dialogue(&g, 1u));
    assert(g.phase == MW_PHASE_COMBAT);

    n = mw_game_build_overlay(&g, ov, 128u);
    assert(n >= 3u); /* 2 extraction beacons + active unit (+ disguised ring) */

    /* Move Oran onto extraction pad tile (21, 6) and confirm MW_OUTCOME_EXTRACTED */
    g.world.px[g.oran_id] = 20.5f;
    g.world.py[g.oran_id] = 6.5f;
    g.world.pz[g.oran_id] = 0.72f;
    g.world.cold[g.oran_id].ap = 12.0f;
    assert(mk_tactical_move(&g.world, g.oran_id, 21, 6));
    assert(mw_game_is_extraction_tile(21, 6) == 1);
    assert(mw_game_end_turn(&g) == 1);
    assert(g.phase == MW_PHASE_ENDED);
    assert(g.outcome == MW_OUTCOME_EXTRACTED);

    mw_game_destroy(&g);
}

static void test_gamepad_controls(void) {
    MwGame g;
    int32_t ox, oy;
    assert(mw_game_init(&g, 16.0f / 9.0f, 321u));
    assert(g.phase == MW_PHASE_DIALOGUE && g.dlg_cursor == 0u);
    mw_game_dlg_move(&g, -1); /* wrap 0 -> 2 (OBSERVE) */
    assert(g.dlg_cursor == 2u);
    assert(mw_game_cursor_confirm(&g)); /* Node 1 -> BOLT_LOOSE */
    mw_game_dlg_move(&g, 1); /* 0 -> 1 (CIPHER_TAKEN) */
    assert(g.dlg_cursor == 1u);
    assert(mw_game_cursor_confirm(&g)); /* Node 2 -> CIPHER_TAKEN */
    assert(mw_game_cursor_confirm(&g)); /* Node 3 -> DEFIANT_OATH */
    assert(g.phase == MW_PHASE_COMBAT);

    ox = (int32_t)g.world.px[g.oran_id];
    oy = (int32_t)g.world.py[g.oran_id];
    mw_game_cursor_move(&g, 1, 0); /* step East along screen right (+X) */
    assert(g.cursor_active == 1);
    assert(g.cursor_tx == ox + 1 && g.cursor_ty == oy);
    assert(mw_game_cursor_confirm(&g)); /* move to previewed tile */
    assert((int32_t)g.world.px[g.oran_id] == ox + 1);

    /* Cycle enemy target & cancel back to active unit */
    mw_game_cursor_next_enemy(&g);
    assert(g.selected_enemy != UINT32_MAX);
    mw_game_cursor_cancel(&g);
    assert(g.selected_enemy == UINT32_MAX);
    assert(g.cursor_tx == (int32_t)g.world.px[g.oran_id]);

    /* Verify reticle appears in overlay */
    {
        MK_Instance ov[128];
        uint32_t n = mw_game_build_overlay(&g, ov, 128u);
        int found = 0;
        for (uint32_t i = 0u; i < n; ++i) {
            if (ov[i].entity_id == 0xFFFF0090u) found = 1;
        }
        assert(found == 1);
    }

    mw_game_destroy(&g);
}

int main(void) {
    test_story_branches_and_connectivity();
    test_mimic_disguise_and_tide();
    test_extraction_victory_and_overlay();
    test_gamepad_controls();
    printf("ALL MASKWARD TESTS PASSED (dialogue branches, A* extraction path, Mimic Shift, rising tide, overlay, gamepad)\n");
    return 0;
}
