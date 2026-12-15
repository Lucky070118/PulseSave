#ifndef PULSESAVE_CATALOG_FR_H
#define PULSESAVE_CATALOG_FR_H

#include <stddef.h>

typedef struct {
    const char *id;
    const char *name_fr;
    const char *category;
} PsCatalogItem;

typedef struct {
    int         char_index;
    int         number;     /* 1..24 */
    const char *id;
    const char *name_fr;
    int         tier;       /* 1, 2, or 3 */
    int         max_level;  /* 26, 61, or 100 */
} PsWeaponDef;

#define PS_WEAPONS_PER_CHAR 24

extern const PsCatalogItem PS_BATTLE_ITEMS[];
extern const int           PS_BATTLE_ITEMS_COUNT;

extern const PsCatalogItem PS_COMPONENTS_CATALOG[];
extern const int           PS_COMPONENTS_CATALOG_COUNT;

extern const char         *PS_UPGRADE_PACK_IDS[];
extern const int           PS_UPGRADE_PACK_COUNT;

const PsWeaponDef *ps_get_char_weapons(int char_index);
const PsWeaponDef *ps_find_weapon_by_id(const char *weapon_id);
const PsWeaponDef *ps_evolve_weapon_def(const PsWeaponDef *cur);
const char        *ps_find_item_name_fr(const char *item_id);
const char        *ps_find_comp_name_fr(const char *comp_id);

#endif /* PULSESAVE_CATALOG_FR_H */
