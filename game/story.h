#ifndef MASKWARD_STORY_H
#define MASKWARD_STORY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Consequence bitflags spanning all 6 districts of Verkh Harbor.
 * Every major choice carries both a genuine strength and a genuine cost. */
enum {
    MW_FLAG_BRIBED_KESS    = 1u << 0,
    MW_FLAG_BAITED_KESS    = 1u << 1,
    MW_FLAG_LEFT_ENGINEER  = 1u << 2,
    MW_FLAG_ALLY_TAREK     = 1u << 3,
    MW_FLAG_ALLY_MAREN     = 1u << 4,
    MW_FLAG_WENT_SOLO      = 1u << 5,
    MW_FLAG_TAREK_LEFT     = 1u << 6,
    MW_FLAG_MAREN_SHAKEN   = 1u << 7,
    MW_FLAG_MAREN_LEFT     = 1u << 8,
    MW_FLAG_ALLY_NILA      = 1u << 9,
    MW_FLAG_STEAM_VENTED   = 1u << 10,
    MW_FLAG_BRAM_BLUFFED   = 1u << 11,
    MW_FLAG_BRAM_PAID      = 1u << 12,
    MW_FLAG_BRAM_FOUGHT    = 1u << 13,
    MW_FLAG_MARKET_EXPOSE  = 1u << 14,
    MW_FLAG_MARKET_PAID    = 1u << 15,
    MW_FLAG_MARKET_AMBUSH  = 1u << 16,
    MW_FLAG_VAULT_OVERRIDE = 1u << 17,
    MW_FLAG_SHARD_PURGED   = 1u << 18,
    MW_FLAG_SHARD_COPIED   = 1u << 19,
    MW_FLAG_SHARD_ESCORT   = 1u << 20,
    MW_FLAG_CELL_OPENED    = 1u << 21,
    MW_FLAG_END_LAUNCH     = 1u << 22,
    MW_FLAG_END_RELAY      = 1u << 23,
    MW_FLAG_END_EXPOSE     = 1u << 24,
    MW_FLAG_END_SUBMIT     = 1u << 25,
    MW_FLAG_DREN_MERCY     = 1u << 26,
    MW_FLAG_DREN_EXPOSE    = 1u << 27,
    MW_FLAG_DREN_SABOTAGE  = 1u << 28,
    MW_FLAG_END_COMMON     = 1u << 29,
    MW_FLAG_CELL_UNLOCKED  = 1u << 30
};
#define MW_FLAG_CELL2_KEY (1u << 31)

typedef enum MwSceneId {
    MW_SCENE_PROLOGUE = 0, /* 3 backstory pages + Chapter Title Card */
    MW_SCENE_KESS     = 1, /* Cistern gate */
    MW_SCENE_BREACH   = 2, /* North breach alcove: Tarek vs Maren vs Solo */
    MW_SCENE_BRAM     = 3, /* Rust Foundry smelter checkpoint */
    MW_SCENE_MARKET   = 4, /* Sunken Market canal sweep */
    MW_SCENE_SHARD    = 5, /* Archive Vault: Archon Solis's Mind Shard */
    MW_SCENE_DREN     = 6, /* Cargo Yards radio: the human cost of order */
    MW_SCENE_FINALE   = 7, /* Sky-Dock skiff ramp: 5 endings */
    MW_SCENE_COUNT    = 8
} MwSceneId;

typedef enum MwBeatKind {
    MW_BEAT_PRELUDE   = 0,
    MW_BEAT_TITLE     = 1,
    MW_BEAT_NARRATION = 2,
    MW_BEAT_CHOICE    = 3
} MwBeatKind;

typedef struct MwStoryChoice {
    const char *tag;
    const char *label;
    const char *good_side;
    const char *bad_side;
    const char *outcome_title;
    const char *outcome_prose;
    uint32_t    set_flag;
    int8_t      d_autonomy;
    int8_t      d_conscience;
    int8_t      d_alert;
} MwStoryChoice;

typedef struct MwStoryBeat {
    MwBeatKind     kind;
    const char    *kicker;
    const char    *title;
    const char    *subtitle;
    uint32_t       accent_argb;
    const char    *prose;
    const char    *cta;
    MwStoryChoice  choices[3];
} MwStoryBeat;

typedef struct MwLoreEntry {
    const char *kicker;
    const char *title;
    const char *body;
} MwLoreEntry;

#define MW_LORE_COUNT 6u

typedef struct MwStoryState {
    int      scene_active;        /* 1 while displaying prologue or a triggered scene card */
    uint32_t active_scene;        /* MwSceneId */
    uint32_t beat_in_scene;
    int      showing_outcome;
    char     outcome_title[64];
    char     outcome_prose[420];
    uint32_t flags;
    uint32_t scenes_done_mask;    /* bit per MwSceneId */
    uint32_t lore_read_mask;      /* bit per MwLoreEntry (0..5) */
    int32_t  autonomy;
    int32_t  conscience;
    int32_t  alert;
    uint8_t  picks_made;
} MwStoryState;

void                mw_story_reset(MwStoryState *s);
void                mw_story_begin_scene(MwStoryState *s, MwSceneId id);
const MwStoryBeat  *mw_story_current(const MwStoryState *s);
int                 mw_story_advance(MwStoryState *s);
int                 mw_story_choose(MwStoryState *s, uint32_t choice_idx, char *extra_out, uint32_t extra_sz);
void                mw_story_skip_prologue(MwStoryState *s);
int                 mw_story_is_fullscreen(const MwStoryState *s);
const MwLoreEntry  *mw_story_get_lore(uint32_t idx);
uint32_t            mw_story_lore_count(const MwStoryState *s);
const char         *mw_story_stance_label(int32_t autonomy);
const char         *mw_story_ending_title(uint32_t flags);
const char         *mw_story_ending_prose(uint32_t flags);
void                mw_story_flag_summary(uint32_t flags, char *buf, uint32_t buf_sz);
void                mw_story_scene_strap(MwSceneId id, const char **out_title, const char **out_sub, uint32_t *out_argb);
const char         *mw_story_scene_bark(MwSceneId id);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_STORY_H */
