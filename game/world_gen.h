#ifndef MASKWARD_WORLD_GEN_H
#define MASKWARD_WORLD_GEN_H

#include "monokernel.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MW_MAP_W  84u
#define MW_MAP_H  56u
#define MW_MAP_SZ (MW_MAP_W * MW_MAP_H)
#define MW_RGBA(r,g,b) (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))
#define MW_RGBA_ST(r,g,b,st) MK_TILE_RGBA_STYLE((r),(g),(b),(st))

typedef enum MwZoneId {
    MW_ZONE_CISTERN = 0, /* Flooded Holding Cells & Salt Cistern */
    MW_ZONE_FOUNDRY = 1, /* The Rust Foundry & Cooling Conduits */
    MW_ZONE_MARKET  = 2, /* Sunken Market & Canal Promenade */
    MW_ZONE_VAULT   = 3, /* Subterranean Archive Vault */
    MW_ZONE_YARDS   = 4, /* Elevated Seawall & Cargo Yards */
    MW_ZONE_SKYDOCK = 5, /* Sky-Dock Pier & Extraction Apron */
    MW_ZONE_COUNT   = 6
} MwZoneId;

typedef struct MwWorldData {
    uint8_t  zone_of[MW_MAP_SZ];
    uint8_t  is_water[MW_MAP_SZ];
    uint8_t  is_extract[MW_MAP_SZ];
} MwWorldData;

void        mw_world_build(MK_World *w, uint32_t *tile_colors, MwWorldData *wd, uint32_t tide_level);
void        mw_world_update_water(uint32_t *tile_colors, const MwWorldData *wd, uint32_t tide_level);
void        mw_world_setup_lights(MK_World *w, int breach_open, int shard_purged, int steam_active);
const char *mw_zone_name(MwZoneId z);
uint32_t    mw_zone_accent_argb(MwZoneId z);
MwZoneId    mw_world_zone_at(const MwWorldData *wd, int32_t tx, int32_t ty);

#ifdef __cplusplus
}
#endif

#endif /* MASKWARD_WORLD_GEN_H */
