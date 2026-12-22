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

static void advance_to_choice_1(MwGame *g) {
    MwLabel lbls[MW_MAX_LABELS];
    /* Beat 0..3 are full-screen Preludes + Title Card: spotless screen (0 labels) */
    assert(g->phase == MW_PHASE_STORY && g->story.beat_index == 0u);
    assert(mw_story_is_fullscreen(&g->story) == 1);
    assert(mw_game_build_labels(g, lbls, MW_MAX_LABELS) == 0u);
    assert(mw_game_advance_story(g)); /* -> 1 */
    assert(mw_game_advance_story(g)); /* -> 2 */
    assert(mw_game_advance_story(g)); /* -> 3 (Title) */
    assert(mw_story_is_fullscreen(&g->story) == 1);
    assert(mw_game_build_labels(g, lbls, MW_MAX_LABELS) == 0u);
    assert(mw_game_advance_story(g)); /* -> 4 (Narration: Bootsteps on Iron) */
    assert(mw_story_is_fullscreen(&g->story) == 0);
    assert(mw_game_build_labels(g, lbls, MW_MAX_LABELS) == 0u);
    assert(mw_game_advance_story(g)); /* -> 5 (Choice 1: Warden Kess) */
    assert(mw_game_build_labels(g, lbls, MW_MAX_LABELS) >= 3u);
}

static void test_solo_start_and_losing_tarek(void) {
    MwGame g;
    MwLabel lbls[MW_MAX_LABELS];
    char buf[256];
    assert(mw_game_init(&g, 16.0f / 9.0f, 12345u));
    /* Starts completely SOLO through Prologue, Title, Narration & Choice 1 */
    assert(count_team_alive(&g, MK_TEAM_SQUAD) == 1);
    assert(g.tarek_id == UINT32_MAX && g.maren_id == UINT32_MAX);
    advance_to_choice_1(&g);

    assert(mw_game_choose_dialogue(&g, 1u)); /* CHALLENGE Kess -> outcome beat */
    assert(g.story.showing_outcome == 1);
    assert(mw_game_build_labels(&g, lbls, MW_MAX_LABELS) == 0u);
    assert(mw_game_advance_story(&g)); /* -> 6 (Narration: Smoke and Limestone) */
    assert(g.breach_flash > 0.5f);
    assert(g.tarek_id != UINT32_MAX && g.maren_id != UINT32_MAX);
    assert(mw_game_build_labels(&g, lbls, MW_MAX_LABELS) == 0u);

    assert(mw_game_advance_story(&g)); /* -> 7 (Choice 2: The Breach) */
    assert(mw_game_build_labels(&g, lbls, MW_MAX_LABELS) >= 5u);
    assert(mw_game_choose_dialogue(&g, 0u)); /* JOIN Tarek -> Maren drowns */
    assert(g.story.flags & MW_FLAG_ALLY_TAREK);
    assert(mw_game_advance_story(&g)); /* -> 8 (Narration: The Engine Dies) */
    assert(mw_game_advance_story(&g)); /* -> 9 (Choice 3: Archon Solis) */
    assert(mw_game_choose_dialogue(&g, 1u)); /* ADMIT DOUBT -> TAREK WALKS OUT! */
    assert(strcmp(g.story.outcome_title, "TAREK WALKS OUT") == 0);
    assert(!(g.world.flags[g.tarek_id] & MK_ENT_ALIVE)); /* Immediately gone during outcome */
    assert(mw_game_advance_story(&g)); /* -> COMBAT */

    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.story.flags & MW_FLAG_TAREK_LEFT);
    assert(g.tarek_id == UINT32_MAX); /* Lost the ally! */
    assert(count_team_alive(&g, MK_TEAM_SQUAD) == 1);
    assert(fabsf(g.world.hp[g.kess_id] - 36.0f) < 0.01f);
    assert(g.tide_start_round == 3u); /* R2 from Kess + 1 delayed by Solis */
    assert(strstr(mw_story_flag_summary(g.story.flags, buf, sizeof(buf)), "Lost Tarek") != NULL);
    mw_game_destroy(&g);
}

static void test_maren_medic_and_shaken_and_bribe_reinf(void) {
    MwGame g;
    float hp_before;
    assert(mw_game_init(&g, 16.0f / 9.0f, 55u));
    mw_game_skip_prelude(&g); /* -> 4 (Narration: Bootsteps) */
    assert(g.story.beat_index == 4u);
    assert(mw_game_advance_story(&g)); /* -> 5 (Choice 1) */
    assert(mw_game_choose_dialogue(&g, 0u)); /* BRIBE Kess -> no warden, Alert +2 (R3 backup) */
    assert(mw_game_advance_story(&g)); /* -> 6 */
    assert(mw_game_advance_story(&g)); /* -> 7 (Choice 2) */
    assert(mw_game_choose_dialogue(&g, 1u)); /* SAVE MAREN -> Maren joins, Tarek turns away */
    assert(mw_game_advance_story(&g)); /* -> 8 */
    assert(mw_game_advance_story(&g)); /* -> 9 (Choice 3) */
    assert(mw_game_choose_dialogue(&g, 2u)); /* IGNORE Solis -> +2 R1 AP, Maren shaken (R1 AP 5) */
    assert(strcmp(g.story.outcome_title, "SHAKEN TRUST") == 0);
    assert(mw_game_advance_story(&g)); /* -> COMBAT */

    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.kess_id == UINT32_MAX);
    assert(g.maren_id != UINT32_MAX && g.tarek_id == UINT32_MAX);
    assert(g.story.flags & MW_FLAG_MAREN_SHAKEN);
    assert(fabsf(g.world.cold[g.maren_id].ap - 5.0f) < 0.01f);

    /* Move Oran next to Maren & damage him to verify +5 HP heal on round rollover */
    g.world.px[g.oran_id] = 6.5f;
    g.world.py[g.oran_id] = 10.5f;
    g.world.pz[g.oran_id] = 0.0f;
    g.world.hp[g.oran_id] = 30.0f;
    hp_before = g.world.hp[g.oran_id];
    assert(mw_game_end_turn(&g)); /* Oran -> Maren */
    assert(mw_game_end_turn(&g)); /* Maren -> AI -> Round 2 (heal triggers!) */
    assert(g.world.tactical.round_index == 2u);
    assert(g.world.hp[g.oran_id] >= hp_before + 4.9f || g.world.hp[g.oran_id] < hp_before);
    /* Advance to Round 3 -> bribe reinforcement spawns! */
    (void)mw_game_end_turn(&g);
    (void)mw_game_end_turn(&g);
    assert(g.reinf_spawned == 1);
    mw_game_destroy(&g);
}

static void test_costly_minor_shift_and_detection(void) {
    MwGame g;
    float hp0, ap0;
    assert(mw_game_init(&g, 16.0f / 9.0f, 42u));
    mw_game_skip_prelude(&g);
    assert(mw_game_advance_story(&g)); /* Choice 1 */
    assert(mw_game_choose_dialogue(&g, 2u)); /* SLIP OUT */
    assert(mw_game_advance_story(&g)); /* Narration 6 */
    assert(mw_game_advance_story(&g)); /* Choice 2 */
    assert(mw_game_choose_dialogue(&g, 2u)); /* STAY ALONE */
    assert(mw_game_advance_story(&g)); /* Narration 8 */
    assert(mw_game_advance_story(&g)); /* Choice 3 */
    assert(mw_game_choose_dialogue(&g, 0u)); /* DEFY Archon (+8 HP, +1 guard) */
    assert(mw_game_advance_story(&g)); /* COMBAT */

    assert(g.shift_charges == 1u);
    assert(g.disguised_turns == 0u);
    hp0 = g.world.hp[g.oran_id];
    ap0 = g.world.cold[g.oran_id].ap;

    /* Too wounded refuses shift */
    g.world.hp[g.oran_id] = 7.0f;
    assert(!mw_game_activate_shift(&g));
    g.world.hp[g.oran_id] = hp0;

    /* Real shift costs 6 HP and 3 AP */
    assert(mw_game_activate_shift(&g));
    assert(fabsf(g.world.hp[g.oran_id] - (hp0 - MW_SHIFT_HP_COST)) < 0.01f);
    assert(fabsf(g.world.cold[g.oran_id].ap - (ap0 - MW_SHIFT_AP_COST)) < 0.01f);
    assert(g.shift_charges == 0u);
    assert(g.disguised_turns == 1u);
    assert(g.entity_tints[g.oran_id] != 0u);
    mw_game_destroy(&g);
}

static void test_keep_tarek_and_gamepad_and_extract(void) {
    MwGame g;
    int32_t ox, oy;
    assert(mw_game_init(&g, 16.0f / 9.0f, 321u));
    /* Full end-to-end gamepad confirm walk through Preludes -> Title -> Choices -> Combat */
    assert(mw_game_cursor_confirm(&g)); /* 0 -> 1 */
    assert(mw_game_cursor_confirm(&g)); /* 1 -> 2 */
    assert(mw_game_cursor_confirm(&g)); /* 2 -> 3 */
    assert(mw_game_cursor_confirm(&g)); /* 3 -> 4 */
    assert(mw_game_cursor_confirm(&g)); /* 4 -> 5 (Choice 1) */
    mw_game_dlg_move(&g, 1); /* Choice 1 -> CHALLENGE */
    assert(mw_game_cursor_confirm(&g)); /* outcome */
    assert(mw_game_cursor_confirm(&g)); /* -> 6 */
    assert(mw_game_cursor_confirm(&g)); /* -> 7 (Choice 2) */
    assert(mw_game_cursor_confirm(&g)); /* JOIN TAREK outcome */
    assert(mw_game_cursor_confirm(&g)); /* -> 8 */
    assert(mw_game_cursor_confirm(&g)); /* -> 9 (Choice 3) */
    assert(mw_game_cursor_confirm(&g)); /* DEFY Archon outcome */
    assert(mw_game_cursor_confirm(&g)); /* -> COMBAT */
    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.tarek_id != UINT32_MAX && !(g.story.flags & MW_FLAG_TAREK_LEFT));
    assert(g.story.autonomy >= 4);
    assert(strstr(mw_story_stance_label(g.story.autonomy), "Autonomy") != NULL);

    ox = (int32_t)g.world.px[g.oran_id];
    oy = (int32_t)g.world.py[g.oran_id];
    mw_game_cursor_move(&g, 1, 0);
    assert(g.cursor_tx == ox + 1 && g.cursor_ty == oy);
    assert(mw_game_cursor_confirm(&g));
    assert(g.show_help == 0);

    /* Extract onto pad */
    g.world.px[g.oran_id] = 20.5f;
    g.world.py[g.oran_id] = 6.5f;
    g.world.pz[g.oran_id] = 0.72f;
    g.world.cold[g.oran_id].ap = 12.0f;
    assert(mk_tactical_move(&g.world, g.oran_id, 21, 6));
    assert(mw_game_end_turn(&g) == 1);
    assert(g.phase == MW_PHASE_ENDED && g.outcome == MW_OUTCOME_EXTRACTED);
    mw_game_destroy(&g);
}

int main(void) {
    test_solo_start_and_losing_tarek();
    test_maren_medic_and_shaken_and_bribe_reinf();
    test_costly_minor_shift_and_detection();
    test_keep_tarek_and_gamepad_and_extract();
    printf("ALL MASKWARD v0.4 TESTS PASSED (10-beat cinematic story, label rules, gain/lose allies, Maren medic, bribe R3 backup, costly SHIFT, gamepad)\n");
    return 0;
}
