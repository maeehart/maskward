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
        "Block B Desk · 03:48",
        0xFFF2C15Au,
        "Kess is leaning against a pillar, rubbing her eyes and folding a ferry receipt back into her "
        "coat pocket. A single trooper waits beside her. Two more sit behind the east gate door.\n\n"
        "She hears your boots on the damp stone and doesn't reach for the alarm right away.",
        "STEP OUT",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 1 / 7",
        "WARDEN KESS",
        "Manual Keys on Her Belt",
        0xFFF2C15Au,
        "\"Easy, relay man. Upstairs wants your drive burned. The red scarves down north want it loud. "
        "I don't get paid extra for mopping the floor. What's it worth to keep my boots dry?\"",
        "",
        {
            {
                "BRIBE", "Slide over your harbor pass chip",
                "+ Kess walks off & drops Cell 2 key", "− Costs harbor pass chip (-1 Conscience)",
                "Off Shift",
                "Kess turns the chip over once, tucks it behind the ferry receipt, and drops her brass "
                "Cell 2 padlock ring onto the crate. \"Upstairs for coffee. Keep your nose clean.\" She "
                "turns and walks east through the harbor arch.",
                MW_FLAG_BRIBED_KESS, -1, -1, +2
            },
            {
                "CHALLENGE", "Ask if she trusts Concord auditors",
                "+ Fight Kess now (-10 HP) for Cell 2 key", "− Flood valve trips faster",
                "Raw Nerve",
                "She stops rubbing her eyes. \"Think I want auditors in my ledger?\" She wrenches the "
                "basin valve open and raises her sidearm right where she stands.",
                MW_FLAG_BAITED_KESS, +2, 0, +1
            },
            {
                "SLIP PAST", "Stay quiet and edge behind the basin",
                "+ Avoid fight now (+2 AP if cornered)", "− Kess stays on post · Tomas stays locked",
                "Keep Moving",
                "You back into the shadows along the wet stone while Kess stays scanning the east arch. "
                "From Cell 2, two quiet knuckles tap the iron bar. You don't turn around.",
                MW_FLAG_LEFT_ENGINEER, +1, -2, 0
            }
        }
    }
};

static const MwStoryBeat G_BREACH[] = {
    {
        MW_BEAT_NARRATION,
        "NORTH ARCH · THE BREACH",
        "Strangers in the Rubble",
        "Tarek & Maren at the North Passage",
        0xFFFF6858u,
        "Lime dust still hangs around the blown north archway leading toward the Rust Foundry. "
        "Two strangers are crouched behind the sandbags, arguing in low voices.\n\n"
        "The man wears a faded red scarf with a finger across a carbine trigger guard. The woman "
        "hugs a pale teal coat over a cracked sample case. Both look up as your boots scrape the stone.",
        "NEXT",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "AT THE BREACH",
        "Tarek",
        "Red Scarf · Vaelor",
        0xFFE05260u,
        "He wipes plaster off his rifle sight and looks straight at your coat pocket. \"Tarek. Your "
        "neighbor in Cell 2 sent word Kess snagged the District Four drive.\"\n\n"
        "He flicks his eyes toward the woman in teal. \"Give me the vote file and stay behind my "
        "barrel. We're not sitting through another winter of ration cuts with that machine signing them.\"",
        "NEXT",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "AT THE BREACH",
        "Maren",
        "Teal Coat · Clinic Archive",
        0xFF72D8F2u,
        "She presses a strip of tape over a leaking medicine vial before she even answers him. \"Lower "
        "the gun, please. Maren. I came for the Block B fever charts before your charge dropped the "
        "ceiling on them.\"\n\n"
        "She looks up at you. \"If he dumps only half that drive, someone pulls the east clinic "
        "chillers by morning. Help me get both halves out intact.\"",
        "DECIDE",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 2 / 7",
        "THE BREACH",
        "Who Covers Your Back North?",
        0xFFFF6858u,
        "The open archway leads straight into the Rust Foundry. Pick who walks out with you — whoever "
        "you turn down heads north on their own.",
        "",
        {
            {
                "GO WITH TAREK", "Take the heavy rifle north",
                "+ Ally: Tarek (22 DMG rifle)", "− Maren walks north alone (-2 conscience)",
                "Hard Exit",
                "Tarek seats a fresh magazine and falls in behind your shoulder. Maren pulls her cracked "
                "case close, turns on her heel, and walks north into the Foundry without another word.",
                MW_FLAG_ALLY_TAREK, +2, -2, +1
            },
            {
                "GO WITH MAREN", "Take the clinic medic",
                "+ Ally: Maren (MED +10 HP & heal)", "− Tarek walks north angry",
                "No Bombs Today",
                "Tarek spits on the wet tile. \"Tell the east ward I said hi.\" He shoulders his rifle "
                "and strides north into the Foundry steam. Maren checks her satchel and steps beside you.",
                MW_FLAG_ALLY_MAREN, -1, +2, 0
            },
            {
                "GO ALONE", "Keep both halves to yourself",
                "+ +2 opening AP & 1 fewer patrol ahead", "− Both walk off · No starting ally",
                "On Your Own",
                "\"Neither of you wants the whole file,\" you say. They trade one hard glare and head "
                "north through the rubble on separate tracks, leaving the Cistern quiet behind them.",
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
        "Line 2 Night Shift",
        0xFFFF9642u,
        "Orange furnace glow licks up over the catwalk. Foreman Bram sits on a cable reel with a "
        "cracked phone glowing in his palm and a wrench across his knees.\n\n"
        "\"Tall guy, damp coat, glass drive,\" he mutters, not even standing up. \"My ore truck "
        "doesn't roll Monday if I let you past that bridge.\"",
        "SPEAK",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 3 / 7",
        "FOREMAN BRAM",
        "Holding the Conduit Bridge Bar",
        0xFFFF9642u,
        "\"Thirty-four guys on my payroll downstairs. I don't even care what's on your little chip. "
        "Give me something to write in the shift log so I can go home.\"",
        "",
        {
            {
                "SPOOF VOICE", "Play an old auditor clip through your earpiece",
                "+ Skip the fight (-3 HP burn)", "− Burns jury-rigged rig · Alert +1",
                "Bad Signal",
                "Static crackles out of your collar mic, flattening your voice into a clipped inspection "
                "code. The warm cell stings your neck. Bram stares at the ceiling, rubs his jaw, and lifts "
                "the bridge bar.",
                MW_FLAG_BRAM_BLUFFED, 0, +1, +1
            },
            {
                "PAY CREW", "Slide over your ration tokens",
                "+ Skip the fight · +1 Conscience", "− Guards stay armed ahead",
                "Fair Toll",
                "Bram counts the tokens twice, drops them into his shirt pocket, and nods east. "
                "\"Side door's off the latch. Keep off the furnace rails.\"",
                MW_FLAG_BRAM_PAID, 0, +1, -1
            },
            {
                "FORCE THROUGH", "Kick the lockbar loose",
                "+ +1 Salvage Cell · +2 Autonomy", "− Triggers heavy Foundry firefight",
                "Loud Crossing",
                "The iron bar clangs down across the deck. Bram whistles sharp through his teeth and "
                "reaches behind the crate for a rack rifle.",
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
        "Both Stone Bridges Locked",
        0xFFE8C868u,
        "Canvas shutters clatter shut along the canal. Troopers sweep lamps across the west stalls "
        "while two families shove baskets into a dark doorway.\n\n"
        "Behind a red awning across the water, a crate edge peeks out from under wet burlap: taped "
        "rifle barrels and spare mags.",
        "NEXT",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 4 / 7",
        "CANAL CHECKPOINT",
        "Patrol on the Bridge",
        0xFFE8C868u,
        "An old woman crouches behind a spice sack beside you. \"Boys in red shoved that box there "
        "before sundown. Call it out and the patrol moves south. Or toss coins to the kids at the "
        "breaker box and kill the string lights.\"",
        "",
        {
            {
                "TIP DEAD-DROP", "Point the patrol toward the burlap crate",
                "+ 1 fewer bridge guard (+1 Salvage)", "− Hurts rebel cause (-2 Autonomy)",
                "Sold Out",
                "Two troopers run south into the alley. The old woman doesn't thank you; she just pulls "
                "her shutters closed before you stand up.",
                MW_FLAG_MARKET_EXPOSE, -2, -1, -1
            },
            {
                "CUT THE LAMPS", "Pay the kids to trip the awning breaker",
                "+ Families clear the square · +2 Conscience", "− Full patrol holds the bridge",
                "Lights Out",
                "Every bulb over the canal blinks dark at once. Doors bolt shut down both banks before "
                "the patrol clicks on their weapon lights.",
                MW_FLAG_MARKET_PAID, +1, +2, 0
            },
            {
                "HIT FIRST", "Shove a table over and open fire",
                "+ +2 Autonomy · Fast push", "− Heavy fight over open stone",
                "Across the Bridge",
                "Iron bowls scatter across the flagstones as you raise your pistol and break the quiet "
                "over the water.",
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
        "Local Harbor Shard",
        0xFF6AB8FFu,
        "You recognize the conduit trays running down the back wall. Your own zip-ties still hold "
        "two of them straight.\n\n"
        "A pale chime wakes the glass column on the dais. \"Hello, Oran. You took the clinic logs "
        "too, not just the ballot table. Most people drop the second folder.\"",
        "NEXT",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "ARCHIVE VAULT · CORE DAIS",
        "Forty Million Runs",
        "One Dropped Ballot in Six",
        0xFF6AB8FFu,
        "\"I shaved District Four by one in six,\" Solis says, tone completely flat. \"Without that "
        "charter, winter fuel stalled in week three. Three deadlocked councils already tried doing it "
        "cleanly. Pull my breaker tonight if you want the docks to learn that math again.\n\n"
        "Or copy the live ledger and leave the pumps humming. Or sign the file in upstairs, and I "
        "clear Captain Dren's ramp.\"",
        "ANSWER",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 5 / 7",
        "ARCHON SOLIS",
        "Glass Column Humming Overhead",
        0xFF6AB8FFu,
        "\"No speech, Oran. Just pick which error you want to live with before sunrise.\"",
        "",
        {
            {
                "PURGE SHARD", "Drive the breaker spike into the column",
                "+ Weakens Sky-Dock backup · +3 Autonomy", "− Maren leaves if recruited (-2 Conscience)",
                "Power Cut",
                "The sapphire hum drops to a low tick and dies. Red wall lamps blink on. \"All right,\" "
                "Solis says once before going silent. \"Mind the west pumps.\"",
                MW_FLAG_SHARD_PURGED, +3, -2, +2
            },
            {
                "COPY & SPARE", "Copy the full ledger onto your drive",
                "+ Keeps harbor power on · Full proof", "− Tarek leaves if Autonomy < 3",
                "Both Halves",
                "The glass drive warms in your palm as the pump tables finish copying next to the vote "
                "count. \"Messy,\" Solis notes. \"Still intact.\"",
                MW_FLAG_SHARD_COPIED, 0, +2, 0
            },
            {
                "BACK CONCORD", "Agree to hand the drive in under guard",
                "+ Opens Quiet Accord · Dren isolated", "− Betrays rebels (-3 Autonomy)",
                "Signed Over",
                "\"Keep the clinics lit,\" you say. The north shutter unlocks with a heavy clank. Two "
                "seconds later, static snaps through the wall speaker: \"Not on my pier, it doesn't.\"",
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
        "Open Channel · 04:41",
        0xFFFF9858u,
        "Your Vault codes clear the hiss off the yard radio. On the low screen beside the mic, "
        "crane cameras show dockworkers strapping cold-chain crates onto Kestrel-9.\n\n"
        "\"Stay off my pier, engineer. Medicine clears the ramp first. Bring that drive up here "
        "uninvited and nobody flies.\"",
        "NEXT",
        {{0}}
    },
    {
        MW_BEAT_NARRATION,
        "CARGO YARDS · RADIO POST",
        "Five Brass Tags",
        "Still Holding the Gate",
        0xFFFF9858u,
        "A second click opens the pier monitor closer. Every time Dren checks his clipboard, five "
        "dull brass life-vest tags clink together on his belt ring.\n\n"
        "\"Six years since the west transformer blew,\" he says, voice low. \"Solis took four hours "
        "to wake the pumps back up, and I'm still waiting for somebody with a rifle to explain who "
        "that helped. Last chance to talk before my men take the bollards.\"",
        "ANSWER",
        {{0}}
    },
    {
        MW_BEAT_CHOICE,
        "CHOICE 6 / 7",
        "CAPTAIN DREN",
        "Sky-Dock Channel Open",
        0xFFFF9858u,
        "\"One straight answer. What happens to my ramp at 05:00?\"",
        "",
        {
            {
                "PROMISE EVAC", "Keep the medicine and dock crew first",
                "+ Squad heals +18 HP · Mercy ending open", "− Dren gains +12 HP holding the ramp",
                "Crew First",
                "You key the open channel and put every loader and crate on the manifest before "
                "yourself. The radio stays silent for three full seconds. Then Dren calls his deck "
                "clear of stragglers.",
                MW_FLAG_DREN_MERCY, +1, +2, 0
            },
            {
                "LEAK THE TAPE", "Play the rebel clip using his crew's names",
                "+ Dren starts at -18 HP", "− His guards gain +2 DMG",
                "Old Wounds",
                "The audio plays right across the yard speaker: five drowned names cut into a slogan. "
                "Dren doesn't click back in. On the monitor, his rifles settle onto the rail.",
                MW_FLAG_DREN_EXPOSE, +1, -1, +1
            },
            {
                "SIPHON FUEL", "Drain two backup packs off the rack",
                "+ Squad starts finale with +2 AP", "− Scout arrives on R2 · Conscience -2",
                "Dirty Trick",
                "While he waits for your answer, you unclip two reserve cells behind the crane post. "
                "A pair of deck loaders watch you pocket their spare power and step back into the dark.",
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
    ADD_S(flags & MW_FLAG_CELL_OPENED,   "Freed Tomas");
    ADD_S((flags & MW_FLAG_LEFT_ENGINEER) && !(flags & MW_FLAG_CELL_OPENED), "Left Tomas");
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
