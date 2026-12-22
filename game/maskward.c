#include "maskward.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Palette (sRGB-like bytes packed as 0xAABBGGRR for monokernel-iso) ---- */
static const uint32_t COL_WALL_STONE  = MW_RGBA(82, 86, 92);
static const uint32_t COL_WALL_NORTH  = MW_RGBA(96, 72, 74);
static const uint32_t COL_FLOOR_DRY   = MW_RGBA(126, 120, 108);
static const uint32_t COL_FLOOR_NORTH = MW_RGBA(108, 100, 96);
static const uint32_t COL_CRATE_BRONZ = MW_RGBA(146, 104, 62);
static const uint32_t COL_PIER_RAMP   = MW_RGBA(112, 118, 124);
static const uint32_t COL_PIER_TOP    = MW_RGBA(102, 116, 128);
static const uint32_t COL_EXTRACT_PAD = MW_RGBA(48, 178, 138);

static const uint32_t COL_WATER_CALM  = MW_RGBA(30, 86, 108);
static const uint32_t COL_WATER_SURGE = MW_RGBA(48, 138, 172);
static const uint32_t COL_WATER_DEEP  = MW_RGBA(70, 176, 208);

static const uint32_t TINT_ORAN       = MW_RGBA(116, 232, 184);
static const uint32_t TINT_ORAN_SHIFT = MW_RGBA(110, 206, 248); /* Borrowed guard face */
static const uint32_t TINT_TAREK      = MW_RGBA(218, 76, 90);   /* Vaelor rebel fighter */
static const uint32_t TINT_MAREN      = MW_RGBA(186, 232, 248); /* Concord archivist medic */
static const uint32_t TINT_KESS       = MW_RGBA(232, 174, 68);  /* Corrupt warden */
static const uint32_t TINT_TROOPER    = MW_RGBA(138, 186, 224); /* Aurelian Concord guard */

/*
 * 24x16 Salt Cistern map legend:
 *   # = high cover wall
 *   c = low cover crate / barricade
 *   ~ = flooded salt basin (z = -0.22, difficult terrain, surge hazard)
 *   . = dry limestone walkway (z = 0.00)
 *   n = north breached alcove floor (z = 0.00)
 *   / = pier ramp (z = 0.36)
 *   ^ = raised east landing pier (z = 0.72)
 *   E = skiff extraction pad (z = 0.72)
 */
static const char *const G_CISTERN_MAP[MW_MAP_H] = {
    "########################", /* y=0  */
    "#...c......#......c...^#", /* y=1  */
    "#..........c..........^#", /* y=2  */
    "#..#...c...#...c...#..^#", /* y=3  */
    "#..~~~~~~..c..#.../^^^E#", /* y=4  */
    "#..~~~~~~.....c.../^EEE#", /* y=5  */
    "#..~~~~~~..#....c./^^EE#", /* y=6  */
    "#..~~~~~~........./^^EE#", /* y=7  */
    "#..~~~~~~..#....c./^^^^#", /* y=8  */
    "#..~~~~~~..c......c^^^^#", /* y=9  */
    "#..~~~~~~.....#.../^^^^#", /* y=10 */
    "#...c......c......#...^#", /* y=11 */
    "#..#..#nnnnn#..c..#...^#", /* y=12 */
    "#.....#nnnnn#.........^#", /* y=13 */
    "#..c..#nn.nn#..c..c...^#", /* y=14 */
    "########################"  /* y=15 */
};

int mw_game_is_extraction_tile(int32_t tx, int32_t ty) {
    if (tx < 0 || ty < 0 || (uint32_t)tx >= MW_MAP_W || (uint32_t)ty >= MW_MAP_H) return 0;
    return (G_CISTERN_MAP[ty][tx] == 'E') ? 1 : 0;
}

int mw_game_is_basin_tile(int32_t tx, int32_t ty) {
    if (tx < 0 || ty < 0 || (uint32_t)tx >= MW_MAP_W || (uint32_t)ty >= MW_MAP_H) return 0;
    return (G_CISTERN_MAP[ty][tx] == '~') ? 1 : 0;
}

static uint32_t tile_water_color(uint32_t tide) {
    if (tide >= 2u) return COL_WATER_DEEP;
    if (tide == 1u) return COL_WATER_SURGE;
    return COL_WATER_CALM;
}

static void add_marker(MK_Instance *out, uint32_t *cnt, uint32_t max_out,
                       float wx, float wy, float gz, float hz,
                       float scale, uint32_t rgba_abgr, uint32_t id_tag) {
    MK_Instance *m;
    if (*cnt >= max_out) return;
    m = &out[(*cnt)++];
    m->wx         = wx;
    m->wy         = wy;
    m->wz         = gz + hz - 1.88f * scale;
    m->scale      = scale;
    m->yaw_u16    = 0u;
    m->mesh_id    = MK_MESH_MARKER;
    m->flags_team = 0u;
    m->height_q8  = 256u;
    m->rgba_tint  = rgba_abgr;
    m->entity_id  = id_tag;
}

static void update_water_colors(MwGame *g) {
    uint32_t wc = tile_water_color(g->tide_level);
    for (uint32_t ty = 0u; ty < MW_MAP_H; ++ty) {
        for (uint32_t tx = 0u; tx < MW_MAP_W; ++tx) {
            if (G_CISTERN_MAP[ty][tx] == '~') {
                g->tile_colors[ty * MW_MAP_W + tx] = wc;
            }
        }
    }
    g->tile_colors_dirty = 1;
}

static void update_entity_tints(MwGame *g) {
    memset(g->entity_tints, 0, sizeof(g->entity_tints));
    if (g->oran_id < MW_MAX_ENTITIES) {
        g->entity_tints[g->oran_id] = (g->disguised_turns > 0u) ? TINT_ORAN_SHIFT : TINT_ORAN;
    }
    if (g->tarek_id < MW_MAX_ENTITIES) {
        g->entity_tints[g->tarek_id] = TINT_TAREK;
    }
    if (g->maren_id < MW_MAX_ENTITIES) {
        g->entity_tints[g->maren_id] = TINT_MAREN;
    }
    if (g->kess_id < MW_MAX_ENTITIES) {
        g->entity_tints[g->kess_id] = TINT_KESS;
    }
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (i == g->kess_id) continue;
        if (g->world.team[i] == MK_TEAM_ENEMY) {
            g->entity_tints[i] = TINT_TROOPER;
        }
    }
    g->entity_tints_dirty = 1;
}

static void set_log(MwGame *g, const char *msg) {
    snprintf(g->event_log, sizeof(g->event_log), "%s", msg ? msg : "");
}

static void setup_lights(MwGame *g) {
    MK_World *w = &g->world;
    mk_clear_static_lights(w);
    /* Storm-lit flooded west basin */
    mk_add_static_light(w, 5.0f, 7.5f, 3.2f, 9.5f, 0.25f, 0.65f, 0.92f, 2.2f);
    mk_add_static_light(w, 2.5f, 4.5f, 2.4f, 6.5f, 0.85f, 0.62f, 0.28f, 1.8f);
    /* North breach crimson alarm */
    mk_add_static_light(w, 9.0f, 13.0f, 2.9f, 8.5f, 1.00f, 0.24f, 0.22f, 3.0f);
    /* Central sandstone walkway sconces */
    mk_add_static_light(w, 10.5f, 7.5f, 2.8f, 8.0f, 1.00f, 0.72f, 0.36f, 2.6f);
    mk_add_static_light(w, 13.5f, 3.5f, 2.6f, 7.0f, 0.98f, 0.66f, 0.32f, 2.0f);
    mk_add_static_light(w, 14.5f, 10.5f, 2.6f, 7.0f, 0.98f, 0.66f, 0.32f, 2.0f);
    /* East ramp + extraction skiff beacon (cyan-emerald) */
    mk_add_static_light(w, 17.5f, 6.5f, 3.0f, 7.5f, 0.32f, 0.82f, 0.95f, 2.4f);
    mk_add_static_light(w, 21.0f, 6.5f, 3.4f, 9.0f, 0.22f, 1.00f, 0.72f, 3.4f);
}

static void build_cistern_map(MwGame *g) {
    MK_World *w = &g->world;
    memset(g->tile_colors, 0, sizeof(g->tile_colors));
    for (uint32_t ty = 0u; ty < MW_MAP_H; ++ty) {
        for (uint32_t tx = 0u; tx < MW_MAP_W; ++tx) {
            char ch = G_CISTERN_MAP[ty][tx];
            uint32_t idx = ty * MW_MAP_W + tx;
            uint8_t flags = MK_TILE_WALKABLE;
            float hz = 0.0f;
            uint32_t col = COL_FLOOR_DRY;
            switch (ch) {
                case '#':
                    flags = MK_TILE_HIGH_COVER;
                    col = (ty >= 12u) ? COL_WALL_NORTH : COL_WALL_STONE;
                    break;
                case 'c':
                    flags = MK_TILE_LOW_COVER;
                    col = COL_CRATE_BRONZ;
                    break;
                case '~':
                    flags = (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT);
                    hz = -0.22f;
                    col = COL_WATER_CALM;
                    break;
                case 'n':
                    flags = MK_TILE_WALKABLE;
                    col = COL_FLOOR_NORTH;
                    break;
                case '/':
                    flags = MK_TILE_WALKABLE;
                    hz = 0.36f;
                    col = COL_PIER_RAMP;
                    break;
                case '^':
                    flags = MK_TILE_WALKABLE;
                    hz = 0.72f;
                    col = COL_PIER_TOP;
                    break;
                case 'E':
                    flags = MK_TILE_WALKABLE;
                    hz = 0.72f;
                    col = COL_EXTRACT_PAD;
                    break;
                default:
                    flags = MK_TILE_WALKABLE;
                    col = COL_FLOOR_DRY;
                    break;
            }
            mk_set_tile(w, tx, ty, flags);
            mk_set_tile_height(w, tx, ty, hz);
            g->tile_colors[idx] = col;
        }
    }
    g->tile_colors_dirty = 1;
}

static uint32_t spawn_unit(MwGame *g, float gx, float gy, uint8_t team, uint16_t mesh,
                           float hp, float dmg, float range, float max_ap) {
    MK_World *w = &g->world;
    float wx = gx + 0.5f;
    float wy = gy + 0.5f;
    float wz = mk_sample_ground_z(w, wx, wy);
    uint8_t flags = MK_ENT_ACTIVE | MK_ENT_ALIVE | MK_ENT_SELECTABLE | MK_ENT_VISIBLE;
    if (team == MK_TEAM_SQUAD) flags |= MK_ENT_HAS_VISION;
    uint32_t id = mk_spawn_entity(w, wx, wy, wz, 0.0f, 0.0f, 0.0f,
                                  0.42f, hp, 18.0f, team, flags, mesh, 0u);
    if (id != UINT32_MAX) {
        w->cold[id].max_hp       = hp;
        w->cold[id].damage       = dmg;
        w->cold[id].weapon_range = range;
        w->cold[id].max_ap       = max_ap;
        w->cold[id].ap           = max_ap;
    }
    return id;
}

static void spawn_scene_cast(MwGame *g, int apply_story_flags) {
    MK_World *w = &g->world;
    uint32_t sf = apply_story_flags ? g->story.flags : 0u;

    float oran_x = (sf & MW_FLAG_LEFT_ENGINEER) ? 10.0f : 4.0f;
    float oran_y = (sf & MW_FLAG_LEFT_ENGINEER) ? 5.0f  : 7.0f;
    float oran_hp = 52.0f + ((sf & MW_FLAG_DEFY_ARCHON) ? 8.0f : 0.0f);
    float oran_ap = 10.0f;

    g->oran_id = spawn_unit(g, oran_x, oran_y, MK_TEAM_SQUAD, MK_MESH_RANGER,
                            oran_hp, 22.0f, 11.5f, oran_ap);
    if (g->oran_id != UINT32_MAX) {
        float bonus_ap = 0.0f;
        if (sf & MW_FLAG_LEFT_ENGINEER) bonus_ap += 2.0f;
        if (sf & MW_FLAG_WENT_SOLO)     bonus_ap += 2.0f;
        if (sf & MW_FLAG_SILENT_RUN)    bonus_ap += 2.0f;
        w->cold[g->oran_id].ap = oran_ap + bonus_ap;
    }

    /* Solo start! Allies only appear at the Breach beat (sync_story_stage), or in combat if kept. */
    g->tarek_id = UINT32_MAX;
    g->maren_id = UINT32_MAX;
    if (apply_story_flags) {
        if ((sf & MW_FLAG_ALLY_TAREK) && !(sf & MW_FLAG_TAREK_LEFT)) {
            g->tarek_id = spawn_unit(g, 9.0f, 13.0f, MK_TEAM_SQUAD, MK_MESH_RANGER,
                                     50.0f, 24.0f, 10.5f, 9.0f);
        } else if (sf & MW_FLAG_ALLY_MAREN) {
            g->maren_id = spawn_unit(g, 6.0f, 11.0f, MK_TEAM_SQUAD, MK_MESH_RANGER,
                                     36.0f, 12.0f, 9.5f, 9.0f);
            if (g->maren_id != UINT32_MAX && (sf & MW_FLAG_MAREN_SHAKEN)) {
                w->cold[g->maren_id].ap = 5.0f;
            }
        }
    }

    /* Warden Kess — stands down if bribed; storms out exposed (-10 HP) if challenged */
    if (!(sf & MW_FLAG_BRIBED_KESS)) {
        float kx = (sf & MW_FLAG_BAITED_KESS) ? 9.0f  : 10.0f;
        float ky = 7.0f;
        float khp = (sf & MW_FLAG_BAITED_KESS) ? 36.0f : 46.0f;
        g->kess_id = spawn_unit(g, kx, ky, MK_TEAM_ENEMY, MK_MESH_ENEMY,
                                khp, 14.0f, 10.0f, 8.0f);
    } else {
        g->kess_id = UINT32_MAX;
    }

    /* Cistern guard (always present) */
    (void)spawn_unit(g, 13.0f, 5.0f, MK_TEAM_ENEMY, MK_MESH_ENEMY, 30.0f, 12.0f, 10.0f, 8.0f);

    /* Ramp guard — slipped past if stayed solo */
    if (!(sf & MW_FLAG_WENT_SOLO)) {
        (void)spawn_unit(g, 15.0f, 9.0f, MK_TEAM_ENEMY, MK_MESH_ENEMY, 28.0f, 12.0f, 10.0f, 8.0f);
    }

    /* Pier guard — holds fire/stands down if you admit doubt to Archon Solis */
    if (!(sf & MW_FLAG_DOUBT_ARCHON)) {
        (void)spawn_unit(g, 20.0f, 4.0f, MK_TEAM_ENEMY, MK_MESH_ENEMY, 34.0f, 13.0f, 11.0f, 8.0f);
    }

    /* Extra Archon containment trooper if you defied Solis outright */
    if (sf & MW_FLAG_DEFY_ARCHON) {
        (void)spawn_unit(g, 19.0f, 8.0f, MK_TEAM_ENEMY, MK_MESH_ENEMY, 30.0f, 12.0f, 10.5f, 8.0f);
    }

    /* Shapeshifting is a small, rare, painful survival quirk (max 1 use, never free) */
    g->shift_charges   = 1u;
    g->disguised_turns = 0u;

    /* Orient Oran & Kess toward each other */
    if (g->oran_id != UINT32_MAX && g->kess_id != UINT32_MAX) {
        w->yaw[g->oran_id] = atan2f(w->py[g->kess_id] - w->py[g->oran_id],
                                    w->px[g->kess_id] - w->px[g->oran_id]);
        w->yaw[g->kess_id] = atan2f(w->py[g->oran_id] - w->py[g->kess_id],
                                    w->px[g->oran_id] - w->px[g->kess_id]);
    }
    update_entity_tints(g);
}

static void reset_camera_overview(MwGame *g) {
    MK_Camera3D *c = &g->world.cam;
    c->target[0] = 11.5f;
    c->target[1] = 5.4f;
    c->target[2] = 0.25f;
    c->yaw       = -1.52f;
    c->pitch     = 0.62f;
    c->distance  = 22.8f;
    mk_cam_update(c);
    g->follow_cam_dirty = 0;
}

static void apply_story_focus(MwGame *g) {
    const MwStoryBeat *b = mw_story_current(&g->story);
    if (!b) return;
    if (b->focus_kind == MW_FOCUS_OVERVIEW) {
        g->cam_goal[0] = 11.5f;
        g->cam_goal[1] = 5.4f;
        g->cam_goal[2] = 0.25f;
        g->follow_cam_dirty = 1;
    } else if (b->focus_kind == MW_FOCUS_BREACH_ALL) {
        g->cam_goal[0] = 8.5f;
        g->cam_goal[1] = 9.4f;
        g->cam_goal[2] = 0.35f;
        g->follow_cam_dirty = 1;
    } else if (b->focus_kind == MW_FOCUS_BOAT_PAD) {
        g->cam_goal[0] = 18.0f;
        g->cam_goal[1] = 5.2f;
        g->cam_goal[2] = 0.65f;
        g->follow_cam_dirty = 1;
    } else {
        g->cam_goal[0] = 9.0f;
        g->cam_goal[1] = 5.2f;
        g->cam_goal[2] = 0.25f;
        g->follow_cam_dirty = 1;
    }
}

static void set_cam_follow_active(MwGame *g) {
    uint32_t act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || act >= g->world.entity_count) return;
    g->cam_goal[0] = g->world.px[act];
    g->cam_goal[1] = g->world.py[act];
    g->cam_goal[2] = g->world.pz[act] + 0.35f;
    g->follow_cam_dirty = 1;
}

static void rebuild_world_for_phase(MwGame *g, int combat_mode) {
    float aspect = g->world.cam.aspect > 0.1f ? g->world.cam.aspect : (16.0f / 9.0f);
    mk_world_reset(&g->world);
    mk_cam_init_default(&g->world.cam, 11.5f, 7.4f, 0.25f, aspect);
    g->world.cfg.mode = MK_MODE_TACTICAL;
    build_cistern_map(g);
    setup_lights(g);

    g->tide_level       = 0u;
    g->tide_start_round = 4u;
    if (combat_mode) {
        if (g->story.flags & MW_FLAG_BAITED_KESS)  g->tide_start_round = 2u;
        if (g->story.flags & MW_FLAG_DOUBT_ARCHON) g->tide_start_round += 1u;
    }
    g->last_surge_round = 0u;
    g->reinf_spawned    = 0;
    g->breach_flash     = 0.0f;
    g->selected_enemy   = UINT32_MAX;
    g->goal_tx          = -1;
    g->goal_ty          = -1;
    g->cursor_active    = 0;
    g->cursor_tx        = (int32_t)(MW_MAP_W / 2u);
    g->cursor_ty        = (int32_t)(MW_MAP_H / 2u);
    g->dlg_cursor       = 0u;
    g->pad_enemy_cycle  = 0;
    g->enemies_killed   = 0u;
    g->turns_taken      = 0u;
    g->outcome          = MW_OUTCOME_NONE;

    if (!combat_mode) {
        g->phase = MW_PHASE_STORY;
    }
    spawn_scene_cast(g, combat_mode);
    mk_step_fused_soa(&g->world, 0.016f);

    if (combat_mode) {
        float bonus_ap = 0.0f;
        uint32_t act;
        if (g->story.flags & MW_FLAG_LEFT_ENGINEER) bonus_ap += 2.0f;
        if (g->story.flags & MW_FLAG_WENT_SOLO)     bonus_ap += 2.0f;
        if (g->story.flags & MW_FLAG_SILENT_RUN)    bonus_ap += 2.0f;
        mk_tactical_start(&g->world, g->rng_seed);
        if (g->oran_id != UINT32_MAX && bonus_ap > 0.0f) {
            g->world.cold[g->oran_id].ap = g->world.cold[g->oran_id].max_ap + bonus_ap;
        }
        if (g->maren_id != UINT32_MAX && (g->story.flags & MW_FLAG_MAREN_SHAKEN)) {
            g->world.cold[g->maren_id].ap = 5.0f;
        }
        act = mk_tactical_active_unit(&g->world);
        if (act != UINT32_MAX) {
            g->cursor_tx = (int32_t)g->world.px[act];
            g->cursor_ty = (int32_t)g->world.py[act];
        }
        g->phase = MW_PHASE_COMBAT;
        g->show_help = 1;
        g->world.cam.yaw      = -1.52f;
        g->world.cam.pitch    = 0.64f;
        g->world.cam.distance = 18.0f;
        mk_cam_update(&g->world.cam);
        set_cam_follow_active(g);
    } else {
        g->show_help = 0;
        reset_camera_overview(g);
    }
}

int mw_game_init(MwGame *g, float aspect, uint32_t seed) {
    MK_Config cfg;
    if (!g) return 0;
    memset(g, 0, sizeof(*g));
    memset(&cfg, 0, sizeof(cfg));
    cfg.max_entities  = MW_MAX_ENTITIES;
    cfg.map_w         = MW_MAP_W;
    cfg.map_h         = MW_MAP_H;
    cfg.grid_w        = 8u;
    cfg.grid_h        = 6u;
    cfg.cell_size     = 3.0f;
    cfg.max_instances = MW_MAX_INST;
    cfg.mode          = MK_MODE_TACTICAL;

    g->arena_bytes = mk_required_bytes(&cfg, 0);
    g->arena = (uint8_t *)malloc(g->arena_bytes);
    if (!g->arena) return 0;
    if (!mk_world_init(&g->world, &cfg, g->arena, g->arena_bytes, 0)) {
        free(g->arena);
        g->arena = NULL;
        return 0;
    }
    g->world.cam.aspect = aspect > 0.1f ? aspect : (16.0f / 9.0f);
    mw_game_reset(g, seed);
    return 1;
}

void mw_game_destroy(MwGame *g) {
    if (!g) return;
    free(g->arena);
    memset(g, 0, sizeof(*g));
}

void mw_game_reset(MwGame *g, uint32_t seed) {
    if (!g || !g->arena) return;
    g->rng_seed = seed ? seed : 0x51A7F00Du;
    g->sim_time = 0.0f;
    mw_story_reset(&g->story);
    rebuild_world_for_phase(g, 0);
    set_log(g, "Prologue");
}

void mw_game_toggle_help(MwGame *g) {
    if (!g || g->phase != MW_PHASE_COMBAT) return;
    g->show_help = g->show_help ? 0 : 1;
}

static void sync_story_stage(MwGame *g) {
    const MwStoryBeat *b = mw_story_current(&g->story);
    if (!b) return;
    if (b->focus_kind == MW_FOCUS_BREACH_ALL && g->tarek_id == UINT32_MAX &&
        !(g->story.flags & (MW_FLAG_ALLY_TAREK | MW_FLAG_ALLY_MAREN | MW_FLAG_WENT_SOLO))) {
        /* Spawn Maren + Tarek dramatically right as the north wall breaches! */
        g->tarek_id = spawn_unit(g, 9.0f, 13.0f, MK_TEAM_SQUAD, MK_MESH_RANGER,
                                 50.0f, 24.0f, 10.5f, 9.0f);
        g->maren_id = spawn_unit(g, 6.0f, 11.0f, MK_TEAM_SQUAD, MK_MESH_RANGER,
                                 36.0f, 12.0f, 9.5f, 9.0f);
        g->breach_flash = 1.0f;
        update_entity_tints(g);
        mk_step_fused_soa(&g->world, 0.016f);
    }
    /* Reflect Kess stepping aside on bribe outcome */
    if ((g->story.flags & MW_FLAG_BRIBED_KESS) && g->kess_id != UINT32_MAX) {
        g->world.flags[g->kess_id] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
    }
    /* Reflect Kess rushing forward when challenged */
    if ((g->story.flags & MW_FLAG_BAITED_KESS) && g->kess_id != UINT32_MAX) {
        g->world.px[g->kess_id] = 9.5f;
        g->world.py[g->kess_id] = 7.5f;
    }
    /* Reflect unchosen or departed allies immediately during outcome beats */
    if (g->story.flags & (MW_FLAG_ALLY_TAREK | MW_FLAG_ALLY_MAREN | MW_FLAG_WENT_SOLO)) {
        if (g->tarek_id != UINT32_MAX &&
            (!(g->story.flags & MW_FLAG_ALLY_TAREK) || (g->story.flags & MW_FLAG_TAREK_LEFT))) {
            g->world.flags[g->tarek_id] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
        }
        if (g->maren_id != UINT32_MAX && !(g->story.flags & MW_FLAG_ALLY_MAREN)) {
            g->world.flags[g->maren_id] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
        }
    }
    mk_step_fused_soa(&g->world, 0.016f);
    apply_story_focus(g);
}

static void enter_combat_from_story(MwGame *g) {
    rebuild_world_for_phase(g, 1);
    if (g->story.flags & MW_FLAG_TAREK_LEFT) {
        set_log(g, "Tarek walked out after you doubted humanity. Alone — reach the green ESCAPE PAD.");
    } else if (g->tarek_id != UINT32_MAX) {
        set_log(g, "Escape with Tarek (fighter)! Move to the green ESCAPE PAD or defeat all guards.");
    } else if (g->maren_id != UINT32_MAX) {
        set_log(g, "Escape with Maren (heals +5 HP nearby)! Reach the green ESCAPE PAD or defeat guards.");
    } else {
        set_log(g, "Alone against the cistern. Reach the green ESCAPE PAD (right) or defeat all guards.");
    }
}

int mw_game_advance_story(MwGame *g) {
    if (!g || g->phase != MW_PHASE_STORY) return 0;
    if (!mw_story_advance(&g->story)) return 0;
    if (mw_story_is_complete(&g->story)) {
        enter_combat_from_story(g);
    } else {
        sync_story_stage(g);
    }
    return 1;
}

void mw_game_skip_prelude(MwGame *g) {
    if (!g || g->phase != MW_PHASE_STORY) return;
    mw_story_skip_prelude(&g->story);
    sync_story_stage(g);
}

int mw_game_choose_dialogue(MwGame *g, uint32_t choice_idx) {
    if (!g || g->phase != MW_PHASE_STORY) return 0;
    if (!mw_story_choose(&g->story, choice_idx)) return 0;
    g->dlg_cursor = 0u;
    sync_story_stage(g);
    set_log(g, g->story.outcome_title);
    return 1;
}

void mw_game_dlg_move(MwGame *g, int32_t dir) {
    const MwStoryBeat *b;
    int32_t next;
    if (!g || g->phase != MW_PHASE_STORY || g->story.showing_outcome || dir == 0) return;
    b = mw_story_current(&g->story);
    if (!b || b->kind != MW_BEAT_CHOICE) return;
    next = (int32_t)g->dlg_cursor + (dir > 0 ? 1 : -1);
    if (next < 0) next = 2;
    else if (next > 2) next = 0;
    g->dlg_cursor = (uint32_t)next;
}

static uint32_t count_alive_enemies(const MwGame *g) {
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if (g->world.team[i] == MK_TEAM_ENEMY && (g->world.flags[i] & MK_ENT_ALIVE)) n++;
    }
    return n;
}

static void check_end_conditions(MwGame *g) {
    if (g->phase != MW_PHASE_COMBAT) return;
    if (g->oran_id == UINT32_MAX || !(g->world.flags[g->oran_id] & MK_ENT_ALIVE)) {
        g->outcome = MW_OUTCOME_CAPTURED;
        g->phase   = MW_PHASE_ENDED;
        set_log(g, "Captured beneath Verkh. The tide keeps your face.");
        return;
    }
    {
        int32_t ox = (int32_t)g->world.px[g->oran_id];
        int32_t oy = (int32_t)g->world.py[g->oran_id];
        if (mw_game_is_extraction_tile(ox, oy)) {
            g->outcome = MW_OUTCOME_EXTRACTED;
            g->phase   = MW_PHASE_ENDED;
            set_log(g, "Extracted! The night skiff pulls away into the storm.");
            return;
        }
    }
    if (count_alive_enemies(g) == 0u || g->world.tactical.winner_team == MK_TEAM_SQUAD) {
        g->outcome = MW_OUTCOME_CLEARED;
        g->phase   = MW_PHASE_ENDED;
        set_log(g, "Cistern cleared! The landing pad is yours.");
    }
}

static int pick_world_ray(const MK_World *w, float nx, float ny, float out_xyz[3]) {
    float p[3];
    /* Check raised east pier first (z=0.72), then dry deck (0.0), then basin (-0.22). */
    if (mk_cam_pick_ground(&w->cam, nx, ny, 0.72f, p) &&
        mk_sample_ground_z(w, p[0], p[1]) > 0.50f) {
        out_xyz[0] = p[0]; out_xyz[1] = p[1]; out_xyz[2] = p[2];
        return 1;
    }
    if (mk_cam_pick_ground(&w->cam, nx, ny, 0.0f, p)) {
        float gz = mk_sample_ground_z(w, p[0], p[1]);
        if (gz >= -0.05f && gz <= 0.55f) {
            out_xyz[0] = p[0]; out_xyz[1] = p[1]; out_xyz[2] = gz;
            return 1;
        }
    }
    if (mk_cam_pick_ground(&w->cam, nx, ny, -0.22f, p)) {
        out_xyz[0] = p[0]; out_xyz[1] = p[1]; out_xyz[2] = mk_sample_ground_z(w, p[0], p[1]);
        return 1;
    }
    return 0;
}

static uint32_t find_enemy_near(const MK_World *w, float wx, float wy, float max_r) {
    uint32_t best = UINT32_MAX;
    float best_d2 = max_r * max_r;
    for (uint32_t i = 0u; i < w->entity_count; ++i) {
        float dx, dy, d2;
        if (w->team[i] != MK_TEAM_ENEMY || !(w->flags[i] & MK_ENT_ALIVE)) continue;
        dx = w->px[i] - wx;
        dy = w->py[i] - wy;
        d2 = dx * dx + dy * dy;
        if (d2 <= best_d2) { best_d2 = d2; best = i; }
    }
    return best;
}

static void spawn_tracer(MK_World *w, uint32_t a, uint32_t b) {
    float dx = w->px[b] - w->px[a];
    float dy = w->py[b] - w->py[a];
    float dl = sqrtf(dx * dx + dy * dy);
    if (dl > 0.1f) {
        mk_spawn_entity(w, w->px[a] + (dx / dl) * 0.6f,
                        w->py[a] + (dy / dl) * 0.6f,
                        w->pz[a] + 0.35f,
                        (dx / dl) * 18.0f, (dy / dl) * 18.0f, 0.0f,
                        0.20f, 1.0f, 0.0f, MK_TEAM_PROJECTILE, 0u, MK_MESH_PROJECTILE, 2u);
    }
}

static int perform_attack(MwGame *g, uint32_t act, uint32_t eid) {
    int res = mk_tactical_attack(&g->world, act, eid);
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = g->goal_ty = -1;
    if (res != 0) {
        g->show_help = 0;
        spawn_tracer(&g->world, act, eid);
        if (act == g->oran_id && g->disguised_turns > 0u) {
            g->disguised_turns = 0u;
            update_entity_tints(g);
        }
        if (res == 2) {
            g->enemies_killed++;
            set_log(g, (eid == g->kess_id) ? "Warden Kess falls into the brine!"
                                            : "Guard neutralized!");
        } else if (res == 1) {
            char b[96];
            snprintf(b, sizeof(b), "%s hits target (%.0f HP left).",
                     (act == g->oran_id) ? "Oran" : "Tarek", g->world.hp[eid]);
            set_log(g, b);
        } else {
            set_log(g, "Shot sparks off wet stone — MISS!");
        }
        check_end_conditions(g);
        return 1;
    }
    set_log(g, "Cannot fire (low AP, range, or blocked LoS).");
    return 0;
}

static int perform_move(MwGame *g, uint32_t act, int32_t tx, int32_t ty) {
    if (mk_tactical_move(&g->world, act, tx, ty)) {
        g->show_help = 0;
        g->goal_tx = g->goal_ty = -1;
        if (g->cursor_active) {
            g->cursor_tx = tx;
            g->cursor_ty = ty;
        }
        if (mw_game_is_extraction_tile(tx, ty) && act == g->oran_id) {
            set_log(g, "Oran reaches the extraction skiff pad!");
        } else {
            set_log(g, mw_game_is_basin_tile(tx, ty)
                           ? "Wading through flooded salt water (2x AP cost)."
                           : "Repositioned.");
        }
        check_end_conditions(g);
        return 1;
    }
    set_log(g, "Cannot move there (blocked or low AP).");
    return 0;
}

static void preview_enemy_shot(MwGame *g, uint32_t act, uint32_t eid, const char *verb) {
    MK_ShotPreview pv;
    memset(&pv, 0, sizeof(pv));
    g->selected_enemy = eid;
    g->goal_tx = g->goal_ty = -1;
    if (mk_calc_shot_preview(&g->world, act, eid, &pv)) {
        char b[128];
        snprintf(b, sizeof(b), "%s: %.0f%% hit · %.0f dmg · %s%s",
                 verb, pv.hit_chance * 100.0f, pv.expected_dmg,
                 pv.flanked ? "FLANK" : (pv.cover_tier == 2 ? "HIGH COV" : (pv.cover_tier == 1 ? "LOW COV" : "OPEN")),
                 pv.high_ground > 0 ? " +HG" : (pv.high_ground < 0 ? " -HG" : ""));
        set_log(g, b);
    } else {
        set_log(g, !pv.has_los ? "No line of sight." : "Target out of range.");
    }
}

static void preview_cursor_tile(MwGame *g) {
    uint32_t act = mk_tactical_active_unit(&g->world);
    uint32_t eid;
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return;
    eid = find_enemy_near(&g->world, (float)g->cursor_tx + 0.5f, (float)g->cursor_ty + 0.5f, 0.72f);
    if (eid != UINT32_MAX) {
        preview_enemy_shot(g, act, eid, "[A] Fire");
        return;
    }
    g->selected_enemy = UINT32_MAX;
    if (g->cursor_tx == (int32_t)g->world.px[act] && g->cursor_ty == (int32_t)g->world.py[act]) {
        g->goal_tx = g->goal_ty = -1;
        set_log(g, "D-Pad aim · A move/fire · RB target · X Shift · Y End Turn");
        return;
    }
    {
        int32_t path_xy[128];
        float cost = 0.0f;
        uint32_t steps = mk_find_path(&g->world, (int32_t)g->world.px[act], (int32_t)g->world.py[act],
                                      g->cursor_tx, g->cursor_ty, path_xy, 64u, &cost);
        if (steps > 0u) {
            char b[128];
            g->goal_tx = g->cursor_tx;
            g->goal_ty = g->cursor_ty;
            snprintf(b, sizeof(b), "[A] Move: %ut (%.1f AP)%s%s",
                     steps, cost,
                     cost <= g->world.cold[act].ap + 1e-4f ? "" : " [LOW AP]",
                     mw_game_is_extraction_tile(g->cursor_tx, g->cursor_ty) ? " · SKIFF PAD" : "");
            set_log(g, b);
        } else {
            g->goal_tx = g->goal_ty = -1;
            set_log(g, "Blocked tile.");
        }
    }
}

static void pan_cam_to_tile(MwGame *g, int32_t tx, int32_t ty) {
    g->cam_goal[0] = (float)tx + 0.5f;
    g->cam_goal[1] = (float)ty + 0.5f;
    g->cam_goal[2] = mk_sample_ground_z(&g->world, g->cam_goal[0], g->cam_goal[1]) + 0.35f;
    g->follow_cam_dirty = 1;
}

void mw_game_cursor_move(MwGame *g, int32_t sx, int32_t sy) {
    int32_t dx = 0, dy = 0;
    float vx, vy;
    if (!g || g->phase != MW_PHASE_COMBAT || (sx == 0 && sy == 0)) return;
    if (!g->cursor_active) {
        uint32_t act = mk_tactical_active_unit(&g->world);
        g->cursor_active = 1;
        if (act != UINT32_MAX) {
            g->cursor_tx = (int32_t)g->world.px[act];
            g->cursor_ty = (int32_t)g->world.py[act];
        }
    }
    /* Camera-relative cardinal step snapped to dominant horizontal/vertical world axis */
    vx = (float)sx * g->world.cam.right[0] + (float)sy * g->world.cam.forward[0];
    vy = (float)sx * g->world.cam.right[1] + (float)sy * g->world.cam.forward[1];
    if (fabsf(vx) >= fabsf(vy)) dx = (vx >= 0.0f) ? 1 : -1;
    else                        dy = (vy >= 0.0f) ? 1 : -1;

    g->cursor_tx += dx;
    g->cursor_ty += dy;
    if (g->cursor_tx < 0) g->cursor_tx = 0;
    if (g->cursor_tx >= (int32_t)MW_MAP_W) g->cursor_tx = (int32_t)MW_MAP_W - 1;
    if (g->cursor_ty < 0) g->cursor_ty = 0;
    if (g->cursor_ty >= (int32_t)MW_MAP_H) g->cursor_ty = (int32_t)MW_MAP_H - 1;

    preview_cursor_tile(g);
    if (fabsf((float)g->cursor_tx + 0.5f - g->world.cam.target[0]) > 5.5f ||
        fabsf((float)g->cursor_ty + 0.5f - g->world.cam.target[1]) > 3.5f) {
        pan_cam_to_tile(g, g->cursor_tx, g->cursor_ty);
    }
}

int mw_game_cursor_confirm(MwGame *g) {
    uint32_t act, eid;
    if (!g) return 0;
    if (g->phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g->story);
        if (!g->story.showing_outcome && b && b->kind == MW_BEAT_CHOICE) {
            return mw_game_choose_dialogue(g, g->dlg_cursor);
        }
        return mw_game_advance_story(g);
    }
    if (g->phase == MW_PHASE_ENDED) {
        mw_game_reset(g, g->rng_seed);
        return 1;
    }
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (!g->cursor_active) {
        mw_game_cursor_focus_unit(g);
        return 1;
    }
    eid = find_enemy_near(&g->world, (float)g->cursor_tx + 0.5f, (float)g->cursor_ty + 0.5f, 0.72f);
    if (eid != UINT32_MAX) {
        return perform_attack(g, act, eid);
    }
    if (g->cursor_tx == (int32_t)g->world.px[act] && g->cursor_ty == (int32_t)g->world.py[act]) {
        set_log(g, "Move cursor with D-Pad, RB cycles enemies, Y ends turn.");
        return 0;
    }
    return perform_move(g, act, g->cursor_tx, g->cursor_ty);
}

void mw_game_cursor_focus_unit(MwGame *g) {
    uint32_t act;
    if (!g || g->phase != MW_PHASE_COMBAT) return;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX) return;
    g->cursor_active  = 1;
    g->cursor_tx      = (int32_t)g->world.px[act];
    g->cursor_ty      = (int32_t)g->world.py[act];
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = g->goal_ty = -1;
    pan_cam_to_tile(g, g->cursor_tx, g->cursor_ty);
    set_log(g, "D-Pad aim · A move/fire · RB target · X Shift · Y End Turn");
}

void mw_game_cursor_cancel(MwGame *g) {
    if (!g || g->phase != MW_PHASE_COMBAT) return;
    mw_game_cursor_focus_unit(g);
}

void mw_game_cursor_next_enemy(MwGame *g) {
    uint32_t enemies[MW_MAX_ENTITIES];
    uint32_t n = 0u, pick;
    uint32_t act;
    if (!g || g->phase != MW_PHASE_COMBAT) return;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX) return;
    for (uint32_t i = 0u; i < g->world.entity_count && n < MW_MAX_ENTITIES; ++i) {
        if (g->world.team[i] == MK_TEAM_ENEMY && (g->world.flags[i] & MK_ENT_ALIVE)) {
            enemies[n++] = i;
        }
    }
    if (n == 0u) return;
    pick = enemies[(uint32_t)(g->pad_enemy_cycle++) % n];
    g->cursor_active = 1;
    g->cursor_tx = (int32_t)g->world.px[pick];
    g->cursor_ty = (int32_t)g->world.py[pick];
    preview_enemy_shot(g, act, pick, "[A] Fire");
    pan_cam_to_tile(g, g->cursor_tx, g->cursor_ty);
}

int mw_game_tap_world(MwGame *g, float nx, float ny) {
    float wp[3];
    uint32_t act, eid;
    if (!g || g->phase != MW_PHASE_COMBAT) return 0;
    g->cursor_active = 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (!pick_world_ray(&g->world, nx, ny, wp)) return 0;

    eid = find_enemy_near(&g->world, wp[0], wp[1], 1.15f);
    if (eid != UINT32_MAX) {
        if (g->selected_enemy == eid) {
            return perform_attack(g, act, eid);
        }
        preview_enemy_shot(g, act, eid, "Tap again to fire");
        return 1;
    }

    {
        int32_t tx = (int32_t)floorf(wp[0]);
        int32_t ty = (int32_t)floorf(wp[1]);
        if (tx < 0 || ty < 0 || (uint32_t)tx >= MW_MAP_W || (uint32_t)ty >= MW_MAP_H) return 0;
        g->selected_enemy = UINT32_MAX;
        if (g->goal_tx == tx && g->goal_ty == ty) {
            return perform_move(g, act, tx, ty);
        }
        {
            int32_t path_xy[128];
            float cost = 0.0f;
            uint32_t steps = mk_find_path(&g->world, (int32_t)g->world.px[act], (int32_t)g->world.py[act],
                                          tx, ty, path_xy, 64u, &cost);
            if (steps > 0u) {
                char b[128];
                g->goal_tx = tx;
                g->goal_ty = ty;
                snprintf(b, sizeof(b), "Tap again to move: %ut (%.1f AP)%s%s",
                         steps, cost,
                         cost <= g->world.cold[act].ap + 1e-4f ? "" : " [LOW AP]",
                         mw_game_is_extraction_tile(tx, ty) ? " · SKIFF PAD" : "");
                set_log(g, b);
                return 1;
            }
        }
    }
    return 0;
}

int mw_game_activate_shift(MwGame *g) {
    uint32_t act;
    if (!g || g->phase != MW_PHASE_COMBAT) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act != g->oran_id) {
        set_log(g, "Only Oran can reshape his face.");
        return 0;
    }
    if (g->disguised_turns > 0u) {
        set_log(g, "Disguise is already active (breaks on attack or close scan).");
        return 0;
    }
    if (g->shift_charges == 0u) {
        set_log(g, "Exhausted — your body cannot shift again this escape.");
        return 0;
    }
    if (g->world.hp[act] <= MW_SHIFT_HP_COST + 2.0f) {
        set_log(g, "Too wounded to reshape bone and skin (need >8 HP).");
        return 0;
    }
    if (g->world.cold[act].ap < MW_SHIFT_AP_COST) {
        set_log(g, "Need 3.0 AP to Shift.");
        return 0;
    }
    g->world.cold[act].ap -= MW_SHIFT_AP_COST;
    g->world.hp[act]      -= MW_SHIFT_HP_COST;
    g->shift_charges--;
    g->disguised_turns = 1u;
    update_entity_tints(g);
    set_log(g, "SHIFT (-6 HP strain, -3 AP): distant guards hesitate; close scanners & Kess still spot you!");
    return 1;
}

static void tick_bribe_reinforcement(MwGame *g) {
    if (!(g->story.flags & MW_FLAG_BRIBED_KESS) || g->reinf_spawned) return;
    if (g->world.tactical.round_index < 3u) return;
    g->reinf_spawned = 1;
    {
        uint32_t rid = spawn_unit(g, 18.0f, 7.0f, MK_TEAM_ENEMY, MK_MESH_ENEMY, 30.0f, 12.0f, 10.5f, 8.0f);
        if (rid != UINT32_MAX && g->world.tactical.order_count < MK_MAX_TACTICAL_UNITS) {
            g->world.tactical.order_ids[g->world.tactical.order_count++] = rid;
        }
        update_entity_tints(g);
        set_log(g, "ALERT! Kess's bribe ping brought a Concord backup trooper to the ramp!");
    }
}

static void tick_maren_heal(MwGame *g) {
    float dx, dy;
    if (g->maren_id == UINT32_MAX || g->oran_id == UINT32_MAX) return;
    if (!(g->world.flags[g->maren_id] & MK_ENT_ALIVE)) return;
    if (!(g->world.flags[g->oran_id] & MK_ENT_ALIVE)) return;
    dx = g->world.px[g->maren_id] - g->world.px[g->oran_id];
    dy = g->world.py[g->maren_id] - g->world.py[g->oran_id];
    if (dx * dx + dy * dy <= 3.5f * 3.5f && g->world.hp[g->oran_id] < g->world.cold[g->oran_id].max_hp) {
        float nhp = g->world.hp[g->oran_id] + 5.0f;
        if (nhp > g->world.cold[g->oran_id].max_hp) nhp = g->world.cold[g->oran_id].max_hp;
        g->world.hp[g->oran_id] = nhp;
        set_log(g, "Maren patches Oran's wounds (+5 HP).");
    }
}

static void tick_rising_tide(MwGame *g) {
    uint32_t rnd = g->world.tactical.round_index;
    uint32_t surge_hits = 0u;
    if (rnd < g->tide_start_round || rnd <= g->last_surge_round) return;
    g->last_surge_round = rnd;
    if (g->tide_level < 3u) g->tide_level++;
    update_water_colors(g);
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if (!(g->world.flags[i] & MK_ENT_ALIVE)) continue;
        if (g->world.team[i] != MK_TEAM_SQUAD && g->world.team[i] != MK_TEAM_ENEMY) continue;
        if (mw_game_is_basin_tile((int32_t)g->world.px[i], (int32_t)g->world.py[i])) {
            g->world.hp[i] -= 4.0f;
            surge_hits++;
            if (g->world.hp[i] <= 0.0f) {
                g->world.hp[i] = 0.0f;
                g->world.flags[i] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
            }
        }
    }
    if (surge_hits > 0u) {
        set_log(g, "RISING TIDE! Surge lashes the flooded pit (-4 HP)!");
    } else {
        set_log(g, "RISING TIDE! Brine foams higher across the west basin.");
    }
}

static int enemy_sees_through_disguise(const MwGame *g, uint32_t enemy_id) {
    float dx, dy, scan_r;
    if (g->oran_id == UINT32_MAX || !(g->world.flags[g->oran_id] & MK_ENT_ALIVE)) return 0;
    dx = g->world.px[enemy_id] - g->world.px[g->oran_id];
    dy = g->world.py[enemy_id] - g->world.py[g->oran_id];
    /* Warden Kess knows your face up to 7 tiles; regular guards spot you within 4.5 tiles. */
    scan_r = (enemy_id == g->kess_id) ? 7.0f : 4.5f;
    return (dx * dx + dy * dy <= scan_r * scan_r) ? 1 : 0;
}

int mw_game_end_turn(MwGame *g) {
    uint32_t guard = 0u, ai_acts = 0u, fooled = 0u;
    uint32_t prev_round = g ? g->world.tactical.round_index : 0u;
    int pierced = 0;
    if (!g || g->phase != MW_PHASE_COMBAT) return 0;
    check_end_conditions(g);
    if (g->phase != MW_PHASE_COMBAT) return 1;
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = g->goal_ty = -1;
    g->turns_taken++;

    if (!mk_tactical_end_turn(&g->world)) {
        check_end_conditions(g);
        return 0;
    }

    while (g->phase == MW_PHASE_COMBAT && g->world.tactical.winner_team == 0u &&
           guard++ < MK_MAX_TACTICAL_UNITS) {
        uint32_t act = mk_tactical_active_unit(&g->world);
        if (act == UINT32_MAX || g->world.team[act] == MK_TEAM_SQUAD) break;
        if (g->world.team[act] == MK_TEAM_ENEMY) {
            if (g->disguised_turns > 0u && g->oran_id != UINT32_MAX) {
                if (enemy_sees_through_disguise(g, act)) {
                    g->disguised_turns = 0u;
                    pierced = 1;
                    update_entity_tints(g);
                    ai_acts += (uint32_t)mk_tactical_step_enemy_ai(&g->world, act);
                } else {
                    int ally_alive = ((g->tarek_id != UINT32_MAX && (g->world.flags[g->tarek_id] & MK_ENT_ALIVE)) ||
                                      (g->maren_id != UINT32_MAX && (g->world.flags[g->maren_id] & MK_ENT_ALIVE)));
                    if (ally_alive) {
                        uint8_t saved_team = g->world.team[g->oran_id];
                        g->world.team[g->oran_id] = MK_TEAM_NEUTRAL;
                        ai_acts += (uint32_t)mk_tactical_step_enemy_ai(&g->world, act);
                        g->world.team[g->oran_id] = saved_team;
                    } else {
                        fooled++;
                    }
                }
            } else {
                ai_acts += (uint32_t)mk_tactical_step_enemy_ai(&g->world, act);
            }
        }
        if (!mk_tactical_end_turn(&g->world)) break;
    }

    if (g->disguised_turns > 0u) {
        g->disguised_turns--;
        if (g->disguised_turns == 0u) update_entity_tints(g);
    }

    if (g->world.tactical.round_index > prev_round) {
        tick_maren_heal(g);
        tick_bribe_reinforcement(g);
    }
    tick_rising_tide(g);
    check_end_conditions(g);

    if (g->phase == MW_PHASE_COMBAT) {
        if (pierced) {
            set_log(g, "Scanner pierced your stolen face! Guards open fire.");
        } else if (fooled > 0u && ai_acts == 0u) {
            set_log(g, "Guards fooled by your borrowed face — move fast!");
        } else if (ai_acts > 0u && g->last_surge_round != g->world.tactical.round_index) {
            char b[96];
            snprintf(b, sizeof(b), "Round %u · Enemy made %u move%s.",
                     g->world.tactical.round_index, ai_acts, ai_acts == 1u ? "" : "s");
            set_log(g, b);
        }
        if (g->cursor_active) {
            uint32_t na = mk_tactical_active_unit(&g->world);
            if (na != UINT32_MAX) {
                g->cursor_tx = (int32_t)g->world.px[na];
                g->cursor_ty = (int32_t)g->world.py[na];
            }
        }
        set_cam_follow_active(g);
    }
    return 1;
}

void mw_game_recenter_cam(MwGame *g) {
    if (!g) return;
    if (g->phase == MW_PHASE_STORY) {
        apply_story_focus(g);
    } else {
        set_cam_follow_active(g);
    }
}

void mw_game_tick(MwGame *g, float dt) {
    if (!g) return;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;
    g->sim_time += dt;
    if (g->breach_flash > 0.0f) {
        g->breach_flash -= dt * 0.85f;
        if (g->breach_flash < 0.0f) g->breach_flash = 0.0f;
    }

    /* North crimson alarm light (pulses intensely right when the breach tears open) */
    if (g->world.static_light_count > 2u) {
        g->world.lights[2].intensity = 2.4f + 0.8f * sinf(g->sim_time * 5.2f) + 4.5f * g->breach_flash;
    }
    /* Soft pulse on green extraction pad beacon */
    if (g->world.static_light_count > 7u) {
        g->world.lights[7].intensity = 3.0f + 0.7f * sinf(g->sim_time * 2.8f);
    }

    /* Slow atmospheric camera drift behind the full-screen prologue/title cards */
    if (g->phase == MW_PHASE_STORY && mw_story_is_fullscreen(&g->story)) {
        g->world.cam.yaw = -1.52f + 0.14f * sinf(g->sim_time * 0.22f);
        mk_cam_update(&g->world.cam);
    } else if (g->follow_cam_dirty) {
        float k = 1.0f - expf(-dt * 4.5f);
        float *t = g->world.cam.target;
        t[0] += (g->cam_goal[0] - t[0]) * k;
        t[1] += (g->cam_goal[1] - t[1]) * k;
        t[2] += (g->cam_goal[2] - t[2]) * k;
        if (fabsf(g->cam_goal[0] - t[0]) < 0.05f && fabsf(g->cam_goal[1] - t[1]) < 0.05f) {
            g->follow_cam_dirty = 0;
        }
        mk_cam_update(&g->world.cam);
    }

    mk_step_fused_soa(&g->world, dt);
}

static int project_world_label(const MK_Camera3D *c, float wx, float wy, float wz,
                               float max_sy, float *out_sx, float *out_sy) {
    const float *vp = c->view_proj;
    float cx = vp[0] * wx + vp[4] * wy + vp[8]  * wz + vp[12];
    float cy = vp[1] * wx + vp[5] * wy + vp[9]  * wz + vp[13];
    float cw = vp[3] * wx + vp[7] * wy + vp[11] * wz + vp[15];
    float sx, sy;
    if (cw <= 0.1f) return 0;
    sx = (cx / cw) * 0.5f + 0.5f;
    sy = 0.5f - (cy / cw) * 0.5f;
    if (sx < -0.05f || sx > 1.05f || sy < 0.02f || sy > max_sy) return 0;
    *out_sx = sx;
    *out_sy = sy;
    return 1;
}

uint32_t mw_game_build_labels(const MwGame *g, MwLabel *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    uint32_t act;
    float sx, sy, max_sy;
    if (!g || !out || max_out == 0u || g->phase == MW_PHASE_ENDED) return 0u;
    /* Keep Prelude, Title, Narration, and Outcome beats spotless and cinematic! */
    if (g->phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g->story);
        if (!b || g->story.showing_outcome || b->kind != MW_BEAT_CHOICE) return 0u;
    }
    max_sy = (g->phase == MW_PHASE_STORY) ? 0.48f : 0.98f;
    act = (g->phase == MW_PHASE_COMBAT) ? mk_tactical_active_unit(&g->world) : UINT32_MAX;

    /* Always label the green boat escape pad cleanly above the pier guard */
    if (cnt < max_out && project_world_label(&g->world.cam, 22.4f, 7.6f, 3.65f, max_sy, &sx, &sy)) {
        MwLabel *l = &out[cnt++];
        l->sx = sx; l->sy = sy; l->hp_frac = -1.0f;
        l->kind = MW_LBL_EXTRACT; l->is_active = 1u;
        snprintf(l->text, sizeof(l->text), "ESCAPE PAD");
    }

    for (uint32_t i = 0u; i < g->world.entity_count && cnt < max_out; ++i) {
        MwLabel *l;
        float max_hp, hp_f;
        if (!(g->world.flags[i] & MK_ENT_ALIVE)) continue;
        if (g->world.team[i] != MK_TEAM_SQUAD && g->world.team[i] != MK_TEAM_ENEMY) continue;
        if (!project_world_label(&g->world.cam, g->world.px[i], g->world.py[i],
                                 g->world.pz[i] + 2.75f, max_sy, &sx, &sy)) {
            continue;
        }
        max_hp = g->world.cold[i].max_hp > 0.1f ? g->world.cold[i].max_hp : 1.0f;
        hp_f = g->world.hp[i] / max_hp;
        if (hp_f < 0.0f) hp_f = 0.0f;
        if (hp_f > 1.0f) hp_f = 1.0f;

        l = &out[cnt++];
        l->sx = sx;
        l->sy = sy;
        l->hp_frac = (g->phase == MW_PHASE_COMBAT) ? hp_f : -1.0f;
        l->is_active = (i == act) ? 1u : 0u;
        if (i == g->oran_id) {
            l->kind = MW_LBL_ORAN;
            snprintf(l->text, sizeof(l->text), "%s",
                     (g->disguised_turns > 0u) ? "ORAN [MASKED]" : "ORAN (YOU)");
        } else if (i == g->tarek_id) {
            l->kind = (g->phase == MW_PHASE_COMBAT) ? MW_LBL_ALLY : MW_LBL_PRISONER;
            snprintf(l->text, sizeof(l->text), "%s",
                     (g->phase == MW_PHASE_COMBAT) ? "TAREK (FIGHTER)" : "TAREK (REBEL)");
        } else if (i == g->maren_id) {
            l->kind = MW_LBL_MAREN;
            snprintf(l->text, sizeof(l->text), "%s",
                     (g->phase == MW_PHASE_COMBAT) ? "MAREN (MEDIC)" : "MAREN (ARCHIVIST)");
        } else if (i == g->kess_id) {
            l->kind = MW_LBL_WARDEN;
            snprintf(l->text, sizeof(l->text), "KESS (WARDEN)");
        } else {
            l->kind = MW_LBL_ENEMY;
            snprintf(l->text, sizeof(l->text), "GUARD");
        }
    }
    return cnt;
}

uint32_t mw_game_build_overlay(MwGame *g, MK_Instance *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    float bob = 0.14f * sinf(g->sim_time * 3.8f);
    if (!g || !out || max_out == 0u) return 0u;

    /* Glowing emerald extraction beacons on the raised east landing pad */
    add_marker(out, &cnt, max_out, 21.5f, 6.5f, 0.72f, 1.35f + bob, 1.05f, 0xFF88FF44u, 0xFFE00001u);
    add_marker(out, &cnt, max_out, 22.5f, 6.5f, 0.72f, 1.35f - bob, 1.05f, 0xFF88FF44u, 0xFFE00002u);

    if (g->phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g->story);
        if (!b || mw_story_is_fullscreen(&g->story)) return cnt;
        if (g->oran_id != UINT32_MAX) {
            add_marker(out, &cnt, max_out, g->world.px[g->oran_id], g->world.py[g->oran_id],
                       g->world.pz[g->oran_id], 2.45f + bob, 1.15f, 0xFF98F5A0u, 0xFFE00010u);
        }
        if (g->kess_id != UINT32_MAX && (g->world.flags[g->kess_id] & MK_ENT_ALIVE)) {
            add_marker(out, &cnt, max_out, g->world.px[g->kess_id], g->world.py[g->kess_id],
                       g->world.pz[g->kess_id], 2.45f - bob, 1.05f, 0xFF40B8F0u, 0xFFE00011u);
        }
        if (g->tarek_id != UINT32_MAX && (g->world.flags[g->tarek_id] & MK_ENT_ALIVE) &&
            b->focus_kind == MW_FOCUS_BREACH_ALL) {
            add_marker(out, &cnt, max_out, g->world.px[g->tarek_id], g->world.py[g->tarek_id],
                       g->world.pz[g->tarek_id], 2.65f + bob, 1.20f, 0xFF5555FFu, 0xFFE00012u);
        }
        if (g->maren_id != UINT32_MAX && (g->world.flags[g->maren_id] & MK_ENT_ALIVE) &&
            b->focus_kind == MW_FOCUS_BREACH_ALL) {
            add_marker(out, &cnt, max_out, g->world.px[g->maren_id], g->world.py[g->maren_id],
                       g->world.pz[g->maren_id], 2.65f - bob, 1.15f, 0xFFF8E8B0u, 0xFFE00013u);
        }
        return cnt;
    }

    if (g->phase != MW_PHASE_COMBAT) return cnt;

    /* Active unit beacon */
    {
        uint32_t act = mk_tactical_active_unit(&g->world);
        if (act != UINT32_MAX && (g->world.flags[act] & MK_ENT_ALIVE)) {
            uint32_t col = (act == g->oran_id && g->disguised_turns > 0u) ? 0xFFF8D860u : 0xFF3AD8FFu;
            add_marker(out, &cnt, max_out, g->world.px[act], g->world.py[act],
                       g->world.pz[act], 2.48f + bob, 1.15f, col, 0xFFFF0001u);
        }
        /* Disguised shimmer ring above Oran */
        if (g->oran_id != UINT32_MAX && g->disguised_turns > 0u &&
            (g->world.flags[g->oran_id] & MK_ENT_ALIVE)) {
            for (uint32_t k = 0u; k < 3u; ++k) {
                float a = g->sim_time * 2.6f + (float)k * 2.0943951f;
                add_marker(out, &cnt, max_out,
                           g->world.px[g->oran_id] + cosf(a) * 0.55f,
                           g->world.py[g->oran_id] + sinf(a) * 0.55f,
                           g->world.pz[g->oran_id], 1.75f, 0.45f, 0xFFF8D860u, 0xFFFF0020u + k);
            }
        }
        /* Gamepad 3D tile cursor reticle */
        if (g->cursor_active) {
            float cx = (float)g->cursor_tx + 0.5f;
            float cy = (float)g->cursor_ty + 0.5f;
            float cz = mk_sample_ground_z(&g->world, cx, cy);
            uint32_t ccol = (g->selected_enemy != UINT32_MAX) ? 0xFF5566FFu
                          : (mw_game_is_extraction_tile(g->cursor_tx, g->cursor_ty) ? 0xFF88FF66u : 0xFFFAFAFFu);
            add_marker(out, &cnt, max_out, cx, cy, cz, 0.90f + bob, 0.95f, ccol, 0xFFFF0090u);
        }
        /* Target reticle */
        if (g->selected_enemy != UINT32_MAX && g->selected_enemy < g->world.entity_count &&
            (g->world.flags[g->selected_enemy] & MK_ENT_ALIVE)) {
            add_marker(out, &cnt, max_out,
                       g->world.px[g->selected_enemy], g->world.py[g->selected_enemy],
                       g->world.pz[g->selected_enemy], 2.35f + bob, 1.25f, 0xFF4444FFu, 0xFFFF0002u);
        } else if (act != UINT32_MAX && g->goal_tx >= 0 && g->goal_ty >= 0) {
            int32_t path_xy[128];
            float cost = 0.0f;
            uint32_t steps = mk_find_path(&g->world, (int32_t)g->world.px[act], (int32_t)g->world.py[act],
                                          g->goal_tx, g->goal_ty, path_xy, 64u, &cost);
            int afford = (cost <= g->world.cold[act].ap + 1e-4f);
            uint32_t col_step = afford ? 0xFFFFE638u : 0xFF3888FFu;
            uint32_t col_goal = afford ? 0xFF60F560u : 0xFF3C58FFu;
            for (uint32_t i = 0u; i < steps; ++i) {
                float tx = (float)path_xy[i * 2u] + 0.5f;
                float ty = (float)path_xy[i * 2u + 1u] + 0.5f;
                float gz = mk_sample_ground_z(&g->world, tx, ty);
                int last = (i + 1u == steps);
                add_marker(out, &cnt, max_out, tx, ty, gz,
                           last ? 0.52f : 0.34f, last ? 0.90f : 0.56f,
                           last ? col_goal : col_step, 0xFFFF0100u + i);
            }
        }
    }
    return cnt;
}

const char *mw_game_outcome_title(MwOutcome o) {
    switch (o) {
        case MW_OUTCOME_EXTRACTED: return "ESCAPED!";
        case MW_OUTCOME_CLEARED:   return "ALL GUARDS DEFEATED!";
        case MW_OUTCOME_CAPTURED:  return "CAPTURED";
        default:                   return "IN PROGRESS";
    }
}

const char *mw_game_build_hud_text(MwGame *g, char *buf, uint32_t buf_sz) {
    if (!g || !buf || buf_sz == 0u) return "";
    if (g->phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g->story);
        snprintf(buf, buf_sz, "MASKWARD · %s", b ? b->kicker : "ACT I");
    } else if (g->phase == MW_PHASE_COMBAT) {
        uint32_t act = mk_tactical_active_unit(&g->world);
        uint32_t enemies = count_alive_enemies(g);
        const char *who = (act == g->tarek_id) ? "TAREK (Ally)"
                        : ((act == g->maren_id) ? "MAREN (Medic)" : "ORAN (You)");
        float hp = (act != UINT32_MAX) ? g->world.hp[act] : 0.0f;
        float mhp = (act != UINT32_MAX) ? g->world.cold[act].max_hp : 1.0f;
        float ap = (act != UINT32_MAX) ? g->world.cold[act].ap : 0.0f;
        snprintf(buf, buf_sz, "R%u · %s · HP %.0f/%.0f · AP %.1f · %u guards%s%s",
                 g->world.tactical.round_index, who, hp, mhp, ap, enemies,
                 g->disguised_turns > 0u ? " · MASKED" : "",
                 (g->world.tactical.round_index + 1u >= g->tide_start_round) ? " · FLOODING!" : "");
    } else {
        snprintf(buf, buf_sz, "MASKWARD · %s  (Round %u · %u down)",
                 mw_game_outcome_title(g->outcome), g->world.tactical.round_index, g->enemies_killed);
    }
    return buf;
}
