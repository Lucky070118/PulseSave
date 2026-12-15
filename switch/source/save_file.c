#include "save_file.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const PsCharDef PS_CHARS[PS_CHAR_COUNT] = {
    { "Lightning", 0x27CC1, 13 },
    { "Snow",      0x2A541, 16 },
    { "Vanille",   0x2B2C1, 17 },
    { "Sazh",      0x28A41, 14 },
    { "Hope",      0x261C1, 11 },
    { "Fang",      0x246C1,  9 }
};

static const int PARTY_CYCLE[] = { -1, 13, 16, 17, 14, 11, 9 };
static const int PARTY_CYCLE_COUNT = 7;

static uint32_t read_be32(const uint8_t *buf, size_t off) {
    return ((uint32_t)buf[off] << 24)
         | ((uint32_t)buf[off + 1] << 16)
         | ((uint32_t)buf[off + 2] << 8)
         | (uint32_t)buf[off + 3];
}

static void write_be32(uint8_t *buf, size_t off, uint32_t v) {
    buf[off]     = (uint8_t)((v >> 24) & 0xFF);
    buf[off + 1] = (uint8_t)((v >> 16) & 0xFF);
    buf[off + 2] = (uint8_t)((v >> 8) & 0xFF);
    buf[off + 3] = (uint8_t)(v & 0xFF);
}

static void write_ascii_fixed(uint8_t *buf, size_t off, size_t len, const char *str) {
    memset(buf + off, 0, len);
    if (!str) return;
    size_t n = strlen(str);
    if (n >= len) n = len - 1;
    memcpy(buf + off, str, n);
}

static void parse_header_summary(const uint8_t *hdr, char *out, size_t out_size) {
    size_t pos = 0;
    for (size_t i = 8; i < PS_HEADER_SIZE && hdr[i] != 0 && pos + 4 < out_size; i++) {
        uint8_t c = hdr[i];
        if (c == '\n' || c == '\r') {
            if (pos > 0 && out[pos - 1] != ' ') {
                out[pos++] = ' ';
                out[pos++] = '|';
                out[pos++] = ' ';
            }
        } else if (c >= 32 && c != '`') {
            out[pos++] = (char)c;
        }
    }
    while (pos > 0 && (out[pos - 1] == ' ' || out[pos - 1] == '|')) pos--;
    out[pos] = '\0';
}

bool ps_save_load(PsSaveFile *sf, const char *path, char *err_buf, size_t err_size) {
    memset(sf, 0, sizeof(*sf));
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(err_buf, err_size, "Impossible d'ouvrir le fichier.");
        return false;
    }

    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (sz != PS_FULL_FILE_SIZE && sz != PS_PAYLOAD_SIZE) {
        fclose(f);
        snprintf(err_buf, err_size, "Taille invalide (%ld octets). Attendu : %d ou %d.",
                 sz, PS_FULL_FILE_SIZE, PS_PAYLOAD_SIZE);
        return false;
    }

    uint8_t *raw = (uint8_t *)malloc((size_t)sz);
    if (!raw) {
        fclose(f);
        snprintf(err_buf, err_size, "Mémoire insuffisante.");
        return false;
    }

    size_t nread = fread(raw, 1, (size_t)sz, f);
    fclose(f);
    if (nread != (size_t)sz) {
        free(raw);
        snprintf(err_buf, err_size, "Erreur de lecture du fichier.");
        return false;
    }

    snprintf(sf->path, sizeof(sf->path), "%s", path);

    if (sz == PS_FULL_FILE_SIZE) {
        sf->has_header = true;
        memcpy(sf->header, raw, PS_HEADER_SIZE);
        parse_header_summary(sf->header, sf->summary, sizeof(sf->summary));

        memcpy(sf->payload, raw + PS_HEADER_SIZE, PS_PAYLOAD_SIZE);
        ps_decrypt_in_place(sf->payload, PS_PAYLOAD_SIZE, PS_SEED_XBOX_SWITCH);
        uint32_t exp = 0, act = 0;
        if (ps_verify_checksum(sf->payload, PS_PAYLOAD_SIZE, &exp, &act)) {
            sf->format = PS_FMT_XBOX_SWITCH;
            free(raw);
            return true;
        }

        memcpy(sf->payload, raw + PS_HEADER_SIZE, PS_PAYLOAD_SIZE);
        ps_decrypt_in_place(sf->payload, PS_PAYLOAD_SIZE, PS_SEED_PS3_PC);
        if (ps_verify_checksum(sf->payload, PS_PAYLOAD_SIZE, &exp, &act)) {
            sf->format = PS_FMT_PS3_PC;
            free(raw);
            return true;
        }

        free(raw);
        snprintf(err_buf, err_size, "Échec du déchiffrement ou somme de contrôle invalide.");
        return false;
    } else {
        sf->has_header = false;
        memcpy(sf->payload, raw, PS_PAYLOAD_SIZE);
        free(raw);

        uint32_t exp = 0, act = 0;
        if (!ps_verify_checksum(sf->payload, PS_PAYLOAD_SIZE, &exp, &act)) {
            snprintf(err_buf, err_size, "Somme de contrôle invalide (%08X != %08X).", act, exp);
            return false;
        }
        sf->format = PS_FMT_DECRYPTED;
        snprintf(sf->summary, sizeof(sf->summary), "Sauvegarde déchiffrée brute");
        return true;
    }
}

static bool copy_file_if_missing(const char *src, const char *dst) {
    FILE *check = fopen(dst, "rb");
    if (check) { fclose(check); return true; }
    FILE *in = fopen(src, "rb");
    if (!in) return true;
    FILE *out = fopen(dst, "wb");
    if (!out) { fclose(in); return false; }

    uint8_t buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) { fclose(in); fclose(out); return false; }
    }
    fclose(in);
    fclose(out);
    return true;
}

bool ps_save_write(PsSaveFile *sf, const char *path, bool create_backup, char *err_buf, size_t err_size) {
    if (create_backup) {
        char bak[520];
        snprintf(bak, sizeof(bak), "%s.bak", path);
        if (!copy_file_if_missing(path, bak)) {
            snprintf(err_buf, err_size, "Impossible de créer la sauvegarde .bak.");
            return false;
        }
    }

    uint8_t *work = (uint8_t *)malloc(PS_PAYLOAD_SIZE);
    if (!work) {
        snprintf(err_buf, err_size, "Mémoire insuffisante.");
        return false;
    }
    memcpy(work, sf->payload, PS_PAYLOAD_SIZE);
    ps_update_checksum(work, PS_PAYLOAD_SIZE);

    FILE *f = fopen(path, "wb");
    if (!f) {
        free(work);
        snprintf(err_buf, err_size, "Impossible d'écrire le fichier.");
        return false;
    }

    bool ok = true;
    if (sf->format == PS_FMT_DECRYPTED) {
        if (fwrite(work, 1, PS_PAYLOAD_SIZE, f) != PS_PAYLOAD_SIZE) ok = false;
    } else {
        uint64_t seed = (sf->format == PS_FMT_XBOX_SWITCH) ? PS_SEED_XBOX_SWITCH : PS_SEED_PS3_PC;
        ps_encrypt_in_place(work, PS_PAYLOAD_SIZE, seed);
        if (fwrite(sf->header, 1, PS_HEADER_SIZE, f) != PS_HEADER_SIZE) ok = false;
        if (ok && fwrite(work, 1, PS_PAYLOAD_SIZE, f) != PS_PAYLOAD_SIZE) ok = false;
    }

    fclose(f);
    free(work);

    if (!ok) {
        snprintf(err_buf, err_size, "Erreur lors de l'écriture sur la carte SD.");
        return false;
    }
    return true;
}

uint32_t ps_get_gil(const PsSaveFile *sf) { return read_be32(sf->payload, PS_OFF_GIL); }
void ps_set_gil(PsSaveFile *sf, uint32_t gil) { write_be32(sf->payload, PS_OFF_GIL, gil > 999999999U ? 999999999U : gil); }

int ps_get_crystarium(const PsSaveFile *sf) {
    int v = (int)read_be32(sf->payload, PS_OFF_CRYSTARIUM);
    return (v < 1) ? 1 : ((v > 10) ? 10 : v);
}
void ps_set_crystarium(PsSaveFile *sf, int stage) {
    if (stage < 1) stage = 1;
    if (stage > 10) stage = 10;
    write_be32(sf->payload, PS_OFF_CRYSTARIUM, (uint32_t)stage);
}

uint32_t ps_get_tp(const PsSaveFile *sf) {
    uint32_t v = read_be32(sf->payload, PS_OFF_TP);
    return (v > 5000U) ? 5000U : v;
}
void ps_set_tp(PsSaveFile *sf, uint32_t tp) { write_be32(sf->payload, PS_OFF_TP, tp > 5000U ? 5000U : tp); }

void ps_get_char_stats(const PsSaveFile *sf, int idx, PsCharStats *out) {
    size_t b = PS_CHARS[idx].base_offset;
    out->cp = read_be32(sf->payload, b + 0x00);
    out->hp = read_be32(sf->payload, b + 0x0C);
    int atb = (int)(read_be32(sf->payload, b + 0x14) / 10U);
    out->atb_segments = (atb < 2) ? 2 : ((atb > 6) ? 6 : atb);
    out->str = read_be32(sf->payload, b + 0x1C);
    out->mag = read_be32(sf->payload, b + 0x20);
}

void ps_set_char_stats(PsSaveFile *sf, int idx, const PsCharStats *in) {
    size_t b = PS_CHARS[idx].base_offset;
    uint32_t cp  = (in->cp > 999999999U) ? 999999999U : in->cp;
    uint32_t hp  = (in->hp < 1U) ? 1U : ((in->hp > 999999U) ? 999999U : in->hp);
    uint32_t str = (in->str < 1U) ? 1U : ((in->str > 99999U) ? 99999U : in->str);
    uint32_t mag = (in->mag < 1U) ? 1U : ((in->mag > 99999U) ? 99999U : in->mag);
    int atb = (in->atb_segments < 2) ? 2 : ((in->atb_segments > 6) ? 6 : in->atb_segments);

    write_be32(sf->payload, b + 0x00, cp);
    write_be32(sf->payload, b + 0x0C, hp);
    write_be32(sf->payload, b + 0x14, (uint32_t)(atb * 10));
    write_be32(sf->payload, b + 0x1C, str);
    write_be32(sf->payload, b + 0x20, mag);
}

bool ps_get_equipped_weapon(const PsSaveFile *sf, int char_idx, PsEquippedWeapon *out) {
    memset(out, 0, sizeof(*out));
    out->char_index = char_idx;
    int slot = (int)read_be32(sf->payload, PS_CHARS[char_idx].base_offset + PS_CHAR_WEP_REL);
    if (slot < 0 || slot >= PS_MAX_EQUIPMENT) return false;

    size_t eo = PS_OFF_EQUIPMENT + (size_t)slot * 28;
    out->equip_slot = slot;
    memcpy(out->weapon_id, sf->payload + eo, 16);
    out->weapon_id[16] = '\0';
    out->level = sf->payload[eo + 17];
    if (out->level < 1) out->level = 1;
    out->exp = read_be32(sf->payload, eo + 20);

    const PsWeaponDef *def = ps_find_weapon_by_id(out->weapon_id);
    if (def) {
        snprintf(out->display_name, sizeof(out->display_name), "%s", def->name_fr);
        out->tier = def->tier;
        out->max_level = def->max_level;
    } else {
        snprintf(out->display_name, sizeof(out->display_name), "%s", out->weapon_id);
        out->tier = 1;
        out->max_level = 100;
    }
    return true;
}

static int find_empty_equip_slot(const PsSaveFile *sf) {
    for (int i = 0; i < PS_MAX_EQUIPMENT; i++) {
        size_t eo = PS_OFF_EQUIPMENT + (size_t)i * 28;
        if (sf->payload[eo] == 0) return i;
    }
    return -1;
}

bool ps_set_equipped_weapon(PsSaveFile *sf, int char_idx, const char *weapon_id, int level, uint32_t exp) {
    int slot = (int)read_be32(sf->payload, PS_CHARS[char_idx].base_offset + PS_CHAR_WEP_REL);
    if (slot < 0 || slot >= PS_MAX_EQUIPMENT) {
        slot = find_empty_equip_slot(sf);
        if (slot < 0) return false;
        write_be32(sf->payload, PS_CHARS[char_idx].base_offset + PS_CHAR_WEP_REL, (uint32_t)slot);
    }

    if (level < 1) level = 1;
    if (level > 100) level = 100;
    if (exp > 9999999U) exp = 9999999U;

    size_t eo = PS_OFF_EQUIPMENT + (size_t)slot * 28;
    write_ascii_fixed(sf->payload, eo, 16, weapon_id);
    sf->payload[eo + 16] = 1;
    sf->payload[eo + 17] = (uint8_t)level;
    sf->payload[eo + 18] = 0;
    sf->payload[eo + 19] = 0;
    write_be32(sf->payload, eo + 20, exp);
    write_be32(sf->payload, eo + 24, 0U);
    return true;
}

int ps_get_party_slot(const PsSaveFile *sf, int slot) {
    uint32_t v = read_be32(sf->payload, PS_OFF_PARTY_SLOTS + (size_t)slot * 4);
    return (v == 0xFFFFFFFFU) ? -1 : (int)v;
}
void ps_set_party_slot(PsSaveFile *sf, int slot, int party_id) {
    write_be32(sf->payload, PS_OFF_PARTY_SLOTS + (size_t)slot * 4, (party_id < 0) ? 0xFFFFFFFFU : (uint32_t)party_id);
}
int ps_get_battle_slot(const PsSaveFile *sf, int slot) {
    uint32_t v = read_be32(sf->payload, PS_OFF_BATTLE_SLOTS + (size_t)slot * 4);
    return (v == 0xFFFFFFFFU) ? -1 : (int)v;
}
void ps_set_battle_slot(PsSaveFile *sf, int slot, int party_id) {
    write_be32(sf->payload, PS_OFF_BATTLE_SLOTS + (size_t)slot * 4, (party_id < 0) ? 0xFFFFFFFFU : (uint32_t)party_id);
}
int ps_get_party_leader(const PsSaveFile *sf) {
    uint32_t v = read_be32(sf->payload, PS_OFF_PARTY_LEADER);
    return (v == 0xFFFFFFFFU) ? -1 : (int)v;
}
void ps_set_party_leader(PsSaveFile *sf, int party_id) {
    write_be32(sf->payload, PS_OFF_PARTY_LEADER, (party_id < 0) ? 0xFFFFFFFFU : (uint32_t)party_id);
}
void ps_recalc_party_sizes(PsSaveFile *sf) {
    uint8_t pcount = 0, bcount = 0;
    for (int i = 0; i < 6; i++) if (ps_get_party_slot(sf, i) >= 0) pcount++;
    for (int i = 0; i < 3; i++) if (ps_get_battle_slot(sf, i) >= 0) bcount++;
    sf->payload[PS_OFF_PARTY_SIZE] = pcount;
    sf->payload[PS_OFF_BATTLE_SIZE] = bcount;
}

const char *ps_party_id_name(int party_id) {
    switch (party_id) {
        case 13: return "Lightning";
        case 16: return "Snow";
        case 17: return "Vanille";
        case 14: return "Sazh";
        case 11: return "Hope";
        case  9: return "Fang";
        default: return "— Vide —";
    }
}

int ps_next_party_id(int current_id, int dir) {
    int idx = 0;
    for (int i = 0; i < PARTY_CYCLE_COUNT; i++) {
        if (PARTY_CYCLE[i] == current_id) { idx = i; break; }
    }
    return PARTY_CYCLE[(idx + dir + PARTY_CYCLE_COUNT) % PARTY_CYCLE_COUNT];
}

int ps_read_inventory(const PsSaveFile *sf, size_t base_off, int max_slots, bool is_items, PsInvEntry *out_arr) {
    int count = 0;
    for (int i = 0; i < max_slots; i++) {
        size_t off = base_off + (size_t)i * 20;
        if (sf->payload[off] == 0) continue;

        PsInvEntry *e = &out_arr[count];
        e->slot_index = i;
        e->offset = off;
        memcpy(e->raw_id, sf->payload + off, 16);
        e->raw_id[16] = '\0';
        e->quantity = read_be32(sf->payload, off + 16);

        const char *mapped = is_items ? ps_find_item_name_fr(e->raw_id) : ps_find_comp_name_fr(e->raw_id);
        if (mapped) snprintf(e->display_name, sizeof(e->display_name), "%s", mapped);
        else        snprintf(e->display_name, sizeof(e->display_name), "%s", e->raw_id);
        count++;
    }
    return count;
}

void ps_write_inv_qty(PsSaveFile *sf, PsInvEntry *entry, uint32_t qty) {
    if (qty < 1U) qty = 1U;
    if (qty > 99U) qty = 99U;
    write_be32(sf->payload, entry->offset + 16, qty);
    entry->quantity = qty;
}

bool ps_add_or_update_inv(PsSaveFile *sf, size_t base_off, int max_slots, const char *raw_id, uint32_t qty) {
    if (qty < 1U) qty = 1U;
    if (qty > 99U) qty = 99U;

    int first_empty = -1;
    for (int i = 0; i < max_slots; i++) {
        size_t off = base_off + (size_t)i * 20;
        if (sf->payload[off] == 0) {
            if (first_empty < 0) first_empty = i;
            continue;
        }
        char existing[17];
        memcpy(existing, sf->payload + off, 16);
        existing[16] = '\0';
        if (strcmp(existing, raw_id) == 0) {
            write_be32(sf->payload, off + 16, qty);
            return true;
        }
    }

    if (first_empty < 0) return false;
    size_t target = base_off + (size_t)first_empty * 20;
    write_ascii_fixed(sf->payload, target, 16, raw_id);
    write_be32(sf->payload, target + 16, qty);
    return true;
}
