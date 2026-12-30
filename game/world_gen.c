#include "world_gen.h"

#include <string.h>

const char *mw_zone_name(MwZoneId z) {
    switch (z) {
        case MW_ZONE_CISTERN: return "SALT CISTERN";
        case MW_ZONE_FOUNDRY: return "RUST FOUNDRY";
        case MW_ZONE_MARKET:  return "SUNKEN MARKET";
        case MW_ZONE_VAULT:   return "ARCHIVE VAULT";
        case MW_ZONE_YARDS:   return "CARGO YARDS";
        case MW_ZONE_SKYDOCK: return "SKY-DOCK PIER";
        default:              return "VERKH HARBOR";
    }
}

uint32_t mw_zone_accent_argb(MwZoneId z) {
    switch (z) {
        case MW_ZONE_CISTERN: return 0xFF5EE8C2u;
        case MW_ZONE_FOUNDRY: return 0xFFFF9642u;
        case MW_ZONE_MARKET:  return 0xFFE8C868u;
        case MW_ZONE_VAULT:   return 0xFF6AB8FFu;
        case MW_ZONE_YARDS:   return 0xFFD99858u;
        case MW_ZONE_SKYDOCK: return 0xFF72F5B4u;
        default:              return 0xFFFFFFFFu;
    }
}

MwZoneId mw_world_zone_at(const MwWorldData *wd, int32_t tx, int32_t ty) {
    if (!wd || tx < 0 || ty < 0 || (uint32_t)tx >= MW_MAP_W || (uint32_t)ty >= MW_MAP_H) {
        return MW_ZONE_CISTERN;
    }
    return (MwZoneId)wd->zone_of[(uint32_t)ty * MW_MAP_W + (uint32_t)tx];
}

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

static void carve_door(MK_World *w, uint32_t *tc, MwWorldData *wd,
                       int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                       float h, uint32_t floor_col, uint8_t zone) {
    fill_rect(w, tc, wd, x0, y0, x1, y1, MK_TILE_WALKABLE, h, floor_col, zone);
}

static uint32_t water_col_for_tide(uint32_t tide) {
    if (tide >= 2u) return MW_RGBA(76, 194, 224);
    if (tide == 1u) return MW_RGBA(52, 152, 188);
    return MW_RGBA(32, 106, 138);
}

static void build_zone_cistern(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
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
    const uint32_t wcol = water_col_for_tide(tide);

    fill_rect(w, tc, wd, 1, 1, 24, 27, MK_TILE_WALKABLE, 0.0f, floor_dry, MW_ZONE_CISTERN);
    wall_border(w, tc, wd, 0, 0, 25, 28, wall_stone, MW_ZONE_CISTERN);

    /* Weathered sandstone basin curb ring & central service walkway */
    fill_rect(w, tc, wd, 8, 4, 17, 14, MK_TILE_WALKABLE, 0.0f, floor_trim, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 11, 15, 14, 20, MK_TILE_WALKABLE, 0.0f, floor_trim, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 18, 13, 24, 16, MK_TILE_WALKABLE, 0.0f, floor_trim, MW_ZONE_CISTERN);

    /* West holding cells (Oran in Cell 1, Tomas in Cell 2 — both locked behind iron bars!) */
    fill_rect(w, tc, wd, 1, 1, 6, 12, MK_TILE_WALKABLE, 0.0f, floor_cell, MW_ZONE_CISTERN);
    for (int32_t y = 1; y <= 12; ++y) {
        if (y == 4 || y == 5 || y == 6 || y == 7 || y == 10) {
            set_cell(w, tc, wd, 6, y, MK_TILE_LOW_COVER, 0.0f, col_bars, MW_ZONE_CISTERN); /* Locked iron cell bars */
        } else {
            set_cell(w, tc, wd, 6, y, MK_TILE_HIGH_COVER, 0.0f, wall_stone, MW_ZONE_CISTERN);
        }
    }
    fill_rect(w, tc, wd, 1, 8, 5, 8, MK_TILE_HIGH_COVER, 0.0f, wall_stone, MW_ZONE_CISTERN);
    fill_rect(w, tc, wd, 2, 8, 4, 8, MK_TILE_LOW_COVER, 0.0f, col_bars, MW_ZONE_CISTERN); /* Low barred cell rail */
    fill_rect(w, tc, wd, 1, 13, 6, 13, MK_TILE_HIGH_COVER, 0.0f, wall_stone, MW_ZONE_CISTERN); /* Seal Cell 2 north wall */
    set_cell(w, tc, wd, 2, 2, MK_TILE_LOW_COVER, 0.0f, col_bunk, MW_ZONE_CISTERN);   /* Cell 1 steel detention bunk */
    set_cell(w, tc, wd, 3, 2, MK_TILE_LOW_COVER, 0.0f, col_drain, MW_ZONE_CISTERN);  /* Loose drain grate & breaker box */
    set_cell(w, tc, wd, 2, 11, MK_TILE_LOW_COVER, 0.0f, col_bunk, MW_ZONE_CISTERN);  /* Cell 2 steel detention bunk */

    /* Flooded central salt basin */
    for (int32_t y = 5; y <= 13; ++y) {
        for (int32_t x = 9; x <= 16; ++x) {
            uint32_t idx = (uint32_t)y * MW_MAP_W + (uint32_t)x;
            set_cell(w, tc, wd, x, y, (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT),
                     -0.22f, wcol, MW_ZONE_CISTERN);
            wd->is_water[idx] = 1u;
        }
    }

    /* Tactical cistern water pumps, sandbag guard posts, flanged columns, and cargo pallets */
    {
        const uint8_t low_v = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);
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
        set_cell(w, tc, wd, 8, 17, low_v, 0.0f, col_console, MW_ZONE_CISTERN); /* Log: Notice 411 console */
        set_cell(w, tc, wd, 16, 19, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_CISTERN);
        set_cell(w, tc, wd, 9, 19, low_v, 0.0f, col_pallet, MW_ZONE_CISTERN);
        set_cell(w, tc, wd, 3, 18, low_v, 0.0f, col_pallet, MW_ZONE_CISTERN);
        set_cell(w, tc, wd, 4, 23, low_v, 0.0f, col_pallet, MW_ZONE_CISTERN);
        set_cell(w, tc, wd, 21, 22, low_v, 0.0f, col_med, MW_ZONE_CISTERN); /* Med-cache crate */
        set_cell(w, tc, wd, 21, 23, low_v, 0.0f, col_pallet, MW_ZONE_CISTERN);

        /* North breach alcove (where Tarek & Maren burst through!) */
        fill_rect(w, tc, wd, 8, 21, 17, 27, MK_TILE_WALKABLE, 0.0f, floor_breach, MW_ZONE_CISTERN);
        fill_rect(w, tc, wd, 7, 21, 7, 26, MK_TILE_HIGH_COVER, 0.0f, wall_north, MW_ZONE_CISTERN);
        fill_rect(w, tc, wd, 18, 21, 18, 26, MK_TILE_HIGH_COVER, 0.0f, wall_north, MW_ZONE_CISTERN);
        set_cell(w, tc, wd, 9, 24, low_v, 0.0f, col_sandbag, MW_ZONE_CISTERN);
        set_cell(w, tc, wd, 16, 24, low_v, 0.0f, col_sandbag, MW_ZONE_CISTERN);
    }
}

static void build_zone_foundry(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    const uint32_t floor_iron  = MW_RGBA(88, 74, 68);
    const uint32_t floor_cat   = MW_RGBA(144, 108, 82);
    const uint32_t floor_step  = MW_RGBA(168, 124, 66);
    const uint32_t floor_lane  = MW_RGBA(116, 88, 70);
    const uint32_t wall_rust   = MW_RGBA(104, 58, 48);
    const uint32_t slag_glow   = MW_RGBA(218, 92, 30);
    const uint32_t col_pillar  = MW_RGBA_ST(108, 66, 54, MK_TSTYLE_PILLAR);
    const uint32_t col_mach    = MW_RGBA_ST(142, 92, 54, MK_TSTYLE_FORGE_MACH);
    const uint32_t col_pump    = MW_RGBA_ST(106, 92, 82, MK_TSTYLE_PUMP);
    const uint32_t col_valve   = MW_RGBA_ST(214, 122, 54, MK_TSTYLE_STEAM_VALVE);
    const uint32_t col_salvage = MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE);
    const uint32_t col_console = MW_RGBA_ST(78, 158, 204, MK_TSTYLE_CONSOLE);
    const uint32_t col_bars    = MW_RGBA_ST(74, 84, 100, MK_TSTYLE_BARS);

    fill_rect(w, tc, wd, 1, 30, 30, 54, MK_TILE_WALKABLE, 0.0f, floor_iron, MW_ZONE_FOUNDRY);
    wall_border(w, tc, wd, 0, 29, 31, 55, wall_rust, MW_ZONE_FOUNDRY);

    /* Brushed foundry service apron around slag basins & east conduit lane */
    fill_rect(w, tc, wd, 4, 33, 11, 45, MK_TILE_WALKABLE, 0.0f, floor_lane, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, 19, 33, 26, 45, MK_TILE_WALKABLE, 0.0f, floor_lane, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, 26, 41, 30, 44, MK_TILE_WALKABLE, 0.0f, floor_lane, MW_ZONE_FOUNDRY);

    /* Twin recessed furnace slag channels */
    fill_rect(w, tc, wd, 5, 34, 10, 44, (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT), -0.18f, slag_glow, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, 20, 34, 25, 44, (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT), -0.18f, slag_glow, MW_ZONE_FOUNDRY);

    /* Elevated steel inspection catwalk across center (amber-trimmed sculpted stair landings!) */
    fill_rect(w, tc, wd, 12, 31, 18, 32, MK_TILE_WALKABLE, 0.36f, floor_step, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, 12, 33, 18, 45, MK_TILE_WALKABLE, 0.72f, floor_cat, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, 12, 46, 18, 47, MK_TILE_WALKABLE, 0.36f, floor_step, MW_ZONE_FOUNDRY);
    /* Stair landing down east toward Archive Vault */
    fill_rect(w, tc, wd, 19, 39, 19, 43, MK_TILE_WALKABLE, 0.36f, floor_step, MW_ZONE_FOUNDRY);
    /* Stair landing down west toward Steam Valve */
    fill_rect(w, tc, wd, 11, 47, 11, 49, MK_TILE_WALKABLE, 0.36f, floor_step, MW_ZONE_FOUNDRY);

    /* Industrial smelter pillars, riveted forge machinery, steam manifold, and salvage rack */
    {
        const uint8_t low_v = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);
        set_cell(w, tc, wd, 3, 35, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 3, 36, low_v, 0.0f, col_console, MW_ZONE_FOUNDRY); /* Log: Quota console */
        set_cell(w, tc, wd, 3, 44, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 7, 48, low_v, 0.0f, col_pump, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 8, 49, MK_TILE_LOW_COVER, 0.0f, col_valve, MW_ZONE_FOUNDRY); /* Tall steam valve riser (non-vaultable) */
        set_cell(w, tc, wd, 13, 36, low_v, 0.72f, col_mach, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 17, 36, low_v, 0.72f, col_mach, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 13, 42, low_v, 0.72f, col_mach, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 17, 42, low_v, 0.72f, col_mach, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 15, 39, MK_TILE_HIGH_COVER, 0.72f, col_pillar, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 22, 48, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 27, 47, low_v, 0.0f, col_mach, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 27, 34, low_v, 0.0f, col_salvage, MW_ZONE_FOUNDRY); /* Salvage fuel cell rack */
        set_cell(w, tc, wd, 27, 36, low_v, 0.0f, col_mach, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 7, 31, low_v, 0.0f, col_mach, MW_ZONE_FOUNDRY);
        set_cell(w, tc, wd, 22, 31, low_v, 0.0f, col_mach, MW_ZONE_FOUNDRY);
    }

    /* Nila's locked holding cage (north-east corner, sealed on all 4 sides — bars strictly non-vaultable!) */
    fill_rect(w, tc, wd, 22, 50, 29, 54, MK_TILE_WALKABLE, 0.0f, floor_cat, MW_ZONE_FOUNDRY);
    fill_rect(w, tc, wd, 21, 49, 30, 49, MK_TILE_HIGH_COVER, 0.0f, wall_rust, MW_ZONE_FOUNDRY); /* South cage wall */
    set_cell(w, tc, wd, 21, 50, MK_TILE_HIGH_COVER, 0.0f, wall_rust, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, 21, 51, MK_TILE_HIGH_COVER, 0.0f, wall_rust, MW_ZONE_FOUNDRY);
    set_cell(w, tc, wd, 21, 52, MK_TILE_LOW_COVER, 0.0f, col_bars, MW_ZONE_FOUNDRY); /* Locked cage bars */
    set_cell(w, tc, wd, 21, 53, MK_TILE_LOW_COVER, 0.0f, col_bars, MW_ZONE_FOUNDRY); /* Locked cage bars */
    set_cell(w, tc, wd, 21, 54, MK_TILE_HIGH_COVER, 0.0f, wall_rust, MW_ZONE_FOUNDRY);
}

static void build_zone_market(MK_World *w, uint32_t *tc, MwWorldData *wd, uint32_t tide) {
    const uint32_t sand        = MW_RGBA(158, 136, 102);
    const uint32_t plaza       = MW_RGBA(182, 154, 112);
    const uint32_t inlay_terra = MW_RGBA(168, 108, 78);
    const uint32_t inlay_teal  = MW_RGBA(96, 138, 136);
    const uint32_t wall_s      = MW_RGBA(126, 98, 76);
    const uint32_t col_pillar  = MW_RGBA_ST(132, 106, 82, MK_TSTYLE_PILLAR);
    const uint32_t stall_red   = MW_RGBA_ST(194, 68, 54, MK_TSTYLE_STALL);
    const uint32_t stall_gld   = MW_RGBA_ST(190, 142, 52, MK_TSTYLE_STALL);
    const uint32_t col_sandbag = MW_RGBA_ST(158, 136, 100, MK_TSTYLE_SANDBAG_WALL);
    const uint32_t col_console = MW_RGBA_ST(78, 158, 204, MK_TSTYLE_CONSOLE);
    const uint32_t col_med     = MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST);
    const uint32_t col_salvage = MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE);
    const uint32_t bridge      = MW_RGBA(154, 148, 136);
    const uint32_t wcol        = water_col_for_tide(tide);

    fill_rect(w, tc, wd, 27, 1, 56, 27, MK_TILE_WALKABLE, 0.0f, sand, MW_ZONE_MARKET);
    wall_border(w, tc, wd, 26, 0, 57, 28, wall_s, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, 30, 8, 39, 18, MK_TILE_WALKABLE, 0.0f, plaza, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, 45, 8, 54, 18, MK_TILE_WALKABLE, 0.0f, plaza, MW_ZONE_MARKET);
    /* Painted bazaar courtyard runner carpets & canal-bank ceramic inlays */
    fill_rect(w, tc, wd, 32, 11, 36, 14, MK_TILE_WALKABLE, 0.0f, inlay_terra, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, 33, 12, 35, 13, MK_TILE_WALKABLE, 0.0f, inlay_teal, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, 47, 12, 52, 15, MK_TILE_WALKABLE, 0.0f, inlay_terra, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, 48, 13, 51, 14, MK_TILE_WALKABLE, 0.0f, inlay_teal, MW_ZONE_MARKET);

    /* North-South Canal splitting the Market */
    for (int32_t y = 1; y <= 27; ++y) {
        for (int32_t x = 40; x <= 43; ++x) {
            uint32_t idx = (uint32_t)y * MW_MAP_W + (uint32_t)x;
            set_cell(w, tc, wd, x, y, (uint8_t)(MK_TILE_WALKABLE | MK_TILE_DIFFICULT),
                     -0.22f, wcol, MW_ZONE_MARKET);
            wd->is_water[idx] = 1u;
        }
    }
    /* Two solid stone arched bridges across the canal (0.18m height -> sculpted 2-step bridge approaches!) */
    fill_rect(w, tc, wd, 40, 8, 43, 10, MK_TILE_WALKABLE, 0.18f, bridge, MW_ZONE_MARKET);
    fill_rect(w, tc, wd, 40, 19, 43, 21, MK_TILE_WALKABLE, 0.18f, bridge, MW_ZONE_MARKET);

    /* Connected 2-tile bazaar awning stall (roofed, non-vaultable) + vaultable wooden handcarts & sandbag posts */
    {
        const uint8_t low_v = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);
        set_cell(w, tc, wd, 30, 5, MK_TILE_LOW_COVER, 0.0f, stall_red, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 31, 5, MK_TILE_LOW_COVER, 0.0f, stall_gld, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 34, 9, low_v, 0.0f, stall_gld, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 34, 16, low_v, 0.0f, stall_red, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 37, 13, low_v, 0.0f, stall_gld, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 32, 22, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 33, 20, low_v, 0.0f, col_console, MW_ZONE_MARKET); /* Log: Voted Yes console */
        set_cell(w, tc, wd, 36, 23, low_v, 0.0f, stall_red, MW_ZONE_MARKET);
        /* East bank sandbag checkpoints & archway columns for Canal Bridge firefight */
        set_cell(w, tc, wd, 46, 9, low_v, 0.0f, col_sandbag, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 46, 13, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 46, 19, low_v, 0.0f, col_sandbag, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 50, 11, low_v, 0.0f, col_sandbag, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 50, 16, MK_TILE_HIGH_COVER, 0.0f, col_pillar, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 52, 5, low_v, 0.0f, col_med, MW_ZONE_MARKET);     /* Med-cache chest */
        set_cell(w, tc, wd, 52, 7, low_v, 0.0f, col_salvage, MW_ZONE_MARKET); /* Dead-drop salvage rack */
        set_cell(w, tc, wd, 53, 7, low_v, 0.0f, stall_red, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 53, 21, low_v, 0.0f, stall_gld, MW_ZONE_MARKET);
        set_cell(w, tc, wd, 49, 4, low_v, 0.0f, stall_red, MW_ZONE_MARKET);
    }
}

static void build_zone_vault(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    const uint32_t marble      = MW_RGBA(60, 74, 104);
    const uint32_t aisle       = MW_RGBA(104, 130, 168);
    const uint32_t brass_trim  = MW_RGBA(150, 132, 92);
    const uint32_t dais_marble = MW_RGBA(124, 154, 192);
    const uint32_t wall_ob     = MW_RGBA(44, 56, 84);
    const uint32_t col_server  = MW_RGBA_ST(58, 134, 202, MK_TSTYLE_SERVER_RACK);
    const uint32_t col_console = MW_RGBA_ST(84, 164, 218, MK_TSTYLE_CONSOLE);
    const uint32_t col_core    = MW_RGBA_ST(128, 224, 250, MK_TSTYLE_ARCHON_CORE);

    fill_rect(w, tc, wd, 33, 30, 60, 54, MK_TILE_WALKABLE, 0.0f, marble, MW_ZONE_VAULT);
    wall_border(w, tc, wd, 32, 29, 61, 55, wall_ob, MW_ZONE_VAULT);

    /* Crisp inlaid brass-bordered cathedral central aisle */
    fill_rect(w, tc, wd, 43, 30, 49, 52, MK_TILE_WALKABLE, 0.0f, brass_trim, MW_ZONE_VAULT);
    fill_rect(w, tc, wd, 44, 30, 48, 52, MK_TILE_WALKABLE, 0.0f, aisle, MW_ZONE_VAULT);
    fill_rect(w, tc, wd, 34, 41, 59, 45, MK_TILE_WALKABLE, 0.0f, brass_trim, MW_ZONE_VAULT);
    fill_rect(w, tc, wd, 34, 42, 59, 44, MK_TILE_WALKABLE, 0.0f, aisle, MW_ZONE_VAULT);

    /* Tall glowing sapphire server monolith cabinets */
    for (int32_t y = 34; y <= 38; y += 2) {
        set_cell(w, tc, wd, 37, y, MK_TILE_HIGH_COVER, 0.0f, col_server, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 41, y, MK_TILE_HIGH_COVER, 0.0f, col_server, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 51, y, MK_TILE_HIGH_COVER, 0.0f, col_server, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 55, y, MK_TILE_HIGH_COVER, 0.0f, col_server, MW_ZONE_VAULT);
    }
    for (int32_t y = 48; y <= 52; y += 2) {
        set_cell(w, tc, wd, 37, y, MK_TILE_HIGH_COVER, 0.0f, col_server, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 41, y, MK_TILE_HIGH_COVER, 0.0f, col_server, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 51, y, MK_TILE_HIGH_COVER, 0.0f, col_server, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 55, y, MK_TILE_HIGH_COVER, 0.0f, col_server, MW_ZONE_VAULT);
    }

    /* Low tactical CRT archive data terminals (waist-high, vaultable) */
    {
        const uint8_t low_v = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);
        set_cell(w, tc, wd, 40, 36, low_v, 0.0f, col_console, MW_ZONE_VAULT); /* Log: Casualties console */
        set_cell(w, tc, wd, 40, 50, low_v, 0.0f, col_console, MW_ZONE_VAULT); /* Log: Oran File console */
        set_cell(w, tc, wd, 44, 34, low_v, 0.0f, col_console, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 48, 34, low_v, 0.0f, col_console, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 44, 39, low_v, 0.0f, col_console, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 48, 39, low_v, 0.0f, col_console, MW_ZONE_VAULT);
        set_cell(w, tc, wd, 46, 47, low_v, 0.0f, col_console, MW_ZONE_VAULT);
    }

    /* Solis Archon Core spire on elevated east wing dais (sculpted 3-step marble stairs!) */
    fill_rect(w, tc, wd, 53, 41, 58, 45, MK_TILE_WALKABLE, 0.36f, dais_marble, MW_ZONE_VAULT);
    set_cell(w, tc, wd, 57, 43, MK_TILE_HIGH_COVER, 0.36f, col_core, MW_ZONE_VAULT);
}

static void build_zone_yards(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    const uint32_t slate       = MW_RGBA(76, 86, 98);
    const uint32_t lane_amber  = MW_RGBA(154, 130, 68);
    const uint32_t deck        = MW_RGBA(116, 128, 146);
    const uint32_t deck_step   = MW_RGBA(156, 132, 74);
    const uint32_t wall_yd     = MW_RGBA(60, 70, 82);
    const uint32_t cont_oc     = MW_RGBA_ST(186, 112, 46, MK_TSTYLE_CONTAINER);
    const uint32_t cont_cr     = MW_RGBA_ST(168, 58, 54, MK_TSTYLE_CONTAINER);
    const uint32_t cont_bl     = MW_RGBA_ST(56, 104, 142, MK_TSTYLE_CONTAINER);
    const uint32_t pal_oc      = MW_RGBA_ST(172, 118, 58, MK_TSTYLE_PALLET);
    const uint32_t pal_bl      = MW_RGBA_ST(70, 106, 138, MK_TSTYLE_PALLET);
    const uint32_t pal_cr      = MW_RGBA_ST(158, 70, 62, MK_TSTYLE_PALLET);
    const uint32_t col_shield  = MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD);
    const uint32_t col_console = MW_RGBA_ST(78, 158, 204, MK_TSTYLE_CONSOLE);
    const uint32_t col_med     = MW_RGBA_ST(72, 192, 118, MK_TSTYLE_MEDCHEST);
    const uint32_t col_salvage = MW_RGBA_ST(222, 178, 64, MK_TSTYLE_SALVAGE);
    const uint8_t low_v        = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    fill_rect(w, tc, wd, 59, 1, 82, 27, MK_TILE_WALKABLE, 0.0f, slate, MW_ZONE_YARDS);
    wall_border(w, tc, wd, 58, 0, 83, 28, wall_yd, MW_ZONE_YARDS);

    /* Painted harbor loading-bay transit lanes */
    fill_rect(w, tc, wd, 59, 14, 75, 15, MK_TILE_WALKABLE, 0.0f, lane_amber, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, 71, 15, 72, 27, MK_TILE_WALKABLE, 0.0f, lane_amber, MW_ZONE_YARDS);

    /* Unified corrugated steel ISO shipping containers (non-vaultable) + vaultable harbor freight pallets */
    fill_rect(w, tc, wd, 62, 6, 63, 9, MK_TILE_HIGH_COVER, 0.0f, cont_oc, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, 62, 17, 63, 20, MK_TILE_HIGH_COVER, 0.0f, cont_bl, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, 67, 10, 68, 13, MK_TILE_HIGH_COVER, 0.0f, cont_cr, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, 67, 20, 69, 21, MK_TILE_LOW_COVER, 0.0f, cont_oc, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, 71, 4, 72, 6, MK_TILE_LOW_COVER, 0.0f, cont_bl, MW_ZONE_YARDS);
    set_cell(w, tc, wd, 63, 22, low_v, 0.0f, col_console, MW_ZONE_YARDS); /* Log: Manifest console */
    set_cell(w, tc, wd, 65, 22, low_v, 0.0f, col_med, MW_ZONE_YARDS);     /* Med-cache chest */
    set_cell(w, tc, wd, 65, 14, low_v, 0.0f, pal_oc, MW_ZONE_YARDS);
    set_cell(w, tc, wd, 69, 16, low_v, 0.0f, pal_bl, MW_ZONE_YARDS);
    set_cell(w, tc, wd, 73, 18, low_v, 0.0f, pal_cr, MW_ZONE_YARDS);
    set_cell(w, tc, wd, 75, 9, low_v, 0.0f, pal_oc, MW_ZONE_YARDS);
    set_cell(w, tc, wd, 77, 5, low_v, 0.0f, col_salvage, MW_ZONE_YARDS);  /* Salvage fuel rack */

    /* Elevated sniper crane deck along east edge (sculpted industrial stairs + high-ground bonus!) */
    fill_rect(w, tc, wd, 76, 12, 76, 17, MK_TILE_WALKABLE, 0.36f, deck_step, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, 77, 11, 80, 18, MK_TILE_WALKABLE, 0.72f, deck, MW_ZONE_YARDS);
    fill_rect(w, tc, wd, 77, 19, 80, 20, MK_TILE_WALKABLE, 0.36f, deck_step, MW_ZONE_YARDS);
    set_cell(w, tc, wd, 77, 13, low_v, 0.72f, col_shield, MW_ZONE_YARDS);
    set_cell(w, tc, wd, 77, 16, low_v, 0.72f, col_shield, MW_ZONE_YARDS);
}

static void build_zone_skydock(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    const uint32_t steel      = MW_RGBA(104, 118, 138);
    const uint32_t runway_str = MW_RGBA(172, 144, 74);
    const uint32_t deck_hi    = MW_RGBA(128, 144, 166);
    const uint32_t wall_dk    = MW_RGBA(66, 76, 94);
    const uint32_t col_shield = MW_RGBA_ST(98, 112, 132, MK_TSTYLE_BLAST_SHIELD);
    const uint32_t col_pylon  = MW_RGBA_ST(88, 100, 120, MK_TSTYLE_PILLAR);
    const uint32_t pad        = MW_RGBA(48, 204, 154);
    const uint8_t low_v       = (uint8_t)(MK_TILE_LOW_COVER | MK_TILE_VAULTABLE);

    fill_rect(w, tc, wd, 63, 30, 82, 54, MK_TILE_WALKABLE, 0.36f, steel, MW_ZONE_SKYDOCK);
    wall_border(w, tc, wd, 62, 29, 83, 55, wall_dk, MW_ZONE_SKYDOCK);

    /* Painted amber pier runway guidance centerline */
    fill_rect(w, tc, wd, 64, 42, 73, 44, MK_TILE_WALKABLE, 0.36f, runway_str, MW_ZONE_SKYDOCK);

    /* Raised extraction skiff apron (east side — sculpted 3-step flight!) */
    fill_rect(w, tc, wd, 74, 34, 81, 50, MK_TILE_WALKABLE, 0.72f, deck_hi, MW_ZONE_SKYDOCK);
    for (int32_t y = 40; y <= 46; ++y) {
        for (int32_t x = 76; x <= 80; ++x) {
            uint32_t idx = (uint32_t)y * MW_MAP_W + (uint32_t)x;
            set_cell(w, tc, wd, x, y, MK_TILE_WALKABLE, 0.72f, pad, MW_ZONE_SKYDOCK);
            wd->is_extract[idx] = 1u;
        }
    }

    /* Angled steel blast deflectors (vaultable) & armored deck pylons framing Captain Dren's boss arena */
    set_cell(w, tc, wd, 67, 36, low_v, 0.36f, col_shield, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 67, 41, MK_TILE_HIGH_COVER, 0.36f, col_pylon, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 67, 46, MK_TILE_HIGH_COVER, 0.36f, col_pylon, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 67, 50, low_v, 0.36f, col_shield, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 71, 35, low_v, 0.36f, col_shield, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 71, 39, low_v, 0.36f, col_shield, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 71, 45, low_v, 0.36f, col_shield, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 71, 49, low_v, 0.36f, col_shield, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 74, 38, low_v, 0.72f, col_shield, MW_ZONE_SKYDOCK);
    set_cell(w, tc, wd, 74, 48, low_v, 0.72f, col_shield, MW_ZONE_SKYDOCK);
}

static void build_zone_links(MK_World *w, uint32_t *tc, MwWorldData *wd) {
    /* 1. Cistern <-> Foundry (North Breach tunnel, x=11..14, y=27..30) */
    carve_door(w, tc, wd, 11, 27, 14, 30, 0.0f, MW_RGBA(126, 94, 82), MW_ZONE_FOUNDRY);
    /* 2. Cistern <-> Market (East Harbor Arch, x=24..27, y=13..16) */
    carve_door(w, tc, wd, 24, 13, 27, 16, 0.0f, MW_RGBA(154, 136, 108), MW_ZONE_MARKET);
    /* 3. Foundry <-> Archive Vault (Upper Conduit Bridge, x=30..33, y=41..44) */
    carve_door(w, tc, wd, 30, 41, 33, 44, 0.0f, MW_RGBA(94, 110, 138), MW_ZONE_VAULT);
    /* 4. Market <-> Archive Vault (Cathedral Steps, x=44..47, y=27..30 — raised sculpted marble step landing!) */
    carve_door(w, tc, wd, 44, 27, 47, 30, 0.0f, MW_RGBA(106, 124, 152), MW_ZONE_VAULT);
    carve_door(w, tc, wd, 44, 28, 47, 29, 0.18f, MW_RGBA(122, 142, 174), MW_ZONE_VAULT);
    /* 5. Market <-> Cargo Yards (Seawall Road, x=56..59, y=13..16) */
    carve_door(w, tc, wd, 56, 13, 59, 16, 0.0f, MW_RGBA(112, 108, 102), MW_ZONE_YARDS);
    /* 6. Archive Vault <-> Sky-Dock (North Blast Gate, x=60..63, y=42..45) */
    carve_door(w, tc, wd, 60, 42, 63, 45, 0.36f, MW_RGBA(116, 132, 156), MW_ZONE_SKYDOCK);
    /* 7. Cargo Yards <-> Sky-Dock (South Dock Ramp, x=70..73, y=27..30) */
    carve_door(w, tc, wd, 70, 27, 73, 30, 0.18f, MW_RGBA(116, 128, 144), MW_ZONE_SKYDOCK);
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
    /* Default solid dark bulkhead between districts */
    fill_rect(w, tile_colors, wd, 0, 0, (int32_t)MW_MAP_W - 1, (int32_t)MW_MAP_H - 1,
              MK_TILE_HIGH_COVER, 0.0f, MW_RGBA(38, 42, 50), MW_ZONE_CISTERN);

    build_zone_cistern(w, tile_colors, wd, tide_level);
    build_zone_foundry(w, tile_colors, wd);
    build_zone_market(w, tile_colors, wd, tide_level);
    build_zone_vault(w, tile_colors, wd);
    build_zone_yards(w, tile_colors, wd);
    build_zone_skydock(w, tile_colors, wd);
    build_zone_links(w, tile_colors, wd);
    apply_weathering(w, tile_colors, wd);
}

void mw_world_update_water(uint32_t *tile_colors, const MwWorldData *wd, uint32_t tide_level) {
    uint32_t wc = water_col_for_tide(tide_level);
    for (uint32_t i = 0u; i < MW_MAP_SZ; ++i) {
        if (wd->is_water[i]) tile_colors[i] = wc;
    }
}

static void add_l(MK_World *w, float x, float y, float z, float rad, float r, float g, float b, float inten) {
    mk_add_static_light(w, x, y, z, rad, r, g, b, inten);
}

void mw_world_setup_lights(MK_World *w, int breach_open, int shard_purged, int steam_active) {
    mk_clear_static_lights(w);

    /* Zone 1: Salt Cistern (8 lights) */
    add_l(w, 3.5f,  5.5f, 2.5f,  7.0f, 1.00f, 0.62f, 0.30f, 1.9f); /* Cell amber */
    add_l(w, 3.5f, 11.0f, 2.4f,  6.5f, 0.38f, 0.72f, 0.96f, 1.6f); /* Drowning cell cold */
    add_l(w, 12.5f, 9.0f, 2.6f, 10.5f, 0.18f, 0.80f, 0.92f, 2.1f); /* Flooded basin teal */
    add_l(w, 19.5f, 6.5f, 2.8f,  8.5f, 1.00f, 0.68f, 0.32f, 2.0f); /* East pillar lantern */
    add_l(w, 12.5f,17.5f, 2.8f,  9.0f, 0.95f, 0.72f, 0.42f, 1.9f); /* Central walkway */
    add_l(w, 22.5f,14.5f, 2.8f,  8.0f, 1.00f, 0.76f, 0.40f, 2.0f); /* Market arch beacon */
    if (breach_open) {
        add_l(w, 12.5f, 24.5f, 2.8f, 11.0f, 1.00f, 0.24f, 0.18f, 3.4f); /* Breach crimson alarm */
    } else {
        add_l(w, 12.5f, 24.5f, 2.6f,  8.0f, 0.65f, 0.50f, 0.46f, 1.4f);
    }
    add_l(w, 5.0f, 22.0f, 2.6f,  7.5f, 0.92f, 0.58f, 0.28f, 1.6f);

    /* Zone 2: Rust Foundry (9 lights) */
    add_l(w, 7.5f, 39.0f, 1.8f, 11.0f, 1.00f, 0.42f, 0.12f, 3.0f); /* West slag vat */
    add_l(w, 22.5f,39.0f, 1.8f, 11.0f, 1.00f, 0.40f, 0.12f, 3.0f); /* East slag vat */
    add_l(w, 15.0f,39.0f, 3.2f, 10.5f, 1.00f, 0.68f, 0.34f, 2.4f); /* Smelter catwalk */
    add_l(w, 8.0f, 49.0f, 2.8f,  8.5f, steam_active ? 0.85f : 1.00f, steam_active ? 0.92f : 0.62f, steam_active ? 1.00f : 0.28f, 2.4f); /* Steam valve */
    add_l(w, 25.5f,51.5f, 2.6f,  8.5f, 0.42f, 0.92f, 0.86f, 2.2f); /* Nila cell */
    add_l(w, 4.0f, 35.5f, 2.6f,  7.5f, 1.00f, 0.60f, 0.26f, 1.8f);
    add_l(w, 15.0f,48.0f, 2.8f,  8.0f, 1.00f, 0.52f, 0.24f, 1.8f);
    add_l(w, 28.0f,42.5f, 2.8f,  8.5f, 0.52f, 0.78f, 1.00f, 2.0f); /* Vault link */
    add_l(w, 12.5f,31.0f, 2.6f,  7.5f, 1.00f, 0.36f, 0.20f, 2.2f);

    /* Zone 3: Sunken Market & Canal (9 lights) */
    add_l(w, 34.0f,12.5f, 3.0f, 11.0f, 1.00f, 0.76f, 0.40f, 2.4f); /* Bazaar square */
    add_l(w, 35.0f, 5.5f, 2.6f,  8.5f, 1.00f, 0.68f, 0.34f, 2.1f); /* South stalls */
    add_l(w, 34.0f,22.0f, 2.6f,  8.5f, 1.00f, 0.64f, 0.30f, 2.0f); /* North stalls */
    add_l(w, 41.5f, 9.0f, 2.4f, 10.0f, 0.20f, 0.82f, 0.88f, 2.3f); /* South bridge canal */
    add_l(w, 41.5f,20.0f, 2.4f, 10.0f, 0.20f, 0.82f, 0.88f, 2.3f); /* North bridge canal */
    add_l(w, 49.0f,13.5f, 3.0f, 10.5f, 1.00f, 0.72f, 0.38f, 2.2f); /* East bank plaza */
    add_l(w, 52.5f, 5.5f, 2.6f,  8.0f, 0.96f, 0.52f, 0.26f, 1.9f); /* Dead-drop alley */
    add_l(w, 45.5f,26.0f, 2.8f,  8.5f, 0.48f, 0.76f, 1.00f, 2.2f); /* Vault steps */
    add_l(w, 54.5f,14.5f, 2.8f,  8.5f, 1.00f, 0.66f, 0.32f, 2.0f); /* Seawall road */

    /* Zone 4: Subterranean Archive Vault (9 lights) */
    add_l(w, 46.0f,34.5f, 3.0f, 11.0f, 0.34f, 0.70f, 1.00f, 2.5f);
    add_l(w, 46.0f,43.0f, 3.2f, 11.5f, 0.40f, 0.78f, 1.00f, 2.6f);
    add_l(w, 46.0f,50.5f, 2.8f,  9.5f, 0.30f, 0.64f, 1.00f, 2.2f);
    add_l(w, 37.0f,36.5f, 2.8f,  8.5f, 0.24f, 0.56f, 1.00f, 2.1f);
    add_l(w, 37.0f,49.5f, 2.8f,  8.5f, 0.24f, 0.56f, 1.00f, 2.1f);
    add_l(w, 54.5f,36.5f, 2.8f,  8.5f, 0.26f, 0.62f, 1.00f, 2.1f);
    add_l(w, 54.5f,50.5f, 2.8f,  8.5f, 0.26f, 0.62f, 1.00f, 2.1f);
    if (shard_purged) {
        add_l(w, 56.5f, 43.0f, 3.2f, 11.5f, 1.00f, 0.26f, 0.22f, 2.8f); /* Purged crimson */
    } else {
        add_l(w, 56.5f, 43.0f, 3.2f, 12.0f, 0.48f, 0.94f, 1.00f, 3.3f); /* Solis Shard cyan */
    }
    add_l(w, 60.0f,43.5f, 2.8f,  8.0f, 0.68f, 0.90f, 1.00f, 2.0f);

    /* Zone 5: Elevated Seawall & Cargo Yards (9 lights) */
    add_l(w, 63.5f,14.5f, 3.0f, 10.5f, 1.00f, 0.72f, 0.36f, 2.2f);
    add_l(w, 65.5f, 6.0f, 2.8f,  9.5f, 0.40f, 0.62f, 0.88f, 1.9f);
    add_l(w, 65.5f,22.5f, 2.8f,  9.5f, 0.36f, 0.86f, 0.68f, 2.0f); /* Med-cache green */
    add_l(w, 70.5f,14.5f, 3.2f, 11.0f, 1.00f, 0.68f, 0.30f, 2.4f); /* Searchlight pool */
    add_l(w, 74.5f, 6.0f, 2.8f,  9.0f, 1.00f, 0.60f, 0.26f, 2.0f);
    add_l(w, 74.5f,22.5f, 2.8f,  9.0f, 0.46f, 0.70f, 0.96f, 2.0f);
    add_l(w, 78.5f,14.5f, 3.6f, 11.0f, 1.00f, 0.80f, 0.48f, 2.7f); /* Crane sniper deck */
    add_l(w, 71.5f,26.5f, 3.0f,  9.0f, 0.50f, 0.92f, 0.80f, 2.2f); /* Dock ramp */
    add_l(w, 79.0f, 6.0f, 2.8f,  8.5f, 0.92f, 0.46f, 0.28f, 1.9f);

    /* Zone 6: Sky-Dock Pier & Extraction Apron (9 lights) */
    add_l(w, 66.0f,43.0f, 3.4f, 11.0f, 0.74f, 0.68f, 0.98f, 2.4f); /* Dawn violet wash */
    add_l(w, 70.0f,36.5f, 3.2f, 10.5f, 1.00f, 0.66f, 0.40f, 2.2f); /* Gold pier south */
    add_l(w, 70.0f,49.5f, 3.2f, 10.5f, 1.00f, 0.66f, 0.40f, 2.2f); /* Gold pier north */
    add_l(w, 73.5f,43.0f, 3.4f, 11.0f, 0.96f, 0.52f, 0.36f, 2.4f); /* Dren arena */
    add_l(w, 78.0f,43.0f, 3.6f, 13.0f, 0.24f, 1.00f, 0.70f, 3.4f); /* Extraction emerald pad */
    add_l(w, 78.0f,36.5f, 3.0f,  9.5f, 0.32f, 0.92f, 0.68f, 2.0f);
    add_l(w, 78.0f,49.5f, 3.0f,  9.5f, 0.32f, 0.92f, 0.68f, 2.0f);
    add_l(w, 64.0f,36.0f, 3.0f,  8.5f, 0.58f, 0.68f, 0.96f, 1.9f);
    add_l(w, 64.0f,50.0f, 3.0f,  8.5f, 0.58f, 0.68f, 0.96f, 1.9f);
    /* Total = 53 static lights (11 slots free for muzzle/tracer dynamic lights up to MK_MAX_LIGHTS=64) */
}
