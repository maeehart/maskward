#ifndef MASKWARD_STORY_H
#define MASKWARD_STORY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Consequence bitflags for Act I, Scene 1 ("The Rising Gate").
 * Every choice carries both a genuine advantage and a genuine cost. */
enum {
    /* Choice 1: Warden Kess */
    MW_FLAG_BRIBED_KESS   = 1u << 0, /* Good: Kess stands down / gate unlocked. Bad: Alert +2 (R3 reinforcement) */
    MW_FLAG_BAITED_KESS   = 1u << 1, /* Good: Kess exposed (-10 HP). Bad: Floodgate jams (tide starts R2) */
    MW_FLAG_LEFT_ENGINEER = 1u << 2, /* Good: Dry cover start (+2 R1 AP). Bad: Left cellmate to drown (-2 conscience) */
    /* Choice 2: Gain an ally — or stay solo */
    MW_FLAG_ALLY_TAREK    = 1u << 3, /* Good: Tarek (fighter ally) joins. Bad: Maren drowns (-2 conscience) */
    MW_FLAG_ALLY_MAREN    = 1u << 4, /* Good: Maren (medic ally, +5 HP/turn near Oran). Bad: Tarek turns away */
    MW_FLAG_WENT_SOLO     = 1u << 5, /* Good: Slip past undetected (-1 ramp guard, +2 R1 AP). Bad: No ally */
    /* Choice 3: Archon Solis (superintelligent AI) */
    MW_FLAG_DEFY_ARCHON   = 1u << 6, /* Good: Resolve (+8 Max HP). Bad: Archon flags you (+1 pier guard) */
    MW_FLAG_DOUBT_ARCHON  = 1u << 7, /* Good: Solis delays flood & holds 1 guard. Bad: Tarek leaves if recruited! */
    MW_FLAG_SILENT_RUN    = 1u << 8, /* Good: +2 R1 AP sprint. Bad: Maren shaken (R1 half AP) / -1 conscience */
    /* Derived outcome flags */
    MW_FLAG_TAREK_LEFT    = 1u << 9, /* Lost Tarek because you doubted the human cause to Archon Solis */
    MW_FLAG_MAREN_SHAKEN  = 1u << 10 /* Maren doubts your ruthlessness and hesitates on R1 */
};

enum {
    MW_FOCUS_ORAN_KESS  = 0,
    MW_FOCUS_BREACH_ALL = 1,
    MW_FOCUS_BOAT_PAD   = 2
};

typedef struct MwStoryChoice {
    const char *tag;         /* Short label, e.g. "BRIBE" */
    const char *label;       /* Clear 1-line action */
    const char *good_side;   /* Clear upside shown on button */
    const char *bad_side;    /* Clear downside shown on button */
    const char *consequence; /* Plain-English outcome shown on next screen */
    uint32_t    set_flag;
    int8_t      d_autonomy;  /* + human self-rule, - sympathy for AI rule */
    int8_t      d_conscience;/* + humane/merciful, - ruthless/selfish */
    int8_t      d_alert;     /* Concord threat/reinforcement pressure */
} MwStoryChoice;

typedef struct MwDialogueNode {
    const char    *title;
    const char    *speaker;
    const char    *speaker_role;
    uint32_t       accent_argb;
    uint32_t       focus_kind;
    const char    *body;
    MwStoryChoice  choices[3];
} MwDialogueNode;

typedef struct MwStoryState {
    uint32_t node_index;
    uint32_t flags;
    int32_t  autonomy;
    int32_t  conscience;
    int32_t  alert;
    uint8_t  picks[3];
    uint8_t  picks_made;
} MwStoryState;

#define MW_STORY_NODE_COUNT 3u

void                  mw_story_reset(MwStoryState *s);
const MwDialogueNode *mw_story_get_node(uint32_t idx);
int                   mw_story_choose(MwStoryState *s, uint32_t choice_idx, const char **out_feedback);
int                   mw_story_is_complete(const MwStoryState *s);
const char           *mw_story_stance_label(int32_t autonomy);
const char           *mw_story_flag_summary(uint32_t flags, char *buf, uint32_t buf_sz);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_STORY_H */
