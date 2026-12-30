#ifndef MASKWARD_WORLD_GEN_H
#define MASKWARD_WORLD_GEN_H

#include "monokernel.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Greater Verkh Harbor: 6x4 grid of 29x29 districts = 176x116 = 20,416 tiles (4.34x original 84x56!) */
#define MW_SEC_COLS 6u
#define MW_SEC_ROWS 4u
#define MW_SEC_W    29u
#define MW_SEC_H    29u
#define MW_MAP_W    176u
#define MW_MAP_H    116u
#define MW_MAP_SZ   (MW_MAP_W * MW_MAP_H)
#define MW_MAX_WORLD_LIGHTS 256u
#define MW_STREAM_STATIC_LIGHTS 50u

#define MW_RGBA(r,g,b) (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))
#define MW_RGBA_ST(r,g,b,st) MK_TILE_RGBA_STYLE((r),(g),(b),(st))

/* 24 Interconnected Harbor Districts (6 columns x 4 rows, Act I South -> Act IV North) */
typedef enum MwZoneId {
    /* Row 0 (y=0..28) — Act I: Breakout & Outer Quays */
    MW_ZONE_CISTERN    = 0,  /* Detention Block B & Salt Cistern */
    MW_ZONE_PUMPS      = 1,  /* Pump Gallery & Sluice Manifold */
    MW_ZONE_LOCKS      = 2,  /* Canal Locks & Curfew Bridge */
    MW_ZONE_TENEMENTS  = 3,  /* Tenement Piers & Dock Flats */
    MW_ZONE_COLDSTORE  = 4,  /* Cold Storage & Serum Bays */
    MW_ZONE_BREAKWATER = 5,  /* Breakwater Quay & Trunk Trench */

    /* Row 1 (y=29..57) — Act II: The Harbor Web */
    MW_ZONE_TUNNELS    = 6,  /* Drainage Tunnels & Sub-Pipes */
    MW_ZONE_MARKET     = 7,  /* Sunken Market & Canal Promenade */
    MW_ZONE_CLINIC     = 8,  /* East Salt Clinic & Fever Ward 4 */
    MW_ZONE_OLDQUARTER = 9,  /* Old Quarter & Yara's Mezzanine */
    MW_ZONE_DRYDOCK    = 10, /* Deep Drydock 3 & Caisson Basin */
    MW_ZONE_YARDS      = 11, /* Cargo Yards & Sniper Crane Deck */

    /* Row 2 (y=58..86) — Act III: The Conspiracy Fractures */
    MW_ZONE_FOUNDRY    = 12, /* Rust Foundry & Line 2 Catwalk */
    MW_ZONE_SMELTER    = 13, /* Smelter Yards & Vaelor Kilns */
    MW_ZONE_SUBSTATION = 14, /* Substation Four & Master Grid */
    MW_ZONE_CUSTOMS    = 15, /* Customs House & Vance's Audit Hall */
    MW_ZONE_RAILHEAD   = 16, /* Railhead Depot & Armored Spur */
    MW_ZONE_RAMPART    = 17, /* Sea-Wall Rampart & Channel Four */

    /* Row 3 (y=87..115) — Act IV: The Apex & Dawn */
    MW_ZONE_BATTERY    = 18, /* North Battery & Artillery Ridge */
    MW_ZONE_SPIRE      = 19, /* Relay Spire & Broadcast Tower */
    MW_ZONE_VAULT      = 20, /* Archive Vault & Archon Solis Core */
    MW_ZONE_QUARANTINE = 21, /* Quarantine Lock & Sea-Gate */
    MW_ZONE_LIGHTHOUSE = 22, /* Lighthouse Point & Cliff Beacon */
    MW_ZONE_SKYDOCK    = 23, /* Sky-Dock Pier & Kestrel-9 Apron */

    MW_ZONE_COUNT      = 24
} MwZoneId;

typedef struct MwWorldLight {
    float wx, wy, wz, radius;
    float r, g, b, intensity;
} MwWorldLight;

typedef struct MwWorldData {
    uint8_t      zone_of[MW_MAP_SZ];
    uint8_t      is_water[MW_MAP_SZ];
    uint8_t      is_extract[MW_MAP_SZ];
    MwWorldLight lights[MW_MAX_WORLD_LIGHTS];
    uint32_t     light_count;
    float        last_light_x;
    float        last_light_y;
    int          lights_valid;
} MwWorldData;

void        mw_zone_origin(MwZoneId z, int32_t *out_ox, int32_t *out_oy);
void        mw_world_build(MK_World *w, uint32_t *tile_colors, MwWorldData *wd, uint32_t tide_level);
void        mw_world_update_water(uint32_t *tile_colors, const MwWorldData *wd, uint32_t tide_level);
void        mw_world_rebuild_light_catalog(MwWorldData *wd, uint64_t story_flags);
void        mw_world_stream_lights(MK_World *w, MwWorldData *wd, float cam_x, float cam_y, int force);
const char *mw_zone_name(MwZoneId z);
uint32_t    mw_zone_act_tag(MwZoneId z);
uint32_t    mw_zone_accent_argb(MwZoneId z);
uint32_t    mw_zone_minimap_argb(MwZoneId z);
MwZoneId    mw_world_zone_at(const MwWorldData *wd, int32_t tx, int32_t ty);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_WORLD_GEN_H */
