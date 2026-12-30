#ifndef MASKWARD_H
#define MASKWARD_H

#include "monokernel.h"
#include "story.h"
#include "world_gen.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MW_MAX_ENTITIES   256u
#define MW_MAX_INST       512u
#define MW_MAX_LABELS     24u
#define MW_MAX_POPUPS     16u
#define MW_MAX_VFX        32u
#define MW_MAX_AI_Q       40u
#define MW_MAX_SND_Q      16u
#define MW_MAX_INTERACTS  128u
#define MW_ENC_COUNT      24u
#define MW_MAX_CONES       12u
#define MW_CONE_PTS        17u
#define MW_MAX_RINGS       12u
#define MW_RING_SEG        20u
#define MW_CONE_SHOW_DIST  13.5f
#define MW_CONE_FULL_DIST  9.5f
#define MW_RING_SHOW_DIST  13.5f
#define MW_RING_FULL_DIST  9.5f
#define MW_ALERT_FILL_TIME 0.50f

#define MW_SHIFT_AP_COST  3.0f
#define MW_SHIFT_HP_COST  6.0f
#define MW_BRACE_AP_COST  2.0f
#define MW_AMBUSH_AP_COST 3.0f
#define MW_GUARD_ZONE_RADIUS 1.5f /* Circular 3x3-tile overwatch zone */
#define MW_MED_AP_COST    3.0f
#define MW_EMP_AP_COST    3.0f

typedef enum MwPhase {
    MW_PHASE_STORY   = 0, /* Prologue, title card, or in-world cinematic scene/choice */
    MW_PHASE_COMBAT  = 1, /* Turn-based tactical encounter */
    MW_PHASE_ENDED   = 2, /* Epilogue card with one of 9 endings */
    MW_PHASE_EXPLORE = 3, /* Free analog-stick movement across the 176x116 24-district harbor */
    MW_PHASE_CINE    = 4  /* In-world camera swoop, letterbox & speaker strap beat */
} MwPhase;

typedef enum MwCineMode {
    MW_CINE_NONE    = 0,
    MW_CINE_OPENING = 1, /* Establishing shot: Cell -> Kess & cones -> Breach -> Oran */
    MW_CINE_SCENE   = 2, /* Camera swoop framing Oran + speaker before MW_PHASE_STORY */
    MW_CINE_COMBAT  = 3, /* SPOTTED! swoop before starting tactical encounter */
    MW_CINE_WALKOUT = 4  /* Departing ally physically walks away into the shadows */
} MwCineMode;

typedef enum MwOutcome {
    MW_OUTCOME_NONE      = 0,
    MW_OUTCOME_EXTRACTED = 1,
    MW_OUTCOME_CLEARED   = 2,
    MW_OUTCOME_CAPTURED  = 3
} MwOutcome;

typedef enum MwAttackMode {
    MW_ATK_SNAP     = 0, /* 3 AP, 0.85x dmg, -5% hit  */
    MW_ATK_AIMED    = 1, /* 5 AP, 1.30x dmg, +20% hit, +20% crit */
    MW_ATK_SUPPRESS = 2  /* 4 AP, 0.55x dmg, +15% hit, always pins */
} MwAttackMode;

enum {
    MW_ST_BRACE    = 1u << 0,
    MW_ST_AMBUSH   = 1u << 1,
    MW_ST_SUPPRESS = 1u << 2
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
    MW_LBL_MAREN    = 6,
    MW_LBL_NILA     = 7,
    MW_LBL_NPC      = 8,
    MW_LBL_BOSS     = 9,
    MW_LBL_INTERACT = 10,
    MW_LBL_SOREN    = 11
} MwLabelKind;

typedef struct MwLabel {
    float   sx;
    float   sy;
    float   hp_frac;
    uint8_t kind;
    uint8_t is_active;
    uint8_t cover_tier;
    uint8_t cover_mask;  /* MK_COVER_EAST/WEST/NORTH/SOUTH adjacent cover directions */
    uint8_t stance;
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
    float    mx, my;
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

typedef enum MwUnitRole {
    MW_ROLE_TROOPER    = 0, /* Advance, take cover, snap fire */
    MW_ROLE_LEADER     = 1, /* Focus weakened targets, aimed fire */
    MW_ROLE_NPC        = 2,
    MW_ROLE_SHARD      = 3,
    MW_ROLE_RIFLEMAN   = 4, /* Hold long range and high ground */
    MW_ROLE_SCOUT      = 5, /* Flank aggressively */
    MW_ROLE_SUPPRESSOR = 6  /* Pin dangerous targets, keep mid-range */
} MwUnitRole;

typedef enum MwAiOp {
    MW_AI_STEP_WAIT  = 0,
    MW_AI_MOVE_TILE  = 1,
    MW_AI_FIRE       = 2,
    MW_AI_END_ENEMY  = 3,
    MW_AI_BRACE      = 4
} MwAiOp;

typedef struct MwAiStep {
    uint8_t  op;
    uint8_t  attack_mode;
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
    int   cover_dir;    /* 0=E, 1=W, 2=N, 3=S, -1=no covering direction */
    int   lean_dir;     /* 0=direct, +1=left, -1=right */
    float muzzle_x;
    float muzzle_y;
    int   high_ground;
    int   target_braced;
    int   attacker_pinned;
    float hit_chance;
    float crit_chance;
    float dmg;
    float ap_cost;
} MwShotInfo;

typedef enum MwInteractKind {
    MW_INT_LORE     = 0, /* Reads lore terminal param = lore index */
    MW_INT_SCENE    = 1, /* Starts MwSceneId (param) */
    MW_INT_MEDCACHE = 2, /* Heals squad +25 HP */
    MW_INT_SALVAGE  = 3, /* Grants +1 Salvage Cell */
    MW_INT_VALVE    = 4, /* Foundry steam sabotage */
    MW_INT_OVERRIDE = 5, /* Archive console shuts down 1 warden */
    MW_INT_NILA     = 6, /* Rescue Engineer Nila (+ally!) */
    MW_INT_VOSS     = 7, /* Black market upgrade trade */
    MW_INT_PIP      = 8, /* Dockhand conversation */
    MW_INT_CELLMATE = 9, /* Chained engineer in Block B */
    MW_INT_ENCOUNTER= 10,/* Auto-triggers tactical combat enc_id (param) */
    MW_INT_SKIFF    = 11,/* Extraction skiff ramp (requires Dren cleared) */
    MW_INT_CELL_GATE= 12 /* Pry loose drain grate: recover drive + pistol, unlock Cell 1 */
} MwInteractKind;

typedef struct MwInteract {
    uint8_t  kind;
    uint8_t  used;
    uint8_t  auto_trigger; /* 1 = triggers on walking within radius */
    uint8_t  param;
    float    wx, wy, radius;
    uint32_t abgr;
    char     label[28];
} MwInteract;

typedef struct MwMinimapDot {
    float    nx, ny; /* [0..1] map coordinates */
    uint32_t argb;
    uint8_t  kind;   /* 0=player, 1=ally, 2=enemy, 3=objective, 4=interact */
} MwMinimapDot;

typedef struct MwConeScreen {
    uint32_t pt_count;
    float    sx[MW_CONE_PTS];
    float    sy[MW_CONE_PTS];
    float    alpha;
    float    alert;
    uint32_t argb;
} MwConeScreen;

typedef struct MwRingScreen {
    uint32_t pt_count;
    float    sx[MW_RING_SEG];
    float    sy[MW_RING_SEG];
    float    cx, cy;
    float    alpha;
    uint8_t  kind;   /* 0 = neutral [A] story, 1 = hostile checkpoint, 2 = squad guard zone */
    float    alert;  /* 0..1 tension fill */
    char     label[28];
} MwRingScreen;

#define MW_MAX_PATH_PTS    32u
#define MW_MAX_SIGHT_LINES 12u

typedef enum MwTileAction {
    MW_TILEACT_NONE    = 0,
    MW_TILEACT_MOVE    = 1,
    MW_TILEACT_COVER   = 2,
    MW_TILEACT_FIRE    = 3,
    MW_TILEACT_NOLOS   = 4,
    MW_TILEACT_BRACE   = 5,
    MW_TILEACT_BLOCKED = 6
} MwTileAction;

typedef struct MwSightLine {
    float   x0, y0, x1, y1; /* Projected screen coords [0..1]; blocked stops at wall hit */
    uint8_t clear;          /* 1 = clear LoS & in weapon range, 0 = blocked/out of range */
    uint8_t flank;          /* 1 = target has cover elsewhere but none facing this angle */
    uint8_t cov_tier;       /* Target cover facing this tile: 0=none, 1=low(-25%), 2=full(-45%) */
    uint8_t dir;            /* cover_dir + 1; 0 = no covering direction */
    uint8_t lean;           /* 0 = direct, 1 = right, 2 = left */
    uint8_t primary;        /* 1 = bold focused target line (hovering enemy) */
} MwSightLine;

typedef struct MwCursorScreen {
    int         active;
    uint8_t     action;       /* MwTileAction */
    uint8_t     cover_tier;   /* 0=none, 1=low, 2=full */
    uint8_t     affordable;   /* 1 if AP covers move/shot/brace */
    uint8_t     edge_cov[4];  /* 0=none,1=low,2=full along tile edge 0->1(-Y),1->2(+X),2->3(+Y),3->0(-X) */
    float       cx, cy;       /* Projected center of tile [0..1] */
    float       qx[4], qy[4]; /* Projected 4 ground corners */
    uint32_t    path_count;
    float       px[MW_MAX_PATH_PTS], py[MW_MAX_PATH_PTS];
    uint32_t    sight_count;
    MwSightLine sight[MW_MAX_SIGHT_LINES];
    uint32_t    argb;
    char        label[40];
} MwCursorScreen;

typedef struct MwGame {
    MK_World     world;
    uint8_t     *arena;
    size_t       arena_bytes;
    MwWorldData  wdata;

    MwPhase      phase;
    MwOutcome    outcome;
    MwStoryState story;

    /* Key entity IDs (UINT32_MAX if absent) */
    uint32_t     oran_id;
    uint32_t     tarek_id;
    uint32_t     maren_id;
    uint32_t     nila_id;
    uint32_t     soren_id;
    uint32_t     kess_id;
    uint32_t     bram_id;
    uint32_t     voss_id;
    uint32_t     pip_id;
    uint32_t     shard_id;
    uint32_t     dren_id;
    uint32_t     cellmate_id;
    uint32_t     nila_npc_id;
    uint32_t     soren_npc_id;
    uint32_t     katja_id;
    uint32_t     yara_id;
    uint32_t     vance_id;
    uint32_t     halen_id;
    uint32_t     halen_bat_id;
    uint32_t     tomas_tunnel_id;

    /* Per-unit encounter ownership (0..23 for combat enemies, 255 = squad/NPC) */
    uint8_t      unit_enc[MW_MAX_ENTITIES];
    uint8_t      unit_stance[MW_MAX_ENTITIES];
    /* Overwatch zone centers are transient: one activation per round, never persisted. */
    int32_t      guard_tx[MW_MAX_ENTITIES];
    int32_t      guard_ty[MW_MAX_ENTITIES];
    float        unit_flash[MW_MAX_ENTITIES];
    uint8_t      unit_role[MW_MAX_ENTITIES]; /* MwUnitRole */
    uint8_t      unit_reserve[MW_MAX_ENTITIES]; /* 0=initial, otherwise activation round */
    MwAttackMode atk_mode;

    /* Multi-zone campaign progress */
    int          active_encounter; /* -1 in explore, 0..23 in combat */
    int          pending_enc_after_scene; /* -1 or enc id to launch after current story scene */
    uint8_t      enc_cleared[MW_ENC_COUNT];
    uint32_t     enc_cleared_count;
    uint32_t     salvage;
    uint32_t     voss_tier;       /* 0 -> +5 dmg, 1 -> +15 max HP */
    uint32_t     dmg_bonus;
    uint32_t     max_hp_bonus;

    /* Interactables & info modal card */
    MwInteract   interacts[MW_MAX_INTERACTS];
    uint32_t     interact_count;
    int          nearest_interact; /* -1 or index */
    int          info_open;
    char         info_kicker[48];
    char         info_title[64];
    char         info_body[768];

    /* Free-stick exploration state */
    float        move_ix, move_iy;
    float        walk_phase;
    float        footstep_timer;
    int          walk_goal_active;
    float        walk_gx, walk_gy;
    int32_t      walk_path[192 * 2];
    uint32_t     walk_path_len;
    uint32_t     walk_path_idx;
    float        crumb_x[16];
    float        crumb_y[16];
    uint32_t     crumb_head;
    float        crumb_dist;
    uint8_t      last_zone;
    char         zone_banner[40];
    float        zone_banner_timer;

    /* Minor, costly Mimic quirk */
    uint32_t     shift_charges;
    uint32_t     disguised_turns;
    uint32_t     enemies_killed;

    /* Rising tide surge & bribe reinforcement */
    uint32_t     tide_level;
    uint32_t     tide_start_round;
    uint32_t     last_surge_round;
    int          reinf_spawned;

    /* Sequenced AI queue */
    MwAiStep     ai_q[MW_MAX_AI_Q];
    uint32_t     ai_q_head, ai_q_tail;
    float        ai_timer;
    int          ai_turn_running;
    uint32_t     ai_prev_round;
    uint32_t     ai_acts_count;
    uint32_t     ai_fooled_count;
    int          ai_pierced;

    /* VFX & popups */
    MwVfx        vfx[MW_MAX_VFX];
    MwPopup      popups[MW_MAX_POPUPS];
    float        cam_shake;
    float        shake_ox, shake_oy;

    /* Sound event ring */
    uint8_t      snd_q[MW_MAX_SND_Q];
    uint32_t     snd_head, snd_tail;

    /* Selection / cursor / UI */
    uint32_t     selected_enemy;
    int32_t      goal_tx;
    int32_t      goal_ty;
    int          cursor_active;
    int32_t      cursor_tx;
    int32_t      cursor_ty;
    uint32_t     dlg_cursor;
    int          pad_enemy_cycle;
    int          show_help;
    int          save_dirty;

    /* Colors / tints */
    uint32_t     tile_colors[MW_MAP_SZ];
    int          tile_colors_dirty;
    uint32_t     entity_tints[MW_MAX_ENTITIES];
    int          entity_tints_dirty;

    /* Telemetry / HUD / camera */
    float        sim_time;
    float        breach_flash;
    uint32_t     turns_taken;
    uint32_t     rng_seed;
    char         event_log[160];
    char         hud_line[192];
    int          follow_cam_dirty;
    float        cam_goal[3];

    /* v0.7 Cinematic Director & Guard Vision/Alert (transient, excluded from MWSV v3) */
    MwCineMode   cine_mode;
    float        cine_t;
    float        cine_dur;
    int          cine_target_scene;
    int          cine_target_enc;
    uint32_t     cine_focus_unit;
    uint32_t     cine_walkout_unit;
    float        cine_walkout_dx;
    float        cine_walkout_dy;
    uint32_t     cine_walkout_unit2;
    float        cine_walkout_dx2;
    float        cine_walkout_dy2;
    int          cine_walkout_next_enc;
    float        cine_letterbox;
    int          cine_breach_fired;
    int          opening_cine_done;
    float        cine_cam_from[3];
    float        cine_cam_to[3];
    float        cine_yaw_from;
    float        cine_yaw_to;
    float        cine_dist_from;
    float        cine_dist_to;
    char         cine_strap_title[64];
    char         cine_strap_sub[96];
    uint32_t     cine_strap_argb;
    float        unit_base_yaw[MW_MAX_ENTITIES];
    float        unit_alert[MW_MAX_ENTITIES];
    uint8_t      interact_barked[MW_MAX_INTERACTS];
    float        bark_cooldown;
    float        alert_active;
    int          alert_inter_idx;
    int          cellmate_called;

    /* v0.14 Biomechanical zero-slip animation is owned directly by MK_World.anim */

    /* v0.13 Smooth tile-by-tile combat locomotion for both squad & enemies (transient) */
    struct {
        int      active;
        int      is_enemy;
        int      final_ends_move;
        int      is_vault_step;
        int      mid_ambush_checked;
        uint32_t unit_id;
        int32_t  path[64 * 2];
        uint32_t path_len;
        uint32_t path_idx;
        float    sx, sy;
        float    tx, ty;
        float    step_t;
        float    step_dur;
    } combat_move;

    /* v0.18 Smooth athletic vault over waist-high cover during tap-to-walk exploration (transient) */
    struct {
        int      active;
        float    sx, sy;
        float    tx, ty;
        float    t;
        float    dur;
    } explore_vault;

    /* v0.22 Cursor A* path cache (transient, avoids 120 Hz A* recomputation on static combat tiles) */
    struct {
        int      valid;
        uint32_t act;
        int32_t  ax, ay, tx, ty;
        uint32_t turns_taken;
        uint32_t steps;
        float    cost;
        int32_t  path[128];
    } cursor_cache;
} MwGame;

int      mw_game_init(MwGame *g, float aspect, uint32_t seed);
void     mw_game_destroy(MwGame *g);
void     mw_game_reset(MwGame *g, uint32_t seed);

/* Story / info cards / cinematic staging */
int      mw_game_advance_story(MwGame *g);
void     mw_game_skip_prelude(MwGame *g);
void     mw_game_skip_cine(MwGame *g);
int      mw_game_choose_dialogue(MwGame *g, uint32_t choice_idx);
void     mw_game_dlg_move(MwGame *g, int32_t dir);
void     mw_game_close_info(MwGame *g);
void     mw_game_show_dossier(MwGame *g);
void     mw_game_toggle_help(MwGame *g);

/* Free-roam exploration */
void     mw_game_set_move_input(MwGame *g, float mx, float my);
int      mw_game_interact(MwGame *g);
void     mw_game_get_objective(const MwGame *g, float *out_wx, float *out_wy, char *buf, uint32_t buf_sz);
int      mw_game_point_in_guard_cone(const MwGame *g, uint32_t gid, float wx, float wy);

/* Combat / unified controls */
int      mw_game_tap_world(MwGame *g, float nx, float ny);
void     mw_game_cursor_move(MwGame *g, int32_t sx, int32_t sy);
int      mw_game_cursor_confirm(MwGame *g);
void     mw_game_cursor_cancel(MwGame *g);
void     mw_game_cursor_focus_unit(MwGame *g);
void     mw_game_cursor_next_enemy(MwGame *g);
void     mw_game_cursor_prev_enemy(MwGame *g);
void     mw_game_cursor_cycle_enemy(MwGame *g, int dir);
int      mw_game_cycle_squad_unit(MwGame *g);
int      mw_game_activate_special(MwGame *g);
void     mw_game_set_attack_mode(MwGame *g, MwAttackMode mode);
void     mw_game_cycle_attack_mode(MwGame *g);
int      mw_game_calc_shot(const MwGame *g, uint32_t att, uint32_t tgt, MwAttackMode mode, MwShotInfo *out);
int      mw_game_activate_ambush(MwGame *g);
int      mw_game_activate_brace(MwGame *g);
int      mw_game_activate_med(MwGame *g);
int      mw_game_activate_emp(MwGame *g);
int      mw_game_activate_shift(MwGame *g);
int      mw_game_end_turn(MwGame *g);
void     mw_game_recenter_cam(MwGame *g);
int      mw_game_is_animating(const MwGame *g);

/* Audio */
int      mw_game_pop_sound(MwGame *g);

/* Versioned Save / Load (MWSV v3, includes staged reserves) */
int      mw_game_save_file(const MwGame *g, const char *path);
int      mw_game_load_file(MwGame *g, const char *path);
int      mw_game_has_save_file(const char *path);

/* Frame step + overlays + minimap + projected cones/rings */
void     mw_game_tick(MwGame *g, float dt);
uint32_t mw_game_build_overlay(MwGame *g, MK_Instance *out, uint32_t max_out);
uint32_t mw_game_build_labels(const MwGame *g, MwLabel *out, uint32_t max_out);
uint32_t mw_game_build_popups(const MwGame *g, MwPopupScreen *out, uint32_t max_out);
uint32_t mw_game_build_beams(const MwGame *g, MwBeamScreen *out, uint32_t max_out);
uint32_t mw_game_build_minimap(const MwGame *g, MwMinimapDot *out, uint32_t max_out);
uint32_t mw_game_build_cones(const MwGame *g, MwConeScreen *out, uint32_t max_out);
uint32_t mw_game_build_rings(const MwGame *g, MwRingScreen *out, uint32_t max_out);
int      mw_game_build_cursor(MwGame *g, MwCursorScreen *out);
int      mw_game_is_extraction_tile(const MwGame *g, int32_t tx, int32_t ty);
int      mw_game_is_basin_tile(const MwGame *g, int32_t tx, int32_t ty);

const char *mw_game_build_hud_text(MwGame *g, char *buf, uint32_t buf_sz);
const char *mw_game_outcome_title(MwOutcome o);
const char *mw_game_atk_mode_label(MwAttackMode m);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_H */
