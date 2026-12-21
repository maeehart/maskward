#include "story.h"

#include <stdio.h>
#include <string.h>

static const MwDialogueNode G_SCENE1_NODES[MW_STORY_NODE_COUNT] = {
    {
        "I · THE RISING GATE",
        "WARDEN KESS",
        0xFFD8A040u,
        "Brine climbs past your knees inside Verkh's salt cistern. Above the grate, "
        "Kess checks his seal-watch. \"The Archon skiff drops in four minutes, mimic. "
        "Give me one reason I shouldn't lock the shutter and let the tide collect.\"",
        {
            {
                "DECEIVE",
                "Throw the dead dock-captain's voice through the grate",
                "Kess blanches and calls off his pad guard. (-1 Trooper)",
                MW_FLAG_KESS_RATTLED,
                0, -1, 0
            },
            {
                "DEFY",
                "Mock Kess's terror of the Aurelian Concord",
                "Kess storms closer off cover, reckless and bruised. (-8 Kess HP)",
                MW_FLAG_KESS_ENRAGED,
                1, 0, 1
            },
            {
                "OBSERVE",
                "Stay silent and worry the corroded sluice bolt loose",
                "You slip into cover early with a burst of momentum. (+2 R1 AP)",
                MW_FLAG_BOLT_LOOSE,
                0, 0, 0
            }
        }
    },
    {
        "II · THE BREACH",
        "BROTHER TAREK",
        0xFFCF4850u,
        "A dry concussion splits the north vault. Crimson alarms wash the wet limestone. "
        "In the alcove cell, a tall obsidian-armored pilgrim wrenches at his latch: "
        "\"Speak the salt-name, shapeshifter—or take the cipher and leave me to drown.\"",
        {
            {
                "ALLY",
                "Call the Vaelor passphrase and trip Tarek's latch",
                "Tarek breaks free and joins your escape squad. (+1 Ally)",
                MW_FLAG_TAREK_FREED,
                2, 0, 1
            },
            {
                "PRAGMATIC",
                "Snatch Kess's cipher key and wear a guard's face",
                "Mimic veil active! Enemies ignore you until provoked.",
                MW_FLAG_CIPHER_TAKEN,
                -1, 1, -1
            },
            {
                "MERCY",
                "Drag the choking Concord clerk onto the dry stone",
                "The envoy's vanguard hesitates at the ramp. (-1 Guard)",
                MW_FLAG_CLERK_SPARED,
                0, -1, 2
            }
        }
    },
    {
        "III · THE ARCHON'S OFFER",
        "ENVOY LYRA",
        0xFF4AD0E8u,
        "A calm voice drifts over the pier horn as skiff lamps slice the spray: "
        "\"Oran of no house. Hand over the key. The machines can mend your bones, "
        "still your storms, and give you a quiet garden forever.\"",
        {
            {
                "COVENANT",
                "\"Better a rough grave than a gilded cage.\"",
                "Resolve hardens against the Archon offer. (+10 Max HP)",
                MW_FLAG_DEFIANT_OATH,
                1, 1, 1
            },
            {
                "DRIFTER",
                "\"I sell to neither empire—only to the tide.\"",
                "Travel light and run for the pier. (+2 Max AP)",
                MW_FLAG_FREE_AGENT,
                0, -1, 0
            },
            {
                "STALL",
                "\"Keep talking, pawn. Buy me one more breath.\"",
                "You bank another pulse for your stolen face. (+1 Shift Charge)",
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
        { MW_FLAG_KESS_RATTLED, "Rattled Kess" },
        { MW_FLAG_KESS_ENRAGED, "Enraged Kess" },
        { MW_FLAG_BOLT_LOOSE,   "Prized Bolt" },
        { MW_FLAG_TAREK_FREED,  "Freed Tarek" },
        { MW_FLAG_CIPHER_TAKEN, "Stole Cipher" },
        { MW_FLAG_CLERK_SPARED, "Spared Clerk" },
        { MW_FLAG_DEFIANT_OATH, "Refused Concord" },
        { MW_FLAG_FREE_AGENT,   "Unbound" },
        { MW_FLAG_STALLED_LYRA, "Stalled Lyra" }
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
