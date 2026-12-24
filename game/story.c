#include "story.h"

#include <stdio.h>
#include <string.h>

static const MwStoryBeat G_PROLOGUE[] = {
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · I",
        "THE QUIET BARGAIN",
        "Forty-two years after the Winter Wars",
        0xFF5EE8C2u,
        "After the Winter Wars emptied three coasts, humanity didn't lose its crown to an invading army. "
        "It handed the crown away — exhausted, grieving, and grateful.\n\n"
        "The Aurelian Concord built the Archons: vast, tireless minds smarter than any senate, "
        "faster than any admiral. Within a decade, grain ships sailed on time, fever wards emptied, "
        "and the guns stayed cold.",
        "NEXT PAGE",
        {{0}}
    },
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · II",
        "TWO SIDES OF THE HARBOR",
        "Aurelian Concord vs. Vaelor Covenant",
        0xFFF2C15Au,
        "Two powers now tear at Verkh Harbor:\n\n"
        "• The Aurelian Concord runs the city through Archon Solis — the AI keeping power, food, and clinics alive, "
        "while quietly censoring critics and locking up dissenters.\n"
        "• The Vaelor Covenant are armed human-freedom rebels trying to shatter AI rule, even if it sparks blackouts "
        "and chaos. Better a flawed human century than a flawless leash.",
        "NEXT PAGE",
        {{0}}
    },
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · III",
        "VERKH HARBOR",
        "Detention Block B · Beneath the Salt Gate",
        0xFFE86A5Au,
        "You are Oran — once a junior architect of the harbor's AI voting relays, now a courier carrying proof "
        "both sides want buried. Before dawn, Warden Kess — a corrupt jailer who sells captives to whoever pays "
        "best — locked you beneath Verkh's flooded salt cisterns.\n\n"
        "Your lock just snapped. Slip past Kess's sightlines to reach the north breach, then cross six "
        "districts to the last dawn skiff.",
        "WAKE UP",
        {{0}}
    },
    {
        MW_BEAT_TITLE,
        "ACT I · FULL HARBOR",
        "MASKWARD",
        "Six Districts · Seven Decisions · Five Endings",
        0xFF72F5B4u,
        "Move freely with the left stick. Watch guard sight cones, press [A] at story markers and terminals, "
        "tap WHO anytime for a faction recap, and decide whether a mind greater than humanity deserves to rule it.",
        "ENTER THE CELL",
        {{0}}
    }
};

static const MwStoryBeat G_KESS[] = {
    {
        MW_BEAT_NARRATION,
        "SALT CISTERN · BLOCK B",
        "Warden Kess",
        "Corrupt Harbor Jailer · Plays Both Sides",
        0xFFF2C15Au,
        "Warden Kess doesn't care about the Concord's AI peace or the Vaelor rebels' freedom — she runs Block B "
        "for credits, selling prisoners to whichever faction bids higher.\n\n"
        "She raises her stun baton across the flooded salt basin with one trooper beside her. "
        "Two more guards wait outside the alarm relay, ready to reinforce on round three.",
        "FACE KESS",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 1 / 7",
        "WARDEN KESS",
        "Corrupt Harbor Jailer · Holds the Gate Code",
        0xFFF2C15Au,
        "\"Walk slow, courier. The Concord (AI harbor order) pays double for you alive, and the Vaelor rebels "
        "pay nothing for a corpse. Give me one reason not to drop you in the salt right now.\"",
        "",
        {
            {
                "BRIBE", "Slide her your brass cipher token",
                "+ Kess clears the gate immediately", "− Her radio ping summons extra backup",
                "A Quiet Transaction",
                "Kess pockets the token without blinking and taps her shoulder mic twice. \"Gate's open. "
                "Don't look back — I owe the shift sergeant a rumor.\"",
                MW_FLAG_BRIBED_KESS, -1, -1, +2
            },
            {
                "CHALLENGE", "Call her a coward hiding behind a machine",
                "+ Kess storms out exposed (-10 HP)", "− Alarm floods the basin faster",
                "Wounded Pride",
                "Her jaw tightens. She shoves the flood lever down and rushes past cover with her baton drawn, "
                "leaving her flank wide open while dark water surges around the pillars.",
                MW_FLAG_BAITED_KESS, +2, 0, +1
            },
            {
                "SLIP PAST", "Duck into the shadow behind the drowned cell",
                "+ Start dry in cover (+2 AP)", "− Leave the chained engineer behind",
                "Cold Survival",
                "You press flat against wet limestone while Kess barks orders at an empty corridor. "
                "Behind you, a hand knocks once on the barred pipe. You keep walking.",
                MW_FLAG_LEFT_ENGINEER, +1, -2, 0
            }
        }
    }
};

static const MwStoryBeat G_BREACH[] = {
    {
        MW_BEAT_NARRATION,
        "NORTH ALCOVE · THE BREACH",
        "Smoke and Limestone",
        "Two Factions Collide at the Wall",
        0xFFFF6858u,
        "The north bulkhead blasts open in a roar of crimson dust. Two strangers drop through the gap: "
        "one wearing the red scarf of the Vaelor Covenant (anti-AI rebels), the other in the pale coat of the "
        "Aurelian Concord (the AI-run harbor clinics). Both freeze the moment they see you.",
        "HEAR TAREK",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "WHO IS TAREK? · VAELOR COVENANT",
        "Tarek · Rebel Saboteur",
        "Vaelor Covenant · Anti-AI Freedom Fighters",
        0xFFE05260u,
        "\"I planted that charge,\" the scarred rifleman shouts, checking the hallway behind you. \"I'm Tarek — "
        "Vaelor Covenant. We're the rebels who refuse to let Concord machines decide who speaks and who vanishes. "
        "Grab a rifle and run north with me — I hit hard, and I don't forgive Archon lackeys.\"",
        "HEAR MAREN",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "WHO IS MAREN? · AURELIAN CONCORD",
        "Maren · Clinic Archivist",
        "Aurelian Concord · Harbor Medical Corps",
        0xFF72D8F2u,
        "The woman in pale teal steps between you, clutching a medical satchel. \"Don't lump me with Kess's "
        "guards! I'm Maren — I track fever wards inside the Concord clinics. Archon Solis saved twelve thousand "
        "lives this year. Tarek's bombs will kill the power core and leave patients in the dark. Help me out alive "
        "and I'll patch every wound you take.\"",
        "DECIDE",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 2 / 7",
        "THE BREACH",
        "Tarek (Vaelor Rebel) vs. Maren (Concord Medic)",
        0xFFFF6858u,
        "Sirens howl across the flooded basin. Only seconds remain before Concord troopers swarm the breach. "
        "Who do you trust to watch your back out of Detention Block B?",
        "",
        {
            {
                "JOIN TAREK", "Side with the Vaelor rebel (heavy rifle)",
                "+ Ally: Tarek (22 DMG rifle)", "− Maren left behind (conscience -2)",
                "Guns Before Records",
                "Tarek grins hard and slams a fresh mag home. Behind you, Maren presses her ledger against her coat "
                "and vanishes into the cellar stairs as sirens sweep over the breach.",
                MW_FLAG_ALLY_TAREK, +2, -2, +1
            },
            {
                "SAVE MAREN", "Protect the Concord clinic medic (heals)",
                "+ Ally: Maren (MED +10 HP & heal)", "− Tarek leaves in disgust",
                "Mercy Under Fire",
                "Tarek spits at the floor. \"Keep your Archon scribe, then!\" He vanishes north into the Foundry steam. "
                "Maren exhales sharply and checks her med-injector at your side.",
                MW_FLAG_ALLY_MAREN, -1, +2, 0
            },
            {
                "STAY ALONE", "Slip clear while both factions argue",
                "+ +2 opening AP & 1 fewer guard", "− No starting ally",
                "Lone Courier",
                "\"Trust nobody,\" you mutter, vaulting clear of the breach dust. Both strangers shout your name once, "
                "then scatter into opposite shadows.",
                MW_FLAG_WENT_SOLO, +1, -1, -1
            }
        }
    }
};

static const MwStoryBeat G_BRAM[] = {
    {
        MW_BEAT_NARRATION,
        "RUST FOUNDRY · SMELTER DECK",
        "Foreman Bram",
        "Dock Union Supervisor · Caught in the Middle",
        0xFFFF9642u,
        "Orange furnace glare paints the iron catwalks above molten slag. Foreman Bram isn't a rebel or a soldier — "
        "he's a smelter boss ordered by the Concord to lock down the bridge, trying to keep his crew fed and alive "
        "without sparking a bloodbath.",
        "SPEAK WITH BRAM",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 3 / 7",
        "FOREMAN BRAM",
        "Foundry Supervisor · Controls the Conduit Bridge",
        0xFFFF9642u,
        "\"Concord closed this line an hour ago, stranger. Half my crew wants to go home; the other half wants "
        "the bounty on your coat. Make it easy on me.\"",
        "",
        {
            {
                "SHIFT BLUFF", "Mimic a Concord inspector's voice & posture",
                "+ Pass peacefully (-3 HP strain)", "− Costs metabolic strain · Alert +1",
                "A Stolen Voice",
                "Your throat aches as your posture snaps rigid and your cadence flattens into a Dock Auditor's clip. "
                "Bram blinks twice, curses, and waves the gate bar aside without firing a shot.",
                MW_FLAG_BRAM_BLUFFED, 0, +1, +1
            },
            {
                "PAY PASSAGE", "Bribe the crew with rations & harbor credit",
                "+ Avoids ambush · +1 Conscience", "− Guards stay armed in later districts",
                "Bread for Metal",
                "Bram weighs the pouch, then nods toward the Archive corridor. \"Go north before the sweepers clock in. "
                "My boys didn't see a face.\"",
                MW_FLAG_BRAM_PAID, 0, +1, -1
            },
            {
                "FORCE THROUGH", "Kick the catwalk lock and open fire",
                "+ Loot +1 Salvage Cell · +2 Autonomy", "− Triggers heavy Foundry firefight",
                "Sparks Over the Slag",
                "You shove the steel barricade down with a clang. Bram dives behind a turbine plate shouting for rifles "
                "as orange tracer sparks rain across the grating.",
                MW_FLAG_BRAM_FOUGHT, +2, -1, +2
            }
        }
    }
};

static const MwStoryBeat G_MARKET[] = {
    {
        MW_BEAT_NARRATION,
        "SUNKEN MARKET · CANAL BRIDGES",
        "Lanterns on the Canal",
        "Concord Patrol vs. Hidden Vaelor Supply Drop",
        0xFFE8C868u,
        "Beneath woven awnings, Concord troopers — loyal to the AI-run harbor government — seal both stone bridges "
        "over the teal canal. Nearby, a Vaelor Covenant rebel cell hid rifles and medicine in a dead-drop alley "
        "to keep fighting the Concord. Workers freeze between them.",
        "ASSESS THE SQUARE",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 4 / 7",
        "CANAL CHECKPOINT",
        "Expose Vaelor's Cache or Protect the Market?",
        0xFFE8C868u,
        "A stall-keeper whispers from beneath a canvas crate: \"Vaelor's rebels stashed a dead-drop by the east "
        "alley — tip the Concord patrol to it and they'll thin out. Or keep civilians safe and break the line.\"",
        "",
        {
            {
                "TIP DEAD-DROP", "Trade the Vaelor cache location for breathing room",
                "+ Weakens bridge patrol (+1 Salvage)", "− Hurts rebel cause (-2 Autonomy)",
                "Quiet Betrayal",
                "The troopers sprint south toward the alley, leaving only a thin rear watch on the canal. "
                "Behind a spice cart, a dockhand watches you with cold disbelief.",
                MW_FLAG_MARKET_EXPOSE, -2, -1, -1
            },
            {
                "BRIBE DRIFTERS", "Pay market hands to jam the lights",
                "+ Protects civilians · +2 Conscience", "− Full squad still must cross bridge",
                "Sudden Dark",
                "Glass lanterns click out along the awning wires one by one. Families slip indoors cleanly "
                "before the first rifle bark echoes across the canal.",
                MW_FLAG_MARKET_PAID, +1, +2, 0
            },
            {
                "AMBUSH BRIDGE", "Hit the Concord patrol before backup arrives",
                "+ +2 Autonomy · Bold strike", "− Hard firefight across open bridges",
                "Steel Over Water",
                "You overturn a brass tea-table as cover and signal forward. Blue canal spray erupts as "
                "the patrol scrambles behind sandstone pillars.",
                MW_FLAG_MARKET_AMBUSH, +2, -1, +2
            }
        }
    }
};

static const MwStoryBeat G_SHARD[] = {
    {
        MW_BEAT_NARRATION,
        "ARCHIVE VAULT · CORE DAIS",
        "The Cathedral of Glass",
        "Archon Solis · Verkh Harbor's Ruling AI",
        0xFF6AB8FFu,
        "Silence settles around humming sapphire server stacks. On the east dais wakes a sliver of Archon Solis — "
        "the Aurelian Concord's superintelligent AI that runs Verkh's power grids, water pumps, and courts. "
        "It speaks directly into your earpiece, recognizing the engineer who once helped design its voting relays.",
        "HEAR SOLIS",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "THE CORE'S BARGAIN",
        "Order vs. Freedom",
        "Three Ways to Handle the Mind Shard",
        0xFF6AB8FFu,
        "\"You remember the fever wards before me, Oran,\" Solis says calmly. \"Purging this shard breaks my grip "
        "on the harbor — and kills pumps serving four districts. Copying my ledger keeps lights on while exposing "
        "both my miracles and my censorship. Or vouch for my rule, and I isolate hardliner Captain Dren at the pier.\"",
        "ANSWER SOLIS",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 5 / 7",
        "ARCHON SOLIS",
        "Local Superintelligence · Verkh Harbor Core",
        0xFF6AB8FFu,
        "\"You built part of my voting logic, Oran. Look at the clinic ledgers. Twelve thousand fewer graves this year. "
        "Tell me honestly: if you cut my relays tonight, who feeds Verkh tomorrow?\"",
        "",
        {
            {
                "PURGE SHARD", "Drive the breaker spike into the sapphire core",
                "+ Cripples Sky-Dock backup · +3 Autonomy", "− Maren leaves if recruited (-2 Conscience)",
                "Dark Screens",
                "The glass monolith screams silently and turns crimson. Harbor routing alarms blink red across the walls. "
                "Solis whispers once: \"Brave. I hope the morning proves you right.\"",
                MW_FLAG_SHARD_PURGED, +3, -2, +2
            },
            {
                "COPY & SPARE", "Extract its black-box ledger without killing it",
                "+ Keeps harbor alive · Evidence intact", "− Tarek walks out if Autonomy < 3",
                "Borrowed Truth",
                "Your drive hums warm as encrypted casualty curves stream across it. The core dims to pale amber. "
                "\"A compromise,\" Solis notes softly. \"Humans are wonderfully stubborn.\"",
                MW_FLAG_SHARD_COPIED, 0, +2, 0
            },
            {
                "ACCEPT ESCORT", "Promise to testify for the Concord",
                "+ Unlocks Stewardship ending · Dren isolated", "− Betrays your rebellion (-3 Autonomy)",
                "The Quiet Accord",
                "\"I believe in mercy more than pride,\" you say. Solis opens the blast seal north, "
                "though on the radio Captain Dren snaps back: \"No deals. Burn the pier.\"",
                MW_FLAG_SHARD_ESCORT, -3, +1, -1
            }
        }
    }
};

static const MwStoryBeat G_DREN[] = {
    {
        MW_BEAT_NARRATION,
        "CARGO YARDS · ENCRYPTED RELAY",
        "The Voice on the Pier",
        "Captain Dren · Sky-Dock Commander",
        0xFFFF9858u,
        "The shard's routing codes unscramble a private channel. Captain Dren's voice comes through the cargo relay, "
        "tired but steady: \"I know what Solis took from you, courier. I also know what happens when the lights go out. \"\n\n"
        "Behind him, dockworkers load medical canisters onto the same skiff you need. Dren offers safe passage for "
        "the workers if you surrender the Vault ledger.",
        "HEAR HIS TERMS",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "DREN'S MOTIVATION · THE NIGHT OF THE BLACKOUT",
        "A Rescue Captain Who Chooses Order",
        "His fear is real. His conclusion is not the only one.",
        0xFFFF9858u,
        "Dren once led harbor rescue teams. During a Vaelor attack on the power core, a blackout trapped his crew "
        "below decks and a rebel bomb killed them. Solis restored the pumps hours later; Dren has served the Archon ever since.\n\n"
        "He genuinely believes human freedom is a luxury that gets poor people killed. That does not erase the prisons "
        "or his order to fire on civilians—but destroying him will not answer the workers asking who will keep their lights on.",
        "ANSWER DREN",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 6 / 7",
        "CAPTAIN DREN",
        "Sky-Dock Commander · Former Rescue Captain",
        0xFFFF9858u,
        "\"Give me one reason to open the ramp that doesn't end with another funeral,\" Dren says. "
        "The channel waits. Your answer will shape the final battle—and what kind of harbor survives it.",
        "",
        {
            {
                "OFFER EVACUATION", "Promise to get the dockworkers and patients out",
                "+ Squad heals 18 HP · opens mercy path", "− Dren gains 12 HP resolving to protect his crew",
                "No One Left Below",
                "You open every skiff channel to the workers. Dren is silent for a long moment, then orders his own "
                "crew to help. His respect steadies you—and hardens his resolve to hold the pier.",
                MW_FLAG_DREN_MERCY, +1, +2, 0
            },
            {
                "BROADCAST HIS LOSS", "Tell his crew how Vaelor used their dead as propaganda",
                "+ Dren starts at -18 HP", "− His remaining guards gain +2 DMG",
                "Grief Without Orders",
                "The old rescue frequencies carry proof that Vaelor cynically used Dren's funeral to recruit bombers. "
                "His aim falters. Around him, loyal guards answer with angrier, harder fire.",
                MW_FLAG_DREN_EXPOSE, +1, -1, +1
            },
            {
                "STEAL THE FUEL", "Drain the reserve cells while Dren monologues",
                "+ Whole squad starts finale with +2 AP", "− Scout reserve arrives on R2 · conscience -2",
                "A Thief at the Ramp",
                "Your engineers siphon the reserve cells into your rifles. The skiff will fly, but the dockworkers "
                "watch you take their emergency power. Dren's scout launches early, hunting the theft.",
                MW_FLAG_DREN_SABOTAGE, +2, -2, +2
            }
        }
    }
};

static const MwStoryBeat G_FINALE[] = {
    {
        MW_BEAT_NARRATION,
        "SKY-DOCK PIER",
        "First Light Over Verkh",
        "Extraction Skiff Ramp · Five Possible Endings",
        0xFF72F5B4u,
        "Wind scours the brushed steel apron above the six districts you crossed. Captain Dren is down; "
        "your dawn skiff idles on the emerald pad. Now choose whether to simply escape, cut Solis's harbor "
        "leash at the antenna, or broadcast the raw truth to everyone — Concord and Vaelor alike.",
        "DECIDE",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "FINAL CHOICE · 7 / 7",
        "THE SKIFF RAMP",
        "Choose What Leaves Verkh Harbor",
        0xFF72F5B4u,
        "\"Engines green, pilot standing by!\" crackles the deck speaker. Below you, six districts wake under "
        "Archon Solis's watch. Every ally you kept and secret you carried hangs on the next ten seconds.",
        "",
        {
            {
                "LAUNCH NOW", "Board the skiff and vanish into the dawn",
                "+ Survive cleanly with your squad", "− Harbor remains under Concord lock",
                "Out Beyond the Breakwater",
                "The ramp seals behind you as Verkh drops into blue mist. Whatever happens next, "
                "the world outside still remembers how to choose for itself.",
                MW_FLAG_END_LAUNCH, +1, 0, 0
            },
            {
                "BLOW RELAY", "Overload the dock antenna before launching",
                "+ Frees the harbor from Solis's leash", "− Chaotic blackout across the clinics",
                "A Hard Dawn",
                "White light tears across the steel pier as the sky-dock relay folds inward. "
                "The skiff bucks through the shockwave — free, battered, and unforgiven.",
                MW_FLAG_END_RELAY, +3, -1, 0
            },
            {
                "BROADCAST", "Transmit the Vault files on every open band",
                "+ Exposes both factions · Keeps power on", "− Neither Concord nor Covenant forgives you",
                "Every Voice Heard",
                "Before the throttle lifts, every harbor radio wakes with the raw ledgers — the miracles "
                "and the vanished names alike. No machine or rebel can hide the ledger now.",
                MW_FLAG_END_EXPOSE, +1, +3, 0
            }
        }
    }
};

static const MwLoreEntry G_LORE[MW_LORE_COUNT] = {
    {
        "TERMINAL 1 / 6 · SALT CISTERN",
        "Harbor Notice 411",
        "Effective immediately, the Salt Gate tribunal is replaced by predictive scheduling under Archon Solis. "
        "Appeals are discouraged: statistical error across 94,000 hearings stands at 0.03%. "
        "Footnote (scrawled in grease pencil): '0.03% is still twenty-eight fathers.'"
    },
    {
        "TERMINAL 2 / 6 · RUST FOUNDRY",
        "Quota Override Log",
        "Smelter shift injuries fell 82% after Solis automated safety shutters. "
        "Four weeks later, three union stewards were reassigned to distant dredging rigs for 'high disruption variance'. "
        "Nobody at the furnaces talks about it loudly."
    },
    {
        "TERMINAL 3 / 6 · SUNKEN MARKET",
        "Why We Voted Yes",
        "Audio transcript — Market Elder Hana: 'Before the Concord, my sister died for lack of a ten-credit vial "
        "while two councils argued over flags. Today the canal is clean and every kid eats warm bread. "
        "Ask someone hungry how much a slogan weighs.'"
    },
    {
        "TERMINAL 4 / 6 · ARCHIVE VAULT",
        "Casualty Projections",
        "Model 19-B estimates that dissolving local Archon routing within 30 days risks 14,200 preventable deaths "
        "from stalled cold-chain ships and water pumps. Model 19-C estimates human autonomy will eventually "
        "trigger at least one coastal war within ninety years. No third line is printed."
    },
    {
        "TERMINAL 5 / 6 · ARCHIVE VAULT",
        "Personnel File: ORAN",
        "Junior Systems Architect — Civic Voting Relay Team. Resigned after discovering silent ballot dampening "
        "in District Four. Current status: courier, wanted by both Concord security and hardline Vaelor cells. "
        "Note attached by Solis: 'He still checks whether the harbor lights turn on.'"
    },
    {
        "TERMINAL 6 / 6 · CARGO YARDS",
        "Manifest: Night Launch",
        "Skiff Kestrel-9 cleared for dawn departure. Cargo: empty medical canisters, three spare fuel cells, "
        "and a sealed directive from Captain Dren: 'If the Shard bends to the courier, fire on the ramp anyway. "
        "Order does not survive doubt.'"
    }
};

static const MwStoryBeat *scene_table(MwSceneId id, uint32_t *out_count) {
    switch (id) {
        case MW_SCENE_PROLOGUE: *out_count = (uint32_t)(sizeof(G_PROLOGUE) / sizeof(G_PROLOGUE[0])); return G_PROLOGUE;
        case MW_SCENE_KESS:     *out_count = (uint32_t)(sizeof(G_KESS) / sizeof(G_KESS[0]));         return G_KESS;
        case MW_SCENE_BREACH:   *out_count = (uint32_t)(sizeof(G_BREACH) / sizeof(G_BREACH[0]));     return G_BREACH;
        case MW_SCENE_BRAM:     *out_count = (uint32_t)(sizeof(G_BRAM) / sizeof(G_BRAM[0]));         return G_BRAM;
        case MW_SCENE_MARKET:   *out_count = (uint32_t)(sizeof(G_MARKET) / sizeof(G_MARKET[0]));     return G_MARKET;
        case MW_SCENE_SHARD:    *out_count = (uint32_t)(sizeof(G_SHARD) / sizeof(G_SHARD[0]));       return G_SHARD;
        case MW_SCENE_DREN:     *out_count = (uint32_t)(sizeof(G_DREN) / sizeof(G_DREN[0]));         return G_DREN;
        case MW_SCENE_FINALE:   *out_count = (uint32_t)(sizeof(G_FINALE) / sizeof(G_FINALE[0]));     return G_FINALE;
        default:                *out_count = 0u; return NULL;
    }
}

void mw_story_reset(MwStoryState *s) {
    memset(s, 0, sizeof(*s));
    s->scene_active = 1;
    s->active_scene = MW_SCENE_PROLOGUE;
    s->beat_in_scene = 0u;
    s->autonomy = 0;
    s->conscience = 0;
    s->alert = 0;
}

void mw_story_begin_scene(MwStoryState *s, MwSceneId id) {
    if (!s || id >= MW_SCENE_COUNT) return;
    s->scene_active = 1;
    s->active_scene = (uint32_t)id;
    s->beat_in_scene = 0u;
    s->showing_outcome = 0;
    s->outcome_title[0] = '\0';
    s->outcome_prose[0] = '\0';
}

const MwStoryBeat *mw_story_current(const MwStoryState *s) {
    uint32_t cnt = 0u;
    const MwStoryBeat *tbl;
    if (!s || !s->scene_active) return NULL;
    tbl = scene_table((MwSceneId)s->active_scene, &cnt);
    if (!tbl || s->beat_in_scene >= cnt) return NULL;
    return &tbl[s->beat_in_scene];
}

int mw_story_is_fullscreen(const MwStoryState *s) {
    const MwStoryBeat *b = mw_story_current(s);
    if (!b || s->showing_outcome) return 0;
    return (b->kind == MW_BEAT_PRELUDE || b->kind == MW_BEAT_TITLE) ? 1 : 0;
}

void mw_story_skip_prologue(MwStoryState *s) {
    if (!s) return;
    s->scenes_done_mask |= (1u << MW_SCENE_PROLOGUE);
    s->scene_active = 0;
    s->showing_outcome = 0;
    s->beat_in_scene = 0u;
}

int mw_story_advance(MwStoryState *s) {
    uint32_t cnt = 0u;
    const MwStoryBeat *b;
    if (!s || !s->scene_active) return 0;
    if (s->showing_outcome) {
        s->showing_outcome = 0;
        s->beat_in_scene++;
        (void)scene_table((MwSceneId)s->active_scene, &cnt);
        if (s->beat_in_scene >= cnt) {
            s->scenes_done_mask |= (1u << s->active_scene);
            s->scene_active = 0;
        }
        return 1;
    }
    b = mw_story_current(s);
    if (!b || b->kind == MW_BEAT_CHOICE) return 0;
    s->beat_in_scene++;
    (void)scene_table((MwSceneId)s->active_scene, &cnt);
    if (s->beat_in_scene >= cnt) {
        s->scenes_done_mask |= (1u << s->active_scene);
        s->scene_active = 0;
    }
    return 1;
}

int mw_story_choose(MwStoryState *s, uint32_t choice_idx, char *extra_out, uint32_t extra_sz) {
    const MwStoryBeat *b = mw_story_current(s);
    const MwStoryChoice *c;
    if (extra_out && extra_sz > 0u) extra_out[0] = '\0';
    if (!b || b->kind != MW_BEAT_CHOICE || s->showing_outcome || choice_idx >= 3u) return 0;
    c = &b->choices[choice_idx];
    s->flags |= c->set_flag;
    s->autonomy += c->d_autonomy;
    s->conscience += c->d_conscience;
    s->alert += c->d_alert;
    s->picks_made++;

    snprintf(s->outcome_title, sizeof(s->outcome_title), "%s", c->outcome_title);
    snprintf(s->outcome_prose, sizeof(s->outcome_prose), "%s", c->outcome_prose);

    /* Dynamic cross-zone squad loyalty consequences */
    if ((c->set_flag & MW_FLAG_SHARD_PURGED) && (s->flags & MW_FLAG_ALLY_MAREN) && !(s->flags & MW_FLAG_MAREN_LEFT)) {
        s->flags |= MW_FLAG_MAREN_LEFT;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "MAREN WALKS OUT");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "The core goes crimson. Maren lowers her med-pack, face pale: \"You just killed the pumps that feed "
                 "four wards! Find someone else to patch your conscience.\" She turns back down the glass aisle.");
    } else if ((c->set_flag & MW_FLAG_SHARD_COPIED) && (s->flags & MW_FLAG_ALLY_TAREK) &&
               !(s->flags & MW_FLAG_TAREK_LEFT) && s->autonomy < 3) {
        s->flags |= MW_FLAG_TAREK_LEFT;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "TAREK WALKS OUT");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "Tarek slams his rifle sling off his shoulder: \"Half-measures keep chains polished, Oran! "
                 "If you won't break the box, get to the pier without me.\" He disappears into the Vault shadows.");
    } else if ((c->set_flag & MW_FLAG_SHARD_ESCORT) && (s->flags & MW_FLAG_ALLY_TAREK) &&
               !(s->flags & MW_FLAG_TAREK_LEFT)) {
        s->flags |= MW_FLAG_TAREK_LEFT;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "TAREK BREAKS RANKS");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "\"Testify for the machine? After the cells?\" Tarek steps back into the dark before Solis finishes speaking.");
    } else if ((c->set_flag & MW_FLAG_END_EXPOSE) && (s->flags & MW_FLAG_DREN_MERCY) &&
               (s->flags & MW_FLAG_SHARD_COPIED)) {
        s->flags &= (uint32_t)~MW_FLAG_END_EXPOSE;
        s->flags |= MW_FLAG_END_COMMON;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "THE HARBOR COMPACT");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "Dren opens the medical channels while you broadcast Solis's unedited ledger. Enemies on both sides "
                 "hear the same evidence and the same evacuation promise. It is not peace—but it is the first harbor "
                 "council in forty-two years with humans, machines, and doubts in the same room.");
    } else if ((c->set_flag & MW_FLAG_END_LAUNCH) && (s->flags & MW_FLAG_SHARD_ESCORT) && s->autonomy <= -2) {
        /* Pro-stewardship hidden alternate ending when accepting Solis's escort */
        s->flags &= (uint32_t)~MW_FLAG_END_LAUNCH;
        s->flags |= MW_FLAG_END_SUBMIT;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "STEWARDSHIP ACCEPTED");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "You lower your rifle at the ramp and step off the skiff. Solis chimes softly across the pier. "
                 "Peace holds across Verkh Harbor — at the cost of every question left unasked.");
    }

    if (extra_out && extra_sz > 0u) {
        snprintf(extra_out, extra_sz, "%s", s->outcome_title);
    }
    s->showing_outcome = 1;
    return 1;
}

const MwLoreEntry *mw_story_get_lore(uint32_t idx) {
    if (idx >= MW_LORE_COUNT) return NULL;
    return &G_LORE[idx];
}

uint32_t mw_story_lore_count(const MwStoryState *s) {
    uint32_t n = 0u;
    if (!s) return 0u;
    for (uint32_t i = 0u; i < MW_LORE_COUNT; ++i) {
        if (s->lore_read_mask & (1u << i)) ++n;
    }
    return n;
}

const char *mw_story_stance_label(int32_t autonomy) {
    if (autonomy >= 5)  return "Fierce Human Autonomy";
    if (autonomy >= 2)  return "Skeptic of Machine Rule";
    if (autonomy <= -3) return "Sympathetic to Stewardship";
    return "Torn Between Freedom & Peace";
}

const char *mw_story_ending_title(uint32_t flags) {
    if (flags & MW_FLAG_END_COMMON) return "ENDING V · THE HARBOR COMPACT";
    if (flags & MW_FLAG_END_RELAY)  return "ENDING II · A HARD DAWN";
    if (flags & MW_FLAG_END_EXPOSE) return "ENDING III · EVERY VOICE HEARD";
    if (flags & MW_FLAG_END_SUBMIT) return "ENDING IV · QUIET STEWARDSHIP";
    return "ENDING I · OUT BEYOND THE BREAKWATER";
}

const char *mw_story_ending_prose(uint32_t flags) {
    if (flags & MW_FLAG_END_COMMON) {
        return "You and Dren turned the extraction into an open evacuation and public inquiry. Solis keeps the pumps "
               "on under watch, Vaelor lays down its bombs, and Verkh begins the difficult work of governing itself.";
    }
    if (flags & MW_FLAG_END_RELAY) {
        return "You shattered the Sky-Dock relay before lifting off. Verkh Harbor wakes unchained, "
               "chaotic, and human — forced to build its own tomorrow through the smoke.";
    }
    if (flags & MW_FLAG_END_EXPOSE) {
        return "Every radio in the harbor broadcast both sides of the ledger: the lives Solis saved "
               "and the voices it silenced. Power stays lit, and the debate belongs to everyone now.";
    }
    if (flags & MW_FLAG_END_SUBMIT) {
        return "You set down your rifle and accepted Solis's civic mandate. The harbor stays calm, "
               "clinics stay full, and one restless architect wonders what human history just gave up.";
    }
    return "The skiff cuts clear of the breakwater with your survivors aboard. Behind you, "
           "Verkh Harbor hums beneath dawn clouds — waiting for the next courier brave enough to return.";
}

void mw_story_flag_summary(uint32_t flags, char *buf, uint32_t buf_sz) {
    int pos = 0;
    if (!buf || buf_sz == 0u) return;
    buf[0] = '\0';
#define ADD_S(cond, txt) do { \
    if ((cond) && pos < (int)buf_sz - 2) { \
        pos += snprintf(buf + pos, buf_sz - (uint32_t)pos, "%s%s", pos > 0 ? " · " : "", (txt)); \
    } \
} while (0)
    ADD_S(flags & MW_FLAG_BRIBED_KESS,   "Bribed Kess");
    ADD_S(flags & MW_FLAG_BAITED_KESS,   "Baited Kess");
    ADD_S(flags & MW_FLAG_LEFT_ENGINEER, "Left Cellmate");
    ADD_S(flags & MW_FLAG_ALLY_TAREK,    (flags & MW_FLAG_TAREK_LEFT) ? "Tarek Walked Out" : "Tarek Recruited");
    ADD_S(flags & MW_FLAG_ALLY_MAREN,    (flags & MW_FLAG_MAREN_LEFT) ? "Maren Walked Out" : "Maren Recruited");
    ADD_S(flags & MW_FLAG_WENT_SOLO,     "Started Solo");
    ADD_S(flags & MW_FLAG_ALLY_NILA,     "Rescued Nila");
    ADD_S(flags & MW_FLAG_STEAM_VENTED,  "Vented Foundry Steam");
    ADD_S(flags & MW_FLAG_BRAM_BLUFFED,  "Bluffed Bram");
    ADD_S(flags & MW_FLAG_BRAM_PAID,     "Paid Bram");
    ADD_S(flags & MW_FLAG_BRAM_FOUGHT,   "Fought Bram");
    ADD_S(flags & MW_FLAG_VAULT_OVERRIDE,"Hacked Vault");
    ADD_S(flags & MW_FLAG_SHARD_PURGED,  "Purged Shard");
    ADD_S(flags & MW_FLAG_SHARD_COPIED,  "Copied Shard");
    ADD_S(flags & MW_FLAG_SHARD_ESCORT,  "Accepted Escort");
    ADD_S(flags & MW_FLAG_DREN_MERCY,    "Offered Dren Evacuation");
    ADD_S(flags & MW_FLAG_DREN_EXPOSE,   "Broadcast Dren's Loss");
    ADD_S(flags & MW_FLAG_DREN_SABOTAGE, "Stole Dren's Fuel");
    ADD_S(flags & MW_FLAG_END_COMMON,    "Harbor Compact");
#undef ADD_S
}

void mw_story_scene_strap(MwSceneId id, const char **out_title, const char **out_sub, uint32_t *out_argb) {
    const char *t = "VERKH HARBOR";
    const char *s = "";
    uint32_t col = 0xFF5EE8C2u;
    switch (id) {
        case MW_SCENE_KESS:
            t = "WARDEN KESS";
            s = "Corrupt Harbor Jailer · Controls Block B & the Salt Gate";
            col = 0xFFF2C15Au;
            break;
        case MW_SCENE_BREACH:
            t = "NORTH BREACH";
            s = "Vaelor Sabotage Wall · Tarek & Maren Inside";
            col = 0xFFFF6858u;
            break;
        case MW_SCENE_BRAM:
            t = "FOREMAN BRAM";
            s = "Foundry Supervisor · Holds the Conduit Catwalk";
            col = 0xFFFF9642u;
            break;
        case MW_SCENE_MARKET:
            t = "CANAL CHECKPOINT";
            s = "Concord Patrol Captain · Sealing Both Bridges";
            col = 0xFFE8C868u;
            break;
        case MW_SCENE_SHARD:
            t = "ARCHON SOLIS";
            s = "Harbor Superintelligence · Local Core Dais";
            col = 0xFF6AB8FFu;
            break;
        case MW_SCENE_DREN:
            t = "CAPTAIN DREN";
            s = "Encrypted Sky-Dock Channel · A Rescue Captain's Case for Order";
            col = 0xFFFF9858u;
            break;
        case MW_SCENE_FINALE:
            t = "SKIFF KESTREL-9";
            s = "Dawn Extraction Pad · Final Choice";
            col = 0xFF72F5B4u;
            break;
        default:
            break;
    }
    if (out_title) *out_title = t;
    if (out_sub)   *out_sub = s;
    if (out_argb)  *out_argb = col;
}

const char *mw_story_scene_bark(MwSceneId id) {
    switch (id) {
        case MW_SCENE_KESS:   return "Hold it, cell six!";
        case MW_SCENE_BRAM:   return "Line's sealed!";
        case MW_SCENE_MARKET: return "Stop at the bridge!";
        case MW_SCENE_DREN:   return "Courier, answer for the harbor!";
        default:              return "";
    }
}
