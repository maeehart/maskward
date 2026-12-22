#ifndef MASKWARD_STORY_H
#define MASKWARD_STORY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Consequence bitflags for Act I, Scene 1 ("The Salt Cistern").
 * Every choice carries both a genuine advantage and a genuine cost. */
enum {
    MW_FLAG_BRIBED_KESS   = 1u << 0,
    MW_FLAG_BAITED_KESS   = 1u << 1,
    MW_FLAG_LEFT_ENGINEER = 1u << 2,
    MW_FLAG_ALLY_TAREK    = 1u << 3,
    MW_FLAG_ALLY_MAREN    = 1u << 4,
    MW_FLAG_WENT_SOLO     = 1u << 5,
    MW_FLAG_DEFY_ARCHON   = 1u << 6,
    MW_FLAG_DOUBT_ARCHON  = 1u << 7,
    MW_FLAG_SILENT_RUN    = 1u << 8,
    MW_FLAG_TAREK_LEFT    = 1u << 9,
    MW_FLAG_MAREN_SHAKEN  = 1u << 10
};

/* Camera focus targets used across cinematic preludes, bridges, and choices. */
enum {
    MW_FOCUS_OVERVIEW   = 0,
    MW_FOCUS_ORAN_KESS  = 1,
    MW_FOCUS_BREACH_ALL = 2,
    MW_FOCUS_BOAT_PAD   = 3
};

/* Beat kinds in the cinematic book-like story sequence. */
typedef enum MwBeatKind {
    MW_BEAT_PRELUDE   = 0, /* Full-screen atmospheric backstory card (no HUD/labels) */
    MW_BEAT_TITLE     = 1, /* Full-screen chapter title card */
    MW_BEAT_NARRATION = 2, /* Lower cinematic narration bridge over live camera pan */
    MW_BEAT_CHOICE    = 3  /* Spoken dialogue + 3 double-edged choices */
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
    const char    *kicker;       /* Small header tag, e.g. "PROLOGUE · I" */
    const char    *title;        /* Large title / speaker name */
    const char    *subtitle;     /* Role subtitle or date line */
    uint32_t       accent_argb;
    uint32_t       focus_kind;   /* MW_FOCUS_* */
    int8_t         choice_slot;  /* 0, 1, 2 for MW_BEAT_CHOICE; -1 otherwise */
    const char    *prose;        /* Literary prose / spoken line */
    const char    *cta;          /* Button label for non-choice beats */
    MwStoryChoice  choices[3];
} MwStoryBeat;

typedef struct MwStoryState {
    uint32_t beat_index;
    int      showing_outcome;     /* 1 = displaying outcome bridge after a choice */
    char     outcome_title[64];
    char     outcome_prose[384];
    uint32_t flags;
    int32_t  autonomy;
    int32_t  conscience;
    int32_t  alert;
    uint8_t  picks[3];
    uint8_t  picks_made;
} MwStoryState;

#define MW_STORY_BEAT_COUNT 10u

void                mw_story_reset(MwStoryState *s);
const MwStoryBeat  *mw_story_get_beat(uint32_t idx);
const MwStoryBeat  *mw_story_current(const MwStoryState *s);
int                 mw_story_advance(MwStoryState *s);
int                 mw_story_choose(MwStoryState *s, uint32_t choice_idx);
void                mw_story_skip_prelude(MwStoryState *s);
int                 mw_story_is_complete(const MwStoryState *s);
int                 mw_story_is_fullscreen(const MwStoryState *s);
int                 mw_story_choice_number(const MwStoryState *s);
const char         *mw_story_stance_label(int32_t autonomy);
const char         *mw_story_flag_summary(uint32_t flags, char *buf, uint32_t buf_sz);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_STORY_H */
