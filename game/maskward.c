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

static void push_sound(MwGame *g, MwSoundId s) {
    uint32_t next;
    if (!g || s == MW_SND_NONE) return;
    next = (g->snd_tail + 1u) % MW_MAX_SND_Q;
    if (next == g->snd_head) return; /* drop oldest overflow silently */
    g->snd_q[g->snd_tail] = (uint8_t)s;
    g->snd_tail = next;
}

int mw_game_pop_sound(MwGame *g) {
    int s;
    if (!g || g->snd_head == g->snd_tail) return (int)MW_SND_NONE;
    s = (int)g->snd_q[g->snd_head];
    g->snd_head = (g->snd_head + 1u) % MW_MAX_SND_Q;
    return s;
}

static void spawn_popup(MwGame *g, float wx, float wy, float wz, uint32_t argb, const char *text) {
    uint32_t slot = 0u;
    float oldest = -1.0f;
    if (!g || !text) return;
    for (uint32_t i = 0u; i < MW_MAX_POPUPS; ++i) {
        if (!g->popups[i].active) { slot = i; break; }
        if (g->popups[i].age > oldest) { oldest = g->popups[i].age; slot = i; }
    }
    g->popups[slot].wx = wx;
    g->popups[slot].wy = wy;
    g->popups[slot].wz = wz + 1.35f;
    g->popups[slot].age = 0.0f;
    g->popups[slot].life = 1.15f;
    g->popups[slot].argb = argb;
    g->popups[slot].active = 1u;
    snprintf(g->popups[slot].text, sizeof(g->popups[slot].text), "%s", text);
}

static MwVfx *alloc_vfx(MwGame *g) {
    uint32_t slot = 0u;
    float oldest = -1.0f;
    for (uint32_t i = 0u; i < MW_MAX_VFX; ++i) {
        if (g->vfx[i].kind == MW_VFX_NONE) { slot = i; break; }
        if (g->vfx[i].age > oldest) { oldest = g->vfx[i].age; slot = i; }
    }
    memset(&g->vfx[slot], 0, sizeof(g->vfx[slot]));
    return &g->vfx[slot];
}

static void spawn_vfx_muzzle(MwGame *g, float x, float y, float z, float yaw, uint32_t abgr) {
    MwVfx *v = alloc_vfx(g);
    v->kind = MW_VFX_MUZZLE;
    v->age = 0.0f;
    v->life = 0.14f;
    v->x0 = x + cosf(yaw) * 0.55f;
    v->y0 = y + sinf(yaw) * 0.55f;
    v->z0 = z + 0.92f;
    v->scale = 1.05f;
    v->abgr = abgr;
}

static void spawn_vfx_tracer(MwGame *g, float x0, float y0, float z0,
                             float x1, float y1, float z1,
                             float delay, float life, float scale, uint32_t abgr) {
    MwVfx *v = alloc_vfx(g);
    float yaw = atan2f(y1 - y0, x1 - x0);
    v->kind = MW_VFX_TRACER;
    v->age = -delay;
    v->life = life;
    v->x0 = x0 + cosf(yaw) * 0.55f;
    v->y0 = y0 + sinf(yaw) * 0.55f;
    v->z0 = z0 + 0.92f;
    v->x1 = x1;
    v->y1 = y1;
    v->z1 = z1 + 0.90f;
    v->yaw = yaw;
    v->scale = scale;
    v->abgr = abgr;
}

static void spawn_vfx_sparks(MwGame *g, float x, float y, float z, uint32_t abgr, int count) {
    for (int i = 0; i < count; ++i) {
        MwVfx *v = alloc_vfx(g);
        float ang = (float)i * (6.2831853f / (float)(count > 0 ? count : 1)) + g->sim_time * 3.1f;
        float spd = 2.6f + (float)(i & 1) * 1.4f;
        v->kind = MW_VFX_SPARK;
        v->age = 0.0f;
        v->life = 0.34f;
        v->x0 = x;
        v->y0 = y;
        v->z0 = z + 0.95f;
        v->vx = cosf(ang) * spd;
        v->vy = sinf(ang) * spd;
        v->vz = 1.6f + (float)(i % 3) * 0.7f;
        v->scale = 0.42f;
        v->abgr = abgr;
    }
}

static void spawn_vfx_ring(MwGame *g, float x, float y, float z, uint32_t abgr) {
    for (int i = 0; i < 6; ++i) {
        MwVfx *v = alloc_vfx(g);
        float ang = (float)i * 1.0471975f;
        v->kind = MW_VFX_RING;
        v->age = 0.0f;
        v->life = 0.48f;
        v->x0 = x;
        v->y0 = y;
        v->z0 = z + 0.85f;
        v->vx = cosf(ang) * 2.8f;
        v->vy = sinf(ang) * 2.8f;
        v->vz = 0.6f;
        v->scale = 0.50f;
        v->abgr = abgr;
    }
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
        if (i != g->kess_id && g->world.team[i] == MK_TEAM_ENEMY) {
            g->entity_tints[i] = TINT_TROOPER;
        }
        if (g->unit_flash[i] > 0.0f) {
            g->entity_tints[i] = MW_RGBA(255, 245, 224);
        }
    }
    g->entity_tints_dirty = 1;
}

static void step_world(MwGame *g, float dt) {
    MK_World *w = &g->world;
    mk_step_fused_soa(w, dt);
    /* Salt Cistern is a lit indoor arena: never erase alive guards from the 3D scene
     * just because a unit stepped behind a 1-tile pillar (LoS checks stay strict for fire). */
    for (uint32_t i = 0u; i < w->entity_count; ++i) {
        uint8_t fl = w->flags[i];
        float norm;
        int32_t q;
        MK_Instance *inst;
        if ((fl & (MK_ENT_ACTIVE | MK_ENT_ALIVE)) != (MK_ENT_ACTIVE | MK_ENT_ALIVE)) continue;
        if (w->team[i] != MK_TEAM_ENEMY) continue;
        if (fl & MK_ENT_VISIBLE) continue;
        fl |= MK_ENT_VISIBLE;
        w->flags[i] = fl;
        if (w->instance_count >= w->cfg.max_instances) continue;
        if (!mk_frustum_sphere_visible(&w->cam, w->px[i], w->py[i], w->pz[i] + 0.9f,
                                       w->radius[i] + w->cam.cull_radius_pad)) {
            continue;
        }
        norm = fmodf(w->yaw[i], 2.0f * MK_PI_F);
        if (norm < 0.0f) norm += 2.0f * MK_PI_F;
        norm /= (2.0f * MK_PI_F);
        q = (int32_t)(norm * 65536.0f);
        inst = &w->instances[w->instance_count++];
        inst->wx         = w->px[i];
        inst->wy         = w->py[i];
        inst->wz         = w->pz[i];
        inst->scale      = 1.0f;
        inst->yaw_u16    = (uint16_t)(q & 0xFFFF);
        inst->mesh_id    = w->mesh_id[i];
        inst->flags_team = (uint16_t)((uint16_t)fl | ((uint16_t)w->team[i] << 8));
        inst->height_q8  = 256u;
        inst->rgba_tint  = (fl & MK_ENT_IN_COVER) ? 0xFF5560FFu : 0xFF3E45EBu;
        inst->entity_id  = i;
    }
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
    g->atk_mode         = MW_ATK_SNAP;
    g->ai_q_head        = g->ai_q_tail = 0u;
    g->ai_timer         = 0.0f;
    g->ai_turn_running  = 0;
    g->cam_shake        = 0.0f;
    g->shake_ox         = 0.0f;
    g->shake_oy         = 0.0f;
    memset(g->unit_stance, 0, sizeof(g->unit_stance));
    memset(g->unit_flash, 0, sizeof(g->unit_flash));
    memset(g->vfx, 0, sizeof(g->vfx));
    memset(g->popups, 0, sizeof(g->popups));

    if (!combat_mode) {
        g->phase = MW_PHASE_STORY;
    }
    spawn_scene_cast(g, combat_mode);
    step_world(g, 0.016f);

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
        g->save_dirty = 1;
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
    push_sound(g, MW_SND_UI_TICK);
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
        g->cam_shake = 0.45f;
        spawn_vfx_ring(g, 9.5f, 13.0f, 0.25f, 0xFF4050FFu);
        push_sound(g, MW_SND_BREACH);
        update_entity_tints(g);
        step_world(g, 0.016f);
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
    step_world(g, 0.016f);
    apply_story_focus(g);
}

static void enter_combat_from_story(MwGame *g) {
    rebuild_world_for_phase(g, 1);
    push_sound(g, MW_SND_UI_CONFIRM);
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
    push_sound(g, MW_SND_UI_CONFIRM);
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
    push_sound(g, MW_SND_UI_CONFIRM);
    sync_story_stage(g);
}

int mw_game_choose_dialogue(MwGame *g, uint32_t choice_idx) {
    if (!g || g->phase != MW_PHASE_STORY) return 0;
    if (!mw_story_choose(&g->story, choice_idx)) return 0;
    g->dlg_cursor = 0u;
    push_sound(g, MW_SND_UI_CONFIRM);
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
    push_sound(g, MW_SND_UI_TICK);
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
        g->ai_turn_running = 0;
        g->ai_q_head = g->ai_q_tail = 0u;
        set_log(g, "Captured beneath Verkh. The tide keeps your face.");
        return;
    }
    {
        int32_t ox = (int32_t)g->world.px[g->oran_id];
        int32_t oy = (int32_t)g->world.py[g->oran_id];
        if (mw_game_is_extraction_tile(ox, oy)) {
            g->outcome = MW_OUTCOME_EXTRACTED;
            g->phase   = MW_PHASE_ENDED;
            g->ai_turn_running = 0;
            g->ai_q_head = g->ai_q_tail = 0u;
            set_log(g, "Extracted! The night skiff pulls away into the storm.");
            return;
        }
    }
    if (count_alive_enemies(g) == 0u || g->world.tactical.winner_team == MK_TEAM_SQUAD) {
        g->outcome = MW_OUTCOME_CLEARED;
        g->phase   = MW_PHASE_ENDED;
        g->ai_turn_running = 0;
        g->ai_q_head = g->ai_q_tail = 0u;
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

static uint32_t local_rng_next(uint32_t *state) {
    uint32_t x = (*state == 0u) ? 0x6D2B79F5u : *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static uint32_t abgr_to_argb(uint32_t c) {
    uint32_t a = c & 0xFF000000u;
    uint32_t r = c & 0x000000FFu;
    uint32_t g = c & 0x0000FF00u;
    uint32_t b = (c >> 16) & 0x000000FFu;
    return a | (r << 16) | g | b;
}

static int eval_tile_cover_tier(const MK_World *w, int32_t tx, int32_t ty) {
    static const int8_t OX[4] = { 1, -1, 0, 0 };
    static const int8_t OY[4] = { 0,  0, 1, -1 };
    int best = 0;
    for (int d = 0; d < 4; ++d) {
        uint8_t nt = mk_get_tile(w, tx + OX[d], ty + OY[d]);
        if (nt & MK_TILE_HIGH_COVER) return 2;
        if (nt & MK_TILE_LOW_COVER) best = 1;
    }
    return best;
}

static const char *unit_name(const MwGame *g, uint32_t id) {
    if (id == g->oran_id)  return "Oran";
    if (id == g->tarek_id) return "Tarek";
    if (id == g->maren_id) return "Maren";
    if (id == g->kess_id)  return "Kess";
    return "Guard";
}

const char *mw_game_atk_mode_label(MwAttackMode m) {
    switch (m) {
        case MW_ATK_AIMED:    return "AIMED";
        case MW_ATK_SUPPRESS: return "SUPPRESS";
        default:              return "SNAP";
    }
}

int mw_game_is_animating(const MwGame *g) {
    if (!g || g->phase != MW_PHASE_COMBAT) return 0;
    return (g->ai_turn_running || g->ai_q_head != g->ai_q_tail) ? 1 : 0;
}

void mw_game_set_attack_mode(MwGame *g, MwAttackMode mode) {
    if (!g || g->phase != MW_PHASE_COMBAT) return;
    if (mode != MW_ATK_SNAP && mode != MW_ATK_AIMED && mode != MW_ATK_SUPPRESS) return;
    g->atk_mode = mode;
    push_sound(g, MW_SND_UI_TICK);
    {
        char b[96];
        const char *desc = (mode == MW_ATK_AIMED) ? "5 AP · +20% hit · +30% dmg · CRIT"
                         : (mode == MW_ATK_SUPPRESS) ? "4 AP · +15% hit · Pins (-25% hit, -3 AP)"
                         : "3 AP · Quick fire · -5% hit";
        snprintf(b, sizeof(b), "Attack mode: %s (%s)", mw_game_atk_mode_label(mode), desc);
        set_log(g, b);
    }
}

void mw_game_cycle_attack_mode(MwGame *g) {
    if (!g || g->phase != MW_PHASE_COMBAT) return;
    MwAttackMode next = (MwAttackMode)(((int)g->atk_mode + 1) % 3);
    mw_game_set_attack_mode(g, next);
}

int mw_game_calc_shot(const MwGame *g, uint32_t att, uint32_t tgt, MwAttackMode mode, MwShotInfo *out) {
    MK_ShotPreview pv;
    float chance, crit, dmg, ap;
    if (!g || !out) return 0;
    memset(out, 0, sizeof(*out));
    if (!mk_calc_shot_preview(&g->world, att, tgt, &pv)) {
        out->has_los = pv.has_los;
        out->in_range = pv.in_range;
        return 0;
    }
    chance = pv.hit_chance;
    dmg    = pv.expected_dmg;
    crit   = pv.flanked ? 0.20f : 0.05f;
    ap     = 3.0f;

    if (mode == MW_ATK_AIMED) {
        ap = 5.0f;
        chance += 0.20f;
        dmg *= 1.30f;
        crit += 0.20f;
    } else if (mode == MW_ATK_SUPPRESS) {
        ap = 4.0f;
        chance += 0.15f;
        dmg *= 0.55f;
        crit = 0.0f;
    } else { /* MW_ATK_SNAP */
        ap = 3.0f;
        chance -= 0.05f;
        dmg *= 0.85f;
    }

    if (att < MW_MAX_ENTITIES && (g->unit_stance[att] & MW_ST_SUPPRESS)) {
        chance -= 0.25f;
        out->attacker_pinned = 1;
    }
    if (tgt < MW_MAX_ENTITIES && (g->unit_stance[tgt] & MW_ST_BRACE)) {
        chance -= (pv.cover_tier > 0) ? 0.35f : 0.25f;
        crit = 0.0f;
        out->target_braced = 1;
    }

    if (chance < 0.05f) chance = 0.05f;
    if (chance > 0.95f) chance = 0.95f;
    if (crit < 0.0f) crit = 0.0f;
    if (crit > 0.65f) crit = 0.65f;

    out->valid       = 1;
    out->has_los     = pv.has_los;
    out->in_range    = pv.in_range;
    out->flanked     = pv.flanked;
    out->cover_tier  = pv.cover_tier;
    out->high_ground = pv.high_ground;
    out->hit_chance  = chance;
    out->crit_chance = crit;
    out->dmg         = floorf(dmg + 0.5f);
    out->ap_cost     = ap;
    return 1;
}

static int perform_attack_mode(MwGame *g, uint32_t act, uint32_t eid, MwAttackMode mode, int is_ambush) {
    MwShotInfo si;
    float roll, croll, x0, y0, z0, x1, y1, z1, yaw;
    uint32_t bolt_col;
    int hit = 0, is_crit = 0, killed = 0;
    float dmg_dealt = 0.0f;
    if (!g || g->phase != MW_PHASE_COMBAT) return 0;
    if (!mw_game_calc_shot(g, act, eid, mode, &si)) {
        if (!is_ambush) set_log(g, !si.has_los ? "No line of sight." : "Target out of range.");
        return 0;
    }
    if (!is_ambush && g->world.cold[act].ap + 1e-4f < si.ap_cost) {
        if (!is_ambush) {
            char b[80];
            snprintf(b, sizeof(b), "Need %.0f AP for %s (have %.1f).",
                     si.ap_cost, mw_game_atk_mode_label(mode), g->world.cold[act].ap);
            set_log(g, b);
        }
        return 0;
    }

    x0 = g->world.px[act]; y0 = g->world.py[act]; z0 = g->world.pz[act];
    x1 = g->world.px[eid]; y1 = g->world.py[eid]; z1 = g->world.pz[eid];
    yaw = atan2f(y1 - y0, x1 - x0);
    g->world.yaw[act] = yaw;
    if (!is_ambush) {
        g->world.cold[act].ap = fmaxf(0.0f, g->world.cold[act].ap - si.ap_cost);
        g->unit_stance[act] &= (uint8_t)~(MW_ST_BRACE | MW_ST_AMBUSH);
    }

    if (act == g->oran_id && g->disguised_turns > 0u) {
        g->disguised_turns = 0u;
        update_entity_tints(g);
    }

    bolt_col = (g->world.team[act] == MK_TEAM_SQUAD)
             ? ((mode == MW_ATK_AIMED) ? 0xFF70EEFFu : (is_ambush ? 0xFF40C0FFu : 0xFF60F8B0u))
             : 0xFF4868FFu;

    spawn_vfx_muzzle(g, x0, y0, z0, yaw, bolt_col);
    if (mode == MW_ATK_SUPPRESS) {
        spawn_vfx_tracer(g, x0, y0, z0, x1, y1, z1, 0.00f, 0.22f, 0.72f, bolt_col);
        spawn_vfx_tracer(g, x0, y0, z0, x1, y1, z1, 0.07f, 0.22f, 0.72f, bolt_col);
        spawn_vfx_tracer(g, x0, y0, z0, x1, y1, z1, 0.14f, 0.22f, 0.72f, bolt_col);
        push_sound(g, is_ambush ? MW_SND_AMBUSH : MW_SND_SUPPRESS);
    } else if (mode == MW_ATK_AIMED) {
        spawn_vfx_tracer(g, x0, y0, z0, x1, y1, z1, 0.00f, 0.28f, 0.96f, 0xFF50E8FFu);
        push_sound(g, is_ambush ? MW_SND_AMBUSH : MW_SND_AIMED);
    } else {
        spawn_vfx_tracer(g, x0, y0, z0, x1, y1, z1, 0.00f, 0.24f, 0.78f, bolt_col);
        push_sound(g, is_ambush ? MW_SND_AMBUSH : MW_SND_SNAP);
    }

    roll  = (float)(local_rng_next(&g->world.tactical.rng_state) & 0x00FFFFFFu) / (float)0x01000000u;
    croll = (float)(local_rng_next(&g->world.tactical.rng_state) & 0x00FFFFFFu) / (float)0x01000000u;

    if (mode == MW_ATK_SUPPRESS && eid < MW_MAX_ENTITIES) {
        g->unit_stance[eid] |= MW_ST_SUPPRESS;
        g->unit_stance[eid] &= (uint8_t)~MW_ST_AMBUSH;
    }

    if (roll <= si.hit_chance) {
        hit = 1;
        dmg_dealt = si.dmg;
        if (croll <= si.crit_chance) {
            is_crit = 1;
            dmg_dealt = floorf(dmg_dealt * 1.5f + 0.5f);
        }
        g->world.hp[eid] -= dmg_dealt;
        g->unit_flash[eid] = 0.18f;
        update_entity_tints(g);
        g->cam_shake = is_crit ? 0.34f : ((mode == MW_ATK_AIMED) ? 0.22f : 0.14f);
        spawn_vfx_sparks(g, x1, y1, z1, is_crit ? 0xFF40D8FFu : 0xFF6088FFu, is_crit ? 7 : 4);
        push_sound(g, is_crit ? MW_SND_CRIT : MW_SND_HIT);
        if (g->world.hp[eid] <= 0.0f) {
            g->world.hp[eid] = 0.0f;
            g->world.flags[eid] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
            if (g->world.team[eid] == MK_TEAM_ENEMY) g->enemies_killed++;
            killed = 1;
        }
        {
            char ptxt[20];
            if (is_ambush) {
                snprintf(ptxt, sizeof(ptxt), "AMBUSH -%.0f", dmg_dealt);
                spawn_popup(g, x1, y1, z1 + 2.3f, 0xFFFFC848u, ptxt);
            } else if (is_crit) {
                snprintf(ptxt, sizeof(ptxt), "CRIT -%.0f!", dmg_dealt);
                spawn_popup(g, x1, y1, z1 + 2.3f, 0xFFFFDE66u, ptxt);
            } else {
                snprintf(ptxt, sizeof(ptxt), "-%.0f%s", dmg_dealt, (mode == MW_ATK_SUPPRESS) ? " PIN!" : "");
                spawn_popup(g, x1, y1, z1 + 2.2f, 0xFFFF7A6Cu, ptxt);
            }
        }
    } else {
        spawn_vfx_sparks(g, x1, y1, z1, 0xFFD0E8F0u, 3);
        push_sound(g, MW_SND_MISS);
        spawn_popup(g, x1, y1, z1 + 2.2f,
                    (mode == MW_ATK_SUPPRESS) ? 0xFFF2BE58u : 0xFFCBD8E2u,
                    (mode == MW_ATK_SUPPRESS) ? "PINNED!" : (is_ambush ? "AMBUSH MISS" : "MISS"));
    }

    if (!is_ambush) {
        g->selected_enemy = UINT32_MAX;
        g->goal_tx = g->goal_ty = -1;
        g->show_help = 0;
    }

    {
        char b[160];
        if (killed) {
            snprintf(b, sizeof(b), "%s%s %s %s (%.0f%s) — DOWN!",
                     is_ambush ? "AMBUSH! " : "",
                     unit_name(g, act),
                     is_crit ? "crits" : "drops",
                     unit_name(g, eid), dmg_dealt, is_crit ? " CRIT" : "");
        } else if (hit) {
            snprintf(b, sizeof(b), "%s%s [%s] hits %s for %.0f%s (%.0f HP left)%s",
                     is_ambush ? "AMBUSH! " : "",
                     unit_name(g, act), mw_game_atk_mode_label(mode),
                     unit_name(g, eid), dmg_dealt, is_crit ? " CRIT" : "",
                     g->world.hp[eid],
                     (mode == MW_ATK_SUPPRESS) ? " · PINNED!" : "");
        } else {
            snprintf(b, sizeof(b), "%s%s [%s] misses %s%s",
                     is_ambush ? "AMBUSH! " : "",
                     unit_name(g, act), mw_game_atk_mode_label(mode),
                     unit_name(g, eid),
                     (mode == MW_ATK_SUPPRESS) ? " — target PINNED!" : " (sparks off stone)");
        }
        set_log(g, b);
    }
    check_end_conditions(g);
    return killed ? 2 : (hit ? 1 : -1);
}

static int perform_move(MwGame *g, uint32_t act, int32_t tx, int32_t ty) {
    if (mk_tactical_move(&g->world, act, tx, ty)) {
        int cov = eval_tile_cover_tier(&g->world, tx, ty);
        g->show_help = 0;
        g->goal_tx = g->goal_ty = -1;
        g->unit_stance[act] &= (uint8_t)~MW_ST_BRACE;
        if (g->cursor_active) {
            g->cursor_tx = tx;
            g->cursor_ty = ty;
        }
        push_sound(g, MW_SND_MOVE);
        if (mw_game_is_extraction_tile(tx, ty) && act == g->oran_id) {
            spawn_popup(g, g->world.px[act], g->world.py[act], g->world.pz[act] + 2.3f, 0xFF60F8A8u, "SKIFF PAD!");
            set_log(g, "Oran reaches the extraction skiff pad!");
        } else if (cov == 2) {
            spawn_popup(g, g->world.px[act], g->world.py[act], g->world.pz[act] + 2.2f, 0xFF70D8FFu, "HIGH COV");
            set_log(g, "Moved into HIGH COVER (+def vs attacks from cover side).");
        } else if (cov == 1) {
            spawn_popup(g, g->world.px[act], g->world.py[act], g->world.pz[act] + 2.2f, 0xFF90D8F8u, "LOW COV");
            set_log(g, "Moved into LOW COVER (use BRACE for extra protection).");
        } else {
            set_log(g, mw_game_is_basin_tile(tx, ty)
                           ? "Wading through flooded salt water (2x AP cost)."
                           : "Repositioned in the open.");
        }
        check_end_conditions(g);
        return 1;
    }
    set_log(g, "Cannot move there (blocked or low AP).");
    return 0;
}

static void preview_enemy_shot(MwGame *g, uint32_t act, uint32_t eid, const char *verb) {
    MwShotInfo si;
    memset(&si, 0, sizeof(si));
    g->selected_enemy = eid;
    g->goal_tx = g->goal_ty = -1;
    if (mw_game_calc_shot(g, act, eid, g->atk_mode, &si)) {
        char b[160];
        snprintf(b, sizeof(b), "%s [%s %.0fAP]: %.0f%% hit · %.0f dmg · %.0f%% crit · %s%s%s",
                 verb, mw_game_atk_mode_label(g->atk_mode), si.ap_cost,
                 si.hit_chance * 100.0f, si.dmg, si.crit_chance * 100.0f,
                 si.flanked ? "FLANK" : (si.cover_tier == 2 ? "HIGH COV" : (si.cover_tier == 1 ? "LOW COV" : "OPEN")),
                 si.target_braced ? "+BRACE" : "",
                 si.attacker_pinned ? " [PINNED]" : "");
        set_log(g, b);
    } else {
        set_log(g, !si.has_los ? "No line of sight." : "Target out of range.");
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
        set_log(g, "D-Pad aim · A move/fire · LB mode · RB target · X ambush · B brace · Y end");
        return;
    }
    {
        int32_t path_xy[128];
        float cost = 0.0f;
        uint32_t steps = mk_find_path(&g->world, (int32_t)g->world.px[act], (int32_t)g->world.py[act],
                                      g->cursor_tx, g->cursor_ty, path_xy, 64u, &cost);
        if (steps > 0u) {
            int cov = eval_tile_cover_tier(&g->world, g->cursor_tx, g->cursor_ty);
            char b[160];
            g->goal_tx = g->cursor_tx;
            g->goal_ty = g->cursor_ty;
            snprintf(b, sizeof(b), "[A] Move: %ut (%.1f AP)%s%s%s",
                     steps, cost,
                     (cov == 2) ? " · HIGH COV" : ((cov == 1) ? " · LOW COV" : ""),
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
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g) || (sx == 0 && sy == 0)) return;
    if (!g->cursor_active) {
        uint32_t act = mk_tactical_active_unit(&g->world);
        g->cursor_active = 1;
        if (act != UINT32_MAX) {
            g->cursor_tx = (int32_t)g->world.px[act];
            g->cursor_ty = (int32_t)g->world.py[act];
        }
    }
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
    if (mw_game_is_animating(g)) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (!g->cursor_active) {
        mw_game_cursor_focus_unit(g);
        return 1;
    }
    eid = find_enemy_near(&g->world, (float)g->cursor_tx + 0.5f, (float)g->cursor_ty + 0.5f, 0.72f);
    if (eid != UINT32_MAX) {
        return perform_attack_mode(g, act, eid, g->atk_mode, 0);
    }
    if (g->cursor_tx == (int32_t)g->world.px[act] && g->cursor_ty == (int32_t)g->world.py[act]) {
        set_log(g, "Move cursor with D-Pad, RB cycles enemies, LB attack mode, Y ends turn.");
        return 0;
    }
    return perform_move(g, act, g->cursor_tx, g->cursor_ty);
}

void mw_game_cursor_focus_unit(MwGame *g) {
    uint32_t act;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX) return;
    g->cursor_active  = 1;
    g->cursor_tx      = (int32_t)g->world.px[act];
    g->cursor_ty      = (int32_t)g->world.py[act];
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = g->goal_ty = -1;
    pan_cam_to_tile(g, g->cursor_tx, g->cursor_ty);
    set_log(g, "D-Pad aim · A move/fire · LB mode · RB target · X ambush · B brace · Y end");
}

void mw_game_cursor_cancel(MwGame *g) {
    uint32_t act;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return;
    act = mk_tactical_active_unit(&g->world);
    if (act != UINT32_MAX && g->cursor_active &&
        g->cursor_tx == (int32_t)g->world.px[act] &&
        g->cursor_ty == (int32_t)g->world.py[act]) {
        (void)mw_game_activate_brace(g);
        return;
    }
    mw_game_cursor_focus_unit(g);
}

void mw_game_cursor_next_enemy(MwGame *g) {
    uint32_t enemies[MW_MAX_ENTITIES];
    uint32_t n = 0u, pick;
    uint32_t act;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return;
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
    push_sound(g, MW_SND_UI_TICK);
}

int mw_game_tap_world(MwGame *g, float nx, float ny) {
    float wp[3];
    uint32_t act, eid;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    g->cursor_active = 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (!pick_world_ray(&g->world, nx, ny, wp)) return 0;

    eid = find_enemy_near(&g->world, wp[0], wp[1], 1.15f);
    if (eid != UINT32_MAX) {
        if (g->selected_enemy == eid) {
            return perform_attack_mode(g, act, eid, g->atk_mode, 0);
        }
        preview_enemy_shot(g, act, eid, "Tap again to fire");
        push_sound(g, MW_SND_UI_TICK);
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
                int cov = eval_tile_cover_tier(&g->world, tx, ty);
                char b[160];
                g->goal_tx = tx;
                g->goal_ty = ty;
                snprintf(b, sizeof(b), "Tap again to move: %ut (%.1f AP)%s%s%s",
                         steps, cost,
                         (cov == 2) ? " · HIGH COV" : ((cov == 1) ? " · LOW COV" : ""),
                         cost <= g->world.cold[act].ap + 1e-4f ? "" : " [LOW AP]",
                         mw_game_is_extraction_tile(tx, ty) ? " · SKIFF PAD" : "");
                set_log(g, b);
                push_sound(g, MW_SND_UI_TICK);
                return 1;
            }
        }
    }
    return 0;
}

int mw_game_activate_ambush(MwGame *g) {
    uint32_t act;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (g->unit_stance[act] & MW_ST_AMBUSH) {
        set_log(g, "Ambush already set — fires automatically when an enemy moves into range!");
        return 0;
    }
    if (g->world.cold[act].ap < MW_AMBUSH_AP_COST) {
        set_log(g, "Need 3.0 AP to set Ambush.");
        return 0;
    }
    g->world.cold[act].ap -= MW_AMBUSH_AP_COST;
    g->unit_stance[act] |= MW_ST_AMBUSH;
    g->unit_stance[act] &= (uint8_t)~MW_ST_BRACE;
    g->show_help = 0;
    push_sound(g, MW_SND_AMBUSH);
    spawn_popup(g, g->world.px[act], g->world.py[act], g->world.pz[act] + 2.3f, 0xFFFFC848u, "AMBUSH SET");
    set_log(g, "AMBUSH ARMED (-3 AP): auto-fires reaction shot when an enemy moves into sight!");
    return 1;
}

int mw_game_activate_brace(MwGame *g) {
    uint32_t act;
    int cov;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (g->unit_stance[act] & MW_ST_BRACE) {
        set_log(g, "Already braced in cover.");
        return 0;
    }
    if (g->world.cold[act].ap < MW_BRACE_AP_COST) {
        set_log(g, "Need 2.0 AP to Brace.");
        return 0;
    }
    g->world.cold[act].ap -= MW_BRACE_AP_COST;
    g->unit_stance[act] |= MW_ST_BRACE;
    g->unit_stance[act] &= (uint8_t)~MW_ST_AMBUSH;
    cov = eval_tile_cover_tier(&g->world, (int32_t)g->world.px[act], (int32_t)g->world.py[act]);
    g->show_help = 0;
    push_sound(g, MW_SND_BRACE);
    spawn_popup(g, g->world.px[act], g->world.py[act], g->world.pz[act] + 2.3f, 0xFF70D8FFu,
                cov > 0 ? "COVER +35%" : "BRACED +25%");
    set_log(g, cov > 0 ? "BRACE (-2 AP): hunkered in cover (-35% enemy hit, immune to crits)."
                       : "BRACE (-2 AP): defensive stance (-25% enemy hit, immune to crits).");
    return 1;
}

int mw_game_activate_med(MwGame *g) {
    uint32_t act, tgt;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->maren_id == UINT32_MAX ||
        !(g->world.flags[g->maren_id] & MK_ENT_ALIVE)) {
        return 0;
    }
    if (g->world.cold[act].ap < MW_MED_AP_COST) {
        set_log(g, "Need 3.0 AP for Med-Patch.");
        return 0;
    }
    tgt = g->oran_id;
    if (act == g->maren_id && g->oran_id != UINT32_MAX) {
        float dx = g->world.px[g->maren_id] - g->world.px[g->oran_id];
        float dy = g->world.py[g->maren_id] - g->world.py[g->oran_id];
        if (dx * dx + dy * dy > 4.5f * 4.5f) tgt = g->maren_id;
    } else if (act == g->oran_id) {
        float dx = g->world.px[g->maren_id] - g->world.px[g->oran_id];
        float dy = g->world.py[g->maren_id] - g->world.py[g->oran_id];
        if (dx * dx + dy * dy > 4.5f * 4.5f) {
            set_log(g, "Move closer to Maren (<=4.5 tiles) to apply Med-Patch.");
            return 0;
        }
    }
    if (tgt == UINT32_MAX || g->world.hp[tgt] >= g->world.cold[tgt].max_hp - 0.01f) {
        set_log(g, "Already at full HP.");
        return 0;
    }
    g->world.cold[act].ap -= MW_MED_AP_COST;
    g->world.hp[tgt] = fminf(g->world.cold[tgt].max_hp, g->world.hp[tgt] + 10.0f);
    spawn_vfx_ring(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt], 0xFF70F8A8u);
    push_sound(g, MW_SND_HEAL);
    spawn_popup(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt] + 2.3f, 0xFF66FFA8u, "+10 HP");
    set_log(g, "Med-Patch applied (+10 HP)!");
    return 1;
}

int mw_game_activate_shift(MwGame *g) {
    uint32_t act;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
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
    spawn_vfx_ring(g, g->world.px[act], g->world.py[act], g->world.pz[act], 0xFFF8D860u);
    push_sound(g, MW_SND_SHIFT);
    spawn_popup(g, g->world.px[act], g->world.py[act], g->world.pz[act] + 2.3f, 0xFFF8DC68u, "MASKED -6HP");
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
        push_sound(g, MW_SND_TIDE);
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
        spawn_vfx_ring(g, g->world.px[g->oran_id], g->world.py[g->oran_id], g->world.pz[g->oran_id], 0xFF70F8A8u);
        push_sound(g, MW_SND_HEAL);
        spawn_popup(g, g->world.px[g->oran_id], g->world.py[g->oran_id], g->world.pz[g->oran_id] + 2.3f, 0xFF66FFA8u, "+5 HP");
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
    push_sound(g, MW_SND_TIDE);
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if (!(g->world.flags[i] & MK_ENT_ALIVE)) continue;
        if (g->world.team[i] != MK_TEAM_SQUAD && g->world.team[i] != MK_TEAM_ENEMY) continue;
        if (mw_game_is_basin_tile((int32_t)g->world.px[i], (int32_t)g->world.py[i])) {
            g->world.hp[i] -= 4.0f;
            surge_hits++;
            spawn_popup(g, g->world.px[i], g->world.py[i], g->world.pz[i] + 2.2f, 0xFF56C8FFu, "TIDE -4");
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
    scan_r = (enemy_id == g->kess_id) ? 7.0f : 4.5f;
    return (dx * dx + dy * dy <= scan_r * scan_r) ? 1 : 0;
}

static void ai_q_push(MwGame *g, uint8_t op, uint32_t uid, uint32_t tid, int32_t tx, int32_t ty, float delay) {
    uint32_t next = (g->ai_q_tail + 1u) % MW_MAX_AI_Q;
    if (next == g->ai_q_head) return;
    g->ai_q[g->ai_q_tail].op = op;
    g->ai_q[g->ai_q_tail].unit_id = uid;
    g->ai_q[g->ai_q_tail].target_id = tid;
    g->ai_q[g->ai_q_tail].tx = tx;
    g->ai_q[g->ai_q_tail].ty = ty;
    g->ai_q[g->ai_q_tail].delay = delay;
    g->ai_q_tail = next;
}

static void trigger_player_ambushes(MwGame *g, uint32_t moving_enemy) {
    if (moving_enemy >= g->world.entity_count || !(g->world.flags[moving_enemy] & MK_ENT_ALIVE)) return;
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        MwShotInfo si;
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->world.team[i] != MK_TEAM_SQUAD) continue;
        if (!(g->unit_stance[i] & MW_ST_AMBUSH)) continue;
        if (!mw_game_calc_shot(g, i, moving_enemy, MW_ATK_SNAP, &si)) continue;
        g->unit_stance[i] &= (uint8_t)~MW_ST_AMBUSH;
        pan_cam_to_tile(g, (int32_t)g->world.px[moving_enemy], (int32_t)g->world.py[moving_enemy]);
        (void)perform_attack_mode(g, i, moving_enemy, MW_ATK_SNAP, 1);
        g->ai_timer = 0.36f;
        if (!(g->world.flags[moving_enemy] & MK_ENT_ALIVE)) {
            /* Enemy killed mid-stride! Flush remaining movement/fire ops for this enemy */
            while (g->ai_q_head != g->ai_q_tail &&
                   g->ai_q[g->ai_q_head].unit_id == moving_enemy &&
                   g->ai_q[g->ai_q_head].op != MW_AI_END_ENEMY) {
                g->ai_q_head = (g->ai_q_head + 1u) % MW_MAX_AI_Q;
            }
            return;
        }
    }
}

static void enqueue_enemy_turn(MwGame *g, uint32_t act) {
    MK_World *w = &g->world;
    uint32_t best_tgt = UINT32_MAX;
    uint32_t nearest_sq = UINT32_MAX;
    float best_score = -1.0f, nearest_d2 = 1e30f;
    int ignore_oran = 0;

    if (act == UINT32_MAX || !(w->flags[act] & MK_ENT_ALIVE) || w->team[act] != MK_TEAM_ENEMY) {
        ai_q_push(g, MW_AI_END_ENEMY, act, UINT32_MAX, 0, 0, 0.05f);
        return;
    }

    if (act < MW_MAX_ENTITIES && (g->unit_stance[act] & MW_ST_SUPPRESS)) {
        w->cold[act].ap = fmaxf(0.0f, w->cold[act].ap - 3.0f);
    }

    if (g->disguised_turns > 0u && g->oran_id != UINT32_MAX) {
        if (enemy_sees_through_disguise(g, act)) {
            g->disguised_turns = 0u;
            g->ai_pierced = 1;
            update_entity_tints(g);
            spawn_popup(g, w->px[g->oran_id], w->py[g->oran_id], w->pz[g->oran_id] + 2.4f, 0xFFFF5060u, "SPOTTED!");
        } else {
            int ally_alive = ((g->tarek_id != UINT32_MAX && (w->flags[g->tarek_id] & MK_ENT_ALIVE)) ||
                              (g->maren_id != UINT32_MAX && (w->flags[g->maren_id] & MK_ENT_ALIVE)));
            if (!ally_alive) {
                g->ai_fooled_count++;
                ai_q_push(g, MW_AI_END_ENEMY, act, UINT32_MAX, 0, 0, 0.16f);
                return;
            }
            ignore_oran = 1;
        }
    }

    for (uint32_t i = 0u; i < w->entity_count; ++i) {
        MwShotInfo si;
        float dx, dy, d2;
        if (!(w->flags[i] & MK_ENT_ALIVE) || w->team[i] != MK_TEAM_SQUAD) continue;
        if (ignore_oran && i == g->oran_id) continue;
        dx = w->px[i] - w->px[act];
        dy = w->py[i] - w->py[act];
        d2 = dx * dx + dy * dy;
        if (d2 < nearest_d2) { nearest_d2 = d2; nearest_sq = i; }
        if (mw_game_calc_shot(g, act, i, MW_ATK_SNAP, &si) && w->cold[act].ap >= 3.0f) {
            float sc = si.hit_chance * si.dmg;
            if (sc > best_score) { best_score = sc; best_tgt = i; }
        }
    }

    pan_cam_to_tile(g, (int32_t)w->px[act], (int32_t)w->py[act]);
    if (best_tgt != UINT32_MAX) {
        ai_q_push(g, MW_AI_FIRE, act, best_tgt, 0, 0, 0.34f);
        ai_q_push(g, MW_AI_END_ENEMY, act, UINT32_MAX, 0, 0, 0.18f);
        return;
    }

    if (nearest_sq != UINT32_MAX && w->cold[act].ap >= 1.0f) {
        int32_t ux = (int32_t)w->px[act], uy = (int32_t)w->py[act];
        int32_t tx = (int32_t)w->px[nearest_sq], ty = (int32_t)w->py[nearest_sq];
        int32_t best_x = ux, best_y = uy;
        float best_sc = -1e9f;
        float cur_dist = sqrtf(nearest_d2);
        int32_t max_r = (int32_t)fminf(w->cold[act].ap, 5.0f);

        for (int32_t dy = -max_r; dy <= max_r; ++dy) {
            for (int32_t dx = -max_r; dx <= max_r; ++dx) {
                int32_t cx = ux + dx, cy = uy + dy;
                float cost = 0.0f, nd, tsc;
                int occ = 0, cov;
                if (cx == ux && cy == uy) continue;
                if (!(mk_get_tile(w, cx, cy) & MK_TILE_WALKABLE) ||
                    (mk_get_tile(w, cx, cy) & (MK_TILE_LOW_COVER | MK_TILE_HIGH_COVER))) continue;
                for (uint32_t k = 0u; k < w->entity_count; ++k) {
                    if (k != act && (w->flags[k] & MK_ENT_ALIVE) &&
                        (int32_t)w->px[k] == cx && (int32_t)w->py[k] == cy) { occ = 1; break; }
                }
                if (occ) continue;
                if (mk_find_path(w, ux, uy, cx, cy, NULL, w->map_tiles, &cost) == 0u) continue;
                if (cost > w->cold[act].ap + 1e-4f) continue;

                nd = sqrtf((float)((tx - cx) * (tx - cx) + (ty - cy) * (ty - cy)));
                tsc = (cur_dist - nd) * 2.0f;
                cov = eval_tile_cover_tier(w, cx, cy);
                if (cov == 2) tsc += 3.0f;
                else if (cov == 1) tsc += 2.0f;
                if (mk_has_los_3d(w, (float)cx + 0.5f, (float)cy + 0.5f, mk_get_tile_height(w, cx, cy),
                                  w->px[nearest_sq], w->py[nearest_sq], w->pz[nearest_sq]) &&
                    nd <= w->cold[act].weapon_range && (w->cold[act].ap - cost) >= 3.0f) {
                    tsc += 8.0f;
                }
                if (tsc > best_sc) { best_sc = tsc; best_x = cx; best_y = cy; }
            }
        }
        if (best_x != ux || best_y != uy) {
            int32_t path_xy[64];
            float cost = 0.0f;
            uint32_t steps = mk_find_path(w, ux, uy, best_x, best_y, path_xy, 32u, &cost);
            for (uint32_t s = 0u; s < steps && s < 6u; ++s) {
                ai_q_push(g, MW_AI_MOVE_TILE, act, UINT32_MAX, path_xy[s * 2u], path_xy[s * 2u + 1u], 0.14f);
            }
            if ((w->cold[act].ap - cost) >= 3.0f) {
                ai_q_push(g, MW_AI_FIRE, act, nearest_sq, 0, 0, 0.30f);
            }
        }
    }
    ai_q_push(g, MW_AI_END_ENEMY, act, UINT32_MAX, 0, 0, 0.16f);
}

static void finish_ai_turn_sequence(MwGame *g) {
    g->ai_turn_running = 0;
    if (g->disguised_turns > 0u) {
        g->disguised_turns--;
        if (g->disguised_turns == 0u) update_entity_tints(g);
    }
    if (g->world.tactical.round_index > g->ai_prev_round) {
        tick_maren_heal(g);
        tick_bribe_reinforcement(g);
        g->save_dirty = 1;
    }
    tick_rising_tide(g);
    check_end_conditions(g);

    if (g->phase == MW_PHASE_COMBAT) {
        uint32_t na = mk_tactical_active_unit(&g->world);
        if (na < MW_MAX_ENTITIES) {
            g->unit_stance[na] &= (uint8_t)~(MW_ST_BRACE | MW_ST_AMBUSH);
            if (g->unit_stance[na] & MW_ST_SUPPRESS) {
                g->world.cold[na].ap = fmaxf(0.0f, g->world.cold[na].ap - 3.0f);
                spawn_popup(g, g->world.px[na], g->world.py[na], g->world.pz[na] + 2.3f, 0xFFF2BE58u, "PINNED -3AP");
            }
        }
        if (g->ai_pierced) {
            set_log(g, "Scanner pierced your stolen face! Guards open fire.");
        } else if (g->ai_fooled_count > 0u && g->ai_acts_count == 0u) {
            set_log(g, "Guards fooled by your borrowed face — move fast!");
        } else if (g->ai_acts_count > 0u && g->last_surge_round != g->world.tactical.round_index) {
            char b[96];
            snprintf(b, sizeof(b), "Round %u · Enemy made %u action%s.",
                     g->world.tactical.round_index, g->ai_acts_count, g->ai_acts_count == 1u ? "" : "s");
            set_log(g, b);
        }
        if (g->cursor_active && na != UINT32_MAX) {
            g->cursor_tx = (int32_t)g->world.px[na];
            g->cursor_ty = (int32_t)g->world.py[na];
        }
        set_cam_follow_active(g);
    }
}

static void tick_ai_queue(MwGame *g, float dt) {
    if (!g->ai_turn_running || g->phase != MW_PHASE_COMBAT) return;
    if (g->ai_timer > 0.0f) {
        g->ai_timer -= dt;
        if (g->ai_timer > 0.0f) return;
    }
    if (g->ai_q_head == g->ai_q_tail) {
        uint32_t act = mk_tactical_active_unit(&g->world);
        if (act != UINT32_MAX && g->world.team[act] == MK_TEAM_ENEMY) {
            enqueue_enemy_turn(g, act);
        } else {
            finish_ai_turn_sequence(g);
        }
        return;
    }
    {
        MwAiStep st = g->ai_q[g->ai_q_head];
        g->ai_q_head = (g->ai_q_head + 1u) % MW_MAX_AI_Q;
        if (st.op == MW_AI_MOVE_TILE) {
            if (st.unit_id < g->world.entity_count && (g->world.flags[st.unit_id] & MK_ENT_ALIVE)) {
                if (mk_tactical_move(&g->world, st.unit_id, st.tx, st.ty)) {
                    g->ai_acts_count++;
                    push_sound(g, MW_SND_MOVE);
                    pan_cam_to_tile(g, st.tx, st.ty);
                    trigger_player_ambushes(g, st.unit_id);
                }
            }
            if (g->ai_timer <= 0.0f) g->ai_timer = st.delay;
        } else if (st.op == MW_AI_FIRE) {
            if (st.unit_id < g->world.entity_count && (g->world.flags[st.unit_id] & MK_ENT_ALIVE) &&
                st.target_id < g->world.entity_count && (g->world.flags[st.target_id] & MK_ENT_ALIVE)) {
                MwAttackMode em = (st.unit_id == g->kess_id && g->world.cold[st.unit_id].ap >= 5.0f)
                                ? MW_ATK_AIMED : MW_ATK_SNAP;
                if (perform_attack_mode(g, st.unit_id, st.target_id, em, 0) != 0) {
                    g->ai_acts_count++;
                }
            }
            g->ai_timer = st.delay;
        } else if (st.op == MW_AI_END_ENEMY) {
            if (st.unit_id < MW_MAX_ENTITIES) {
                g->unit_stance[st.unit_id] &= (uint8_t)~MW_ST_SUPPRESS;
            }
            check_end_conditions(g);
            if (g->phase != MW_PHASE_COMBAT) {
                g->ai_q_head = g->ai_q_tail = 0u;
                g->ai_turn_running = 0;
                return;
            }
            if (!mk_tactical_end_turn(&g->world)) {
                finish_ai_turn_sequence(g);
                return;
            }
            {
                uint32_t na = mk_tactical_active_unit(&g->world);
                if (na != UINT32_MAX && g->world.team[na] == MK_TEAM_ENEMY) {
                    enqueue_enemy_turn(g, na);
                } else {
                    finish_ai_turn_sequence(g);
                }
            }
            g->ai_timer = st.delay;
        }
    }
}

int mw_game_end_turn(MwGame *g) {
    uint32_t prev_act, next_act;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    check_end_conditions(g);
    if (g->phase != MW_PHASE_COMBAT) return 1;
    prev_act = mk_tactical_active_unit(&g->world);
    if (prev_act < MW_MAX_ENTITIES) {
        g->unit_stance[prev_act] &= (uint8_t)~MW_ST_SUPPRESS;
    }
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = g->goal_ty = -1;
    g->turns_taken++;
    g->ai_prev_round   = g->world.tactical.round_index;
    g->ai_acts_count   = 0u;
    g->ai_fooled_count = 0u;
    g->ai_pierced      = 0;
    push_sound(g, MW_SND_UI_TICK);

    if (!mk_tactical_end_turn(&g->world)) {
        check_end_conditions(g);
        return 0;
    }
    next_act = mk_tactical_active_unit(&g->world);
    if (next_act != UINT32_MAX && g->world.team[next_act] == MK_TEAM_SQUAD) {
        if (next_act < MW_MAX_ENTITIES) {
            g->unit_stance[next_act] &= (uint8_t)~(MW_ST_BRACE | MW_ST_AMBUSH);
            if (g->unit_stance[next_act] & MW_ST_SUPPRESS) {
                g->world.cold[next_act].ap = fmaxf(0.0f, g->world.cold[next_act].ap - 3.0f);
                spawn_popup(g, g->world.px[next_act], g->world.py[next_act], g->world.pz[next_act] + 2.3f,
                            0xFFF2BE58u, "PINNED -3AP");
            }
        }
        if (g->cursor_active) {
            g->cursor_tx = (int32_t)g->world.px[next_act];
            g->cursor_ty = (int32_t)g->world.py[next_act];
        }
        set_cam_follow_active(g);
        {
            char b[80];
            snprintf(b, sizeof(b), "%s's turn (%.1f AP).", unit_name(g, next_act), g->world.cold[next_act].ap);
            set_log(g, b);
        }
        return 1;
    }

    /* Queue enemy AI actions for visible step-by-step animated playback */
    g->ai_q_head = g->ai_q_tail = 0u;
    g->ai_turn_running = 1;
    g->ai_timer = 0.08f;
    if (next_act != UINT32_MAX && g->world.team[next_act] == MK_TEAM_ENEMY) {
        enqueue_enemy_turn(g, next_act);
        set_log(g, "Enemy turn...");
    } else {
        finish_ai_turn_sequence(g);
    }
    return 1;
}

/* ---- Versioned POD binary Save / Load (zero raw pointer dumps) ---- */
typedef struct MwSaveEnt {
    float    px, py, pz, yaw, hp, max_hp, damage, weapon_range, ap, max_ap;
    uint8_t  team, flags, stance, pad0;
    uint16_t mesh_id, pad1;
} MwSaveEnt;

typedef struct MwSaveBlob {
    uint32_t     magic;   /* 0x5653574Du = "MWSV" */
    uint32_t     version; /* 1u */
    uint32_t     checksum;
    uint32_t     reserved;
    MwStoryState story;
    uint32_t     phase, outcome, rng_seed;
    uint32_t     oran_id, tarek_id, maren_id, kess_id;
    uint32_t     shift_charges, disguised_turns, enemies_killed;
    uint32_t     tide_level, tide_start_round, last_surge_round;
    int32_t      reinf_spawned, atk_mode, show_help;
    uint32_t     turns_taken;
    MK_TacticalState tactical;
    uint32_t     entity_count;
    MwSaveEnt    ents[MW_MAX_ENTITIES];
    char         event_log[160];
} MwSaveBlob;

static uint32_t fnv32_bytes(const void *data, size_t n) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t h = 2166136261u;
    for (size_t i = 0u; i < n; ++i) {
        h ^= (uint32_t)p[i];
        h *= 16777619u;
    }
    return h;
}

int mw_game_has_save_file(const char *path) {
    FILE *fp;
    MwSaveBlob b;
    if (!path || !path[0]) return 0;
    fp = fopen(path, "rb");
    if (!fp) return 0;
    if (fread(&b, 1u, sizeof(b), fp) != sizeof(b)) { fclose(fp); return 0; }
    fclose(fp);
    if (b.magic != 0x5653574Du || b.version != 1u || b.entity_count > MW_MAX_ENTITIES) return 0;
    return (b.checksum == fnv32_bytes(&b.story, sizeof(b) - offsetof(MwSaveBlob, story))) ? 1 : 0;
}

int mw_game_save_file(const MwGame *g, const char *path) {
    MwSaveBlob b;
    FILE *fp;
    uint32_t n;
    if (!g || !path || !path[0]) return 0;
    memset(&b, 0, sizeof(b));
    b.magic = 0x5653574Du;
    b.version = 1u;
    b.story = g->story;
    b.phase = (uint32_t)g->phase;
    b.outcome = (uint32_t)g->outcome;
    b.rng_seed = g->rng_seed;
    b.oran_id = g->oran_id;
    b.tarek_id = g->tarek_id;
    b.maren_id = g->maren_id;
    b.kess_id = g->kess_id;
    b.shift_charges = g->shift_charges;
    b.disguised_turns = g->disguised_turns;
    b.enemies_killed = g->enemies_killed;
    b.tide_level = g->tide_level;
    b.tide_start_round = g->tide_start_round;
    b.last_surge_round = g->last_surge_round;
    b.reinf_spawned = g->reinf_spawned;
    b.atk_mode = (int32_t)g->atk_mode;
    b.show_help = g->show_help;
    b.turns_taken = g->turns_taken;
    b.tactical = g->world.tactical;
    n = g->world.entity_count;
    if (n > MW_MAX_ENTITIES) n = MW_MAX_ENTITIES;
    b.entity_count = n;
    for (uint32_t i = 0u; i < n; ++i) {
        b.ents[i].px = g->world.px[i];
        b.ents[i].py = g->world.py[i];
        b.ents[i].pz = g->world.pz[i];
        b.ents[i].yaw = g->world.yaw[i];
        b.ents[i].hp = g->world.hp[i];
        b.ents[i].max_hp = g->world.cold[i].max_hp;
        b.ents[i].damage = g->world.cold[i].damage;
        b.ents[i].weapon_range = g->world.cold[i].weapon_range;
        b.ents[i].ap = g->world.cold[i].ap;
        b.ents[i].max_ap = g->world.cold[i].max_ap;
        b.ents[i].team = g->world.team[i];
        b.ents[i].flags = g->world.flags[i];
        b.ents[i].stance = g->unit_stance[i];
        b.ents[i].mesh_id = g->world.mesh_id[i];
    }
    snprintf(b.event_log, sizeof(b.event_log), "%s", g->event_log);
    b.checksum = fnv32_bytes(&b.story, sizeof(b) - offsetof(MwSaveBlob, story));

    fp = fopen(path, "wb");
    if (!fp) return 0;
    {
        size_t wr = fwrite(&b, 1u, sizeof(b), fp);
        fclose(fp);
        return (wr == sizeof(b)) ? 1 : 0;
    }
}

int mw_game_load_file(MwGame *g, const char *path) {
    MwSaveBlob b;
    FILE *fp;
    if (!g || !g->arena || !path || !path[0]) return 0;
    fp = fopen(path, "rb");
    if (!fp) return 0;
    if (fread(&b, 1u, sizeof(b), fp) != sizeof(b)) { fclose(fp); return 0; }
    fclose(fp);
    if (b.magic != 0x5653574Du || b.version != 1u || b.entity_count > MW_MAX_ENTITIES) return 0;
    if (b.checksum != fnv32_bytes(&b.story, sizeof(b) - offsetof(MwSaveBlob, story))) return 0;

    mk_world_reset(&g->world);
    build_cistern_map(g);
    setup_lights(g);
    g->world.cfg.mode = MK_MODE_TACTICAL;

    g->story = b.story;
    g->phase = (MwPhase)b.phase;
    g->outcome = (MwOutcome)b.outcome;
    g->rng_seed = b.rng_seed;
    g->oran_id = b.oran_id;
    g->tarek_id = b.tarek_id;
    g->maren_id = b.maren_id;
    g->kess_id = b.kess_id;
    g->shift_charges = b.shift_charges;
    g->disguised_turns = b.disguised_turns;
    g->enemies_killed = b.enemies_killed;
    g->tide_level = b.tide_level;
    g->tide_start_round = b.tide_start_round;
    g->last_surge_round = b.last_surge_round;
    g->reinf_spawned = b.reinf_spawned;
    g->atk_mode = (MwAttackMode)b.atk_mode;
    g->show_help = b.show_help;
    g->turns_taken = b.turns_taken;
    g->ai_q_head = g->ai_q_tail = 0u;
    g->ai_turn_running = 0;
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = g->goal_ty = -1;
    g->cam_shake = 0.0f;
    g->shake_ox = g->shake_oy = 0.0f;
    memset(g->unit_stance, 0, sizeof(g->unit_stance));
    memset(g->unit_flash, 0, sizeof(g->unit_flash));
    memset(g->vfx, 0, sizeof(g->vfx));
    memset(g->popups, 0, sizeof(g->popups));

    for (uint32_t i = 0u; i < b.entity_count; ++i) {
        const MwSaveEnt *e = &b.ents[i];
        uint32_t id = mk_spawn_entity(&g->world, e->px, e->py, e->pz, 0.0f, 0.0f, 0.0f,
                                      0.42f, e->hp, 18.0f, e->team, e->flags, e->mesh_id, 0u);
        if (id != UINT32_MAX) {
            g->world.yaw[id]               = e->yaw;
            g->world.cold[id].max_hp       = e->max_hp;
            g->world.cold[id].damage       = e->damage;
            g->world.cold[id].weapon_range = e->weapon_range;
            g->world.cold[id].ap           = e->ap;
            g->world.cold[id].max_ap       = e->max_ap;
            g->unit_stance[id]             = e->stance;
        }
    }
    g->world.tactical = b.tactical;
    update_water_colors(g);
    update_entity_tints(g);
    step_world(g, 0.016f);
    if (g->phase == MW_PHASE_COMBAT) {
        uint32_t na = mk_tactical_active_unit(&g->world);
        if (na != UINT32_MAX) {
            g->cursor_tx = (int32_t)g->world.px[na];
            g->cursor_ty = (int32_t)g->world.py[na];
        }
        g->world.cam.yaw      = -1.52f;
        g->world.cam.pitch    = 0.64f;
        g->world.cam.distance = 18.0f;
        mk_cam_update(&g->world.cam);
        set_cam_follow_active(g);
    } else {
        reset_camera_overview(g);
    }
    set_log(g, b.event_log[0] ? b.event_log : "Loaded saved game.");
    push_sound(g, MW_SND_UI_CONFIRM);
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
    int flash_dirty = 0;
    if (!g) return;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;
    g->sim_time += dt;

    /* Remove previous transient camera shake so target never drifts */
    if (g->shake_ox != 0.0f || g->shake_oy != 0.0f) {
        g->world.cam.target[0] -= g->shake_ox;
        g->world.cam.target[1] -= g->shake_oy;
        g->shake_ox = g->shake_oy = 0.0f;
    }

    if (g->breach_flash > 0.0f) {
        g->breach_flash -= dt * 0.85f;
        if (g->breach_flash < 0.0f) g->breach_flash = 0.0f;
    }

    for (uint32_t i = 0u; i < MW_MAX_ENTITIES; ++i) {
        if (g->unit_flash[i] > 0.0f) {
            g->unit_flash[i] -= dt;
            if (g->unit_flash[i] <= 0.0f) { g->unit_flash[i] = 0.0f; flash_dirty = 1; }
        }
    }
    if (flash_dirty) update_entity_tints(g);

    for (uint32_t i = 0u; i < MW_MAX_VFX; ++i) {
        MwVfx *v = &g->vfx[i];
        if (v->kind == MW_VFX_NONE) continue;
        v->age += dt;
        if (v->age >= v->life) {
            v->kind = MW_VFX_NONE;
            continue;
        }
        if (v->kind == MW_VFX_SPARK || v->kind == MW_VFX_RING) {
            v->x0 += v->vx * dt;
            v->y0 += v->vy * dt;
            v->z0 += v->vz * dt;
            if (v->kind == MW_VFX_SPARK) v->vz -= 6.5f * dt;
        }
    }

    for (uint32_t i = 0u; i < MW_MAX_POPUPS; ++i) {
        if (!g->popups[i].active) continue;
        g->popups[i].age += dt;
        if (g->popups[i].age >= g->popups[i].life) g->popups[i].active = 0u;
    }

    tick_ai_queue(g, dt);

    if (g->world.static_light_count > 2u) {
        g->world.lights[2].intensity = 2.4f + 0.8f * sinf(g->sim_time * 5.2f) + 4.5f * g->breach_flash;
    }
    if (g->world.static_light_count > 7u) {
        g->world.lights[7].intensity = 3.0f + 0.7f * sinf(g->sim_time * 2.8f);
    }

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
    }

    if (g->cam_shake > 0.0f) {
        g->cam_shake -= dt * 1.6f;
        if (g->cam_shake < 0.0f) g->cam_shake = 0.0f;
        g->shake_ox = sinf(g->sim_time * 79.0f) * g->cam_shake * 0.45f;
        g->shake_oy = cosf(g->sim_time * 67.0f) * g->cam_shake * 0.45f;
        g->world.cam.target[0] += g->shake_ox;
        g->world.cam.target[1] += g->shake_oy;
    }
    mk_cam_update(&g->world.cam);

    step_world(g, dt);

    /* Append dynamic muzzle/tracer glow lights after mk_step_fused_soa resets light_count */
    for (uint32_t i = 0u; i < MW_MAX_VFX && g->world.light_count < MK_MAX_LIGHTS; ++i) {
        const MwVfx *v = &g->vfx[i];
        if (v->kind == MW_VFX_MUZZLE && v->age >= 0.0f) {
            float k = 1.0f - (v->age / v->life);
            MK_Light *l = &g->world.lights[g->world.light_count++];
            l->wx = v->x0; l->wy = v->y0; l->wz = v->z0 + 0.5f; l->radius = 6.5f;
            l->r = 1.0f; l->g = 0.78f; l->b = 0.36f; l->intensity = 4.2f * k;
        } else if (v->kind == MW_VFX_TRACER && v->age >= 0.0f) {
            float t = v->age / v->life;
            MK_Light *l = &g->world.lights[g->world.light_count++];
            l->wx = v->x0 + (v->x1 - v->x0) * t;
            l->wy = v->y0 + (v->y1 - v->y0) * t;
            l->wz = v->z0 + (v->z1 - v->z0) * t + 0.3f;
            l->radius = 4.5f;
            l->r = (float)(v->abgr & 0xFFu) / 255.0f;
            l->g = (float)((v->abgr >> 8) & 0xFFu) / 255.0f;
            l->b = (float)((v->abgr >> 16) & 0xFFu) / 255.0f;
            l->intensity = 2.8f;
        }
    }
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
    if (g->phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g->story);
        if (!b || g->story.showing_outcome || b->kind != MW_BEAT_CHOICE) return 0u;
    }
    max_sy = (g->phase == MW_PHASE_STORY) ? 0.48f : 0.98f;
    act = (g->phase == MW_PHASE_COMBAT) ? mk_tactical_active_unit(&g->world) : UINT32_MAX;

    if (cnt < max_out && project_world_label(&g->world.cam, 22.4f, 7.6f, 3.65f, max_sy, &sx, &sy)) {
        MwLabel *l = &out[cnt++];
        l->sx = sx; l->sy = sy; l->hp_frac = -1.0f;
        l->kind = MW_LBL_EXTRACT; l->is_active = 1u;
        l->cover_tier = 0u; l->stance = 0u;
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
        l->cover_tier = (g->phase == MW_PHASE_COMBAT)
                      ? (uint8_t)eval_tile_cover_tier(&g->world, (int32_t)g->world.px[i], (int32_t)g->world.py[i])
                      : 0u;
        l->stance = (i < MW_MAX_ENTITIES) ? g->unit_stance[i] : 0u;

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

uint32_t mw_game_build_popups(const MwGame *g, MwPopupScreen *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    if (!g || !out || max_out == 0u || g->phase != MW_PHASE_COMBAT) return 0u;
    for (uint32_t i = 0u; i < MW_MAX_POPUPS && cnt < max_out; ++i) {
        const MwPopup *p = &g->popups[i];
        float t, sx, sy;
        if (!p->active) continue;
        t = p->age / p->life;
        if (!project_world_label(&g->world.cam, p->wx, p->wy, p->wz + t * 1.45f, 0.96f, &sx, &sy)) continue;
        out[cnt].sx = sx;
        out[cnt].sy = sy;
        out[cnt].alpha = (t < 0.65f) ? 1.0f : (1.0f - (t - 0.65f) / 0.35f);
        out[cnt].argb = p->argb;
        snprintf(out[cnt].text, sizeof(out[cnt].text), "%s", p->text);
        cnt++;
    }
    return cnt;
}

uint32_t mw_game_build_beams(const MwGame *g, MwBeamScreen *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    if (!g || !out || max_out == 0u || g->phase != MW_PHASE_COMBAT) return 0u;
    for (uint32_t i = 0u; i < MW_MAX_VFX && cnt < max_out; ++i) {
        const MwVfx *v = &g->vfx[i];
        float t, t0, t1, sx0, sy0, sx1, sy1, mx, my;
        if (v->kind != MW_VFX_TRACER || v->age < 0.0f) continue;
        t = v->age / (v->life > 0.01f ? v->life : 0.01f);
        t0 = t - 0.58f; if (t0 < 0.0f) t0 = 0.0f;
        t1 = t + 0.16f; if (t1 > 1.0f) t1 = 1.0f;
        if (!project_world_label(&g->world.cam,
                                 v->x0 + (v->x1 - v->x0) * t0,
                                 v->y0 + (v->y1 - v->y0) * t0,
                                 v->z0 + (v->z1 - v->z0) * t0, 1.05f, &sx0, &sy0)) continue;
        if (!project_world_label(&g->world.cam,
                                 v->x0 + (v->x1 - v->x0) * t1,
                                 v->y0 + (v->y1 - v->y0) * t1,
                                 v->z0 + (v->z1 - v->z0) * t1, 1.05f, &sx1, &sy1)) continue;
        out[cnt].x0 = sx0; out[cnt].y0 = sy0;
        out[cnt].x1 = sx1; out[cnt].y1 = sy1;
        out[cnt].alpha = (t < 0.72f) ? 1.0f : (1.0f - (t - 0.72f) / 0.28f);
        out[cnt].width = (v->scale > 0.85f) ? 11.0f : 7.5f;
        out[cnt].argb = abgr_to_argb(v->abgr);
        out[cnt].has_muzzle = (t < 0.55f &&
                               project_world_label(&g->world.cam, v->x0, v->y0, v->z0, 1.05f, &mx, &my)) ? 1 : 0;
        out[cnt].mx = out[cnt].has_muzzle ? mx : sx0;
        out[cnt].my = out[cnt].has_muzzle ? my : sy0;
        cnt++;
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

    /* Render impact sparks and shockwave rings (beams/muzzle flares render razor-sharp in LabelView) */
    for (uint32_t i = 0u; i < MW_MAX_VFX && cnt < max_out; ++i) {
        const MwVfx *v = &g->vfx[i];
        if ((v->kind != MW_VFX_SPARK && v->kind != MW_VFX_RING) || v->age < 0.0f) continue;
        float t = v->age / v->life;
        add_marker(out, &cnt, max_out, v->x0, v->y0, v->z0, 0.0f, v->scale * (1.0f - 0.55f * t),
                   v->abgr, 0xFFFC0000u + i);
    }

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

    /* Status beacons on all alive units (AMBUSH amber, BRACE cyan, SUPPRESSED red-amber) */
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES && cnt < max_out; ++i) {
        if (!(g->world.flags[i] & MK_ENT_ALIVE)) continue;
        if (g->unit_stance[i] & MW_ST_AMBUSH) {
            add_marker(out, &cnt, max_out, g->world.px[i], g->world.py[i], g->world.pz[i],
                       2.18f + bob * 0.6f, 0.72f, 0xFF48C8FFu, 0xFFFA0000u + i);
        } else if (g->unit_stance[i] & MW_ST_BRACE) {
            add_marker(out, &cnt, max_out, g->world.px[i] + 0.42f, g->world.py[i], g->world.pz[i],
                       1.15f, 0.52f, 0xFFFFD870u, 0xFFF90000u + i);
        }
        if (g->unit_stance[i] & MW_ST_SUPPRESS) {
            add_marker(out, &cnt, max_out, g->world.px[i] - 0.35f, g->world.py[i], g->world.pz[i],
                       2.10f - bob * 0.5f, 0.52f, 0xFF4090FFu, 0xFFF80000u + i);
        }
    }

    /* Active unit beacon */
    {
        uint32_t act = mk_tactical_active_unit(&g->world);
        if (act != UINT32_MAX && (g->world.flags[act] & MK_ENT_ALIVE)) {
            uint32_t col = (act == g->oran_id && g->disguised_turns > 0u) ? 0xFFF8D860u : 0xFF3AD8FFu;
            add_marker(out, &cnt, max_out, g->world.px[act], g->world.py[act],
                       g->world.pz[act], 2.48f + bob, 1.15f, col, 0xFFFF0001u);
        }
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
        if (g->cursor_active) {
            float cx = (float)g->cursor_tx + 0.5f;
            float cy = (float)g->cursor_ty + 0.5f;
            float cz = mk_sample_ground_z(&g->world, cx, cy);
            int cov = eval_tile_cover_tier(&g->world, g->cursor_tx, g->cursor_ty);
            uint32_t ccol = (g->selected_enemy != UINT32_MAX) ? 0xFF5566FFu
                          : (mw_game_is_extraction_tile(g->cursor_tx, g->cursor_ty) ? 0xFF88FF66u
                          : (cov > 0 ? 0xFFFFDC70u : 0xFFFAFAFFu));
            add_marker(out, &cnt, max_out, cx, cy, cz, 0.90f + bob, 0.95f, ccol, 0xFFFF0090u);
        }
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
