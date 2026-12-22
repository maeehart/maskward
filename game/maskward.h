#ifndef MASKWARD_H
#define MASKWARD_H

#include "monokernel.h"
#include "story.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MW_MAP_W         24u
#define MW_MAP_H         16u
#define MW_MAX_ENTITIES  64u
#define MW_MAX_INST      256u
#define MW_MAX_LABELS    16u
#define MW_MAX_POPUPS    16u
#define MW_MAX_VFX       32u
#define MW_MAX_AI_Q      32u
#define MW_MAX_SND_Q     16u
#define MW_SHIFT_AP_COST 3.0f
#define MW_SHIFT_HP_COST 6.0f
#define MW_BRACE_AP_COST 2.0f
#define MW_AMBUSH_AP_COST 3.0f
#define MW_MED_AP_COST   3.0f
#define MW_RGBA(r,g,b)   (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

typedef enum MwPhase {
    MW_PHASE_STORY  = 0, /* Preludes, title card, narration bridges, choices & outcomes */
    MW_PHASE_COMBAT = 1,
    MW_PHASE_ENDED  = 2
} MwPhase;

typedef enum MwOutcome {
    MW_OUTCOME_NONE      = 0,
    MW_OUTCOME_EXTRACTED = 1,
    MW_OUTCOME_CLEARED   = 2,
    MW_OUTCOME_CAPTURED  = 3
} MwOutcome;

typedef enum MwAttackMode {
    MW_ATK_SNAP     = 0, /* 3 AP, 0.85x dmg, -5% hit  */
    MW_ATK_AIMED    = 1, /* 5 AP, 1.30x dmg, +20% hit, +20% crit */
    MW_ATK_SUPPRESS = 2  /* 4 AP, 0.55x dmg, +15% hit, always pins (-25% hit, -3 AP) */
} MwAttackMode;

/* Per-unit tactical stance / status bits */
enum {
    MW_ST_BRACE    = 1u << 0, /* Taking cover / hunkered (-25% hit, -35% in cover, no crits) */
    MW_ST_AMBUSH   = 1u << 1, /* Overwatch reaction shot when enemy moves into LoS/range */
    MW_ST_SUPPRESS = 1u << 2  /* Pinned (-25% hit, -3 AP on next turn) */
};

typedef enum MwSoundId {
    MW_SND_NONE       = 0,
    MW_SND_UI_TICK    = 1,
    MW_SND_UI_CONFIRM = 2,
    MW_SND_SNAP       = 3,
    MW_SND_AIMED      = 4,
    MW_SND_SUPPRESS   = 5,
    MW_SND_AMBUSH     = 6,
    MW_SND_HIT        = 7,
    MW_SND_CRIT       = 8,
    MW_SND_MISS       = 9,
    MW_SND_MOVE       = 10,
    MW_SND_BRACE      = 11,
    MW_SND_SHIFT      = 12,
    MW_SND_HEAL       = 13,
    MW_SND_BREACH     = 14,
    MW_SND_TIDE       = 15
} MwSoundId;

typedef enum MwLabelKind {
    MW_LBL_ORAN     = 0,
    MW_LBL_ALLY     = 1,
    MW_LBL_WARDEN   = 2,
    MW_LBL_ENEMY    = 3,
    MW_LBL_EXTRACT  = 4,
    MW_LBL_PRISONER = 5,
    MW_LBL_MAREN    = 6
} MwLabelKind;

typedef struct MwLabel {
    float   sx;
    float   sy;
    float   hp_frac;
    uint8_t kind;
    uint8_t is_active;
    uint8_t cover_tier;  /* 0=none, 1=low, 2=high */
    uint8_t stance;      /* MW_ST_* */
    char    text[36];
} MwLabel;

typedef struct MwPopup {
    float    wx, wy, wz;
    float    age, life;
    uint32_t argb;
    uint8_t  active;
    char     text[20];
} MwPopup;

typedef struct MwPopupScreen {
    float    sx, sy, alpha;
    uint32_t argb;
    char     text[20];
} MwPopupScreen;

typedef struct MwBeamScreen {
    float    x0, y0, x1, y1;
    float    mx, my;   /* muzzle screen point */
    float    alpha;
    float    width;
    int      has_muzzle;
    uint32_t argb;
} MwBeamScreen;

typedef enum MwVfxKind {
    MW_VFX_NONE   = 0,
    MW_VFX_TRACER = 1,
    MW_VFX_MUZZLE = 2,
    MW_VFX_SPARK  = 3,
    MW_VFX_RING   = 4
} MwVfxKind;

typedef struct MwVfx {
    uint8_t  kind;
    float    age, life;
    float    x0, y0, z0;
    float    x1, y1, z1;
    float    vx, vy, vz;
    float    yaw;
    float    scale;
    uint32_t abgr;
} MwVfx;

typedef enum MwAiOp {
    MW_AI_STEP_WAIT  = 0,
    MW_AI_MOVE_TILE  = 1,
    MW_AI_FIRE       = 2,
    MW_AI_END_ENEMY  = 3
} MwAiOp;

typedef struct MwAiStep {
    uint8_t  op;
    uint32_t unit_id;
    uint32_t target_id;
    int32_t  tx, ty;
    float    delay;
} MwAiStep;

typedef struct MwShotInfo {
    int   valid;
    int   has_los;
    int   in_range;
    int   flanked;
    int   cover_tier;
    int   high_ground;
    int   target_braced;
    int   attacker_pinned;
    float hit_chance;
    float crit_chance;
    float dmg;
    float ap_cost;
} MwShotInfo;

typedef struct MwGame {
    MK_World     world;
    uint8_t     *arena;
    size_t       arena_bytes;

    MwPhase      phase;
    MwOutcome    outcome;
    MwStoryState story;

    /* Key entity IDs (UINT32_MAX if absent) */
    uint32_t     oran_id;
    uint32_t     tarek_id;
    uint32_t     maren_id;
    uint32_t     kess_id;

    /* Combat stances & attack mode */
    uint8_t      unit_stance[MW_MAX_ENTITIES];
    float        unit_flash[MW_MAX_ENTITIES]; /* >0 brief hit flash */
    MwAttackMode atk_mode;

    /* Minor, costly Mimic quirk */
    uint32_t     shift_charges;
    uint32_t     disguised_turns;
    uint32_t     enemies_killed;

    /* Rising tide surge & bribe alert reinforcement */
    uint32_t     tide_level;
    uint32_t     tide_start_round;
    uint32_t     last_surge_round;
    int          reinf_spawned;

    /* Sequenced animation queue (enemy turns, ambushes, shot pacing) */
    MwAiStep     ai_q[MW_MAX_AI_Q];
    uint32_t     ai_q_head, ai_q_tail;
    float        ai_timer;
    int          ai_turn_running;
    uint32_t     ai_prev_round;
    uint32_t     ai_acts_count;
    uint32_t     ai_fooled_count;
    int          ai_pierced;

    /* Active visual effects & floating popups */
    MwVfx        vfx[MW_MAX_VFX];
    MwPopup      popups[MW_MAX_POPUPS];
    float        cam_shake;
    float        shake_ox, shake_oy;

    /* Sound ring drained by platform audio layer */
    uint8_t      snd_q[MW_MAX_SND_Q];
    uint32_t     snd_head, snd_tail;

    /* UI selection & two-tap / gamepad cursor state */
    uint32_t     selected_enemy;
    int32_t      goal_tx;
    int32_t      goal_ty;
    int          cursor_active;
    int32_t      cursor_tx;
    int32_t      cursor_ty;
    uint32_t     dlg_cursor;
    int          pad_enemy_cycle;
    int          show_help;
    int          save_dirty; /* >0 signals platform auto-save entering combat/round */

    /* Per-tile color palette & per-entity tint arrays */
    uint32_t     tile_colors[MW_MAP_W * MW_MAP_H];
    int          tile_colors_dirty;
    uint32_t     entity_tints[MW_MAX_ENTITIES];
    int          entity_tints_dirty;

    /* Telemetry / HUD / event banner */
    float        sim_time;
    float        breach_flash; /* >0 flashes crimson north alarm light */
    uint32_t     turns_taken;
    uint32_t     rng_seed;
    char         event_log[160];
    char         hud_line[192];
    int          follow_cam_dirty;
    float        cam_goal[3];
} MwGame;

int      mw_game_init(MwGame *g, float aspect, uint32_t seed);
void     mw_game_destroy(MwGame *g);
void     mw_game_reset(MwGame *g, uint32_t seed);

/* Cinematic story progression */
int      mw_game_advance_story(MwGame *g);
void     mw_game_skip_prelude(MwGame *g);
int      mw_game_choose_dialogue(MwGame *g, uint32_t choice_idx);
void     mw_game_dlg_move(MwGame *g, int32_t dir);
void     mw_game_toggle_help(MwGame *g);

/* Combat actions & tactical modes */
int      mw_game_tap_world(MwGame *g, float nx, float ny);
void     mw_game_cursor_move(MwGame *g, int32_t sx, int32_t sy);
int      mw_game_cursor_confirm(MwGame *g);
void     mw_game_cursor_cancel(MwGame *g);
void     mw_game_cursor_focus_unit(MwGame *g);
void     mw_game_cursor_next_enemy(MwGame *g);
void     mw_game_set_attack_mode(MwGame *g, MwAttackMode mode);
void     mw_game_cycle_attack_mode(MwGame *g);
int      mw_game_calc_shot(const MwGame *g, uint32_t att, uint32_t tgt, MwAttackMode mode, MwShotInfo *out);
int      mw_game_activate_ambush(MwGame *g);
int      mw_game_activate_brace(MwGame *g);
int      mw_game_activate_med(MwGame *g);
int      mw_game_activate_shift(MwGame *g);
int      mw_game_end_turn(MwGame *g);
void     mw_game_recenter_cam(MwGame *g);
int      mw_game_is_animating(const MwGame *g);

/* Audio event drain */
int      mw_game_pop_sound(MwGame *g);

/* Versioned Save / Load */
int      mw_game_save_file(const MwGame *g, const char *path);
int      mw_game_load_file(MwGame *g, const char *path);
int      mw_game_has_save_file(const char *path);

/* Per-frame step, 3D markers/VFX, and projected 2D world labels/popups */
void     mw_game_tick(MwGame *g, float dt);
uint32_t mw_game_build_overlay(MwGame *g, MK_Instance *out, uint32_t max_out);
uint32_t mw_game_build_labels(const MwGame *g, MwLabel *out, uint32_t max_out);
uint32_t mw_game_build_popups(const MwGame *g, MwPopupScreen *out, uint32_t max_out);
uint32_t mw_game_build_beams(const MwGame *g, MwBeamScreen *out, uint32_t max_out);
int      mw_game_is_extraction_tile(int32_t tx, int32_t ty);
int      mw_game_is_basin_tile(int32_t tx, int32_t ty);

const char *mw_game_build_hud_text(MwGame *g, char *buf, uint32_t buf_sz);
const char *mw_game_outcome_title(MwOutcome o);
const char *mw_game_atk_mode_label(MwAttackMode m);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_H */
