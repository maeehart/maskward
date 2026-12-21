#ifndef MASKWARD_H
#define MASKWARD_H

#include "monokernel.h"
#include "story.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MW_MAP_W        24u
#define MW_MAP_H        16u
#define MW_MAX_ENTITIES 64u
#define MW_MAX_INST     256u
#define MW_RGBA(r,g,b)  (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

typedef enum MwPhase {
    MW_PHASE_DIALOGUE = 0,
    MW_PHASE_COMBAT   = 1,
    MW_PHASE_ENDED    = 2
} MwPhase;

typedef enum MwOutcome {
    MW_OUTCOME_NONE      = 0,
    MW_OUTCOME_EXTRACTED = 1,
    MW_OUTCOME_CLEARED   = 2,
    MW_OUTCOME_CAPTURED  = 3
} MwOutcome;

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
    uint32_t     kess_id;

    /* Mimic disguise mechanic */
    uint32_t     shift_charges;
    uint32_t     disguised_turns;
    uint32_t     enemies_killed;

    /* Rising tide surge mechanic */
    uint32_t     tide_level;
    uint32_t     last_surge_round;

    /* UI selection & two-tap / gamepad cursor state */
    uint32_t     selected_enemy;
    int32_t      goal_tx;
    int32_t      goal_ty;
    int          cursor_active;
    int32_t      cursor_tx;
    int32_t      cursor_ty;
    uint32_t     dlg_cursor;
    int          pad_enemy_cycle;

    /* Per-tile color palette & per-entity tint arrays (pushed to renderer when dirty) */
    uint32_t     tile_colors[MW_MAP_W * MW_MAP_H];
    int          tile_colors_dirty;
    uint32_t     entity_tints[MW_MAX_ENTITIES];
    int          entity_tints_dirty;

    /* Telemetry / HUD / event banner */
    float        sim_time;
    uint32_t     turns_taken;
    uint32_t     rng_seed;
    char         event_log[160];
    char         hud_line[160];
    int          follow_cam_dirty;
    float        cam_goal[3];
} MwGame;

int      mw_game_init(MwGame *g, float aspect, uint32_t seed);
void     mw_game_destroy(MwGame *g);
void     mw_game_reset(MwGame *g, uint32_t seed);

/* Story progression (valid in MW_PHASE_DIALOGUE) */
int      mw_game_choose_dialogue(MwGame *g, uint32_t choice_idx);
void     mw_game_dlg_move(MwGame *g, int32_t dir);

/* Combat actions (valid in MW_PHASE_COMBAT) */
int      mw_game_tap_world(MwGame *g, float nx, float ny);
void     mw_game_cursor_move(MwGame *g, int32_t sx, int32_t sy);
int      mw_game_cursor_confirm(MwGame *g);
void     mw_game_cursor_cancel(MwGame *g);
void     mw_game_cursor_focus_unit(MwGame *g);
void     mw_game_cursor_next_enemy(MwGame *g);
int      mw_game_activate_shift(MwGame *g);
int      mw_game_end_turn(MwGame *g);
void     mw_game_recenter_cam(MwGame *g);

/* Per-frame step & overlay generation */
void     mw_game_tick(MwGame *g, float dt);
uint32_t mw_game_build_overlay(MwGame *g, MK_Instance *out, uint32_t max_out);
int      mw_game_is_extraction_tile(int32_t tx, int32_t ty);
int      mw_game_is_basin_tile(int32_t tx, int32_t ty);

/* Summary strings for UI */
const char *mw_game_build_hud_text(MwGame *g, char *buf, uint32_t buf_sz);
const char *mw_game_outcome_title(MwOutcome o);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_H */
