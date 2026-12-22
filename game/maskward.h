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
#define MW_SHIFT_AP_COST 3.0f
#define MW_SHIFT_HP_COST 6.0f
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
    char    text[28];
} MwLabel;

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

    /* Minor, costly Mimic quirk */
    uint32_t     shift_charges;
    uint32_t     disguised_turns;
    uint32_t     enemies_killed;

    /* Rising tide surge & bribe alert reinforcement */
    uint32_t     tide_level;
    uint32_t     tide_start_round;
    uint32_t     last_surge_round;
    int          reinf_spawned;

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

/* Combat actions */
int      mw_game_tap_world(MwGame *g, float nx, float ny);
void     mw_game_cursor_move(MwGame *g, int32_t sx, int32_t sy);
int      mw_game_cursor_confirm(MwGame *g);
void     mw_game_cursor_cancel(MwGame *g);
void     mw_game_cursor_focus_unit(MwGame *g);
void     mw_game_cursor_next_enemy(MwGame *g);
int      mw_game_activate_shift(MwGame *g);
int      mw_game_end_turn(MwGame *g);
void     mw_game_recenter_cam(MwGame *g);

/* Per-frame step, 3D markers, and projected 2D world labels */
void     mw_game_tick(MwGame *g, float dt);
uint32_t mw_game_build_overlay(MwGame *g, MK_Instance *out, uint32_t max_out);
uint32_t mw_game_build_labels(const MwGame *g, MwLabel *out, uint32_t max_out);
int      mw_game_is_extraction_tile(int32_t tx, int32_t ty);
int      mw_game_is_basin_tile(int32_t tx, int32_t ty);

const char *mw_game_build_hud_text(MwGame *g, char *buf, uint32_t buf_sz);
const char *mw_game_outcome_title(MwOutcome o);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_H */
