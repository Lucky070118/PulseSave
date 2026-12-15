#ifndef PULSESAVE_FILE_H
#define PULSESAVE_FILE_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "save_crypto.h"
#include "catalog_fr.h"

#define PS_CHAR_COUNT      6
#define PS_MAX_ITEMS       50
#define PS_MAX_COMPONENTS  200
#define PS_MAX_EQUIPMENT   512

#define PS_OFF_GIL          0x46B4
#define PS_OFF_CRYSTARIUM   0x472C
#define PS_OFF_PARTY_SLOTS  0x1BE1E
#define PS_OFF_BATTLE_SLOTS 0x1BE36
#define PS_OFF_PARTY_LEADER 0x1BE42
#define PS_OFF_PARTY_SIZE   0x1BE4C
#define PS_OFF_BATTLE_SIZE  0x1BE4D
#define PS_OFF_TP           0x1BE4F
#define PS_OFF_ITEMS        0x37298
#define PS_OFF_COMPONENTS   0x3A634
#define PS_OFF_EQUIPMENT    0x45388
#define PS_CHAR_WEP_REL     0x108

typedef enum {
    PS_FMT_XBOX_SWITCH = 0,
    PS_FMT_PS3_PC      = 1,
    PS_FMT_DECRYPTED   = 2
} PsFormatKind;

typedef struct {
    const char *name;
    size_t base_offset;
    int party_id;
} PsCharDef;

typedef struct {
    uint32_t cp;
    uint32_t hp;
    uint32_t str;
    uint32_t mag;
    int      atb_segments; /* 2..6 */
} PsCharStats;

typedef struct {
    int      char_index;
    int      equip_slot;
    char     weapon_id[17];
    char     display_name[64];
    int      level;
    uint32_t exp;
    int      tier;
    int      max_level;
} PsEquippedWeapon;

typedef struct {
    int      slot_index;
    size_t   offset;
    char     raw_id[17];
    char     display_name[72];
    uint32_t quantity;
} PsInvEntry;

typedef struct {
    char         path[512];
    PsFormatKind format;
    bool         has_header;
    uint8_t      header[PS_HEADER_SIZE];
    uint8_t      payload[PS_PAYLOAD_SIZE];
    char         summary[160];
} PsSaveFile;

extern const PsCharDef PS_CHARS[PS_CHAR_COUNT];

bool ps_save_load(PsSaveFile *sf, const char *path, char *err_buf, size_t err_size);
bool ps_save_write(PsSaveFile *sf, const char *path, bool create_backup, char *err_buf, size_t err_size);

uint32_t ps_get_gil(const PsSaveFile *sf);
void     ps_set_gil(PsSaveFile *sf, uint32_t gil);

int      ps_get_crystarium(const PsSaveFile *sf);
void     ps_set_crystarium(PsSaveFile *sf, int stage);

uint32_t ps_get_tp(const PsSaveFile *sf);
void     ps_set_tp(PsSaveFile *sf, uint32_t tp);

void     ps_get_char_stats(const PsSaveFile *sf, int idx, PsCharStats *out);
void     ps_set_char_stats(PsSaveFile *sf, int idx, const PsCharStats *in);

bool     ps_get_equipped_weapon(const PsSaveFile *sf, int char_idx, PsEquippedWeapon *out);
bool     ps_set_equipped_weapon(PsSaveFile *sf, int char_idx, const char *weapon_id, int level, uint32_t exp);

int      ps_get_party_slot(const PsSaveFile *sf, int slot);
void     ps_set_party_slot(PsSaveFile *sf, int slot, int party_id);
int      ps_get_battle_slot(const PsSaveFile *sf, int slot);
void     ps_set_battle_slot(PsSaveFile *sf, int slot, int party_id);
int      ps_get_party_leader(const PsSaveFile *sf);
void     ps_set_party_leader(PsSaveFile *sf, int party_id);
void     ps_recalc_party_sizes(PsSaveFile *sf);

const char *ps_party_id_name(int party_id);
int         ps_next_party_id(int current_id, int dir);

int      ps_read_inventory(const PsSaveFile *sf, size_t base_off, int max_slots, bool is_items, PsInvEntry *out_arr);
void     ps_write_inv_qty(PsSaveFile *sf, PsInvEntry *entry, uint32_t qty);
bool     ps_add_or_update_inv(PsSaveFile *sf, size_t base_off, int max_slots, const char *raw_id, uint32_t qty);

#endif /* PULSESAVE_FILE_H */
