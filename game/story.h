#ifndef MASKWARD_STORY_H
#define MASKWARD_STORY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 64-bit consequence flags spanning all 4 Acts and 24 districts of Greater Verkh Harbor.
 * Every major choice carries both a genuine advantage and a genuine human cost. */
#define MW_FLAG_BIT(n) (UINT64_C(1) << (n))

/* Act I: Breakout & Outer Quays (bits 0..17) */
#define MW_FLAG_CELL_UNLOCKED   MW_FLAG_BIT(0)
#define MW_FLAG_CELL2_KEY       MW_FLAG_BIT(1)
#define MW_FLAG_CELL_OPENED     MW_FLAG_BIT(2)
#define MW_FLAG_BRIBED_KESS     MW_FLAG_BIT(3)
#define MW_FLAG_BAITED_KESS     MW_FLAG_BIT(4)
#define MW_FLAG_LEFT_ENGINEER   MW_FLAG_BIT(5)
#define MW_FLAG_ALLY_TAREK      MW_FLAG_BIT(6)
#define MW_FLAG_ALLY_MAREN      MW_FLAG_BIT(7)
#define MW_FLAG_WENT_SOLO       MW_FLAG_BIT(8)
#define MW_FLAG_PUMPS_DRAINED   MW_FLAG_BIT(9)
#define MW_FLAG_PUMPS_FLOODED   MW_FLAG_BIT(10)
#define MW_FLAG_LOCKS_BLUFFED   MW_FLAG_BIT(11)
#define MW_FLAG_LOCKS_FOUGHT    MW_FLAG_BIT(12)
#define MW_FLAG_TENEMENT_BACKED MW_FLAG_BIT(13)
#define MW_FLAG_TENEMENT_SPLIT  MW_FLAG_BIT(14)
#define MW_FLAG_SERUM_REROUTED  MW_FLAG_BIT(15)
#define MW_FLAG_SERUM_COPIED    MW_FLAG_BIT(16)
#define MW_FLAG_CABLE_FLANGE    MW_FLAG_BIT(17)

/* Act II: The Harbor Web (bits 18..33) */
#define MW_FLAG_KESS_FERRY_CODE MW_FLAG_BIT(18)
#define MW_FLAG_CHECKSUM_FOUND  MW_FLAG_BIT(19)
#define MW_FLAG_TOMAS_BYPASS    MW_FLAG_BIT(20)
#define MW_FLAG_TOMAS_CLINIC    MW_FLAG_BIT(21)
#define MW_FLAG_MARKET_EXPOSE   MW_FLAG_BIT(22)
#define MW_FLAG_MARKET_PAID     MW_FLAG_BIT(23)
#define MW_FLAG_MARKET_AMBUSH   MW_FLAG_BIT(24)
#define MW_FLAG_VOSS_SCRAMBLER  MW_FLAG_BIT(25)
#define MW_FLAG_PIP_SCHEDULE    MW_FLAG_BIT(26)
#define MW_FLAG_KATJA_ALLIED    MW_FLAG_BIT(27)
#define MW_FLAG_KATJA_PLEDGE    MW_FLAG_BIT(28)
#define MW_FLAG_YARA_LEDGER     MW_FLAG_BIT(29)
#define MW_FLAG_YARA_BURNED     MW_FLAG_BIT(30)
#define MW_FLAG_ALLY_SOREN      MW_FLAG_BIT(31)
#define MW_FLAG_SOREN_SPLICE    MW_FLAG_BIT(32)
#define MW_FLAG_YARDS_BYPASS    MW_FLAG_BIT(33)

/* Act III: The Conspiracy Fractures (bits 34..47) */
#define MW_FLAG_BRAM_BLUFFED    MW_FLAG_BIT(34)
#define MW_FLAG_BRAM_PAID       MW_FLAG_BIT(35)
#define MW_FLAG_BRAM_FOUGHT     MW_FLAG_BIT(36)
#define MW_FLAG_STEAM_VENTED    MW_FLAG_BIT(37)
#define MW_FLAG_ALLY_NILA       MW_FLAG_BIT(38)
#define MW_FLAG_NILA_GRID       MW_FLAG_BIT(39)
#define MW_FLAG_TAREK_RECONCILE MW_FLAG_BIT(40)
#define MW_FLAG_TAREK_LEFT      MW_FLAG_BIT(41)
#define MW_FLAG_MAREN_SHAKEN    MW_FLAG_BIT(42)
#define MW_FLAG_MAREN_LEFT      MW_FLAG_BIT(43)
#define MW_FLAG_GRID_SPIRE      MW_FLAG_BIT(44)
#define MW_FLAG_GRID_SKYDOCK    MW_FLAG_BIT(45)
#define MW_FLAG_GRID_OVERLOAD   MW_FLAG_BIT(46)
#define MW_FLAG_VANCE_EXPOSED   MW_FLAG_BIT(47)

/* Act IV: The Apex & Dawn + 9 Endings (bits 48..63) */
#define MW_FLAG_VANCE_DEAL      MW_FLAG_BIT(48)
#define MW_FLAG_VANCE_KEY       MW_FLAG_BIT(49)
#define MW_FLAG_HALEN_WARRANT   MW_FLAG_BIT(50)
#define MW_FLAG_HALEN_BROKEN    MW_FLAG_BIT(51)
#define MW_FLAG_DREN_COALITION  MW_FLAG_BIT(52)
#define MW_FLAG_DREN_EXPOSE     MW_FLAG_BIT(53)
#define MW_FLAG_DREN_SABOTAGE   MW_FLAG_BIT(54)
#define MW_FLAG_SPIRE_RAW       MW_FLAG_BIT(55)
#define MW_FLAG_SPIRE_VAELOR    MW_FLAG_BIT(56)
#define MW_FLAG_VAULT_OVERRIDE  MW_FLAG_BIT(57)
#define MW_FLAG_SHARD_REWRITE   MW_FLAG_BIT(58)
#define MW_FLAG_SHARD_PURGED    MW_FLAG_BIT(59)
#define MW_FLAG_SHARD_SUBMIT    MW_FLAG_BIT(60)
#define MW_FLAG_LOCK_GHOST_RUN  MW_FLAG_BIT(61)
#define MW_FLAG_BEACON_SEIZED   MW_FLAG_BIT(62)
#define MW_FLAG_DREN_STOOD_DOWN MW_FLAG_BIT(63)

/* Ending resolution enum (9 distinct consequence-driven endings) */
typedef enum MwEndingId {
    MW_END_COLD_CONTINUITY  = 0, /* Surrendered to Solis / captured */
    MW_END_CIVIC_CHARTER    = 1, /* Rewrote Solis kernel + exposed Vance + clinic safe */
    MW_END_COMMON_HARBOR    = 2, /* Dren stood down + Katja/Bram/Soren dock coalition */
    MW_END_RAW_BROADCAST    = 3, /* Spliced Relay Spire & sent all 3 layers unfiltered */
    MW_END_BLACKOUT_REVOLT  = 4, /* Purged Solis + Vaelor uprising + broke Halen */
    MW_END_QUIET_EXTRACTION = 5, /* Boarded Kestrel-9 with raw glass drive intact */
    MW_END_GHOST_DIVER      = 6, /* Smuggled drive under Quarantine Lock via Soren's skiff */
    MW_END_SEALED_LEDGER    = 7, /* Accepted Vance's scrubbed drive & lit syndicate beacon */
    MW_END_IRON_RECEIVERSHIP= 8, /* Blackout / deal triggered Halen's martial receivership */
    MW_END_COUNT            = 9
} MwEndingId;

/* 32 Story Scenes (1 Prologue + 31 branching decision scenes across 4 Acts = 4.0x original!) */
typedef enum MwSceneId {
    MW_SCENE_PROLOGUE     = 0,  /* 4 fullscreen cards */
    /* Act I: Breakout & Outer Quays (Scenes 1..8) */
    MW_SCENE_KESS         = 1,  /* [00] Salt Cistern: Warden Kess & Cell 2 key */
    MW_SCENE_BREACH       = 2,  /* [00] Salt Cistern: Tarek vs Maren vs Solo */
    MW_SCENE_PUMPS        = 3,  /* [01] Pump Gallery: Harbor sluice & tide control */
    MW_SCENE_LOCKS        = 4,  /* [02] Canal Locks: Curfew toll & Halen dispatch */
    MW_SCENE_TENEMENTS    = 5,  /* [03] Tenement Piers: Heating oil & Vaelor cell */
    MW_SCENE_COLDSTORE    = 6,  /* [04] Cold Storage: Diverted typhus serum crates */
    MW_SCENE_BREAKWATER   = 7,  /* [05] Breakwater Quay: Sheared undersea cable & Kess */
    MW_SCENE_CABLE_CLUE   = 8,  /* [05] Breakwater Quay: Cracking Checksum III (IV-409-AUDIT) */
    /* Act II: The Harbor Web (Scenes 9..16) */
    MW_SCENE_TUNNELS      = 9,  /* [06] Drainage Tunnels: Tomas's debt & breaker blueprints */
    MW_SCENE_MARKET       = 10, /* [07] Sunken Market: Canal bridge sweep */
    MW_SCENE_VOSS_YARA    = 11, /* [07] Sunken Market: Voss's envelope & Pip's patrol sheet */
    MW_SCENE_CLINIC       = 12, /* [08] East Salt Clinic: Sister Katja & Maren */
    MW_SCENE_OLDQUARTER   = 13, /* [09] Old Quarter: Yara's pre-Solis paper ballot boxes */
    MW_SCENE_DRYDOCK      = 14, /* [10] Deep Drydock 3: Soren & the sheared brass coupler */
    MW_SCENE_YARDS_AMBUS  = 15, /* [11] Cargo Yards: Container maze & crane flank */
    MW_SCENE_ACT2_COUNCIL = 16, /* [11] Cargo Yards: 04:10 squad huddle on the crate */
    /* Act III: The Conspiracy Fractures (Scenes 17..24) */
    MW_SCENE_BRAM         = 17, /* [12] Rust Foundry: Foreman Bram & Line 2 ore threat */
    MW_SCENE_NILA_CAGE    = 18, /* [12] Rust Foundry: Engineer Nila behind bars */
    MW_SCENE_SMELTER      = 19, /* [13] Smelter Yards: Tarek & Vaelor's substation bomb */
    MW_SCENE_SUBSTATION   = 20, /* [14] Substation Four: Route megawatts (2 of 3 busbars) */
    MW_SCENE_VANCE        = 21, /* [15] Customs House: Councilor Ilya Vance face-to-face */
    MW_SCENE_HALEN        = 22, /* [16] Railhead Depot: Commissar Halen & armored train */
    MW_SCENE_RAMPART      = 23, /* [17] Sea-Wall Rampart: Captain Dren's coastal radio */
    MW_SCENE_ACT3_DAWN    = 24, /* [17] Sea-Wall Rampart: 04:35 foghorn & Act IV vector */
    /* Act IV: The Apex & Dawn (Scenes 25..31) */
    MW_SCENE_BATTERY      = 25, /* [18] North Battery: Halen's garrison & pension clause */
    MW_SCENE_SPIRE        = 26, /* [19] Relay Spire: Splice & broadcast across the bay */
    MW_SCENE_SHARD        = 27, /* [20] Archive Vault: Archon Solis core confrontation */
    MW_SCENE_QUARANTINE   = 28, /* [21] Quarantine Lock: 05:00 sea-gate & Soren's launch */
    MW_SCENE_LIGHTHOUSE   = 29, /* [22] Lighthouse Point: Vance's final stand & serum vault */
    MW_SCENE_DREN_PIER    = 30, /* [23] Sky-Dock Pier: Dren at the ramp of Kestrel-9 */
    MW_SCENE_FINALE       = 31, /* [23] Sky-Dock Pier: 05:00 dawn resolution (9 endings!) */
    MW_SCENE_COUNT        = 32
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
    uint64_t    set_flag;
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

#define MW_LORE_COUNT 24u

typedef struct MwStoryState {
    int      scene_active;        /* 1 while displaying prologue or a triggered scene card */
    uint32_t active_scene;        /* MwSceneId (0..31) */
    uint32_t beat_in_scene;
    int      showing_outcome;
    char     outcome_title[64];
    char     outcome_prose[460];
    uint64_t flags;               /* 64-bit consequence bitmask */
    uint64_t scenes_done_mask;    /* 1ULL << MwSceneId */
    uint64_t lore_read_mask;      /* 1ULL << lore_idx (0..23) */
    uint8_t  ending_id;           /* MwEndingId */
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
uint32_t            mw_story_total_beats(void);
uint32_t            mw_story_scene_act(MwSceneId id);
const char         *mw_story_stance_label(int32_t autonomy);
MwEndingId          mw_story_resolve_ending(uint64_t flags, int captured);
const char         *mw_story_ending_title(MwEndingId eid);
const char         *mw_story_ending_prose(MwEndingId eid, uint64_t flags);
void                mw_story_flag_summary(uint64_t flags, char *buf, uint32_t buf_sz);
void                mw_story_scene_strap(MwSceneId id, const char **out_title, const char **out_sub, uint32_t *out_argb);
const char         *mw_story_scene_bark(MwSceneId id);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_STORY_H */
