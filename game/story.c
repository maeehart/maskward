#include "story.h"

#include <stdio.h>
#include <string.h>

static const MwDialogueNode G_SCENE1_NODES[MW_STORY_NODE_COUNT] = {
    {
        "CHOICE 1/3 · THE FLOODGATE",
        "WARDEN KESS",
        "Corrupt jailer holding you in the pit (yellow figure)",
        0xFFD8A040u,
        MW_FOCUS_ORAN_KESS,
        "You are trapped chest-deep in a flooding cell. The rich machine-run Concord "
        "sent a boat to collect a stolen cipher key from you. Warden Kess wants to "
        "drown you early and take the payout himself. How do you buy time?",
        {
            {
                "DECEIVE",
                "Mimic his dead captain's voice through the grate to spook him",
                "-1 enemy guard",
                "Kess panicked and sent one guard away from the boat pad.",
                MW_FLAG_KESS_RATTLED,
                0, -1, 0
            },
            {
                "TAUNT",
                "Mock Kess for being terrified of his Concord bosses",
                "Kess rushes closer (-8 HP)",
                "Kess lost his temper and stormed off cover toward your pit.",
                MW_FLAG_KESS_ENRAGED,
                1, 0, 1
            },
            {
                "SNEAK",
                "Stay quiet and pry a rusted bolt off the cell gate",
                "Start in dry cover (+2 AP)",
                "You broke out early onto the dry walkway with extra AP.",
                MW_FLAG_BOLT_LOOSE,
                0, 0, 0
            }
        }
    },
    {
        "CHOICE 2/3 · THE EXPLOSION",
        "BROTHER TAREK",
        "Captured Vaelor rebel scout in the red cell (red figure)",
        0xFFCF4850u,
        MW_FOCUS_TAREK,
        "A bomb blasts open the north wall and red alarms light the room. "
        "A fellow prisoner—Tarek, a tough rebel fighter—hammers at his locked door. "
        "A Concord clerk is choking in the water nearby. You only have seconds:",
        {
            {
                "FREE TAREK",
                "Unlock Tarek's cell so he fights beside you",
                "+1 Ally fighter",
                "Tarek broke free — you now control BOTH Oran and Tarek!",
                MW_FLAG_TAREK_FREED,
                2, 0, 1
            },
            {
                "STEAL KEY",
                "Grab Kess's spare key and shapeshift into a guard's face",
                "Start DISGUISED (1 turn)",
                "You wear a guard's face! Enemies ignore you until you attack.",
                MW_FLAG_CIPHER_TAKEN,
                -1, 1, -1
            },
            {
                "SAVE CLERK",
                "Pull the drowning Concord clerk onto dry stone",
                "-1 enemy guard",
                "The clerk yelled for mercy — one ramp guard lowered his gun and fell back.",
                MW_FLAG_CLERK_SPARED,
                0, -1, 2
            }
        }
    },
    {
        "CHOICE 3/3 · THE BOAT OFFER",
        "ENVOY LYRA",
        "Concord spy arriving on the glowing green boat pad (right)",
        0xFF4AD0E8u,
        MW_FOCUS_BOAT_PAD,
        "A loudspeaker echoes off the wet stone from the green boat pad on the right: "
        "\"Hand over the cipher, shapeshifter. Join the Concord and live safe forever "
        "under our machines.\" What is your last answer before the fight starts?",
        {
            {
                "DEFY HER",
                "\"Never. Better a rough escape than a gilded cage.\"",
                "+10 Max HP",
                "Your resolve hardened — Oran starts tougher (+10 Max HP).",
                MW_FLAG_DEFIANT_OATH,
                1, 1, 1
            },
            {
                "RUN SOLO",
                "\"I serve neither side — only getting off this rock.\"",
                "+2 Max AP (faster)",
                "Travel light and sprint for the green boat pad (+2 Max AP).",
                MW_FLAG_FREE_AGENT,
                0, -1, 0
            },
            {
                "STALL HER",
                "\"Keep talking. Buy me one more breath.\"",
                "+1 SHIFT disguise charge",
                "You banked an extra Mimic disguise pulse (+1 SHIFT charge).",
                MW_FLAG_STALLED_LYRA,
                0, 1, 0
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
    s->flags             |= ch->set_flag;
    s->covenant_trust    += (int32_t)ch->d_covenant;
    s->concord_suspicion += (int32_t)ch->d_concord;
    s->humanity          += (int32_t)ch->d_humanity;
    if (s->picks_made < 3u) {
        s->picks[s->picks_made++] = (uint8_t)choice_idx;
    }
    s->node_index++;
    if (out_feedback) *out_feedback = ch->consequence;
    return 1;
}

int mw_story_is_complete(const MwStoryState *s) {
    return (s && s->node_index >= MW_STORY_NODE_COUNT) ? 1 : 0;
}

const char *mw_story_flag_summary(uint32_t flags, char *buf, uint32_t buf_sz) {
    size_t used = 0u;
    static const struct { uint32_t bit; const char *name; } kNames[] = {
        { MW_FLAG_KESS_RATTLED, "Scared Kess (-1 guard)" },
        { MW_FLAG_KESS_ENRAGED, "Baited Kess (-8 HP)" },
        { MW_FLAG_BOLT_LOOSE,   "Broke gate early (+2 AP)" },
        { MW_FLAG_TAREK_FREED,  "Freed Tarek (+1 ally)" },
        { MW_FLAG_CIPHER_TAKEN, "Disguised start" },
        { MW_FLAG_CLERK_SPARED, "Saved clerk (-1 guard)" },
        { MW_FLAG_DEFIANT_OATH, "Defied Lyra (+10 HP)" },
        { MW_FLAG_FREE_AGENT,   "Solo runner (+2 Max AP)" },
        { MW_FLAG_STALLED_LYRA, "Stalled Lyra (+1 SHIFT)" }
    };
    if (!buf || buf_sz == 0u) return "";
    buf[0] = '\0';
    for (size_t i = 0u; i < sizeof(kNames) / sizeof(kNames[0]); ++i) {
        if (flags & kNames[i].bit) {
            int n = snprintf(buf + used, (size_t)buf_sz - used, "%s%s",
                             used > 0u ? " · " : "", kNames[i].name);
            if (n > 0 && (size_t)n < (size_t)buf_sz - used) used += (size_t)n;
            else break;
        }
    }
    return buf;
}
