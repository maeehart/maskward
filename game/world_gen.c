#include "world_gen.h"
#include "story.h"

#include <string.h>

typedef struct MwZoneMeta {
    const char *name;
    uint32_t    act;
    uint32_t    accent_argb;
    uint32_t    minimap_argb;
} MwZoneMeta;

static const MwZoneMeta G_ZONE_META[MW_ZONE_COUNT] = {
    /* Row 0 — Act I */
    { "SALT CISTERN",     1u, 0xFF5EE8C2u, 0x99346470u },
    { "PUMP GALLERY",     1u, 0xFF42C8E8u, 0x992C5872u },
    { "CANAL LOCKS",      1u, 0xFFD8A854u, 0x994A5E6Cu },
    { "TENEMENT PIERS",   1u, 0xFFE88652u, 0x996E5242u },
    { "COLD STORAGE",     1u, 0xFF72E2F8u, 0x993A6E82u },
    { "BREAKWATER QUAY",  1u, 0xFF5AE4C8u, 0x992E5860u },
    /* Row 1 — Act II */
    { "DRAINAGE TUNNELS", 2u, 0xFFE8C868u, 0x9946545Au },
    { "SUNKEN MARKET",    2u, 0xFFE8C868u, 0x99745E38u },
    { "EAST SALT CLINIC", 2u, 0xFF7CE8D8u, 0x99467A76u },
    { "OLD QUARTER",      2u, 0xFFD492B8u, 0x99664A5Cu },
    { "DEEP DRYDOCK 3",   2u, 0xFF58D4A8u, 0x9934625Cu },
    { "CARGO YARDS",      2u, 0xFFD99858u, 0x99525864u },
    /* Row 2 — Act III */
    { "RUST FOUNDRY",     3u, 0xFFFF9642u, 0x997A422Au },
    { "SMELTER YARDS",    3u, 0xFFE05260u, 0x996C3830u },
    { "SUBSTATION FOUR",  3u, 0xFF60B8FFu, 0x9936587Cu },
    { "CUSTOMS HOUSE",    3u, 0xFF98B4D4u, 0x99585874u },
    { "RAILHEAD DEPOT",   3u, 0xFFE84A4Au, 0x99644444u },
    { "SEA-WALL RAMPART", 3u, 0xFFFF9858u, 0x99585E6Cu },
    /* Row 3 — Act IV */
    { "NORTH BATTERY",    4u, 0xFFE85252u, 0x996A3A40u },
    { "RELAY SPIRE",      4u, 0xFF60E8FFu, 0x99346888u },
    { "ARCHIVE VAULT",    4u, 0xFF6AB8FFu, 0x99284C7Cu },
    { "QUARANTINE LOCK",  4u, 0xFF48D4C2u, 0x992A646Au },
    { "LIGHTHOUSE POINT", 4u, 0xFFF4C862u, 0x997A6838u },
    { "SKY-DOCK PIER",    4u, 0xFF72F5B4u, 0x992E7262u }
};

void mw_zone_origin(MwZoneId z, int32_t *out_ox, int32_t *out_oy) {
    uint32_t zi = ((uint32_t)z < MW_ZONE_COUNT) ? (uint32_t)z : 0u;
    if (out_ox) *out_ox = (int32_t)((zi % MW_SEC_COLS) * MW_SEC_W);
    if (out_oy) *out_oy = (int32_t)((zi / MW_SEC_COLS) * MW_SEC_H);
}

const char *mw_zone_name(MwZoneId z) {
    if ((uint32_t)z >= MW_ZONE_COUNT) return "VERKH HARBOR";
    return G_ZONE_META[z].name;
}

uint32_t mw_zone_act_tag(MwZoneId z) {
    if ((uint32_t)z >= MW_ZONE_COUNT) return 1u;
    return G_ZONE_META[z].act;
}

uint32_t mw_zone_accent_argb(MwZoneId z) {
    if ((uint32_t)z >= MW_ZONE_COUNT) return 0xFFFFFFFFu;
    return G_ZONE_META[z].accent_argb;
}

uint32_t mw_zone_minimap_argb(MwZoneId z) {
    if ((uint32_t)z >= MW_ZONE_COUNT) return 0x99405060u;
    return G_ZONE_META[z].minimap_argb;
}

MwZoneId mw_world_zone_at(const MwWorldData *wd, int32_t tx, int32_t ty) {
    if (!wd || tx < 0 || ty < 0 || (uint32_t)tx >= MW_MAP_W || (uint32_t)ty >= MW_MAP_H) {
        return MW_ZONE_CISTERN;
    }
    return (MwZoneId)wd->zone_of[(uint32_t)ty * MW_MAP_W + (uint32_t)tx];
}

/* ---- Tile builder primitives ---- */
static void set_cell(MK_World *w, uint32_t *tc, MwWorldData *wd,
                     int32_t x, int32_t y, uint8_t flags, float h, uint32_t col, uint8_t zone) {
    uint32_t idx;
    if (x < 0 || y < 0 || (uint32_t)x >= MW_MAP_W || (uint32_t)y >= MW_MAP_H) return;
    idx = (uint32_t)y * MW_MAP_W + (uint32_t)x;
    mk_set_tile(w, x, y, flags);
    mk_set_tile_height(w, x, y, h);
    tc[idx] = col;
    wd->zone_of[idx] = zone;
    wd->is_water[idx] = 0u;
    wd->is_extract[idx] = 0u;
}

static void fill_rect(MK_World *w, uint32_t *tc, MwWorldData *wd,
                      int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                      uint8_t flags, float h, uint32_t col, uint8_t zone) {
    for (int32_t y = y0; y <= y1; ++y) {
        for (int32_t x = x0; x <= x1; ++x) {
            set_cell(w, tc, wd, x, y, flags, h, col, zone);
        }
    }
}

static void fill_water(MK_World *w, uint32_t *tc, MwWorldData *wd,
                       int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                       float h, uint32_t wcol, uint8_t zone) {
    for (int32_t y = y0; y <= y1; ++y) {
        for (int32_t x = x0; x <= x1; ++x) {
            if (x < 0 || y < 0 || (uint32_t)x >= MW_MAP_W || (uint32_t)y >= MW_MAP_H) continue;
            uint32_t idx = (uint32_t)y * MW_MAP_W + (uint32_t)x;
            set_cell(w, tc, wd, x, y, (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT), h, wcol, zone);
            wd->is_water[idx] = 1u;
        }
    }
}

static void wall_border(MK_World *w, uint32_t *tc, MwWorldData *wd,
                        int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                        uint32_t col, uint8_t zone) {
    for (int32_t x = x0; x <= x1; ++x) {
        set_cell(w, tc, wd, x, y0, MK_TILE_HIGH_COVER, 0.0f, col, zone);
        set_cell(w, tc, wd, x, y1, MK_TILE_HIGH_COVER, 0.0f, col, zone);
    }
    for (int32_t y = y0; y <= y1; ++y) {
        set_cell(w, tc, wd, x0, y, MK_TILE_HIGH_COVER, 0.0f, col, zone);
        set_cell(w, tc, wd, x1, y, MK_TILE_HIGH_COVER, 0.0f, col, zone);
    }
}

static void init_sector(MK_World *w, uint32_t *tc, MwWorldData *wd, MwZoneId z,
                        float base_h, uint32_t floor_col, uint32_t wall_col,
                        int32_t *out_ox, int32_t *out_oy) {
    int32_t ox, oy;
    mw_zone_origin(z, &ox, &oy);
    fill_rect(w, tc, wd, ox + 1, oy + 1, ox + 28, oy + 28, MK_TILE_WALKABLE, base_h, floor_col, (uint8_t)z);
    wall_border(w, tc, wd, ox, oy, ox + 29, oy + 29, wall_col, (uint8_t)z);
    if (out_ox) *out_ox = ox;
    if (out_oy) *out_oy = oy;
}

static uint32_t water_col_for_tide(uint32_t tide) {
    if (tide >= 2u) return MW_RGBA(76, 194, 224);
    if (tide == 1u) return MW_RGBA(52, 152, 188);
    return MW_RGBA(32, 106, 138);
}

/* ============================================================================
 * ROW 0 — ACT I: THE BREAKOUT & OUTER QUAYS (Zones 00..05)
 * ============================================================================ */

/* [00] Salt Cistern & Detention Block B — keeps iconic Cell 1/2, Basin, Kess, North Breach! */
static void build_z00_cistern(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t floor_dry    = MW_RGBA(136, 128, 114);
    const uint32_t floor_trim   = MW_RGBA(156, 134, 98);
    const uint32_t floor_cell   = MW_RGBA(88, 96, 108);
    const uint32_t floor_breach = MW_RGBA(126, 94, 86);
    const uint32_t wall_stone   = MW_RGBA(82, 92, 104);
    const uint32_t wall_north   = MW_RGBA(116, 72, 68);
    const uint32_t col_pillar   = MW_RGBA_ST(92, 98, 108, MK_TSTYLE_PILLAR);
    const uint32_t col_bars     = MW_RGBA_ST(74, 84, 100, MK_TSTYLE_BARS);
    const uint32_t col_bunk     = MW_RGBA_ST(114, 120, 132, MK_TSTYLE_BUNK);
    const uint32_t col_drain    = MW_RGBA_ST(124, 112, 98, MK_TSTYLE_DRAIN_STASH);
    const uint32_t col_pump     = MW_RGBA_ST(72, 132, 162, MK_TSTYLE_PUMP);
    const uint32_t col_sandbag  = MW_RGBA_ST(154, 132, 96, MK_TSTYLE_SANDBAG_WALL);
    const uint32_t col_pallet   = MW_RGBA_ST(162, 114, 66, MK_TSTYLE_PALLET);
    const uint32_t col_console  = MW_RGBA_ST(78, 158, 204, MK_TSTYLE_CONSOLE);
    const uint32_t col_med      = MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST);
    const uint8_t  low_v        = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_CISTERN, 0.0f, floor_dry, wall_stone, &ox, &oy);
    fill_rect(w, tc, wd, 8, 4, 17, 14, MK_TILE_WALKABLE, 0.0f, floor_trim, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 11, 15, 14, 20, MK_TILE_WALKABLE, 0.0f, floor_trim, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 18, 13, 28, 16, MK_TILE_WALKABLE, 0.0f, floor_trim, MW_ZONE_CISTERN);

    /* Holding Cells 1 & 2 (Oran & Tomas) */
    fill_rect(w, tc, wd, 1, 1, 6, 12, MK_TILE_WALKABLE, 0.0f, floor_cell, MW_ZONE_CISTERN);
    for (int32_t y = 1; y <= 12; ++y) {
        if (y == 4 || y == 5 || y == 6 || y == 7 || y == 10) {
            set_cell(w, tc, wd, 6, y, MK_TILE_LOW_COVER, 0.0f, col_bars, MW_ZONE_CISTERN);
        } else {
            set_cell(w, tc, wd, 6, y, MK_TILE_HIGH_COVER, 0.0f, wall_stone, MW_ZONE_CISTERN);
        }
    }
    fill_rect(w, tc, wd, 1, 8, 5, 8, MK_TILE_HIGH_COVER, 0.0f, wall_stone, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 2, 8, 4, 8, MK_TILE_LOW_COVER, 0.0f, col_bars, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 1, 13, 6, 13, MK_TILE_HIGH_COVER, 0.0f, wall_stone, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 2, 2, MK_TILE_LOW_COVER, 0.0f, col_bunk, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 3, 2, MK_TILE_LOW_COVER, 0.0f, col_drain, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 2, 11, MK_TILE_LOW_COVER, 0.0f, col_bunk, MW_ZONE_CISTERN);

    /* Flooded Salt Basin */
    fill_water(w, tc, wd, 9, 5, 16, 13, -0.22f, water_col_for_tide(tide), MW_ZONE_CISTERN);

    set_cell(w, tc, wd, 10, 3, low_v, 0.0f, col_pump, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 15, 3, low_v, 0.0f, col_pump, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 18, 6, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 18, 9, low_v, 0.0f, col_sandbag, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 18, 12, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 21, 5, low_v, 0.0f, col_sandbag, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 21, 10, low_v, 0.0f, col_sandbag, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 13, 15, low_v, 0.0f, col_pump, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 19, 17, low_v, 0.0f, col_sandbag, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 7, 17, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 8, 17, low_v, 0.0f, col_console, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 16, 19, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 9, 19, low_v, 0.0f, col_pallet, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 21, 22, low_v, 0.0f, col_med, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 24, 21, low_v, 0.0f, col_pallet, MW_ZONE_CISTERN);

    /* North Breach Alcove */
    fill_rect(w, tc, wd, 8, 21, 17, 28, MK_TILE_WALKABLE, 0.0f, floor_breach, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 7, 21, 7, 27, MK_TILE_HIGH_COVER, 0.0f, wall_north, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 18, 21, 18, 27, MK_TILE_HIGH_COVER, 0.0f, wall_north, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 9, 24, low_v, 0.0f, col_sandbag, MW_ZONE_CISTERN);
    set_cell(w, tc, wd, 16, 24, low_v, 0.0f, col_sandbag, MW_ZONE_CISTERN);
}

/* [01] Pump Gallery — submerged twin turbines + stepped iron sluice deck */
static void build_z01_pumps(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t fl = MW_RGBA(94, 108, 122), deck = MW_RGBA(126, 138, 152), step = MW_RGBA(158, 132, 82);
    const uint32_t wl = MW_RGBA(58, 72, 88), wc = water_col_for_tide(tide);
    const uint32_t pump = MW_RGBA_ST(72, 138, 168, MK_TSTYLE_PUMP), valve = MW_RGBA_ST(214, 118, 52, MK_TSTYLE_STEAM_VALVE);
    const uint32_t pil = MW_RGBA_ST(74, 86, 100, MK_TSTYLE_PILLAR), con = MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_PUMPS, 0.0f, fl, wl, &ox, &oy);
    fill_water(w, tc, wd, ox + 5, oy + 4, ox + 11, oy + 11, -0.22f, wc, MW_ZONE_PUMPS);
    fill_water(w, tc, wd, ox + 18, oy + 17, ox + 24, oy + 24, -0.22f, wc, MW_ZONE_PUMPS);
    /* Stepped central turbine catwalk (0.36m) */
    fill_rect(w, tc, wd, ox + 12, oy + 9, ox + 17, oy + 20, MK_TILE_WALKABLE, 0.36f, deck, MW_ZONE_PUMPS);
    fill_rect(w, tc, wd, ox + 13, oy + 8, ox + 16, oy + 8, MK_TILE_WALKABLE, 0.18f, step, MW_ZONE_PUMPS);
    fill_rect(w, tc, wd, ox + 13, oy + 21, ox + 16, oy + 21, MK_TILE_WALKABLE, 0.18f, step, MW_ZONE_PUMPS);
    fill_rect(w, tc, wd, ox + 11, oy + 13, ox + 11, oy + 16, MK_TILE_WALKABLE, 0.18f, step, MW_ZONE_PUMPS);
    fill_rect(w, tc, wd, ox + 18, oy + 13, ox + 18, oy + 16, MK_TILE_WALKABLE, 0.18f, step, MW_ZONE_PUMPS);

    set_cell(w, tc, wd, ox + 14, oy + 12, MK_TILE_LOW_COVER, 0.36f, valve, MW_ZONE_PUMPS);
    set_cell(w, tc, wd, ox + 8, oy + 18, lv, 0.0f, pump, MW_ZONE_PUMPS);
    set_cell(w, tc, wd, ox + 20, oy + 9, lv, 0.0f, pump, MW_ZONE_PUMPS);
    set_cell(w, tc, wd, ox + 8, oy + 22, MK_TILE_HIGH_COVER, 0.0f, pil, MW_ZONE_PUMPS);
    set_cell(w, tc, wd, ox + 21, oy + 7, MK_TILE_HIGH_COVER, 0.0f, pil, MW_ZONE_PUMPS);
    set_cell(w, tc, wd, ox + 6, oy + 24, lv, 0.0f, con, MW_ZONE_PUMPS);
    set_cell(w, tc, wd, ox + 23, oy + 12, lv, 0.0f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_PUMPS);
}

/* [02] Canal Locks — wide N-S storm canal + dual arched bridges + toll booth */
static void build_z02_locks(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t fl = MW_RGBA(122, 126, 130), br = MW_RGBA(158, 148, 132), wl = MW_RGBA(78, 86, 98);
    const uint32_t sb = MW_RGBA_ST(154, 134, 98, MK_TSTYLE_SANDBAG_WALL), pil = MW_RGBA_ST(84, 92, 106, MK_TSTYLE_PILLAR);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_LOCKS, 0.0f, fl, wl, &ox, &oy);
    fill_water(w, tc, wd, ox + 12, oy + 1, ox + 16, oy + 28, -0.22f, water_col_for_tide(tide), MW_ZONE_LOCKS);
    /* Dual arched masonry lock bridges (0.18m sculpted steps) */
    fill_rect(w, tc, wd, ox + 11, oy + 8, ox + 17, oy + 11, MK_TILE_WALKABLE, 0.18f, br, MW_ZONE_LOCKS);
    fill_rect(w, tc, wd, ox + 11, oy + 18, ox + 17, oy + 21, MK_TILE_WALKABLE, 0.18f, br, MW_ZONE_LOCKS);
    /* Lockhouse checkpoint cover */
    set_cell(w, tc, wd, ox + 8, oy + 9, lv, 0.0f, sb, MW_ZONE_LOCKS);
    set_cell(w, tc, wd, ox + 8, oy + 20, lv, 0.0f, sb, MW_ZONE_LOCKS);
    set_cell(w, tc, wd, ox + 20, oy + 9, lv, 0.0f, sb, MW_ZONE_LOCKS);
    set_cell(w, tc, wd, ox + 20, oy + 19, lv, 0.0f, sb, MW_ZONE_LOCKS);
    set_cell(w, tc, wd, ox + 22, oy + 14, MK_TILE_HIGH_COVER, 0.0f, pil, MW_ZONE_LOCKS);
    set_cell(w, tc, wd, ox + 7, oy + 14, MK_TILE_HIGH_COVER, 0.0f, pil, MW_ZONE_LOCKS);
    set_cell(w, tc, wd, ox + 6, oy + 5, lv, 0.0f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_LOCKS);
    set_cell(w, tc, wd, ox + 24, oy + 5, lv, 0.0f, MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST), MW_ZONE_LOCKS);
}

/* [03] Tenement Piers — warm weathered timber landings over brine + brick flats */
static void build_z03_tenements(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t plank = MW_RGBA(146, 116, 86), stone = MW_RGBA(126, 114, 102), wl = MW_RGBA(116, 76, 62);
    const uint32_t pal = MW_RGBA_ST(164, 116, 68, MK_TSTYLE_PALLET), stall = MW_RGBA_ST(190, 74, 58, MK_TSTYLE_STALL);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_TENEMENTS, 0.0f, plank, wl, &ox, &oy);
    fill_water(w, tc, wd, ox + 2, oy + 2, ox + 9, oy + 8, -0.22f, water_col_for_tide(tide), MW_ZONE_TENEMENTS);
    fill_water(w, tc, wd, ox + 20, oy + 2, ox + 27, oy + 8, -0.22f, water_col_for_tide(tide), MW_ZONE_TENEMENTS);
    fill_rect(w, tc, wd, ox + 9, oy + 11, ox + 20, oy + 22, MK_TILE_WALKABLE, 0.0f, stone, MW_ZONE_TENEMENTS);
    /* Tenement stoop steps (0.36m porch) */
    fill_rect(w, tc, wd, ox + 4, oy + 19, ox + 8, oy + 25, MK_TILE_WALKABLE, 0.36f, plank, MW_ZONE_TENEMENTS);
    fill_rect(w, tc, wd, ox + 21, oy + 19, ox + 25, oy + 25, MK_TILE_WALKABLE, 0.36f, plank, MW_ZONE_TENEMENTS);

    set_cell(w, tc, wd, ox + 12, oy + 14, lv, 0.0f, stall, MW_ZONE_TENEMENTS);
    set_cell(w, tc, wd, ox + 17, oy + 14, lv, 0.0f, pal, MW_ZONE_TENEMENTS);
    set_cell(w, tc, wd, ox + 11, oy + 19, lv, 0.0f, pal, MW_ZONE_TENEMENTS);
    set_cell(w, tc, wd, ox + 18, oy + 19, lv, 0.0f, stall, MW_ZONE_TENEMENTS);
    set_cell(w, tc, wd, ox + 14, oy + 9, MK_TILE_HIGH_COVER, 0.0f, MW_RGBA_ST(114, 84, 72, MK_TSTYLE_PILLAR), MW_ZONE_TENEMENTS);
    set_cell(w, tc, wd, ox + 6, oy + 23, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_TENEMENTS);
    set_cell(w, tc, wd, ox + 23, oy + 23, lv, 0.36f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_TENEMENTS);
}

/* [04] Cold Storage — frosty white-blue concrete bays + insulated freezer racks */
static void build_z04_coldstore(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t frost = MW_RGBA(182, 206, 224), bay = MW_RGBA(136, 166, 192), wl = MW_RGBA(66, 94, 122);
    const uint32_t rack = MW_RGBA_ST(68, 134, 192, MK_TSTYLE_CONTAINER), med = MW_RGBA_ST(72, 196, 124, MK_TSTYLE_MEDCHEST);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_COLDSTORE, 0.0f, bay, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 4, oy + 4, ox + 25, oy + 25, MK_TILE_WALKABLE, 0.0f, frost, MW_ZONE_COLDSTORE);
    /* Chiller loading dock platform */
    fill_rect(w, tc, wd, ox + 10, oy + 19, ox + 19, oy + 25, MK_TILE_WALKABLE, 0.36f, bay, MW_ZONE_COLDSTORE);
    /* Freezer blocks */
    fill_rect(w, tc, wd, ox + 6, oy + 6, ox + 8, oy + 9, MK_TILE_HIGH_COVER, 0.0f, rack, MW_ZONE_COLDSTORE);
    fill_rect(w, tc, wd, ox + 21, oy + 6, ox + 23, oy + 9, MK_TILE_HIGH_COVER, 0.0f, rack, MW_ZONE_COLDSTORE);
    set_cell(w, tc, wd, ox + 13, oy + 13, lv, 0.0f, med, MW_ZONE_COLDSTORE);
    set_cell(w, tc, wd, ox + 16, oy + 13, lv, 0.0f, med, MW_ZONE_COLDSTORE);
    set_cell(w, tc, wd, ox + 9, oy + 16, lv, 0.0f, MW_RGBA_ST(166, 124, 74, MK_TSTYLE_PALLET), MW_ZONE_COLDSTORE);
    set_cell(w, tc, wd, ox + 20, oy + 16, lv, 0.0f, MW_RGBA_ST(166, 124, 74, MK_TSTYLE_PALLET), MW_ZONE_COLDSTORE);
    set_cell(w, tc, wd, ox + 15, oy + 22, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_COLDSTORE);
}

/* [05] Breakwater Quay — dark wet basalt seawall + sunken cable trench + rangefinder bunker */
static void build_z05_breakwater(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t basalt = MW_RGBA(84, 96, 106), parapet = MW_RGBA(116, 132, 144), wl = MW_RGBA(52, 64, 76);
    const uint32_t sb = MW_RGBA_ST(148, 130, 98, MK_TSTYLE_SANDBAG_WALL), sh = MW_RGBA_ST(94, 110, 128, MK_TSTYLE_BLAST_SHIELD);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_BREAKWATER, 0.0f, basalt, wl, &ox, &oy);
    /* Sunken cable trench on east edge */
    fill_water(w, tc, wd, ox + 19, oy + 4, ox + 26, oy + 24, -0.22f, water_col_for_tide(tide), MW_ZONE_BREAKWATER);
    fill_rect(w, tc, wd, ox + 18, oy + 12, ox + 26, oy + 16, MK_TILE_WALKABLE, 0.18f, parapet, MW_ZONE_BREAKWATER);
    /* Elevated rangefinder bunker (0.36m -> 0.72m) */
    fill_rect(w, tc, wd, ox + 6, oy + 5, ox + 14, oy + 11, MK_TILE_WALKABLE, 0.36f, parapet, MW_ZONE_BREAKWATER);
    fill_rect(w, tc, wd, ox + 8, oy + 6, ox + 12, oy + 9, MK_TILE_WALKABLE, 0.72f, MW_RGBA(144, 158, 170), MW_ZONE_BREAKWATER);
    set_cell(w, tc, wd, ox + 10, oy + 7, lv, 0.72f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_BREAKWATER);
    set_cell(w, tc, wd, ox + 14, oy + 16, lv, 0.0f, sb, MW_ZONE_BREAKWATER);
    set_cell(w, tc, wd, ox + 14, oy + 21, lv, 0.0f, sh, MW_ZONE_BREAKWATER);
    set_cell(w, tc, wd, ox + 8, oy + 21, MK_TILE_HIGH_COVER, 0.0f, MW_RGBA_ST(78, 90, 102, MK_TSTYLE_PILLAR), MW_ZONE_BREAKWATER);
    set_cell(w, tc, wd, ox + 22, oy + 14, lv, 0.18f, MW_RGBA_ST(72, 134, 164, MK_TSTYLE_PUMP), MW_ZONE_BREAKWATER);
}

/* ============================================================================
 * ROW 1 — ACT II: THE HARBOR WEB (Zones 06..11)
 * ============================================================================ */

/* [06] Drainage Tunnels — vaulted sewer mains + dual runoff channels + Tomas's pipe junction */
static void build_z06_tunnels(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t fl = MW_RGBA(96, 100, 96), hub = MW_RGBA(134, 126, 104), wl = MW_RGBA(64, 70, 68);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_TUNNELS, 0.0f, fl, wl, &ox, &oy);
    fill_water(w, tc, wd, ox + 4, oy + 5, ox + 8, oy + 23, -0.20f, water_col_for_tide(tide), MW_ZONE_TUNNELS);
    fill_water(w, tc, wd, ox + 21, oy + 5, ox + 25, oy + 23, -0.20f, water_col_for_tide(tide), MW_ZONE_TUNNELS);
    fill_rect(w, tc, wd, ox + 3, oy + 13, ox + 26, oy + 16, MK_TILE_WALKABLE, 0.18f, hub, MW_ZONE_TUNNELS);
    fill_rect(w, tc, wd, ox + 11, oy + 10, ox + 18, oy + 19, MK_TILE_WALKABLE, 0.36f, hub, MW_ZONE_TUNNELS);

    set_cell(w, tc, wd, ox + 12, oy + 12, MK_TILE_HIGH_COVER, 0.36f, MW_RGBA_ST(82, 88, 86, MK_TSTYLE_PILLAR), MW_ZONE_TUNNELS);
    set_cell(w, tc, wd, ox + 17, oy + 17, MK_TILE_HIGH_COVER, 0.36f, MW_RGBA_ST(82, 88, 86, MK_TSTYLE_PILLAR), MW_ZONE_TUNNELS);
    set_cell(w, tc, wd, ox + 13, oy + 18, lv, 0.36f, MW_RGBA_ST(72, 136, 162, MK_TSTYLE_PUMP), MW_ZONE_TUNNELS);
    set_cell(w, tc, wd, ox + 10, oy + 6, lv, 0.0f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_TUNNELS);
    set_cell(w, tc, wd, ox + 19, oy + 24, lv, 0.0f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_TUNNELS);
}

/* [07] Sunken Market — warm sandstone bazaar + terracotta/teal inlays + canal + arched bridges */
static void build_z07_market(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t sand = MW_RGBA(158, 136, 102), plaza = MW_RGBA(182, 154, 112), wl = MW_RGBA(126, 98, 76);
    const uint32_t terra = MW_RGBA(168, 108, 78), teal = MW_RGBA(96, 138, 136), br = MW_RGBA(154, 148, 136);
    const uint32_t s_red = MW_RGBA_ST(194, 68, 54, MK_TSTYLE_STALL), s_gld = MW_RGBA_ST(190, 142, 52, MK_TSTYLE_STALL);
    const uint32_t sb = MW_RGBA_ST(158, 136, 100, MK_TSTYLE_SANDBAG_WALL), pil = MW_RGBA_ST(132, 106, 82, MK_TSTYLE_PILLAR);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_MARKET, 0.0f, sand, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 3, oy + 7, ox + 11, oy + 20, MK_TILE_WALKABLE, 0.0f, plaza, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, ox + 18, oy + 7, ox + 26, oy + 20, MK_TILE_WALKABLE, 0.0f, plaza, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, ox + 5, oy + 11, ox + 9, oy + 15, MK_TILE_WALKABLE, 0.0f, terra, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, ox + 6, oy + 12, ox + 8, oy + 14, MK_TILE_WALKABLE, 0.0f, teal, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, ox + 20, oy + 11, ox + 24, oy + 15, MK_TILE_WALKABLE, 0.0f, terra, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, ox + 21, oy + 12, ox + 23, oy + 14, MK_TILE_WALKABLE, 0.0f, teal, MW_ZONE_MARKET);

    fill_water(w, tc, wd, ox + 13, oy + 1, ox + 16, oy + 28, -0.22f, water_col_for_tide(tide), MW_ZONE_MARKET);
    fill_rect(w, tc, wd, ox + 13, oy + 8, ox + 16, oy + 10, MK_TILE_WALKABLE, 0.18f, br, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, ox + 13, oy + 19, ox + 16, oy + 21, MK_TILE_WALKABLE, 0.18f, br, MW_ZONE_MARKET);

    set_cell(w, tc, wd, ox + 4, oy + 5, MK_TILE_LOW_COVER, 0.0f, s_red, MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 5, oy + 5, MK_TILE_LOW_COVER, 0.0f, s_gld, MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 8, oy + 9, lv, 0.0f, s_gld, MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 8, oy + 18, lv, 0.0f, s_red, MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 6, oy + 23, MK_TILE_HIGH_COVER, 0.0f, pil, MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 7, oy + 22, lv, 0.0f, MW_RGBA_ST(78, 158, 204, MK_TSTYLE_CONSOLE), MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 19, oy + 9, lv, 0.0f, sb, MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 19, oy + 19, lv, 0.0f, sb, MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 22, oy + 14, MK_TILE_HIGH_COVER, 0.0f, pil, MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 24, oy + 5, lv, 0.0f, MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST), MW_ZONE_MARKET);
    set_cell(w, tc, wd, ox + 24, oy + 7, lv, 0.0f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_MARKET);
}

/* [08] East Salt Clinic — sterile mint/ivory hospital terrazzo + fever ward cots + chiller bay */
static void build_z08_clinic(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t ivory = MW_RGBA(144, 156, 158), mint = MW_RGBA(90, 138, 136), wl = MW_RGBA(66, 94, 98);
    const uint32_t bunk = MW_RGBA_ST(164, 192, 204, MK_TSTYLE_BUNK), med = MW_RGBA_ST(72, 198, 128, MK_TSTYLE_MEDCHEST);
    const uint32_t srv = MW_RGBA_ST(72, 156, 208, MK_TSTYLE_SERVER_RACK);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_CLINIC, 0.0f, ivory, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 3, oy + 12, ox + 26, oy + 17, MK_TILE_WALKABLE, 0.0f, mint, MW_ZONE_CLINIC);
    fill_rect(w, tc, wd, ox + 12, oy + 3, ox + 17, oy + 26, MK_TILE_WALKABLE, 0.0f, mint, MW_ZONE_CLINIC);
    /* Raised triage station */
    fill_rect(w, tc, wd, ox + 11, oy + 11, ox + 18, oy + 18, MK_TILE_WALKABLE, 0.18f, MW_RGBA(162, 176, 176), MW_ZONE_CLINIC);
    /* Ward 4 patient cots */
    for (int32_t x = ox + 5; x <= ox + 9; x += 2) {
        set_cell(w, tc, wd, x, oy + 6, MK_TILE_LOW_COVER, 0.0f, bunk, MW_ZONE_CLINIC);
        set_cell(w, tc, wd, x, oy + 23, MK_TILE_LOW_COVER, 0.0f, bunk, MW_ZONE_CLINIC);
    }
    /* Chiller compressor racks */
    set_cell(w, tc, wd, ox + 22, oy + 6, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_CLINIC);
    set_cell(w, tc, wd, ox + 24, oy + 6, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_CLINIC);
    set_cell(w, tc, wd, ox + 22, oy + 23, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_CLINIC);
    set_cell(w, tc, wd, ox + 24, oy + 23, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_CLINIC);
    set_cell(w, tc, wd, ox + 17, oy + 17, lv, 0.18f, med, MW_ZONE_CLINIC);
    set_cell(w, tc, wd, ox + 12, oy + 12, lv, 0.18f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_CLINIC);
}

/* [09] Old Quarter — cobbled slate + narrow canal + stepped brick mezzanine for Yara's archive */
static void build_z09_oldquarter(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t cobble = MW_RGBA(116, 108, 114), brick = MW_RGBA(148, 102, 98), wl = MW_RGBA(88, 66, 74);
    const uint32_t mez = MW_RGBA(158, 126, 114);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_OLDQUARTER, 0.0f, cobble, wl, &ox, &oy);
    fill_water(w, tc, wd, ox + 4, oy + 4, ox + 7, oy + 25, -0.22f, water_col_for_tide(tide), MW_ZONE_OLDQUARTER);
    fill_rect(w, tc, wd, ox + 3, oy + 13, ox + 8, oy + 16, MK_TILE_WALKABLE, 0.18f, brick, MW_ZONE_OLDQUARTER);
    /* Stepped mezzanine (0.36m -> 0.72m) for Yara's archive */
    fill_rect(w, tc, wd, ox + 12, oy + 8, ox + 24, oy + 22, MK_TILE_WALKABLE, 0.36f, brick, MW_ZONE_OLDQUARTER);
    fill_rect(w, tc, wd, ox + 15, oy + 10, ox + 22, oy + 19, MK_TILE_WALKABLE, 0.72f, mez, MW_ZONE_OLDQUARTER);
    set_cell(w, tc, wd, ox + 17, oy + 12, MK_TILE_LOW_COVER, 0.72f, MW_RGBA_ST(182, 134, 62, MK_TSTYLE_STALL), MW_ZONE_OLDQUARTER);
    set_cell(w, tc, wd, ox + 20, oy + 17, lv, 0.72f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_OLDQUARTER);
    set_cell(w, tc, wd, ox + 10, oy + 9, MK_TILE_HIGH_COVER, 0.0f, MW_RGBA_ST(108, 86, 94, MK_TSTYLE_PILLAR), MW_ZONE_OLDQUARTER);
    set_cell(w, tc, wd, ox + 10, oy + 21, MK_TILE_HIGH_COVER, 0.0f, MW_RGBA_ST(108, 86, 94, MK_TSTYLE_PILLAR), MW_ZONE_OLDQUARTER);
    set_cell(w, tc, wd, ox + 24, oy + 5, lv, 0.0f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_OLDQUARTER);
}

/* [10] Deep Drydock 3 — stepped concrete caisson rim descending to flooded keel basin + Soren */
static void build_z10_drydock(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t rim = MW_RGBA(118, 128, 134), step = MW_RGBA(146, 134, 96), fl = MW_RGBA(88, 98, 104);
    const uint32_t wl = MW_RGBA(58, 72, 82);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_DRYDOCK, 0.36f, rim, wl, &ox, &oy);
    /* Stepped caisson descending into the drydock floor & keel water */
    fill_rect(w, tc, wd, ox + 6, oy + 6, ox + 23, oy + 23, MK_TILE_WALKABLE, 0.18f, step, MW_ZONE_DRYDOCK);
    fill_rect(w, tc, wd, ox + 8, oy + 8, ox + 21, oy + 21, MK_TILE_WALKABLE, 0.0f, fl, MW_ZONE_DRYDOCK);
    fill_water(w, tc, wd, ox + 10, oy + 10, ox + 19, oy + 19, -0.22f, water_col_for_tide(tide), MW_ZONE_DRYDOCK);
    /* Central keel walkway across the flooded drydock */
    fill_rect(w, tc, wd, ox + 13, oy + 9, ox + 16, oy + 20, MK_TILE_WALKABLE, 0.0f, MW_RGBA(136, 124, 108), MW_ZONE_DRYDOCK);

    set_cell(w, tc, wd, ox + 7, oy + 11, lv, 0.18f, MW_RGBA_ST(164, 114, 66, MK_TSTYLE_PALLET), MW_ZONE_DRYDOCK);
    set_cell(w, tc, wd, ox + 22, oy + 18, lv, 0.18f, MW_RGBA_ST(164, 114, 66, MK_TSTYLE_PALLET), MW_ZONE_DRYDOCK);
    set_cell(w, tc, wd, ox + 11, oy + 22, lv, 0.18f, MW_RGBA_ST(72, 134, 164, MK_TSTYLE_PUMP), MW_ZONE_DRYDOCK);
    set_cell(w, tc, wd, ox + 24, oy + 8, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_DRYDOCK);
    set_cell(w, tc, wd, ox + 4, oy + 24, lv, 0.36f, MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST), MW_ZONE_DRYDOCK);
}

/* [11] Cargo Yards — ISO shipping containers + amber freight lanes + east crane sniper deck */
static void build_z11_yards(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t slate = MW_RGBA(76, 86, 98), lane = MW_RGBA(154, 130, 68), deck = MW_RGBA(116, 128, 146);
    const uint32_t dstep = MW_RGBA(156, 132, 74), wl = MW_RGBA(60, 70, 82);
    const uint32_t c_oc = MW_RGBA_ST(186, 112, 46, MK_TSTYLE_CONTAINER), c_cr = MW_RGBA_ST(168, 58, 54, MK_TSTYLE_CONTAINER);
    const uint32_t c_bl = MW_RGBA_ST(56, 104, 142, MK_TSTYLE_CONTAINER), sh = MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_YARDS, 0.0f, slate, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 2, oy + 14, ox + 22, oy + 15, MK_TILE_WALKABLE, 0.0f, lane, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, ox + 14, oy + 2, ox + 15, oy + 27, MK_TILE_WALKABLE, 0.0f, lane, MW_ZONE_YARDS);

    fill_rect(w, tc, wd, ox + 5, oy + 6, ox + 6, oy + 9, MK_TILE_HIGH_COVER, 0.0f, c_oc, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, ox + 5, oy + 19, ox + 6, oy + 22, MK_TILE_HIGH_COVER, 0.0f, c_bl, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, ox + 11, oy + 9, ox + 12, oy + 12, MK_TILE_HIGH_COVER, 0.0f, c_cr, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, ox + 17, oy + 19, ox + 19, oy + 20, MK_TILE_LOW_COVER, 0.0f, c_oc, MW_ZONE_YARDS);

    /* Elevated east sniper crane deck (0.36m -> 0.72m) */
    fill_rect(w, tc, wd, ox + 21, oy + 10, ox + 21, oy + 18, MK_TILE_WALKABLE, 0.36f, dstep, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, ox + 22, oy + 9, ox + 26, oy + 19, MK_TILE_WALKABLE, 0.72f, deck, MW_ZONE_YARDS);
    set_cell(w, tc, wd, ox + 22, oy + 12, lv, 0.72f, sh, MW_ZONE_YARDS);
    set_cell(w, tc, wd, ox + 22, oy + 16, lv, 0.72f, sh, MW_ZONE_YARDS);
    set_cell(w, tc, wd, ox + 8, oy + 23, lv, 0.0f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_YARDS);
    set_cell(w, tc, wd, ox + 24, oy + 5, lv, 0.0f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_YARDS);
}

/* ============================================================================
 * ROW 2 — ACT III: THE CONSPIRACY FRACTURES (Zones 12..17)
 * ============================================================================ */

/* [12] Rust Foundry — twin glowing slag basins + steel catwalk + Steam Valve + Nila's cage! */
static void build_z12_foundry(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t iron = MW_RGBA(88, 74, 68), cat = MW_RGBA(144, 108, 82), step = MW_RGBA(168, 124, 66);
    const uint32_t wl = MW_RGBA(104, 58, 48), slag = MW_RGBA(218, 92, 30);
    const uint32_t mach = MW_RGBA_ST(142, 92, 54, MK_TSTYLE_FORGE_MACH), bars = MW_RGBA_ST(74, 84, 100, MK_TSTYLE_BARS);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_FOUNDRY, 0.0f, iron, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 5, oy + 6, ox + 10, oy + 16, (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT), -0.18f, slag, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, ox + 19, oy + 6, ox + 24, oy + 16, (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT), -0.18f, slag, MW_ZONE_FOUNDRY);
    /* Elevated center catwalk (0.36m -> 0.72m) */
    fill_rect(w, tc, wd, ox + 12, oy + 4, ox + 17, oy + 5, MK_TILE_WALKABLE, 0.36f, step, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, ox + 12, oy + 6, ox + 17, oy + 17, MK_TILE_WALKABLE, 0.72f, cat, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, ox + 12, oy + 18, ox + 17, oy + 19, MK_TILE_WALKABLE, 0.36f, step, MW_ZONE_FOUNDRY);

    set_cell(w, tc, wd, ox + 13, oy + 9, lv, 0.72f, mach, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 16, oy + 14, lv, 0.72f, mach, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 8, oy + 20, MK_TILE_LOW_COVER, 0.0f, MW_RGBA_ST(214, 122, 54, MK_TSTYLE_STEAM_VALVE), MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 4, oy + 10, lv, 0.0f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 26, oy + 6, lv, 0.0f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_FOUNDRY);

    /* Nila's locked holding cage in NE corner (ox+22..27, oy+22..27; solid walls on all 4 sides!) */
    fill_rect(w, tc, wd, ox + 22, oy + 22, ox + 27, oy + 27, MK_TILE_WALKABLE, 0.0f, cat, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, ox + 21, oy + 21, ox + 28, oy + 21, MK_TILE_HIGH_COVER, 0.0f, wl, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, ox + 28, oy + 21, ox + 28, oy + 28, MK_TILE_HIGH_COVER, 0.0f, wl, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, ox + 21, oy + 28, ox + 28, oy + 28, MK_TILE_HIGH_COVER, 0.0f, wl, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 21, oy + 22, MK_TILE_HIGH_COVER, 0.0f, wl, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 21, oy + 23, MK_TILE_LOW_COVER, 0.0f, bars, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 21, oy + 24, MK_TILE_LOW_COVER, 0.0f, bars, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 21, oy + 25, MK_TILE_HIGH_COVER, 0.0f, wl, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 21, oy + 26, MK_TILE_HIGH_COVER, 0.0f, wl, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, ox + 21, oy + 27, MK_TILE_HIGH_COVER, 0.0f, wl, MW_ZONE_FOUNDRY);
}

/* [13] Smelter Yards — dark soot iron + slag trough + Vaelor brick kiln workshop */
static void build_z13_smelter(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t soot = MW_RGBA(70, 62, 62), brick = MW_RGBA(126, 72, 62), wl = MW_RGBA(92, 52, 48);
    const uint32_t slag = MW_RGBA(224, 96, 34);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_SMELTER, 0.0f, soot, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 9, oy + 8, ox + 20, oy + 20, MK_TILE_WALKABLE, 0.0f, brick, MW_ZONE_SMELTER);
    fill_rect(w, tc, wd, ox + 4, oy + 6, ox + 7, oy + 22, (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT), -0.18f, slag, MW_ZONE_SMELTER);
    fill_rect(w, tc, wd, ox + 3, oy + 13, ox + 8, oy + 16, MK_TILE_WALKABLE, 0.18f, MW_RGBA(146, 114, 88), MW_ZONE_SMELTER);
    /* Raised kiln conveyor deck */
    fill_rect(w, tc, wd, ox + 20, oy + 7, ox + 25, oy + 21, MK_TILE_WALKABLE, 0.36f, MW_RGBA(112, 92, 82), MW_ZONE_SMELTER);
    set_cell(w, tc, wd, ox + 12, oy + 11, lv, 0.0f, MW_RGBA_ST(154, 130, 96, MK_TSTYLE_SANDBAG_WALL), MW_ZONE_SMELTER);
    set_cell(w, tc, wd, ox + 17, oy + 17, lv, 0.0f, MW_RGBA_ST(154, 130, 96, MK_TSTYLE_SANDBAG_WALL), MW_ZONE_SMELTER);
    set_cell(w, tc, wd, ox + 15, oy + 14, lv, 0.0f, MW_RGBA_ST(142, 92, 54, MK_TSTYLE_FORGE_MACH), MW_ZONE_SMELTER);
    set_cell(w, tc, wd, ox + 23, oy + 10, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_SMELTER);
    set_cell(w, tc, wd, ox + 23, oy + 20, lv, 0.36f, MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST), MW_ZONE_SMELTER);
}

/* [14] Substation Four — copper-inlaid high-voltage busbar hall + transformer banks */
static void build_z14_substation(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t fl = MW_RGBA(74, 88, 108), bus = MW_RGBA(172, 128, 72), deck = MW_RGBA(114, 138, 168);
    const uint32_t wl = MW_RGBA(52, 68, 92), xf = MW_RGBA_ST(72, 126, 186, MK_TSTYLE_FORGE_MACH);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_SUBSTATION, 0.0f, fl, wl, &ox, &oy);
    /* Three glowing copper busbar tracks */
    fill_rect(w, tc, wd, ox + 6, oy + 3, ox + 7, oy + 26, MK_TILE_WALKABLE, 0.0f, bus, MW_ZONE_SUBSTATION);
    fill_rect(w, tc, wd, ox + 14, oy + 3, ox + 15, oy + 26, MK_TILE_WALKABLE, 0.0f, bus, MW_ZONE_SUBSTATION);
    fill_rect(w, tc, wd, ox + 22, oy + 3, ox + 23, oy + 26, MK_TILE_WALKABLE, 0.0f, bus, MW_ZONE_SUBSTATION);
    /* Raised control gallery (0.36m) */
    fill_rect(w, tc, wd, ox + 10, oy + 11, ox + 19, oy + 18, MK_TILE_WALKABLE, 0.36f, deck, MW_ZONE_SUBSTATION);

    set_cell(w, tc, wd, ox + 9, oy + 7, MK_TILE_HIGH_COVER, 0.0f, xf, MW_ZONE_SUBSTATION);
    set_cell(w, tc, wd, ox + 20, oy + 7, MK_TILE_HIGH_COVER, 0.0f, xf, MW_ZONE_SUBSTATION);
    set_cell(w, tc, wd, ox + 9, oy + 22, MK_TILE_HIGH_COVER, 0.0f, xf, MW_ZONE_SUBSTATION);
    set_cell(w, tc, wd, ox + 20, oy + 22, MK_TILE_HIGH_COVER, 0.0f, xf, MW_ZONE_SUBSTATION);
    set_cell(w, tc, wd, ox + 14, oy + 15, lv, 0.36f, MW_RGBA_ST(78, 168, 224, MK_TSTYLE_CONSOLE), MW_ZONE_SUBSTATION);
    set_cell(w, tc, wd, ox + 18, oy + 12, lv, 0.36f, MW_RGBA_ST(78, 168, 224, MK_TSTYLE_CONSOLE), MW_ZONE_SUBSTATION);
    set_cell(w, tc, wd, ox + 4, oy + 25, lv, 0.0f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_SUBSTATION);
}

/* [15] Customs House — marble hall + crimson carpets + columns + Vance's audit dais */
static void build_z15_customs(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t marble = MW_RGBA(158, 162, 172), trim = MW_RGBA(118, 124, 140), rug = MW_RGBA(156, 62, 66);
    const uint32_t wl = MW_RGBA(74, 78, 96), pil = MW_RGBA_ST(148, 152, 164, MK_TSTYLE_PILLAR);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_CUSTOMS, 0.0f, marble, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 12, oy + 2, ox + 17, oy + 27, MK_TILE_WALKABLE, 0.0f, rug, MW_ZONE_CUSTOMS);
    fill_rect(w, tc, wd, ox + 2, oy + 13, ox + 27, oy + 16, MK_TILE_WALKABLE, 0.0f, rug, MW_ZONE_CUSTOMS);
    /* Vance's raised audit dais */
    fill_rect(w, tc, wd, ox + 11, oy + 18, ox + 18, oy + 24, MK_TILE_WALKABLE, 0.36f, trim, MW_ZONE_CUSTOMS);
    for (int32_t y = oy + 7; y <= oy + 11; y += 4) {
        set_cell(w, tc, wd, ox + 9, y, MK_TILE_HIGH_COVER, 0.0f, pil, MW_ZONE_CUSTOMS);
        set_cell(w, tc, wd, ox + 20, y, MK_TILE_HIGH_COVER, 0.0f, pil, MW_ZONE_CUSTOMS);
    }
    set_cell(w, tc, wd, ox + 14, oy + 21, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_CUSTOMS);
    set_cell(w, tc, wd, ox + 6, oy + 22, lv, 0.0f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_CUSTOMS);
    set_cell(w, tc, wd, ox + 23, oy + 6, lv, 0.0f, MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST), MW_ZONE_CUSTOMS);
}

/* [16] Railhead Depot — gravel ballast + steel rail spur + armored train cars + Halen's platform */
static void build_z16_railhead(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t grav = MW_RGBA(94, 88, 86), rail = MW_RGBA(146, 152, 160), plat = MW_RGBA(128, 126, 120);
    const uint32_t wl = MW_RGBA(84, 58, 58), loco = MW_RGBA_ST(124, 54, 54, MK_TSTYLE_CONTAINER);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_RAILHEAD, 0.0f, grav, wl, &ox, &oy);
    /* Parallel rail lines */
    fill_rect(w, tc, wd, ox + 2, oy + 10, ox + 27, oy + 11, MK_TILE_WALKABLE, 0.0f, rail, MW_ZONE_RAILHEAD);
    fill_rect(w, tc, wd, ox + 2, oy + 18, ox + 27, oy + 19, MK_TILE_WALKABLE, 0.0f, rail, MW_ZONE_RAILHEAD);
    /* Raised north & south depot platforms (0.36m) */
    fill_rect(w, tc, wd, ox + 5, oy + 3, ox + 24, oy + 7, MK_TILE_WALKABLE, 0.36f, plat, MW_ZONE_RAILHEAD);
    fill_rect(w, tc, wd, ox + 5, oy + 22, ox + 24, oy + 26, MK_TILE_WALKABLE, 0.36f, plat, MW_ZONE_RAILHEAD);
    /* Armored train boxcars as heavy cover */
    fill_rect(w, tc, wd, ox + 7, oy + 10, ox + 11, oy + 11, MK_TILE_HIGH_COVER, 0.0f, loco, MW_ZONE_RAILHEAD);
    fill_rect(w, tc, wd, ox + 18, oy + 18, ox + 22, oy + 19, MK_TILE_HIGH_COVER, 0.0f, loco, MW_ZONE_RAILHEAD);

    set_cell(w, tc, wd, ox + 15, oy + 13, lv, 0.0f, MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD), MW_ZONE_RAILHEAD);
    set_cell(w, tc, wd, ox + 15, oy + 16, lv, 0.0f, MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD), MW_ZONE_RAILHEAD);
    set_cell(w, tc, wd, ox + 10, oy + 24, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_RAILHEAD);
    set_cell(w, tc, wd, ox + 21, oy + 5, lv, 0.36f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_RAILHEAD);
}

/* [17] Sea-Wall Rampart — tiered coastal fortress parapet (0.0 -> 0.36 -> 0.72m) + Dren's radio */
static void build_z17_rampart(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t stone = MW_RGBA(102, 112, 124), mid = MW_RGBA(126, 136, 148), hi = MW_RGBA(154, 158, 162);
    const uint32_t wl = MW_RGBA(66, 74, 88), sh = MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_RAMPART, 0.0f, stone, wl, &ox, &oy);
    fill_water(w, tc, wd, ox + 22, oy + 3, ox + 27, oy + 26, -0.22f, water_col_for_tide(tide), MW_ZONE_RAMPART);
    /* Two-tier storm rampart stepping up toward the coast */
    fill_rect(w, tc, wd, ox + 8, oy + 5, ox + 20, oy + 24, MK_TILE_WALKABLE, 0.36f, mid, MW_ZONE_RAMPART);
    fill_rect(w, tc, wd, ox + 13, oy + 8, ox + 19, oy + 21, MK_TILE_WALKABLE, 0.72f, hi, MW_ZONE_RAMPART);
    set_cell(w, tc, wd, ox + 16, oy + 14, lv, 0.72f, MW_RGBA_ST(78, 168, 224, MK_TSTYLE_CONSOLE), MW_ZONE_RAMPART);
    set_cell(w, tc, wd, ox + 14, oy + 10, lv, 0.72f, sh, MW_ZONE_RAMPART);
    set_cell(w, tc, wd, ox + 14, oy + 19, lv, 0.72f, sh, MW_ZONE_RAMPART);
    set_cell(w, tc, wd, ox + 10, oy + 22, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_RAMPART);
    set_cell(w, tc, wd, ox + 5, oy + 6, lv, 0.0f, MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST), MW_ZONE_RAMPART);
}

/* ============================================================================
 * ROW 3 — ACT IV: THE APEX & DAWN (Zones 18..23)
 * ============================================================================ */

/* [18] North Battery — dark artillery ridge climbing to 0.72m gun emplacements + Halen's mortar */
static void build_z18_battery(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t fl = MW_RGBA(80, 74, 78), mid = MW_RGBA(112, 102, 106), hi = MW_RGBA(144, 134, 138);
    const uint32_t wl = MW_RGBA(74, 52, 56), sh = MW_RGBA_ST(108, 112, 126, MK_TSTYLE_BLAST_SHIELD);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_BATTERY, 0.0f, fl, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 5, oy + 9, ox + 24, oy + 24, MK_TILE_WALKABLE, 0.36f, mid, MW_ZONE_BATTERY);
    fill_rect(w, tc, wd, ox + 9, oy + 14, ox + 20, oy + 22, MK_TILE_WALKABLE, 0.72f, hi, MW_ZONE_BATTERY);
    set_cell(w, tc, wd, ox + 11, oy + 15, lv, 0.72f, sh, MW_ZONE_BATTERY);
    set_cell(w, tc, wd, ox + 18, oy + 15, lv, 0.72f, sh, MW_ZONE_BATTERY);
    set_cell(w, tc, wd, ox + 14, oy + 20, MK_TILE_LOW_COVER, 0.72f, MW_RGBA_ST(182, 74, 62, MK_TSTYLE_FORGE_MACH), MW_ZONE_BATTERY);
    set_cell(w, tc, wd, ox + 7, oy + 11, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_BATTERY);
    set_cell(w, tc, wd, ox + 22, oy + 23, lv, 0.36f, MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE), MW_ZONE_BATTERY);
}

/* [19] Relay Spire — dramatic 3-tier concentric stepped comms tower (0.0 -> 0.36 -> 0.72 -> 1.08m!) */
static void build_z19_spire(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t fl = MW_RGBA(74, 92, 114), t1 = MW_RGBA(98, 122, 148), t2 = MW_RGBA(126, 152, 178), t3 = MW_RGBA(162, 188, 212);
    const uint32_t wl = MW_RGBA(50, 66, 88), srv = MW_RGBA_ST(64, 144, 212, MK_TSTYLE_SERVER_RACK);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_SPIRE, 0.0f, fl, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 5, oy + 5, ox + 24, oy + 24, MK_TILE_WALKABLE, 0.36f, t1, MW_ZONE_SPIRE);
    fill_rect(w, tc, wd, ox + 8, oy + 8, ox + 21, oy + 21, MK_TILE_WALKABLE, 0.72f, t2, MW_ZONE_SPIRE);
    fill_rect(w, tc, wd, ox + 11, oy + 11, ox + 18, oy + 18, MK_TILE_WALKABLE, 1.08f, t3, MW_ZONE_SPIRE);
    /* Central relay antenna core & broadcast console */
    set_cell(w, tc, wd, ox + 15, oy + 15, MK_TILE_HIGH_COVER, 1.08f, MW_RGBA_ST(114, 224, 250, MK_TSTYLE_ARCHON_CORE), MW_ZONE_SPIRE);
    set_cell(w, tc, wd, ox + 13, oy + 14, lv, 1.08f, MW_RGBA_ST(78, 172, 224, MK_TSTYLE_CONSOLE), MW_ZONE_SPIRE);
    set_cell(w, tc, wd, ox + 9, oy + 9, MK_TILE_HIGH_COVER, 0.72f, srv, MW_ZONE_SPIRE);
    set_cell(w, tc, wd, ox + 20, oy + 9, MK_TILE_HIGH_COVER, 0.72f, srv, MW_ZONE_SPIRE);
    set_cell(w, tc, wd, ox + 9, oy + 20, MK_TILE_HIGH_COVER, 0.72f, srv, MW_ZONE_SPIRE);
    set_cell(w, tc, wd, ox + 20, oy + 20, MK_TILE_HIGH_COVER, 0.72f, srv, MW_ZONE_SPIRE);
    set_cell(w, tc, wd, ox + 6, oy + 23, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_SPIRE);
}

/* [20] Archive Vault — sapphire & brass marble cathedral housing Archon Solis Core! */
static void build_z20_vault(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t marble = MW_RGBA(60, 74, 104), aisle = MW_RGBA(104, 130, 168), brass = MW_RGBA(150, 132, 92);
    const uint32_t dais = MW_RGBA(124, 154, 192), wl = MW_RGBA(44, 56, 84);
    const uint32_t srv = MW_RGBA_ST(58, 134, 202, MK_TSTYLE_SERVER_RACK), con = MW_RGBA_ST(84, 164, 218, MK_TSTYLE_CONSOLE);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_VAULT, 0.0f, marble, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 12, oy + 2, ox + 17, oy + 27, MK_TILE_WALKABLE, 0.0f, brass, MW_ZONE_VAULT);
    fill_rect(w, tc, wd, ox + 13, oy + 2, ox + 16, oy + 27, MK_TILE_WALKABLE, 0.0f, aisle, MW_ZONE_VAULT);
    fill_rect(w, tc, wd, ox + 2, oy + 12, ox + 27, oy + 16, MK_TILE_WALKABLE, 0.0f, brass, MW_ZONE_VAULT);
    fill_rect(w, tc, wd, ox + 2, oy + 13, ox + 27, oy + 15, MK_TILE_WALKABLE, 0.0f, aisle, MW_ZONE_VAULT);

    for (int32_t dy = 6; dy <= 10; dy += 2) {
        set_cell(w, tc, wd, ox + 6, oy + dy, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_VAULT);
        set_cell(w, tc, wd, ox + 10, oy + dy, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_VAULT);
        set_cell(w, tc, wd, ox + 19, oy + dy, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_VAULT);
        set_cell(w, tc, wd, ox + 6, oy + dy + 13, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_VAULT);
        set_cell(w, tc, wd, ox + 10, oy + dy + 13, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_VAULT);
        set_cell(w, tc, wd, ox + 19, oy + dy + 13, MK_TILE_HIGH_COVER, 0.0f, srv, MW_ZONE_VAULT);
    }
    set_cell(w, tc, wd, ox + 8, oy + 8, lv, 0.0f, con, MW_ZONE_VAULT);
    set_cell(w, tc, wd, ox + 14, oy + 19, lv, 0.0f, con, MW_ZONE_VAULT); /* Override console */
    /* Solis Archon Core Dais */
    fill_rect(w, tc, wd, ox + 21, oy + 11, ox + 26, oy + 17, MK_TILE_WALKABLE, 0.36f, dais, MW_ZONE_VAULT);
    set_cell(w, tc, wd, ox + 25, oy + 14, MK_TILE_HIGH_COVER, 0.36f, MW_RGBA_ST(128, 224, 250, MK_TSTYLE_ARCHON_CORE), MW_ZONE_VAULT);
}

/* [21] Quarantine Lock — flooded sea-gate + twin chain-houses + Soren's low-tide skiff cove */
static void build_z21_quarantine(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    int32_t ox, oy;
    const uint32_t fl = MW_RGBA(86, 106, 114), ch = MW_RGBA(126, 144, 152), wl = MW_RGBA(56, 76, 86);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_QUARANTINE, 0.0f, fl, wl, &ox, &oy);
    fill_water(w, tc, wd, ox + 10, oy + 1, ox + 18, oy + 28, -0.22f, water_col_for_tide(tide), MW_ZONE_QUARANTINE);
    /* Central lock bridge */
    fill_rect(w, tc, wd, ox + 9, oy + 12, ox + 19, oy + 16, MK_TILE_WALKABLE, 0.18f, ch, MW_ZONE_QUARANTINE);
    /* Chain-houses flanking the sea-gate */
    fill_rect(w, tc, wd, ox + 4, oy + 8, ox + 8, oy + 20, MK_TILE_WALKABLE, 0.36f, ch, MW_ZONE_QUARANTINE);
    fill_rect(w, tc, wd, ox + 20, oy + 8, ox + 24, oy + 20, MK_TILE_WALKABLE, 0.36f, ch, MW_ZONE_QUARANTINE);
    set_cell(w, tc, wd, ox + 6, oy + 14, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_QUARANTINE);
    set_cell(w, tc, wd, ox + 22, oy + 11, lv, 0.36f, MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD), MW_ZONE_QUARANTINE);
    set_cell(w, tc, wd, ox + 22, oy + 18, lv, 0.36f, MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD), MW_ZONE_QUARANTINE);
    set_cell(w, tc, wd, ox + 12, oy + 6, lv, -0.22f, MW_RGBA_ST(164, 114, 66, MK_TSTYLE_PALLET), MW_ZONE_QUARANTINE);
}

/* [22] Lighthouse Point — stepped basalt headland + golden lantern terrace + diverted serum crates */
static void build_z22_lighthouse(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t rock = MW_RGBA(88, 92, 98), mid = MW_RGBA(126, 124, 118), gold = MW_RGBA(184, 158, 98);
    const uint32_t wl = MW_RGBA(64, 68, 78);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_LIGHTHOUSE, 0.0f, rock, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 5, oy + 5, ox + 24, oy + 24, MK_TILE_WALKABLE, 0.36f, mid, MW_ZONE_LIGHTHOUSE);
    fill_rect(w, tc, wd, ox + 9, oy + 9, ox + 20, oy + 20, MK_TILE_WALKABLE, 0.72f, gold, MW_ZONE_LIGHTHOUSE);
    /* Beacon spire & serum crates */
    set_cell(w, tc, wd, ox + 14, oy + 14, MK_TILE_HIGH_COVER, 0.72f, MW_RGBA_ST(244, 206, 98, MK_TSTYLE_ARCHON_CORE), MW_ZONE_LIGHTHOUSE);
    set_cell(w, tc, wd, ox + 12, oy + 17, lv, 0.72f, MW_RGBA_ST(72, 198, 126, MK_TSTYLE_MEDCHEST), MW_ZONE_LIGHTHOUSE);
    set_cell(w, tc, wd, ox + 17, oy + 17, lv, 0.72f, MW_RGBA_ST(72, 198, 126, MK_TSTYLE_MEDCHEST), MW_ZONE_LIGHTHOUSE);
    set_cell(w, tc, wd, ox + 11, oy + 11, lv, 0.72f, MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD), MW_ZONE_LIGHTHOUSE);
    set_cell(w, tc, wd, ox + 18, oy + 11, lv, 0.72f, MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD), MW_ZONE_LIGHTHOUSE);
    set_cell(w, tc, wd, ox + 7, oy + 22, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_LIGHTHOUSE);
}

/* [23] Sky-Dock Pier — raised steel deck + amber runway + 3-step emerald Kestrel-9 extraction apron! */
static void build_z23_skydock(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    int32_t ox, oy;
    const uint32_t steel = MW_RGBA(104, 118, 138), run = MW_RGBA(172, 144, 74), hi = MW_RGBA(128, 144, 166);
    const uint32_t wl = MW_RGBA(66, 76, 94), pad = MW_RGBA(48, 204, 154);
    const uint32_t sh = MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD), pyl = MW_RGBA_ST(88, 100, 120, MK_TSTYLE_PILLAR);
    const uint8_t lv = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    init_sector(w, tc, wd, MW_ZONE_SKYDOCK, 0.36f, steel, wl, &ox, &oy);
    fill_rect(w, tc, wd, ox + 3, oy + 13, ox + 16, oy + 15, MK_TILE_WALKABLE, 0.36f, run, MW_ZONE_SKYDOCK);
    /* Raised extraction skiff apron (0.72m) */
    fill_rect(w, tc, wd, ox + 17, oy + 6, ox + 27, oy + 22, MK_TILE_WALKABLE, 0.72f, hi, MW_ZONE_SKYDOCK);
    for (int32_t y = oy + 11; y <= oy + 17; ++y) {
        for (int32_t x = ox + 20; x <= ox + 25; ++x) {
            uint32_t idx = (uint32_t)y * MW_MAP_W + (uint32_t)x;
            set_cell(w, tc, wd, x, y, MK_TILE_WALKABLE, 0.72f, pad, MW_ZONE_SKYDOCK);
            wd->is_extract[idx] = 1u;
        }
    }
    set_cell(w, tc, wd, ox + 8, oy + 8, lv, 0.36f, sh, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 8, oy + 12, MK_TILE_HIGH_COVER, 0.36f, pyl, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 8, oy + 17, MK_TILE_HIGH_COVER, 0.36f, pyl, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 8, oy + 21, lv, 0.36f, sh, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 13, oy + 7, lv, 0.36f, sh, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 13, oy + 11, lv, 0.36f, sh, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 13, oy + 17, lv, 0.36f, sh, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 13, oy + 21, lv, 0.36f, sh, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 18, oy + 9, lv, 0.72f, sh, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 18, oy + 19, lv, 0.72f, sh, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, ox + 5, oy + 24, lv, 0.36f, MW_RGBA_ST(78, 160, 206, MK_TSTYLE_CONSOLE), MW_ZONE_SKYDOCK);
}

/* Carve 4-tile-wide step-matched portals connecting every neighboring district in the 6x4 grid! */
static void build_all_zone_links(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    const uint32_t gate_col = MW_RGBA(126, 132, 138);
    /* Horizontal (East-West) links between col c and c+1 */
    for (uint32_t r = 0u; r < MW_SEC_ROWS; ++r) {
        for (uint32_t c = 0u; c + 1u < MW_SEC_COLS; ++c) {
            int32_t bx = (int32_t)((c + 1u) * MW_SEC_W);
            int32_t oy = (int32_t)(r * MW_SEC_H);
            uint8_t z_left = (uint8_t)(r * MW_SEC_COLS + c);
            uint8_t z_right = (uint8_t)(r * MW_SEC_COLS + c + 1u);
            float hl = mk_sample_ground_z(w, (float)(bx - 2) + 0.5f, (float)(oy + 14) + 0.5f);
            float hr = mk_sample_ground_z(w, (float)(bx + 2) + 0.5f, (float)(oy + 14) + 0.5f);
            float hm = 0.5f * (hl + hr);
            if (hm < 0.0f) hm = 0.0f;
            fill_rect(w, tc, wd, bx - 1, oy + 13, bx - 1, oy + 16, MK_TILE_WALKABLE, hl < 0.0f ? 0.0f : hl, gate_col, z_left);
            fill_rect(w, tc, wd, bx,     oy + 13, bx,     oy + 16, MK_TILE_WALKABLE, hm,                    gate_col, z_right);
            fill_rect(w, tc, wd, bx + 1, oy + 13, bx + 1, oy + 16, MK_TILE_WALKABLE, hr < 0.0f ? 0.0f : hr, gate_col, z_right);
        }
    }
    /* Vertical (North-South) links between row r and r+1 */
    for (uint32_t r = 0u; r + 1u < MW_SEC_ROWS; ++r) {
        for (uint32_t c = 0u; c < MW_SEC_COLS; ++c) {
            int32_t ox = (int32_t)(c * MW_SEC_W);
            int32_t by = (int32_t)((r + 1u) * MW_SEC_H);
            uint8_t z_bot = (uint8_t)(r * MW_SEC_COLS + c);
            uint8_t z_top = (uint8_t)((r + 1u) * MW_SEC_COLS + c);
            int32_t gx0 = (r == 0u && c == 0u) ? (ox + 11) : (ox + 13);
            int32_t gx1 = gx0 + 3;
            float hb = mk_sample_ground_z(w, (float)(gx0 + 1) + 0.5f, (float)(by - 2) + 0.5f);
            float ht = mk_sample_ground_z(w, (float)(gx0 + 1) + 0.5f, (float)(by + 2) + 0.5f);
            float hm = 0.5f * (hb + ht);
            if (hm < 0.0f) hm = 0.0f;
            fill_rect(w, tc, wd, gx0, by - 1, gx1, by - 1, MK_TILE_WALKABLE, hb < 0.0f ? 0.0f : hb, gate_col, z_bot);
            fill_rect(w, tc, wd, gx0, by,     gx1, by,     MK_TILE_WALKABLE, hm,                    gate_col, z_top);
            fill_rect(w, tc, wd, gx0, by + 1, gx1, by + 1, MK_TILE_WALKABLE, ht < 0.0f ? 0.0f : ht, gate_col, z_top);
        }
    }
}

static uint32_t hash_xy(int32_t x, int32_t y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static uint32_t weather_rgb(uint32_t col, int32_t x, int32_t y, int amp, int damp) {
    uint32_t style_mask = col & 0xFF000000u;
    uint32_t h = hash_xy(x, y);
    int r = (int)(col & 0xFFu);
    int g = (int)((col >> 8) & 0xFFu);
    int b = (int)((col >> 16) & 0xFFu);
    int d_lum = (int)(h % (uint32_t)(amp * 2 + 1)) - amp;
    int d_warm = (int)((h >> 8) % 5u) - 2;
    r += d_lum + d_warm;
    g += d_lum;
    b += d_lum - d_warm;
    if (damp) {
        r = (r * 84) / 100;
        g = (g * 87) / 100;
        b = (b * 90) / 100;
    }
    if (r < 0) r = 0; else if (r > 255) r = 255;
    if (g < 0) g = 0; else if (g > 255) g = 255;
    if (b < 0) b = 0; else if (b > 255) b = 255;
    if (style_mask == 0u) style_mask = 0xFF000000u;
    return style_mask | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
}

static void apply_weathering(const MK_World *w, uint32_t *tc, const MwWorldData *wd) {
    for (int32_t y = 0; y < (int32_t)MW_MAP_H; ++y) {
        for (int32_t x = 0; x < (int32_t)MW_MAP_W; ++x) {
            uint32_t idx = (uint32_t)y * MW_MAP_W + (uint32_t)x;
            uint8_t fl = mk_get_tile(w, x, y);
            int damp = 0;
            if (wd->is_water[idx] || wd->is_extract[idx]) continue;
            if ((fl & MK_TILE_WALKABLE) && !(fl & (MK_TILE_HIGH_COVER | MK_TILE_LOW_COVER))) {
                if ((x > 0 && wd->is_water[idx - 1u]) ||
                    (x + 1 < (int32_t)MW_MAP_W && wd->is_water[idx + 1u]) ||
                    (y > 0 && wd->is_water[idx - MW_MAP_W]) ||
                    (y + 1 < (int32_t)MW_MAP_H && wd->is_water[idx + MW_MAP_W])) {
                    damp = 1;
                }
            }
            tc[idx] = weather_rgb(tc[idx], x, y, (fl & (MK_TILE_HIGH_COVER | MK_TILE_LOW_COVER)) ? 5 : 8, damp);
        }
    }
}

void mw_world_build(MK_World *w, uint32_t *tile_colors, MwWorldData *wd, uint32_t tide_level) {
    memset(wd, 0, sizeof(*wd));
    fill_rect(w, tile_colors, wd, 0, 0, (int32_t)MW_MAP_W - 1, (int32_t)MW_MAP_H - 1,
              MK_TILE_HIGH_COVER, 0.0f, MW_RGBA(38, 42, 50), MW_ZONE_CISTERN);

    /* Row 0 — Act I */
    build_z00_cistern(w, tile_colors, wd, tide_level);
    build_z01_pumps(w, tile_colors, wd, tide_level);
    build_z02_locks(w, tile_colors, wd, tide_level);
    build_z03_tenements(w, tile_colors, wd, tide_level);
    build_z04_coldstore(w, tile_colors, wd);
    build_z05_breakwater(w, tile_colors, wd, tide_level);
    /* Row 1 — Act II */
    build_z06_tunnels(w, tile_colors, wd, tide_level);
    build_z07_market(w, tile_colors, wd, tide_level);
    build_z08_clinic(w, tile_colors, wd);
    build_z09_oldquarter(w, tile_colors, wd, tide_level);
    build_z10_drydock(w, tile_colors, wd, tide_level);
    build_z11_yards(w, tile_colors, wd);
    /* Row 2 — Act III */
    build_z12_foundry(w, tile_colors, wd);
    build_z13_smelter(w, tile_colors, wd);
    build_z14_substation(w, tile_colors, wd);
    build_z15_customs(w, tile_colors, wd);
    build_z16_railhead(w, tile_colors, wd);
    build_z17_rampart(w, tile_colors, wd, tide_level);
    /* Row 3 — Act IV */
    build_z18_battery(w, tile_colors, wd);
    build_z19_spire(w, tile_colors, wd);
    build_z20_vault(w, tile_colors, wd);
    build_z21_quarantine(w, tile_colors, wd, tide_level);
    build_z22_lighthouse(w, tile_colors, wd);
    build_z23_skydock(w, tile_colors, wd);

    build_all_zone_links(w, tile_colors, wd);
    apply_weathering(w, tile_colors, wd);
}

void mw_world_update_water(uint32_t *tile_colors, const MwWorldData *wd, uint32_t tide_level) {
    uint32_t wc = water_col_for_tide(tide_level);
    for (uint32_t i = 0u; i < MW_MAP_SZ; ++i) {
        if (wd->is_water[i]) tile_colors[i] = wc;
    }
}

/* ============================================================================
 * 144-Light Harbor Catalog + Nearest-50 Dynamic Light Streaming (0 extra GPU cost!)
 * ============================================================================ */
static void push_wlight(MwWorldData *wd, float x, float y, float z, float rad,
                        float r, float g, float b, float inten) {
    MwWorldLight *l;
    if (wd->light_count >= MW_MAX_WORLD_LIGHTS) return;
    l = &wd->lights[wd->light_count++];
    l->wx = x; l->wy = y; l->wz = z; l->radius = rad;
    l->r = r; l->g = g; l->b = b; l->intensity = inten;
}

void mw_world_rebuild_light_catalog(MwWorldData *wd, uint64_t f) {
    static const float ZONE_RGB[MW_ZONE_COUNT][3] = {
        { 0.95f, 0.70f, 0.36f }, /* 00 Cistern */
        { 0.30f, 0.80f, 0.95f }, /* 01 Pumps */
        { 0.96f, 0.76f, 0.42f }, /* 02 Locks */
        { 1.00f, 0.62f, 0.30f }, /* 03 Tenements */
        { 0.48f, 0.88f, 1.00f }, /* 04 Cold Storage */
        { 0.34f, 0.86f, 0.78f }, /* 05 Breakwater */
        { 0.96f, 0.72f, 0.34f }, /* 06 Tunnels */
        { 1.00f, 0.74f, 0.38f }, /* 07 Market */
        { 0.56f, 0.96f, 0.92f }, /* 08 Clinic */
        { 0.96f, 0.64f, 0.72f }, /* 09 Old Quarter */
        { 0.38f, 0.90f, 0.76f }, /* 10 Drydock 3 */
        { 1.00f, 0.70f, 0.34f }, /* 11 Cargo Yards */
        { 1.00f, 0.46f, 0.16f }, /* 12 Rust Foundry */
        { 1.00f, 0.38f, 0.22f }, /* 13 Smelter Yards */
        { 0.42f, 0.76f, 1.00f }, /* 14 Substation Four */
        { 0.82f, 0.88f, 1.00f }, /* 15 Customs House */
        { 1.00f, 0.44f, 0.32f }, /* 16 Railhead Depot */
        { 0.98f, 0.68f, 0.42f }, /* 17 Sea-Wall Rampart */
        { 1.00f, 0.34f, 0.30f }, /* 18 North Battery */
        { 0.40f, 0.90f, 1.00f }, /* 19 Relay Spire */
        { 0.38f, 0.78f, 1.00f }, /* 20 Archive Vault */
        { 0.30f, 0.86f, 0.82f }, /* 21 Quarantine Lock */
        { 1.00f, 0.84f, 0.40f }, /* 22 Lighthouse Point */
        { 0.28f, 0.98f, 0.72f }  /* 23 Sky-Dock Pier */
    };
    int breach = (f & (MW_FLAG_ALLY_TAREK | MW_FLAG_ALLY_MAREN | MW_FLAG_WENT_SOLO)) != 0u;
    int purged = (f & MW_FLAG_SHARD_PURGED) != 0u;
    int spire_on = (f & (MW_FLAG_GRID_SPIRE | MW_FLAG_SPIRE_RAW)) != 0u;

    wd->light_count = 0u;
    wd->lights_valid = 0;

    /* Iconic detailed Salt Cistern lights (Zone 00) */
    push_wlight(wd, 3.5f,  5.5f, 2.5f,  7.5f, 1.00f, 0.62f, 0.30f, 2.0f);
    push_wlight(wd, 3.5f, 11.0f, 2.4f,  6.5f, 0.38f, 0.72f, 0.96f, 1.7f);
    push_wlight(wd, 12.5f, 9.0f, 2.6f, 11.0f, 0.18f, 0.82f, 0.94f, 2.2f);
    push_wlight(wd, 19.5f, 7.5f, 2.8f,  9.5f, 1.00f, 0.68f, 0.32f, 2.1f);
    push_wlight(wd, 12.5f,17.5f, 2.8f,  9.5f, 0.95f, 0.72f, 0.42f, 2.0f);
    push_wlight(wd, 12.5f,24.5f, 2.8f, 11.0f, breach ? 1.00f : 0.72f, breach ? 0.24f : 0.54f, breach ? 0.18f : 0.46f, breach ? 3.2f : 1.6f);

    /* Rich 6-light cluster per remaining 23 districts (total ~144 lights across 24 districts!) */
    for (uint32_t zi = 1u; zi < MW_ZONE_COUNT; ++zi) {
        int32_t ox, oy;
        float r = ZONE_RGB[zi][0], g = ZONE_RGB[zi][1], b = ZONE_RGB[zi][2];
        float cx, cy, center_z = 3.0f, center_i = 2.6f;
        mw_zone_origin((MwZoneId)zi, &ox, &oy);
        cx = (float)ox + 14.5f;
        cy = (float)oy + 14.5f;
        if (zi == MW_ZONE_VAULT && purged) { r = 1.0f; g = 0.26f; b = 0.22f; }
        if (zi == MW_ZONE_SPIRE && spire_on) { center_i = 3.6f; center_z = 3.8f; }
        if (zi == MW_ZONE_LIGHTHOUSE && (f & MW_FLAG_BEACON_SEIZED)) { center_i = 1.5f; }

        /* Center landmark hero lamp */
        push_wlight(wd, cx, cy, center_z, 12.5f, r, g, b, center_i);
        /* 4 quadrant perimeter lamps with warm/cool contrast */
        push_wlight(wd, (float)ox + 7.5f,  (float)oy + 7.5f,  2.8f, 10.0f, r * 0.92f + 0.08f, g * 0.85f + 0.05f, b * 0.80f + 0.05f, 2.0f);
        push_wlight(wd, (float)ox + 21.5f, (float)oy + 7.5f,  2.8f, 10.0f, r * 0.85f + 0.12f, g * 0.90f,         b * 0.85f + 0.08f, 2.0f);
        push_wlight(wd, (float)ox + 7.5f,  (float)oy + 21.5f, 2.8f, 10.0f, r * 0.85f + 0.10f, g * 0.88f,         b * 0.92f + 0.08f, 2.0f);
        push_wlight(wd, (float)ox + 21.5f, (float)oy + 21.5f, 2.8f, 10.0f, r,                 g * 0.92f,         b * 0.88f,         2.1f);
        /* Special district focal light (Kestrel-9 emerald pad, Solis core, Foundry slag, Clinic ward) */
        if (zi == MW_ZONE_SKYDOCK) {
            push_wlight(wd, (float)ox + 22.5f, (float)oy + 14.5f, 3.6f, 13.5f, 0.24f, 1.00f, 0.70f, 3.5f);
        } else if (zi == MW_ZONE_VAULT) {
            push_wlight(wd, (float)ox + 24.5f, (float)oy + 14.5f, 3.3f, 12.5f, purged ? 1.0f : 0.48f, purged ? 0.24f : 0.94f, purged ? 0.20f : 1.0f, 3.3f);
        } else if (zi == MW_ZONE_FOUNDRY || zi == MW_ZONE_SMELTER) {
            push_wlight(wd, (float)ox + 7.5f, (float)oy + 11.5f, 1.8f, 11.0f, 1.00f, 0.40f, 0.12f, 3.0f);
        } else {
            push_wlight(wd, cx, (float)oy + 26.0f, 2.8f, 9.0f, 0.96f, 0.78f, 0.46f, 1.8f);
        }
    }
}

void mw_world_stream_lights(MK_World *w, MwWorldData *wd, float cam_x, float cam_y, int force) {
    uint32_t idx[MW_MAX_WORLD_LIGHTS];
    float dist2[MW_MAX_WORLD_LIGHTS];
    uint32_t n, pick;
    float dx, dy;
    if (!w || !wd || wd->light_count == 0u) return;
    dx = cam_x - wd->last_light_x;
    dy = cam_y - wd->last_light_y;
    if (!force && wd->lights_valid && (dx * dx + dy * dy) < 20.25f) {
        return; /* Camera moved < 4.5 tiles: reuse cached static light grid! */
    }
    n = wd->light_count;
    if (n > MW_MAX_WORLD_LIGHTS) n = MW_MAX_WORLD_LIGHTS;
    for (uint32_t i = 0u; i < n; ++i) {
        float lx = wd->lights[i].wx - cam_x;
        float ly = wd->lights[i].wy - cam_y;
        idx[i] = i;
        dist2[i] = lx * lx + ly * ly;
    }
    pick = n < MW_STREAM_STATIC_LIGHTS ? n : MW_STREAM_STATIC_LIGHTS;
    /* Partial selection sort for top-50 closest lights (< 3 us on 144 lights) */
    for (uint32_t i = 0u; i < pick; ++i) {
        uint32_t best = i;
        for (uint32_t j = i + 1u; j < n; ++j) {
            if (dist2[j] < dist2[best]) best = j;
        }
        if (best != i) {
            uint32_t ti = idx[i]; idx[i] = idx[best]; idx[best] = ti;
            float td = dist2[i]; dist2[i] = dist2[best]; dist2[best] = td;
        }
    }
    mk_clear_static_lights(w);
    for (uint32_t i = 0u; i < pick; ++i) {
        const MwWorldLight *l = &wd->lights[idx[i]];
        mk_add_static_light(w, l->wx, l->wy, l->wz, l->radius, l->r, l->g, l->b, l->intensity);
    }
    wd->last_light_x = cam_x;
    wd->last_light_y = cam_y;
    wd->lights_valid = 1;
}
