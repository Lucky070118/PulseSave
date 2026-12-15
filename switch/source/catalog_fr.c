#include "catalog_fr.h"
#include <string.h>

const PsCatalogItem PS_BATTLE_ITEMS[] = {
    { "it_potion",     "Potion",             "Soin" },
    { "it_phenxtal",   "Queue de Phénix",    "Résurrection" },
    { "it_powersmoke", "Fortifiant",         "Fumigène" },
    { "it_barsmoke",   "Égide",              "Fumigène" },
    { "it_sneaksmoke", "Furtif",             "Fumigène" },
    { "it_tpsmoke",    "Éther",              "Fumigène" },
    { "it_libra",      "Acuité",             "Analyse" },
    { "it_antidote",   "Antidote",           "Altération" },
    { "it_holywater",  "Eau bénite",         "Altération" },
    { "it_stinkwater", "Liquide nauséabond", "Altération" },
    { "it_tonkati",    "Maillet",            "Altération" },
    { "it_sedative",   "Analgésique",        "Altération" },
    { "it_wax",        "Cire",               "Altération" },
    { "it_elixir",     "Élixir",             "Soin total" }
};
const int PS_BATTLE_ITEMS_COUNT = (int)(sizeof(PS_BATTLE_ITEMS) / sizeof(PS_BATTLE_ITEMS[0]));

const PsCatalogItem PS_COMPONENTS_CATALOG[] = {
    /* Catalyseurs */
    { "material_o009", "Trapézoèdre (Catalyseur Ultime)", "Catalyseur" },
    { "material_o008", "Matière noire",                   "Catalyseur" },
    { "material_o007", "Adamantite",                      "Catalyseur" },
    { "material_o006", "Scarlatite",                      "Catalyseur" },
    { "material_o005", "Pierre de Mnar",                  "Catalyseur" },
    { "material_o004", "Uraninite",                       "Catalyseur" },
    { "material_o003", "Pérovskite",                      "Catalyseur" },
    { "material_o002", "Cobaltite",                       "Catalyseur" },
    { "material_o001", "Rhodochrosite",                   "Catalyseur" },
    { "material_o000", "Millérite",                       "Catalyseur" },
    /* EXP Mécanique */
    { "material_j045", "Réacteur ultracompact (EXP Max)", "EXP Mécanique" },
    { "material_j044", "Accélérateur de particules",      "EXP Mécanique" },
    { "material_j043", "Conducteur parfait",              "EXP Mécanique" },
    { "material_j042", "Supraconducteur",                 "EXP Mécanique" },
    { "material_j039", "Turbine Tesla",                   "EXP Mécanique" },
    { "material_j038", "Turboréacteur",                   "EXP Mécanique" },
    { "material_j033", "Oscillateur à quartz",            "EXP Mécanique" },
    { "material_j031", "Compresseur",                     "EXP Mécanique" },
    { "material_j025", "Tube en titane",                  "EXP Mécanique" },
    { "material_j019", "Blindage Chobham",                "EXP Mécanique" },
    /* Organique x3 */
    { "material_m005", "Os robuste (Bonus x3)",           "Organique x3" },
    { "material_m006", "Os d'outre-monde",                "Organique x3" },
    { "material_m001", "Griffe bestiale (Bonus x3)",      "Organique x3" },
    { "material_m046", "Gelée vibrante (Bonus x3)",       "Organique x3" },
    { "material_m048", "Gelée merveilleuse",              "Organique x3" },
    { "material_m054", "Fluide énigmatique",              "Organique x3" },
    { "material_m061", "Plume de chocobo",                "Organique x3" },
    { "material_m062", "Plume de queue de chocobo",       "Organique x3" },
    /* Revente */
    { "material_o012", "Lingot de platine (150 000 G)",   "Revente" },
    { "material_o011", "Pépite d'or (60 000 G)",          "Revente" },
    { "material_o010", "Poussière d'or (15 000 G)",       "Revente" },
    { "material_m076", "Parfum (12 500 G)",               "Revente" },
    { "material_j047", "Puce d'incitation (2 500 G)",     "Revente" },
    { "material_j046", "Puce de crédit (500 G)",          "Revente" }
};
const int PS_COMPONENTS_CATALOG_COUNT = (int)(sizeof(PS_COMPONENTS_CATALOG) / sizeof(PS_COMPONENTS_CATALOG[0]));

const char *PS_UPGRADE_PACK_IDS[] = {
    "material_o009", "material_o008", "material_o007", "material_o006",
    "material_o004", "material_o003", "material_j045", "material_j044",
    "material_j042", "material_m005", "material_m046", "material_o012"
};
const int PS_UPGRADE_PACK_COUNT = (int)(sizeof(PS_UPGRADE_PACK_IDS) / sizeof(PS_UPGRADE_PACK_IDS[0]));

#define W1(c, n, id, name) { c, n, id, name, 1, 26 }
#define W2(c, n, id, name) { c, n, id, name, 2, 61 }
#define W3(c, n, id, name) { c, n, id, name, 3, 100 }

static const PsWeaponDef WEAPONS_ALL[6][PS_WEAPONS_PER_CHAR] = {
    /* 0: Lightning */
    {
        W1(0, 1, "wea_lig_001", "Lame éclair"),         W2(0, 2, "wea_lig_002", "Flamberge"),
        W1(0, 3, "wea_lig_003", "Lame axiale"),         W2(0, 4, "wea_lig_004", "Enflammeuse"),
        W1(0, 5, "wea_lig_005", "Carabine tranchante"), W2(0, 6, "wea_lig_006", "Carabine rasoir"),
        W1(0, 7, "wea_lig_007", "Sabre vital"),         W2(0, 8, "wea_lig_008", "Pacificateur"),
        W1(0, 9, "wea_lig_009", "Glaive"),              W2(0,10, "wea_lig_010", "Chao-lame"),
        W1(0,11, "wea_lig_011", "Organix"),             W2(0,12, "wea_lig_012", "Apocalypse"),
        W1(0,13, "wea_lig_013", "Hauteclaire"),         W2(0,14, "wea_lig_014", "Durandal"),
        W1(0,15, "wea_lig_015", "Cœur de lion"),        W2(0,16, "wea_lig_016", "Arme Ultima"),
        W3(0,17, "wea_lig_017", "Arme Oméga (Éclair)"), W3(0,18, "wea_lig_018", "Arme Oméga (Axiale)"),
        W3(0,19, "wea_lig_019", "Arme Oméga (Carab.)"), W3(0,20, "wea_lig_020", "Arme Oméga (Vital)"),
        W3(0,21, "wea_lig_021", "Arme Oméga (Glaive)"), W3(0,22, "wea_lig_022", "Arme Oméga (Organix)"),
        W3(0,23, "wea_lig_023", "Arme Oméga (Haute.)"), W3(0,24, "wea_lig_024", "Arme Oméga (Lion)")
    },
    /* 1: Snow */
    {
        W1(1, 1, "wea_sno_001", "Ours sauvage"),         W2(1, 2, "wea_sno_002", "Fierté féroce"),
        W1(1, 3, "wea_sno_003", "Paladin"),              W2(1, 4, "wea_sno_004", "Saint ailé"),
        W1(1, 5, "wea_sno_005", "Cœur rebelle"),         W2(1, 6, "wea_sno_006", "Emblème guerrier"),
        W1(1, 7, "wea_sno_007", "Cercle puissance"),     W2(1, 8, "wea_sno_008", "Étendard combat"),
        W1(1, 9, "wea_sno_009", "Marque féerique"),      W2(1,10, "wea_sno_010", "Brasier d'âme"),
        W1(1,11, "wea_sno_011", "Cercle sacrificiel"),   W2(1,12, "wea_sno_012", "Indomitus"),
        W1(1,13, "wea_sno_013", "Soleil couchant"),      W2(1,14, "wea_sno_014", "Soleil minuit"),
        W1(1,15, "wea_sno_015", "Ombre"),                W2(1,16, "wea_sno_016", "Solaris"),
        W3(1,17, "wea_sno_017", "Save the Queen (Ours)"),W3(1,18, "wea_sno_018", "Save the Queen (Pal.)"),
        W3(1,19, "wea_sno_019", "Save the Queen (Reb.)"),W3(1,20, "wea_sno_020", "Save the Queen (Pui.)"),
        W3(1,21, "wea_sno_021", "Save the Queen (Fée.)"),W3(1,22, "wea_sno_022", "Save the Queen (Sac.)"),
        W3(1,23, "wea_sno_023", "Save the Queen (Sol.)"),W3(1,24, "wea_sno_024", "Save the Queen (Omb.)")
    },
    /* 2: Vanille */
    {
        W1(2, 1, "wea_van_001", "Sceptre lieur"),       W2(2, 2, "wea_van_002", "Sceptre chasse"),
        W1(2, 3, "wea_van_003", "Griffe de tigre"),     W2(2, 4, "wea_van_004", "Croc de wyvern"),
        W1(2, 5, "wea_van_005", "Bâton guérisseur"),    W2(2, 6, "wea_van_006", "Bâton médecin"),
        W1(2, 7, "wea_van_007", "Aile nacrée"),         W2(2, 8, "wea_van_008", "Aile vive"),
        W1(2, 9, "wea_van_009", "Sceptre d'épines"),    W2(2,10, "wea_van_010", "Sceptre Orochi"),
        W1(2,11, "wea_van_011", "Mistilteinn"),         W2(2,12, "wea_van_012", "Canne d'Érinye"),
        W1(2,13, "wea_van_013", "Baguette Belladone"),  W2(2,14, "wea_van_014", "Baguette Morbol"),
        W1(2,15, "wea_van_015", "Axe céleste"),         W2(2,16, "wea_van_016", "Abraxas"),
        W3(2,17, "wea_van_017", "Nirvana (Lieur)"),     W3(2,18, "wea_van_018", "Nirvana (Tigre)"),
        W3(2,19, "wea_van_019", "Nirvana (Guéris.)"),   W3(2,20, "wea_van_020", "Nirvana (Nacrée)"),
        W3(2,21, "wea_van_021", "Nirvana (Épines)"),    W3(2,22, "wea_van_022", "Nirvana (Mistil.)"),
        W3(2,23, "wea_van_023", "Nirvana (Bellad.)"),   W3(2,24, "wea_van_024", "Nirvana (Céleste)")
    },
    /* 3: Sazh */
    {
        W1(3, 1, "wea_saz_001", "Véga 42"),             W2(3, 2, "wea_saz_002", "Altaïrs"),
        W1(3, 3, "wea_saz_003", "Défenseurs Spica"),    W2(3, 4, "wea_saz_004", "Rôdeurs Sirius"),
        W1(3, 5, "wea_saz_005", "Duellistes Deneb"),    W2(3, 6, "wea_saz_006", "AMP Canopus"),
        W1(3, 7, "wea_saz_007", "Rigels"),              W2(3, 8, "wea_saz_008", "Spéciaux Polaris"),
        W1(3, 9, "wea_saz_009", "Aldébarans"),          W2(3,10, "wea_saz_010", "Sadalmeliks"),
        W1(3,11, "wea_saz_011", "Pléiades Hi-Power"),   W2(3,12, "wea_saz_012", "Magnums Hyades"),
        W1(3,13, "wea_saz_013", "Antarès Deluxe"),      W2(3,14, "wea_saz_014", "Fomalhaut Élite"),
        W1(3,15, "wea_saz_015", "Procyons"),            W2(3,16, "wea_saz_016", "Bételgeuse Custom"),
        W3(3,17, "wea_saz_017", "Éclipse totale (Vég)"),W3(3,18, "wea_saz_018", "Éclipse totale (Spi)"),
        W3(3,19, "wea_saz_019", "Éclipse totale (Den)"),W3(3,20, "wea_saz_020", "Éclipse totale (Rig)"),
        W3(3,21, "wea_saz_021", "Éclipse totale (Ald)"),W3(3,22, "wea_saz_022", "Éclipse totale (Plé)"),
        W3(3,23, "wea_saz_023", "Éclipse totale (Ant)"),W3(3,24, "wea_saz_024", "Éclipse totale (Pro)")
    },
    /* 4: Hope */
    {
        W1(4, 1, "wea_hop_001", "Aile d'air"),          W2(4, 2, "wea_hop_002", "Tranche-ciel"),
        W1(4, 3, "wea_hop_003", "Œil de faucon"),       W2(4, 4, "wea_hop_004", "Serre d'aigle"),
        W1(4, 5, "wea_hop_005", "Otshirvani"),          W2(4, 6, "wea_hop_006", "Urubutsin"),
        W1(4, 7, "wea_hop_007", "Ninurta"),             W2(4, 8, "wea_hop_008", "Jatayu"),
        W1(4, 9, "wea_hop_009", "Vidofnir"),            W2(4,10, "wea_hop_010", "Hresvelgr"),
        W1(4,11, "wea_hop_011", "Simurgh"),             W2(4,12, "wea_hop_012", "Tezcatlipoca"),
        W1(4,13, "wea_hop_013", "Malphas"),             W2(4,14, "wea_hop_014", "Naberius"),
        W1(4,15, "wea_hop_015", "Alicanto"),            W2(4,16, "wea_hop_016", "Caladrius"),
        W3(4,17, "wea_hop_017", "Nue (Aile d'air)"),    W3(4,18, "wea_hop_018", "Nue (Faucon)"),
        W3(4,19, "wea_hop_019", "Nue (Otshirvani)"),    W3(4,20, "wea_hop_020", "Nue (Ninurta)"),
        W3(4,21, "wea_hop_021", "Nue (Vidofnir)"),      W3(4,22, "wea_hop_022", "Nue (Simurgh)"),
        W3(4,23, "wea_hop_023", "Nue (Malphas)"),       W3(4,24, "wea_hop_024", "Nue (Alicanto)")
    },
    /* 5: Fang */
    {
        W1(5, 1, "wea_fan_001", "Lance à lame"),        W2(5, 2, "wea_fan_002", "Glaive-lance"),
        W1(5, 3, "wea_fan_003", "Lance dragon"),        W2(5, 4, "wea_fan_004", "Corne de dragon"),
        W1(5, 5, "wea_fan_005", "Pertuisane"),          W2(5, 6, "wea_fan_006", "Rhomphaia"),
        W1(5, 7, "wea_fan_007", "Lance chamanique"),    W2(5, 8, "wea_fan_008", "Hallebarde hérét."),
        W1(5, 9, "wea_fan_009", "Punisseur"),           W2(5,10, "wea_fan_010", "Lance ciseaux"),
        W1(5,11, "wea_fan_011", "Lance de Pandore"),    W2(5,12, "wea_fan_012", "Lance calamité"),
        W1(5,13, "wea_fan_013", "Bâton dompteur"),      W2(5,14, "wea_fan_014", "Évangile Vénus"),
        W1(5,15, "wea_fan_015", "Gae Bolg"),            W2(5,16, "wea_fan_016", "Gungnir"),
        W3(5,17, "wea_fan_017", "Lance de Kaïn (Lame)"),W3(5,18, "wea_fan_018", "Lance de Kaïn (Drag)"),
        W3(5,19, "wea_fan_019", "Lance de Kaïn (Pert)"),W3(5,20, "wea_fan_020", "Lance de Kaïn (Cham)"),
        W3(5,21, "wea_fan_021", "Lance de Kaïn (Puni)"),W3(5,22, "wea_fan_022", "Lance de Kaïn (Pand)"),
        W3(5,23, "wea_fan_023", "Lance de Kaïn (Domp)"),W3(5,24, "wea_fan_024", "Lance de Kaïn (Gae)")
    }
};

const PsWeaponDef *ps_get_char_weapons(int char_index) {
    if (char_index < 0 || char_index >= 6) return WEAPONS_ALL[0];
    return WEAPONS_ALL[char_index];
}

const PsWeaponDef *ps_find_weapon_by_id(const char *weapon_id) {
    if (!weapon_id) return NULL;
    for (int c = 0; c < 6; c++) {
        for (int i = 0; i < PS_WEAPONS_PER_CHAR; i++) {
            if (strcmp(WEAPONS_ALL[c][i].id, weapon_id) == 0)
                return &WEAPONS_ALL[c][i];
        }
    }
    return NULL;
}

const PsWeaponDef *ps_evolve_weapon_def(const PsWeaponDef *cur) {
    if (!cur || cur->tier >= 3) return cur;
    int next_num = (cur->tier == 1) ? (cur->number + 1) : (17 + (cur->number - 2) / 2);
    return &WEAPONS_ALL[cur->char_index][next_num - 1];
}

const char *ps_find_item_name_fr(const char *item_id) {
    for (int i = 0; i < PS_BATTLE_ITEMS_COUNT; i++) {
        if (strcmp(PS_BATTLE_ITEMS[i].id, item_id) == 0)
            return PS_BATTLE_ITEMS[i].name_fr;
    }
    return NULL;
}

const char *ps_find_comp_name_fr(const char *comp_id) {
    for (int i = 0; i < PS_COMPONENTS_CATALOG_COUNT; i++) {
        if (strcmp(PS_COMPONENTS_CATALOG[i].id, comp_id) == 0)
            return PS_COMPONENTS_CATALOG[i].name_fr;
    }
    return NULL;
}
