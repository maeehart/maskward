#ifndef MASKWARD_STORY_H
#define MASKWARD_STORY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Consequence bitflags set by Act I, Scene 1 ("The Rising Gate") dialogue choices. */
enum {
    MW_FLAG_KESS_RATTLED   = 1u << 0, /* Deceived Kess: -1 pad trooper */
    MW_FLAG_KESS_ENRAGED   = 1u << 1, /* Taunted Kess: Kess charges forward (-8 HP) */
    MW_FLAG_BOLT_LOOSE     = 1u << 2, /* Pried loose bolt: dry cover start, +2 R1 AP */
    MW_FLAG_TAREK_FREED    = 1u << 3, /* Freed rebel scout: Tarek joins as ally */
    MW_FLAG_CIPHER_TAKEN   = 1u << 4, /* Stole key & face: start combat disguised */
    MW_FLAG_CLERK_SPARED   = 1u << 5, /* Saved clerk: -1 ramp guard */
    MW_FLAG_DEFIANT_OATH   = 1u << 6, /* Refused Concord: +10 max HP */
    MW_FLAG_FREE_AGENT     = 1u << 7, /* Loyal to neither: +2 max AP */
    MW_FLAG_STALLED_LYRA   = 1u << 8  /* Stalled Lyra: +1 SHIFT charge */
};

/* Which area of the 3D cistern the camera should frame for a dialogue node. */
enum {
    MW_FOCUS_ORAN_KESS = 0,
    MW_FOCUS_TAREK     = 1,
    MW_FOCUS_BOAT_PAD  = 2
};

typedef struct MwStoryChoice {
    const char *tag;         /* Short chip tag, e.g. "DECEIVE" */
    const char *label;       /* Clear 1-line action description */
    const char *effect_hint; /* Clear mechanical effect shown on the button */
    const char *consequence; /* Plain-English outcome shown on next card / log */
    uint32_t    set_flag;
    int8_t      d_covenant;
    int8_t      d_concord;
    int8_t      d_humanity;
} MwStoryChoice;

typedef struct MwDialogueNode {
    const char    *title;
    const char    *speaker;
    const char    *speaker_role; /* Plain-English role, e.g. "Prison Warden (your jailer)" */
    uint32_t       accent_argb;  /* Speaker accent color */
    uint32_t       focus_kind;   /* MW_FOCUS_* camera focus hint */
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
