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
    MwLabel lbls[MW_MAX_LABELS];
    char buf[256];
    int32_t path[256];
    float cost = 0.0f;
    uint32_t steps, ln;

    assert(mw_game_init(&g, 16.0f / 9.0f, 12345u));
    assert(g.phase == MW_PHASE_INTRO);
    ln = mw_game_build_labels(&g, lbls, MW_MAX_LABELS);
    assert(ln >= 4u); /* ESCAPE PAD + ORAN + TAREK + KESS/guards */
    assert(mw_game_begin_story(&g));
    assert(g.phase == MW_PHASE_DIALOGUE);
    assert(mw_story_get_node(0u) != NULL);

    /* Branch A: Deceive + Ally (Tarek) + Covenant Oath (+10 HP) */
    assert(mw_game_choose_dialogue(&g, 0u)); /* KESS_RATTLED (-1 enemy) */
    assert(g.phase == MW_PHASE_DIALOGUE);
    assert(strlen(g.last_consequence) > 10u);
    assert(mw_game_choose_dialogue(&g, 0u)); /* TAREK_FREED (+1 ally) */
    assert(g.phase == MW_PHASE_DIALOGUE);
    assert(mw_game_choose_dialogue(&g, 0u)); /* DEFIANT_OATH (+10 max HP) */
    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.show_help == 1);
    assert(g.tarek_id != UINT32_MAX);
    assert(count_team_alive(&g, MK_TEAM_SQUAD) == 2);
    assert(count_team_alive(&g, MK_TEAM_ENEMY) == 4);
    assert(fabsf(g.world.cold[g.oran_id].max_hp - 62.0f) < 0.01f);
    assert(g.story.covenant_trust == 3);
    assert(strlen(mw_story_flag_summary(g.story.flags, buf, sizeof(buf))) > 0u);

    steps = mk_find_path(&g.world, (int32_t)g.world.px[g.oran_id], (int32_t)g.world.py[g.oran_id],
                         21, 6, path, 128u, &cost);
    assert(steps > 0u && cost > 0.0f);

    /* Branch B: Taunt + Steal Key (Disguised) + Stall (+1 Shift) */
    mw_game_reset(&g, 99u);
    assert(g.phase == MW_PHASE_INTRO);
    assert(mw_game_begin_story(&g));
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

    /* Branch C: Sneak (dry start +2 R1 AP) + Save Clerk (-1 guard) + Run Solo (+2 max AP) */
    mw_game_reset(&g, 777u);
    assert(mw_game_begin_story(&g));
    assert(mw_game_choose_dialogue(&g, 2u)); /* BOLT_LOOSE */
    assert(mw_game_choose_dialogue(&g, 2u)); /* CLERK_SPARED */
    assert(mw_game_choose_dialogue(&g, 1u)); /* FREE_AGENT */
    assert(g.phase == MW_PHASE_COMBAT);
    assert(count_team_alive(&g, MK_TEAM_ENEMY) == 4);
    assert(fabsf(g.world.pz[g.oran_id]) < 0.01f);
    assert(fabsf(g.world.cold[g.oran_id].max_ap - 12.0f) < 0.01f);
    assert(fabsf(g.world.cold[g.oran_id].ap - 14.0f) < 0.01f);

    mw_game_destroy(&g);
}

static void test_mimic_disguise_and_tide(void) {
    MwGame g;
    float hp0;
    assert(mw_game_init(&g, 16.0f / 9.0f, 42u));
    assert(mw_game_begin_story(&g));
    assert(mw_game_choose_dialogue(&g, 0u));
    assert(mw_game_choose_dialogue(&g, 1u)); /* CIPHER_TAKEN */
    assert(mw_game_choose_dialogue(&g, 2u)); /* STALLED_LYRA */
    assert(g.disguised_turns == 1u);
    assert(mw_game_is_basin_tile((int32_t)g.world.px[g.oran_id], (int32_t)g.world.py[g.oran_id]));

    hp0 = g.world.hp[g.oran_id];
    assert(mw_game_end_turn(&g));
    assert(g.world.tactical.round_index == 2u);
    assert(fabsf(g.world.hp[g.oran_id] - hp0) < 0.01f);
    assert(g.disguised_turns == 0u);

    assert(mw_game_activate_shift(&g));
    assert(g.disguised_turns == 1u);
    assert(g.shift_charges == 1u);
    assert(g.entity_tints[g.oran_id] != 0u);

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
    assert(mw_game_begin_story(&g));
    assert(mw_game_choose_dialogue(&g, 2u));
    assert(mw_game_choose_dialogue(&g, 1u));
    assert(mw_game_choose_dialogue(&g, 1u));
    assert(g.phase == MW_PHASE_COMBAT);

    n = mw_game_build_overlay(&g, ov, 128u);
    assert(n >= 3u);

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
    assert(g.phase == MW_PHASE_INTRO);
    assert(mw_game_cursor_confirm(&g)); /* A on intro -> dialogue */
    assert(g.phase == MW_PHASE_DIALOGUE && g.dlg_cursor == 0u);
    mw_game_dlg_move(&g, -1); /* wrap 0 -> 2 */
    assert(g.dlg_cursor == 2u);
    assert(mw_game_cursor_confirm(&g));
    mw_game_dlg_move(&g, 1); /* 0 -> 1 */
    assert(g.dlg_cursor == 1u);
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.show_help == 1);

    ox = (int32_t)g.world.px[g.oran_id];
    oy = (int32_t)g.world.py[g.oran_id];
    mw_game_cursor_move(&g, 1, 0);
    assert(g.cursor_active == 1);
    assert(g.cursor_tx == ox + 1 && g.cursor_ty == oy);
    assert(mw_game_cursor_confirm(&g));
    assert((int32_t)g.world.px[g.oran_id] == ox + 1);
    assert(g.show_help == 0); /* auto-dismissed after first move */

    mw_game_toggle_help(&g);
    assert(g.show_help == 1);

    mw_game_cursor_next_enemy(&g);
    assert(g.selected_enemy != UINT32_MAX);
    mw_game_cursor_cancel(&g);
    assert(g.selected_enemy == UINT32_MAX);
    assert(g.cursor_tx == (int32_t)g.world.px[g.oran_id]);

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
    printf("ALL MASKWARD TESTS PASSED (intro, labels, help toggle, dialogue branches, Mimic Shift, tide, gamepad)\n");
    return 0;
}
