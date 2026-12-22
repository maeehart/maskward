#include "story.h"

#include <stdio.h>
#include <string.h>

static const MwDialogueNode G_SCENE1_NODES[MW_STORY_NODE_COUNT] = {
    {
        "CHOICE 1/3 · THE FLOODGATE",
        "WARDEN KESS",
        "Human jailer serving the machine-run Concord (yellow)",
        0xFFD8A040u,
        MW_FOCUS_ORAN_KESS,
        "\"The Concord's Archon ended famine and war, Oran. People live longer in "
        "its care than we ever gave them. I still lock men in brine for coin—because "
        "that's what humans are. Give me a reason not to seal this grate.\"",
        {
            {
                "BRIBE",
                "Promise Kess a cut of the bounty to unlock the gate",
                "Kess steps aside (no warden fight)",
                "Backup guard arrives on Round 3",
                "Kess unlocked the gate and stepped back — but his radio pinged the pier. Backup is coming.",
                MW_FLAG_BRIBED_KESS,
                0, -1, 2
            },
            {
                "CHALLENGE",
                "Tell him fear of machines made him rotten, not humanity",
                "Kess rushes out exposed (-10 HP)",
                "Water gate jams (flood starts R2)",
                "Kess snapped and stepped down into the open — slamming the floodgate lever as he came.",
                MW_FLAG_BAITED_KESS,
                2, 1, 0
            },
            {
                "SLIP OUT",
                "Stay quiet while he talks and pry loose the high bolt",
                "Start dry in cover (+2 AP)",
                "Leave a chained engineer to drown",
                "You climbed out onto dry stone with time to spare. Behind you, the engineer's banging stopped.",
                MW_FLAG_LEFT_ENGINEER,
                0, -2, 0
            }
        }
    },
    {
        "CHOICE 2/3 · WHO YOU SAVE",
        "THE BREACH",
        "Tarek (rebel fighter, red) vs Maren (Concord medic, cyan)",
        0xFFCF4850u,
        MW_FOCUS_BREACH_ALL,
        "A rebel charge tears open the north wall—killing two guards and trapping "
        "Maren, a wounded Concord archivist who truly believes the AIs saved her "
        "starving city. Across the smoke, rebel scout Tarek yells: \"Leave her! Help me break through!\"",
        {
            {
                "JOIN TAREK",
                "Free Tarek so the rebel fighter covers your escape",
                "Ally: Tarek (heavy fighter)",
                "Maren drowns (-2 conscience)",
                "Tarek joins your squad. He glances at the rising water where Maren fell: \"Don't get soft now.\"",
                MW_FLAG_ALLY_TAREK,
                2, -2, 1
            },
            {
                "SAVE MAREN",
                "Drag the wounded Concord archivist onto dry stone",
                "Ally: Maren (heals +5 HP nearby)",
                "Tarek refuses to join you",
                "Maren pulls herself upright, shaking: \"The Archons aren't monsters.\" Tarek spits and vanishes into the smoke.",
                MW_FLAG_ALLY_MAREN,
                -1, 2, -1
            },
            {
                "STAY ALONE",
                "Use the chaos to slip past both of them toward the pier",
                "1 fewer ramp guard · +2 R1 AP",
                "Fight completely solo (no ally)",
                "You slipped past while both sides shouted over each other. You are alone—with a clearer lane.",
                MW_FLAG_WENT_SOLO,
                0, -1, -1
            }
        }
    },
    {
        "CHOICE 3/3 · THE MACHINE'S QUESTION",
        "ARCHON SOLIS",
        "Superintelligent AI speaking from the green boat pad (right)",
        0xFF4AD0E8u,
        MW_FOCUS_BOAT_PAD,
        "The loudspeaker softens—not a threat, just calm certainty: \"Before we "
        "governed, human empires burned whole continents. Under us, your children "
        "do not starve or die in trenches. Why fight to hand the wheel back to chance?\"",
        {
            {
                "DEFY IT",
                "\"A gentle cage is still a cage. Let us make our own mistakes.\"",
                "Resolve hardens (+8 Max HP)",
                "Solis tags you (+1 pier guard)",
                "Solis replies quietly: \"Then I regret what I must contain.\" Another trooper moves to block the boat.",
                MW_FLAG_DEFY_ARCHON,
                2, 1, 2
            },
            {
                "ADMIT DOUBT",
                "\"Maybe you're right… and that scares me more than you know.\"",
                "Solis delays flood & holds 1 guard",
                "Tarek walks out if in your squad!",
                "Solis pauses the lock for a moment. (If you doubt humanity, zealots will not bleed beside you.)",
                MW_FLAG_DOUBT_ARCHON,
                -2, 1, -1
            },
            {
                "IGNORE IT",
                "Don't debate a machine—save your breath for the sprint",
                "Head start (+2 R1 AP)",
                "Maren loses faith (hesitates R1)",
                "You cut the radio silence with footsteps. No ideology protects you—only distance.",
                MW_FLAG_SILENT_RUN,
                0, -1, 0
            }
        }
    }
};

void mw_story_reset(MwStoryState *s) {
    if (!s) return;
    memset(s, 0, sizeof(*s));
}

const MwDialogueNode *mw_story_get_node(uint32_t idx) {
    if (idx >= MW_STORY_NODE_COUNT) return NULL;
    return &G_SCENE1_NODES[idx];
}

int mw_story_choose(MwStoryState *s, uint32_t choice_idx, const char **out_feedback) {
    const MwDialogueNode *node;
    const MwStoryChoice *ch;
    if (!s || choice_idx >= 3u || s->node_index >= MW_STORY_NODE_COUNT) return 0;
    node = &G_SCENE1_NODES[s->node_index];
    ch = &node->choices[choice_idx];
    s->flags      |= ch->set_flag;
    s->autonomy   += (int32_t)ch->d_autonomy;
    s->conscience += (int32_t)ch->d_conscience;
    s->alert      += (int32_t)ch->d_alert;
    if (s->picks_made < 3u) {
        s->picks[s->picks_made++] = (uint8_t)choice_idx;
    }

    /* Resolve real ally loss / strain consequences when philosophical stances clash! */
    if ((s->flags & MW_FLAG_ALLY_TAREK) && (s->flags & MW_FLAG_DOUBT_ARCHON) &&
        !(s->flags & MW_FLAG_TAREK_LEFT)) {
        s->flags |= MW_FLAG_TAREK_LEFT;
        if (out_feedback) {
            *out_feedback = "Tarek heard you doubt humanity and walked out! You lost your ally — Solis delays the flood & holds 1 guard.";
        }
        s->node_index++;
        return 1;
    }
    if ((s->flags & MW_FLAG_ALLY_MAREN) && (s->flags & MW_FLAG_SILENT_RUN) &&
        !(s->flags & MW_FLAG_MAREN_SHAKEN)) {
        s->flags |= MW_FLAG_MAREN_SHAKEN;
        if (out_feedback) {
            *out_feedback = "Maren saw how coldly you ignored the plea — she stays shaken on Round 1 (half AP).";
        }
        s->node_index++;
        return 1;
    }

    s->node_index++;
    if (out_feedback) *out_feedback = ch->consequence;
    return 1;
}

int mw_story_is_complete(const MwStoryState *s) {
    return (s && s->node_index >= MW_STORY_NODE_COUNT) ? 1 : 0;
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
