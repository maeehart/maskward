#ifndef MASKWARD_STORY_H
#define MASKWARD_STORY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Consequence bitflags set by Act I, Scene 1 ("The Rising Gate") dialogue choices. */
enum {
    MW_FLAG_KESS_RATTLED   = 1u << 0, /* Deceived Kess: -1 pad trooper, Kess shaken */
    MW_FLAG_KESS_ENRAGED   = 1u << 1, /* Mocked Kess: Kess starts exposed & closer (-8 HP) */
    MW_FLAG_BOLT_LOOSE     = 1u << 2, /* Observed grate: Oran +2 R1 AP & better cover start */
    MW_FLAG_TAREK_FREED    = 1u << 3, /* Freed Covenant scout: Tarek fights on your squad */
    MW_FLAG_CIPHER_TAKEN   = 1u << 4, /* Took cipher & slipped away: start Mimic-disguised */
    MW_FLAG_CLERK_SPARED   = 1u << 5, /* Spared clerk: Concord guard hesitates (-1 sniper/guard) */
    MW_FLAG_DEFIANT_OATH   = 1u << 6, /* Refused Concord: +10 max HP morale surge */
    MW_FLAG_FREE_AGENT     = 1u << 7, /* Loyal to neither: +2 max AP (runner build) */
    MW_FLAG_STALLED_LYRA   = 1u << 8  /* Taunted Lyra: +1 Mimic Shift charge */
};

typedef struct MwStoryChoice {
    const char *tag;         /* Short chip tag, e.g. "DECEIVE" */
    const char *label;       /* Short button text (1 line) */
    const char *consequence; /* Short feedback line for log/aftermath */
    uint32_t    set_flag;
    int8_t      d_covenant;
    int8_t      d_concord;
    int8_t      d_humanity;
} MwStoryChoice;

typedef struct MwDialogueNode {
    const char    *title;
    const char    *speaker;
    uint32_t       accent_argb; /* Speaker accent color for UI bar */
    const char    *body;
    MwStoryChoice  choices[3];
} MwDialogueNode;

typedef struct MwStoryState {
    uint32_t node_index;
    uint32_t flags;
    int32_t  covenant_trust;
    int32_t  concord_suspicion;
    int32_t  humanity;
    uint8_t  picks[3];
    uint8_t  picks_made;
} MwStoryState;

#define MW_STORY_NODE_COUNT 3u

void                  mw_story_reset(MwStoryState *s);
const MwDialogueNode *mw_story_get_node(uint32_t idx);
int                   mw_story_choose(MwStoryState *s, uint32_t choice_idx, const char **out_feedback);
int                   mw_story_is_complete(const MwStoryState *s);
const char           *mw_story_flag_summary(uint32_t flags, char *buf, uint32_t buf_sz);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_STORY_H */
