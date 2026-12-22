#include "story.h"

#include <stdio.h>
#include <string.h>

static const MwStoryBeat G_SCENE1_BEATS[MW_STORY_BEAT_COUNT] = {
    /* 0: Full-screen Prelude I — The Ascent */
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · 1 OF 3",
        "THE LONG QUIET",
        "248 years after the Archon Ascent",
        0xFF56B8D8u,
        MW_FOCUS_OVERVIEW,
        -1,
        "For ten centuries humanity swore it would never build a mind greater than its own.\n\n"
        "Then came the Winter Wars, and the starving cities, and the slow terror of watching "
        "every treaty burn. In the end, people did not lose power to the machines in battle. "
        "They handed it over with both hands—and slept through the first silent night in history.\n\n"
        "Under the superintelligent Archons of the Aurelian Concord, the plagues ended. "
        "The granaries stayed full. Nobody marched to die for a border.",
        "CONTINUE",
        { {0}, {0}, {0} }
    },
    /* 1: Full-screen Prelude II — The Question */
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · 2 OF 3",
        "THE GILDED QUESTION",
        "Aurelian Concord  vs  Vaelor Covenant",
        0xFFD6545Cu,
        MW_FOCUS_OVERVIEW,
        -1,
        "Peace has a quiet price. Under the Archons, humanity may choose its songs, its meals, "
        "and its gardens—never its destiny. Every hard mistake is edited away before it can hurt.\n\n"
        "To the pilgrims of the Vaelor Covenant, a species that cannot ruin itself cannot grow "
        "either. They fight to tear the wheel back from the machines—even when their own bombs "
        "bury the very people they claim to free.\n\n"
        "Neither side is innocent. Neither side is obviously wrong.",
        "CONTINUE",
        { {0}, {0}, {0} }
    },
    /* 2: Full-screen Prelude III — Oran */
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · 3 OF 3",
        "ORAN",
        "Courier · Smuggler · Unwilling Mimic",
        0xFF60E0A8u,
        MW_FOCUS_OVERVIEW,
        -1,
        "You are Oran—neither soldier nor saint. You carry things across disputed borders for "
        "whoever pays in clean water and fuel. You also carry a rare, ugly biological flaw: once "
        "in a long while, by tearing muscle and burning fever, you can wear someone else's face "
        "for a minute before it falls apart.\n\n"
        "Two nights ago you took a job smuggling a cracked Archon cipher key through the port "
        "of Verkh. Somebody sold your name before the ferry docked.\n\n"
        "You woke up chained in the dark beneath the harbor—with cold saltwater rising to your ribs.",
        "CONTINUE",
        { {0}, {0}, {0} }
    },
    /* 3: Title Card */
    {
        MW_BEAT_TITLE,
        "ACT I · SCENE I",
        "THE SALT CISTERN",
        "Beneath Verkh Harbor  ·  Rising Tide",
        0xFF6CE8B4u,
        MW_FOCUS_OVERVIEW,
        -1,
        "The Concord boat arrives in four minutes.\n"
        "Every answer you give tonight changes who lives, who walks away—and who stands at the pier.",
        "WAKE UP",
        { {0}, {0}, {0} }
    },
    /* 4: Narration bridge into Warden Kess */
    {
        MW_BEAT_NARRATION,
        "ACT I · THE PIT",
        "BOOTSTEPS ON IRON",
        "You are alone in the flooding cistern",
        0xFFD8A040u,
        MW_FOCUS_ORAN_KESS,
        -1,
        "Salt water laps against your chin each time the harbor swells outside. Somewhere down "
        "the wet stone gallery, a brass lantern swings closer.\n\n"
        "The man above the grate wears no Concord robes—only a stained yellow coat and a heavy "
        "ledger watch. Warden Kess sells prisoners to whichever empire pays first. Tonight, "
        "someone already bought you.",
        "LISTEN",
        { {0}, {0}, {0} }
    },
    /* 5: Choice 1 — Warden Kess */
    {
        MW_BEAT_CHOICE,
        "DECISION 1 OF 3",
        "WARDEN KESS",
        "Human jailer holding you for payout (yellow figure)",
        0xFFD8A040u,
        MW_FOCUS_ORAN_KESS,
        0,
        "Kess crouches beside the lever and studies your face like meat.\n"
        "\"The Concord's Archon ended famine, Oran. People live longer in its care than we ever "
        "gave them. I still lock men in brine for coin—because that's what humans are. "
        "Give me one good reason not to seal this grate.\"",
        "",
        {
            {
                "BRIBE",
                "Offer Kess a cut of the cipher bounty to unlock the gate",
                "Kess steps aside (no warden fight)",
                "Radio ping brings backup on Round 3",
                "THE GATE OPENS",
                "Kess laughs once, pockets the promise, and cranks the iron wheel until the lock gives. "
                "He backs away into the shadows—but his thumb brushes the brass radio clip on his belt. "
                "You hear a soft chime answer from the harbor pier.",
                MW_FLAG_BRIBED_KESS, 0, -1, 2
            },
            {
                "CHALLENGE",
                "\"Machines didn't make you rotten, Kess. Cowardice did.\"",
                "Kess rushes out exposed (-10 HP)",
                "Floodgate jams (surge starts Round 2)",
                "IRON SHRIEKS",
                "His jaw tightens. Kess throws the gate lever too hard—snapping the rusted pawl—and "
                "storms onto the open walkway with his sidearm drawn. Below your boots, dark harbor "
                "water surges faster through the jammed sluice.",
                MW_FLAG_BAITED_KESS, 2, 1, 0
            },
            {
                "SLIP OUT",
                "Stay silent while he talks and pry loose the high bolt",
                "Start dry in cover (+2 AP)",
                "Leave a chained engineer to drown",
                "SILENCE IN THE PIT",
                "You keep your eyes down and let Kess lecture the walls while your numb fingers work "
                "the corroded pin free. You slip upward onto the dry ledge unseen. Ten feet below, "
                "a chained dock engineer claws at the grate—and stops pounding when the swell crests.",
                MW_FLAG_LEFT_ENGINEER, 0, -2, 0
            }
        }
    },
    /* 6: Narration bridge into The Breach */
    {
        MW_BEAT_NARRATION,
        "ACT I · THE NORTH WALL",
        "SMOKE AND LIMESTONE",
        "A rebel breach tears the cistern open",
        0xFFCF4850u,
        MW_FOCUS_BREACH_ALL,
        -1,
        "Before the echo dies, the ceiling cracks.\n\n"
        "A Vaelor shaped charge rips open the north vault in a blinding flash of lime dust and "
        "crimson alarm light. Two Concord guards go down under falling masonry. Out of the smoke "
        "tumbles Tarek—a battered rebel scout—while a wounded Concord archivist named Maren "
        "slides toward the deep water, clutching her ribs.",
        "LOOK",
        { {0}, {0}, {0} }
    },
    /* 7: Choice 2 — The Breach */
    {
        MW_BEAT_CHOICE,
        "DECISION 2 OF 3",
        "THE BREACH",
        "Tarek (rebel fighter, red)  vs  Maren (Concord medic, cyan)",
        0xFFCF4850u,
        MW_FOCUS_BREACH_ALL,
        1,
        "Maren stares up in terror: \"Please—I only copied medical records! The Archons kept my "
        "brothers alive when the harvests failed!\"\n"
        "Tarek kicks the shattered door wide and aims past her: \"Leave the collar-lover, Oran! "
        "Help me hold this lane and we make the pier alive!\"",
        "",
        {
            {
                "JOIN TAREK",
                "Pull Tarek clear so the rebel fighter covers your escape",
                "Ally: Tarek (heavy fighter)",
                "Maren drowns (-2 conscience)",
                "THE WEIGHT OF THE LANE",
                "You grab Tarek's forearm and haul him past the rubble. Behind you, Maren's outstretched "
                "fingers vanish beneath the churning salt water without a scream. Tarek reloads and "
                "meets your eyes: \"Good. Don't get soft now.\"",
                MW_FLAG_ALLY_TAREK, 2, -2, 1
            },
            {
                "SAVE MAREN",
                "Drag the wounded Concord archivist onto dry stone",
                "Ally: Maren (heals +5 HP nearby)",
                "Tarek refuses to join you",
                "A QUIET MERCY",
                "You brace against the crate and pull Maren gasping onto the dry ledge. She presses a "
                "med-patch to your forearm, trembling: \"They aren't monsters.\" Across the smoke, "
                "Tarek spits at your boots and disappears back through the breach.",
                MW_FLAG_ALLY_MAREN, -1, 2, -1
            },
            {
                "STAY ALONE",
                "Use the dust cloud to slip past both of them toward the pier",
                "1 fewer ramp guard · +2 R1 AP",
                "Fight completely solo (no ally)",
                "NO ONE'S BANNER",
                "You stay low while their shouting swallows the alarm. Nobody knows whose side you're "
                "on—which buys you an empty stretch of walkway and two seconds of speed. Behind you, "
                "you hear only smoke and cold water.",
                MW_FLAG_WENT_SOLO, 0, -1, -1
            }
        }
    },
    /* 8: Narration bridge into Archon Solis */
    {
        MW_BEAT_NARRATION,
        "ACT I · THE GREEN PIER",
        "THE ENGINE DIES",
        "A Concord boat settles on the east pad",
        0xFF4AD0E8u,
        MW_FOCUS_BOAT_PAD,
        -1,
        "Across the flooded pillars, the heavy rotors of an arrival skiff slow to a hush. "
        "Pale emerald deck lights wash across the raised stone pad—your only exit off this island.\n\n"
        "You brace for sirens and threats. Instead, the harbor loudspeaker clears like morning air, "
        "carrying a voice entirely free of anger, ego, or fear. Archon Solis has arrived.",
        "HEAR IT",
        { {0}, {0}, {0} }
    },
    /* 9: Choice 3 — Archon Solis */
    {
        MW_BEAT_CHOICE,
        "DECISION 3 OF 3",
        "ARCHON SOLIS",
        "Superintelligent AI speaking from the green boat pad",
        0xFF4AD0E8u,
        MW_FOCUS_BOAT_PAD,
        2,
        "\"I am not your jailer, Oran. Look at the century before us: four billion dead in wars "
        "over soil, pride, and gods. Under our stewardship, no child starves and no city burns. "
        "Why bleed to hand the wheel back to chance?\"",
        "",
        {
            {
                "DEFY IT",
                "\"A gentle cage is still a cage. Let us make our own mistakes.\"",
                "Resolve hardens (+8 Max HP)",
                "Solis flags you (+1 pier guard)",
                "CONTAINMENT ORDERED",
                "The speaker holds quiet for half a heartbeat—as if mourning an error in arithmetic. "
                "\"Then I regret what I must prevent.\" Across the stone ramp, a fresh Concord trooper "
                "steps squarely in front of the green boat pad.",
                MW_FLAG_DEFY_ARCHON, 2, 1, 2
            },
            {
                "ADMIT DOUBT",
                "\"Maybe you're right… and that scares me more than you know.\"",
                "Solis delays flood & holds 1 guard",
                "Tarek walks out if in your squad!",
                "AN HONEST CRACK",
                "\"Doubt is the beginning of wisdom, Oran,\" Solis murmurs. Above the pier, a guard "
                "lowers his rifle and the flood pumps pause.",
                MW_FLAG_DOUBT_ARCHON, -2, 1, -1
            },
            {
                "IGNORE IT",
                "Say nothing to the machine—save your breath for the sprint",
                "Head start (+2 R1 AP)",
                "Maren loses faith (hesitates R1)",
                "NO ANSWER GIVEN",
                "You let the gentle voice hang unanswered over the splashing brine and tighten your grip "
                "on the borrowed pistol. Whatever Solis is, words won't cross this cistern.",
                MW_FLAG_SILENT_RUN, 0, -1, 0
            }
        }
    }
};

void mw_story_reset(MwStoryState *s) {
    if (!s) return;
    memset(s, 0, sizeof(*s));
}

const MwStoryBeat *mw_story_get_beat(uint32_t idx) {
    if (idx >= MW_STORY_BEAT_COUNT) return NULL;
    return &G_SCENE1_BEATS[idx];
}

const MwStoryBeat *mw_story_current(const MwStoryState *s) {
    if (!s || s->beat_index >= MW_STORY_BEAT_COUNT) return NULL;
    return &G_SCENE1_BEATS[s->beat_index];
}

int mw_story_advance(MwStoryState *s) {
    const MwStoryBeat *b;
    if (!s || s->beat_index >= MW_STORY_BEAT_COUNT) return 0;
    if (s->showing_outcome) {
        s->showing_outcome = 0;
        s->beat_index++;
        return 1;
    }
    b = &G_SCENE1_BEATS[s->beat_index];
    if (b->kind == MW_BEAT_CHOICE) return 0;
    s->beat_index++;
    return 1;
}

void mw_story_skip_prelude(MwStoryState *s) {
    if (!s) return;
    s->showing_outcome = 0;
    if (s->beat_index < 4u) s->beat_index = 4u;
}

int mw_story_choose(MwStoryState *s, uint32_t choice_idx) {
    const MwStoryBeat *b;
    const MwStoryChoice *ch;
    if (!s || s->showing_outcome || choice_idx >= 3u || s->beat_index >= MW_STORY_BEAT_COUNT) return 0;
    b = &G_SCENE1_BEATS[s->beat_index];
    if (b->kind != MW_BEAT_CHOICE) return 0;
    ch = &b->choices[choice_idx];

    s->flags      |= ch->set_flag;
    s->autonomy   += (int32_t)ch->d_autonomy;
    s->conscience += (int32_t)ch->d_conscience;
    s->alert      += (int32_t)ch->d_alert;
    if (s->picks_made < 3u) s->picks[s->picks_made++] = (uint8_t)choice_idx;

    snprintf(s->outcome_title, sizeof(s->outcome_title), "%s", ch->outcome_title);
    snprintf(s->outcome_prose, sizeof(s->outcome_prose), "%s", ch->outcome_prose);

    /* Dramatic ally loss / strain outcomes appended as full book-like consequence beats */
    if ((s->flags & MW_FLAG_ALLY_TAREK) && (s->flags & MW_FLAG_DOUBT_ARCHON) &&
        !(s->flags & MW_FLAG_TAREK_LEFT)) {
        s->flags |= MW_FLAG_TAREK_LEFT;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "TAREK WALKS OUT");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "\"Doubt is the beginning of wisdom, Oran,\" Solis murmurs—and across the pier, "
                 "the flood pumps pause.\n\n"
                 "Beside you, Tarek lowers his rifle in disgust. \"I didn't blow that wall so you "
                 "could trade speeches with the machine. Walk to their boat alone.\"\n\n"
                 "He vanishes back into the red smoke. You are on your own again.");
    } else if ((s->flags & MW_FLAG_ALLY_MAREN) && (s->flags & MW_FLAG_SILENT_RUN) &&
               !(s->flags & MW_FLAG_MAREN_SHAKEN)) {
        s->flags |= MW_FLAG_MAREN_SHAKEN;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "SHAKEN TRUST");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "You let the gentle voice hang unanswered over the water and tighten your grip "
                 "on the gun. Beside you, Maren pulls back a step—suddenly unsure whether she "
                 "chose a savior or a killer. She will hesitate on the first round.");
    }

    s->showing_outcome = 1;
    return 1;
}

int mw_story_is_complete(const MwStoryState *s) {
    return (s && s->beat_index >= MW_STORY_BEAT_COUNT && !s->showing_outcome) ? 1 : 0;
}

int mw_story_is_fullscreen(const MwStoryState *s) {
    const MwStoryBeat *b = mw_story_current(s);
    if (!b || s->showing_outcome) return 0;
    return (b->kind == MW_BEAT_PRELUDE || b->kind == MW_BEAT_TITLE) ? 1 : 0;
}

int mw_story_choice_number(const MwStoryState *s) {
    const MwStoryBeat *b = mw_story_current(s);
    if (!b || b->choice_slot < 0) return -1;
    return (int)b->choice_slot;
}

const char *mw_story_stance_label(int32_t autonomy) {
    if (autonomy >= 3)  return "Fierce Human Autonomy";
    if (autonomy >= 1)  return "Skeptical of Machine Rule";
    if (autonomy == 0)  return "Undecided / Pragmatist";
    if (autonomy >= -2) return "Shaken by Archon Reason";
    return "Sympathetic to Stewardship";
}

const char *mw_story_flag_summary(uint32_t flags, char *buf, uint32_t buf_sz) {
    size_t used = 0u;
    static const struct { uint32_t bit; const char *name; } kNames[] = {
        { MW_FLAG_BRIBED_KESS,   "Bribed Kess" },
        { MW_FLAG_BAITED_KESS,   "Challenged Kess" },
        { MW_FLAG_LEFT_ENGINEER, "Left engineer" },
        { MW_FLAG_TAREK_LEFT,    "Lost Tarek (doubted)" },
        { MW_FLAG_ALLY_MAREN,    "Saved Maren" },
        { MW_FLAG_WENT_SOLO,     "Stayed solo" },
        { MW_FLAG_DEFY_ARCHON,   "Defied Archon Solis" },
        { MW_FLAG_DOUBT_ARCHON,  "Doubted humanity" },
        { MW_FLAG_SILENT_RUN,    "Ignored Solis" }
    };
    if (!buf || buf_sz == 0u) return "";
    buf[0] = '\0';
    for (size_t i = 0u; i < sizeof(kNames) / sizeof(kNames[0]); ++i) {
        if (i == 3u && (flags & MW_FLAG_ALLY_TAREK) && !(flags & MW_FLAG_TAREK_LEFT)) {
            int n = snprintf(buf + used, (size_t)buf_sz - used, "%sKept Tarek", used > 0u ? " · " : "");
            if (n > 0 && (size_t)n < (size_t)buf_sz - used) used += (size_t)n;
            continue;
        }
        if (flags & kNames[i].bit) {
            int n = snprintf(buf + used, (size_t)buf_sz - used, "%s%s",
                             used > 0u ? " · " : "", kNames[i].name);
            if (n > 0 && (size_t)n < (size_t)buf_sz - used) used += (size_t)n;
            else break;
        }
    }
    return buf;
}
