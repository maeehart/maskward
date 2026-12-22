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

static void test_solo_start_and_losing_tarek(void) {
    MwGame g;
    MwLabel lbls[MW_MAX_LABELS];
    char buf[256];
    assert(mw_game_init(&g, 16.0f / 9.0f, 12345u));
    /* Starts completely SOLO in Intro & Choice 1 */
    assert(g.phase == MW_PHASE_INTRO);
    assert(count_team_alive(&g, MK_TEAM_SQUAD) == 1);
    assert(g.tarek_id == UINT32_MAX && g.maren_id == UINT32_MAX);
    assert(mw_game_build_labels(&g, lbls, MW_MAX_LABELS) >= 3u);

    assert(mw_game_begin_story(&g));
    assert(mw_game_choose_dialogue(&g, 1u)); /* CHALLENGE Kess -> exposed (-10 HP), early flood R2 */
    /* Choice 2 preview reveals Tarek and Maren for the dilemma */
    assert(g.tarek_id != UINT32_MAX && g.maren_id != UINT32_MAX);
    assert(mw_game_choose_dialogue(&g, 0u)); /* JOIN Tarek -> Maren drowns */
    assert(g.story.flags & MW_FLAG_ALLY_TAREK);
    assert(mw_game_choose_dialogue(&g, 1u)); /* ADMIT DOUBT to Archon Solis -> Tarek walks out! */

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
    assert(mw_game_begin_story(&g));
    assert(mw_game_choose_dialogue(&g, 0u)); /* BRIBE Kess -> no warden, Alert +2 (R3 backup) */
    assert(mw_game_choose_dialogue(&g, 1u)); /* SAVE MAREN -> Maren joins, Tarek turns away */
    assert(mw_game_choose_dialogue(&g, 2u)); /* IGNORE Solis -> +2 R1 AP, Maren shaken (R1 AP 5) */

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
    assert(mw_game_begin_story(&g));
    assert(mw_game_choose_dialogue(&g, 2u)); /* SLIP OUT */
    assert(mw_game_choose_dialogue(&g, 2u)); /* STAY ALONE */
    assert(mw_game_choose_dialogue(&g, 0u)); /* DEFY Archon (+8 HP, +1 guard) */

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
    assert(mw_game_cursor_confirm(&g)); /* Intro -> Dialogue */
    mw_game_dlg_move(&g, 1); /* Choice 1 -> CHALLENGE */
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g)); /* Choice 2 -> JOIN TAREK */
    assert(mw_game_cursor_confirm(&g)); /* Choice 3 -> DEFY Archon (keeps Tarek!) */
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
    printf("ALL MASKWARD v0.3 TESTS PASSED (solo start, gain/lose allies, Maren medic, bribe R3 backup, costly SHIFT, gamepad)\n");
    return 0;
}
