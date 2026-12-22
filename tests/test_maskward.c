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

static void wait_ai(MwGame *g) {
    int guard = 0;
    while (mw_game_is_animating(g) && guard++ < 400) {
        mw_game_tick(g, 0.04f);
    }
    assert(!mw_game_is_animating(g));
}

static void advance_to_choice_1(MwGame *g) {
    MwLabel lbls[MW_MAX_LABELS];
    assert(g->phase == MW_PHASE_STORY && g->story.beat_index == 0u);
    assert(mw_story_is_fullscreen(&g->story) == 1);
    assert(mw_game_build_labels(g, lbls, MW_MAX_LABELS) == 0u);
    assert(mw_game_advance_story(g));
    assert(mw_game_advance_story(g));
    assert(mw_game_advance_story(g));
    assert(mw_story_is_fullscreen(&g->story) == 1);
    assert(mw_game_build_labels(g, lbls, MW_MAX_LABELS) == 0u);
    assert(mw_game_advance_story(g));
    assert(mw_story_is_fullscreen(&g->story) == 0);
    assert(mw_game_build_labels(g, lbls, MW_MAX_LABELS) == 0u);
    assert(mw_game_advance_story(g));
    assert(mw_game_build_labels(g, lbls, MW_MAX_LABELS) >= 3u);
}

static void test_solo_start_and_losing_tarek(void) {
    MwGame g;
    MwLabel lbls[MW_MAX_LABELS];
    char buf[256];
    int saw_breach_snd = 0, s;
    assert(mw_game_init(&g, 16.0f / 9.0f, 12345u));
    assert(count_team_alive(&g, MK_TEAM_SQUAD) == 1);
    assert(g.tarek_id == UINT32_MAX && g.maren_id == UINT32_MAX);
    advance_to_choice_1(&g);

    assert(mw_game_choose_dialogue(&g, 1u));
    assert(g.story.showing_outcome == 1);
    assert(mw_game_build_labels(&g, lbls, MW_MAX_LABELS) == 0u);
    assert(mw_game_advance_story(&g)); /* Breach narration */
    assert(g.breach_flash > 0.5f);
    while ((s = mw_game_pop_sound(&g)) != MW_SND_NONE) {
        if (s == MW_SND_BREACH) saw_breach_snd = 1;
    }
    assert(saw_breach_snd == 1);
    assert(g.tarek_id != UINT32_MAX && g.maren_id != UINT32_MAX);
    assert(mw_game_build_labels(&g, lbls, MW_MAX_LABELS) == 0u);

    assert(mw_game_advance_story(&g));
    assert(mw_game_build_labels(&g, lbls, MW_MAX_LABELS) >= 5u);
    assert(mw_game_choose_dialogue(&g, 0u));
    assert(g.story.flags & MW_FLAG_ALLY_TAREK);
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 1u));
    assert(strcmp(g.story.outcome_title, "TAREK WALKS OUT") == 0);
    assert(!(g.world.flags[g.tarek_id] & MK_ENT_ALIVE));
    assert(mw_game_advance_story(&g));

    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.story.flags & MW_FLAG_TAREK_LEFT);
    assert(g.tarek_id == UINT32_MAX);
    assert(count_team_alive(&g, MK_TEAM_SQUAD) == 1);
    assert(fabsf(g.world.hp[g.kess_id] - 36.0f) < 0.01f);
    assert(g.tide_start_round == 3u);
    assert(strstr(mw_story_flag_summary(g.story.flags, buf, sizeof(buf)), "Lost Tarek") != NULL);
    mw_game_destroy(&g);
}

static void test_maren_medic_and_shaken_and_bribe_reinf(void) {
    MwGame g;
    float hp_before;
    assert(mw_game_init(&g, 16.0f / 9.0f, 55u));
    mw_game_skip_prelude(&g);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 0u));
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 1u));
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 2u));
    assert(strcmp(g.story.outcome_title, "SHAKEN TRUST") == 0);
    assert(mw_game_advance_story(&g));

    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.kess_id == UINT32_MAX);
    assert(g.maren_id != UINT32_MAX && g.tarek_id == UINT32_MAX);
    assert(g.story.flags & MW_FLAG_MAREN_SHAKEN);
    assert(fabsf(g.world.cold[g.maren_id].ap - 5.0f) < 0.01f);

    /* Manual Med-Patch works for Maren/Oran */
    g.world.px[g.oran_id] = 6.5f;
    g.world.py[g.oran_id] = 10.5f;
    g.world.pz[g.oran_id] = 0.0f;
    g.world.hp[g.oran_id] = 35.0f;
    assert(mw_game_activate_med(&g));
    assert(fabsf(g.world.hp[g.oran_id] - 45.0f) < 0.01f);

    /* Advance to Round 2 (passive +5 HP heal triggers!) and brace so Oran reaches R3 */
    g.world.hp[g.oran_id] = 40.0f;
    hp_before = g.world.hp[g.oran_id];
    assert(mw_game_activate_brace(&g));
    assert(mw_game_end_turn(&g)); /* Oran -> Maren */
    assert(mw_game_end_turn(&g)); /* Maren -> AI (animated queue!) */
    wait_ai(&g);
    assert(g.phase == MW_PHASE_COMBAT && g.world.tactical.round_index == 2u);
    assert(g.world.hp[g.oran_id] >= hp_before + 4.9f || g.world.hp[g.oran_id] < hp_before);

    /* Advance to Round 3 -> bribe reinforcement spawns! */
    g.world.hp[g.oran_id] = 52.0f;
    assert(mw_game_end_turn(&g));
    assert(mw_game_end_turn(&g));
    wait_ai(&g);
    assert(g.reinf_spawned == 1);
    mw_game_destroy(&g);
}

static void test_costly_minor_shift_and_detection(void) {
    MwGame g;
    float hp0, ap0;
    assert(mw_game_init(&g, 16.0f / 9.0f, 42u));
    mw_game_skip_prelude(&g);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 2u));
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 2u));
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 0u));
    assert(mw_game_advance_story(&g));

    assert(g.shift_charges == 1u);
    hp0 = g.world.hp[g.oran_id];
    ap0 = g.world.cold[g.oran_id].ap;

    g.world.hp[g.oran_id] = 7.0f;
    assert(!mw_game_activate_shift(&g));
    g.world.hp[g.oran_id] = hp0;

    assert(mw_game_activate_shift(&g));
    assert(fabsf(g.world.hp[g.oran_id] - (hp0 - MW_SHIFT_HP_COST)) < 0.01f);
    assert(fabsf(g.world.cold[g.oran_id].ap - (ap0 - MW_SHIFT_AP_COST)) < 0.01f);
    assert(g.shift_charges == 0u);
    assert(g.disguised_turns == 1u);
    mw_game_destroy(&g);
}

static void test_attack_modes_brace_ambush_vfx_and_save(void) {
    MwGame g, g2;
    MwShotInfo snap_si, aim_si, sup_si, br_si;
    MwPopupScreen pops[MW_MAX_POPUPS];
    MK_Instance ov[128];
    const char *save_path = "build/maskward_test_save.bin";
    uint32_t kess;
    int saw_shot_snd = 0, saw_tracer = 0, s;

    assert(mw_game_init(&g, 16.0f / 9.0f, 777u));
    mw_game_skip_prelude(&g);
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 1u)); /* CHALLENGE Kess -> exposed at (9,7) */
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 2u)); /* STAY ALONE */
    assert(mw_game_advance_story(&g));
    assert(mw_game_advance_story(&g));
    assert(mw_game_choose_dialogue(&g, 0u)); /* DEFY */
    assert(mw_game_advance_story(&g));

    kess = g.kess_id;
    assert(kess != UINT32_MAX);
    assert(mw_game_calc_shot(&g, g.oran_id, kess, MW_ATK_SNAP, &snap_si));
    assert(mw_game_calc_shot(&g, g.oran_id, kess, MW_ATK_AIMED, &aim_si));
    assert(mw_game_calc_shot(&g, g.oran_id, kess, MW_ATK_SUPPRESS, &sup_si));
    assert(aim_si.hit_chance > snap_si.hit_chance);
    assert(aim_si.dmg > snap_si.dmg);
    assert(sup_si.dmg < snap_si.dmg);

    /* Brace lowers enemy hit chance and removes crit */
    assert(mw_game_activate_brace(&g));
    assert(g.unit_stance[g.oran_id] & MW_ST_BRACE);
    assert(mw_game_calc_shot(&g, kess, g.oran_id, MW_ATK_AIMED, &br_si));
    assert(br_si.target_braced == 1 && br_si.crit_chance < 0.001f);

    /* Suppressing shot fires 3-round tracer burst, spawns popup + sound + lights, and pins Kess */
    g.world.cold[g.oran_id].ap = 12.0f;
    while (mw_game_pop_sound(&g) != MW_SND_NONE) {}
    mw_game_set_attack_mode(&g, MW_ATK_SUPPRESS);
    g.cursor_active = 1;
    g.cursor_tx = (int32_t)g.world.px[kess];
    g.cursor_ty = (int32_t)g.world.py[kess];
    assert(mw_game_cursor_confirm(&g) != 0);
    assert(g.unit_stance[kess] & MW_ST_SUPPRESS);
    while ((s = mw_game_pop_sound(&g)) != MW_SND_NONE) {
        if (s == MW_SND_SUPPRESS) saw_shot_snd = 1;
    }
    assert(saw_shot_snd == 1);
    mw_game_tick(&g, 0.03f);
    assert(g.world.light_count > g.world.static_light_count);
    assert(mw_game_build_popups(&g, pops, MW_MAX_POPUPS) >= 1u);
    {
        MwBeamScreen beams[16];
        if (mw_game_build_beams(&g, beams, 16u) >= 1u) saw_tracer = 1;
        (void)ov;
    }
    assert(saw_tracer == 1);

    /* Save -> verify integrity -> load into fresh MwGame */
    assert(mw_game_activate_ambush(&g));
    assert(g.unit_stance[g.oran_id] & MW_ST_AMBUSH);
    assert(mw_game_save_file(&g, save_path));
    assert(mw_game_has_save_file(save_path));

    assert(mw_game_init(&g2, 16.0f / 9.0f, 99u));
    assert(mw_game_load_file(&g2, save_path));
    assert(g2.phase == MW_PHASE_COMBAT);
    assert(g2.story.flags == g.story.flags);
    assert(g2.unit_stance[g2.oran_id] & MW_ST_AMBUSH);
    assert(g2.unit_stance[g2.kess_id] & MW_ST_SUPPRESS);
    assert(fabsf(g2.world.hp[g2.kess_id] - g.world.hp[g.kess_id]) < 0.01f);

    /* Corrupt a byte and verify checksum rejects it cleanly */
    {
        FILE *fp = fopen(save_path, "r+b");
        assert(fp != NULL);
        fseek(fp, 48, SEEK_SET);
        fputc(0xFF, fp);
        fclose(fp);
        assert(!mw_game_has_save_file(save_path));
        remove(save_path);
    }

    /* End turn with Ambush armed; verify AI queue completes cleanly */
    assert(mw_game_end_turn(&g));
    wait_ai(&g);
    assert(g.world.tactical.round_index == 2u);

    mw_game_destroy(&g2);
    mw_game_destroy(&g);
}

static void test_keep_tarek_and_gamepad_and_extract(void) {
    MwGame g;
    int32_t ox, oy;
    assert(mw_game_init(&g, 16.0f / 9.0f, 321u));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    mw_game_dlg_move(&g, 1);
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(mw_game_cursor_confirm(&g));
    assert(g.phase == MW_PHASE_COMBAT);
    assert(g.tarek_id != UINT32_MAX && !(g.story.flags & MW_FLAG_TAREK_LEFT));
    assert(g.story.autonomy >= 4);

    ox = (int32_t)g.world.px[g.oran_id];
    oy = (int32_t)g.world.py[g.oran_id];
    mw_game_cursor_move(&g, 1, 0);
    assert(g.cursor_tx == ox + 1 && g.cursor_ty == oy);
    assert(mw_game_cursor_confirm(&g));
    assert(g.show_help == 0);

    g.world.px[g.oran_id] = 20.5f;
    g.world.py[g.oran_id] = 6.5f;
    g.world.pz[g.oran_id] = 0.72f;
    g.world.cold[g.oran_id].ap = 12.0f;
    assert(mk_tactical_move(&g.world, g.oran_id, 21, 6));
    assert(mw_game_end_turn(&g) == 1);
    assert(g.phase == MW_PHASE_ENDED && g.outcome == MW_OUTCOME_EXTRACTED);
    mw_game_destroy(&g);
}

static void test_guards_stay_visible_behind_pillar(void) {
    MwGame g;
    uint32_t alive_en = 0u, inst_en = 0u;
    assert(mw_game_init(&g, 16.0f / 9.0f, 555u));
    while (g.phase == MW_PHASE_STORY) {
        assert(mw_game_cursor_confirm(&g));
    }
    assert(g.phase == MW_PHASE_COMBAT);

    /* Park Oran directly behind high-cover pillar (11,6) and verify (13,6) leaves FoW visible_bits */
    g.world.px[g.oran_id] = 10.5f;
    g.world.py[g.oran_id] = 6.5f;
    g.world.pz[g.oran_id] = 0.0f;
    if (g.tarek_id != UINT32_MAX) {
        g.world.px[g.tarek_id] = 10.5f;
        g.world.py[g.tarek_id] = 6.5f;
    }
    for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
        if ((g.world.flags[i] & MK_ENT_ALIVE) && g.world.team[i] == MK_TEAM_ENEMY) {
            g.world.px[i] = 13.5f;
            g.world.py[i] = 6.5f;
            break;
        }
    }
    g.world.cam.target[0] = 12.5f;
    g.world.cam.target[1] = 7.5f;
    g.world.cam.target[2] = 0.0f;
    g.world.cam.distance = 28.0f;
    mw_game_tick(&g, 0.016f);

    /* Confirm pillar really blocks FoW to guard at (13,6) while step_world keeps it rendered */
    assert(!mk_bitset_test(g.world.visible_bits, 6u * MW_MAP_W + 13u));
    for (uint32_t i = 0u; i < g.world.entity_count; ++i) {
        if ((g.world.flags[i] & MK_ENT_ALIVE) && g.world.team[i] == MK_TEAM_ENEMY) {
            ++alive_en;
            assert(g.world.flags[i] & MK_ENT_VISIBLE);
            int found = 0;
            for (uint32_t k = 0u; k < g.world.instance_count; ++k) {
                if (g.world.instances[k].entity_id == i) { found = 1; break; }
            }
            if (found) ++inst_en;
        }
    }
    assert(alive_en > 0u && inst_en == alive_en);
    mw_game_destroy(&g);
}

int main(void) {
    test_solo_start_and_losing_tarek();
    test_maren_medic_and_shaken_and_bribe_reinf();
    test_costly_minor_shift_and_detection();
    test_attack_modes_brace_ambush_vfx_and_save();
    test_keep_tarek_and_gamepad_and_extract();
    test_guards_stay_visible_behind_pillar();
    printf("ALL MASKWARD v0.5 TESTS PASSED (attack modes, cover/brace, ambush, VFX/lights/popups, sound queue, sequenced AI, Save/Load, guard visibility)\n");
    return 0;
}
