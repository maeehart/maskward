#include "maskward.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Unit tint palette (0xAABBGGRR for monokernel-iso) ---- */
static const uint32_t TINT_ORAN       = MW_RGBA(116, 232, 184);
static const uint32_t TINT_ORAN_SHIFT = MW_RGBA(110, 206, 248);
static const uint32_t TINT_TAREK      = MW_RGBA(224, 82, 96);
static const uint32_t TINT_MAREN      = MW_RGBA(186, 234, 250);
static const uint32_t TINT_NILA       = MW_RGBA(138, 224, 240);
static const uint32_t TINT_KESS       = MW_RGBA(236, 178, 72);
static const uint32_t TINT_BRAM       = MW_RGBA(226, 134, 68);
static const uint32_t TINT_VOSS       = MW_RGBA(188, 132, 224);
static const uint32_t TINT_PIP        = MW_RGBA(228, 206, 128);
static const uint32_t TINT_CELLMATE   = MW_RGBA(218, 190, 146);
static const uint32_t TINT_SHARD      = MW_RGBA(112, 228, 255);
static const uint32_t TINT_SHARD_DEAD = MW_RGBA(218, 70, 74);
static const uint32_t TINT_DREN       = MW_RGBA(242, 126, 78);
static const uint32_t TINT_TROOPER    = MW_RGBA(138, 186, 224);
static const uint32_t TINT_DORMANT    = MW_RGBA(112, 146, 182);

#define MW_SAVE_MAGIC   0x5653574Du /* "MWSV" */
#define MW_SAVE_VERSION 3u

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void heal_squad(MwGame *g, float amount);

static uint32_t abgr_to_argb(uint32_t abgr) {
    uint32_t r = abgr & 0xFFu;
    uint32_t g = (abgr >> 8) & 0xFFu;
    uint32_t b = (abgr >> 16) & 0xFFu;
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

static float wrap_angle_f(float a) {
    while (a > MK_PI_F)  a -= 2.0f * MK_PI_F;
    while (a < -MK_PI_F) a += 2.0f * MK_PI_F;
    return a;
}

static void push_sound(MwGame *g, MwSoundId id) {
    uint32_t next;
    if (!g || id == MW_SND_NONE) return;
    next = (g->snd_head + 1u) % MW_MAX_SND_Q;
    if (next == g->snd_tail) return;
    g->snd_q[g->snd_head] = (uint8_t)id;
    g->snd_head = next;
}

int mw_game_pop_sound(MwGame *g) {
    uint8_t s;
    if (!g || g->snd_tail == g->snd_head) return 0;
    s = g->snd_q[g->snd_tail];
    g->snd_tail = (g->snd_tail + 1u) % MW_MAX_SND_Q;
    return (int)s;
}

static void set_log(MwGame *g, const char *msg) {
    snprintf(g->event_log, sizeof(g->event_log), "%s", msg ? msg : "");
}

int mw_game_is_extraction_tile(const MwGame *g, int32_t tx, int32_t ty) {
    if (!g || tx < 0 || ty < 0 || (uint32_t)tx >= MW_MAP_W || (uint32_t)ty >= MW_MAP_H) return 0;
    return g->wdata.is_extract[(uint32_t)ty * MW_MAP_W + (uint32_t)tx] ? 1 : 0;
}

int mw_game_is_basin_tile(const MwGame *g, int32_t tx, int32_t ty) {
    if (!g || tx < 0 || ty < 0 || (uint32_t)tx >= MW_MAP_W || (uint32_t)ty >= MW_MAP_H) return 0;
    return g->wdata.is_water[(uint32_t)ty * MW_MAP_W + (uint32_t)tx] ? 1 : 0;
}

static uint32_t mw_rng_next(MwGame *g) {
    uint32_t x = g->world.tactical.rng_state;
    if (x == 0u) x = g->rng_seed ? g->rng_seed : 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->world.tactical.rng_state = x;
    return x;
}

static float mw_rng_unit(MwGame *g) {
    return (float)(mw_rng_next(g) & 0xFFFFFFu) / (float)0x1000000u;
}

static int eval_tile_cover_tier(const MK_World *w, int32_t tx, int32_t ty) {
    static const int dx[4] = { 1, -1, 0, 0 };
    static const int dy[4] = { 0, 0, 1, -1 };
    int best = 0;
    for (int i = 0; i < 4; ++i) {
        uint8_t t = mk_get_tile(w, tx + dx[i], ty + dy[i]);
        if (t & MK_TILE_HIGH_COVER) return 2;
        if (t & MK_TILE_LOW_COVER)  best = 1;
    }
    return best;
}

static const char *mw_dir_short(int dir) {
    switch (dir) {
        case 0: return "E";
        case 1: return "W";
        case 2: return "N";
        case 3: return "S";
        default: return "?";
    }
}

static int mw_cardinal_delta(float dx, float dy) {
    if (fabsf(dx) >= fabsf(dy)) return (dx >= 0.0f) ? 0 : 1;
    return (dy >= 0.0f) ? 2 : 3;
}

static void mw_append_text(char *out, size_t cap, const char *text) {
    size_t used = strlen(out), add = strlen(text);
    if (used + add >= cap) return;
    memcpy(out + used, text, add + 1u);
}

static void mw_cover_mask_label(uint8_t mask, char *out, size_t cap) {
    if (!out || cap == 0u) return;
    out[0] = '\0';
    if (mask & MK_COVER_NORTH) mw_append_text(out, cap, "N");
    if (mask & MK_COVER_EAST) {
        if (out[0]) mw_append_text(out, cap, "+");
        mw_append_text(out, cap, "E");
    }
    if (mask & MK_COVER_SOUTH) {
        if (out[0]) mw_append_text(out, cap, "+");
        mw_append_text(out, cap, "S");
    }
    if (mask & MK_COVER_WEST) {
        if (out[0]) mw_append_text(out, cap, "+");
        mw_append_text(out, cap, "W");
    }
}

static void add_marker(
    MK_Instance *out, uint32_t *cnt, uint32_t max_out,
    float wx, float wy, float wz, float z_off, float scale,
    uint32_t rgba_abgr, uint32_t id_tag
) {
    MK_Instance *m;
    if (*cnt >= max_out) return;
    m = &out[(*cnt)++];
    m->wx         = wx;
    m->wy         = wy;
    m->wz         = wz + z_off;
    m->scale      = scale;
    m->yaw_u16    = 0u;
    m->mesh_id    = MK_MESH_MARKER;
    m->flags_team = 0u;
    m->height_q8  = 256u;
    m->rgba_tint  = rgba_abgr;
    m->entity_id  = id_tag;
}

static void spawn_popup(MwGame *g, float wx, float wy, float wz, const char *text, uint32_t argb) {
    int slot = -1;
    float oldest = -1.0f;
    for (uint32_t i = 0u; i < MW_MAX_POPUPS; ++i) {
        if (!g->popups[i].active) { slot = (int)i; break; }
        if (g->popups[i].age > oldest) { oldest = g->popups[i].age; slot = (int)i; }
    }
    if (slot < 0) return;
    g->popups[slot].active = 1u;
    g->popups[slot].wx = wx;
    g->popups[slot].wy = wy;
    g->popups[slot].wz = wz + 3.10f;
    g->popups[slot].age = 0.0f;
    g->popups[slot].life = 1.45f;
    g->popups[slot].argb = argb;
    snprintf(g->popups[slot].text, sizeof(g->popups[slot].text), "%s", text ? text : "");
}

static MwVfx *alloc_vfx(MwGame *g) {
    int slot = 0;
    float oldest = -1.0f;
    for (uint32_t i = 0u; i < MW_MAX_VFX; ++i) {
        if (g->vfx[i].kind == MW_VFX_NONE) return &g->vfx[i];
        if (g->vfx[i].age > oldest) { oldest = g->vfx[i].age; slot = (int)i; }
    }
    return &g->vfx[slot];
}

static void spawn_vfx_tracer(MwGame *g, float x0, float y0, float z0,
                             float x1, float y1, float z1, uint32_t abgr, float delay) {
    MwVfx *v = alloc_vfx(g);
    memset(v, 0, sizeof(*v));
    v->kind = MW_VFX_TRACER;
    v->age = -delay;
    v->life = 0.24f;
    v->x0 = x0; v->y0 = y0; v->z0 = z0 + 1.05f;
    v->x1 = x1; v->y1 = y1; v->z1 = z1 + 1.02f;
    v->yaw = atan2f(y1 - y0, x1 - x0);
    v->scale = 0.85f;
    v->abgr = abgr;
}

static void spawn_vfx_muzzle(MwGame *g, float x0, float y0, float z0, float yaw, uint32_t abgr) {
    MwVfx *v = alloc_vfx(g);
    memset(v, 0, sizeof(*v));
    v->kind = MW_VFX_MUZZLE;
    v->age = 0.0f;
    v->life = 0.14f;
    v->x0 = x0 + cosf(yaw) * 0.65f;
    v->y0 = y0 + sinf(yaw) * 0.65f;
    v->z0 = z0 + 1.04f;
    v->scale = 1.05f;
    v->abgr = abgr;
}

static void spawn_vfx_sparks(MwGame *g, float wx, float wy, float wz, uint32_t abgr, int count) {
    for (int i = 0; i < count; ++i) {
        MwVfx *v = alloc_vfx(g);
        float a = mw_rng_unit(g) * 2.0f * MK_PI_F;
        float spd = 1.8f + mw_rng_unit(g) * 3.0f;
        memset(v, 0, sizeof(*v));
        v->kind = MW_VFX_SPARK;
        v->age = 0.0f;
        v->life = 0.34f + mw_rng_unit(g) * 0.18f;
        v->x0 = wx; v->y0 = wy; v->z0 = wz + 1.05f;
        v->vx = cosf(a) * spd; v->vy = sinf(a) * spd;
        v->vz = 2.0f + mw_rng_unit(g) * 2.6f;
        v->scale = 0.38f;
        v->abgr = abgr;
    }
}

static void spawn_vfx_ring(MwGame *g, float wx, float wy, float wz, uint32_t abgr) {
    for (int i = 0; i < 8; ++i) {
        MwVfx *v = alloc_vfx(g);
        float a = (2.0f * MK_PI_F * (float)i) / 8.0f;
        memset(v, 0, sizeof(*v));
        v->kind = MW_VFX_RING;
        v->age = 0.0f;
        v->life = 0.42f;
        v->x0 = wx + cosf(a) * 0.3f;
        v->y0 = wy + sinf(a) * 0.3f;
        v->z0 = wz + 0.90f;
        v->vx = cosf(a) * 2.6f;
        v->vy = sinf(a) * 2.6f;
        v->scale = 0.50f;
        v->abgr = abgr;
    }
}

static void update_entity_tints(MwGame *g) {
    memset(g->entity_tints, 0, sizeof(g->entity_tints));
    if (g->oran_id < MW_MAX_ENTITIES) {
        g->entity_tints[g->oran_id] = (g->disguised_turns > 0u) ? TINT_ORAN_SHIFT : TINT_ORAN;
    }
    if (g->tarek_id < MW_MAX_ENTITIES) g->entity_tints[g->tarek_id] = TINT_TAREK;
    if (g->maren_id < MW_MAX_ENTITIES) g->entity_tints[g->maren_id] = TINT_MAREN;
    if (g->nila_id  < MW_MAX_ENTITIES) g->entity_tints[g->nila_id]  = TINT_NILA;
    if (g->kess_id  < MW_MAX_ENTITIES) g->entity_tints[g->kess_id]  = TINT_KESS;
    if (g->bram_id  < MW_MAX_ENTITIES) g->entity_tints[g->bram_id]  = TINT_BRAM;
    if (g->voss_id  < MW_MAX_ENTITIES) g->entity_tints[g->voss_id]  = TINT_VOSS;
    if (g->pip_id      < MW_MAX_ENTITIES) g->entity_tints[g->pip_id]      = TINT_PIP;
    if (g->cellmate_id < MW_MAX_ENTITIES) g->entity_tints[g->cellmate_id] = TINT_CELLMATE;
    if (g->nila_npc_id < MW_MAX_ENTITIES && g->nila_id != g->nila_npc_id) g->entity_tints[g->nila_npc_id] = TINT_NILA;
    if (g->shard_id    < MW_MAX_ENTITIES) {
        g->entity_tints[g->shard_id] = (g->story.flags & MW_FLAG_SHARD_PURGED) ? TINT_SHARD_DEAD : TINT_SHARD;
    }
    if (g->dren_id     < MW_MAX_ENTITIES) g->entity_tints[g->dren_id]     = TINT_DREN;

    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (i == g->cine_walkout_unit || i == g->cine_walkout_unit2) {
            if (g->entity_tints[i] == 0u) {
                g->entity_tints[i] = (g->world.mesh_id[i] == MK_MESH_MEDIC) ? TINT_MAREN : TINT_TAREK;
            }
        } else if (i == g->kess_id || i == g->bram_id || i == g->voss_id ||
            i == g->pip_id || i == g->cellmate_id || i == g->nila_npc_id ||
            i == g->shard_id || i == g->dren_id) {
            /* keep named tint */
        } else if (g->world.team[i] == MK_TEAM_ENEMY) {
            g->entity_tints[i] = TINT_TROOPER;
        } else if (g->world.team[i] == MK_TEAM_NEUTRAL && g->unit_enc[i] < MW_ENC_COUNT) {
            g->entity_tints[i] = TINT_DORMANT;
        }
        if (g->unit_flash[i] > 0.0f) {
            g->entity_tints[i] = MW_RGBA(255, 245, 224);
        }
    }
    g->entity_tints_dirty = 1;
}

static float find_nearest_team_aim(const MK_World *w, uint32_t self, uint8_t target_team, float max_dist, int *found) {
    float best_d2 = max_dist * max_dist;
    float best_ang = w->yaw[self];
    int hit = 0;
    for (uint32_t j = 0u; j < w->entity_count; ++j) {
        float dx, dy, d2;
        if (j == self || (w->flags[j] & (MK_ENT_ACTIVE | MK_ENT_ALIVE)) != (MK_ENT_ACTIVE | MK_ENT_ALIVE)) continue;
        if (w->team[j] != target_team) continue;
        dx = w->px[j] - w->px[self];
        dy = w->py[j] - w->py[self];
        d2 = dx * dx + dy * dy;
        if (d2 > 0.04f && d2 < best_d2) {
            best_d2 = d2;
            best_ang = atan2f(dy, dx);
            hit = 1;
        }
    }
    if (found) *found = hit;
    return best_ang;
}

/* Wrapper feeding biomechanical stances/aim into iso-engine and keeping FoW-bypassed NPCs/guards rendered cleanly */
static void step_world(MwGame *g, float dt) {
    MK_World *w = &g->world;
    uint32_t act_u = (g->phase == MW_PHASE_COMBAT) ? mk_tactical_active_unit(w) : UINT32_MAX;

    if (g->dren_id != UINT32_MAX && g->dren_id < w->entity_count) {
        mk_anim_set_scale(w, g->dren_id, 1.16f);
    }

    for (uint32_t i = 0u; i < w->entity_count && i < MW_MAX_ENTITIES; ++i) {
        uint8_t fl = w->flags[i];
        uint8_t tm = w->team[i];
        if ((fl & (MK_ENT_ACTIVE | MK_ENT_ALIVE)) != (MK_ENT_ACTIVE | MK_ENT_ALIVE)) continue;
        if (tm == MK_TEAM_PROJECTILE) continue;

        if (g->phase == MW_PHASE_COMBAT) {
            int braced = (g->unit_stance[i] & MW_ST_BRACE) ? 1 : 0;
            int in_moving = (g->combat_move.active && i == g->combat_move.unit_id) ? 1 : 0;
            int in_cov;
            if (!in_moving && (tm == MK_TEAM_SQUAD || tm == MK_TEAM_ENEMY)) {
                int cov = eval_tile_cover_tier(w, (int32_t)floorf(w->px[i]), (int32_t)floorf(w->py[i]));
                fl &= (uint8_t)~(MK_ENT_IN_COVER | MK_ENT_FULL_COVER);
                if (cov >= 1) fl |= MK_ENT_IN_COVER;
                if (cov >= 2) fl |= MK_ENT_FULL_COVER;
                w->flags[i] = fl;
            }
            in_cov = (fl & MK_ENT_IN_COVER) ? 1 : 0;
            if (tm == MK_TEAM_SQUAD) {
                int aimed_shot = 0;
                int aimed = 0;
                if (!in_moving && i == act_u) {
                    if (g->selected_enemy != UINT32_MAX && g->selected_enemy < w->entity_count &&
                        (w->flags[g->selected_enemy] & MK_ENT_ALIVE)) {
                        float dx = w->px[g->selected_enemy] - w->px[i];
                        float dy = w->py[g->selected_enemy] - w->py[i];
                        if (dx * dx + dy * dy > 0.04f) {
                            mk_anim_set_aim(w, i, atan2f(dy, dx));
                            aimed_shot = 1;
                            aimed = 1;
                        }
                    }
                }
                if (!aimed) {
                    int found = 0;
                    float ang = find_nearest_team_aim(w, i, MK_TEAM_ENEMY, 22.0f, &found);
                    if (found) {
                        mk_anim_set_aim(w, i, ang);
                        aimed = 1;
                    } else if (!in_moving && i == act_u && g->cursor_active) {
                        float dx = ((float)g->cursor_tx + 0.5f) - w->px[i];
                        float dy = ((float)g->cursor_ty + 0.5f) - w->py[i];
                        if (dx * dx + dy * dy > 0.36f) {
                            mk_anim_set_aim(w, i, atan2f(dy, dx));
                        }
                    }
                }
                if (in_moving) {
                    mk_anim_set_stance(w, i, MK_STANCE_COMBAT);
                } else if (braced) {
                    mk_anim_set_stance(w, i, MK_STANCE_CROUCH);
                } else if (aimed_shot) {
                    mk_anim_set_stance(w, i, MK_STANCE_AIM);
                } else if (in_cov) {
                    mk_anim_set_stance(w, i, MK_STANCE_CROUCH);
                } else {
                    mk_anim_set_stance(w, i, MK_STANCE_COMBAT);
                }
            } else if (tm == MK_TEAM_ENEMY) {
                int found = 0;
                float ang = find_nearest_team_aim(w, i, MK_TEAM_SQUAD, 22.0f, &found);
                if (found) mk_anim_set_aim(w, i, ang);
                if (in_moving) {
                    mk_anim_set_stance(w, i, MK_STANCE_COMBAT);
                } else if (braced || in_cov) {
                    mk_anim_set_stance(w, i, MK_STANCE_CROUCH);
                } else {
                    mk_anim_set_stance(w, i, MK_STANCE_COMBAT);
                }
            } else {
                mk_anim_set_stance(w, i, MK_STANCE_CALM);
            }
        } else {
            uint16_t mid = w->mesh_id[i];
            int is_guard_npc = (tm == MK_TEAM_ENEMY || (tm == MK_TEAM_NEUTRAL && mid == MK_MESH_ENEMY));
            if (fl & (MK_ENT_IN_COVER | MK_ENT_FULL_COVER)) {
                w->flags[i] = (uint8_t)(fl & ~(MK_ENT_IN_COVER | MK_ENT_FULL_COVER));
            }
            if (is_guard_npc) {
                /* Guards hold relaxed patrol carry until suspicion rises, then visibly raise weapon to AIM! */
                if (g->unit_alert[i] > 0.08f && g->oran_id != UINT32_MAX) {
                    float gx = w->px[g->oran_id] - w->px[i];
                    float gy = w->py[g->oran_id] - w->py[i];
                    mk_anim_set_stance(w, i, MK_STANCE_AIM);
                    if (gx * gx + gy * gy > 0.04f) mk_anim_set_aim(w, i, atan2f(gy, gx));
                } else {
                    mk_anim_set_stance(w, i, (tm == MK_TEAM_ENEMY) ? MK_STANCE_COMBAT : MK_STANCE_CALM);
                    mk_anim_set_aim(w, i, w->yaw[i]);
                }
            } else {
                mk_anim_set_stance(w, i, MK_STANCE_CALM);
            }

            if (g->phase == MW_PHASE_EXPLORE && g->oran_id != UINT32_MAX &&
                (w->flags[g->oran_id] & MK_ENT_ALIVE)) {
                float ox = w->px[g->oran_id], oy = w->py[g->oran_id];
                if (i == g->oran_id) {
                    int looked = 0;
                    float moving = (w->anim && w->anim[i].initialized >= 2u)
                        ? (w->anim[i].move_speed > 0.16f)
                        : (w->vx[i] * w->vx[i] + w->vy[i] * w->vy[i] > 0.04f);

                    /* 1. Instinctive tense glance toward any guard actively spotting Oran */
                    if (g->alert_active > 0.12f) {
                        uint32_t spot = UINT32_MAX;
                        float best_al = 0.08f;
                        for (uint32_t k = 0u; k < w->entity_count && k < MW_MAX_ENTITIES; ++k) {
                            if (g->unit_alert[k] > best_al) { best_al = g->unit_alert[k]; spot = k; }
                        }
                        if (spot != UINT32_MAX) {
                            float dx = w->px[spot] - ox, dy = w->py[spot] - oy;
                            if (dx * dx + dy * dy > 0.04f) {
                                mk_anim_set_aim(w, i, atan2f(dy, dx));
                                if (mid == MK_MESH_RANGER && !moving) mk_anim_set_stance(w, i, MK_STANCE_COMBAT);
                                looked = 1;
                            }
                        }
                    }
                    /* 2. Calm head-look toward nearest interactive POI (no gun aiming!) */
                    if (!looked && g->nearest_interact >= 0 && (uint32_t)g->nearest_interact < g->interact_count) {
                        const MwInteract *it = &g->interacts[g->nearest_interact];
                        float dx = it->wx - ox, dy = it->wy - oy;
                        float d2 = dx * dx + dy * dy;
                        if (d2 > 0.16f && d2 < 14.44f) {
                            float poi_ang = atan2f(dy, dx);
                            if (!moving) {
                                mk_anim_set_aim(w, i, poi_ang);
                                looked = 1;
                            } else {
                                float diff = wrap_angle_f(poi_ang - w->yaw[i]);
                                if (fabsf(diff) < 1.92f) {
                                    mk_anim_set_aim(w, i, poi_ang);
                                    looked = 1;
                                }
                            }
                        }
                    }
                    /* 3. Acknowledge nearby visible NPCs when strolling or standing nearby */
                    if (!looked) {
                        float best_d2 = 30.25f; /* 5.5 tiles */
                        float best_ang = w->yaw[i];
                        int found_npc = 0;
                        for (uint32_t k = 0u; k < w->entity_count; ++k) {
                            float dx, dy, d2, ang;
                            if (k == i || (w->flags[k] & (MK_ENT_ACTIVE | MK_ENT_ALIVE)) != (MK_ENT_ACTIVE | MK_ENT_ALIVE)) continue;
                            if (w->team[k] != MK_TEAM_NEUTRAL) continue;
                            dx = w->px[k] - ox; dy = w->py[k] - oy;
                            d2 = dx * dx + dy * dy;
                            if (d2 < 0.25f || d2 >= best_d2) continue;
                            ang = atan2f(dy, dx);
                            if (d2 >= 6.25f && fabsf(wrap_angle_f(ang - w->yaw[i])) >= (moving ? 1.65f : 0.85f)) continue;
                            if (!mk_has_los_3d(w, ox, oy, w->pz[i] + 1.4f, w->px[k], w->py[k], w->pz[k] + 1.4f)) continue;
                            best_d2 = d2;
                            best_ang = ang;
                            found_npc = 1;
                        }
                        if (found_npc) mk_anim_set_aim(w, i, best_ang);
                    }
                } else if (tm == MK_TEAM_SQUAD) {
                    /* Recruited companions watch nearby guards or glance naturally toward Oran when halted */
                    float spd = (w->anim && w->anim[i].initialized >= 2u) ? w->anim[i].move_speed : 0.0f;
                    if (spd < 0.20f) {
                        float best_d2 = 100.0f;
                        float watch_ang = w->yaw[i];
                        int found_g = 0;
                        for (uint32_t k = 0u; k < w->entity_count; ++k) {
                            float dx, dy, d2;
                            if ((w->flags[k] & (MK_ENT_ACTIVE | MK_ENT_ALIVE)) != (MK_ENT_ACTIVE | MK_ENT_ALIVE)) continue;
                            if (w->mesh_id[k] != MK_MESH_ENEMY) continue;
                            dx = w->px[k] - w->px[i]; dy = w->py[k] - w->py[i];
                            d2 = dx * dx + dy * dy;
                            if (d2 < best_d2 && mk_has_los_3d(w, w->px[i], w->py[i], w->pz[i] + 1.4f,
                                                              w->px[k], w->py[k], w->pz[k] + 1.4f)) {
                                best_d2 = d2;
                                watch_ang = atan2f(dy, dx);
                                found_g = 1;
                            }
                        }
                        if (found_g) {
                            mk_anim_set_aim(w, i, watch_ang);
                        } else {
                            float dx = ox - w->px[i], dy = oy - w->py[i];
                            if (dx * dx + dy * dy > 0.36f) mk_anim_set_aim(w, i, atan2f(dy, dx));
                        }
                    }
                } else if (!is_guard_npc && tm == MK_TEAM_NEUTRAL) {
                    /* Living neutral NPCs: notice and track Oran on approach; converse with partners when idle */
                    float dx = ox - w->px[i], dy = oy - w->py[i];
                    float d2 = dx * dx + dy * dy;
                    if (d2 > 0.16f && d2 < 31.36f &&
                        (d2 < 6.25f || mk_has_los_3d(w, w->px[i], w->py[i], w->pz[i] + 1.4f,
                                                     ox, oy, w->pz[g->oran_id] + 1.4f))) {
                        mk_anim_set_aim(w, i, atan2f(dy, dx));
                    } else if ((i == g->tarek_id || i == g->maren_id) &&
                               g->tarek_id != UINT32_MAX && g->maren_id != UINT32_MAX &&
                               w->team[g->tarek_id] == MK_TEAM_NEUTRAL && w->team[g->maren_id] == MK_TEAM_NEUTRAL) {
                        /* Unrecruited Tarek & Maren face each other in quiet camp conversation */
                        uint32_t partner = (i == g->tarek_id) ? g->maren_id : g->tarek_id;
                        float pdx = w->px[partner] - w->px[i], pdy = w->py[partner] - w->py[i];
                        if (pdx * pdx + pdy * pdy > 0.04f) {
                            mk_anim_set_aim(w, i, atan2f(pdy, pdx));
                        }
                    } else if (i == g->cellmate_id) {
                        /* Tomas watches out through Cell 2 bars toward the hall */
                        mk_anim_set_aim(w, i, 0.15f);
                    }
                }
            }
        }
    }

    mk_step_fused_soa(w, dt);
    for (uint32_t i = 0u; i < w->entity_count; ++i) {
        uint8_t fl = w->flags[i];
        float norm, yaw_use;
        int32_t q;
        MK_Instance *inst;
        if ((fl & (MK_ENT_ACTIVE | MK_ENT_ALIVE)) != (MK_ENT_ACTIVE | MK_ENT_ALIVE)) continue;
        if (w->team[i] == MK_TEAM_SQUAD) continue;
        if (w->team[i] != MK_TEAM_ENEMY && w->team[i] != MK_TEAM_NEUTRAL) continue;
        if (fl & MK_ENT_VISIBLE) continue;
        if (w->team[i] == MK_TEAM_NEUTRAL) {
            int32_t etx = (int32_t)floorf(w->px[i]);
            int32_t ety = (int32_t)floorf(w->py[i]);
            int seen = 0;
            for (int32_t oy = -1; oy <= 1 && !seen; ++oy) {
                for (int32_t ox = -1; ox <= 1 && !seen; ++ox) {
                    int32_t cx = etx + ox, cy = ety + oy;
                    if (cx >= 0 && cy >= 0 && cx < (int32_t)MW_MAP_W && cy < (int32_t)MW_MAP_H) {
                        uint32_t tidx = (uint32_t)cy * MW_MAP_W + (uint32_t)cx;
                        if (mk_bitset_test(w->explored_bits, tidx) || mk_bitset_test(w->visible_bits, tidx)) {
                            seen = 1;
                        }
                    }
                }
            }
            if (!seen && !(g->phase == MW_PHASE_CINE && g->cine_mode != MW_CINE_OPENING) &&
                !(g->phase == MW_PHASE_STORY && g->story.active_scene != MW_SCENE_PROLOGUE)) {
                continue;
            }
        }
        fl |= MK_ENT_VISIBLE;
        w->flags[i] = fl;
        if (w->instance_count >= w->cfg.max_instances) continue;
        if (!mk_frustum_sphere_visible(&w->cam, w->px[i], w->py[i], w->pz[i] + 0.9f,
                                       w->radius[i] + w->cam.cull_radius_pad)) {
            continue;
        }
        yaw_use = (w->anim && w->anim[i].initialized >= 2u) ? w->anim[i].legs_yaw : w->yaw[i];
        norm = fmodf(yaw_use, 2.0f * MK_PI_F);
        if (norm < 0.0f) norm += 2.0f * MK_PI_F;
        norm /= (2.0f * MK_PI_F);
        q = (int32_t)(norm * 65536.0f);
        inst = &w->instances[w->instance_count++];
        inst->wx         = w->px[i];
        inst->wy         = w->py[i];
        inst->wz         = w->pz[i];
        inst->scale      = (w->anim && w->anim[i].initialized >= 2u) ? w->anim[i].scale
                         : ((i == g->dren_id) ? 1.16f : 1.0f);
        inst->yaw_u16    = (uint16_t)(q & 0xFFFF);
        inst->mesh_id    = w->mesh_id[i];
        inst->flags_team = (uint16_t)((uint16_t)fl | ((uint16_t)w->team[i] << 8));
        inst->height_q8  = (w->anim && w->anim[i].initialized >= 2u) ? w->anim[i].packed_h : 256u;
        inst->rgba_tint  = 0xFFD0C8C0u;
        inst->entity_id  = i;
    }
}

static uint32_t spawn_unit(MwGame *g, float gx, float gy, uint8_t team, uint16_t mesh,
                           float hp, float dmg, float range, float ap, uint8_t enc, uint8_t role) {
    MK_World *w = &g->world;
    float wx = gx + 0.5f;
    float wy = gy + 0.5f;
    float wz = mk_sample_ground_z(w, wx, wy);
    uint8_t flags = MK_ENT_ACTIVE | MK_ENT_ALIVE | MK_ENT_SELECTABLE | MK_ENT_VISIBLE;
    uint32_t id;
    if (team == MK_TEAM_SQUAD) flags |= MK_ENT_HAS_VISION;
    id = mk_spawn_entity(w, wx, wy, wz, 0.0f, 0.0f, 0.0f,
                         0.42f, hp, 18.0f, team, flags, mesh, 0u);
    if (id != UINT32_MAX && id < MW_MAX_ENTITIES) {
        w->cold[id].max_hp       = hp;
        w->cold[id].damage       = dmg;
        w->cold[id].weapon_range = range;
        w->cold[id].max_ap       = ap;
        w->cold[id].ap           = ap;
        g->unit_enc[id]          = enc;
        g->unit_role[id]         = role;
        g->unit_reserve[id]      = 0u;
        g->unit_stance[id]       = 0u;
        mk_anim_snap_pose(w, id);
    }
    return id;
}

static void set_unit_reserve(MwGame *g, uint32_t id, uint8_t round_index) {
    if (id == UINT32_MAX || id >= MW_MAX_ENTITIES) return;
    g->unit_reserve[id] = round_index;
    g->world.flags[id] &= (uint8_t)~(MK_ENT_ACTIVE | MK_ENT_VISIBLE);
}

static void add_interact(MwGame *g, MwInteractKind kind, uint8_t auto_trig, uint8_t param,
                         float wx, float wy, float radius, uint32_t abgr, const char *label) {
    MwInteract *it;
    if (g->interact_count >= MW_MAX_INTERACTS) return;
    it = &g->interacts[g->interact_count++];
    memset(it, 0, sizeof(*it));
    it->kind = (uint8_t)kind;
    it->auto_trigger = auto_trig;
    it->param = param;
    it->wx = wx;
    it->wy = wy;
    it->radius = radius;
    it->abgr = abgr;
    snprintf(it->label, sizeof(it->label), "%s", label ? label : "INTERACT");
}

static void open_oran_cell_gate(MwGame *g) {
    uint32_t floor_cell = MW_RGBA(94, 92, 92);
    for (int32_t y = 4; y <= 7; ++y) {
        uint32_t idx = (uint32_t)y * MW_MAP_W + 6u;
        mk_set_tile(&g->world, 6, y, MK_TILE_WALKABLE);
        mk_set_tile_height(&g->world, 6, y, 0.0f);
        g->tile_colors[idx] = floor_cell;
    }
    g->tile_colors_dirty = 1;
}

static void open_tomas_cell_gate(MwGame *g) {
    uint32_t floor_cell = MW_RGBA(94, 92, 92);
    uint32_t idx = 10u * MW_MAP_W + 6u;
    mk_set_tile(&g->world, 6, 10, MK_TILE_WALKABLE);
    mk_set_tile_height(&g->world, 6, 10, 0.0f);
    g->tile_colors[idx] = floor_cell;
    g->tile_colors_dirty = 1;
}

static void open_nila_cage(MwGame *g) {
    uint32_t floor_cat = MW_RGBA(118, 92, 76);
    for (int32_t y = 52; y <= 53; ++y) {
        uint32_t idx = (uint32_t)y * MW_MAP_W + 21u;
        mk_set_tile(&g->world, 21, y, MK_TILE_WALKABLE);
        mk_set_tile_height(&g->world, 21, y, 0.0f);
        g->tile_colors[idx] = floor_cat;
    }
    g->tile_colors_dirty = 1;
}

static void populate_interacts(MwGame *g) {
    g->interact_count = 0u;
    /* Zone 1: Salt Cistern */
    add_interact(g, MW_INT_CELL_GATE,0, 0,  3.5f,  2.5f, 2.5f, 0xFF40B8FFu, "DRAIN STASH");
    add_interact(g, MW_INT_CELLMATE, 0, 0,  4.0f, 10.0f, 3.8f, 0xFFF0D060u, "TOMAS");
    add_interact(g, MW_INT_LORE,     0, 0,  8.5f, 17.5f, 2.4f, 0xFF88D8FFu, "LOG: NOTICE 411");
    add_interact(g, MW_INT_SCENE,    1, MW_SCENE_KESS,   17.5f, 10.5f, 4.2f, 0xFF44C8FFu, "WARDEN KESS");
    add_interact(g, MW_INT_SCENE,    0, MW_SCENE_BREACH, 12.5f, 22.8f, 3.8f, 0xFF5555FFu, "NORTH BREACH");
    add_interact(g, MW_INT_MEDCACHE, 1, 0, 21.5f, 22.5f, 2.0f, 0xFF68F088u, "MED-CACHE");

    /* Zone 2: Rust Foundry */
    add_interact(g, MW_INT_LORE,     0, 1,  3.5f, 36.5f, 2.4f, 0xFF88D8FFu, "LOG: QUOTA");
    add_interact(g, MW_INT_VALVE,    0, 0,  8.5f, 49.5f, 2.6f, 0xFF42A8FFu, "STEAM VALVE");
    add_interact(g, MW_INT_SCENE,    1, MW_SCENE_BRAM,   16.5f, 38.5f, 3.6f, 0xFF4298FFu, "FOREMAN BRAM");
    add_interact(g, MW_INT_NILA,     0, 0, 21.5f, 52.5f, 2.8f, 0xFF78E8FFu, "UNLOCK NILA");
    add_interact(g, MW_INT_SALVAGE,  1, 0, 27.5f, 34.5f, 2.0f, 0xFF48D8FFu, "SALVAGE CELL");

    /* Zone 3: Sunken Market & Canal */
    add_interact(g, MW_INT_PIP,      0, 0, 36.5f,  6.5f, 2.6f, 0xFF80D0F0u, "DOCK KID PIP");
    add_interact(g, MW_INT_VOSS,     0, 0, 30.5f,  3.5f, 2.8f, 0xFFE888E0u, "SMUGGLER VOSS");
    add_interact(g, MW_INT_LORE,     0, 2, 33.5f, 20.5f, 2.4f, 0xFF88D8FFu, "LOG: VOTED YES");
    add_interact(g, MW_INT_SCENE,    1, MW_SCENE_MARKET, 45.5f, 14.5f, 3.8f, 0xFF68C8E8u, "CHECKPOINT");
    add_interact(g, MW_INT_MEDCACHE, 1, 0, 52.5f,  5.5f, 2.0f, 0xFF68F088u, "MED-CACHE");
    add_interact(g, MW_INT_SALVAGE,  1, 0, 52.5f,  7.5f, 2.0f, 0xFF48D8FFu, "DEAD-DROP");

    /* Zone 4: Subterranean Archive Vault */
    add_interact(g, MW_INT_LORE,     0, 3, 40.5f, 36.5f, 2.5f, 0xFF88D8FFu, "LOG: RISK SHEET");
    add_interact(g, MW_INT_LORE,     0, 4, 40.5f, 50.5f, 2.5f, 0xFF88D8FFu, "LOG: ORAN FILE");
    add_interact(g, MW_INT_ENCOUNTER,1, 3, 46.5f, 36.5f, 3.8f, 0xFF6AB8FFu, "VAULT WARDENS");
    add_interact(g, MW_INT_OVERRIDE, 0, 0, 46.5f, 47.5f, 2.7f, 0xFF88F0FFu, "OVERRIDE");
    add_interact(g, MW_INT_SCENE,    0, MW_SCENE_SHARD,  56.0f, 43.5f, 3.6f, 0xFFFFE870u, "ARCHON SHARD");

    /* Zone 5: Cargo Yards */
    add_interact(g, MW_INT_LORE,     0, 5, 63.5f, 22.5f, 2.4f, 0xFF88D8FFu, "LOG: MANIFEST");
    add_interact(g, MW_INT_MEDCACHE, 1, 0, 65.5f, 22.5f, 2.0f, 0xFF68F088u, "MED-CACHE");
    add_interact(g, MW_INT_ENCOUNTER,1, 4, 66.5f, 14.5f, 4.0f, 0xFF5898D9u, "YARD AMBUSH");
    add_interact(g, MW_INT_SALVAGE,  1, 0, 77.5f,  5.5f, 2.0f, 0xFF48D8FFu, "SALVAGE CELL");
    add_interact(g, MW_INT_SCENE,    0, MW_SCENE_DREN, 76.5f, 24.5f, 3.4f, 0xFFFF9858u, "DREN RADIO");

    /* Zone 6: Sky-Dock Pier */
    add_interact(g, MW_INT_ENCOUNTER,1, 5, 68.5f, 43.5f, 4.2f, 0xFF4E7EF2u, "CAPT. DREN");
    add_interact(g, MW_INT_SKIFF,    0, 0, 78.0f, 43.0f, 3.6f, 0xFF88FF66u, "KESTREL-9");
}

static void populate_cast(MwGame *g) {
    /* Player starts solo and unarmed in locked Cell 1 of Block B */
    g->oran_id = spawn_unit(g, 3.0f, 5.0f, MK_TEAM_SQUAD, MK_MESH_CIVILIAN,
                            64.0f, 16.0f, 11.5f, 10.0f, 255u, 0u);
    /* Tarek & Maren are already physically waiting behind the North Breach sandbags (zero pop-in!) */
    g->tarek_id = spawn_unit(g, 11.0f, 24.0f, MK_TEAM_NEUTRAL, MK_MESH_RANGER,
                             52.0f, 22.0f, 10.5f, 9.0f, 255u, 2u);
    if (g->tarek_id != UINT32_MAX) g->world.yaw[g->tarek_id] = -1.30f;
    g->maren_id = spawn_unit(g, 14.0f, 24.0f, MK_TEAM_NEUTRAL, MK_MESH_MEDIC,
                             40.0f, 13.0f, 10.0f, 9.0f, 255u, 2u);
    if (g->maren_id != UINT32_MAX) g->world.yaw[g->maren_id] = -1.84f;
    g->nila_id  = UINT32_MAX;

    /* Friendly / Narrative NPCs with distinct unarmed / coat / trader silhouettes */
    g->cellmate_id = spawn_unit(g, 4.0f, 10.0f, MK_TEAM_NEUTRAL, MK_MESH_CIVILIAN, 30.0f, 0.0f, 1.0f, 0.0f, 255u, 2u);
    if (g->cellmate_id != UINT32_MAX) g->world.yaw[g->cellmate_id] = 0.0f;
    g->nila_npc_id = spawn_unit(g, 25.0f, 51.0f, MK_TEAM_NEUTRAL, MK_MESH_CIVILIAN, 44.0f, 0.0f, 1.0f, 0.0f, 255u, 2u);
    if (g->nila_npc_id != UINT32_MAX) g->world.yaw[g->nila_npc_id] = -2.35f;
    g->voss_id  = spawn_unit(g, 30.0f,  3.0f, MK_TEAM_NEUTRAL, MK_MESH_TRADER, 40.0f, 0.0f, 1.0f, 0.0f, 255u, 2u);
    if (g->voss_id != UINT32_MAX) g->world.yaw[g->voss_id] = 0.78f;
    g->pip_id   = spawn_unit(g, 36.0f,  6.0f, MK_TEAM_NEUTRAL, MK_MESH_CIVILIAN, 30.0f, 0.0f, 1.0f, 0.0f, 255u, 2u);
    g->shard_id = spawn_unit(g, 55.5f, 43.0f, MK_TEAM_NEUTRAL, MK_MESH_MARKER, 99.0f, 0.0f, 1.0f, 0.0f, 255u, 3u);

    /* Encounter 0: two initial combatants; two reserves arrive on round 3. */
    g->kess_id = spawn_unit(g, 17.0f, 10.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 34.0f, 10.0f, 10.0f, 8.0f, 0u, MW_ROLE_LEADER);
    if (g->kess_id != UINT32_MAX) g->world.yaw[g->kess_id] = MK_PI_F;
    {
        uint32_t g0 = spawn_unit(g, 19.0f,  7.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 24.0f,  9.0f, 10.0f, 8.0f, 0u, MW_ROLE_TROOPER);
        uint32_t g1 = spawn_unit(g, 20.0f, 11.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 24.0f,  9.0f, 10.0f, 8.0f, 0u, MW_ROLE_SCOUT);
        uint32_t g2 = spawn_unit(g, 19.0f, 15.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 26.0f, 10.0f, 10.5f, 8.0f, 0u, MW_ROLE_RIFLEMAN);
        set_unit_reserve(g, g1, 3u);
        set_unit_reserve(g, g2, 3u);
        if (g0 != UINT32_MAX) g->world.yaw[g0] = MK_PI_F;
        if (g1 != UINT32_MAX) g->world.yaw[g1] = MK_PI_F;
        if (g2 != UINT32_MAX) g->world.yaw[g2] = MK_PI_F;
    }

    /* Later fights also stage their fourth combatant instead of alpha-striking. */
    g->bram_id = spawn_unit(g, 16.0f, 38.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 42.0f, 13.0f, 10.5f, 8.0f, 1u, MW_ROLE_LEADER);
    if (g->bram_id != UINT32_MAX) g->world.yaw[g->bram_id] = -MK_PI_F * 0.5f;
    (void)spawn_unit(g, 14.0f, 43.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 30.0f, 12.0f, 10.5f, 8.0f, 1u, MW_ROLE_RIFLEMAN);
    (void)spawn_unit(g, 24.0f, 45.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 30.0f, 12.0f, 10.5f, 8.0f, 1u, MW_ROLE_SUPPRESSOR);
    {
        uint32_t u = spawn_unit(g,  6.0f, 46.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 28.0f, 11.0f, 10.0f, 8.0f, 1u, MW_ROLE_SCOUT);
        set_unit_reserve(g, u, 3u);
    }

    /* Encounter 2: Sunken Market Canal Bridge */
    (void)spawn_unit(g, 47.0f, 10.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 32.0f, 12.0f, 11.0f, 8.0f, 2u, MW_ROLE_SCOUT);
    (void)spawn_unit(g, 47.0f, 18.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 32.0f, 12.0f, 11.0f, 8.0f, 2u, MW_ROLE_RIFLEMAN);
    (void)spawn_unit(g, 51.0f, 12.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 30.0f, 12.0f, 11.0f, 8.0f, 2u, MW_ROLE_SUPPRESSOR);
    {
        uint32_t u = spawn_unit(g, 52.0f, 17.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 30.0f, 13.0f, 11.0f, 8.0f, 2u, MW_ROLE_TROOPER);
        set_unit_reserve(g, u, 3u);
    }

    /* Encounter 3: Archive Vault Wardens */
    (void)spawn_unit(g, 45.0f, 38.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 34.0f, 13.0f, 11.0f, 8.0f, 3u, MW_ROLE_RIFLEMAN);
    (void)spawn_unit(g, 49.0f, 41.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 34.0f, 13.0f, 11.5f, 8.0f, 3u, MW_ROLE_SUPPRESSOR);
    (void)spawn_unit(g, 43.0f, 45.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 32.0f, 12.0f, 11.0f, 8.0f, 3u, MW_ROLE_SCOUT);
    {
        uint32_t u = spawn_unit(g, 50.0f, 47.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 34.0f, 13.0f, 11.5f, 8.0f, 3u, MW_ROLE_TROOPER);
        set_unit_reserve(g, u, 3u);
    }

    /* Encounter 4: Cargo Yard Gauntlet (with crane deck sniper!) */
    (void)spawn_unit(g, 70.0f, 14.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 34.0f, 13.0f, 11.5f, 8.0f, 4u, MW_ROLE_TROOPER);
    (void)spawn_unit(g, 73.0f, 19.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 32.0f, 13.0f, 11.5f, 8.0f, 4u, MW_ROLE_SCOUT);
    (void)spawn_unit(g, 74.0f,  9.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 32.0f, 13.0f, 11.5f, 8.0f, 4u, MW_ROLE_SUPPRESSOR);
    {
        uint32_t u = spawn_unit(g, 78.0f, 14.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 38.0f, 16.0f, 14.5f, 8.0f, 4u, MW_ROLE_RIFLEMAN);
        set_unit_reserve(g, u, 3u);
    }

    /* Encounter 5: Sky-Dock Pier Finale (Captain Dren BOSS!) */
    g->dren_id = spawn_unit(g, 73.0f, 43.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 72.0f, 17.0f, 12.5f, 10.0f, 5u, MW_ROLE_LEADER);
    (void)spawn_unit(g, 71.0f, 38.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 36.0f, 13.0f, 11.5f, 8.0f, 5u, MW_ROLE_RIFLEMAN);
    (void)spawn_unit(g, 71.0f, 48.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 36.0f, 13.0f, 11.5f, 8.0f, 5u, MW_ROLE_SUPPRESSOR);
    {
        uint32_t u = spawn_unit(g, 75.0f, 41.0f, MK_TEAM_NEUTRAL, MK_MESH_ENEMY, 34.0f, 14.0f, 12.0f, 8.0f, 5u, MW_ROLE_SCOUT);
        set_unit_reserve(g, u, 3u);
    }

    /* Face dormant encounter guards toward incoming player lanes and record base yaw */
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (g->unit_enc[i] >= 2u && g->unit_enc[i] <= 5u) {
            g->world.yaw[i] = MK_PI_F;
        }
        g->unit_base_yaw[i] = g->world.yaw[i];
    }
}

static uint32_t count_alive_enemies(const MwGame *g) {
    uint32_t c = 0u;
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_ENEMY) ++c;
    }
    return c;
}

static uint32_t count_alive_squad(const MwGame *g) {
    uint32_t c = 0u;
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_SQUAD) ++c;
    }
    return c;
}

static uint32_t count_pending_reserves(const MwGame *g, int enc_id) {
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if ((g->world.flags[i] & MK_ENT_ALIVE) && g->unit_enc[i] == (uint8_t)enc_id &&
            g->unit_reserve[i] > 0u && g->world.team[i] != MK_TEAM_ENEMY) ++n;
    }
    return n;
}

static int reinforcement_tile_occupied(const MwGame *g, uint32_t self, int32_t tx, int32_t ty) {
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if (i != self && (g->world.flags[i] & MK_ENT_ALIVE) &&
            (int32_t)floorf(g->world.px[i]) == tx && (int32_t)floorf(g->world.py[i]) == ty) return 1;
    }
    return 0;
}

static int place_reinforcement(MwGame *g, uint32_t uid) {
    int32_t sx = (int32_t)floorf(g->world.px[uid]), sy = (int32_t)floorf(g->world.py[uid]);
    if (!reinforcement_tile_occupied(g, uid, sx, sy)) return 1;
    for (int32_t radius = 1; radius <= 4; ++radius) {
        for (int32_t dy = -radius; dy <= radius; ++dy) {
            for (int32_t dx = -radius; dx <= radius; ++dx) {
                int32_t tx = sx + dx, ty = sy + dy;
                if ((dx != radius && dx != -radius && dy != radius && dy != -radius) ||
                    !(mk_get_tile(&g->world, tx, ty) & MK_TILE_WALKABLE) ||
                    reinforcement_tile_occupied(g, uid, tx, ty)) continue;
                g->world.px[uid] = (float)tx + 0.5f;
                g->world.py[uid] = (float)ty + 0.5f;
                g->world.pz[uid] = mk_sample_ground_z(&g->world, g->world.px[uid], g->world.py[uid]);
                return 1;
            }
        }
    }
    return 0;
}

static uint32_t activate_due_reinforcements(MwGame *g, uint32_t round_index) {
    uint32_t n = 0u;
    if (g->active_encounter < 0) return 0u;
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->unit_enc[i] != (uint8_t)g->active_encounter ||
            g->unit_reserve[i] == 0u || g->unit_reserve[i] > round_index) continue;
        if (!place_reinforcement(g, i)) continue; /* Crowded arrival tile: try again next round. */
        g->unit_reserve[i] = 0u;
        g->world.team[i] = MK_TEAM_ENEMY;
        g->world.flags[i] |= MK_ENT_ACTIVE | MK_ENT_VISIBLE;
        g->world.cold[i].ap = g->world.cold[i].max_ap;
        spawn_popup(g, g->world.px[i], g->world.py[i], g->world.pz[i], "REINFORCEMENT", 0xFFFF7048u);
        ++n;
    }
    if (n > 0u) {
        char msg[160];
        snprintf(msg, sizeof(msg), "REINFORCEMENTS: %u guard%s joined the fight on round %u!", n, n == 1u ? "" : "s", round_index);
        set_log(g, msg);
        g->reinf_spawned = (int)round_index;
        push_sound(g, MW_SND_BREACH);
        update_entity_tints(g);
    }
    return n;
}

static void reset_camera_to_oran(MwGame *g) {
    float ox = (g->oran_id != UINT32_MAX) ? g->world.px[g->oran_id] : 3.5f;
    float oy = (g->oran_id != UINT32_MAX) ? g->world.py[g->oran_id] : 5.5f;
    float oz = (g->oran_id != UINT32_MAX) ? g->world.pz[g->oran_id] : 0.0f;
    g->world.cam.target[0] = ox;
    g->world.cam.target[1] = oy;
    g->world.cam.target[2] = oz + 0.5f;
    g->world.cam.yaw       = -1.10f;
    g->world.cam.pitch     = 0.80f;
    g->world.cam.distance  = 18.5f;
    g->world.cam.fov_y_rad = 0.82f;
    g->cam_goal[0] = ox; g->cam_goal[1] = oy; g->cam_goal[2] = oz + 0.5f;
    mk_cam_update(&g->world.cam);
}

static void reset_world_and_campaign(MwGame *g, uint32_t seed) {
    g->rng_seed = seed ? seed : 0x4D574831u;
    g->phase = MW_PHASE_STORY;
    g->outcome = MW_OUTCOME_NONE;
    mw_story_reset(&g->story);

    g->active_encounter = -1;
    g->pending_enc_after_scene = -1;
    memset(g->enc_cleared, 0, sizeof(g->enc_cleared));
    g->enc_cleared_count = 0u;
    g->salvage = 0u;
    g->voss_tier = 0u;
    g->dmg_bonus = 0u;
    g->max_hp_bonus = 0u;
    g->nearest_interact = -1;
    g->info_open = 0;
    g->move_ix = 0.0f; g->move_iy = 0.0f;
    g->walk_goal_active = 0;
    g->walk_path_len = 0u; g->walk_path_idx = 0u;
    g->walk_phase = 0.0f; g->footstep_timer = 0.0f;
    g->last_zone = MW_ZONE_CISTERN;
    g->zone_banner[0] = '\0'; g->zone_banner_timer = 0.0f;
    g->crumb_head = 0u; g->crumb_dist = 0.0f;

    g->shift_charges = 2u;
    g->disguised_turns = 0u;
    g->enemies_killed = 0u;
    g->tide_level = 0u;
    g->tide_start_round = 4u;
    g->last_surge_round = 0u;
    g->reinf_spawned = 0;
    g->atk_mode = MW_ATK_SNAP;
    memset(g->unit_stance, 0, sizeof(g->unit_stance));
    for (uint32_t i = 0u; i < MW_MAX_ENTITIES; ++i) {
        g->guard_tx[i] = -1;
        g->guard_ty[i] = -1;
    }
    memset(g->unit_flash, 0, sizeof(g->unit_flash));
    memset(g->unit_enc, 255, sizeof(g->unit_enc));
    memset(g->unit_role, 0, sizeof(g->unit_role));
    memset(g->unit_reserve, 0, sizeof(g->unit_reserve));
    memset(g->vfx, 0, sizeof(g->vfx));
    memset(g->popups, 0, sizeof(g->popups));
    g->ai_q_head = g->ai_q_tail = 0u;
    g->ai_timer = 0.0f; g->ai_turn_running = 0;
    g->ai_prev_round = 1u;
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = -1; g->goal_ty = -1;
    g->cursor_active = 0;
    g->dlg_cursor = 0u;
    g->show_help = 0;
    g->breach_flash = 0.0f;
    g->cam_shake = 0.0f;
    g->shake_ox = 0.0f; g->shake_oy = 0.0f;
    g->turns_taken = 0u;
    g->snd_head = g->snd_tail = 0u;
    g->save_dirty = 0;

    g->cine_mode = MW_CINE_NONE;
    g->cine_t = 0.0f; g->cine_dur = 0.0f;
    g->cine_target_scene = -1; g->cine_target_enc = -1;
    g->cine_focus_unit = UINT32_MAX; g->cine_walkout_unit = UINT32_MAX;
    g->cine_walkout_unit2 = UINT32_MAX;
    g->cine_walkout_dx2 = 0.0f; g->cine_walkout_dy2 = 0.0f;
    g->cine_walkout_next_enc = -1;
    g->cine_letterbox = 0.0f; g->cine_breach_fired = 0;
    g->opening_cine_done = 0;
    g->cine_strap_title[0] = '\0'; g->cine_strap_sub[0] = '\0'; g->cine_strap_argb = 0xFF5EE8C2u;
    memset(g->unit_base_yaw, 0, sizeof(g->unit_base_yaw));
    memset(g->unit_alert, 0, sizeof(g->unit_alert));
    memset(g->interact_barked, 0, sizeof(g->interact_barked));
    g->bark_cooldown = 0.0f;
    g->alert_active = 0.0f;
    g->alert_inter_idx = -1;
    g->cellmate_called = 0;
    memset(&g->combat_move, 0, sizeof(g->combat_move));
    memset(&g->explore_vault, 0, sizeof(g->explore_vault));

    mk_world_reset(&g->world);
    mw_world_build(&g->world, g->tile_colors, &g->wdata, g->tide_level);
    g->tile_colors_dirty = 1;
    mw_world_setup_lights(&g->world, 0, 0, 0);

    populate_cast(g);
    populate_interacts(g);
    for (uint32_t i = 0u; i < 16u; ++i) {
        g->crumb_x[i] = g->world.px[g->oran_id];
        g->crumb_y[i] = g->world.py[g->oran_id];
    }
    update_entity_tints(g);
    reset_camera_to_oran(g);
    step_world(g, 0.016f);
    set_log(g, "Cell 1 is locked. Check the loose drain grate inside your cell.");
}

int mw_game_init(MwGame *g, float aspect, uint32_t seed) {
    MK_Config cfg;
    size_t bytes;
    memset(g, 0, sizeof(*g));
    memset(&cfg, 0, sizeof(cfg));
    cfg.map_w = MW_MAP_W;
    cfg.map_h = MW_MAP_H;
    cfg.cell_size = 2.0f;
    cfg.grid_w = MW_MAP_W / 2u;
    cfg.grid_h = MW_MAP_H / 2u;
    cfg.max_entities = MW_MAX_ENTITIES;
    cfg.max_instances = MW_MAX_INST;
    cfg.mode = MK_MODE_TACTICAL;

    bytes = mk_required_bytes(&cfg, 0);
    g->arena = (uint8_t *)calloc(1u, bytes);
    if (!g->arena) return 0;
    g->arena_bytes = bytes;
    if (!mk_world_init(&g->world, &cfg, g->arena, bytes, 0)) {
        free(g->arena); g->arena = NULL;
        return 0;
    }
    g->world.cam.aspect = aspect > 0.2f ? aspect : (16.0f / 9.0f);
    reset_world_and_campaign(g, seed);
    return 1;
}

void mw_game_destroy(MwGame *g) {
    if (!g) return;
    free(g->arena);
    memset(g, 0, sizeof(*g));
}

void mw_game_reset(MwGame *g, uint32_t seed) {
    float aspect = g->world.cam.aspect;
    reset_world_and_campaign(g, seed);
    g->world.cam.aspect = aspect > 0.2f ? aspect : (16.0f / 9.0f);
    mk_cam_update(&g->world.cam);
}

void mw_game_toggle_help(MwGame *g) {
    if (!g) return;
    g->show_help = !g->show_help;
    push_sound(g, MW_SND_UI_TICK);
}

void mw_game_close_info(MwGame *g) {
    if (!g) return;
    g->info_open = 0;
    push_sound(g, MW_SND_UI_TICK);
}

static void show_info(MwGame *g, const char *kicker, const char *title, const char *body) {
    g->info_open = 1;
    snprintf(g->info_kicker, sizeof(g->info_kicker), "%s", kicker ? kicker : "INFO");
    snprintf(g->info_title, sizeof(g->info_title), "%s", title ? title : "");
    snprintf(g->info_body, sizeof(g->info_body), "%s", body ? body : "");
    g->move_ix = 0.0f; g->move_iy = 0.0f;
    g->walk_goal_active = 0;
    push_sound(g, MW_SND_UI_CONFIRM);
}

void mw_game_show_dossier(MwGame *g) {
    if (!g) return;
    if (g->info_open) { mw_game_close_info(g); return; }
    show_info(g, "NOTES · VERKH HARBOR", "What You Remember",
              "DRIVE: District Four vote count + winter clinic logs on one glass drive.\n"
              "SKIFF: Kestrel-9 lifts off at 05:00 from the east Sky-Dock.\n\n"
              "CONCORD: Harbor authority (wants the drive burned).\n"
              "VAELOR: Red-scarf rebels (want only the vote file leaked).\n\n"
              "TOMAS: Locked in Cell 2.\n"
              "KESS: Block B warden, keys on her belt.\n"
              "TAREK: Red scarf, heavy rifle.\n"
              "MAREN: Teal clinic coat, med satchel.\n"
              "VOSS: Wide hat behind the west Market awnings.\n"
              "DREN: Pier captain on Kestrel-9's channel.");
}

static void start_encounter(MwGame *g, int enc_id) {
    uint32_t act;
    if (enc_id < 0 || enc_id >= (int)MW_ENC_COUNT || g->enc_cleared[enc_id]) {
        g->phase = MW_PHASE_EXPLORE;
        g->active_encounter = -1;
        return;
    }
    /* Activate only the initial fireteam. Reserves stay hidden until their round. */
    uint32_t spawned = 0u, pending = 0u;
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (g->unit_enc[i] != (uint8_t)enc_id || !(g->world.flags[i] & MK_ENT_ALIVE)) continue;
        if (g->unit_reserve[i] > 0u) {
            g->world.flags[i] &= (uint8_t)~(MK_ENT_ACTIVE | MK_ENT_VISIBLE);
            ++pending;
        } else {
            g->world.team[i] = MK_TEAM_ENEMY;
            g->world.flags[i] |= (MK_ENT_ACTIVE | MK_ENT_VISIBLE);
            ++spawned;
        }
    }
    if (spawned + pending == 0u) {
        g->enc_cleared[enc_id] = 1u;
        g->enc_cleared_count++;
        g->phase = MW_PHASE_EXPLORE;
        g->active_encounter = -1;
        return;
    }
    /* Disable auto-trigger for this encounter so it doesn't re-fire */
    for (uint32_t i = 0u; i < g->interact_count; ++i) {
        if (g->interacts[i].kind == MW_INT_ENCOUNTER && g->interacts[i].param == (uint8_t)enc_id) {
            g->interacts[i].used = 1u;
        }
    }
    g->active_encounter = enc_id;
    g->phase = MW_PHASE_COMBAT;
    g->move_ix = 0.0f; g->move_iy = 0.0f;
    g->walk_goal_active = 0;
    g->ai_q_head = g->ai_q_tail = 0u;
    g->ai_turn_running = 0;
    memset(&g->combat_move, 0, sizeof(g->combat_move));
    memset(&g->explore_vault, 0, sizeof(g->explore_vault));
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = -1; g->goal_ty = -1;
    g->cursor_active = 1;
    g->atk_mode = MW_ATK_SNAP;
    memset(g->unit_stance, 0, sizeof(g->unit_stance));
    g->world.tactical.active = 0u;
    mk_tactical_start(&g->world, g->rng_seed ^ (uint32_t)(enc_id * 7919));
    g->ai_prev_round = g->world.tactical.round_index;

    /* Apply tactical modifiers earned from exploration & story choices (zero teleporting!) */
    if (enc_id == 0) {
        if (g->story.flags & MW_FLAG_BAITED_KESS) {
            g->tide_start_round = 2u;
            if (g->kess_id != UINT32_MAX && (g->world.flags[g->kess_id] & MK_ENT_ALIVE)) {
                g->world.hp[g->kess_id] = fmaxf(12.0f, g->world.hp[g->kess_id] - 10.0f);
            }
        }
        if ((g->story.flags & (MW_FLAG_LEFT_ENGINEER | MW_FLAG_WENT_SOLO)) && g->oran_id != UINT32_MAX) {
            g->world.cold[g->oran_id].ap += 2.0f;
        }
    }
    if (enc_id == 1 && (g->story.flags & MW_FLAG_STEAM_VENTED)) {
        for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
            if (g->unit_enc[i] == 1u && (g->world.flags[i] & MK_ENT_ALIVE)) {
                g->world.hp[i] -= 10.0f;
                if (g->world.hp[i] < 8.0f) g->world.hp[i] = 8.0f;
            }
        }
    }
    act = mk_tactical_active_unit(&g->world);
    if (act != UINT32_MAX) {
        g->cursor_tx = (int32_t)g->world.px[act];
        g->cursor_ty = (int32_t)g->world.py[act];
        g->cam_goal[0] = g->world.px[act];
        g->cam_goal[1] = g->world.py[act];
        g->cam_goal[2] = g->world.pz[act] + 0.5f;
        g->follow_cam_dirty = 1;
    }
    update_entity_tints(g);
    step_world(g, 0.016f);
    g->save_dirty = 1;
    push_sound(g, MW_SND_BREACH);
    if ((g->story.flags & MW_FLAG_DREN_SABOTAGE) && enc_id == 5) {
        for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
            if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_SQUAD) {
                g->world.cold[i].ap += 2.0f;
            }
        }
    }
    if (enc_id == 0) {
        set_log(g, "WARDEN KESS: Kess + 1 guard now; 2 reserves on R3. Defeat Kess for the Cell 2 key!");
    } else if (enc_id == 5) {
        set_log(g, "DREN: aimed leader, rifleman & suppressor. Their scout arrives on R3.");
    } else {
        char msg[160];
        snprintf(msg, sizeof(msg), "CONTACT: %u initial + %u reserve(s). Guards flank and take cover; use BRACE!", spawned, pending);
        set_log(g, msg);
    }
}

static void start_walkout_cine(MwGame *g,
                               uint32_t uid1, float dx1, float dy1,
                               uint32_t uid2, float dx2, float dy2,
                               float dur, const char *title, const char *sub,
                               uint32_t argb, int next_enc) {
    uint32_t focus = (uid1 != UINT32_MAX) ? uid1 : uid2;
    g->cine_walkout_unit = uid1;
    g->cine_walkout_dx = dx1;
    g->cine_walkout_dy = dy1;
    g->cine_walkout_unit2 = uid2;
    g->cine_walkout_dx2 = dx2;
    g->cine_walkout_dy2 = dy2;
    g->cine_walkout_next_enc = next_enc;
    g->cine_mode = MW_CINE_WALKOUT;
    g->cine_t = 0.0f;
    g->cine_dur = dur;
    g->cine_target_scene = -1;
    g->cine_target_enc = -1;
    g->cine_focus_unit = focus;
    g->cine_cam_from[0] = g->world.cam.target[0];
    g->cine_cam_from[1] = g->world.cam.target[1];
    g->cine_cam_from[2] = g->world.cam.target[2];
    if (focus != UINT32_MAX && focus < g->world.entity_count) {
        g->cine_cam_to[0] = g->world.px[focus] + dx1 * 1.6f;
        g->cine_cam_to[1] = g->world.py[focus] + dy1 * 1.6f;
        g->cine_cam_to[2] = g->world.pz[focus] + 0.5f;
    } else {
        g->cine_cam_to[0] = g->world.cam.target[0];
        g->cine_cam_to[1] = g->world.cam.target[1];
        g->cine_cam_to[2] = g->world.cam.target[2];
    }
    g->cine_yaw_from = g->cine_yaw_to = g->world.cam.yaw;
    g->cine_dist_from = g->world.cam.distance;
    g->cine_dist_to = 15.8f;
    snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "%s", title ? title : "");
    snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "%s", sub ? sub : "");
    g->cine_strap_argb = argb;
    g->phase = MW_PHASE_CINE;
    update_entity_tints(g);
}

static void apply_scene_consequences(MwGame *g, MwSceneId sid) {
    uint32_t f = g->story.flags;
    if (sid == MW_SCENE_KESS) {
        if (f & MW_FLAG_BRIBED_KESS) {
            uint32_t kid = g->kess_id;
            g->story.flags |= MW_FLAG_CELL2_KEY;
            if (!g->enc_cleared[0]) {
                g->enc_cleared[0] = 1u;
                g->enc_cleared_count++;
            }
            for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
                if (g->unit_enc[i] == 0u) g->unit_enc[i] = 255u;
            }
            if (kid != UINT32_MAX && kid < g->world.entity_count && (g->world.flags[kid] & MK_ENT_ALIVE)) {
                spawn_popup(g, g->world.px[kid], g->world.py[kid], g->world.pz[kid] + 0.4f, "+ CELL 2 KEY", 0xFFFFDF50u);
                push_sound(g, MW_SND_UI_CONFIRM);
                set_log(g, "Kess tossed you the Cell 2 padlock key and walked east. Return to Cell 2 to free Tomas!");
                start_walkout_cine(g, kid, 1.0f, 0.55f, UINT32_MAX, 0.0f, 0.0f,
                                   1.65f, "WARDEN KESS", "Drops the Cell 2 key and heads east", 0xFFF2C15Au, -1);
                return;
            }
            g->phase = MW_PHASE_EXPLORE;
        } else if (f & MW_FLAG_BAITED_KESS) {
            /* Confronting / challenging Kess starts combat right where she stands! */
            g->pending_enc_after_scene = 0;
        } else {
            /* SLIP PAST: Kess stays visibly on post; convert her interactable to manual [A] Fight Kess */
            for (uint32_t i = 0u; i < g->interact_count; ++i) {
                if (g->interacts[i].kind == MW_INT_SCENE && g->interacts[i].param == MW_SCENE_KESS) {
                    g->interacts[i].kind = MW_INT_ENCOUNTER;
                    g->interacts[i].param = 0u;
                    g->interacts[i].auto_trigger = 0u;
                    g->interacts[i].used = 0u;
                    snprintf(g->interacts[i].label, sizeof(g->interacts[i].label), "FIGHT KESS");
                    break;
                }
            }
            g->bark_cooldown = 3.5f;
            set_log(g, "Slipped past Kess. She remains on post — Tomas's Cell 2 key is still on her belt.");
            g->phase = MW_PHASE_EXPLORE;
        }
    } else if (sid == MW_SCENE_BREACH) {
        /* Tarek & Maren are already physically present; recruit chosen ally and walk out the other(s) north! */
        mw_world_setup_lights(&g->world, 1, (f & MW_FLAG_SHARD_PURGED) ? 1 : 0, (f & MW_FLAG_STEAM_VENTED) ? 1 : 0);
        if (f & MW_FLAG_ALLY_TAREK) {
            uint32_t leave_m = g->maren_id;
            if (g->tarek_id != UINT32_MAX && g->tarek_id < g->world.entity_count) {
                g->world.team[g->tarek_id] = MK_TEAM_SQUAD;
                g->world.flags[g->tarek_id] |= MK_ENT_HAS_VISION;
                g->world.cold[g->tarek_id].max_hp = 52.0f + (float)g->max_hp_bonus;
                g->world.hp[g->tarek_id] = g->world.cold[g->tarek_id].max_hp;
                g->world.cold[g->tarek_id].damage = 22.0f + (float)g->dmg_bonus;
                g->unit_role[g->tarek_id] = 0u;
            }
            g->maren_id = UINT32_MAX;
            set_log(g, "Tarek joined your squad! Maren heads north through the Foundry breach.");
            if (leave_m != UINT32_MAX && leave_m < g->world.entity_count && (g->world.flags[leave_m] & MK_ENT_ALIVE)) {
                start_walkout_cine(g, leave_m, -0.25f, 1.0f, UINT32_MAX, 0.0f, 0.0f,
                                   1.15f, "MAREN HEADS NORTH", "Slips into the Foundry alone", 0xFF72D8F2u, -1);
                return;
            }
        } else if (f & MW_FLAG_ALLY_MAREN) {
            uint32_t leave_t = g->tarek_id;
            if (g->maren_id != UINT32_MAX && g->maren_id < g->world.entity_count) {
                g->world.team[g->maren_id] = MK_TEAM_SQUAD;
                g->world.flags[g->maren_id] |= MK_ENT_HAS_VISION;
                g->world.cold[g->maren_id].max_hp = 40.0f + (float)g->max_hp_bonus;
                g->world.hp[g->maren_id] = g->world.cold[g->maren_id].max_hp;
                g->world.cold[g->maren_id].damage = 13.0f + (float)g->dmg_bonus;
                g->unit_role[g->maren_id] = 0u;
            }
            g->tarek_id = UINT32_MAX;
            set_log(g, "Maren joined your squad! Tarek shoulders north into the Foundry.");
            if (leave_t != UINT32_MAX && leave_t < g->world.entity_count && (g->world.flags[leave_t] & MK_ENT_ALIVE)) {
                start_walkout_cine(g, leave_t, 0.25f, 1.0f, UINT32_MAX, 0.0f, 0.0f,
                                   1.15f, "TAREK HEADS NORTH", "Breaks off into the Rust Foundry", 0xFFE05260u, -1);
                return;
            }
        } else if (f & MW_FLAG_WENT_SOLO) {
            uint32_t leave_t = g->tarek_id;
            uint32_t leave_m = g->maren_id;
            uint8_t target_enc = g->enc_cleared[0] ? 1u : 0u;
            g->tarek_id = UINT32_MAX;
            g->maren_id = UINT32_MAX;
            /* Remove 1 patrol guard ahead as promised */
            for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
                if (g->unit_enc[i] == target_enc && i != g->kess_id && i != g->bram_id &&
                    (g->world.flags[i] & MK_ENT_ALIVE)) {
                    g->world.flags[i] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
                    break;
                }
            }
            set_log(g, "Going solo (+2 opening AP). Tarek and Maren head north on separate tracks.");
            if ((leave_t != UINT32_MAX && leave_t < g->world.entity_count) ||
                (leave_m != UINT32_MAX && leave_m < g->world.entity_count)) {
                start_walkout_cine(g, leave_t, 0.15f, 1.0f, leave_m, -0.15f, 1.0f,
                                   1.15f, "GOING SOLO", "Tarek and Maren head north without you", 0xFF88D8FFu, -1);
                return;
            }
        }
    } else if (sid == MW_SCENE_BRAM) {
        if ((f & MW_FLAG_BRAM_BLUFFED) || (f & MW_FLAG_BRAM_PAID)) {
            if (f & MW_FLAG_BRAM_BLUFFED) {
                g->world.hp[g->oran_id] -= 3.0f;
                if (g->world.hp[g->oran_id] < 10.0f) g->world.hp[g->oran_id] = 10.0f;
                push_sound(g, MW_SND_SHIFT);
            }
            /* Skip Foundry combat peacefully! */
            g->enc_cleared[1] = 1u;
            g->enc_cleared_count++;
            set_log(g, "Bram lets you pass. Explore the Foundry or head east to the Archive Vault.");
            g->phase = MW_PHASE_EXPLORE;
        } else {
            g->salvage += 1u;
            g->pending_enc_after_scene = 1;
        }
    } else if (sid == MW_SCENE_MARKET) {
        if (f & MW_FLAG_MARKET_EXPOSE) {
            g->salvage += 1u;
            for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
                if (g->unit_enc[i] == 2u && (g->world.flags[i] & MK_ENT_ALIVE)) {
                    g->world.flags[i] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
                    break;
                }
            }
        }
        g->pending_enc_after_scene = 2;
    } else if (sid == MW_SCENE_SHARD) {
        mw_world_setup_lights(&g->world, 1, (f & MW_FLAG_SHARD_PURGED) ? 1 : 0, (f & MW_FLAG_STEAM_VENTED) ? 1 : 0);
        if ((f & MW_FLAG_SHARD_PURGED) || (f & MW_FLAG_SHARD_ESCORT)) {
            /* Weakens Sky-Dock finale by 1 elite guard */
            for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
                if (g->unit_enc[i] == 5u && i != g->dren_id && (g->world.flags[i] & MK_ENT_ALIVE)) {
                    g->world.flags[i] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
                    break;
                }
            }
        }
        if ((f & MW_FLAG_MAREN_LEFT) && g->maren_id != UINT32_MAX) {
            uint32_t wid = g->maren_id;
            g->maren_id = UINT32_MAX;
            start_walkout_cine(g, wid, -1.0f, -0.35f, UINT32_MAX, 0.0f, 0.0f,
                               1.05f, "MAREN WALKS OUT", "Leaves your squad in protest", 0xFFE0525Cu, -1);
            return;
        }
        if ((f & MW_FLAG_TAREK_LEFT) && g->tarek_id != UINT32_MAX) {
            uint32_t wid = g->tarek_id;
            g->tarek_id = UINT32_MAX;
            start_walkout_cine(g, wid, -1.0f, 0.35f, UINT32_MAX, 0.0f, 0.0f,
                               1.05f, "TAREK WALKS OUT", "Breaks ranks into the Vault shadows", 0xFFE0525Cu, -1);
            return;
        }
        g->phase = MW_PHASE_EXPLORE;
    } else if (sid == MW_SCENE_DREN) {
        if ((f & MW_FLAG_DREN_MERCY) && g->dren_id != UINT32_MAX) {
            heal_squad(g, 18.0f);
            g->world.cold[g->dren_id].max_hp += 12.0f;
            g->world.hp[g->dren_id] += 12.0f;
        } else if (f & MW_FLAG_DREN_EXPOSE) {
            if (g->dren_id != UINT32_MAX) {
                g->world.hp[g->dren_id] = fmaxf(20.0f, g->world.hp[g->dren_id] - 18.0f);
            }
            for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
                if (g->unit_enc[i] == 5u && i != g->dren_id && (g->world.flags[i] & MK_ENT_ALIVE)) {
                    g->world.cold[i].damage += 2.0f;
                }
            }
        } else if (f & MW_FLAG_DREN_SABOTAGE) {
            for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
                if (g->unit_enc[i] == 5u && g->unit_reserve[i] > 0u) g->unit_reserve[i] = 2u;
            }
        }
        set_log(g, "Dren's radio call is over. The Sky-Dock launch lock is now exposed.");
    } else if (sid == MW_SCENE_FINALE) {
        g->outcome = MW_OUTCOME_EXTRACTED;
        g->phase = MW_PHASE_ENDED;
        return;
    }
    update_entity_tints(g);
    step_world(g, 0.016f);
    if (g->pending_enc_after_scene >= 0) {
        int e = g->pending_enc_after_scene;
        g->pending_enc_after_scene = -1;
        start_encounter(g, e);
    } else {
        g->phase = MW_PHASE_EXPLORE;
        g->save_dirty = 1;
    }
}

/* ---- v0.7 Guard Vision Cones & Cinematic Director ---- */
static float smoothstep01(float t) {
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static int guard_vision_spec(const MwGame *g, uint32_t uid, float *out_range, float *out_half_fov) {
    uint8_t enc;
    if (!g || uid >= g->world.entity_count || uid >= MW_MAX_ENTITIES) return 0;
    if (!(g->world.flags[uid] & MK_ENT_ALIVE)) return 0;
    if (g->world.team[uid] != MK_TEAM_NEUTRAL) return 0;
    enc = g->unit_enc[uid];
    if (enc >= MW_ENC_COUNT || g->enc_cleared[enc] || g->unit_reserve[uid] > 0u) return 0;
    if (enc == 5u && !(g->story.scenes_done_mask & (1u << MW_SCENE_DREN))) return 0;
    if (uid == g->kess_id) {
        *out_range = 7.2f; *out_half_fov = 0.56f; return 1;
    }
    if (uid == g->bram_id) {
        *out_range = 7.2f; *out_half_fov = 0.59f; return 1;
    }
    if (uid == g->dren_id) {
        *out_range = 8.4f; *out_half_fov = 0.66f; return 1;
    }
    if (enc >= 1u) {
        *out_range = 6.6f; *out_half_fov = 0.55f; return 1;
    }
    *out_range = 5.8f; *out_half_fov = 0.50f;
    return 1;
}

int mw_game_point_in_guard_cone(const MwGame *g, uint32_t gid, float wx, float wy) {
    float range = 0.0f, half_fov = 0.0f;
    float gx, gy, gz, dx, dy, d, ang, da;
    if (!guard_vision_spec(g, gid, &range, &half_fov)) return 0;
    gx = g->world.px[gid]; gy = g->world.py[gid]; gz = g->world.pz[gid];
    dx = wx - gx; dy = wy - gy;
    d = sqrtf(dx * dx + dy * dy);
    if (d > range) return 0;
    if (d < 0.75f) return 1;
    ang = atan2f(dy, dx);
    da = fabsf(wrap_angle_f(ang - g->world.yaw[gid]));
    if (da > half_fov) return 0;
    return mk_has_los_3d(&g->world, gx, gy, gz, wx, wy, mk_sample_ground_z(&g->world, wx, wy));
}

static uint32_t find_speaker_for_scene(const MwGame *g, MwSceneId sid) {
    if (sid == MW_SCENE_KESS)  return g->kess_id;
    if (sid == MW_SCENE_BRAM)  return g->bram_id;
    if (sid == MW_SCENE_SHARD) return g->shard_id;
    if (sid == MW_SCENE_MARKET) {
        for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
            if (g->unit_enc[i] == 2u && (g->world.flags[i] & MK_ENT_ALIVE)) return i;
        }
    }
    return UINT32_MAX;
}

static void start_cine_opening(MwGame *g) {
    g->opening_cine_done = 1;
    g->cine_mode = MW_CINE_OPENING;
    g->cine_t = 0.0f;
    g->cine_dur = 5.4f;
    g->cine_target_scene = -1;
    g->cine_target_enc = -1;
    g->cine_focus_unit = g->kess_id;
    g->cine_walkout_unit = UINT32_MAX;
    g->cine_walkout_unit2 = UINT32_MAX;
    g->cine_walkout_next_enc = -1;
    if (g->kess_id != UINT32_MAX && g->kess_id < g->world.entity_count) {
        g->world.flags[g->kess_id] |= MK_ENT_HAS_VISION;
    }
    if (g->tarek_id != UINT32_MAX && g->tarek_id < g->world.entity_count) {
        g->world.flags[g->tarek_id] |= MK_ENT_HAS_VISION;
    }
    g->move_ix = 0.0f; g->move_iy = 0.0f;
    g->walk_goal_active = 0; g->walk_path_len = 0u; g->walk_path_idx = 0u;
    reset_camera_to_oran(g);
    snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "DETENTION BLOCK B");
    snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "Escape Verkh Harbor before dawn");
    g->cine_strap_argb = 0xFF5EE8C2u;
    g->phase = MW_PHASE_CINE;
    push_sound(g, MW_SND_UI_CONFIRM);
}

static void start_cine_scene(MwGame *g, MwSceneId sid, uint32_t speaker_uid, float fx, float fy) {
    const char *st = "", *ss = "";
    uint32_t col = 0xFF5EE8C2u;
    mw_story_scene_strap(sid, &st, &ss, &col);
    g->cine_mode = MW_CINE_SCENE;
    g->cine_t = 0.0f;
    g->cine_dur = (sid == MW_SCENE_BREACH) ? 1.35f : 1.15f;
    g->cine_target_scene = (int)sid;
    g->cine_target_enc = -1;
    g->cine_focus_unit = speaker_uid;
    g->cine_walkout_unit = UINT32_MAX;
    g->cine_walkout_unit2 = UINT32_MAX;
    g->cine_walkout_next_enc = -1;
    g->cine_breach_fired = 0;
    g->alert_active = 0.0f; g->alert_inter_idx = -1;
    memset(g->unit_alert, 0, sizeof(g->unit_alert));
    g->move_ix = 0.0f; g->move_iy = 0.0f;
    g->walk_goal_active = 0; g->walk_path_len = 0u; g->walk_path_idx = 0u;

    g->cine_cam_from[0] = g->world.cam.target[0];
    g->cine_cam_from[1] = g->world.cam.target[1];
    g->cine_cam_from[2] = g->world.cam.target[2];
    if (g->oran_id != UINT32_MAX) {
        g->cine_cam_to[0] = 0.45f * g->world.px[g->oran_id] + 0.55f * fx;
        g->cine_cam_to[1] = 0.45f * g->world.py[g->oran_id] + 0.55f * fy;
        g->world.yaw[g->oran_id] = atan2f(fy - g->world.py[g->oran_id], fx - g->world.px[g->oran_id]);
        if (speaker_uid != UINT32_MAX && speaker_uid < g->world.entity_count &&
            (g->world.flags[speaker_uid] & MK_ENT_ALIVE)) {
            g->world.yaw[speaker_uid] = atan2f(g->world.py[g->oran_id] - g->world.py[speaker_uid],
                                               g->world.px[g->oran_id] - g->world.px[speaker_uid]);
        }
    } else {
        g->cine_cam_to[0] = fx; g->cine_cam_to[1] = fy;
    }
    g->cine_cam_to[2] = mk_sample_ground_z(&g->world, fx, fy) + 0.45f;
    g->cine_yaw_from = g->world.cam.yaw;
    g->cine_yaw_to = g->world.cam.yaw;
    g->cine_dist_from = g->world.cam.distance;
    g->cine_dist_to = 14.2f;
    snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "%s", st);
    snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "%s", ss);
    g->cine_strap_argb = col;
    g->phase = MW_PHASE_CINE;
    push_sound(g, sid == MW_SCENE_BREACH ? MW_SND_UI_CONFIRM : MW_SND_UI_TICK);
}

static void start_cine_combat(MwGame *g, int enc_id, uint32_t spotter_uid, float fx, float fy) {
    g->cine_mode = MW_CINE_COMBAT;
    g->cine_t = 0.0f;
    g->cine_dur = 1.00f;
    g->cine_target_scene = -1;
    g->cine_target_enc = enc_id;
    g->cine_focus_unit = spotter_uid;
    g->cine_walkout_unit = UINT32_MAX;
    g->cine_walkout_unit2 = UINT32_MAX;
    g->cine_walkout_next_enc = -1;
    g->alert_active = 0.0f; g->alert_inter_idx = -1;
    memset(g->unit_alert, 0, sizeof(g->unit_alert));
    g->move_ix = 0.0f; g->move_iy = 0.0f;
    g->walk_goal_active = 0; g->walk_path_len = 0u; g->walk_path_idx = 0u;

    g->cine_cam_from[0] = g->world.cam.target[0];
    g->cine_cam_from[1] = g->world.cam.target[1];
    g->cine_cam_from[2] = g->world.cam.target[2];
    g->cine_cam_to[0] = fx; g->cine_cam_to[1] = fy;
    g->cine_cam_to[2] = mk_sample_ground_z(&g->world, fx, fy) + 0.5f;
    g->cine_yaw_from = g->cine_yaw_to = g->world.cam.yaw;
    g->cine_dist_from = g->world.cam.distance;
    g->cine_dist_to = 15.8f;
    if (enc_id == 5) {
        snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "CAPTAIN DREN");
        snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "Sky-Dock Commander · Blocks the Extraction Skiff");
    } else if (enc_id == 4) {
        snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "CARGO YARD AMBUSH");
        snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "Spotted! Sniper holding the crane deck");
    } else if (enc_id == 3) {
        snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "ARCHIVE WARDENS");
        snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "Security alert; rifles raised");
    } else {
        snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "CONTACT!");
        snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "Hostile squad engaged");
    }
    g->cine_strap_argb = 0xFFFF5A5Au;
    g->phase = MW_PHASE_CINE;
    spawn_popup(g, fx, fy, mk_sample_ground_z(&g->world, fx, fy), "SPOTTED!", 0xFFFF5858u);
    push_sound(g, MW_SND_BREACH);
}

static void finish_cine(MwGame *g) {
    MwCineMode m = g->cine_mode;
    int tscene = g->cine_target_scene;
    int tenc = g->cine_target_enc;
    uint32_t wid = g->cine_walkout_unit;
    uint32_t wid2 = g->cine_walkout_unit2;
    int next_enc = g->cine_walkout_next_enc;
    g->cine_mode = MW_CINE_NONE;
    g->cine_t = 0.0f; g->cine_dur = 0.0f;
    g->cine_target_scene = -1; g->cine_target_enc = -1;
    g->cine_focus_unit = UINT32_MAX;
    g->cine_walkout_unit = UINT32_MAX;
    g->cine_walkout_unit2 = UINT32_MAX;
    g->cine_walkout_next_enc = -1;
    g->cine_strap_title[0] = '\0'; g->cine_strap_sub[0] = '\0';

    if (m == MW_CINE_OPENING) {
        if (g->kess_id != UINT32_MAX && g->kess_id < g->world.entity_count) {
            g->world.flags[g->kess_id] &= (uint8_t)~MK_ENT_HAS_VISION;
        }
        if (g->tarek_id != UINT32_MAX && g->tarek_id < g->world.entity_count) {
            g->world.flags[g->tarek_id] &= (uint8_t)~MK_ENT_HAS_VISION;
        }
        g->phase = MW_PHASE_EXPLORE;
        reset_camera_to_oran(g);
        g->save_dirty = 1;
        set_log(g, "Cell 1 is locked. Check the loose drain grate inside your cell.");
    } else if (m == MW_CINE_SCENE && tscene >= 0 && tscene < (int)MW_SCENE_COUNT) {
        mw_story_begin_scene(&g->story, (MwSceneId)tscene);
        g->phase = MW_PHASE_STORY;
        g->dlg_cursor = 0u;
    } else if (m == MW_CINE_COMBAT && tenc >= 0) {
        start_encounter(g, tenc);
    } else if (m == MW_CINE_WALKOUT) {
        if (wid != UINT32_MAX && wid < g->world.entity_count) {
            g->world.flags[wid] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
        }
        if (wid2 != UINT32_MAX && wid2 < g->world.entity_count) {
            g->world.flags[wid2] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
        }
        update_entity_tints(g);
        if (next_enc >= 0) {
            start_encounter(g, next_enc);
            return;
        }
        g->phase = MW_PHASE_EXPLORE;
        if (g->oran_id != UINT32_MAX) {
            g->cam_goal[0] = g->world.px[g->oran_id];
            g->cam_goal[1] = g->world.py[g->oran_id];
            g->cam_goal[2] = g->world.pz[g->oran_id] + 0.5f;
            g->follow_cam_dirty = 1;
        }
        g->save_dirty = 1;
    } else {
        g->phase = MW_PHASE_EXPLORE;
    }
}

void mw_game_skip_cine(MwGame *g) {
    if (!g || g->phase != MW_PHASE_CINE) return;
    if (g->cine_mode == MW_CINE_SCENE && g->cine_target_scene >= 0) {
        g->world.cam.target[0] = g->cine_cam_to[0];
        g->world.cam.target[1] = g->cine_cam_to[1];
        g->world.cam.target[2] = g->cine_cam_to[2];
        g->world.cam.distance = g->cine_dist_to;
        mk_cam_update(&g->world.cam);
    }
    push_sound(g, MW_SND_UI_TICK);
    finish_cine(g);
}

static void update_cine(MwGame *g, float dt) {
    g->cine_t += dt;
    if (g->cine_mode == MW_CINE_OPENING) {
        float t = g->cine_t;
        float tx = 3.5f, ty = 5.5f, dist = 18.5f, yaw = -1.10f;
        if (t < 0.85f) {
            tx = 3.5f; ty = 5.5f; dist = 15.5f; yaw = -1.10f;
            snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "DETENTION BLOCK B");
            snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "Cell 1 and Cell 2 are locked. Kess took your coat.");
            g->cine_strap_argb = 0xFF5EE8C2u;
        } else if (t < 2.65f) {
            float k = smoothstep01((t - 0.85f) / 0.85f);
            tx = 3.5f + (17.5f - 3.5f) * k;
            ty = 5.5f + (10.5f - 5.5f) * k;
            dist = 15.5f + (16.8f - 15.5f) * k;
            yaw = -1.10f;
            snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "WARDEN KESS · JAILER");
            snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "She wears the Cell 2 key and sells to the highest bidder.");
            g->cine_strap_argb = 0xFFF2C15Au;
        } else if (t < 4.45f) {
            float k = smoothstep01((t - 2.65f) / 0.70f);
            tx = 17.5f + (12.5f - 17.5f) * k;
            ty = 10.5f + (23.5f - 10.5f) * k;
            dist = 16.8f + (17.5f - 16.8f) * k;
            yaw = -1.10f;
            snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "NORTH BREACH");
            snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "Two strangers wait in the blown archway. Press [A] to speak.");
            g->cine_strap_argb = 0xFFFF6858u;
        } else {
            float k = smoothstep01((t - 4.45f) / 0.95f);
            tx = 12.5f + (3.5f - 12.5f) * k;
            ty = 23.5f + (5.5f - 23.5f) * k;
            dist = 17.5f + (18.5f - 17.5f) * k;
            yaw = -1.10f;
            snprintf(g->cine_strap_title, sizeof(g->cine_strap_title), "ORAN · CELL 1");
            snprintf(g->cine_strap_sub, sizeof(g->cine_strap_sub), "Grab your drive from the drain grate to trip the bars.");
            g->cine_strap_argb = 0xFF5EE8C2u;
        }
        g->world.cam.target[0] = tx;
        g->world.cam.target[1] = ty;
        g->world.cam.target[2] = 0.5f;
        g->world.cam.distance = dist;
        g->world.cam.yaw = yaw;
    } else if (g->cine_mode == MW_CINE_SCENE || g->cine_mode == MW_CINE_COMBAT) {
        float k = smoothstep01(g->cine_t / (g->cine_dur > 0.05f ? g->cine_dur : 1.0f));
        g->world.cam.target[0] = g->cine_cam_from[0] + (g->cine_cam_to[0] - g->cine_cam_from[0]) * k;
        g->world.cam.target[1] = g->cine_cam_from[1] + (g->cine_cam_to[1] - g->cine_cam_from[1]) * k;
        g->world.cam.target[2] = g->cine_cam_from[2] + (g->cine_cam_to[2] - g->cine_cam_from[2]) * k;
        g->world.cam.distance  = g->cine_dist_from + (g->cine_dist_to - g->cine_dist_from) * k;
        if (g->cine_mode == MW_CINE_SCENE && g->cine_target_scene == (int)MW_SCENE_BREACH && !g->cine_breach_fired) {
            g->cine_breach_fired = 1;
            if (g->tarek_id != UINT32_MAX && g->oran_id != UINT32_MAX) {
                g->world.yaw[g->tarek_id] = atan2f(g->world.py[g->oran_id] - g->world.py[g->tarek_id],
                                                   g->world.px[g->oran_id] - g->world.px[g->tarek_id]);
            }
            if (g->maren_id != UINT32_MAX && g->oran_id != UINT32_MAX) {
                g->world.yaw[g->maren_id] = atan2f(g->world.py[g->oran_id] - g->world.py[g->maren_id],
                                                   g->world.px[g->oran_id] - g->world.px[g->maren_id]);
            }
        }
    } else if (g->cine_mode == MW_CINE_WALKOUT) {
        uint32_t wids[2] = { g->cine_walkout_unit, g->cine_walkout_unit2 };
        float dxs[2] = { g->cine_walkout_dx, g->cine_walkout_dx2 };
        float dys[2] = { g->cine_walkout_dy, g->cine_walkout_dy2 };
        float k = smoothstep01(g->cine_t / (g->cine_dur > 0.05f ? g->cine_dur : 1.0f));
        g->world.cam.target[0] = g->cine_cam_from[0] + (g->cine_cam_to[0] - g->cine_cam_from[0]) * k;
        g->world.cam.target[1] = g->cine_cam_from[1] + (g->cine_cam_to[1] - g->cine_cam_from[1]) * k;
        g->world.cam.target[2] = g->cine_cam_from[2] + (g->cine_cam_to[2] - g->cine_cam_from[2]) * k;
        g->world.cam.distance  = g->cine_dist_from + (g->cine_dist_to - g->cine_dist_from) * k;
        for (int wi = 0; wi < 2; ++wi) {
            uint32_t wid = wids[wi];
            if (wid != UINT32_MAX && wid < g->world.entity_count) {
                float mag = sqrtf(dxs[wi] * dxs[wi] + dys[wi] * dys[wi]);
                float vx = (mag > 1e-4f) ? (dxs[wi] / mag) : 0.0f;
                float vy = (mag > 1e-4f) ? (dys[wi] / mag) : 0.0f;
                g->world.px[wid] += vx * 4.2f * dt;
                g->world.py[wid] += vy * 4.2f * dt;
                g->world.pz[wid] = mk_sample_ground_z(&g->world, g->world.px[wid], g->world.py[wid]);
                g->world.yaw[wid] = atan2f(vy, vx);
            }
        }
    }
    if (g->cine_t >= g->cine_dur) {
        finish_cine(g);
    }
}

void mw_game_skip_prelude(MwGame *g) {
    if (!g || g->phase != MW_PHASE_STORY || g->story.active_scene != MW_SCENE_PROLOGUE) return;
    mw_story_skip_prologue(&g->story);
    start_cine_opening(g);
}

int mw_game_advance_story(MwGame *g) {
    uint32_t finished_scene;
    if (!g) return 0;
    if (g->info_open) { mw_game_close_info(g); return 1; }
    if (g->phase == MW_PHASE_CINE) { mw_game_skip_cine(g); return 1; }
    if (g->phase != MW_PHASE_STORY) return 0;
    finished_scene = g->story.active_scene;
    if (!mw_story_advance(&g->story)) return 0;
    push_sound(g, MW_SND_UI_TICK);
    g->dlg_cursor = 0u;
    if (!g->story.scene_active) {
        if (finished_scene == MW_SCENE_PROLOGUE) {
            start_cine_opening(g);
        } else {
            apply_scene_consequences(g, (MwSceneId)finished_scene);
        }
    }
    return 1;
}

int mw_game_choose_dialogue(MwGame *g, uint32_t choice_idx) {
    char extra[64];
    if (!g) return 0;
    if (g->info_open) { mw_game_close_info(g); return 1; }
    if (g->phase != MW_PHASE_STORY) return 0;
    if (!mw_story_choose(&g->story, choice_idx, extra, sizeof(extra))) return 0;
    push_sound(g, MW_SND_UI_CONFIRM);
    g->dlg_cursor = 0u;
    return 1;
}

void mw_game_dlg_move(MwGame *g, int32_t dir) {
    if (!g || g->phase != MW_PHASE_STORY) return;
    if (g->story.showing_outcome) return;
    if (dir > 0) g->dlg_cursor = (g->dlg_cursor + 1u) % 3u;
    else if (dir < 0) g->dlg_cursor = (g->dlg_cursor + 2u) % 3u;
    push_sound(g, MW_SND_UI_TICK);
}

void mw_game_set_move_input(MwGame *g, float mx, float my) {
    if (!g) return;
    g->move_ix = clampf(mx, -1.0f, 1.0f);
    g->move_iy = clampf(my, -1.0f, 1.0f);
    if (fabsf(g->move_ix) > 0.08f || fabsf(g->move_iy) > 0.08f) {
        g->walk_goal_active = 0;
    }
}

static int circle_walkable(const MK_World *w, float wx, float wy, float rad) {
    static const float sx[4] = { -1.0f, 1.0f, -1.0f, 1.0f };
    static const float sy[4] = { -1.0f, -1.0f, 1.0f, 1.0f };
    for (int i = 0; i < 4; ++i) {
        int32_t tx = (int32_t)floorf(wx + sx[i] * rad);
        int32_t ty = (int32_t)floorf(wy + sy[i] * rad);
        if (!(mk_get_tile(w, tx, ty) & MK_TILE_WALKABLE)) return 0;
    }
    return 1;
}

static void heal_squad(MwGame *g, float amount) {
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_SQUAD) {
            float mhp = g->world.cold[i].max_hp;
            g->world.hp[i] += amount;
            if (g->world.hp[i] > mhp) g->world.hp[i] = mhp;
        }
    }
}

static int trigger_interact(MwGame *g, uint32_t idx) {
    MwInteract *it;
    if (idx >= g->interact_count) return 0;
    it = &g->interacts[idx];
    if (it->used && it->kind != MW_INT_LORE && it->kind != MW_INT_VOSS &&
        it->kind != MW_INT_PIP && it->kind != MW_INT_CELLMATE && it->kind != MW_INT_SKIFF) {
        return 0;
    }
    switch ((MwInteractKind)it->kind) {
        case MW_INT_LORE: {
            const MwLoreEntry *le = mw_story_get_lore(it->param);
            if (!le) return 0;
            uint32_t bit = 1u << it->param;
            int fresh = (g->story.lore_read_mask & bit) == 0u;
            g->story.lore_read_mask |= bit;
            if (fresh) {
                uint32_t lc = mw_story_lore_count(&g->story);
                spawn_popup(g, it->wx, it->wy, mk_sample_ground_z(&g->world, it->wx, it->wy) + 1.0f,
                            "+4% INTEL!", 0xFF68E8FFu);
                push_sound(g, MW_SND_UI_CONFIRM);
                if (lc == 3u) {
                    g->salvage += 1u;
                    spawn_popup(g, g->world.px[g->oran_id], g->world.py[g->oran_id],
                                g->world.pz[g->oran_id] + 1.2f, "+1 SALVAGE", 0xFFFFD870u);
                    set_log(g, "Intel milestone (3/6 logs): +1 Salvage Cell! Squad accuracy +12%.");
                } else {
                    char msg[160];
                    snprintf(msg, sizeof(msg), "Log decrypted (%u/6): Squad accuracy +%u%% against all targets.",
                             lc, lc * 4u);
                    set_log(g, msg);
                }
            }
            show_info(g, le->kicker, le->title, le->body);
            g->save_dirty = 1;
            return 1;
        }
        case MW_INT_SCENE:
            if (it->param == MW_SCENE_DREN && !(g->story.scenes_done_mask & (1u << MW_SCENE_SHARD))) {
                show_info(g, "ENCRYPTED RADIO · CARGO YARDS", "Solis Is Jamming Dren's Channel",
                          "Decide the Archon Shard's fate in the Archive Vault first. Its routing codes will unscramble "
                          "Captain Dren's private channel and reveal why he refuses to abandon the pier.");
                return 1;
            }
            it->used = 1u;
            start_cine_scene(g, (MwSceneId)it->param, find_speaker_for_scene(g, (MwSceneId)it->param), it->wx, it->wy);
            return 1;
        case MW_INT_ENCOUNTER:
            if (it->param == 5u && !(g->story.scenes_done_mask & (1u << MW_SCENE_DREN))) {
                show_info(g, "SKY-DOCK LOCK", "Answer Dren's Radio First",
                          "Dren's private channel is coming through the Cargo Yards relay. Follow the objective to "
                          "the DREN RADIO marker and hear his terms before assaulting the pier.");
                return 1;
            }
            it->used = 1u;
            start_cine_combat(g, (int)it->param, UINT32_MAX, it->wx, it->wy);
            return 1;
        case MW_INT_CELL_GATE:
            it->used = 1u;
            g->story.flags |= MW_FLAG_CELL_UNLOCKED;
            open_oran_cell_gate(g);
            if (g->oran_id != UINT32_MAX && g->oran_id < g->world.entity_count) {
                g->world.mesh_id[g->oran_id] = MK_MESH_RANGER;
                mk_anim_trigger(&g->world, g->oran_id, MK_ANIM_HEAL_USE, 0.52f);
            }
            spawn_vfx_ring(g, 6.5f, 5.5f, 0.2f, 0xFF68E8FFu);
            spawn_popup(g, it->wx, it->wy, mk_sample_ground_z(&g->world, it->wx, it->wy) + 1.0f,
                        "CELL UNLOCKED", 0xFF68E8FFu);
            push_sound(g, MW_SND_SHIFT);
            show_info(g, "CELL 1 · DRAIN STASH", "Drive & Pistol Recovered",
                      "You pull the District Four glass drive and your short pistol from the dry drain pipe.\n\n"
                      "Inside the damp breaker box, the mag-latch clicks dead. Your gate slides open. "
                      "Tomas's padlock across the rail is still shut.");
            set_log(g, "Cell 1 unlocked! Check on Tomas, meet the Breach crew north, or face Kess.");
            g->save_dirty = 1;
            return 1;
        case MW_INT_MEDCACHE:
            it->used = 1u;
            if (g->oran_id != UINT32_MAX) mk_anim_trigger(&g->world, g->oran_id, MK_ANIM_HEAL_USE, 0.50f);
            heal_squad(g, 26.0f);
            spawn_popup(g, it->wx, it->wy, mk_sample_ground_z(&g->world, it->wx, it->wy), "+26 HP SQUAD", 0xFF68F088u);
            push_sound(g, MW_SND_HEAL);
            set_log(g, "Med-kit opened. Squad recovered +26 HP.");
            g->save_dirty = 1;
            return 1;
        case MW_INT_SALVAGE:
            it->used = 1u;
            if (g->oran_id != UINT32_MAX) mk_anim_trigger(&g->world, g->oran_id, MK_ANIM_HEAL_USE, 0.48f);
            g->salvage += 1u;
            spawn_popup(g, it->wx, it->wy, mk_sample_ground_z(&g->world, it->wx, it->wy), "+1 SALVAGE", 0xFFFFD870u);
            push_sound(g, MW_SND_UI_CONFIRM);
            set_log(g, "Picked up a battery cell. Voss behind the west Market awnings pays for these.");
            g->save_dirty = 1;
            return 1;
        case MW_INT_VALVE:
            it->used = 1u;
            if (g->oran_id != UINT32_MAX) mk_anim_trigger(&g->world, g->oran_id, MK_ANIM_HEAL_USE, 0.55f);
            g->story.flags |= MW_FLAG_STEAM_VENTED;
            mw_world_setup_lights(&g->world, (g->story.scenes_done_mask & (1u << MW_SCENE_BREACH)) ? 1 : 0,
                                  (g->story.flags & MW_FLAG_SHARD_PURGED) ? 1 : 0, 1);
            spawn_vfx_ring(g, it->wx, it->wy, 0.25f, 0xFFFFD8C0u);
            push_sound(g, MW_SND_TIDE);
            show_info(g, "RUST FOUNDRY · STEAM LINE", "Valves Cracked Open",
                      "Hot steam pours over the smelter grates. If a fight starts with Bram's crew, "
                      "every Foundry guard starts at -10 HP.");
            g->save_dirty = 1;
            return 1;
        case MW_INT_OVERRIDE:
            it->used = 1u;
            if (g->oran_id != UINT32_MAX) mk_anim_trigger(&g->world, g->oran_id, MK_ANIM_HEAL_USE, 0.55f);
            g->story.flags |= MW_FLAG_VAULT_OVERRIDE;
            for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
                if (g->unit_enc[i] == 3u && (g->world.flags[i] & MK_ENT_ALIVE)) {
                    g->world.flags[i] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
                    break;
                }
            }
            push_sound(g, MW_SND_SHIFT);
            show_info(g, "ARCHIVE VAULT", "Breaker Pulled",
                      "One of the Vault guards drops offline when his relay feed goes dead.");
            g->save_dirty = 1;
            return 1;
        case MW_INT_NILA:
            it->used = 1u;
            if (g->oran_id != UINT32_MAX) mk_anim_trigger(&g->world, g->oran_id, MK_ANIM_HEAL_USE, 0.52f);
            g->story.flags |= MW_FLAG_ALLY_NILA;
            g->story.conscience += 1;
            open_nila_cage(g);
            if (g->nila_npc_id != UINT32_MAX && g->nila_npc_id < g->world.entity_count &&
                (g->world.flags[g->nila_npc_id] & MK_ENT_ALIVE)) {
                uint32_t nid = g->nila_npc_id;
                g->world.mesh_id[nid] = MK_MESH_RANGER;
                g->world.team[nid] = MK_TEAM_SQUAD;
                g->world.flags[nid] |= MK_ENT_HAS_VISION;
                g->world.cold[nid].max_hp = 44.0f + (float)g->max_hp_bonus;
                g->world.hp[nid] = g->world.cold[nid].max_hp;
                g->world.cold[nid].damage = 15.0f + (float)g->dmg_bonus;
                g->world.cold[nid].weapon_range = 11.0f;
                g->world.cold[nid].max_ap = 9.5f;
                g->world.cold[nid].ap = 9.5f;
                g->unit_role[nid] = 0u;
                g->nila_id = nid;
            } else {
                g->nila_id = spawn_unit(g, 24.5f, 51.0f, MK_TEAM_SQUAD, MK_MESH_RANGER,
                                        44.0f + (float)g->max_hp_bonus, 15.0f + (float)g->dmg_bonus, 11.0f, 9.5f, 255u, 0u);
            }
            update_entity_tints(g);
            push_sound(g, MW_SND_HEAL);
            show_info(g, "CAGE OPEN · ALLY JOINED", "Nila · Power Tech",
                      "Nila tests her wrist clasp against the hinge and picks her EMP rig off the hook. "
                      "\"Tell Bram I left his breaker wired right. Point me at a guard and I'll drop 6 AP "
                      "straight off his vest.\"");
            g->save_dirty = 1;
            return 1;
        case MW_INT_VOSS:
            if (g->salvage > 0u && g->voss_tier == 0u) {
                g->salvage--;
                g->voss_tier = 1u;
                g->dmg_bonus += 5u;
                for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
                    if (g->world.team[i] == MK_TEAM_SQUAD) g->world.cold[i].damage += 5.0f;
                }
                push_sound(g, MW_SND_UI_CONFIRM);
                show_info(g, "VOSS · UNDER THE AWNING", "Hot Coils (+5 DMG)",
                          "Voss glances toward the canal bridge before soldering the cell onto your rail. "
                          "\"Keep it tucked. +5 DMG. One more cell buys you plates if the bridge doesn't seal first.\"");
                g->save_dirty = 1;
            } else if (g->salvage > 0u && g->voss_tier == 1u) {
                g->salvage--;
                g->voss_tier = 2u;
                g->max_hp_bonus += 15u;
                for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
                    if (g->world.team[i] == MK_TEAM_SQUAD) {
                        g->world.cold[i].max_hp += 15.0f;
                        g->world.hp[i] = g->world.cold[i].max_hp;
                    }
                }
                push_sound(g, MW_SND_HEAL);
                show_info(g, "VOSS · UNDER THE AWNING", "Lined Vests (+15 Max HP)",
                          "\"Last plates out of my pack. Full patch, +15 Max HP. Now move before patrols check receipts.\"");
                g->save_dirty = 1;
            } else if (g->voss_tier >= 2u) {
                show_info(g, "VOSS · UNDER THE AWNING", "Packed Up",
                          "\"That's all I'm pulling tonight. Catch Kestrel-9 before 05:00.\"");
            } else {
                show_info(g, "VOSS · UNDER THE AWNING", "Keep Low",
                          "He stays crouched behind the canvas, counting copper cells in his pack. "
                          "\"No receipts, no bridge. Bring a salvage cell from the Foundry, alley, or Yards "
                          "and I'll rewind your coils.\"");
            }
            return 1;
        case MW_INT_PIP:
            show_info(g, "SUNKEN MARKET · RUNNER", "Pip",
                      "Pip watches boots crossing the stone bridge, shoulders hunched inside an oversized coat. "
                      "\"Red scarves left something under the east red awning. If morning shift finds it, "
                      "I'm clearing out before sunrise.\"");
            return 1;
        case MW_INT_CELLMATE:
            if (g->story.flags & MW_FLAG_CELL_OPENED) {
                show_info(g, "CELL 2 · UNLOCKED", "Tomas",
                          "\"Door's open and I can breathe again. Don't burn your launch window on me — "
                          "catch Kestrel-9 before 05:00.\"");
            } else if (g->story.flags & MW_FLAG_CELL2_KEY) {
                if (g->oran_id != UINT32_MAX) mk_anim_trigger(&g->world, g->oran_id, MK_ANIM_HEAL_USE, 0.52f);
                g->story.flags |= MW_FLAG_CELL_OPENED;
                g->story.conscience += 2;
                g->salvage += 1u;
                open_tomas_cell_gate(g);
                if (g->cellmate_id != UINT32_MAX && g->cellmate_id < g->world.entity_count) {
                    g->world.px[g->cellmate_id] = 7.4f;
                    g->world.py[g->cellmate_id] = 10.5f;
                    g->world.pz[g->cellmate_id] = mk_sample_ground_z(&g->world, 7.4f, 10.5f);
                    if (g->oran_id != UINT32_MAX) {
                        g->world.yaw[g->cellmate_id] = atan2f(g->world.py[g->oran_id] - 10.5f,
                                                              g->world.px[g->oran_id] - 7.4f);
                    }
                    mk_anim_snap_pose(&g->world, g->cellmate_id);
                }
                it->wx = 7.4f; it->wy = 10.5f;
                snprintf(it->label, sizeof(it->label), "TOMAS");
                spawn_vfx_ring(g, 6.5f, 10.5f, 0.25f, 0xFFFFDF50u);
                spawn_popup(g, 6.5f, 10.5f, 1.0f, "CELL 2 OPEN · +1 SALVAGE", 0xFFFFDF50u);
                push_sound(g, MW_SND_HEAL);
                show_info(g, "CELL 2 · UNLOCKED", "Tomas Freed (+1 Salvage)",
                          "Kess's brass ring turns clean in the padlock and the iron gate swings wide. "
                          "Tomas steps into the hall, rubbing his wrists.\n\n"
                          "\"You actually brought her key back. Take this spare relay cell I kept in my boot — "
                          "Voss behind the west Market awnings will wire your gun for it. Go catch Kestrel-9.\"");
                set_log(g, "Tomas freed! Received +1 Salvage Cell (+2 Conscience).");
                g->save_dirty = 1;
            } else {
                show_info(g, "CELL 2 · BEHIND BARS", "Tomas",
                          "Tomas grips the iron bars and glances east. \"North pump breaker's blown — that "
                          "opened your latch, not mine. My padlock key's on Kess's belt.\n\n"
                          "Drop her or buy her off and bring back the key. And check the blown north archway — "
                          "two outsiders crawled in an hour ago.\"");
            }
            return 1;
        case MW_INT_SKIFF:
            if (!(g->story.scenes_done_mask & (1u << MW_SCENE_SHARD))) {
                show_info(g, "SKY-DOCK PIER", "Transponder Locked",
                          "Kestrel-9's launch lock won't clear until you deal with Archon Solis in the Archive Vault.");
                return 1;
            }
            if (!g->enc_cleared[5]) {
                show_info(g, "SKY-DOCK PIER", "Ramp Sealed",
                          "Captain Dren holds the ramp lock. Clear his squad off the pier to board Kestrel-9.");
                return 1;
            }
            start_cine_scene(g, MW_SCENE_FINALE, UINT32_MAX, it->wx, it->wy);
            return 1;
        default:
            return 0;
    }
}

int mw_game_interact(MwGame *g) {
    if (!g) return 0;
    if (g->info_open) { mw_game_close_info(g); return 1; }
    if (g->phase == MW_PHASE_CINE) { mw_game_skip_cine(g); return 1; }
    if (g->phase == MW_PHASE_STORY) return mw_game_advance_story(g);
    if (g->phase != MW_PHASE_EXPLORE) return 0;
    if (g->nearest_interact >= 0 && (uint32_t)g->nearest_interact < g->interact_count) {
        return trigger_interact(g, (uint32_t)g->nearest_interact);
    }
    return 0;
}

void mw_game_get_objective(const MwGame *g, float *out_wx, float *out_wy, char *buf, uint32_t buf_sz) {
    float tx = 78.0f, ty = 43.0f;
    const char *txt = "Board Kestrel-9 on the Sky-Dock Pier";
    if (!g) return;
    if (!(g->story.flags & MW_FLAG_CELL_UNLOCKED)) {
        tx = 3.5f; ty = 2.5f; txt = "Pry the drain grate in Cell 1 for your drive";
    } else if ((g->story.flags & MW_FLAG_CELL2_KEY) && !(g->story.flags & MW_FLAG_CELL_OPENED) &&
               g->last_zone == MW_ZONE_CISTERN) {
        tx = 4.0f; ty = 10.0f; txt = "Unlock Cell 2 with Kess's key (+1 Salvage)";
    } else if (!(g->story.scenes_done_mask & (1u << MW_SCENE_KESS))) {
        tx = 17.5f; ty = 10.5f; txt = "Meet Breach crew north or face Warden Kess";
    } else if (!(g->story.scenes_done_mask & (1u << MW_SCENE_BREACH))) {
        tx = 12.5f; ty = 22.8f; txt = "Speak with Tarek & Maren at the North Breach";
    } else if (!(g->story.scenes_done_mask & (1u << MW_SCENE_SHARD))) {
        tx = 56.0f; ty = 43.5f; txt = "Take the drive to Solis in the Archive Vault";
    } else if (!(g->story.scenes_done_mask & (1u << MW_SCENE_DREN))) {
        tx = 76.5f; ty = 24.5f; txt = "Answer Captain Dren on the Yards radio";
    } else if (!g->enc_cleared[5]) {
        tx = 70.0f; ty = 43.0f; txt = "Clear Captain Dren off the pier";
    }
    if (out_wx) *out_wx = tx;
    if (out_wy) *out_wy = ty;
    if (buf && buf_sz > 0u) snprintf(buf, buf_sz, "%s", txt);
}

static void update_explore(MwGame *g, float dt) {
    MK_World *w = &g->world;
    uint32_t oid = g->oran_id;
    float vx = 0.0f, vy = 0.0f;
    float ox, oy, nx, ny, speed;
    int32_t tx, ty;
    uint8_t cur_zone;
    int best_idx = -1;
    float best_d = 9999.0f;

    if (oid == UINT32_MAX || !(w->flags[oid] & MK_ENT_ALIVE)) return;
    if (g->info_open) return;

    ox = w->px[oid]; oy = w->py[oid];
    tx = (int32_t)floorf(ox); ty = (int32_t)floorf(oy);
    speed = (mk_get_tile(w, tx, ty) & MK_TILE_DIFFICULT) ? 3.8f : 5.6f;

    if (g->explore_vault.active) {
        float u_t, vdx, vdy;
        g->explore_vault.t += dt;
        u_t = clampf(g->explore_vault.t / (g->explore_vault.dur > 1e-4f ? g->explore_vault.dur : 0.44f), 0.0f, 1.0f);
        ox = g->explore_vault.sx + (g->explore_vault.tx - g->explore_vault.sx) * u_t;
        oy = g->explore_vault.sy + (g->explore_vault.ty - g->explore_vault.sy) * u_t;
        vdx = g->explore_vault.tx - g->explore_vault.sx;
        vdy = g->explore_vault.ty - g->explore_vault.sy;
        w->px[oid] = ox;
        w->py[oid] = oy;
        w->pz[oid] = mk_sample_ground_z(w, ox, oy);
        if (vdx * vdx + vdy * vdy > 1e-6f) {
            float tyaw = atan2f(vdy, vdx);
            float dyaw = wrap_angle_f(tyaw - w->yaw[oid]);
            w->yaw[oid] = wrap_angle_f(w->yaw[oid] + dyaw * clampf(dt * 18.0f, 0.0f, 1.0f));
        }
        if (g->explore_vault.t >= g->explore_vault.dur) {
            w->px[oid] = g->explore_vault.tx;
            w->py[oid] = g->explore_vault.ty;
            w->pz[oid] = mk_sample_ground_z(w, g->explore_vault.tx, g->explore_vault.ty);
            ox = w->px[oid]; oy = w->py[oid];
            g->explore_vault.active = 0;
            if (g->walk_path_idx < g->walk_path_len) g->walk_path_idx++;
            push_sound(g, MW_SND_MOVE);
            g->crumb_head = (g->crumb_head + 1u) & 15u;
            g->crumb_x[g->crumb_head] = ox;
            g->crumb_y[g->crumb_head] = oy;
        }
    } else if (fabsf(g->move_ix) > 0.06f || fabsf(g->move_iy) > 0.06f) {
        /* Camera-relative analog steering */
        float fx = w->cam.target[0] - w->cam.eye[0];
        float fy = w->cam.target[1] - w->cam.eye[1];
        float fl = sqrtf(fx * fx + fy * fy);
        float rx, ry, mag;
        if (fl < 1e-4f) { fx = 1.0f; fy = 0.0f; } else { fx /= fl; fy /= fl; }
        rx = fy; ry = -fx;
        vx = rx * g->move_ix + fx * g->move_iy;
        vy = ry * g->move_ix + fy * g->move_iy;
        mag = sqrtf(vx * vx + vy * vy);
        if (mag > 1.0f) { vx /= mag; vy /= mag; }
        vx *= speed; vy *= speed;
    } else if (g->walk_goal_active) {
        float gx = g->walk_gx, gy = g->walk_gy;
        while (g->walk_path_idx < g->walk_path_len) {
            int32_t wtx = g->walk_path[g->walk_path_idx * 2u + 0u];
            int32_t wty = g->walk_path[g->walk_path_idx * 2u + 1u];
            float wx = (float)wtx + 0.5f;
            float wy = (float)wty + 0.5f;
            float pd = sqrtf((wx - ox) * (wx - ox) + (wy - oy) * (wy - oy));
            if (pd < 0.28f) {
                g->walk_path_idx++;
            } else if (mk_can_vault_between(w, tx, ty, wtx, wty)) {
                g->explore_vault.active = 1;
                g->explore_vault.sx = ox;
                g->explore_vault.sy = oy;
                g->explore_vault.tx = wx;
                g->explore_vault.ty = wy;
                g->explore_vault.t = 0.0f;
                g->explore_vault.dur = 0.44f;
                mk_anim_trigger(w, oid, MK_ANIM_VAULT, 0.44f);
                push_sound(g, MW_SND_MOVE);
                break;
            } else {
                gx = wx; gy = wy;
                break;
            }
        }
        if (!g->explore_vault.active) {
            float dx = gx - ox, dy = gy - oy;
            float d = sqrtf(dx * dx + dy * dy);
            if (g->walk_path_idx >= g->walk_path_len && d < 0.28f) {
                g->walk_goal_active = 0;
                g->walk_path_len = 0u; g->walk_path_idx = 0u;
            } else if (d > 1e-4f) {
                vx = (dx / d) * speed;
                vy = (dy / d) * speed;
            }
        }
    }

    if (fabsf(vx) > 0.01f || fabsf(vy) > 0.01f) {
        float prev_ox = ox, prev_oy = oy, step_d;
        nx = ox + vx * dt;
        ny = oy + vy * dt;
        if (circle_walkable(w, nx, oy, 0.32f)) ox = nx;
        if (circle_walkable(w, ox, ny, 0.32f)) oy = ny;
        /* Prevent bypassing Warden Kess via the East Harbor Arch */
        if (!(g->story.scenes_done_mask & (1u << MW_SCENE_KESS)) &&
            g->last_zone == MW_ZONE_CISTERN && prev_ox < 24.0f && ox >= 24.0f &&
            oy >= 12.0f && oy <= 17.0f) {
            ox = 23.95f;
            g->walk_goal_active = 0; g->walk_path_len = 0u; g->walk_path_idx = 0u;
            if (g->bark_cooldown <= 0.0f) {
                g->bark_cooldown = 2.0f;
                push_sound(g, MW_SND_UI_TICK);
                set_log(g, "East arch is locked down. Deal with Warden Kess first.");
            }
        }
        /* Prevent skipping Archon Solis by cutting straight from Cargo Yards onto Sky-Dock */
        if (!(g->story.scenes_done_mask & (1u << MW_SCENE_SHARD)) &&
            prev_oy < 27.0f && oy >= 27.0f && ox >= 69.5f && ox <= 73.5f) {
            oy = 26.95f;
            g->walk_goal_active = 0; g->walk_path_len = 0u; g->walk_path_idx = 0u;
            if (g->bark_cooldown <= 0.0f) {
                g->bark_cooldown = 2.0f;
                push_sound(g, MW_SND_UI_TICK);
                set_log(g, "Pier ramp is locked. Take your drive to Solis in the Archive Vault first.");
            }
        }
        step_d = sqrtf((ox - w->px[oid]) * (ox - w->px[oid]) + (oy - w->py[oid]) * (oy - w->py[oid]));
        if (g->walk_goal_active && step_d < 0.002f) {
            g->walk_goal_active = 0;
            g->walk_path_len = 0u; g->walk_path_idx = 0u;
        }

        w->px[oid] = ox;
        w->py[oid] = oy;
        w->pz[oid] = mk_sample_ground_z(w, ox, oy);
        {
            float target_yaw = atan2f(vy, vx);
            float dyaw = wrap_angle_f(target_yaw - w->yaw[oid]);
            w->yaw[oid] = wrap_angle_f(w->yaw[oid] + dyaw * clampf(dt * 12.0f, 0.0f, 1.0f));
        }
        if (step_d > 0.008f) {
            g->walk_phase += dt * 11.5f;
            g->footstep_timer -= dt;
            if (g->footstep_timer <= 0.0f) {
                g->footstep_timer = 0.36f;
                push_sound(g, MW_SND_MOVE);
            }
        }
        /* Record breadcrumbs for trailing allies */
        g->crumb_dist += step_d;
        if (g->crumb_dist >= 0.60f) {
            g->crumb_dist = 0.0f;
            g->crumb_head = (g->crumb_head + 1u) & 15u;
            g->crumb_x[g->crumb_head] = ox;
            g->crumb_y[g->crumb_head] = oy;
        }
    }

    /* Tomas calls from behind bars in Cell 2 once Oran unlocks Cell 1 */
    if (!g->cellmate_called && !(g->story.flags & MW_FLAG_CELL_OPENED) &&
        (g->story.flags & MW_FLAG_CELL_UNLOCKED) &&
        ox >= 4.0f && ox <= 9.2f && oy >= 3.0f && oy <= 13.0f) {
        g->cellmate_called = 1;
        float cx = (g->cellmate_id != UINT32_MAX) ? w->px[g->cellmate_id] : 3.5f;
        float cy = (g->cellmate_id != UINT32_MAX) ? w->py[g->cellmate_id] : 10.5f;
        spawn_popup(g, cx, cy, mk_sample_ground_z(w, cx, cy) + 0.5f, "Psst, Cell 1!", 0xFFFFD870u);
        push_sound(g, MW_SND_UI_TICK);
        set_log(g, "Tomas calls through the bars of Cell 2. Press [A] to talk.");
    }

    /* Smoothly trail ONLY recruited squad allies in a loose natural flank formation behind Oran */
    {
        uint32_t allies[3] = { g->tarek_id, g->maren_id, g->nila_id };
        uint32_t offsets[3] = { 2u, 4u, 6u };
        const float lat_off[3] = { -0.72f, 0.72f, 0.0f };
        float oyaw = w->yaw[oid];
        float perp_x = -sinf(oyaw), perp_y = cosf(oyaw);
        for (int a = 0; a < 3; ++a) {
            uint32_t id = allies[a];
            uint32_t ci;
            float gx, gy, tx, ty, dx, dy, d;
            if (id == UINT32_MAX || !(w->flags[id] & MK_ENT_ALIVE) || w->team[id] != MK_TEAM_SQUAD) continue;
            ci = (g->crumb_head + 16u - offsets[a]) & 15u;
            gx = g->crumb_x[ci];
            gy = g->crumb_y[ci];
            tx = gx + perp_x * lat_off[a];
            ty = gy + perp_y * lat_off[a];
            if (circle_walkable(w, tx, ty, 0.28f)) { gx = tx; gy = ty; }
            dx = gx - w->px[id]; dy = gy - w->py[id];
            d = sqrtf(dx * dx + dy * dy);
            if (d > 0.38f) {
                float step = (d > 3.5f ? 6.5f : 5.1f) * dt;
                float ux, uy, tyaw, dyaw;
                if (step > d) step = d;
                ux = w->px[id] + (dx / d) * step;
                uy = w->py[id] + (dy / d) * step;
                if (circle_walkable(w, ux, w->py[id], 0.25f)) w->px[id] = ux;
                if (circle_walkable(w, w->px[id], uy, 0.25f)) w->py[id] = uy;
                w->pz[id] = mk_sample_ground_z(w, w->px[id], w->py[id]);
                tyaw = atan2f(dy, dx);
                dyaw = wrap_angle_f(tyaw - w->yaw[id]);
                w->yaw[id] = wrap_angle_f(w->yaw[id] + dyaw * clampf(dt * 10.0f, 0.0f, 1.0f));
            }
        }
    }

    /* Follow camera smoothly */
    g->cam_goal[0] = ox;
    g->cam_goal[1] = oy;
    g->cam_goal[2] = w->pz[oid] + 0.5f;
    g->follow_cam_dirty = 1;

    /* District arrival toast banner */
    cur_zone = (uint8_t)mw_world_zone_at(&g->wdata, (int32_t)floorf(ox), (int32_t)floorf(oy));
    if (cur_zone != g->last_zone) {
        g->last_zone = cur_zone;
        snprintf(g->zone_banner, sizeof(g->zone_banner), "%s", mw_zone_name((MwZoneId)cur_zone));
        g->zone_banner_timer = 2.8f;
        push_sound(g, MW_SND_UI_TICK);
    }

    if (g->bark_cooldown > 0.0f) g->bark_cooldown = fmaxf(0.0f, g->bark_cooldown - dt);

    /* Patrol idle look-pause-look watch sweep on nearby dormant guards + live LoS cone check */
    uint32_t spotter_uid = UINT32_MAX;
    int spotted_inter = -1;
    int spotted_is_scene = 0;
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        float range = 0.0f, hfov = 0.0f;
        if (!guard_vision_spec(g, i, &range, &hfov)) {
            g->unit_alert[i] = 0.0f;
            continue;
        }
        if (g->unit_alert[i] < 0.02f) {
            /* Natural watch-and-pause plateau sweep (dwell ~2.5s per sector instead of continuous oscillation) */
            float raw = sinf(g->sim_time * 0.48f + (float)i * 1.73f) * 2.15f;
            float u = clampf(raw, -1.0f, 1.0f);
            float hold = u * (1.5f - 0.5f * u * u);
            float tyaw = wrap_angle_f(g->unit_base_yaw[i] + hold * 0.28f);
            float dyaw = wrap_angle_f(tyaw - g->world.yaw[i]);
            g->world.yaw[i] = wrap_angle_f(g->world.yaw[i] + dyaw * clampf(dt * 4.5f, 0.0f, 1.0f));
        } else {
            float tyaw = atan2f(oy - g->world.py[i], ox - g->world.px[i]);
            float dyaw = wrap_angle_f(tyaw - g->world.yaw[i]);
            g->world.yaw[i] = wrap_angle_f(g->world.yaw[i] + dyaw * clampf(dt * 10.0f, 0.0f, 1.0f));
        }
        /* Map guard encounter ownership to its active story scene or combat trigger */
        int target_inter = -1;
        int is_scn = 0;
        uint8_t enc = g->unit_enc[i];
        for (uint32_t k = 0u; k < g->interact_count; ++k) {
            const MwInteract *it = &g->interacts[k];
            if (it->used) continue;
            if (enc == 0u && it->kind == MW_INT_SCENE && it->param == MW_SCENE_KESS)   { target_inter = (int)k; is_scn = 1; break; }
            if (enc == 0u && it->kind == MW_INT_ENCOUNTER && it->param == 0u && g->bark_cooldown <= 0.0f) { target_inter = (int)k; is_scn = 0; break; }
            if (enc == 1u && it->kind == MW_INT_SCENE && it->param == MW_SCENE_BRAM)   { target_inter = (int)k; is_scn = 1; break; }
            if (enc == 2u && it->kind == MW_INT_SCENE && it->param == MW_SCENE_MARKET) { target_inter = (int)k; is_scn = 1; break; }
            if (enc >= 3u && it->kind == MW_INT_ENCOUNTER && it->param == enc)         { target_inter = (int)k; is_scn = 0; break; }
        }
        if (target_inter < 0) {
            g->unit_alert[i] = fmaxf(0.0f, g->unit_alert[i] - dt * 2.0f);
            continue;
        }
        if (mw_game_point_in_guard_cone(g, i, ox, oy)) {
            g->unit_alert[i] = fminf(1.0f, g->unit_alert[i] + dt / MW_ALERT_FILL_TIME);
            if (spotter_uid == UINT32_MAX || g->unit_alert[i] > g->unit_alert[spotter_uid]) {
                spotter_uid = i;
                spotted_inter = target_inter;
                spotted_is_scene = is_scn;
            }
        } else {
            g->unit_alert[i] = fmaxf(0.0f, g->unit_alert[i] - dt * 1.8f);
        }
    }

    /* Check interactables, outer warning barks, loot auto-pickup & hostile ring detection */
    for (uint32_t i = 0u; i < g->interact_count; ++i) {
        const MwInteract *it = &g->interacts[i];
        float dx, dy, d, prompt_rad;
        if (it->used && it->kind != MW_INT_LORE && it->kind != MW_INT_VOSS &&
            it->kind != MW_INT_PIP && it->kind != MW_INT_CELLMATE && it->kind != MW_INT_SKIFF) {
            continue;
        }
        dx = it->wx - ox; dy = it->wy - oy;
        d = sqrtf(dx * dx + dy * dy);
        /* Instant pickups (med-cache / salvage) */
        if ((it->kind == MW_INT_MEDCACHE || it->kind == MW_INT_SALVAGE) && !it->used && d <= it->radius) {
            (void)trigger_interact(g, i);
            return;
        }
        /* Subtle outer warning bark for checkpoint scenes */
        if (it->kind == MW_INT_SCENE && it->auto_trigger && !it->used &&
            !g->interact_barked[i] && g->bark_cooldown <= 0.0f && d <= it->radius + 2.6f) {
            const char *bark = mw_story_scene_bark((MwSceneId)it->param);
            g->interact_barked[i] = 1u;
            g->bark_cooldown = 2.0f;
            if (bark && bark[0]) {
                uint32_t spk = find_speaker_for_scene(g, (MwSceneId)it->param);
                float bx = (spk != UINT32_MAX) ? g->world.px[spk] : it->wx;
                float by = (spk != UINT32_MAX) ? g->world.py[spk] : it->wy;
                spawn_popup(g, bx, by, mk_sample_ground_z(&g->world, bx, by), bark, 0xFFFFD870u);
                push_sound(g, MW_SND_UI_TICK);
            }
        }
        /* The finale cannot be skipped before Dren's motivation and terms are known. */
        if (it->kind == MW_INT_ENCOUNTER && it->param == 5u &&
            !(g->story.scenes_done_mask & (1u << MW_SCENE_DREN))) {
            if (d <= it->radius && !g->interact_barked[i]) {
                g->interact_barked[i] = 1u;
                show_info(g, "SKY-DOCK LOCK", "Answer Dren's Radio First",
                          "Follow the objective back to the Cargo Yards DREN RADIO marker. Dren will explain his "
                          "terms and you can decide how to weaken or supply the final fight.");
                return;
            }
            continue;
        }
        /* Hostile auto-trigger rings feed tension meter instead of hard-cutting */
        if (it->auto_trigger && !it->used &&
            (it->kind == MW_INT_SCENE || it->kind == MW_INT_ENCOUNTER) && d <= it->radius) {
            if (spotted_inter < 0) {
                spotted_inter = (int)i;
                spotted_is_scene = (it->kind == MW_INT_SCENE);
                if (it->kind == MW_INT_SCENE) spotter_uid = find_speaker_for_scene(g, (MwSceneId)it->param);
            }
        }
        /* Neutral scenes & proactive [A] talk outside hostile rings */
        prompt_rad = (it->kind == MW_INT_SCENE) ? (it->radius + 2.0f) : (it->radius + 0.45f);
        if (d <= prompt_rad && d < best_d) {
            best_d = d;
            best_idx = (int)i;
        }
    }
    g->nearest_interact = best_idx;

    if (spotted_inter >= 0) {
        if (g->alert_active <= 0.01f) {
            push_sound(g, MW_SND_UI_TICK);
            set_log(g, spotted_is_scene ? "Spotted! Step back behind cover or press [A] to speak."
                                        : "Entering sightline! Step back behind cover to avoid ambush.");
        }
        g->alert_inter_idx = spotted_inter;
        g->alert_active = fminf(1.0f, g->alert_active + dt / MW_ALERT_FILL_TIME);
        if (spotter_uid != UINT32_MAX && spotter_uid < MW_MAX_ENTITIES) {
            g->unit_alert[spotter_uid] = fmaxf(g->unit_alert[spotter_uid], g->alert_active);
        }
        if (g->alert_active >= 1.0f) {
            MwInteract *it = &g->interacts[spotted_inter];
            it->used = 1u;
            g->alert_active = 0.0f; g->alert_inter_idx = -1;
            if (spotted_is_scene) {
                start_cine_scene(g, (MwSceneId)it->param,
                                 spotter_uid != UINT32_MAX ? spotter_uid : find_speaker_for_scene(g, (MwSceneId)it->param),
                                 it->wx, it->wy);
            } else {
                start_cine_combat(g, (int)it->param, spotter_uid, it->wx, it->wy);
            }
            return;
        }
    } else {
        g->alert_active = fmaxf(0.0f, g->alert_active - dt * 1.8f);
        if (g->alert_active <= 0.0f) g->alert_inter_idx = -1;
    }
}

/* ---- Tactical combat helpers (cover, squad abilities, role AI & staged reserves) ---- */
const char *mw_game_atk_mode_label(MwAttackMode m) {
    switch (m) {
        case MW_ATK_AIMED:    return "AIMED";
        case MW_ATK_SUPPRESS: return "SUPPRESS";
        default:              return "SNAP";
    }
}

static const char *ai_role_name(uint8_t role);

void mw_game_set_attack_mode(MwGame *g, MwAttackMode mode) {
    uint32_t act;
    if (!g) return;
    if (mode < MW_ATK_SNAP || mode > MW_ATK_SUPPRESS) mode = MW_ATK_SNAP;
    g->atk_mode = mode;
    push_sound(g, MW_SND_UI_TICK);
    act = mk_tactical_active_unit(&g->world);
    if (g->phase == MW_PHASE_COMBAT && act != UINT32_MAX &&
        g->selected_enemy != UINT32_MAX && (g->world.flags[g->selected_enemy] & MK_ENT_ALIVE)) {
        MwShotInfo si;
        if (mw_game_calc_shot(g, act, g->selected_enemy, g->atk_mode, &si) && si.has_los && si.in_range) {
            char buf[144];
            snprintf(buf, sizeof(buf), "%s · [%s %.0fAP] %.0f%% hit · %.0f%% crit · %.0f dmg",
                     ai_role_name(g->unit_role[g->selected_enemy]),
                     mw_game_atk_mode_label(g->atk_mode), si.ap_cost,
                     si.hit_chance * 100.0f, si.crit_chance * 100.0f, si.dmg);
            set_log(g, buf);
            return;
        }
    }
    set_log(g, mode == MW_ATK_AIMED
               ? "AIMED · 5 AP · +20% hit · +25% crit · 1.3x dmg"
               : (mode == MW_ATK_SUPPRESS
                  ? "SUPPRESS · 4 AP · +15% hit · Pins target (-3 AP)"
                  : "SNAP · 3 AP · Fast shot"));
}

void mw_game_cycle_attack_mode(MwGame *g) {
    if (!g) return;
    mw_game_set_attack_mode(g, (MwAttackMode)(((int)g->atk_mode + 1) % 3));
}

int mw_game_calc_shot(const MwGame *g, uint32_t att, uint32_t tgt, MwAttackMode mode, MwShotInfo *out) {
    MK_ShotPreview p;
    float ap = 3.0f, dmg_m = 0.85f, hit_d = -0.05f, crit = 0.05f;
    if (!g || !out) return 0;
    memset(out, 0, sizeof(*out));
    if (!mk_calc_shot_preview(&g->world, att, tgt, &p)) return 0;
    if (mode == MW_ATK_AIMED)         { ap = 5.0f; dmg_m = 1.30f; hit_d = 0.20f; crit = 0.25f; }
    else if (mode == MW_ATK_SUPPRESS) { ap = 4.0f; dmg_m = 0.55f; hit_d = 0.15f; crit = 0.00f; }

    out->valid = p.valid;
    out->has_los = p.has_los;
    out->in_range = p.in_range;
    out->flanked = p.flanked;
    out->cover_tier = p.cover_tier;
    out->cover_dir = p.cover_dir;
    out->lean_dir = p.lean_dir;
    out->muzzle_x = p.muzzle_x;
    out->muzzle_y = p.muzzle_y;
    out->high_ground = p.high_ground;
    out->target_braced = (tgt < MW_MAX_ENTITIES && (g->unit_stance[tgt] & MW_ST_BRACE)) ? 1 : 0;
    out->attacker_pinned = (att < MW_MAX_ENTITIES && (g->unit_stance[att] & MW_ST_SUPPRESS)) ? 1 : 0;
    out->ap_cost = ap;
    out->dmg = p.expected_dmg * dmg_m;
    if (out->dmg < 3.0f) out->dmg = 3.0f;

    float hit = p.hit_chance + hit_d;
    if (att < g->world.entity_count && g->world.team[att] == MK_TEAM_SQUAD) {
        hit += 0.04f * (float)mw_story_lore_count(&g->story);
    }
    if (out->target_braced) { hit -= (p.cover_tier > 0 ? 0.35f : 0.25f); crit = 0.0f; }
    if (out->attacker_pinned) hit -= 0.25f;
    if (out->flanked) crit += 0.12f;
    if (out->high_ground > 0) crit += 0.08f;
    out->hit_chance = clampf(hit, 0.05f, 0.95f);
    out->crit_chance = clampf(crit, 0.0f, 0.65f);
    return 1;
}

static void grant_kess_key(MwGame *g, float wx, float wy, float wz) {
    if (!g || (g->story.flags & MW_FLAG_CELL2_KEY)) return;
    g->story.flags |= MW_FLAG_CELL2_KEY;
    spawn_popup(g, wx, wy, wz + 0.55f, "+ CELL 2 KEY", 0xFFFFDF50u);
    push_sound(g, MW_SND_UI_CONFIRM);
}

static void check_end_conditions(MwGame *g) {
    if (g->phase != MW_PHASE_COMBAT) return;
    if (count_alive_squad(g) == 0u) {
        g->phase = MW_PHASE_ENDED;
        g->outcome = MW_OUTCOME_CAPTURED;
        g->ai_turn_running = 0; g->ai_q_head = g->ai_q_tail = 0u;
        g->combat_move.active = 0;
        set_log(g, "CAPTURED: Press Play Again or load your last save.");
        return;
    }
    if (count_alive_enemies(g) == 0u && g->active_encounter >= 0 && g->active_encounter < (int)MW_ENC_COUNT &&
        count_pending_reserves(g, g->active_encounter) == 0u) {
        int enc = g->active_encounter;
        g->enc_cleared[enc] = 1u;
        g->enc_cleared_count++;
        g->active_encounter = -1;
        g->ai_turn_running = 0; g->ai_q_head = g->ai_q_tail = 0u;
        g->combat_move.active = 0;
        g->selected_enemy = UINT32_MAX;
        g->goal_tx = -1; g->goal_ty = -1;
        g->cursor_active = 0;
        memset(g->unit_stance, 0, sizeof(g->unit_stance));
        heal_squad(g, 10.0f);
        if (enc == 0 && !(g->story.flags & MW_FLAG_CELL2_KEY)) {
            uint32_t ref = (g->kess_id != UINT32_MAX && g->kess_id < g->world.entity_count) ? g->kess_id : g->oran_id;
            if (ref != UINT32_MAX && ref < g->world.entity_count) {
                grant_kess_key(g, g->world.px[ref], g->world.py[ref], g->world.pz[ref]);
            } else {
                g->story.flags |= MW_FLAG_CELL2_KEY;
            }
        }
        if (enc == 1 || enc == 4) g->salvage += 1u;
        if (g->shift_charges < 1u) g->shift_charges = 1u;
        g->phase = MW_PHASE_EXPLORE;
        g->save_dirty = 1;
        push_sound(g, MW_SND_HEAL);
        if (enc == 5) {
            set_log(g, "Captain Dren defeated! Walk onto the green SKIFF RAMP and press [A] to finish.");
        } else if (enc == 0 && !(g->story.flags & MW_FLAG_CELL_OPENED)) {
            set_log(g, "Warden Kess defeated — took her Cell 2 padlock key (+10 HP)! Return to Cell 2 to free Tomas.");
        } else {
            set_log(g, "AREA CLEARED (+10 HP)! Move freely with the stick to continue.");
        }
    }
}

static int execute_shot(MwGame *g, uint32_t att, uint32_t tgt, MwAttackMode mode, int is_ambush, char *log_out, size_t log_sz) {
    MwShotInfo si;
    float roll, dmg, shot_yaw;
    int hit, is_crit = 0;
    uint32_t beam_col;
    if (!mw_game_calc_shot(g, att, tgt, mode, &si) || !si.valid || !si.has_los || !si.in_range) return 0;

    shot_yaw = atan2f(g->world.py[tgt] - si.muzzle_y, g->world.px[tgt] - si.muzzle_x);
    g->world.yaw[att] = shot_yaw;
    mk_anim_set_aim(&g->world, att, shot_yaw);
    mk_anim_trigger(&g->world, att,
                    (mode == MW_ATK_SUPPRESS) ? MK_ANIM_FIRE_BURST : MK_ANIM_FIRE_SNAP,
                    (mode == MW_ATK_SUPPRESS) ? 0.44f : 0.30f);
    beam_col = is_ambush ? 0xFF55E0FFu
             : (mode == MW_ATK_SUPPRESS ? 0xFF44FF88u
             : (mode == MW_ATK_AIMED ? 0xFF88FFFFu : 0xFF44B8FFu));

    spawn_vfx_muzzle(g, si.muzzle_x, si.muzzle_y, g->world.pz[att], shot_yaw, beam_col);
    spawn_vfx_tracer(g, si.muzzle_x, si.muzzle_y, g->world.pz[att],
                     g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt], beam_col, 0.0f);
    if (mode == MW_ATK_SUPPRESS) {
        spawn_vfx_tracer(g, si.muzzle_x, si.muzzle_y, g->world.pz[att],
                         g->world.px[tgt] + 0.14f, g->world.py[tgt] - 0.10f, g->world.pz[tgt], beam_col, 0.06f);
        spawn_vfx_tracer(g, si.muzzle_x, si.muzzle_y, g->world.pz[att],
                         g->world.px[tgt] - 0.12f, g->world.py[tgt] + 0.12f, g->world.pz[tgt], beam_col, 0.12f);
    }

    push_sound(g, is_ambush ? MW_SND_AMBUSH
                : (mode == MW_ATK_AIMED ? MW_SND_AIMED
                : (mode == MW_ATK_SUPPRESS ? MW_SND_SUPPRESS : MW_SND_SNAP)));

    roll = mw_rng_unit(g);
    hit = (roll <= si.hit_chance);
    if (!hit) {
        spawn_popup(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt], "MISS", 0xFFD0D8E0u);
        push_sound(g, MW_SND_MISS);
        if (log_out) snprintf(log_out, log_sz, "%s missed!", is_ambush ? "AMBUSH" : mw_game_atk_mode_label(mode));
        if (mode == MW_ATK_SUPPRESS && tgt < MW_MAX_ENTITIES) {
            g->unit_stance[tgt] |= MW_ST_SUPPRESS;
            spawn_popup(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt] + 0.45f, "PINNED!", 0xFFFF9040u);
        }
        return 1;
    }

    dmg = si.dmg;
    if (mw_rng_unit(g) <= si.crit_chance) {
        is_crit = 1;
        dmg *= 1.5f;
    }
    g->world.hp[tgt] -= dmg;
    g->unit_flash[tgt] = 0.18f;
    if (g->world.hp[tgt] > 0.0f) {
        mk_anim_trigger(&g->world, tgt, MK_ANIM_FLINCH, is_crit ? 0.34f : 0.26f);
    }
    g->cam_shake = is_crit ? 0.36f : 0.18f;
    spawn_vfx_sparks(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt],
                     is_crit ? 0xFF40D8FFu : 0xFF48A0FFu, is_crit ? 10 : 6);
    push_sound(g, is_crit ? MW_SND_CRIT : MW_SND_HIT);

    {
        char pt[24];
        if (mode == MW_ATK_SUPPRESS && tgt < MW_MAX_ENTITIES) {
            g->unit_stance[tgt] |= MW_ST_SUPPRESS;
            snprintf(pt, sizeof(pt), "-%.0f PIN!", dmg);
        } else if (is_crit) {
            snprintf(pt, sizeof(pt), "-%.0f CRIT!", dmg);
        } else {
            snprintf(pt, sizeof(pt), "-%.0f", dmg);
        }
        spawn_popup(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt], pt,
                    is_crit ? 0xFFFFDF50u : (mode == MW_ATK_SUPPRESS ? 0xFFFF9A40u : 0xFFFF6868u));
    }

    if (g->world.hp[tgt] <= 0.0f) {
        g->world.hp[tgt] = 0.0f;
        g->world.flags[tgt] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
        if (g->world.team[tgt] == MK_TEAM_ENEMY) g->enemies_killed++;
        spawn_vfx_ring(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt], 0xFF4050FFu);
        if (tgt == g->kess_id) {
            grant_kess_key(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt]);
            if (log_out) snprintf(log_out, log_sz, "%s defeated Warden Kess — took her Cell 2 padlock key!",
                                  is_ambush ? "AMBUSH" : mw_game_atk_mode_label(mode));
        } else if (log_out) {
            snprintf(log_out, log_sz, "%s eliminated target (%.0f dmg)!",
                     is_ambush ? "AMBUSH" : mw_game_atk_mode_label(mode), dmg);
        }
    } else if (log_out) {
        snprintf(log_out, log_sz, "%s [%s] hits for %.0f (%.0f HP)%s%s",
                 is_ambush ? "AMBUSH" : "Shot", mw_game_atk_mode_label(mode),
                 dmg, g->world.hp[tgt], is_crit ? " CRIT!" : "",
                 mode == MW_ATK_SUPPRESS ? " · PINNED!" : "");
    }
    return 1;
}

static void clear_guard_zone(MwGame *g, uint32_t unit_id) {
    if (!g || unit_id >= MW_MAX_ENTITIES) return;
    g->unit_stance[unit_id] &= (uint8_t)~MW_ST_AMBUSH;
    g->guard_tx[unit_id] = -1;
    g->guard_ty[unit_id] = -1;
}

static int guard_zone_contains(const MwGame *g, uint32_t unit_id, float wx, float wy) {
    float dx, dy;
    if (!g || unit_id >= MW_MAX_ENTITIES || g->guard_tx[unit_id] < 0 || g->guard_ty[unit_id] < 0) return 0;
    dx = wx - ((float)g->guard_tx[unit_id] + 0.5f);
    dy = wy - ((float)g->guard_ty[unit_id] + 0.5f);
    return dx * dx + dy * dy <= MW_GUARD_ZONE_RADIUS * MW_GUARD_ZONE_RADIUS;
}

int mw_game_activate_ambush(MwGame *g) {
    uint32_t act;
    int32_t zx, zy;
    float wx, wy, dx, dy, dist, mx, my;
    int lean = 0;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (g->unit_stance[act] & MW_ST_AMBUSH) { set_log(g, "Guard zone already active this round."); return 0; }
    if (g->world.cold[act].ap < MW_AMBUSH_AP_COST) { set_log(g, "Need 3.0 AP for Guard Zone."); return 0; }

    zx = g->cursor_active ? g->cursor_tx : (int32_t)floorf(g->world.px[act]);
    zy = g->cursor_active ? g->cursor_ty : (int32_t)floorf(g->world.py[act]);
    if (zx < 0 || zy < 0 || zx >= (int32_t)MW_MAP_W || zy >= (int32_t)MW_MAP_H) {
        set_log(g, "Select a visible tile for the guard zone.");
        return 0;
    }
    wx = (float)zx + 0.5f; wy = (float)zy + 0.5f;
    dx = wx - g->world.px[act]; dy = wy - g->world.py[act];
    dist = sqrtf(dx * dx + dy * dy);
    if (dist > g->world.cold[act].weapon_range ||
        !mk_shot_los(&g->world, g->world.px[act], g->world.py[act], g->world.pz[act],
                     wx, wy, mk_sample_ground_z(&g->world, wx, wy), &mx, &my, &lean)) {
        set_log(g, "Guard zone needs a visible center within weapon range.");
        return 0;
    }

    g->world.cold[act].ap -= MW_AMBUSH_AP_COST;
    g->unit_stance[act] |= MW_ST_AMBUSH;
    g->guard_tx[act] = zx;
    g->guard_ty[act] = zy;
    push_sound(g, MW_SND_AMBUSH);
    set_log(g, "Guard zone armed for this round only: one shot on zone entry.");
    return 1;
}

int mw_game_activate_brace(MwGame *g) {
    uint32_t act;
    int cov;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (g->unit_stance[act] & MW_ST_BRACE) { set_log(g, "Already braced in cover."); return 0; }
    if (g->world.cold[act].ap < MW_BRACE_AP_COST) { set_log(g, "Need 2.0 AP to Brace."); return 0; }
    g->world.cold[act].ap -= MW_BRACE_AP_COST;
    g->unit_stance[act] |= MW_ST_BRACE;
    cov = eval_tile_cover_tier(&g->world, (int32_t)g->world.px[act], (int32_t)g->world.py[act]);
    spawn_popup(g, g->world.px[act], g->world.py[act], g->world.pz[act], "BRACED", 0xFF70D8FFu);
    push_sound(g, MW_SND_BRACE);
    set_log(g, cov > 0 ? "BRACED in cover (-35% enemy hit, immune to crits)."
                       : "BRACED (-25% enemy hit, immune to crits).");
    return 1;
}

int mw_game_activate_med(MwGame *g) {
    uint32_t act, best = UINT32_MAX;
    float best_miss = 0.0f;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    if (g->maren_id == UINT32_MAX || !(g->world.flags[g->maren_id] & MK_ENT_ALIVE) ||
        g->world.team[g->maren_id] != MK_TEAM_SQUAD) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (g->world.cold[act].ap < MW_MED_AP_COST) { set_log(g, "Need 3.0 AP for Med-Patch."); return 0; }
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        float dx, dy, d, miss;
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->world.team[i] != MK_TEAM_SQUAD) continue;
        dx = g->world.px[i] - g->world.px[g->maren_id];
        dy = g->world.py[i] - g->world.py[g->maren_id];
        d = sqrtf(dx * dx + dy * dy);
        miss = g->world.cold[i].max_hp - g->world.hp[i];
        if (d <= 5.0f && miss > best_miss) { best_miss = miss; best = i; }
    }
    if (best == UINT32_MAX) { set_log(g, "No injured ally within 5 tiles of Maren."); return 0; }
    g->world.cold[act].ap -= MW_MED_AP_COST;
    g->world.hp[best] = fminf(g->world.cold[best].max_hp, g->world.hp[best] + 12.0f);
    if (best != g->maren_id) {
        g->world.yaw[g->maren_id] = atan2f(g->world.py[best] - g->world.py[g->maren_id],
                                           g->world.px[best] - g->world.px[g->maren_id]);
    }
    mk_anim_trigger(&g->world, g->maren_id, MK_ANIM_HEAL_USE, 0.56f);
    spawn_popup(g, g->world.px[best], g->world.py[best], g->world.pz[best], "+12 HP", 0xFF68F088u);
    push_sound(g, MW_SND_HEAL);
    set_log(g, "Maren applies field Med-Patch (+12 HP).");
    return 1;
}

int mw_game_activate_emp(MwGame *g) {
    uint32_t act, tgt = UINT32_MAX;
    float best_d = 999.0f;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    if (g->nila_id == UINT32_MAX || !(g->world.flags[g->nila_id] & MK_ENT_ALIVE) ||
        g->world.team[g->nila_id] != MK_TEAM_SQUAD) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;
    if (g->world.cold[act].ap < MW_EMP_AP_COST) { set_log(g, "Need 3.0 AP for EMP pulse."); return 0; }
    if (g->selected_enemy != UINT32_MAX && (g->world.flags[g->selected_enemy] & MK_ENT_ALIVE)) {
        tgt = g->selected_enemy;
    } else {
        for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
            float dx, dy, d;
            if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->world.team[i] != MK_TEAM_ENEMY) continue;
            dx = g->world.px[i] - g->world.px[g->nila_id];
            dy = g->world.py[i] - g->world.py[g->nila_id];
            d = sqrtf(dx * dx + dy * dy);
            if (d <= 9.5f && d < best_d) { best_d = d; tgt = i; }
        }
    }
    if (tgt == UINT32_MAX) { set_log(g, "No guard within 9.5 tiles for EMP."); return 0; }
    g->world.cold[act].ap -= MW_EMP_AP_COST;
    g->world.yaw[g->nila_id] = atan2f(g->world.py[tgt] - g->world.py[g->nila_id],
                                      g->world.px[tgt] - g->world.px[g->nila_id]);
    mk_anim_set_aim(&g->world, g->nila_id, g->world.yaw[g->nila_id]);
    mk_anim_trigger(&g->world, g->nila_id, MK_ANIM_THROW, 0.54f);
    g->world.hp[tgt] -= 6.0f;
    g->world.cold[tgt].ap -= 6.0f;
    if (g->world.cold[tgt].ap < 0.0f) g->world.cold[tgt].ap = 0.0f;
    g->unit_stance[tgt] |= MW_ST_SUPPRESS;
    g->unit_flash[tgt] = 0.25f;
    if (g->world.hp[tgt] > 0.0f) mk_anim_trigger(&g->world, tgt, MK_ANIM_FLINCH, 0.34f);
    spawn_vfx_tracer(g, g->world.px[g->nila_id], g->world.py[g->nila_id], g->world.pz[g->nila_id],
                     g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt], 0xFFFFE850u, 0.0f);
    spawn_vfx_ring(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt], 0xFFFFE850u);
    spawn_popup(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt], "EMP STUN!", 0xFF68E8FFu);
    push_sound(g, MW_SND_SHIFT);
    if (g->world.hp[tgt] <= 0.0f) {
        g->world.hp[tgt] = 0.0f;
        g->world.flags[tgt] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
        g->enemies_killed++;
        if (tgt == g->kess_id) {
            grant_kess_key(g, g->world.px[tgt], g->world.py[tgt], g->world.pz[tgt]);
        }
    }
    set_log(g, "Nila's EMP pulse jolts the guard (-6 HP, -6 AP, PINNED)!");
    check_end_conditions(g);
    return 1;
}

int mw_game_activate_shift(MwGame *g) {
    uint32_t oid = g->oran_id;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    if (oid == UINT32_MAX || !(g->world.flags[oid] & MK_ENT_ALIVE)) return 0;
    if (g->shift_charges == 0u) { set_log(g, "No SHIFT charges left."); return 0; }
    if (g->world.hp[oid] <= MW_SHIFT_HP_COST + 2.0f) { set_log(g, "Too injured for SHIFT strain (-6 HP)."); return 0; }
    if (g->world.cold[oid].ap < MW_SHIFT_AP_COST) { set_log(g, "Need 3.0 AP to SHIFT."); return 0; }
    g->world.cold[oid].ap -= MW_SHIFT_AP_COST;
    g->world.hp[oid] -= MW_SHIFT_HP_COST;
    g->shift_charges--;
    g->disguised_turns = 2u;
    mk_anim_trigger(&g->world, oid, MK_ANIM_DASH, 0.44f);
    spawn_vfx_ring(g, g->world.px[oid], g->world.py[oid], g->world.pz[oid], 0xFFF8D860u);
    spawn_popup(g, g->world.px[oid], g->world.py[oid], g->world.pz[oid], "SHIFT -6HP", 0xFF70D8FFu);
    push_sound(g, MW_SND_SHIFT);
    update_entity_tints(g);
    set_log(g, "SHIFT active (-6 HP)! Guards beyond 4.5 tiles hesitate.");
    return 1;
}

int mw_game_is_animating(const MwGame *g) {
    if (!g || g->phase != MW_PHASE_COMBAT) return 0;
    return (g->ai_turn_running || g->ai_q_head != g->ai_q_tail || g->combat_move.active) ? 1 : 0;
}

static const char *ai_role_name(uint8_t role) {
    switch (role) {
        case MW_ROLE_LEADER:     return "LEADER";
        case MW_ROLE_RIFLEMAN:   return "RIFLEMAN";
        case MW_ROLE_SCOUT:      return "SCOUT";
        case MW_ROLE_SUPPRESSOR: return "SUPPRESSOR";
        default:                 return "GUARD";
    }
}

static void ai_push(MwGame *g, uint8_t op, uint32_t unit, uint32_t tgt,
                    int32_t tx, int32_t ty, float delay, uint8_t attack_mode) {
    uint32_t next = (g->ai_q_head + 1u) % MW_MAX_AI_Q;
    MwAiStep *st;
    if (next == g->ai_q_tail) return;
    st = &g->ai_q[g->ai_q_head];
    memset(st, 0, sizeof(*st));
    st->op = op;
    st->attack_mode = attack_mode;
    st->unit_id = unit;
    st->target_id = tgt;
    st->tx = tx;
    st->ty = ty;
    st->delay = delay;
    g->ai_q_head = next;
    g->ai_acts_count++;
}

static uint32_t ai_select_target(MwGame *g, uint32_t unit) {
    uint32_t best = UINT32_MAX;
    float best_score = 99999.0f;
    for (uint32_t s = 0u; s < g->world.entity_count; ++s) {
        float dx, dy, d, score;
        if (!(g->world.flags[s] & MK_ENT_ALIVE) || g->world.team[s] != MK_TEAM_SQUAD) continue;
        dx = g->world.px[s] - g->world.px[unit];
        dy = g->world.py[s] - g->world.py[unit];
        d = sqrtf(dx * dx + dy * dy);
        if (s == g->oran_id && g->disguised_turns > 0u && d > 4.5f) {
            g->ai_fooled_count++;
            continue;
        }
        score = d;
        if (g->unit_role[unit] == MW_ROLE_LEADER && g->world.cold[s].max_hp > 0.0f) {
            score += 9.0f * (g->world.hp[s] / g->world.cold[s].max_hp); /* Finish wounded targets. */
        } else if (g->unit_role[unit] == MW_ROLE_SUPPRESSOR) {
            score -= fminf(g->world.cold[s].ap, 10.0f) * 0.35f; /* Pin the most dangerous action economy. */
        }
        if (score < best_score) { best_score = score; best = s; }
    }
    return best;
}

static int ai_tile_occupied(const MwGame *g, uint32_t self, int32_t tx, int32_t ty) {
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if (i != self && (g->world.flags[i] & MK_ENT_ALIVE) &&
            (int32_t)floorf(g->world.px[i]) == tx && (int32_t)floorf(g->world.py[i]) == ty) return 1;
    }
    return 0;
}

static float ai_score_position(MwGame *g, uint32_t unit, uint32_t target, int32_t tx, int32_t ty,
                               float path_cost, MwAttackMode mode, MwShotInfo *out_shot) {
    float ox = g->world.px[unit], oy = g->world.py[unit], oz = g->world.pz[unit];
    float dx = g->world.px[target] - ((float)tx + 0.5f);
    float dy = g->world.py[target] - ((float)ty + 0.5f);
    float d = sqrtf(dx * dx + dy * dy);
    float preferred = 6.5f, score;
    int cover = eval_tile_cover_tier(&g->world, tx, ty);
    MwShotInfo si;
    memset(&si, 0, sizeof(si));
    if (g->unit_role[unit] == MW_ROLE_RIFLEMAN) preferred = 9.0f;
    else if (g->unit_role[unit] == MW_ROLE_SUPPRESSOR) preferred = 7.0f;
    else if (g->unit_role[unit] == MW_ROLE_SCOUT) preferred = 4.5f;

    /* Shot rules are evaluated at the candidate tile, then the real unit is restored. */
    g->world.px[unit] = (float)tx + 0.5f;
    g->world.py[unit] = (float)ty + 0.5f;
    g->world.pz[unit] = mk_sample_ground_z(&g->world, g->world.px[unit], g->world.py[unit]);
    (void)mw_game_calc_shot(g, unit, target, mode, &si);
    g->world.px[unit] = ox; g->world.py[unit] = oy; g->world.pz[unit] = oz;
    if (out_shot) *out_shot = si;

    score = -0.30f * path_cost - fabsf(d - preferred) * 1.15f + (float)cover * 10.0f;
    if (si.has_los && si.in_range) {
        score += 48.0f + si.hit_chance * 32.0f + fminf(si.dmg, 30.0f) * 0.35f;
        score += (float)si.high_ground * 5.0f + (float)si.flanked * 8.0f;
        if (g->unit_role[unit] == MW_ROLE_SCOUT && si.flanked) score += 14.0f;
        if (g->unit_role[unit] == MW_ROLE_RIFLEMAN && si.high_ground) score += 9.0f;
        if (g->unit_role[unit] == MW_ROLE_SUPPRESSOR && (g->unit_stance[target] & MW_ST_SUPPRESS)) score -= 18.0f;
    } else {
        score -= 28.0f + d * 1.8f;
        if (si.has_los) score += 8.0f;
    }
    return score;
}

static void queue_enemy_turns(MwGame *g) {
    g->ai_q_head = g->ai_q_tail = 0u;
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        uint32_t target, best_steps = 0u;
        int32_t sx, sy, best_x, best_y, best_path[64];
        float ap, move_budget, best_cost = 0.0f, best_score = -99999.0f;
        MwAttackMode mode;
        MwShotInfo best_shot;
        int best_cover, will_fire = 0;
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->world.team[i] != MK_TEAM_ENEMY) continue;
        target = ai_select_target(g, i);
        if (target == UINT32_MAX) continue;
        if (g->unit_stance[i] & MW_ST_SUPPRESS) {
            g->world.cold[i].ap = fmaxf(0.0f, g->world.cold[i].ap - 3.0f);
        }
        g->unit_stance[i] &= (uint8_t)~MW_ST_BRACE; /* Last round's brace covered the player turn. */
        ap = g->world.cold[i].ap;
        mode = MW_ATK_SNAP;
        if (g->unit_role[i] == MW_ROLE_SUPPRESSOR && ap >= 4.0f &&
            !(g->unit_stance[target] & MW_ST_SUPPRESS)) mode = MW_ATK_SUPPRESS;
        else if ((g->unit_role[i] == MW_ROLE_RIFLEMAN || g->unit_role[i] == MW_ROLE_LEADER) && ap >= 5.0f) {
            mode = MW_ATK_AIMED;
        }
        move_budget = fmaxf(0.0f, ap - (mode == MW_ATK_AIMED ? 5.0f : (mode == MW_ATK_SUPPRESS ? 4.0f : 3.0f)));
        sx = (int32_t)floorf(g->world.px[i]); sy = (int32_t)floorf(g->world.py[i]);
        best_x = sx; best_y = sy;
        memset(&best_shot, 0, sizeof(best_shot));

        /* Deterministic local utility search: every role can reposition even with a clear shot. */
        for (int32_t dy = -2; dy <= 2; ++dy) {
            for (int32_t dx = -2; dx <= 2; ++dx) {
                int32_t tx = sx + dx, ty = sy + dy;
                int32_t path[64];
                uint32_t steps = 0u;
                float cost = 0.0f, score;
                MwShotInfo si;
                if (!(mk_get_tile(&g->world, tx, ty) & MK_TILE_WALKABLE) || ai_tile_occupied(g, i, tx, ty)) continue;
                if (tx != sx || ty != sy) {
                    steps = mk_find_path(&g->world, sx, sy, tx, ty, path, 32u, &cost);
                    if (steps == 0u || cost > move_budget + 0.001f) continue;
                }
                score = ai_score_position(g, i, target, tx, ty, cost, mode, &si);
                if (score > best_score) {
                    best_score = score; best_x = tx; best_y = ty; best_steps = steps; best_cost = cost; best_shot = si;
                    if (steps > 0u) memcpy(best_path, path, (size_t)steps * 2u * sizeof(int32_t));
                }
            }
        }
        for (uint32_t k = 0u; k < best_steps; ++k) {
            float dly = (k + 1u < best_steps) ? 0.0f : 0.08f;
            ai_push(g, MW_AI_MOVE_TILE, i, target, best_path[k * 2u], best_path[k * 2u + 1u], dly, mode);
        }
        if (best_shot.has_los && best_shot.in_range && ap >= best_cost + best_shot.ap_cost) {
            will_fire = 1;
            ai_push(g, MW_AI_FIRE, i, target, 0, 0, 0.25f, (uint8_t)mode);
        }
        best_cover = eval_tile_cover_tier(&g->world, best_x, best_y);
        if (best_cover > 0 && ap >= best_cost + (will_fire ? best_shot.ap_cost : 0.0f) + MW_BRACE_AP_COST) {
            ai_push(g, MW_AI_BRACE, i, target, 0, 0, 0.12f, (uint8_t)mode);
        }
        ai_push(g, MW_AI_END_ENEMY, i, target, 0, 0, 0.10f, (uint8_t)mode);
    }
    g->ai_turn_running = (g->ai_q_head != g->ai_q_tail) ? 1 : 0;
    g->ai_timer = 0.08f;
}

static void check_player_ambushes(MwGame *g, uint32_t moving_enemy) {
    if (!g || moving_enemy >= g->world.entity_count || !(g->world.flags[moving_enemy] & MK_ENT_ALIVE)) return;
    for (uint32_t s = 0u; s < g->world.entity_count; ++s) {
        char buf[128];
        MwShotInfo si;
        if (!(g->world.flags[s] & MK_ENT_ALIVE) || g->world.team[s] != MK_TEAM_SQUAD) continue;
        if (!(g->unit_stance[s] & MW_ST_AMBUSH)) continue;
        if (!guard_zone_contains(g, s, g->world.px[moving_enemy], g->world.py[moving_enemy])) continue;
        if (mw_game_calc_shot(g, s, moving_enemy, MW_ATK_SNAP, &si) && si.has_los && si.in_range) {
            if (execute_shot(g, s, moving_enemy, MW_ATK_SNAP, 1, buf, sizeof(buf))) {
                clear_guard_zone(g, s); /* One shot per activation; renew next round. */
                set_log(g, buf);
                check_end_conditions(g);
                return;
            }
        }
    }
}

static void refresh_unit_cover(MwGame *g, uint32_t u) {
    int cov;
    if (!g || u >= g->world.entity_count) return;
    cov = eval_tile_cover_tier(&g->world, (int32_t)floorf(g->world.px[u]), (int32_t)floorf(g->world.py[u]));
    g->world.flags[u] &= (uint8_t)~(MK_ENT_IN_COVER | MK_ENT_FULL_COVER);
    if (cov >= 1) g->world.flags[u] |= MK_ENT_IN_COVER;
    if (cov >= 2) g->world.flags[u] |= MK_ENT_FULL_COVER;
}

static void setup_combat_step(MwGame *g, uint32_t u, int32_t ntx, int32_t nty, int is_final_step) {
    int32_t cur_tx = (int32_t)floorf(g->world.px[u]);
    int32_t cur_ty = (int32_t)floorf(g->world.py[u]);
    float dx, dy, dist;
    int is_vault = mk_can_vault_between(&g->world, cur_tx, cur_ty, ntx, nty);

    g->combat_move.sx = g->world.px[u];
    g->combat_move.sy = g->world.py[u];
    g->combat_move.tx = (float)ntx + 0.5f;
    g->combat_move.ty = (float)nty + 0.5f;
    g->combat_move.step_t = 0.0f;
    g->combat_move.is_vault_step = is_vault;
    g->combat_move.mid_ambush_checked = 0;

    dx = g->combat_move.tx - g->combat_move.sx;
    dy = g->combat_move.ty - g->combat_move.sy;
    dist = sqrtf(dx * dx + dy * dy);
    if (is_vault) {
        g->combat_move.step_dur = 0.44f;
        mk_anim_trigger(&g->world, u, MK_ANIM_VAULT, 0.44f);
    } else {
        g->combat_move.step_dur = fmaxf(0.08f, dist / 5.2f);
        if (is_final_step && eval_tile_cover_tier(&g->world, ntx, nty) >= 1) {
            g->combat_move.step_dur = fmaxf(g->combat_move.step_dur, 0.40f);
            mk_anim_trigger(&g->world, u, MK_ANIM_DIVE_COVER, g->combat_move.step_dur);
        }
    }
}

static void start_combat_move_ex(MwGame *g, uint32_t unit_id, const int32_t *path,
                                 uint32_t steps, int is_enemy, int final_ends_move) {
    if (!g || unit_id >= g->world.entity_count || !path || steps == 0u) return;
    if (steps > 64u) steps = 64u;
    memset(&g->combat_move, 0, sizeof(g->combat_move));
    g->combat_move.active = 1;
    g->combat_move.is_enemy = is_enemy;
    g->combat_move.final_ends_move = final_ends_move;
    g->combat_move.unit_id = unit_id;
    g->combat_move.path_len = steps;
    g->combat_move.path_idx = 0u;
    memcpy(g->combat_move.path, path, (size_t)steps * 2u * sizeof(int32_t));
    setup_combat_step(g, unit_id, path[0], path[1], (steps == 1u) ? final_ends_move : 0);
}

static void start_combat_move(MwGame *g, uint32_t unit_id, const int32_t *path, uint32_t steps, int is_enemy) {
    start_combat_move_ex(g, unit_id, path, steps, is_enemy, 1);
}

static void update_combat_move(MwGame *g, float dt) {
    uint32_t u;
    float u_t, nx, ny, dx, dy;
    if (!g || !g->combat_move.active) return;
    u = g->combat_move.unit_id;
    if (g->phase != MW_PHASE_COMBAT || u >= g->world.entity_count || !(g->world.flags[u] & MK_ENT_ALIVE)) {
        g->combat_move.active = 0;
        return;
    }
    g->combat_move.step_t += dt;
    u_t = clampf(g->combat_move.step_t / (g->combat_move.step_dur > 1e-4f ? g->combat_move.step_dur : 0.1f), 0.0f, 1.0f);
    nx = g->combat_move.sx + (g->combat_move.tx - g->combat_move.sx) * u_t;
    ny = g->combat_move.sy + (g->combat_move.ty - g->combat_move.sy) * u_t;
    dx = g->combat_move.tx - g->combat_move.sx;
    dy = g->combat_move.ty - g->combat_move.sy;
    if (dx * dx + dy * dy > 1e-6f) {
        float tyaw = atan2f(dy, dx);
        float dyaw = wrap_angle_f(tyaw - g->world.yaw[u]);
        g->world.yaw[u] = wrap_angle_f(g->world.yaw[u] + dyaw * clampf(dt * 18.0f, 0.0f, 1.0f));
    }
    g->world.px[u] = nx;
    g->world.py[u] = ny;
    g->world.pz[u] = mk_sample_ground_z(&g->world, nx, ny);
    g->cam_goal[0] = nx;
    g->cam_goal[1] = ny;
    g->cam_goal[2] = g->world.pz[u] + 0.5f;
    g->follow_cam_dirty = 1;

    if (g->combat_move.is_vault_step && g->combat_move.is_enemy &&
        !g->combat_move.mid_ambush_checked && u_t >= 0.5f) {
        g->combat_move.mid_ambush_checked = 1;
        check_player_ambushes(g, u);
        if (g->phase != MW_PHASE_COMBAT || !(g->world.flags[u] & MK_ENT_ALIVE)) {
            g->combat_move.active = 0;
            return;
        }
    }

    if (g->combat_move.step_t >= g->combat_move.step_dur) {
        g->world.px[u] = g->combat_move.tx;
        g->world.py[u] = g->combat_move.ty;
        g->world.pz[u] = mk_sample_ground_z(&g->world, g->combat_move.tx, g->combat_move.ty);
        refresh_unit_cover(g, u);
        push_sound(g, MW_SND_MOVE);
        g->combat_move.path_idx++;
        if (g->combat_move.is_enemy) {
            check_player_ambushes(g, u);
            if (g->phase != MW_PHASE_COMBAT || !(g->world.flags[u] & MK_ENT_ALIVE)) {
                g->combat_move.active = 0;
                return;
            }
        }
        if (g->combat_move.path_idx < g->combat_move.path_len) {
            int32_t ntx = g->combat_move.path[g->combat_move.path_idx * 2u + 0u];
            int32_t nty = g->combat_move.path[g->combat_move.path_idx * 2u + 1u];
            int is_last = (g->combat_move.path_idx + 1u == g->combat_move.path_len) ? g->combat_move.final_ends_move : 0;
            setup_combat_step(g, u, ntx, nty, is_last);
        } else {
            g->combat_move.active = 0;
            if (!g->combat_move.is_enemy) {
                g->cursor_tx = (int32_t)floorf(g->world.px[u]);
                g->cursor_ty = (int32_t)floorf(g->world.py[u]);
                set_log(g, "Moved into position.");
            }
        }
    }
}

static void finish_enemy_round(MwGame *g) {
    uint32_t act;
    g->ai_turn_running = 0;
    if (g->phase != MW_PHASE_COMBAT) return;
    if (g->disguised_turns > 0u) g->disguised_turns--;
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if (g->world.team[i] == MK_TEAM_ENEMY) {
            g->unit_stance[i] &= (uint8_t)~MW_ST_SUPPRESS;
            g->world.cold[i].ap = g->world.cold[i].max_ap;
        }
        if (g->world.team[i] == MK_TEAM_SQUAD) {
            clear_guard_zone(g, i); /* Overwatch never carries into the next round. */
            g->unit_stance[i] &= (uint8_t)~(MW_ST_BRACE | MW_ST_SUPPRESS);
            g->world.cold[i].ap = g->world.cold[i].max_ap;
        }
    }
    /* Maren passive medic aura (+5 HP to injured allies within 4.5 tiles) */
    if (g->maren_id != UINT32_MAX && (g->world.flags[g->maren_id] & MK_ENT_ALIVE) &&
        g->world.team[g->maren_id] == MK_TEAM_SQUAD) {
        for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
            if (i == g->maren_id || !(g->world.flags[i] & MK_ENT_ALIVE) || g->world.team[i] != MK_TEAM_SQUAD) continue;
            float dx = g->world.px[i] - g->world.px[g->maren_id];
            float dy = g->world.py[i] - g->world.py[g->maren_id];
            if (sqrtf(dx * dx + dy * dy) <= 4.5f && g->world.hp[i] < g->world.cold[i].max_hp) {
                g->world.hp[i] = fminf(g->world.cold[i].max_hp, g->world.hp[i] + 5.0f);
                spawn_popup(g, g->world.px[i], g->world.py[i], g->world.pz[i], "+5 HP", 0xFF68F088u);
            }
        }
    }
    /* Rising tide surge only in Salt Cistern encounter */
    if (g->active_encounter == 0 && g->world.tactical.round_index >= g->tide_start_round &&
        g->last_surge_round < g->world.tactical.round_index) {
        g->last_surge_round = g->world.tactical.round_index;
        g->tide_level++;
        mw_world_update_water(g->tile_colors, &g->wdata, g->tide_level);
        g->tile_colors_dirty = 1;
        push_sound(g, MW_SND_TIDE);
        for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
            if (!(g->world.flags[i] & MK_ENT_ALIVE)) continue;
            if (mw_game_is_basin_tile(g, (int32_t)g->world.px[i], (int32_t)g->world.py[i])) {
                g->world.hp[i] -= 4.0f;
                spawn_popup(g, g->world.px[i], g->world.py[i], g->world.pz[i], "-4 TIDE", 0xFF40B8FFu);
                if (g->world.hp[i] <= 0.0f) {
                    g->world.hp[i] = 0.0f;
                    g->world.flags[i] &= (uint8_t)~(MK_ENT_ALIVE | MK_ENT_ACTIVE);
                    if (g->world.team[i] == MK_TEAM_ENEMY) g->enemies_killed++;
                    if (i == g->kess_id) grant_kess_key(g, g->world.px[i], g->world.py[i], g->world.pz[i]);
                }
            }
        }
    }
    g->world.tactical.round_index++;
    g->world.tactical.turn_cursor = 0u;
    (void)activate_due_reinforcements(g, g->world.tactical.round_index);
    g->save_dirty = 1;
    check_end_conditions(g);
    act = mk_tactical_active_unit(&g->world);
    if (g->phase == MW_PHASE_COMBAT && act != UINT32_MAX) {
        g->cursor_tx = (int32_t)g->world.px[act];
        g->cursor_ty = (int32_t)g->world.py[act];
        g->cam_goal[0] = g->world.px[act];
        g->cam_goal[1] = g->world.py[act];
        g->cam_goal[2] = g->world.pz[act] + 0.5f;
        g->follow_cam_dirty = 1;
    }
}

static void tick_ai_queue(MwGame *g, float dt) {
    if (!g->ai_turn_running || g->phase != MW_PHASE_COMBAT || g->combat_move.active) return;
    g->ai_timer -= dt;
    if (g->ai_timer > 0.0f) return;
    if (g->ai_q_tail == g->ai_q_head) { finish_enemy_round(g); return; }

    MwAiStep st = g->ai_q[g->ai_q_tail];
    g->ai_q_tail = (g->ai_q_tail + 1u) % MW_MAX_AI_Q;
    g->ai_timer = st.delay;

    if (st.unit_id >= g->world.entity_count || !(g->world.flags[st.unit_id] & MK_ENT_ALIVE)) return;
    if (st.op == MW_AI_MOVE_TILE) {
        /* Starting inside a guarded zone also triggers before the enemy steps out. */
        check_player_ambushes(g, st.unit_id);
        if (g->phase != MW_PHASE_COMBAT || !(g->world.flags[st.unit_id] & MK_ENT_ALIVE)) return;
        uint8_t tile = mk_get_tile(&g->world, st.tx, st.ty);
        int32_t ox_tile = (int32_t)floorf(g->world.px[st.unit_id]);
        int32_t oy_tile = (int32_t)floorf(g->world.py[st.unit_id]);
        int is_adj = (ox_tile >= st.tx - 1 && ox_tile <= st.tx + 1 &&
                      oy_tile >= st.ty - 1 && oy_tile <= st.ty + 1 &&
                      (ox_tile != st.tx || oy_tile != st.ty)) ? 1 : 0;
        int is_vault = (!is_adj && mk_can_vault_between(&g->world, ox_tile, oy_tile, st.tx, st.ty)) ? 1 : 0;
        float step_cost;
        if (is_vault) {
            step_cost = 2.15f * ((tile & MK_TILE_DIFFICULT) ? 1.5f : 1.0f);
        } else {
            step_cost = (ox_tile != st.tx && oy_tile != st.ty) ? 1.41421356f : 1.0f;
            if (tile & MK_TILE_DIFFICULT) step_cost *= 2.0f;
        }
        if ((tile & MK_TILE_WALKABLE) && (is_adj || is_vault) &&
            !ai_tile_occupied(g, st.unit_id, st.tx, st.ty) &&
            g->world.cold[st.unit_id].ap + 0.001f >= step_cost) {
            int32_t step_xy[2] = { st.tx, st.ty };
            int more_moves = (g->ai_q_tail != g->ai_q_head &&
                              g->ai_q[g->ai_q_tail].op == MW_AI_MOVE_TILE &&
                              g->ai_q[g->ai_q_tail].unit_id == st.unit_id) ? 1 : 0;
            g->world.cold[st.unit_id].ap = fmaxf(0.0f, g->world.cold[st.unit_id].ap - step_cost);
            start_combat_move_ex(g, st.unit_id, step_xy, 1u, 1, more_moves ? 0 : 1);
        }
    } else if (st.op == MW_AI_FIRE) {
        char buf[128], tagged[160];
        MwAttackMode mode = (MwAttackMode)st.attack_mode;
        MwShotInfo si;
        if (st.target_id < g->world.entity_count && (g->world.flags[st.target_id] & MK_ENT_ALIVE) &&
            mw_game_calc_shot(g, st.unit_id, st.target_id, mode, &si) && si.has_los && si.in_range &&
            g->world.cold[st.unit_id].ap + 0.001f >= si.ap_cost) {
            g->world.cold[st.unit_id].ap = fmaxf(0.0f, g->world.cold[st.unit_id].ap - si.ap_cost);
            if (execute_shot(g, st.unit_id, st.target_id, mode, 0, buf, sizeof(buf))) {
                snprintf(tagged, sizeof(tagged), "%s · %s", ai_role_name(g->unit_role[st.unit_id]), buf);
                set_log(g, tagged);
                check_end_conditions(g);
            }
        }
    } else if (st.op == MW_AI_BRACE) {
        if (g->world.cold[st.unit_id].ap >= MW_BRACE_AP_COST && !(g->unit_stance[st.unit_id] & MW_ST_BRACE)) {
            g->world.cold[st.unit_id].ap -= MW_BRACE_AP_COST;
            g->unit_stance[st.unit_id] |= MW_ST_BRACE;
            spawn_popup(g, g->world.px[st.unit_id], g->world.py[st.unit_id], g->world.pz[st.unit_id],
                        "GUARD BRACED", 0xFF70D8FFu);
        }
    }
}

int mw_game_end_turn(MwGame *g) {
    uint32_t next_idx, tries = 0u;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    check_end_conditions(g);
    if (g->phase != MW_PHASE_COMBAT) return 1;
    g->turns_taken++;
    g->selected_enemy = UINT32_MAX;
    g->goal_tx = -1; g->goal_ty = -1;
    /* Advance to next alive squad unit; otherwise run enemy AI queue */
    while (tries < g->world.tactical.order_count) {
        g->world.tactical.turn_cursor++;
        ++tries;
        if (g->world.tactical.turn_cursor >= g->world.tactical.order_count) break;
        next_idx = g->world.tactical.order_ids[g->world.tactical.turn_cursor];
        if ((g->world.flags[next_idx] & MK_ENT_ALIVE) && g->world.team[next_idx] == MK_TEAM_SQUAD) {
            g->cursor_tx = (int32_t)g->world.px[next_idx];
            g->cursor_ty = (int32_t)g->world.py[next_idx];
            g->cam_goal[0] = g->world.px[next_idx];
            g->cam_goal[1] = g->world.py[next_idx];
            g->cam_goal[2] = g->world.pz[next_idx] + 0.5f;
            g->follow_cam_dirty = 1;
            push_sound(g, MW_SND_UI_TICK);
            return 1;
        }
    }
    queue_enemy_turns(g);
    if (!g->ai_turn_running) finish_enemy_round(g);
    return 1;
}

static uint32_t find_enemy_at(const MwGame *g, int32_t tx, int32_t ty) {
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_ENEMY &&
            (int32_t)g->world.px[i] == tx && (int32_t)g->world.py[i] == ty) {
            return i;
        }
    }
    return UINT32_MAX;
}

static void preview_tile(MwGame *g, int32_t tx, int32_t ty) {
    uint32_t en = find_enemy_at(g, tx, ty);
    uint32_t act = mk_tactical_active_unit(&g->world);
    if (en != UINT32_MAX && act != UINT32_MAX) {
        MwShotInfo si;
        g->selected_enemy = en;
        g->goal_tx = -1; g->goal_ty = -1;
        if (mw_game_calc_shot(g, act, en, g->atk_mode, &si) && si.has_los && si.in_range) {
            char buf[144];
            snprintf(buf, sizeof(buf), "[%s %.0fAP] %.0f%% hit · %.0f%% crit · %.0f dmg",
                     mw_game_atk_mode_label(g->atk_mode), si.ap_cost,
                     si.hit_chance * 100.0f, si.crit_chance * 100.0f, si.dmg);
            set_log(g, buf);
        } else {
            set_log(g, si.has_los ? "Target out of weapon range." : "No line of sight.");
        }
    } else if (mk_get_tile(&g->world, tx, ty) & MK_TILE_WALKABLE) {
        g->selected_enemy = UINT32_MAX;
        g->goal_tx = tx; g->goal_ty = ty;
    } else {
        g->selected_enemy = UINT32_MAX;
        g->goal_tx = -1; g->goal_ty = -1;
    }
}

static const char *squad_unit_name(const MwGame *g, uint32_t u) {
    if (u == g->tarek_id) return "TAREK";
    if (u == g->maren_id) return "MAREN";
    if (u == g->nila_id)  return "NILA";
    return "ORAN";
}

int mw_game_tap_world(MwGame *g, float nx, float ny) {
    float hit[3];
    int32_t tx, ty;
    if (!g) return 0;
    if (g->show_help) { g->show_help = 0; push_sound(g, MW_SND_UI_TICK); return 1; }
    if (g->info_open) { mw_game_close_info(g); return 1; }
    if (g->phase == MW_PHASE_CINE) { mw_game_skip_cine(g); return 1; }
    if (g->phase == MW_PHASE_STORY || g->phase == MW_PHASE_ENDED) return 0;
    if (!mk_cam_pick_ground(&g->world.cam, nx, ny, 0.0f, hit)) return 0;
    tx = (int32_t)floorf(hit[0]); ty = (int32_t)floorf(hit[1]);

    if (g->phase == MW_PHASE_EXPLORE) {
        if ((mk_get_tile(&g->world, tx, ty) & MK_TILE_WALKABLE) && g->oran_id != UINT32_MAX) {
            int32_t sx = (int32_t)floorf(g->world.px[g->oran_id]);
            int32_t sy = (int32_t)floorf(g->world.py[g->oran_id]);
            float cost = 0.0f;
            if (sx == tx && sy == ty) {
                g->walk_path_len = 0u;
                g->walk_path_idx = 0u;
            } else {
                uint32_t steps = mk_find_path(&g->world, sx, sy, tx, ty,
                                              g->walk_path, 192u, &cost);
                if (steps == 0u) return 0;
                g->walk_path_len = steps;
                g->walk_path_idx = 0u;
            }
            g->walk_gx = (float)tx + 0.5f;
            g->walk_gy = (float)ty + 0.5f;
            g->walk_goal_active = 1;
            push_sound(g, MW_SND_UI_TICK);
            return 1;
        }
        return 0;
    }
    if (mw_game_is_animating(g)) return 0;
    /* Tapping a different alive squad ally switches active unit directly! */
    {
        uint32_t act = mk_tactical_active_unit(&g->world);
        for (uint32_t c = 0u; c < g->world.tactical.order_count; ++c) {
            uint32_t uid = g->world.tactical.order_ids[c];
            if (uid == act || !(g->world.flags[uid] & MK_ENT_ALIVE) || g->world.team[uid] != MK_TEAM_SQUAD) continue;
            if ((int32_t)floorf(g->world.px[uid]) == tx && (int32_t)floorf(g->world.py[uid]) == ty) {
                char msg[96];
                g->world.tactical.turn_cursor = c;
                g->cursor_active = 1;
                g->cursor_tx = tx; g->cursor_ty = ty;
                g->selected_enemy = UINT32_MAX;
                g->goal_tx = -1; g->goal_ty = -1;
                g->cam_goal[0] = g->world.px[uid];
                g->cam_goal[1] = g->world.py[uid];
                g->cam_goal[2] = g->world.pz[uid] + 0.5f;
                g->follow_cam_dirty = 1;
                snprintf(msg, sizeof(msg), "%s selected · %.1f AP", squad_unit_name(g, uid), g->world.cold[uid].ap);
                set_log(g, msg);
                push_sound(g, MW_SND_UI_TICK);
                return 1;
            }
        }
    }
    if (g->cursor_active && g->cursor_tx == tx && g->cursor_ty == ty) {
        return mw_game_cursor_confirm(g);
    }
    g->cursor_active = 1;
    g->cursor_tx = tx; g->cursor_ty = ty;
    preview_tile(g, tx, ty);
    push_sound(g, MW_SND_UI_TICK);
    return 1;
}

void mw_game_cursor_move(MwGame *g, int32_t sx, int32_t sy) {
    int32_t tx, ty;
    float fx, fy, fl, rx, ry, wx, wy;
    if (!g) return;
    if (g->show_help) return;
    if (g->phase == MW_PHASE_STORY) { mw_game_dlg_move(g, sy != 0 ? -sy : sx); return; }
    if (g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return;
    fx = g->world.cam.target[0] - g->world.cam.eye[0];
    fy = g->world.cam.target[1] - g->world.cam.eye[1];
    fl = sqrtf(fx * fx + fy * fy);
    if (fl < 1e-4f) { fx = 1.0f; fy = 0.0f; } else { fx /= fl; fy /= fl; }
    rx = fy; ry = -fx;
    wx = rx * (float)sx + fx * (float)sy;
    wy = ry * (float)sx + fy * (float)sy;
    if (fabsf(wx) >= fabsf(wy)) { tx = g->cursor_tx + (wx > 0.0f ? 1 : -1); ty = g->cursor_ty; }
    else { tx = g->cursor_tx; ty = g->cursor_ty + (wy > 0.0f ? 1 : -1); }
    if (tx < 0) tx = 0;
    if (ty < 0) ty = 0;
    if (tx >= (int32_t)MW_MAP_W) tx = (int32_t)MW_MAP_W - 1;
    if (ty >= (int32_t)MW_MAP_H) ty = (int32_t)MW_MAP_H - 1;
    g->cursor_active = 1;
    g->cursor_tx = tx; g->cursor_ty = ty;
    preview_tile(g, tx, ty);
    push_sound(g, MW_SND_UI_TICK);
}

int mw_game_cursor_confirm(MwGame *g) {
    uint32_t act;
    if (!g) return 0;
    if (g->show_help) { g->show_help = 0; push_sound(g, MW_SND_UI_TICK); return 1; }
    if (g->info_open) { mw_game_close_info(g); return 1; }
    if (g->phase == MW_PHASE_CINE) { mw_game_skip_cine(g); return 1; }
    if (g->phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g->story);
        if (b && b->kind == MW_BEAT_CHOICE && !g->story.showing_outcome) {
            return mw_game_choose_dialogue(g, g->dlg_cursor);
        }
        return mw_game_advance_story(g);
    }
    if (g->phase == MW_PHASE_EXPLORE) return mw_game_interact(g);
    if (g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || g->world.team[act] != MK_TEAM_SQUAD) return 0;

    if (g->selected_enemy != UINT32_MAX && (g->world.flags[g->selected_enemy] & MK_ENT_ALIVE)) {
        MwShotInfo si;
        char buf[144];
        if (!mw_game_calc_shot(g, act, g->selected_enemy, g->atk_mode, &si) || !si.has_los || !si.in_range) {
            set_log(g, si.has_los ? "Target out of range." : "No line of sight.");
            return 0;
        }
        if (g->world.cold[act].ap < si.ap_cost) {
            set_log(g, "Not enough AP for this attack mode.");
            return 0;
        }
        g->world.cold[act].ap -= si.ap_cost;
        (void)execute_shot(g, act, g->selected_enemy, g->atk_mode, 0, buf, sizeof(buf));
        set_log(g, buf);
        check_end_conditions(g);
        return 1;
    }
    if (g->goal_tx >= 0 && g->goal_ty >= 0) {
        int32_t sx = (int32_t)floorf(g->world.px[act]);
        int32_t sy = (int32_t)floorf(g->world.py[act]);
        int32_t path[64 * 2];
        float cost = 0.0f;
        uint32_t steps = 0u;
        if ((mk_get_tile(&g->world, g->goal_tx, g->goal_ty) & MK_TILE_WALKABLE) &&
            !ai_tile_occupied(g, act, g->goal_tx, g->goal_ty) &&
            (sx != g->goal_tx || sy != g->goal_ty)) {
            steps = mk_find_path(&g->world, sx, sy, g->goal_tx, g->goal_ty, path, 64u, &cost);
        }
        if (steps > 0u && cost <= g->world.cold[act].ap + 1e-4f) {
            g->world.cold[act].ap = fmaxf(0.0f, g->world.cold[act].ap - cost);
            g->unit_stance[act] &= (uint8_t)~MW_ST_BRACE;
            g->goal_tx = -1; g->goal_ty = -1;
            start_combat_move(g, act, path, steps, 0);
            set_log(g, "Moving into position...");
            return 1;
        }
        set_log(g, "Not enough AP or blocked tile.");
        return 0;
    }
    return 0;
}

void mw_game_cursor_focus_unit(MwGame *g) {
    uint32_t act;
    if (!g) return;
    if (g->phase == MW_PHASE_EXPLORE && g->oran_id != UINT32_MAX) {
        g->cam_goal[0] = g->world.px[g->oran_id];
        g->cam_goal[1] = g->world.py[g->oran_id];
        g->cam_goal[2] = g->world.pz[g->oran_id] + 0.5f;
        g->follow_cam_dirty = 1;
        return;
    }
    act = mk_tactical_active_unit(&g->world);
    if (act != UINT32_MAX) {
        g->cursor_tx = (int32_t)floorf(g->world.px[act]);
        g->cursor_ty = (int32_t)floorf(g->world.py[act]);
        g->selected_enemy = UINT32_MAX;
        g->goal_tx = -1; g->goal_ty = -1;
        g->cam_goal[0] = g->world.px[act];
        g->cam_goal[1] = g->world.py[act];
        g->cam_goal[2] = g->world.pz[act] + 0.5f;
        g->follow_cam_dirty = 1;
    }
}

void mw_game_cursor_cancel(MwGame *g) {
    uint32_t act;
    if (!g) return;
    if (g->show_help) { g->show_help = 0; push_sound(g, MW_SND_UI_TICK); return; }
    if (g->info_open) { mw_game_close_info(g); return; }
    if (g->phase == MW_PHASE_EXPLORE) { mw_game_cursor_focus_unit(g); push_sound(g, MW_SND_UI_TICK); return; }
    if (g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return;
    act = mk_tactical_active_unit(&g->world);
    if (act != UINT32_MAX && g->cursor_tx == (int32_t)floorf(g->world.px[act]) &&
        g->cursor_ty == (int32_t)floorf(g->world.py[act]) && g->selected_enemy == UINT32_MAX) {
        (void)mw_game_activate_brace(g);
        return;
    }
    mw_game_cursor_focus_unit(g);
    push_sound(g, MW_SND_UI_TICK);
}

void mw_game_cursor_cycle_enemy(MwGame *g, int dir) {
    uint32_t enemies[MW_MAX_ENTITIES], n = 0u, act, pick;
    float key[MW_MAX_ENTITIES];
    int cur_idx = -1, next_idx;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return;
    act = mk_tactical_active_unit(&g->world);
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_ENEMY) {
            float sc = 1000.0f;
            if (act != UINT32_MAX) {
                float dx = g->world.px[i] - g->world.px[act];
                float dy = g->world.py[i] - g->world.py[act];
                float d = sqrtf(dx * dx + dy * dy);
                MwShotInfo si;
                int shootable = (mw_game_calc_shot(g, act, i, g->atk_mode, &si) && si.has_los && si.in_range) ? 1 : 0;
                sc = (shootable ? 0.0f : 500.0f) + d;
            }
            enemies[n] = i;
            key[n] = sc;
            ++n;
        }
    }
    if (n == 0u) return;
    /* Deterministic sort: clear-LoS in-range targets first, nearest to farthest */
    for (uint32_t i = 1u; i < n; ++i) {
        uint32_t eid = enemies[i];
        float kv = key[i];
        int32_t j = (int32_t)i - 1;
        while (j >= 0 && (key[j] > kv || (key[j] == kv && enemies[j] > eid))) {
            enemies[j + 1] = enemies[j];
            key[j + 1] = key[j];
            --j;
        }
        enemies[j + 1] = eid;
        key[j + 1] = kv;
    }
    for (uint32_t i = 0u; i < n; ++i) {
        if (enemies[i] == g->selected_enemy) { cur_idx = (int)i; break; }
    }
    if (cur_idx < 0) {
        next_idx = (dir < 0) ? (int)(n - 1u) : 0;
    } else {
        int step = (dir < 0) ? -1 : 1;
        next_idx = (cur_idx + step + (int)n) % (int)n;
    }
    g->pad_enemy_cycle = (uint32_t)next_idx;
    pick = enemies[(uint32_t)next_idx];
    g->cursor_active = 1;
    g->cursor_tx = (int32_t)floorf(g->world.px[pick]);
    g->cursor_ty = (int32_t)floorf(g->world.py[pick]);
    preview_tile(g, g->cursor_tx, g->cursor_ty);
    /* Smoothly frame target (weighted toward target while keeping shooter context) */
    if (act != UINT32_MAX) {
        g->cam_goal[0] = g->world.px[act] * 0.35f + g->world.px[pick] * 0.65f;
        g->cam_goal[1] = g->world.py[act] * 0.35f + g->world.py[pick] * 0.65f;
        g->cam_goal[2] = g->world.pz[pick] + 0.5f;
        g->follow_cam_dirty = 1;
        {
            MwShotInfo si;
            char buf[160];
            if (mw_game_calc_shot(g, act, pick, g->atk_mode, &si) && si.has_los && si.in_range) {
                snprintf(buf, sizeof(buf), "TGT %d/%u · %s · [%s %.0fAP] %.0f%% hit · %.0f dmg",
                         next_idx + 1, n, ai_role_name(g->unit_role[pick]),
                         mw_game_atk_mode_label(g->atk_mode), si.ap_cost,
                         si.hit_chance * 100.0f, si.dmg);
            } else {
                snprintf(buf, sizeof(buf), "TGT %d/%u · %s · %s",
                         next_idx + 1, n, ai_role_name(g->unit_role[pick]),
                         si.has_los ? "Out of range" : "No line of sight");
            }
            set_log(g, buf);
        }
    }
    push_sound(g, MW_SND_UI_TICK);
}

void mw_game_cursor_next_enemy(MwGame *g) {
    mw_game_cursor_cycle_enemy(g, 1);
}

void mw_game_cursor_prev_enemy(MwGame *g) {
    mw_game_cursor_cycle_enemy(g, -1);
}

int mw_game_cycle_squad_unit(MwGame *g) {
    uint32_t cnt, cur, pick_c = UINT32_MAX, fallback_c = UINT32_MAX;
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    cnt = g->world.tactical.order_count;
    if (cnt == 0u) return 0;
    cur = g->world.tactical.turn_cursor;
    for (uint32_t off = 1u; off < cnt; ++off) {
        uint32_t c = (cur + off) % cnt;
        uint32_t uid = g->world.tactical.order_ids[c];
        if (!(g->world.flags[uid] & MK_ENT_ALIVE) || g->world.team[uid] != MK_TEAM_SQUAD) continue;
        if (fallback_c == UINT32_MAX) fallback_c = c;
        if (g->world.cold[uid].ap >= 1.0f) { pick_c = c; break; }
    }
    if (pick_c == UINT32_MAX) pick_c = fallback_c;
    if (pick_c == UINT32_MAX || pick_c == cur) {
        mw_game_cursor_focus_unit(g);
        push_sound(g, MW_SND_UI_TICK);
        return 0;
    }
    {
        uint32_t uid = g->world.tactical.order_ids[pick_c];
        char msg[96];
        g->world.tactical.turn_cursor = pick_c;
        g->cursor_active = 1;
        g->cursor_tx = (int32_t)floorf(g->world.px[uid]);
        g->cursor_ty = (int32_t)floorf(g->world.py[uid]);
        g->selected_enemy = UINT32_MAX;
        g->goal_tx = -1; g->goal_ty = -1;
        g->cam_goal[0] = g->world.px[uid];
        g->cam_goal[1] = g->world.py[uid];
        g->cam_goal[2] = g->world.pz[uid] + 0.5f;
        g->follow_cam_dirty = 1;
        snprintf(msg, sizeof(msg), "%s active · %.1f AP", squad_unit_name(g, uid), g->world.cold[uid].ap);
        set_log(g, msg);
        push_sound(g, MW_SND_UI_TICK);
    }
    return 1;
}

int mw_game_activate_special(MwGame *g) {
    uint32_t act;
    if (!g) return 0;
    if (g->phase == MW_PHASE_EXPLORE) {
        mw_game_recenter_cam(g);
        return 1;
    }
    if (g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g)) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX) return 0;
    if (act == g->oran_id)  return mw_game_activate_shift(g);
    if (act == g->maren_id) return mw_game_activate_med(g);
    if (act == g->nila_id)  return mw_game_activate_emp(g);
    return mw_game_activate_brace(g);
}

void mw_game_recenter_cam(MwGame *g) {
    if (!g) return;
    reset_camera_to_oran(g);
    push_sound(g, MW_SND_UI_TICK);
}

/* ---- Versioned Save / Load (MWSV v3 + FNV-1a checksum) ---- */
typedef struct MwSaveEnt {
    float px, py, pz, yaw, hp, max_hp, dmg, range, max_ap, ap;
    uint8_t team, flags, enc, role, stance, reserve;
    uint16_t mesh;
} MwSaveEnt;

typedef struct MwSaveBlob {
    uint32_t magic, version, payload_size, checksum;
    int32_t  phase, outcome, active_enc;
    uint32_t rng_seed, tide_level, tide_start_round, last_surge_round;
    uint32_t shift_charges, disguised_turns, enemies_killed, turns_taken;
    uint32_t salvage, voss_tier, dmg_bonus, max_hp_bonus, enc_cleared_count;
    uint8_t  enc_cleared[MW_ENC_COUNT];
    uint8_t  interact_used[MW_MAX_INTERACTS];
    uint8_t  last_zone;
    uint8_t  pad0;
    uint32_t oran_id, tarek_id, maren_id, nila_id, kess_id, bram_id, voss_id, pip_id, shard_id, dren_id;
    MwStoryState     story;
    MK_TacticalState tactical;
    uint32_t entity_count;
    MwSaveEnt ents[MW_MAX_ENTITIES];
    char     event_log[160];
} MwSaveBlob;

static uint32_t fnv1a_32(const void *data, size_t n) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t h = 2166136261u;
    for (size_t i = 0u; i < n; ++i) { h ^= (uint32_t)p[i]; h *= 16777619u; }
    return h;
}

static size_t save_payload_offset(void) { return offsetof(MwSaveBlob, phase); }

int mw_game_save_file(const MwGame *g, const char *path) {
    MwSaveBlob b;
    FILE *fp;
    if (!g || !path || !path[0]) return 0;
    memset(&b, 0, sizeof(b));
    b.magic = MW_SAVE_MAGIC;
    b.version = MW_SAVE_VERSION;
    b.payload_size = (uint32_t)(sizeof(b) - save_payload_offset());
    b.phase = (int32_t)g->phase;
    b.outcome = (int32_t)g->outcome;
    b.active_enc = g->active_encounter;
    b.rng_seed = g->rng_seed;
    b.tide_level = g->tide_level;
    b.tide_start_round = g->tide_start_round;
    b.last_surge_round = g->last_surge_round;
    b.shift_charges = g->shift_charges;
    b.disguised_turns = g->disguised_turns;
    b.enemies_killed = g->enemies_killed;
    b.turns_taken = g->turns_taken;
    b.salvage = g->salvage;
    b.voss_tier = g->voss_tier;
    b.dmg_bonus = g->dmg_bonus;
    b.max_hp_bonus = g->max_hp_bonus;
    b.enc_cleared_count = g->enc_cleared_count;
    memcpy(b.enc_cleared, g->enc_cleared, sizeof(b.enc_cleared));
    for (uint32_t i = 0u; i < g->interact_count && i < MW_MAX_INTERACTS; ++i) {
        b.interact_used[i] = g->interacts[i].used;
    }
    b.last_zone = g->last_zone;
    b.oran_id = g->oran_id; b.tarek_id = g->tarek_id; b.maren_id = g->maren_id; b.nila_id = g->nila_id;
    b.kess_id = g->kess_id; b.bram_id = g->bram_id; b.voss_id = g->voss_id; b.pip_id = g->pip_id;
    b.shard_id = g->shard_id; b.dren_id = g->dren_id;
    b.story = g->story;
    b.tactical = g->world.tactical;
    b.entity_count = g->world.entity_count < MW_MAX_ENTITIES ? g->world.entity_count : MW_MAX_ENTITIES;
    for (uint32_t i = 0u; i < b.entity_count; ++i) {
        MwSaveEnt *e = &b.ents[i];
        e->px = g->world.px[i]; e->py = g->world.py[i]; e->pz = g->world.pz[i]; e->yaw = g->world.yaw[i];
        e->hp = g->world.hp[i]; e->max_hp = g->world.cold[i].max_hp;
        e->dmg = g->world.cold[i].damage; e->range = g->world.cold[i].weapon_range;
        e->max_ap = g->world.cold[i].max_ap; e->ap = g->world.cold[i].ap;
        e->team = g->world.team[i]; e->flags = g->world.flags[i];
        e->enc = g->unit_enc[i]; e->role = g->unit_role[i]; e->reserve = g->unit_reserve[i];
        e->stance = (uint8_t)(g->unit_stance[i] & (uint8_t)~MW_ST_AMBUSH); e->mesh = g->world.mesh_id[i];
    }
    snprintf(b.event_log, sizeof(b.event_log), "%s", g->event_log);
    b.checksum = fnv1a_32((const uint8_t *)&b + save_payload_offset(), b.payload_size);
    fp = fopen(path, "wb");
    if (!fp) return 0;
    size_t nw = fwrite(&b, 1u, sizeof(b), fp);
    fclose(fp);
    return (nw == sizeof(b)) ? 1 : 0;
}

static int read_valid_save(const char *path, MwSaveBlob *out) {
    FILE *fp;
    if (!path || !path[0] || !out) return 0;
    fp = fopen(path, "rb");
    if (!fp) return 0;
    if (fread(out, 1u, sizeof(*out), fp) != sizeof(*out)) { fclose(fp); return 0; }
    fclose(fp);
    if (out->magic != MW_SAVE_MAGIC || out->version != MW_SAVE_VERSION) return 0;
    if (out->payload_size != (uint32_t)(sizeof(*out) - save_payload_offset())) return 0;
    return (fnv1a_32((const uint8_t *)out + save_payload_offset(), out->payload_size) == out->checksum) ? 1 : 0;
}

int mw_game_has_save_file(const char *path) {
    MwSaveBlob b;
    return read_valid_save(path, &b);
}

int mw_game_load_file(MwGame *g, const char *path) {
    MwSaveBlob b;
    if (!g || !read_valid_save(path, &b)) return 0;
    g->phase = (MwPhase)b.phase;
    g->outcome = (MwOutcome)b.outcome;
    g->active_encounter = b.active_enc;
    g->pending_enc_after_scene = -1;
    g->rng_seed = b.rng_seed;
    g->tide_level = b.tide_level;
    g->tide_start_round = b.tide_start_round;
    g->last_surge_round = b.last_surge_round;
    g->shift_charges = b.shift_charges;
    g->disguised_turns = b.disguised_turns;
    g->enemies_killed = b.enemies_killed;
    g->turns_taken = b.turns_taken;
    g->salvage = b.salvage;
    g->voss_tier = b.voss_tier;
    g->dmg_bonus = b.dmg_bonus;
    g->max_hp_bonus = b.max_hp_bonus;
    g->enc_cleared_count = b.enc_cleared_count;
    memcpy(g->enc_cleared, b.enc_cleared, sizeof(g->enc_cleared));
    g->story = b.story;
    g->last_zone = b.last_zone;
    g->oran_id = b.oran_id; g->tarek_id = b.tarek_id; g->maren_id = b.maren_id; g->nila_id = b.nila_id;
    g->kess_id = b.kess_id; g->bram_id = b.bram_id; g->voss_id = b.voss_id; g->pip_id = b.pip_id;
    g->shard_id = b.shard_id; g->dren_id = b.dren_id;
    g->cellmate_id = UINT32_MAX; g->nila_npc_id = UINT32_MAX;
    g->cellmate_called = 1;
    g->info_open = 0; g->ai_turn_running = 0; g->ai_q_head = g->ai_q_tail = 0u;
    memset(&g->combat_move, 0, sizeof(g->combat_move));
    memset(&g->explore_vault, 0, sizeof(g->explore_vault));
    g->selected_enemy = UINT32_MAX; g->goal_tx = -1; g->goal_ty = -1;
    g->move_ix = 0.0f; g->move_iy = 0.0f; g->walk_goal_active = 0;
    g->walk_path_len = 0u; g->walk_path_idx = 0u;
    g->cine_mode = MW_CINE_NONE; g->cine_t = 0.0f; g->cine_dur = 0.0f;
    g->cine_target_scene = -1; g->cine_target_enc = -1;
    g->cine_focus_unit = UINT32_MAX; g->cine_walkout_unit = UINT32_MAX;
    g->cine_walkout_unit2 = UINT32_MAX; g->cine_walkout_next_enc = -1;
    g->cine_letterbox = 0.0f; g->cine_breach_fired = 0;
    g->opening_cine_done = 1;
    g->alert_active = 0.0f; g->alert_inter_idx = -1; g->bark_cooldown = 0.0f;
    memset(g->unit_alert, 0, sizeof(g->unit_alert));
    memset(g->interact_barked, 0, sizeof(g->interact_barked));

    mk_world_reset(&g->world);
    mw_world_build(&g->world, g->tile_colors, &g->wdata, g->tide_level);
    if (g->story.flags & MW_FLAG_CELL_UNLOCKED) open_oran_cell_gate(g);
    if (g->story.flags & MW_FLAG_CELL_OPENED)   open_tomas_cell_gate(g);
    if (g->story.flags & MW_FLAG_ALLY_NILA)     open_nila_cage(g);
    g->tile_colors_dirty = 1;
    mw_world_setup_lights(&g->world, (g->story.scenes_done_mask & (1u << MW_SCENE_BREACH)) ? 1 : 0,
                          (g->story.flags & MW_FLAG_SHARD_PURGED) ? 1 : 0,
                          (g->story.flags & MW_FLAG_STEAM_VENTED) ? 1 : 0);
    populate_interacts(g);
    for (uint32_t i = 0u; i < g->interact_count && i < MW_MAX_INTERACTS; ++i) {
        g->interacts[i].used = b.interact_used[i];
        if (g->interacts[i].kind == MW_INT_SCENE && g->interacts[i].param == MW_SCENE_KESS &&
            (g->story.flags & MW_FLAG_LEFT_ENGINEER) && !g->enc_cleared[0]) {
            g->interacts[i].kind = MW_INT_ENCOUNTER;
            g->interacts[i].param = 0u;
            g->interacts[i].auto_trigger = 0u;
            g->interacts[i].used = 0u;
            snprintf(g->interacts[i].label, sizeof(g->interacts[i].label), "FIGHT KESS");
        }
    }
    for (uint32_t i = 0u; i < MW_MAX_ENTITIES; ++i) clear_guard_zone(g, i);
    for (uint32_t i = 0u; i < b.entity_count && i < MW_MAX_ENTITIES; ++i) {
        const MwSaveEnt *e = &b.ents[i];
        uint32_t id = mk_spawn_entity(&g->world, e->px, e->py, e->pz, 0.0f, 0.0f, 0.0f,
                                      0.42f, e->hp, 18.0f, e->team, e->flags, e->mesh, 0u);
        if (id != UINT32_MAX && id < MW_MAX_ENTITIES) {
            g->world.yaw[id] = e->yaw;
            g->unit_base_yaw[id] = e->yaw;
            g->world.cold[id].max_hp = e->max_hp;
            g->world.cold[id].damage = e->dmg;
            g->world.cold[id].weapon_range = e->range;
            g->world.cold[id].max_ap = e->max_ap;
            g->world.cold[id].ap = e->ap;
            g->unit_enc[id] = e->enc;
            g->unit_role[id] = e->role;
            g->unit_reserve[id] = e->reserve;
            g->unit_stance[id] = (uint8_t)(e->stance & (uint8_t)~MW_ST_AMBUSH);
            g->guard_tx[id] = -1;
            g->guard_ty[id] = -1;
            mk_anim_snap_pose(&g->world, id);
            if (e->role == 2u && e->team == MK_TEAM_NEUTRAL) {
                if (e->px >= 2.5f && e->px <= 9.0f && fabsf(e->py - 10.5f) < 1.5f) g->cellmate_id = id;
                if (fabsf(e->px - 25.5f) < 1.2f && fabsf(e->py - 51.5f) < 1.2f) g->nila_npc_id = id;
            }
        }
    }
    if (g->cellmate_id == UINT32_MAX && g->world.entity_count < MW_MAX_ENTITIES) {
        g->cellmate_id = spawn_unit(g, 4.0f, 10.0f, MK_TEAM_NEUTRAL, MK_MESH_CIVILIAN, 30.0f, 0.0f, 1.0f, 0.0f, 255u, 2u);
        if (g->cellmate_id != UINT32_MAX) g->world.yaw[g->cellmate_id] = 0.0f;
    }
    if (g->nila_npc_id == UINT32_MAX && g->nila_id == UINT32_MAX && g->world.entity_count < MW_MAX_ENTITIES) {
        g->nila_npc_id = spawn_unit(g, 25.0f, 51.0f, MK_TEAM_NEUTRAL, MK_MESH_CIVILIAN, 44.0f, 0.0f, 1.0f, 0.0f, 255u, 2u);
        if (g->nila_npc_id != UINT32_MAX) g->world.yaw[g->nila_npc_id] = -2.35f;
    }
    if (g->oran_id < g->world.entity_count) {
        g->world.mesh_id[g->oran_id] = (g->story.flags & MW_FLAG_CELL_UNLOCKED) ? MK_MESH_RANGER : MK_MESH_CIVILIAN;
    }
    if (g->cellmate_id < g->world.entity_count) g->world.mesh_id[g->cellmate_id] = MK_MESH_CIVILIAN;
    if (g->nila_npc_id < g->world.entity_count && g->nila_id != g->nila_npc_id) g->world.mesh_id[g->nila_npc_id] = MK_MESH_CIVILIAN;
    if (g->nila_id < g->world.entity_count) g->world.mesh_id[g->nila_id] = MK_MESH_RANGER;
    if (g->voss_id < g->world.entity_count) g->world.mesh_id[g->voss_id] = MK_MESH_TRADER;
    if (g->pip_id < g->world.entity_count) g->world.mesh_id[g->pip_id] = MK_MESH_CIVILIAN;
    if (g->maren_id < g->world.entity_count) g->world.mesh_id[g->maren_id] = MK_MESH_MEDIC;
    g->world.tactical = b.tactical;
    for (uint32_t i = 0u; i < 16u; ++i) {
        g->crumb_x[i] = g->world.px[g->oran_id];
        g->crumb_y[i] = g->world.py[g->oran_id];
    }
    update_entity_tints(g);
    reset_camera_to_oran(g);
    step_world(g, 0.016f);
    snprintf(g->event_log, sizeof(g->event_log), "%s", b.event_log);
    push_sound(g, MW_SND_UI_CONFIRM);
    return 1;
}

/* ---- Per-frame step ---- */
void mw_game_tick(MwGame *g, float dt) {
    if (!g) return;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;
    g->sim_time += dt;

    /* Remove previous frame camera shake before smoothing */
    g->world.cam.target[0] -= g->shake_ox;
    g->world.cam.target[1] -= g->shake_oy;
    g->shake_ox = 0.0f; g->shake_oy = 0.0f;

    if (g->breach_flash > 0.0f) g->breach_flash = fmaxf(0.0f, g->breach_flash - dt * 1.4f);
    if (g->zone_banner_timer > 0.0f) g->zone_banner_timer = fmaxf(0.0f, g->zone_banner_timer - dt);
    {
        float lb_goal = (g->phase == MW_PHASE_CINE) ? 1.0f : 0.0f;
        g->cine_letterbox += (lb_goal - g->cine_letterbox) * clampf(dt * 8.0f, 0.0f, 1.0f);
    }
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES; ++i) {
        if (g->unit_flash[i] > 0.0f) {
            g->unit_flash[i] = fmaxf(0.0f, g->unit_flash[i] - dt);
            g->entity_tints_dirty = 1;
        }
    }
    for (uint32_t i = 0u; i < MW_MAX_VFX; ++i) {
        MwVfx *v = &g->vfx[i];
        if (v->kind == MW_VFX_NONE) continue;
        v->age += dt;
        if (v->age >= v->life) { v->kind = MW_VFX_NONE; continue; }
        if (v->age >= 0.0f && (v->kind == MW_VFX_SPARK || v->kind == MW_VFX_RING)) {
            v->x0 += v->vx * dt;
            v->y0 += v->vy * dt;
            v->z0 += v->vz * dt;
            if (v->kind == MW_VFX_SPARK) v->vz -= 9.8f * dt;
        }
    }
    for (uint32_t i = 0u; i < MW_MAX_POPUPS; ++i) {
        if (!g->popups[i].active) continue;
        g->popups[i].age += dt;
        if (g->popups[i].age >= g->popups[i].life) g->popups[i].active = 0u;
    }

    if (g->phase == MW_PHASE_STORY && mw_story_is_fullscreen(&g->story)) {
        g->world.cam.yaw += dt * 0.09f;
    } else if (g->phase == MW_PHASE_CINE) {
        update_cine(g, dt);
    } else if (g->phase == MW_PHASE_EXPLORE) {
        update_explore(g, dt);
    } else if (g->phase == MW_PHASE_COMBAT) {
        update_combat_move(g, dt);
        tick_ai_queue(g, dt);
    }

    if (g->follow_cam_dirty && g->phase != MW_PHASE_CINE) {
        float k = clampf(dt * 7.5f, 0.0f, 1.0f);
        float *t = g->world.cam.target;
        t[0] += (g->cam_goal[0] - t[0]) * k;
        t[1] += (g->cam_goal[1] - t[1]) * k;
        t[2] += (g->cam_goal[2] - t[2]) * k;
        if (fabsf(g->cam_goal[0] - t[0]) < 0.04f && fabsf(g->cam_goal[1] - t[1]) < 0.04f) {
            g->follow_cam_dirty = 0;
        }
    }

    if (g->cam_shake > 0.0f) {
        g->cam_shake = fmaxf(0.0f, g->cam_shake - dt * 1.6f);
        g->shake_ox = sinf(g->sim_time * 79.0f) * g->cam_shake * 0.45f;
        g->shake_oy = cosf(g->sim_time * 67.0f) * g->cam_shake * 0.45f;
        g->world.cam.target[0] += g->shake_ox;
        g->world.cam.target[1] += g->shake_oy;
    }
    mk_cam_update(&g->world.cam);
    update_entity_tints(g);
    step_world(g, dt);

    /* Append dynamic muzzle/tracer glow lights */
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
            l->intensity = 3.2f * (1.0f - t);
        }
    }
}

/* ---- World-to-screen projection ---- */
static int project_world_label(const MK_Camera3D *cam, float wx, float wy, float wz,
                               float max_sy, float *out_sx, float *out_sy) {
    const float *m = cam->view_proj;
    float cx = m[0] * wx + m[4] * wy + m[8]  * wz + m[12];
    float cy = m[1] * wx + m[5] * wy + m[9]  * wz + m[13];
    float cw = m[3] * wx + m[7] * wy + m[11] * wz + m[15];
    if (cw <= 0.1f) return 0;
    float sx = 0.5f + 0.5f * (cx / cw);
    float sy = 0.5f - 0.5f * (cy / cw);
    if (sx < -0.05f || sx > 1.05f || sy < 0.06f || sy > max_sy) return 0;
    *out_sx = sx; *out_sy = sy;
    return 1;
}

uint32_t mw_game_build_labels(const MwGame *g, MwLabel *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    uint32_t act = (g->phase == MW_PHASE_COMBAT) ? mk_tactical_active_unit(&g->world) : UINT32_MAX;
    float ox = (g->oran_id != UINT32_MAX) ? g->world.px[g->oran_id] : 0.0f;
    float oy = (g->oran_id != UINT32_MAX) ? g->world.py[g->oran_id] : 0.0f;
    float max_sy = (g->phase == MW_PHASE_STORY) ? 0.48f : 0.90f;
    if (!g || !out || max_out == 0u || g->phase == MW_PHASE_ENDED) return 0u;
    if (g->info_open) return 0u;
    if (g->phase == MW_PHASE_STORY && (mw_story_is_fullscreen(&g->story) || g->story.showing_outcome)) return 0u;
    if (g->phase == MW_PHASE_CINE && g->cine_mode != MW_CINE_OPENING) return 0u;

    /* Unit nameplates (nearby in explore, focused in opening cine, all active in combat) */
    for (uint32_t i = 0u; i < g->world.entity_count && cnt < max_out; ++i) {
        float sx, sy, dx, dy, dist;
        int role_mode = (g->phase == MW_PHASE_EXPLORE || g->phase == MW_PHASE_CINE || g->phase == MW_PHASE_STORY);
        int breach_story = (g->phase == MW_PHASE_STORY && g->story.active_scene == MW_SCENE_BREACH);
        const char *al_pfx = "";
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->unit_reserve[i] > 0u) continue;
        dx = g->world.px[i] - ox; dy = g->world.py[i] - oy;
        dist = sqrtf(dx * dx + dy * dy);
        if (g->phase == MW_PHASE_EXPLORE && dist > 15.0f && g->world.team[i] != MK_TEAM_SQUAD) continue;
        if (g->phase == MW_PHASE_STORY && dist > 14.0f && i != g->tarek_id && i != g->maren_id && i != g->oran_id) continue;
        if (g->phase == MW_PHASE_CINE && i != g->oran_id && i != g->kess_id &&
            i != g->tarek_id && i != g->maren_id) continue;
        if (g->phase == MW_PHASE_COMBAT && g->world.team[i] == MK_TEAM_NEUTRAL && dist > 14.0f) continue;
        if (g->phase == MW_PHASE_COMBAT && g->unit_enc[i] != 255u &&
            g->unit_enc[i] != (uint8_t)g->active_encounter && dist > 14.0f) continue;
        if (!project_world_label(&g->world.cam, g->world.px[i], g->world.py[i],
                                 g->world.pz[i] + (g->unit_role[i] == 1u ? 3.1f : 2.75f), max_sy, &sx, &sy)) continue;
        MwLabel *l = &out[cnt++];
        float mhp = g->world.cold[i].max_hp > 0.1f ? g->world.cold[i].max_hp : 1.0f;
        l->sx = sx; l->sy = sy;
        l->hp_frac = (g->phase == MW_PHASE_COMBAT && g->world.team[i] != MK_TEAM_NEUTRAL)
                     ? clampf(g->world.hp[i] / mhp, 0.0f, 1.0f) : -1.0f;
        l->is_active = (i == act || (g->phase == MW_PHASE_EXPLORE && i < MW_MAX_ENTITIES && g->unit_alert[i] > 0.08f)) ? 1u : 0u;
        l->cover_tier = (g->phase == MW_PHASE_COMBAT && g->world.team[i] != MK_TEAM_NEUTRAL)
                      ? (uint8_t)eval_tile_cover_tier(&g->world, (int32_t)g->world.px[i], (int32_t)g->world.py[i]) : 0u;
        l->cover_mask = (g->phase == MW_PHASE_COMBAT && g->world.team[i] != MK_TEAM_NEUTRAL)
                      ? mk_cover_direction_mask(&g->world, (int32_t)g->world.px[i], (int32_t)g->world.py[i]) : 0u;
        l->stance = (i < MW_MAX_ENTITIES) ? g->unit_stance[i] : 0u;
        if (role_mode && i < MW_MAX_ENTITIES && g->unit_alert[i] > 0.08f) {
            al_pfx = (g->unit_alert[i] >= 0.72f) ? "! " : "? ";
        }
        if (i == g->oran_id)       { l->kind = MW_LBL_ORAN; snprintf(l->text, sizeof(l->text), "%s", g->disguised_turns > 0u ? "ORAN [MASKED]" : "ORAN"); }
        else if (i == g->tarek_id) { l->kind = MW_LBL_ALLY; snprintf(l->text, sizeof(l->text), "%s", breach_story ? "TAREK · VAELOR REBEL" : (role_mode ? "TAREK · REBEL" : "TAREK")); }
        else if (i == g->maren_id) { l->kind = MW_LBL_MAREN; snprintf(l->text, sizeof(l->text), "%s", breach_story ? "MAREN · CONCORD MEDIC" : (role_mode ? "MAREN · MEDIC" : "MAREN")); }
        else if (i == g->nila_id)  { l->kind = MW_LBL_NILA; snprintf(l->text, sizeof(l->text), "%s", role_mode ? "NILA · EMP" : "NILA"); }
        else if (i == g->kess_id)  { l->kind = MW_LBL_WARDEN; snprintf(l->text, sizeof(l->text), "%s%s", al_pfx, role_mode ? "KESS · JAILER" : "KESS"); }
        else if (i == g->bram_id)  { l->kind = MW_LBL_WARDEN; snprintf(l->text, sizeof(l->text), "%s%s", al_pfx, role_mode ? "BRAM · FOREMAN" : "BRAM"); }
        else if (i == g->voss_id)     { l->kind = MW_LBL_NPC; snprintf(l->text, sizeof(l->text), "VOSS · SMUGGLER"); }
        else if (i == g->pip_id)      { l->kind = MW_LBL_NPC; snprintf(l->text, sizeof(l->text), "PIP · DOCK KID"); }
        else if (i == g->cellmate_id) { l->kind = MW_LBL_PRISONER; snprintf(l->text, sizeof(l->text), "%s", (g->story.flags & MW_FLAG_CELL_OPENED) ? "TOMAS · FREED" : ((g->story.flags & MW_FLAG_CELL2_KEY) ? "TOMAS · [A] UNLOCK" : "TOMAS · INMATE")); }
        else if (i == g->nila_npc_id && g->nila_id != g->nila_npc_id) { l->kind = MW_LBL_NILA; snprintf(l->text, sizeof(l->text), "NILA · CAGED"); }
        else if (i == g->shard_id)    { l->kind = MW_LBL_EXTRACT; snprintf(l->text, sizeof(l->text), "SOLIS · AI CORE"); }
        else if (i == g->dren_id)     { l->kind = MW_LBL_BOSS; snprintf(l->text, sizeof(l->text), "%s%s", al_pfx, role_mode ? "DREN · CAPTAIN" : "CAPT. DREN"); }
        else                          { l->kind = MW_LBL_ENEMY; snprintf(l->text, sizeof(l->text), "%s%s", al_pfx, ai_role_name(g->unit_role[i])); }
    }

    /* Nearby interactable labels in exploration mode */
    if (g->phase == MW_PHASE_EXPLORE) {
        for (uint32_t i = 0u; i < g->interact_count && cnt < max_out; ++i) {
            const MwInteract *it = &g->interacts[i];
            float sx, sy, dx, dy, lz;
            int on_prop;
            if (it->used || it->auto_trigger || it->kind == MW_INT_SCENE) continue;
            if (it->kind == MW_INT_CELLMATE || it->kind == MW_INT_NILA ||
                it->kind == MW_INT_VOSS || it->kind == MW_INT_PIP) continue; /* Character pill already sits above NPC */
            dx = it->wx - ox; dy = it->wy - oy;
            if (dx * dx + dy * dy > 196.0f) continue;
            on_prop = (mk_get_tile(&g->world, (int32_t)floorf(it->wx), (int32_t)floorf(it->wy)) & MK_TILE_LOW_COVER) != 0;
            lz = mk_sample_ground_z(&g->world, it->wx, it->wy) + (on_prop ? 1.62f : 1.85f);
            if (!project_world_label(&g->world.cam, it->wx, it->wy, lz, max_sy, &sx, &sy)) continue;
            MwLabel *l = &out[cnt++];
            l->sx = sx; l->sy = sy; l->hp_frac = -1.0f;
            l->kind = (it->kind == MW_INT_SKIFF) ? MW_LBL_EXTRACT : MW_LBL_INTERACT;
            l->is_active = ((int)i == g->nearest_interact) ? 1u : 0u;
            l->cover_tier = 0u; l->cover_mask = 0u; l->stance = 0u;
            snprintf(l->text, sizeof(l->text), "%s", it->label);
        }
    }
    return cnt;
}

uint32_t mw_game_build_popups(const MwGame *g, MwPopupScreen *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    if (!g || !out || max_out == 0u) return 0u;
    for (uint32_t i = 0u; i < MW_MAX_POPUPS && cnt < max_out; ++i) {
        const MwPopup *p = &g->popups[i];
        float t, sx, sy;
        if (!p->active) continue;
        t = p->age / p->life;
        if (!project_world_label(&g->world.cam, p->wx, p->wy, p->wz + t * 1.45f, 0.96f, &sx, &sy)) continue;
        out[cnt].sx = sx; out[cnt].sy = sy;
        out[cnt].alpha = (t < 0.65f) ? 1.0f : (1.0f - (t - 0.65f) / 0.35f);
        out[cnt].argb = p->argb;
        snprintf(out[cnt].text, sizeof(out[cnt].text), "%s", p->text);
        ++cnt;
    }
    return cnt;
}

uint32_t mw_game_build_beams(const MwGame *g, MwBeamScreen *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    if (!g || !out || max_out == 0u) return 0u;
    for (uint32_t i = 0u; i < MW_MAX_VFX && cnt < max_out; ++i) {
        const MwVfx *v = &g->vfx[i];
        if (v->kind == MW_VFX_TRACER && v->age >= 0.0f) {
            float t = v->age / v->life;
            float t_head = clampf(t * 2.2f, 0.0f, 1.0f);
            float t_tail = clampf((t - 0.25f) * 1.6f, 0.0f, 1.0f);
            float ax = v->x0 + (v->x1 - v->x0) * t_tail, ay = v->y0 + (v->y1 - v->y0) * t_tail, az = v->z0 + (v->z1 - v->z0) * t_tail;
            float bx = v->x0 + (v->x1 - v->x0) * t_head, by = v->y0 + (v->y1 - v->y0) * t_head, bz = v->z0 + (v->z1 - v->z0) * t_head;
            float x0, y0, x1, y1;
            if (!project_world_label(&g->world.cam, ax, ay, az, 1.2f, &x0, &y0) ||
                !project_world_label(&g->world.cam, bx, by, bz, 1.2f, &x1, &y1)) continue;
            out[cnt].x0 = x0; out[cnt].y0 = y0; out[cnt].x1 = x1; out[cnt].y1 = y1;
            out[cnt].mx = x0; out[cnt].my = y0; out[cnt].has_muzzle = 0;
            out[cnt].alpha = clampf(1.0f - t * t, 0.0f, 1.0f);
            out[cnt].width = 4.6f; out[cnt].argb = abgr_to_argb(v->abgr);
            ++cnt;
        } else if (v->kind == MW_VFX_MUZZLE && v->age >= 0.0f) {
            float mx, my;
            if (!project_world_label(&g->world.cam, v->x0, v->y0, v->z0, 1.2f, &mx, &my)) continue;
            out[cnt].x0 = out[cnt].x1 = out[cnt].mx = mx;
            out[cnt].y0 = out[cnt].y1 = out[cnt].my = my;
            out[cnt].has_muzzle = 1;
            out[cnt].alpha = clampf(1.0f - (v->age / v->life), 0.0f, 1.0f);
            out[cnt].width = 24.0f; out[cnt].argb = abgr_to_argb(v->abgr);
            ++cnt;
        }
    }
    return cnt;
}

typedef struct MwWorldProp {
    float    wx, wy, wz;
    float    yaw;
    float    scale;
    uint16_t mesh_id;
    uint32_t abgr;
} MwWorldProp;

static const MwWorldProp MW_WORLD_PROPS[] = {
    /* Zone 1: Salt Cistern (cells, drain manifolds, breach barricades, lanterns) */
    {  1.6f,  5.5f, 0.00f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFD8D0C4u },
    {  1.6f, 11.2f, 0.00f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFD8D0C4u },
    { 19.4f,  5.4f, 0.00f,  1.57f, 1.00f, MK_MESH_LAMP_POST,   0xFFD8D0C4u },
    { 11.4f, 17.6f, 0.00f, -1.57f, 1.00f, MK_MESH_LAMP_POST,   0xFFD8D0C4u },
    { 23.2f, 12.6f, 0.00f,  3.14f, 1.00f, MK_MESH_LAMP_POST,   0xFFD8D0C4u },
    {  8.5f, 25.8f, 0.00f,  0.00f, 1.02f, MK_MESH_LAMP_POST,   0xFFC8B8C0u },
    { 17.3f, 25.8f, 0.00f,  3.14f, 1.02f, MK_MESH_LAMP_POST,   0xFFC8B8C0u },
    {  5.2f, 16.0f, 0.00f,  0.00f, 1.00f, MK_MESH_PIPE_ARCH,   0xFFC4B8A8u },
    { 23.3f,  4.2f, 0.00f,  1.57f, 1.00f, MK_MESH_PIPE_ARCH,   0xFFC4B8A8u },
    {  2.2f, 24.5f, 0.00f,  0.00f, 1.00f, MK_MESH_PIPE_ARCH,   0xFFC4B8A8u },
    { 10.5f, 22.8f, 0.00f,  0.00f, 1.00f, MK_MESH_SANDBAGS,    0xFFD8D0C0u },
    { 14.5f, 22.8f, 0.00f,  0.00f, 1.00f, MK_MESH_SANDBAGS,    0xFFD8D0C0u },
    { 16.5f, 15.2f, 0.00f,  1.57f, 0.95f, MK_MESH_SANDBAGS,    0xFFD8D0C0u },
    { 23.0f,  2.2f, 0.00f,  0.40f, 1.00f, MK_MESH_CRATE_STACK, 0xFFD4C8B8u },
    {  2.4f, 15.2f, 0.00f,  1.57f, 0.95f, MK_MESH_CRATE_STACK, 0xFFD4C8B8u },
    { 17.2f,  4.2f, 0.00f,  0.00f, 0.96f, MK_MESH_FUEL_BARREL, 0xFFE8D8D0u },
    { 16.4f,  3.8f, 0.00f,  0.50f, 0.90f, MK_MESH_FUEL_BARREL, 0xFFE8D8D0u },
    { 18.6f, 20.6f, 0.00f,  0.00f, 0.96f, MK_MESH_FUEL_BARREL, 0xFFE8D8D0u },

    /* Zone 2: Rust Foundry (forge pipes, catwalk lamps, furnace desk, hazard barrels) */
    { 12.4f, 34.0f, 0.72f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFD0C4B8u },
    { 18.4f, 44.5f, 0.72f,  3.14f, 1.00f, MK_MESH_LAMP_POST,   0xFFD0C4B8u },
    { 20.2f, 50.8f, 0.00f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFD0C4B8u },
    { 29.2f, 40.5f, 0.00f,  3.14f, 1.00f, MK_MESH_LAMP_POST,   0xFFD0C4B8u },
    {  2.4f, 39.5f, 0.00f,  1.57f, 1.15f, MK_MESH_PIPE_ARCH,   0xFFB8A090u },
    { 28.5f, 38.5f, 0.00f,  1.57f, 1.15f, MK_MESH_PIPE_ARCH,   0xFFB8A090u },
    {  6.0f, 52.8f, 0.00f,  0.00f, 1.10f, MK_MESH_PIPE_ARCH,   0xFFB8A090u },
    { 14.5f, 53.2f, 0.00f,  0.00f, 1.10f, MK_MESH_PIPE_ARCH,   0xFFB8A090u },
    {  2.6f, 31.8f, 0.00f,  0.20f, 1.05f, MK_MESH_CRATE_STACK, 0xFFC8B4A0u },
    { 28.5f, 31.8f, 0.00f,  1.40f, 1.05f, MK_MESH_CRATE_STACK, 0xFFC8B4A0u },
    { 28.4f, 46.0f, 0.00f,  0.80f, 0.95f, MK_MESH_CRATE_STACK, 0xFFC8B4A0u },
    { 12.6f, 40.2f, 0.72f,  0.00f, 0.96f, MK_MESH_FUEL_BARREL, 0xFFE8D0C0u },
    { 18.4f, 37.5f, 0.72f,  0.40f, 0.96f, MK_MESH_FUEL_BARREL, 0xFFE8D0C0u },
    { 10.2f, 49.4f, 0.00f,  0.00f, 0.92f, MK_MESH_FUEL_BARREL, 0xFFE8D0C0u },
    { 15.5f, 44.8f, 0.72f,  3.14f, 1.00f, MK_MESH_CONSOLE,     0xFFD8C8B8u },
    {  9.4f, 49.4f, 0.00f, -1.57f, 0.95f, MK_MESH_CONSOLE,     0xFFD8C8B8u },

    /* Zone 3: Sunken Market & Canal (bridge lanterns, stacked cargo, checkpoint sandbags) */
    { 39.3f,  7.6f, 0.00f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFE4D8C4u },
    { 44.7f, 11.4f, 0.00f,  3.14f, 1.00f, MK_MESH_LAMP_POST,   0xFFE4D8C4u },
    { 39.3f, 18.6f, 0.00f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFE4D8C4u },
    { 44.7f, 22.4f, 0.00f,  3.14f, 1.00f, MK_MESH_LAMP_POST,   0xFFE4D8C4u },
    { 33.2f, 12.6f, 0.00f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFE4D8C4u },
    { 55.2f, 12.2f, 0.00f,  3.14f, 1.00f, MK_MESH_LAMP_POST,   0xFFE4D8C4u },
    { 28.5f,  2.5f, 0.00f,  0.30f, 1.00f, MK_MESH_CRATE_STACK, 0xFFE0D0B8u },
    { 28.5f, 24.8f, 0.00f,  1.20f, 1.05f, MK_MESH_CRATE_STACK, 0xFFE0D0B8u },
    { 54.8f,  3.0f, 0.00f,  0.60f, 1.00f, MK_MESH_CRATE_STACK, 0xFFE0D0B8u },
    { 54.8f, 25.0f, 0.00f,  1.70f, 1.00f, MK_MESH_CRATE_STACK, 0xFFE0D0B8u },
    { 45.2f, 11.0f, 0.00f,  1.57f, 1.00f, MK_MESH_SANDBAGS,    0xFFE2D6C0u },
    { 45.2f, 17.5f, 0.00f,  1.57f, 1.00f, MK_MESH_SANDBAGS,    0xFFE2D6C0u },
    { 38.4f,  5.2f, 0.00f,  0.00f, 0.94f, MK_MESH_FUEL_BARREL, 0xFFE8D8C8u },
    { 48.2f,  7.2f, 0.00f,  0.00f, 0.94f, MK_MESH_FUEL_BARREL, 0xFFE8D8C8u },

    /* Zone 4: Archive Vault (chiller conduits, CRT consoles, cathedral pylon lamps) */
    { 42.6f, 33.2f, 0.00f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFD0DCE8u },
    { 50.4f, 33.2f, 0.00f,  3.14f, 1.00f, MK_MESH_LAMP_POST,   0xFFD0DCE8u },
    { 42.6f, 51.4f, 0.00f,  0.00f, 1.00f, MK_MESH_LAMP_POST,   0xFFD0DCE8u },
    { 50.4f, 51.4f, 0.00f,  3.14f, 1.00f, MK_MESH_LAMP_POST,   0xFFD0DCE8u },
    { 43.8f, 43.0f, 0.00f,  0.00f, 1.00f, MK_MESH_CONSOLE,     0xFFE8F0F8u },
    { 54.2f, 41.8f, 0.36f,  0.00f, 1.00f, MK_MESH_CONSOLE,     0xFFE8F0F8u },
    { 54.2f, 44.8f, 0.36f,  0.00f, 1.00f, MK_MESH_CONSOLE,     0xFFE8F0F8u },
    { 35.2f, 43.2f, 0.00f,  1.57f, 1.10f, MK_MESH_PIPE_ARCH,   0xFFB8C8DCu },
    { 58.6f, 33.4f, 0.00f,  0.00f, 1.05f, MK_MESH_PIPE_ARCH,   0xFFB8C8DCu },
    { 58.6f, 52.6f, 0.00f,  0.00f, 1.05f, MK_MESH_PIPE_ARCH,   0xFFB8C8DCu },

    /* Zone 5: Cargo Yards (crane floodlamps, freight stacks, ambush sandbags, Dren radio desk) */
    { 61.4f, 12.2f, 0.00f,  0.00f, 1.02f, MK_MESH_LAMP_POST,   0xFFD6DCE2u },
    { 70.5f, 11.4f, 0.00f,  1.57f, 1.02f, MK_MESH_LAMP_POST,   0xFFD6DCE2u },
    { 79.8f, 11.6f, 0.72f,  3.14f, 1.02f, MK_MESH_LAMP_POST,   0xFFD6DCE2u },
    { 79.8f, 17.8f, 0.72f,  3.14f, 1.02f, MK_MESH_LAMP_POST,   0xFFD6DCE2u },
    { 73.8f, 26.2f, 0.00f,  3.14f, 1.02f, MK_MESH_LAMP_POST,   0xFFD6DCE2u },
    { 60.8f,  3.2f, 0.00f,  0.10f, 1.12f, MK_MESH_CRATE_STACK, 0xFFD4CCC0u },
    { 68.5f,  2.8f, 0.00f,  1.50f, 1.08f, MK_MESH_CRATE_STACK, 0xFFD4CCC0u },
    { 80.6f,  3.4f, 0.00f,  0.40f, 1.10f, MK_MESH_CRATE_STACK, 0xFFD4CCC0u },
    { 80.6f, 25.4f, 0.00f,  1.30f, 1.05f, MK_MESH_CRATE_STACK, 0xFFD4CCC0u },
    { 65.8f, 12.0f, 0.00f,  1.57f, 1.00f, MK_MESH_SANDBAGS,    0xFFD8D2C6u },
    { 72.4f, 15.2f, 0.00f,  1.57f, 1.00f, MK_MESH_SANDBAGS,    0xFFD8D2C6u },
    { 66.2f, 16.4f, 0.00f,  0.00f, 0.98f, MK_MESH_FUEL_BARREL, 0xFFE8D8D0u },
    { 74.4f, 12.6f, 0.00f,  0.00f, 0.98f, MK_MESH_FUEL_BARREL, 0xFFE8D8D0u },
    { 76.5f, 25.4f, 0.00f, -1.57f, 1.05f, MK_MESH_CONSOLE,     0xFFE0D4C4u },

    /* Zone 6: Sky-Dock Pier (Kestrel-9 extraction hover-skiff + beacon lamps + pier defenses) */
    { 79.4f, 43.2f, 0.72f,  0.00f, 1.32f, MK_MESH_SKIFF,       0xFFD4DEE6u },
    { 64.2f, 39.8f, 0.36f,  0.00f, 1.04f, MK_MESH_LAMP_POST,   0xFFD8E4ECu },
    { 64.2f, 46.8f, 0.36f,  0.00f, 1.04f, MK_MESH_LAMP_POST,   0xFFD8E4ECu },
    { 75.2f, 35.2f, 0.72f,  0.78f, 1.04f, MK_MESH_LAMP_POST,   0xFFD8E4ECu },
    { 75.2f, 50.8f, 0.72f, -0.78f, 1.04f, MK_MESH_LAMP_POST,   0xFFD8E4ECu },
    { 70.2f, 31.6f, 0.36f,  1.57f, 1.04f, MK_MESH_LAMP_POST,   0xFFD8E4ECu },
    { 69.4f, 41.2f, 0.36f,  1.57f, 1.05f, MK_MESH_SANDBAGS,    0xFFD8DCE2u },
    { 69.4f, 45.2f, 0.36f,  1.57f, 1.05f, MK_MESH_SANDBAGS,    0xFFD8DCE2u },
    { 64.6f, 32.0f, 0.36f,  0.20f, 1.05f, MK_MESH_CRATE_STACK, 0xFFD4DCE4u },
    { 64.6f, 52.8f, 0.36f,  1.40f, 1.05f, MK_MESH_CRATE_STACK, 0xFFD4DCE4u },
    { 74.5f, 45.4f, 0.72f,  3.14f, 1.00f, MK_MESH_CONSOLE,     0xFFE0ECE8u },
    { 76.6f, 37.2f, 0.72f,  0.00f, 0.98f, MK_MESH_FUEL_BARREL, 0xFFE8D8D0u },
    { 76.6f, 49.0f, 0.72f,  0.50f, 0.98f, MK_MESH_FUEL_BARREL, 0xFFE8D8D0u }
};

static void emit_world_props(const MwGame *g, MK_Instance *out, uint32_t *cnt, uint32_t max_out) {
    const uint32_t n = (uint32_t)(sizeof(MW_WORLD_PROPS) / sizeof(MW_WORLD_PROPS[0]));
    const MK_World *w = &g->world;
    for (uint32_t i = 0u; i < n && *cnt < max_out; ++i) {
        const MwWorldProp *p = &MW_WORLD_PROPS[i];
        int32_t tx = (int32_t)floorf(p->wx);
        int32_t ty = (int32_t)floorf(p->wy);
        float norm;
        int32_t q;
        MK_Instance *m;
        if (tx >= 0 && ty >= 0 && (uint32_t)tx < MW_MAP_W && (uint32_t)ty < MW_MAP_H) {
            uint32_t tidx = (uint32_t)ty * MW_MAP_W + (uint32_t)tx;
            uint64_t vis = w->explored_bits[tidx >> 6] | w->visible_bits[tidx >> 6];
            if (!(vis & (UINT64_C(1) << (tidx & 63u)))) continue;
        }
        if (!mk_frustum_sphere_visible(&w->cam, p->wx, p->wy, p->wz + 0.9f, 2.4f * p->scale)) {
            continue;
        }
        norm = fmodf(p->yaw, 2.0f * MK_PI_F);
        if (norm < 0.0f) norm += 2.0f * MK_PI_F;
        q = (int32_t)((norm / (2.0f * MK_PI_F)) * 65536.0f);
        m = &out[(*cnt)++];
        m->wx         = p->wx;
        m->wy         = p->wy;
        m->wz         = p->wz;
        m->scale      = p->scale;
        m->yaw_u16    = (uint16_t)(q & 0xFFFF);
        m->mesh_id    = p->mesh_id;
        m->flags_team = (uint16_t)(MK_ENT_ACTIVE | MK_ENT_VISIBLE | (MK_TEAM_NEUTRAL << 8));
        m->height_q8  = 256u;
        m->rgba_tint  = p->abgr;
        m->entity_id  = 0xFFFE0000u + i;
    }
}

uint32_t mw_game_build_overlay(MwGame *g, MK_Instance *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    float bob;
    if (!g || !out || max_out == 0u) return 0u;
    bob = sinf(g->sim_time * 3.5f) * 0.14f;

    /* Frustum-culled Wasteland 3 harbor props (streetlamps, pipes, crates, sandbags, consoles, Kestrel-9) */
    emit_world_props(g, out, &cnt, max_out);

    /* Emerald extraction pad beacons */
    add_marker(out, &cnt, max_out, 78.0f, 43.0f, 0.72f, 1.35f + bob, 1.25f, 0xFF88FF44u, 0xFFE00001u);

    /* VFX sparks & rings */
    for (uint32_t i = 0u; i < MW_MAX_VFX && cnt < max_out; ++i) {
        const MwVfx *v = &g->vfx[i];
        if ((v->kind != MW_VFX_SPARK && v->kind != MW_VFX_RING) || v->age < 0.0f) continue;
        float t = v->age / v->life;
        add_marker(out, &cnt, max_out, v->x0, v->y0, v->z0, 0.0f, v->scale * (1.0f - 0.55f * t),
                   v->abgr, 0xFFFC0000u + i);
    }

    if (g->phase == MW_PHASE_EXPLORE) {
        float obj_x, obj_y;
        mw_game_get_objective(g, &obj_x, &obj_y, NULL, 0u);
        add_marker(out, &cnt, max_out, obj_x, obj_y, mk_sample_ground_z(&g->world, obj_x, obj_y),
                   2.2f + bob, 1.15f, 0xFF55F5FFu, 0xFFE00050u);
        for (uint32_t i = 0u; i < g->interact_count && cnt < max_out; ++i) {
            const MwInteract *it = &g->interacts[i];
            int on_prop;
            float zoff, sc;
            if (it->used || it->auto_trigger) continue;
            float dx = it->wx - g->world.px[g->oran_id], dy = it->wy - g->world.py[g->oran_id];
            if (dx * dx + dy * dy > 484.0f) continue;
            on_prop = (mk_get_tile(&g->world, (int32_t)floorf(it->wx), (int32_t)floorf(it->wy)) & MK_TILE_LOW_COVER) != 0;
            zoff = on_prop ? (1.16f + bob * 0.35f) : (2.05f + bob * 0.45f);
            sc = ((int)i == g->nearest_interact) ? 0.88f : 0.56f;
            add_marker(out, &cnt, max_out, it->wx, it->wy, mk_sample_ground_z(&g->world, it->wx, it->wy),
                       zoff, sc, it->abgr, 0xFFE10000u + i);
        }
        return cnt;
    }

    if (g->phase != MW_PHASE_COMBAT) return cnt;

    /* Status beacons & active/target/path markers */
    for (uint32_t i = 0u; i < g->world.entity_count && i < MW_MAX_ENTITIES && cnt < max_out; ++i) {
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->world.team[i] == MK_TEAM_NEUTRAL) continue;
        if (g->unit_stance[i] & MW_ST_AMBUSH) {
            add_marker(out, &cnt, max_out, g->world.px[i], g->world.py[i], g->world.pz[i],
                       2.20f + bob * 0.6f, 0.72f, 0xFF48C8FFu, 0xFFFA0000u + i);
        } else if (g->unit_stance[i] & MW_ST_BRACE) {
            add_marker(out, &cnt, max_out, g->world.px[i] + 0.42f, g->world.py[i], g->world.pz[i],
                       1.15f, 0.52f, 0xFFFFD870u, 0xFFF90000u + i);
        }
        if (g->unit_stance[i] & MW_ST_SUPPRESS) {
            add_marker(out, &cnt, max_out, g->world.px[i] - 0.35f, g->world.py[i], g->world.pz[i],
                       2.10f - bob * 0.5f, 0.52f, 0xFF4090FFu, 0xFFF80000u + i);
        }
    }
    {
        uint32_t act = mk_tactical_active_unit(&g->world);
        if (act != UINT32_MAX && (g->world.flags[act] & MK_ENT_ALIVE)) {
            add_marker(out, &cnt, max_out, g->world.px[act], g->world.py[act],
                       g->world.pz[act], 2.48f + bob, 1.15f,
                       (act == g->oran_id && g->disguised_turns > 0u) ? 0xFFF8D860u : 0xFF3AD8FFu, 0xFFFF0001u);
        }
        if (g->selected_enemy != UINT32_MAX && (g->world.flags[g->selected_enemy] & MK_ENT_ALIVE)) {
            add_marker(out, &cnt, max_out, g->world.px[g->selected_enemy], g->world.py[g->selected_enemy],
                       g->world.pz[g->selected_enemy], 2.35f + bob, 1.25f, 0xFF4444FFu, 0xFFFF0002u);
        }
    }
    return cnt;
}

uint32_t mw_game_build_minimap(const MwGame *g, MwMinimapDot *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    float ox, oy;
    if (!g || !out || max_out == 0u) return 0u;
    mw_game_get_objective(g, &ox, &oy, NULL, 0u);
    /* Objective star */
    out[cnt++] = (MwMinimapDot){ ox / (float)MW_MAP_W, oy / (float)MW_MAP_H, 0xFFFFDF50u, 3u };
    /* Unused pickups/consoles */
    for (uint32_t i = 0u; i < g->interact_count && cnt < max_out; ++i) {
        const MwInteract *it = &g->interacts[i];
        if (it->used || it->auto_trigger) continue;
        if (it->kind == MW_INT_CELL_GATE || it->kind == MW_INT_LORE || it->kind == MW_INT_VALVE ||
            it->kind == MW_INT_OVERRIDE || it->kind == MW_INT_NILA || it->kind == MW_INT_VOSS) {
            out[cnt++] = (MwMinimapDot){ it->wx / (float)MW_MAP_W, it->wy / (float)MW_MAP_H, 0xFF70D8FFu, 4u };
        }
    }
    /* Enemies */
    for (uint32_t i = 0u; i < g->world.entity_count && cnt < max_out; ++i) {
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->unit_reserve[i] > 0u) continue;
        if (g->world.team[i] == MK_TEAM_ENEMY || (g->world.team[i] == MK_TEAM_NEUTRAL && g->unit_enc[i] < MW_ENC_COUNT)) {
            uint32_t c = (g->world.team[i] == MK_TEAM_ENEMY) ? 0xFFFF5050u : 0xFFA86868u;
            out[cnt++] = (MwMinimapDot){ g->world.px[i] / (float)MW_MAP_W, g->world.py[i] / (float)MW_MAP_H, c, 2u };
        }
    }
    /* Allies + Player last (on top) */
    for (uint32_t i = 0u; i < g->world.entity_count && cnt < max_out; ++i) {
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->world.team[i] != MK_TEAM_SQUAD || i == g->oran_id) continue;
        out[cnt++] = (MwMinimapDot){ g->world.px[i] / (float)MW_MAP_W, g->world.py[i] / (float)MW_MAP_H, 0xFF78E8FFu, 1u };
    }
    if (g->oran_id != UINT32_MAX && cnt < max_out) {
        out[cnt++] = (MwMinimapDot){ g->world.px[g->oran_id] / (float)MW_MAP_W, g->world.py[g->oran_id] / (float)MW_MAP_H, 0xFF5EFFB8u, 0u };
    }
    return cnt;
}

static int project_world_point_raw(const MK_Camera3D *cam, float wx, float wy, float wz,
                                   float *out_sx, float *out_sy) {
    const float *m = cam->view_proj;
    float cx = m[0] * wx + m[4] * wy + m[8]  * wz + m[12];
    float cy = m[1] * wx + m[5] * wy + m[9]  * wz + m[13];
    float cw = m[3] * wx + m[7] * wy + m[11] * wz + m[15];
    float sx, sy;
    if (cw <= 0.1f) return 0;
    sx = 0.5f + 0.5f * (cx / cw);
    sy = 0.5f - 0.5f * (cy / cw);
    if (sx < -0.5f || sx > 1.5f || sy < -0.4f || sy > 1.5f) return 0;
    *out_sx = sx; *out_sy = sy;
    return 1;
}

static int project_world_point_unclamped(const MK_Camera3D *cam, float wx, float wy, float wz,
                                         float *out_sx, float *out_sy) {
    const float *m = cam->view_proj;
    float cx = m[0] * wx + m[4] * wy + m[8]  * wz + m[12];
    float cy = m[1] * wx + m[5] * wy + m[9]  * wz + m[13];
    float cw = m[3] * wx + m[7] * wy + m[11] * wz + m[15];
    if (cw <= 0.1f) return 0;
    *out_sx = 0.5f + 0.5f * (cx / cw);
    *out_sy = 0.5f - 0.5f * (cy / cw);
    return 1;
}

uint32_t mw_game_build_cones(const MwGame *g, MwConeScreen *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    int opening_show = 0;
    float ox = 0.0f, oy = 0.0f;
    if (!g || !out || max_out == 0u) return 0u;
    if (g->phase == MW_PHASE_CINE && g->cine_mode == MW_CINE_OPENING &&
        g->cine_t >= 0.80f && g->cine_t <= 3.10f) {
        opening_show = 1;
    } else if (g->phase != MW_PHASE_EXPLORE) {
        return 0u;
    }
    if (g->oran_id != UINT32_MAX) {
        ox = g->world.px[g->oran_id];
        oy = g->world.py[g->oran_id];
    }

    for (uint32_t i = 0u; i < g->world.entity_count && cnt < max_out; ++i) {
        float range = 0.0f, hfov = 0.0f, alpha = 1.0f;
        float gx, gy, gz, d, sx, sy;
        MwConeScreen *c;
        uint32_t pcnt = 0u;
        if (!guard_vision_spec(g, i, &range, &hfov)) continue;
        gx = g->world.px[i]; gy = g->world.py[i]; gz = g->world.pz[i];
        if (opening_show) {
            if (g->unit_enc[i] != 0u) continue;
            alpha = 0.90f;
        } else {
            d = sqrtf((gx - ox) * (gx - ox) + (gy - oy) * (gy - oy));
            if (d > MW_CONE_SHOW_DIST) continue;
            alpha = clampf((MW_CONE_SHOW_DIST - d) / (MW_CONE_SHOW_DIST - MW_CONE_FULL_DIST), 0.0f, 1.0f);
        }
        if (alpha <= 0.02f) continue;
        if (!project_world_point_raw(&g->world.cam, gx, gy, gz + 0.08f, &sx, &sy)) continue;
        c = &out[cnt];
        c->sx[pcnt] = sx; c->sy[pcnt] = sy; pcnt++;
        for (uint32_t r = 0u; r < (MW_CONE_PTS - 1u); ++r) {
            float frac = (float)r / (float)(MW_CONE_PTS - 2u);
            float ang = g->world.yaw[i] - hfov + frac * (2.0f * hfov);
            float ca = cosf(ang), sa = sinf(ang);
            float hit_d = range;
            for (float sd = 0.25f; sd <= range; sd += 0.20f) {
                float px = gx + ca * sd;
                float py = gy + sa * sd;
                uint8_t t = mk_get_tile(&g->world, (int32_t)floorf(px), (int32_t)floorf(py));
                if ((t & MK_TILE_HIGH_COVER) || !mk_has_los_3d(&g->world, gx, gy, gz, px, py, gz)) {
                    hit_d = sd > 0.20f ? (sd - 0.12f) : 0.18f;
                    break;
                }
            }
            float ex = gx + ca * hit_d;
            float ey = gy + sa * hit_d;
            float ez = mk_sample_ground_z(&g->world, ex, ey) + 0.08f;
            if (!project_world_point_raw(&g->world.cam, ex, ey, ez, &sx, &sy)) {
                sx = c->sx[pcnt - 1u]; sy = c->sy[pcnt - 1u];
            }
            c->sx[pcnt] = sx; c->sy[pcnt] = sy; pcnt++;
        }
        c->pt_count = pcnt;
        c->alpha = alpha;
        c->alert = (i < MW_MAX_ENTITIES) ? g->unit_alert[i] : 0.0f;
        if (c->alert >= 0.65f)      c->argb = 0xFFFF4242u;
        else if (c->alert >= 0.05f) c->argb = 0xFFFF8838u;
        else                        c->argb = 0xFFF2B848u;
        ++cnt;
    }
    return cnt;
}

static uint32_t build_guard_zone_rings(const MwGame *g, MwRingScreen *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    for (uint32_t i = 0u; i < g->world.entity_count && cnt < max_out; ++i) {
        float wx, wy, rz, cx, cy;
        MwRingScreen *rg;
        if (!(g->unit_stance[i] & MW_ST_AMBUSH) || g->guard_tx[i] < 0 || g->guard_ty[i] < 0) continue;
        if (!(g->world.flags[i] & MK_ENT_ALIVE) || g->world.team[i] != MK_TEAM_SQUAD) continue;
        wx = (float)g->guard_tx[i] + 0.5f;
        wy = (float)g->guard_ty[i] + 0.5f;
        rz = mk_sample_ground_z(&g->world, wx, wy) + 0.10f;
        if (!project_world_point_raw(&g->world.cam, wx, wy, rz, &cx, &cy)) continue;
        rg = &out[cnt];
        memset(rg, 0, sizeof(*rg));
        for (uint32_t s = 0u; s < MW_RING_SEG; ++s) {
            float ang = (2.0f * MK_PI_F * (float)s) / (float)MW_RING_SEG;
            float rx = wx + cosf(ang) * MW_GUARD_ZONE_RADIUS;
            float ry = wy + sinf(ang) * MW_GUARD_ZONE_RADIUS;
            float px = cx, py = cy;
            (void)project_world_point_raw(&g->world.cam, rx, ry,
                                          mk_sample_ground_z(&g->world, rx, ry) + 0.10f, &px, &py);
            rg->sx[s] = px; rg->sy[s] = py;
        }
        rg->pt_count = MW_RING_SEG;
        rg->cx = cx; rg->cy = cy;
        rg->alpha = 0.95f;
        rg->kind = 2u;
        snprintf(rg->label, sizeof(rg->label), "GUARD R%u", g->world.tactical.round_index);
        ++cnt;
    }
    return cnt;
}

uint32_t mw_game_build_rings(const MwGame *g, MwRingScreen *out, uint32_t max_out) {
    uint32_t cnt = 0u;
    int opening_show = 0;
    float ox = 0.0f, oy = 0.0f;
    if (!g || !out || max_out == 0u) return 0u;
    if (g->phase == MW_PHASE_COMBAT) return build_guard_zone_rings(g, out, max_out);
    if (g->phase == MW_PHASE_CINE && g->cine_mode == MW_CINE_OPENING &&
        g->cine_t >= 2.20f && g->cine_t <= 4.55f) {
        opening_show = 1;
    } else if (g->phase != MW_PHASE_EXPLORE) {
        return 0u;
    }
    if (g->oran_id != UINT32_MAX) {
        ox = g->world.px[g->oran_id];
        oy = g->world.py[g->oran_id];
    }

    for (uint32_t i = 0u; i < g->interact_count && cnt < max_out; ++i) {
        const MwInteract *it = &g->interacts[i];
        float d, alpha = 1.0f, rz, cx, cy;
        MwRingScreen *rg;
        uint32_t pcnt = 0u;
        if (it->used && it->kind != MW_INT_SKIFF) continue;
        if (it->kind != MW_INT_SCENE && it->kind != MW_INT_ENCOUNTER && it->kind != MW_INT_SKIFF) continue;
        if (it->kind == MW_INT_SKIFF && !g->enc_cleared[5]) continue;
        if (opening_show) {
            if (!(it->kind == MW_INT_SCENE && it->param == MW_SCENE_BREACH)) continue;
            alpha = 0.92f;
        } else {
            d = sqrtf((it->wx - ox) * (it->wx - ox) + (it->wy - oy) * (it->wy - oy));
            if (d > MW_RING_SHOW_DIST) continue;
            alpha = clampf((MW_RING_SHOW_DIST - d) / (MW_RING_SHOW_DIST - MW_RING_FULL_DIST), 0.0f, 1.0f);
        }
        if (alpha <= 0.02f) continue;
        rz = mk_sample_ground_z(&g->world, it->wx, it->wy) + 0.08f;
        if (!project_world_point_raw(&g->world.cam, it->wx, it->wy, rz, &cx, &cy)) continue;
        rg = &out[cnt];
        for (uint32_t s = 0u; s < MW_RING_SEG; ++s) {
            float ang = (2.0f * MK_PI_F * (float)s) / (float)MW_RING_SEG;
            float rx = it->wx + cosf(ang) * it->radius;
            float ry = it->wy + sinf(ang) * it->radius;
            float sx, sy;
            if (!project_world_point_raw(&g->world.cam, rx, ry, rz, &sx, &sy)) continue;
            rg->sx[pcnt] = sx; rg->sy[pcnt] = sy; pcnt++;
        }
        if (pcnt < 6u) continue;
        rg->pt_count = pcnt;
        rg->cx = cx; rg->cy = cy;
        rg->alpha = alpha;
        rg->kind = (it->auto_trigger && (it->kind == MW_INT_SCENE || it->kind == MW_INT_ENCOUNTER)) ? 1u : 0u;
        rg->alert = (g->alert_inter_idx == (int)i) ? g->alert_active : 0.0f;
        if (rg->kind == 0u) {
            snprintf(rg->label, sizeof(rg->label), "[A] %s", it->label);
        } else if (it->kind == MW_INT_SCENE && (it->param == MW_SCENE_KESS || it->param == MW_SCENE_BRAM)) {
            rg->label[0] = '\0'; /* Named warden pill already sits above speaker */
        } else {
            snprintf(rg->label, sizeof(rg->label), "%s", it->label);
        }
        ++cnt;
    }
    return cnt;
}

static void eval_edge_cover(const MK_World *w, int32_t tx, int32_t ty, uint8_t out_edge[4]) {
    /* Corner order in mw_game_build_cursor: 0=(tx,ty), 1=(tx+1,ty), 2=(tx+1,ty+1), 3=(tx,ty+1)
     * Edge 0->1 borders (tx, ty-1), 1->2 borders (tx+1, ty), 2->3 borders (tx, ty+1), 3->0 borders (tx-1, ty) */
    static const int dx[4] = { 0,  1, 0, -1 };
    static const int dy[4] = { -1, 0, 1,  0 };
    for (int i = 0; i < 4; ++i) {
        uint8_t t = mk_get_tile(w, tx + dx[i], ty + dy[i]);
        if (t & MK_TILE_HIGH_COVER)     out_edge[i] = 2u;
        else if (t & MK_TILE_LOW_COVER) out_edge[i] = 1u;
        else                            out_edge[i] = 0u;
    }
}

static void find_los_stop(const MK_World *w, float x0, float y0, float z0,
                          float x1, float y1, float z1, float *hx, float *hy, float *hz) {
    float dx = x1 - x0, dy = y1 - y0;
    float dist = sqrtf(dx * dx + dy * dy);
    int steps = (int)(dist / 0.20f) + 1;
    if (steps < 2) steps = 2;
    if (steps > 96) steps = 96;
    for (int s = 1; s <= steps; ++s) {
        float t = (float)s / (float)steps;
        float px = x0 + dx * t, py = y0 + dy * t;
        uint8_t tf = mk_get_tile(w, (int32_t)floorf(px), (int32_t)floorf(py));
        if ((tf & MK_TILE_HIGH_COVER) || !mk_has_los_3d(w, x0, y0, z0, px, py, z0 + (z1 - z0) * t)) {
            float pt = (float)(s > 1 ? s - 1 : 0) / (float)steps;
            *hx = x0 + dx * pt; *hy = y0 + dy * pt; *hz = z0 + (z1 - z0) * pt;
            return;
        }
    }
    *hx = x1; *hy = y1; *hz = z1;
}

static void eval_directional_cover(const MK_World *w, float ax, float ay, float tx, float ty,
                                   uint8_t *out_cov, uint8_t *out_flank, int *out_dir) {
    int dir = -1;
    int tier = mk_cover_tier_toward(w, tx, ty, ax, ay, &dir);
    *out_cov = (uint8_t)tier;
    *out_flank = (tier == 0 && mk_cover_direction_mask(w, (int32_t)floorf(tx), (int32_t)floorf(ty)) != 0u) ? 1u : 0u;
    *out_dir = dir;
}

static void push_sight_line(const MwGame *g, MwCursorScreen *out,
                            float fx, float fy, float fz, uint32_t en, float range, uint8_t primary) {
    float ex, ey, ez, dx, dy, dist;
    float hx, hy, hz, mx, my;
    int los, lean = 0, cover_dir = -1;
    uint8_t clear, cov = 0u, flank = 0u;
    MwSightLine *sl;
    if (out->sight_count >= MW_MAX_SIGHT_LINES || en >= g->world.entity_count) return;
    ex = g->world.px[en]; ey = g->world.py[en]; ez = g->world.pz[en];
    dx = ex - fx; dy = ey - fy;
    dist = sqrtf(dx * dx + dy * dy);
    los = mk_shot_los(&g->world, fx, fy, fz, ex, ey, ez, &mx, &my, &lean);
    clear = (dist <= range + 0.05f && los) ? 1u : 0u;
    if (clear) {
        hx = ex; hy = ey; hz = ez;
        eval_directional_cover(&g->world, mx, my, ex, ey, &cov, &flank, &cover_dir);
        fx = mx; fy = my; /* Draw the tracer from the same lean origin used by the shot. */
    } else if (los) {
        /* Clear LoS but out of range: stop segment at weapon range */
        float frac = (dist > 1e-4f) ? (range / dist) : 1.0f;
        hx = fx + dx * frac; hy = fy + dy * frac; hz = fz + (ez - fz) * frac;
    } else {
        find_los_stop(&g->world, fx, fy, fz, ex, ey, ez, &hx, &hy, &hz);
    }
    sl = &out->sight[out->sight_count];
    if (!project_world_point_unclamped(&g->world.cam, fx, fy, fz + 0.92f, &sl->x0, &sl->y0) ||
        !project_world_point_unclamped(&g->world.cam, hx, hy, hz + 0.92f, &sl->x1, &sl->y1)) {
        return;
    }
    sl->clear = clear;
    sl->flank = flank;
    sl->cov_tier = cov;
    sl->dir = (uint8_t)(cover_dir + 1);
    sl->lean = (uint8_t)(lean > 0 ? 2 : (lean < 0 ? 1 : 0));
    sl->primary = primary;
    out->sight_count++;
}

int mw_game_build_cursor(MwGame *g, MwCursorScreen *out) {
    uint32_t act, en;
    int32_t tx, ty, ax, ay;
    float base_z, inset = 0.03f, ap;
    uint8_t tflags;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!g || g->phase != MW_PHASE_COMBAT || mw_game_is_animating(g) || !g->cursor_active) return 0;
    act = mk_tactical_active_unit(&g->world);
    if (act == UINT32_MAX || !(g->world.flags[act] & MK_ENT_ALIVE) || g->world.team[act] != MK_TEAM_SQUAD) return 0;

    tx = g->cursor_tx; ty = g->cursor_ty;
    if (tx < 0 || ty < 0 || (uint32_t)tx >= MW_MAP_W || (uint32_t)ty >= MW_MAP_H) return 0;
    ax = (int32_t)floorf(g->world.px[act]);
    ay = (int32_t)floorf(g->world.py[act]);
    ap = g->world.cold[act].ap;
    tflags = mk_get_tile(&g->world, tx, ty);
    base_z = (tflags & MK_TILE_HIGH_COVER) ? 0.08f
                                           : (mk_sample_ground_z(&g->world, (float)tx + 0.5f, (float)ty + 0.5f) + 0.08f);

    if (!project_world_point_raw(&g->world.cam, (float)tx + 0.5f, (float)ty + 0.5f, base_z, &out->cx, &out->cy)) return 0;
    if (!project_world_point_raw(&g->world.cam, (float)tx + inset,        (float)ty + inset,        base_z, &out->qx[0], &out->qy[0]) ||
        !project_world_point_raw(&g->world.cam, (float)tx + 1.0f - inset, (float)ty + inset,        base_z, &out->qx[1], &out->qy[1]) ||
        !project_world_point_raw(&g->world.cam, (float)tx + 1.0f - inset, (float)ty + 1.0f - inset, base_z, &out->qx[2], &out->qy[2]) ||
        !project_world_point_raw(&g->world.cam, (float)tx + inset,        (float)ty + 1.0f - inset, base_z, &out->qx[3], &out->qy[3])) {
        return 0;
    }

    out->active = 1;
    eval_edge_cover(&g->world, tx, ty, out->edge_cov);
    out->cover_tier = (uint8_t)eval_tile_cover_tier(&g->world, tx, ty);
    en = find_enemy_at(g, tx, ty);
    if (en != UINT32_MAX) {
        MwShotInfo si;
        push_sight_line(g, out, g->world.px[act], g->world.py[act], g->world.pz[act],
                        en, g->world.cold[act].weapon_range, 1u);
        if (mw_game_calc_shot(g, act, en, g->atk_mode, &si) && si.has_los && si.in_range) {
            out->action = MW_TILEACT_FIRE;
            out->affordable = (ap >= si.ap_cost) ? 1u : 0u;
            out->argb = out->affordable ? 0xFFFF5252u : 0xFFFF9840u;
            if (!out->affordable) {
                snprintf(out->label, sizeof(out->label), "%.0f%% · NO AP", si.hit_chance * 100.0f);
            } else if (si.target_braced) {
                snprintf(out->label, sizeof(out->label), "%.0f%% · BRACED", si.hit_chance * 100.0f);
            } else {
                int attack_dir = mw_cardinal_delta(g->world.px[act] - g->world.px[en],
                                                   g->world.py[act] - g->world.py[en]);
                const char *lean = (si.lean_dir > 0) ? "L" : ((si.lean_dir < 0) ? "R" : "");
                if (si.lean_dir != 0 && si.flanked) {
                    snprintf(out->label, sizeof(out->label), "%.0f%% · LEAN %s · FLANK %s",
                             si.hit_chance * 100.0f, lean, mw_dir_short(attack_dir));
                } else if (si.lean_dir != 0 && si.cover_tier > 0) {
                    snprintf(out->label, sizeof(out->label), "%.0f%% · LEAN %s · %s %s",
                             si.hit_chance * 100.0f, lean,
                             (si.cover_tier == 2) ? "FULL" : "LOW", mw_dir_short(si.cover_dir));
                } else if (si.lean_dir != 0) {
                    snprintf(out->label, sizeof(out->label), "%.0f%% · LEAN %s", si.hit_chance * 100.0f, lean);
                } else if (si.flanked) {
                    snprintf(out->label, sizeof(out->label), "%.0f%% · FLANK %s",
                             si.hit_chance * 100.0f, mw_dir_short(attack_dir));
                } else if (si.cover_tier == 2) {
                    snprintf(out->label, sizeof(out->label), "%.0f%% · FULL %s",
                             si.hit_chance * 100.0f, mw_dir_short(si.cover_dir));
                } else if (si.cover_tier == 1) {
                    snprintf(out->label, sizeof(out->label), "%.0f%% · LOW %s",
                             si.hit_chance * 100.0f, mw_dir_short(si.cover_dir));
                } else {
                    snprintf(out->label, sizeof(out->label), "%.0f%% · OPEN %.0fAP", si.hit_chance * 100.0f, si.ap_cost);
                }
            }
        } else {
            out->action = MW_TILEACT_NOLOS;
            out->affordable = 0u;
            out->argb = 0xFFFF8848u;
            snprintf(out->label, sizeof(out->label), si.has_los ? "OUT OF RANGE" : "NO LOS · WALL");
        }
        return 1;
    }

    if (tx == ax && ty == ay) {
        char cov_dirs[16];
        uint8_t cov_mask = mk_cover_direction_mask(&g->world, tx, ty);
        out->action = MW_TILEACT_BRACE;
        mw_cover_mask_label(cov_mask, cov_dirs, sizeof(cov_dirs));
        for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
            if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_ENEMY && g->unit_reserve[i] == 0u) {
                push_sight_line(g, out, g->world.px[act], g->world.py[act], g->world.pz[act],
                                i, g->world.cold[act].weapon_range, 0u);
            }
        }
        if (g->unit_stance[act] & MW_ST_BRACE) {
            out->affordable = 0u;
            out->argb = 0xFF70D8FFu;
            if (cov_mask) snprintf(out->label, sizeof(out->label), "BRACED %s", cov_dirs);
            else snprintf(out->label, sizeof(out->label), "BRACED -25%%");
        } else {
            out->affordable = (ap >= MW_BRACE_AP_COST) ? 1u : 0u;
            out->argb = out->affordable ? 0xFF70D8FFu : 0xFFFF9840u;
            if (!out->affordable) snprintf(out->label, sizeof(out->label), "NO AP");
            else if (cov_mask) snprintf(out->label, sizeof(out->label), "[B] BRACE %s -35%%", cov_dirs);
            else snprintf(out->label, sizeof(out->label), "[B] BRACE -25%%");
        }
        return 1;
    }

    if (!(tflags & MK_TILE_WALKABLE)) {
        out->action = MW_TILEACT_BLOCKED;
        out->affordable = 0u;
        out->argb = 0xFFFF6848u;
        snprintf(out->label, sizeof(out->label), (tflags & MK_TILE_HIGH_COVER) ? "FULL WALL" : "LOW COVER");
        return 1;
    }

    /* Check ally occupancy */
    for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
        if (i != act && (g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_SQUAD &&
            (int32_t)floorf(g->world.px[i]) == tx && (int32_t)floorf(g->world.py[i]) == ty) {
            out->action = MW_TILEACT_BLOCKED;
            out->affordable = 0u;
            out->argb = 0xFFFF6848u;
            snprintf(out->label, sizeof(out->label), "OCCUPIED");
            return 1;
        }
    }

    {
        int32_t path[128];
        float cost = 0.0f;
        uint32_t steps = mk_find_path(&g->world, ax, ay, tx, ty, path, 64u, &cost);
        if (steps == 0u) {
            out->action = MW_TILEACT_BLOCKED;
            out->affordable = 0u;
            out->argb = 0xFFFF6848u;
            snprintf(out->label, sizeof(out->label), "NO PATH");
            return 1;
        }
        /* Preview LoS sightlines from this candidate destination tile to active enemies */
        {
            float fx = (float)tx + 0.5f, fy = (float)ty + 0.5f;
            float fz = mk_sample_ground_z(&g->world, fx, fy);
            for (uint32_t i = 0u; i < g->world.entity_count; ++i) {
                if ((g->world.flags[i] & MK_ENT_ALIVE) && g->world.team[i] == MK_TEAM_ENEMY && g->unit_reserve[i] == 0u) {
                    push_sight_line(g, out, fx, fy, fz, i, g->world.cold[act].weapon_range, 0u);
                }
            }
        }
        /* Build projected move polyline starting at active unit */
        {
            uint32_t pc = 0u;
            float sx, sy;
            if (project_world_point_raw(&g->world.cam, g->world.px[act], g->world.py[act],
                                        g->world.pz[act] + 0.10f, &sx, &sy)) {
                out->px[pc] = sx; out->py[pc] = sy; pc++;
            }
            for (uint32_t i = 0u; i < steps && pc < MW_MAX_PATH_PTS; ++i) {
                float wx = (float)path[i * 2u] + 0.5f;
                float wy = (float)path[i * 2u + 1u] + 0.5f;
                float wz = mk_sample_ground_z(&g->world, wx, wy) + 0.10f;
                if (project_world_point_raw(&g->world.cam, wx, wy, wz, &sx, &sy)) {
                    out->px[pc] = sx; out->py[pc] = sy; pc++;
                }
            }
            out->path_count = pc;
        }
        if (cost > ap + 1e-4f) {
            out->action = MW_TILEACT_BLOCKED;
            out->affordable = 0u;
            out->argb = 0xFFFF8240u;
            snprintf(out->label, sizeof(out->label), "NEED %.1fAP", cost);
        } else if (out->cover_tier > 0u) {
            out->action = MW_TILEACT_COVER;
            out->affordable = 1u;
            out->argb = 0xFFFFDC68u;
            snprintf(out->label, sizeof(out->label),
                     out->cover_tier == 2u ? "FULL -45%% · %.1fAP" : "LOW -25%% · %.1fAP", cost);
        } else {
            out->action = MW_TILEACT_MOVE;
            out->affordable = 1u;
            out->argb = 0xFF56F090u;
            snprintf(out->label, sizeof(out->label), "OPEN · %.1fAP", cost);
        }
    }
    return 1;
}

const char *mw_game_outcome_title(MwOutcome o) {
    switch (o) {
        case MW_OUTCOME_EXTRACTED: return "ESCAPED!";
        case MW_OUTCOME_CLEARED:   return "AREA CLEARED!";
        case MW_OUTCOME_CAPTURED:  return "CAPTURED";
        default:                   return "IN PROGRESS";
    }
}

const char *mw_game_build_hud_text(MwGame *g, char *buf, uint32_t buf_sz) {
    if (!g || !buf || buf_sz == 0u) return "";
    if (g->phase == MW_PHASE_CINE) {
        snprintf(buf, buf_sz, "MASKWARD · %s", g->cine_strap_title);
    } else if (g->phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g->story);
        snprintf(buf, buf_sz, "MASKWARD · %s", b ? b->kicker : "ACT I");
    } else if (g->phase == MW_PHASE_EXPLORE) {
        const char *zname = mw_zone_name((MwZoneId)g->last_zone);
        float hp = (g->oran_id != UINT32_MAX) ? g->world.hp[g->oran_id] : 0.0f;
        float mhp = (g->oran_id != UINT32_MAX) ? g->world.cold[g->oran_id].max_hp : 1.0f;
        snprintf(buf, buf_sz, "%s · HP %.0f/%.0f · LORE %u/%u · SALV %u · CLR %u/6",
                 zname, hp, mhp, mw_story_lore_count(&g->story), MW_LORE_COUNT, g->salvage, g->enc_cleared_count);
    } else if (g->phase == MW_PHASE_COMBAT) {
        uint32_t act = mk_tactical_active_unit(&g->world);
        uint32_t enemies = count_alive_enemies(g);
        const char *who = (act == g->tarek_id) ? "TAREK" : (act == g->maren_id ? "MAREN" : (act == g->nila_id ? "NILA" : "ORAN"));
        float hp = (act != UINT32_MAX) ? g->world.hp[act] : 0.0f;
        float mhp = (act != UINT32_MAX) ? g->world.cold[act].max_hp : 1.0f;
        float ap = (act != UINT32_MAX) ? g->world.cold[act].ap : 0.0f;
        snprintf(buf, buf_sz, "R%u · %s · HP %.0f/%.0f · AP %.1f · %u foes",
                 g->world.tactical.round_index, who, hp, mhp, ap, enemies);
    } else {
        snprintf(buf, buf_sz, "%s · %u/6 zones · %u/%u lore · %u down",
                 mw_story_ending_title(g->story.flags), g->enc_cleared_count,
                 mw_story_lore_count(&g->story), MW_LORE_COUNT, g->enemies_killed);
    }
    return buf;
}
