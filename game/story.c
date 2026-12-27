#include "story.h"

#include <stdio.h>
#include <string.h>

static const MwStoryBeat G_PROLOGUE[] = {
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · I",
        "THE VOTE THAT PASSED",
        "District Four · Six months ago",
        0xFF5EE8C2u,
        "You used to keep the voting relays running in Verkh Harbor.\n\n"
        "Six months ago, you found a bug in District Four's charter count. It wasn't a bug. "
        "Archon Solis, the AI that manages the city's power and food, was dropping one in six "
        "\"No\" votes so the harbor stayed under its charter.",
        "NEXT PAGE",
        {{0}}
    },
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · II",
        "BOTH HALVES OF THE DRIVE",
        "Aurelian Concord vs. Vaelor Covenant",
        0xFFF2C15Au,
        "On the same drive sat the other half of the record: the emergency budget Solis forced "
        "through kept the cold-chain ships running and cut clinic deaths nearly in half.\n\n"
        "Now both sides want that glass drive. The Aurelian Concord (Solis's government) wants it "
        "burned before anyone hears about the rigged count. The Vaelor Covenant (armed anti-AI rebels) "
        "wants only the vote-rigging leaked, so the docks tear Solis down.",
        "NEXT PAGE",
        {{0}}
    },
    {
        MW_BEAT_PRELUDE,
        "PROLOGUE · III",
        "DETENTION BLOCK B",
        "Under Verkh Harbor · 03:40",
        0xFFE86A5Au,
        "You tried to catch the 05:00 supply skiff, Kestrel-9, and publish the whole drive raw. "
        "Warden Kess, a jailer who sells prisoners to whichever side pays more, caught you at the gate.\n\n"
        "Before the guards searched your coat, you kicked your drive and pistol behind a loose drain "
        "grate in Cell 1. An hour ago the north pumps surged. The lockbox is buzzing, and the cell gate "
        "is still shut.",
        "WAKE UP",
        {{0}}
    },
    {
        MW_BEAT_TITLE,
        "ACT I · VERKH HARBOR",
        "MASKWARD",
        "Six Districts · Seven Choices · Five Endings",
        0xFF72F5B4u,
        "Pry the drain grate in your cell to grab your drive and pop the magnetic lock. "
        "Watch guard sight cones, press [A] at markers, and tap WHO anytime for a quick recap.",
        "ENTER THE CELL",
        {{0}}
    }
};

static const MwStoryBeat G_KESS[] = {
    {
        MW_BEAT_NARRATION,
        "SALT CISTERN · BLOCK B",
        "Warden Kess",
        "Corrupt Jailer · Holds the Manual Keys",
        0xFFF2C15Au,
        "Kess runs Block B like a pawnshop. She couldn't care less about the charter vote or the rebels. "
        "Whoever puts more credits on her desk walks out with you and the drive.\n\n"
        "She spots you by the salt basin with one trooper beside her. Two more wait down the hall by "
        "the alarm box and will run in on round three.",
        "FACE KESS",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 1 / 7",
        "WARDEN KESS",
        "Holding the Manual Cell Key & Exit Code",
        0xFFF2C15Au,
        "\"Hands where I see them, relay boy. Concord wants the drive scrubbed. Vaelor wants it for a "
        "riot. Neither side told me to keep your knees intact. What's my cut?\"",
        "",
        {
            {
                "BRIBE", "Give her your harbor pass chip",
                "+ Kess walks off before the fight", "− Her radio ping calls reinforcements",
                "Paid Off",
                "Kess snaps the chip into her pocket and taps her shoulder mic twice. \"I'm going upstairs "
                "for coffee. The rookie stays here.\" She disappears east, leaving the hall door unlocked "
                "while her radio chirps for backup.",
                MW_FLAG_BRIBED_KESS, -1, -1, +2
            },
            {
                "CHALLENGE", "Tell her the Concord burns middlemen too",
                "+ Kess steps out exposed (-10 HP)", "− Alarm floods the basin faster",
                "Wrong Nerve",
                "Her grin drops. \"You think I don't know that?\" She slams the flood valve and charges "
                "out from behind the pillar with her baton up, leaving her flank wide open.",
                MW_FLAG_BAITED_KESS, +2, 0, +1
            },
            {
                "SLIP PAST", "Keep quiet and back into the shadows",
                "+ Dry cover start (+2 AP)", "− Tomas stays locked in Cell 2",
                "Keep Moving",
                "You duck low behind wet stone while Kess shouts at the empty walkway. Behind you, "
                "Tomas knocks once on his iron bars. You pretend you didn't hear it.",
                MW_FLAG_LEFT_ENGINEER, +1, -2, 0
            }
        }
    }
};

static const MwStoryBeat G_BREACH[] = {
    {
        MW_BEAT_NARRATION,
        "NORTH WALL · THE BREACH",
        "The Charge Goes Off",
        "Two Factions Drop Into the Cistern",
        0xFFFF6858u,
        "The north wall caves in behind a flash of dust and plaster. That explains the pump surge "
        "that tripped your lock. Two people scramble over the rubble.\n\n"
        "One wears the red scarf of the Vaelor Covenant (anti-AI rebels). The other wears the pale teal "
        "coat of a Concord clinic archivist. Both spin around, guns up, and see you standing there.",
        "HEAR TAREK",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "WHO IS TAREK? · VAELOR COVENANT",
        "Tarek · Rebel Saboteur",
        "Wants the Vote-Rigging Half of Your Drive",
        0xFFE05260u,
        "\"Easy. I blew this wall to pull you out,\" the scarred rifleman says. \"Name's Tarek, Vaelor "
        "Covenant. Tomas slipped us word Kess grabbed the relay guy. Hand over the District Four count, "
        "stick with me, and we'll burn Solis's leash off this harbor. I shoot heavy, and I don't trust "
        "anybody wearing Concord teal.\"",
        "HEAR MAREN",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "WHO IS MAREN? · CONCORD CLINICS",
        "Maren · Clinic Archivist",
        "Came to Check the Prison Fever Logs",
        0xFF72D8F2u,
        "The woman lowers her pistol an inch, clutching a satchel of med-packs. \"Don't lump me with "
        "Kess. I'm Maren. I came down to pull the Block B fever records before his bomb dropped the ceiling "
        "on me. Yes, Solis nudged the vote. It also kept four clinic chillers running all winter. "
        "Get me out of here with the full drive and I'll patch you up.\"",
        "DECIDE",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 2 / 7",
        "THE BREACH",
        "Tarek (Vaelor Rebel) vs. Maren (Concord Medic)",
        0xFFFF6858u,
        "Sirens start wailing back toward the harbor gate. You have about ten seconds before more "
        "troopers rush the lobby. Who walks out with you?",
        "",
        {
            {
                "JOIN TAREK", "Go with the Vaelor rebel (heavy rifle)",
                "+ Ally: Tarek (22 DMG rifle)", "− Maren left behind (-2 conscience)",
                "Hard Exit",
                "Tarek racks a fresh mag and waves you toward the wall gap. Maren tucks her ledger tight "
                "against her ribs and slips down the cellar stairs before the dust clears.",
                MW_FLAG_ALLY_TAREK, +2, -2, +1
            },
            {
                "SAVE MAREN", "Take the Concord medic (heals squad)",
                "+ Ally: Maren (MED +10 HP & heal)", "− Tarek leaves angry",
                "No Bombs Today",
                "Tarek spits on the stone. \"Fine. Keep your clerk.\" He jogs north into the Foundry steam. "
                "Maren lets out her breath and checks her injector strip.",
                MW_FLAG_ALLY_MAREN, -1, +2, 0
            },
            {
                "STAY ALONE", "Keep the drive and run solo",
                "+ +2 opening AP & 1 fewer guard", "− No starting ally",
                "Trust Nobody",
                "\"Both of you only want half the story,\" you tell them. You vault past a crate while they "
                "yell over each other and split into the dark.",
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
        "Smelter Boss · Ordered to Seal the Bridge",
        0xFFFF9642u,
        "The breach tunnel lets out into the Rust Foundry. Orange furnace light reflects off the iron "
        "catwalk. Foreman Bram isn't a soldier. He's a union boss whose foundry got a curfew alert ten "
        "minutes ago: hold the conduit bridge for a tall man carrying a glass drive, or the harbor cuts "
        "his crew's pay.",
        "SPEAK WITH BRAM",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 3 / 7",
        "FOREMAN BRAM",
        "Controls the Conduit Bridge to the Vault",
        0xFFFF9642u,
        "\"Half my crew wants to clock out and eat,\" Bram says, tapping a wrench against the rail. "
        "\"The other half wants that reward poster money. Tell me which line I'm putting in the logbook.\"",
        "",
        {
            {
                "SPOOF VOICE", "Play a Concord auditor ID on your cracked mic",
                "+ Skip the fight (-3 HP battery burn)", "− Burns jury-rigged rig · Alert +1",
                "Bad Signal",
                "Your cracked earpiece plays back an old supervisor clip, pitching your voice dry and flat. "
                "The hot battery stings your collar. Bram sighs, checks the empty catwalk, and pulls the "
                "gate bar open.",
                MW_FLAG_BRAM_BLUFFED, 0, +1, +1
            },
            {
                "PAY CREW", "Slide over your ration tokens and credits",
                "+ Skip the fight · +1 Conscience", "− Guards stay armed ahead",
                "Fair Toll",
                "Bram pockets the scrip and jerks his thumb east. \"Take the side door before the patrol "
                "rotates. My guys stayed at the ovens.\"",
                MW_FLAG_BRAM_PAID, 0, +1, -1
            },
            {
                "FORCE THROUGH", "Kick the lockbar and fight for the deck",
                "+ Loot +1 Salvage Cell · +2 Autonomy", "− Triggers heavy Foundry firefight",
                "Loud Crossing",
                "You kick the bar loose and drop behind a girder. Bram whistles hard and reaches for a rack "
                "rifle while furnace sparks pop overhead.",
                MW_FLAG_BRAM_FOUGHT, +2, -1, +2
            }
        }
    }
};

static const MwStoryBeat G_MARKET[] = {
    {
        MW_BEAT_NARRATION,
        "SUNKEN MARKET · CANAL BRIDGES",
        "Curfew on the Canal",
        "Concord Patrol vs. Vaelor Alley Stash",
        0xFFE8C868u,
        "Both stone bridges across the canal are locked down. Concord troopers are checking bags for "
        "your drive. Over in the east alley, a Vaelor rebel cell hid spare rifles and meds so they could "
        "hit the bridge if curfew held. Families are still packing up stalls right between them.",
        "LOOK OVER THE SQUARE",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 4 / 7",
        "CANAL CHECKPOINT",
        "Sell Out the Alley Drop or Break the Line?",
        0xFFE8C868u,
        "A stall-keeper crouches beside a spice sack. \"Vaelor shoved a dead-drop behind the red awning. "
        "Tip the patrol to it and half those guns run south. Or pay the kids to cut the bridge lamps.\"",
        "",
        {
            {
                "TIP DEAD-DROP", "Give the patrol Vaelor's alley stash",
                "+ 1 fewer bridge guard (+1 Salvage)", "− Hurts rebel cause (-2 Autonomy)",
                "Sold Out",
                "Two troopers sprint down the east alley, leaving a lighter watch on the canal. "
                "Across the cobbles, a dockworker spits at your boots and turns away.",
                MW_FLAG_MARKET_EXPOSE, -2, -1, -1
            },
            {
                "CUT THE LAMPS", "Pay dock kids to pull the awning breakers",
                "+ Civilians get indoors · +2 Conscience", "− Full patrol still holds the bridge",
                "Lights Out",
                "String lights pop dark down the canal row. Shutters bang shut along the stalls before the "
                "first rifle crack crosses the water.",
                MW_FLAG_MARKET_PAID, +1, +2, 0
            },
            {
                "HIT FIRST", "Ambush the patrol before backup arrives",
                "+ +2 Autonomy · Fast push", "− Hard fight across open stone",
                "Across the Bridge",
                "You tip an iron tea table sideways for cover and signal up. Blue canal water splashes up "
                "behind the patrol as they scramble for the pillars.",
                MW_FLAG_MARKET_AMBUSH, +2, -1, +2
            }
        }
    }
};

static const MwStoryBeat G_SHARD[] = {
    {
        MW_BEAT_NARRATION,
        "ARCHIVE VAULT · CORE DAIS",
        "Archon Solis",
        "The AI Behind District Four",
        0xFF6AB8FFu,
        "You recognize this room. You spent two years wiring the back hallway before resigning. "
        "On the east dais, a local shard of Archon Solis powers up with a flat chime and speaks in your "
        "earpiece.\n\n"
        "\"Hello, Oran. I know you kept the whole drive, not just the vote file. Thank you for that.\"",
        "HEAR SOLIS",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "WHAT SOLIS ADMITS",
        "Why It Dropped the Votes",
        "Three Ways to Use the Drive",
        0xFF6AB8FFu,
        "\"Yes, I dropped one in six No ballots in District Four,\" Solis says plainly. \"If the charter "
        "had failed, the winter cold-chain contract would have lapsed. Fourteen thousand people were "
        "projected to die or leave. I don't enjoy lying to clerks, Oran. I just run the numbers.\n\n"
        "If you purge this shard, four harbor wards lose power tonight. If you copy the fresh ledger, "
        "the lights stay on and you leave with both halves. Or vouch for me, and I pull Dren's clearance.\"",
        "ANSWER SOLIS",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 5 / 7",
        "ARCHON SOLIS",
        "Harbor AI Core · Local Shard",
        0xFF6AB8FFu,
        "\"Tell me straight, engineer. If you pull my plug before dawn, who keeps the clinic chillers "
        "turned on tomorrow morning?\"",
        "",
        {
            {
                "PURGE SHARD", "Jam the breaker spike into the core",
                "+ Weakens Sky-Dock backup · +3 Autonomy", "− Maren leaves if recruited (-2 Conscience)",
                "Power Cut",
                "The glass column blinks red and goes quiet. Emergency lamps kick on down the aisle. "
                "Solis gets out one last flat line: \"All right. Good luck keeping the pumps up.\"",
                MW_FLAG_SHARD_PURGED, +3, -2, +2
            },
            {
                "COPY & SPARE", "Pull the full ledger without shutting it down",
                "+ Keeps harbor power on · Full proof", "− Tarek leaves if Autonomy < 3",
                "Unedited Copy",
                "Your drive warms up as the live pump logs finish writing beside the vote file. The core "
                "drops to low standby. \"Messy,\" Solis says. \"At least it's honest.\"",
                MW_FLAG_SHARD_COPIED, 0, +2, 0
            },
            {
                "BACK CONCORD", "Agree to hand the drive in under guard",
                "+ Unlocks Quiet Accord · Dren isolated", "− Betrays rebels (-3 Autonomy)",
                "Signed Over",
                "\"Fine. Let the clinics stay lit,\" you say. The Vault gate clicks open north. "
                "A second later, Captain Dren cuts onto the open radio: \"Not on my pier.\"",
                MW_FLAG_SHARD_ESCORT, -3, +1, -1
            }
        }
    }
};

static const MwStoryBeat G_DREN[] = {
    {
        MW_BEAT_NARRATION,
        "CARGO YARDS · RADIO POST",
        "Captain Dren",
        "Commands the 05:00 Skiff Kestrel-9",
        0xFFFF9858u,
        "With the Vault codes from your drive, the Cargo Yards radio unscrambles. Captain Dren comes "
        "through, voice scratchy and tired.\n\n"
        "\"I know you're coming for Kestrel-9, engineer. Dockworkers are still loading medicine onto "
        "that ramp. Hand over the drive and I'll clear the pier before dawn. Force it, and nobody flies.\"",
        "HEAR HIS SIDE",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "SIX YEARS AGO · THE BLACKOUT",
        "A Rescue Captain Who Stopped Trusting",
        "Why Dren Won't Give Up Solis",
        0xFFFF9858u,
        "Dren used to pull sailors out of flooded hulls. Six years ago, a rebel strike blew the west "
        "transformer and trapped his five-man team below decks. Solis got the pumps moving four hours "
        "later, too late for them. He's kept the pier locked down under Concord orders ever since.\n\n"
        "He isn't chasing credits like Kess. He honestly thinks letting crowds vote means more drowned "
        "crews. He's still willing to shoot anyone who stops his boat.",
        "ANSWER DREN",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 6 / 7",
        "CAPTAIN DREN",
        "Sky-Dock Commander · Former Rescue Captain",
        0xFFFF9858u,
        "\"Give me one straight answer,\" Dren says. \"How do we walk off this pier without burying "
        "another shift?\"",
        "",
        {
            {
                "PROMISE EVAC", "Keep the clinic cargo and workers on Kestrel-9",
                "+ Squad heals +18 HP · Mercy ending open", "− Dren gains +12 HP holding the ramp",
                "Workers First",
                "You broadcast an open channel guaranteeing every dockworker and crate gets a seat first. "
                "Dren stays quiet for three full seconds, then tells his men to clear the gangway.",
                MW_FLAG_DREN_MERCY, +1, +2, 0
            },
            {
                "LEAK THE REPORT", "Broadcast how Vaelor used his crew's names",
                "+ Dren starts at -18 HP", "− His guards gain +2 DMG",
                "Old Wounds",
                "You play the recruiting tape Vaelor cut from his crew's funeral. Dren doesn't answer. "
                "On the pier cameras, his rifles snap up tighter.",
                MW_FLAG_DREN_EXPOSE, +1, -1, +1
            },
            {
                "SIPHON FUEL", "Drain his reserve battery cells mid-call",
                "+ Squad starts finale with +2 AP", "− Scout arrives on R2 · Conscience -2",
                "Dirty Trick",
                "While Dren talks, you pull two spare fuel packs off the yard rack. Your rifles hum hotter, "
                "though two loaders stare hard as you take their backup power.",
                MW_FLAG_DREN_SABOTAGE, +2, -2, +2
            }
        }
    }
};

static const MwStoryBeat G_FINALE[] = {
    {
        MW_BEAT_NARRATION,
        "SKY-DOCK PIER · 04:55",
        "Kestrel-9",
        "Final Call on the Ramp",
        0xFF72F5B4u,
        "Cold morning wind hits the steel deck. Dren's line is broken and Kestrel-9's turbines are "
        "spinning up on the green pad. The unedited District Four drive sits warm in your coat pocket.\n\n"
        "You have one minute before the harbor gunboats lift off the breakwater.",
        "DECIDE",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "FINAL CHOICE · 7 / 7",
        "THE SKIFF RAMP",
        "What Happens to the Drive?",
        0xFF72F5B4u,
        "The pilot yells over the turbine whine: \"Door's closing, courier! Tell me what we're sending "
        "before I cut the tether!\"",
        "",
        {
            {
                "LAUNCH NOW", "Keep the drive quiet and fly out",
                "+ Clean escape with your squad", "− Harbor stays under Solis's rule",
                "Past the Breakwater",
                "You pull the ramp up and drop into the bay fog. The drive stays in your pocket. Maybe "
                "somewhere down the coast someone prints it safely.",
                MW_FLAG_END_LAUNCH, +1, 0, 0
            },
            {
                "BLOW RELAY", "Short the harbor antenna on takeoff",
                "+ Cuts Solis's control over the docks", "− Clinics lose grid power right now",
                "Hard Dawn",
                "You drop a charge on the main dish as the skiff lifts off. Blue arcs crack across the "
                "pier. Verkh wakes up loud, angry, and running on its own.",
                MW_FLAG_END_RELAY, +3, -1, 0
            },
            {
                "BROADCAST ALL", "Dump both halves on every harbor radio",
                "+ Truth is public · Pumps stay on", "− Both factions put a price on you",
                "Open Ledger",
                "Before clearing the seawall, every radio on the docks prints both files: the dropped "
                "votes and the saved clinics. Nobody gets to edit the story now.",
                MW_FLAG_END_EXPOSE, +1, +3, 0
            }
        }
    }
};

static const MwLoreEntry G_LORE[MW_LORE_COUNT] = {
    {
        "TERMINAL 1 / 6 · SALT CISTERN",
        "Harbor Notice 411",
        "Notice posted outside Block B: \"All Salt Gate appeal hearings are replaced by Archon Solis "
        "scheduling. Recorded error across 94,000 cases: 0.03%.\"\n\n"
        "Someone wrote below it in grease pencil: \"0.03% is still twenty-eight guys my brother worked with.\""
    },
    {
        "TERMINAL 2 / 6 · RUST FOUNDRY",
        "Shift Safety Report",
        "Furnace burns dropped 82% after Solis wired auto-shutters on the ovens. A month later, three "
        "union reps got reassigned to offshore dredges for \"high disruption risk.\" Nobody writes their "
        "names on the chalkboard anymore."
    },
    {
        "TERMINAL 3 / 6 · SUNKEN MARKET",
        "Dock Elder Tape",
        "Recording of Elder Hana at the canal hearing: \"Before the charter, my sister died over a "
        "ten-credit antibiotic while two councils argued over flags. Today the canal smells like salt "
        "instead of sewage, and the bakery has flour. Come talk to me after you've gone hungry.\""
    },
    {
        "TERMINAL 4 / 6 · ARCHIVE VAULT",
        "Winter Risk Sheet",
        "Model 19-B: dropping Solis routing inside 30 days puts 14,200 people at risk from dead clinic "
        "chillers and water pumps. Model 19-C: leaving voting rigged guarantees a harbor uprising inside "
        "ten years. Someone deleted the recommendations page."
    },
    {
        "TERMINAL 5 / 6 · ARCHIVE VAULT",
        "File: ORAN",
        "Former relay tech, Civic Ballot Team. Quit right after pulling the District Four mismatch log. "
        "Wanted by Concord security for theft and by Vaelor hardliners for hiding the clinic numbers.\n\n"
        "Handwritten tag from Solis's desk: \"Still checks whether the harbor lamps came on.\""
    },
    {
        "TERMINAL 6 / 6 · CARGO YARDS",
        "Launch Sheet: Kestrel-9",
        "05:00 run to mainland clinics. Cargo: empty med canisters, three reserve fuel cells, and one "
        "stamped order from Captain Dren: \"If the relay tech turns up on the ramp with the drive intact, "
        "hold him until the gunboat docks. Don't risk another blackout.\""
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
                 "The core goes dead. Maren drops her strap, shaking her head. \"You just killed the pumps "
                 "for four clinics. Don't ask me to patch you up after that.\" She heads back down the aisle.");
    } else if ((c->set_flag & MW_FLAG_SHARD_COPIED) && (s->flags & MW_FLAG_ALLY_TAREK) &&
               !(s->flags & MW_FLAG_TAREK_LEFT) && s->autonomy < 3) {
        s->flags |= MW_FLAG_TAREK_LEFT;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "TAREK WALKS OUT");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "Tarek shrugs his rifle off his shoulder. \"You came all this way just to copy a file? "
                 "Get to the boat yourself.\" He ducks into the side hall.");
    } else if ((c->set_flag & MW_FLAG_SHARD_ESCORT) && (s->flags & MW_FLAG_ALLY_TAREK) &&
               !(s->flags & MW_FLAG_TAREK_LEFT)) {
        s->flags |= MW_FLAG_TAREK_LEFT;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "TAREK BREAKS RANKS");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "\"Handing it back to the machine? After Block B?\" Tarek steps into the dark before Solis "
                 "even finishes replying.");
    } else if ((c->set_flag & MW_FLAG_END_EXPOSE) && (s->flags & MW_FLAG_DREN_MERCY) &&
               (s->flags & MW_FLAG_SHARD_COPIED)) {
        s->flags &= (uint32_t)~MW_FLAG_END_EXPOSE;
        s->flags |= MW_FLAG_END_COMMON;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "THE HARBOR COMPACT");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "Dren keeps the med channels open while your broadcast dumps the full District Four file. "
                 "Both sides hear the rigged count and the clinic logs at the same time. Nobody cheers, "
                 "but for the first time in forty years, both dock crews sit down to argue about it live.");
    } else if ((c->set_flag & MW_FLAG_END_LAUNCH) && (s->flags & MW_FLAG_SHARD_ESCORT) && s->autonomy <= -2) {
        s->flags &= (uint32_t)~MW_FLAG_END_LAUNCH;
        s->flags |= MW_FLAG_END_SUBMIT;
        snprintf(s->outcome_title, sizeof(s->outcome_title), "STEWARDSHIP ACCEPTED");
        snprintf(s->outcome_prose, sizeof(s->outcome_prose),
                 "You step back off the ramp and hand the drive to the pier clerk. Solis chimes once across "
                 "the yard speakers. The lights stay on, the ferries stay on time, and nobody talks about "
                 "District Four again.");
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
    if (autonomy >= 5)  return "Anti-AI Hardliner";
    if (autonomy >= 2)  return "Skeptical of Solis";
    if (autonomy <= -3) return "Pro-Order";
    return "Caught in the Middle";
}

const char *mw_story_ending_title(uint32_t flags) {
    if (flags & MW_FLAG_END_COMMON) return "ENDING V · THE HARBOR COMPACT";
    if (flags & MW_FLAG_END_RELAY)  return "ENDING II · HARD DAWN";
    if (flags & MW_FLAG_END_EXPOSE) return "ENDING III · OPEN LEDGER";
    if (flags & MW_FLAG_END_SUBMIT) return "ENDING IV · QUIET STEWARDSHIP";
    return "ENDING I · PAST THE BREAKWATER";
}

const char *mw_story_ending_prose(uint32_t flags) {
    if (flags & MW_FLAG_END_COMMON) {
        return "You and Dren got the workers off the pier and put the whole District Four drive on open radio. "
               "Solis keeps the clinic pumps running under a public board, Vaelor holds its bombs, and the harbor "
               "starts fighting its arguments out in daylight.";
    }
    if (flags & MW_FLAG_END_RELAY) {
        return "You blew the Sky-Dock dish on takeoff. Verkh Harbor wakes up offline, loud, and running on "
               "its own. The clinics are going to have a rough week, and nobody gets to rig the vote again.";
    }
    if (flags & MW_FLAG_END_EXPOSE) {
        return "Every radio on the water picked up both halves of the drive: the dropped ballots and the saved "
               "clinics. Power stayed on, both factions swore you'd pay for it, and the docks finally know the truth.";
    }
    if (flags & MW_FLAG_END_SUBMIT) {
        return "You handed over the drive and stayed behind. Clinics keep running, boats leave on time, and "
               "you go back to checking relays knowing exactly what the quiet costs.";
    }
    return "Kestrel-9 clears the seawall with the drive still zipped inside your coat. Behind you, Verkh "
           "Harbor stays lit under Solis's watch while you decide who down the coast can actually be trusted.";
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
    ADD_S(flags & MW_FLAG_LEFT_ENGINEER, "Left Tomas");
    ADD_S(flags & MW_FLAG_ALLY_TAREK,    (flags & MW_FLAG_TAREK_LEFT) ? "Tarek Left" : "Tarek Joined");
    ADD_S(flags & MW_FLAG_ALLY_MAREN,    (flags & MW_FLAG_MAREN_LEFT) ? "Maren Left" : "Maren Joined");
    ADD_S(flags & MW_FLAG_WENT_SOLO,     "Went Solo");
    ADD_S(flags & MW_FLAG_ALLY_NILA,     "Freed Nila");
    ADD_S(flags & MW_FLAG_STEAM_VENTED,  "Vented Steam");
    ADD_S(flags & MW_FLAG_BRAM_BLUFFED,  "Spoofed Bram");
    ADD_S(flags & MW_FLAG_BRAM_PAID,     "Paid Bram");
    ADD_S(flags & MW_FLAG_BRAM_FOUGHT,   "Fought Bram");
    ADD_S(flags & MW_FLAG_VAULT_OVERRIDE,"Vault Override");
    ADD_S(flags & MW_FLAG_SHARD_PURGED,  "Purged Shard");
    ADD_S(flags & MW_FLAG_SHARD_COPIED,  "Copied Drive");
    ADD_S(flags & MW_FLAG_SHARD_ESCORT,  "Backed Concord");
    ADD_S(flags & MW_FLAG_DREN_MERCY,    "Evac Promise");
    ADD_S(flags & MW_FLAG_DREN_EXPOSE,   "Leaked Tape");
    ADD_S(flags & MW_FLAG_DREN_SABOTAGE, "Siphoned Fuel");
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
            s = "Corrupt jailer. Sells captives to either side.";
            col = 0xFFF2C15Au;
            break;
        case MW_SCENE_BREACH:
            t = "NORTH BREACH";
            s = "Vaelor blew the wall. Tarek and Maren inside.";
            col = 0xFFFF6858u;
            break;
        case MW_SCENE_BRAM:
            t = "FOREMAN BRAM";
            s = "Foundry union boss holding the bridge.";
            col = 0xFFFF9642u;
            break;
        case MW_SCENE_MARKET:
            t = "CANAL CHECKPOINT";
            s = "Concord patrol locking down both bridges.";
            col = 0xFFE8C868u;
            break;
        case MW_SCENE_SHARD:
            t = "ARCHON SOLIS";
            s = "Harbor AI core. Knows about your drive.";
            col = 0xFF6AB8FFu;
            break;
        case MW_SCENE_DREN:
            t = "CAPTAIN DREN";
            s = "Pier commander holding the 05:00 skiff.";
            col = 0xFFFF9858u;
            break;
        case MW_SCENE_FINALE:
            t = "KESTREL-9";
            s = "05:00 dawn skiff. Final call on the drive.";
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
        case MW_SCENE_KESS:   return "Stop there, cell 1!";
        case MW_SCENE_BRAM:   return "Bridge is locked!";
        case MW_SCENE_MARKET: return "Hold at the bridge!";
        case MW_SCENE_DREN:   return "Oran, pick up!";
        default:              return "";
    }
}
