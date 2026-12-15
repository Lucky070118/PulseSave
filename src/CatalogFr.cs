using System;
using System.Collections.Generic;

namespace PulseSave
{
    public class CatalogEntry
    {
        public string Id;
        public string NameFr;
        public string Category;
        public CatalogEntry(string id, string nameFr, string category)
        {
            Id = id;
            NameFr = nameFr;
            Category = category;
        }
        public override string ToString() { return NameFr + "  [" + Id + "]"; }
    }

    public class WeaponCatalogEntry
    {
        public int CharIndex;   // 0=Lightning, 1=Snow, 2=Vanille, 3=Sazh, 4=Hope, 5=Fang
        public int Number;      // 1..24
        public string Id;
        public string NameFr;
        public int Tier;        // 1, 2, or 3
        public int MaxLevel;    // 26, 61, or 100

        public WeaponCatalogEntry(int charIndex, int number, string id, string nameFr)
        {
            CharIndex = charIndex;
            Number = number;
            Id = id;
            NameFr = nameFr;
            if (number >= 17) { Tier = 3; MaxLevel = 100; }
            else if (number % 2 == 0) { Tier = 2; MaxLevel = 61; }
            else { Tier = 1; MaxLevel = 26; }
        }

        public string TierLabel { get { return Tier == 3 ? "Palier 3 ★ Ultime" : ("Palier " + Tier); } }
        public override string ToString() { return NameFr + "  (" + TierLabel + ")"; }
    }

    public static class CatalogFr
    {
        public static readonly WeaponCatalogEntry[][] WeaponsByChar;
        public static readonly Dictionary<string, WeaponCatalogEntry> WeaponById;

        public static readonly CatalogEntry[] BattleItems = new[]
        {
            new CatalogEntry("it_potion",     "Potion",              "Soin"),
            new CatalogEntry("it_phenxtal",   "Queue de Phénix",     "Résurrection"),
            new CatalogEntry("it_powersmoke", "Fortifiant",          "Fumigène"),
            new CatalogEntry("it_barsmoke",   "Égide",               "Fumigène"),
            new CatalogEntry("it_sneaksmoke", "Furtif",              "Fumigène"),
            new CatalogEntry("it_tpsmoke",    "Éther",               "Fumigène"),
            new CatalogEntry("it_libra",      "Acuité",              "Analyse"),
            new CatalogEntry("it_antidote",   "Antidote",            "Altération"),
            new CatalogEntry("it_holywater",  "Eau bénite",          "Altération"),
            new CatalogEntry("it_stinkwater", "Liquide nauséabond",  "Altération"),
            new CatalogEntry("it_tonkati",    "Maillet",             "Altération"),
            new CatalogEntry("it_sedative",   "Analgésique",         "Altération"),
            new CatalogEntry("it_wax",        "Cire",                "Altération"),
            new CatalogEntry("it_elixir",     "Élixir",              "Soin total")
        };

        public static readonly CatalogEntry[] Components = new[]
        {
            // Catalyseurs d'évolution
            new CatalogEntry("material_o009", "Trapézoèdre (Catalyseur Ultime)",     "Catalyseur"),
            new CatalogEntry("material_o008", "Matière noire",                       "Catalyseur"),
            new CatalogEntry("material_o007", "Adamantite",                          "Catalyseur"),
            new CatalogEntry("material_o006", "Scarlatite",                          "Catalyseur"),
            new CatalogEntry("material_o005", "Pierre de Mnar",                      "Catalyseur"),
            new CatalogEntry("material_o004", "Uraninite",                           "Catalyseur"),
            new CatalogEntry("material_o003", "Pérovskite",                          "Catalyseur"),
            new CatalogEntry("material_o002", "Cobaltite",                           "Catalyseur"),
            new CatalogEntry("material_o001", "Rhodochrosite",                       "Catalyseur"),
            new CatalogEntry("material_o000", "Millérite",                           "Catalyseur"),

            // Meilleurs matériaux mécaniques (EXP d'arme énorme)
            new CatalogEntry("material_j045", "Réacteur ultracompact (EXP Max)",     "EXP Mécanique"),
            new CatalogEntry("material_j044", "Accélérateur de particules",          "EXP Mécanique"),
            new CatalogEntry("material_j043", "Conducteur parfait",                  "EXP Mécanique"),
            new CatalogEntry("material_j042", "Supraconducteur",                     "EXP Mécanique"),
            new CatalogEntry("material_j039", "Turbine Tesla",                       "EXP Mécanique"),
            new CatalogEntry("material_j038", "Turboréacteur",                       "EXP Mécanique"),
            new CatalogEntry("material_j033", "Oscillateur à quartz",                "EXP Mécanique"),
            new CatalogEntry("material_j031", "Compresseur",                         "EXP Mécanique"),
            new CatalogEntry("material_j025", "Tube en titane",                      "EXP Mécanique"),
            new CatalogEntry("material_j019", "Blindage Chobham",                    "EXP Mécanique"),
            new CatalogEntry("material_j015", "Circuit numérique",                   "EXP Mécanique"),
            new CatalogEntry("material_j001", "Câble à fibre optique",               "EXP Mécanique"),

            // Meilleurs matériaux organiques (Multiplicateur EXP x3)
            new CatalogEntry("material_m005", "Os robuste (Bonus x3)",               "Organique x3"),
            new CatalogEntry("material_m006", "Os d'outre-monde",                    "Organique x3"),
            new CatalogEntry("material_m007", "Os ancien",                           "Organique x3"),
            new CatalogEntry("material_m001", "Griffe bestiale (Bonus x3)",          "Organique x3"),
            new CatalogEntry("material_m003", "Serre infernale",                     "Organique x3"),
            new CatalogEntry("material_m046", "Gelée vibrante (Bonus x3)",           "Organique x3"),
            new CatalogEntry("material_m048", "Gelée merveilleuse",                  "Organique x3"),
            new CatalogEntry("material_m054", "Fluide énigmatique",                  "Organique x3"),
            new CatalogEntry("material_m056", "Fluide ineffable",                    "Organique x3"),
            new CatalogEntry("material_m061", "Plume de chocobo",                    "Organique x3"),
            new CatalogEntry("material_m062", "Plume de queue de chocobo",           "Organique x3"),
            new CatalogEntry("material_m075", "Graine de fleurs de soleil",          "Organique x3"),

            // Revente Gils
            new CatalogEntry("material_o012", "Lingot de platine (150 000 Gils)",    "Revente"),
            new CatalogEntry("material_o011", "Pépite d'or (60 000 Gils)",           "Revente"),
            new CatalogEntry("material_o010", "Poussière d'or (15 000 Gils)",        "Revente"),
            new CatalogEntry("material_m076", "Parfum (12 500 Gils)",                "Revente"),
            new CatalogEntry("material_j047", "Puce d'incitation (2 500 Gils)",      "Revente"),
            new CatalogEntry("material_j046", "Puce de crédit (500 Gils)",           "Revente"),
            new CatalogEntry("material_j051", "Peluche chocobo",                     "Revente"),
            new CatalogEntry("material_j050", "Figurine Tomberry",                   "Revente"),
            new CatalogEntry("material_j049", "Poupée Mog",                          "Revente"),
            new CatalogEntry("material_j048", "Poupée Pampa",                        "Revente")
        };

        public static readonly string[] UpgradePackComponentIds = new[]
        {
            "material_o009", // Trapézoèdre
            "material_o008", // Matière noire
            "material_o007", // Adamantite
            "material_o006", // Scarlatite
            "material_o004", // Uraninite
            "material_o003", // Pérovskite
            "material_j045", // Réacteur ultracompact
            "material_j044", // Accélérateur de particules
            "material_j042", // Supraconducteur
            "material_m005", // Os robuste (x3)
            "material_m046", // Gelée vibrante (x3)
            "material_o012"  // Lingot de platine
        };

        public static readonly Dictionary<string, string> ItemNameById;
        public static readonly Dictionary<string, string> ComponentNameById;

        static CatalogFr()
        {
            ItemNameById = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (var it in BattleItems) ItemNameById[it.Id] = it.NameFr;

            ComponentNameById = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (var c in Components) ComponentNameById[c.Id] = c.NameFr;

            WeaponsByChar = new WeaponCatalogEntry[6][];
            WeaponById = new Dictionary<string, WeaponCatalogEntry>(StringComparer.OrdinalIgnoreCase);

            // 0: Lightning
            InitCharWeapons(0, "wea_lig", new[]
            {
                "Lame éclair", "Flamberge",
                "Lame axiale", "Enflammeuse",
                "Carabine tranchante", "Carabine rasoir",
                "Sabre vital", "Pacificateur",
                "Glaive", "Chao-lame",
                "Organix", "Apocalypse",
                "Hauteclaire", "Durandal",
                "Cœur de lion", "Arme Ultima",
                "Arme Oméga (Lame éclair)", "Arme Oméga (Lame axiale)",
                "Arme Oméga (Carabine)", "Arme Oméga (Sabre vital)",
                "Arme Oméga (Glaive)", "Arme Oméga (Organix)",
                "Arme Oméga (Hauteclaire)", "Arme Oméga (Cœur de lion)"
            });

            // 1: Snow
            InitCharWeapons(1, "wea_sno", new[]
            {
                "Ours sauvage", "Fierté féroce",
                "Paladin", "Saint ailé",
                "Cœur rebelle", "Emblème du guerrier",
                "Cercle de puissance", "Étendard de combat",
                "Marque féerique", "Brasier d'âme",
                "Cercle sacrificiel", "Indomitus",
                "Soleil couchant", "Soleil de minuit",
                "Ombre", "Solaris",
                "Save the Queen (Ours sauvage)", "Save the Queen (Paladin)",
                "Save the Queen (Cœur rebelle)", "Save the Queen (Puissance)",
                "Save the Queen (Féerique)", "Save the Queen (Sacrificiel)",
                "Save the Queen (Soleil)", "Save the Queen (Ombre)"
            });

            // 2: Vanille
            InitCharWeapons(2, "wea_van", new[]
            {
                "Sceptre lieur", "Sceptre de chasse",
                "Griffe de tigre", "Croc de wyvern",
                "Bâton guérisseur", "Bâton de médecin",
                "Bâton d'aile nacrée", "Bâton d'aile vive",
                "Sceptre d'épines", "Sceptre Orochi",
                "Mistilteinn", "Canne d'Érinye",
                "Baguette Belladone", "Baguette Morbol",
                "Axe céleste", "Abraxas",
                "Nirvana (Sceptre lieur)", "Nirvana (Griffe de tigre)",
                "Nirvana (Guérisseur)", "Nirvana (Aile nacrée)",
                "Nirvana (Épines)", "Nirvana (Mistilteinn)",
                "Nirvana (Belladone)", "Nirvana (Axe céleste)"
            });

            // 3: Sazh
            InitCharWeapons(3, "wea_saz", new[]
            {
                "Véga 42", "Altaïrs",
                "Défenseurs Spica", "Rôdeurs Sirius",
                "Duellistes Deneb", "AMP Canopus",
                "Rigels", "Spéciaux Polaris",
                "Aldébarans", "Sadalmeliks",
                "Pléiades Hi-Power", "Magnums Hyades",
                "Antarès Deluxe", "Fomalhaut Élite",
                "Procyons", "Bételgeuse Custom",
                "Éclipse totale (Véga 42)", "Éclipse totale (Spica)",
                "Éclipse totale (Deneb)", "Éclipse totale (Rigels)",
                "Éclipse totale (Aldébarans)", "Éclipse totale (Pléiades)",
                "Éclipse totale (Antarès)", "Éclipse totale (Procyons)"
            });

            // 4: Hope
            InitCharWeapons(4, "wea_hop", new[]
            {
                "Aile d'air", "Tranche-ciel",
                "Œil de faucon", "Serre d'aigle",
                "Otshirvani", "Urubutsin",
                "Ninurta", "Jatayu",
                "Vidofnir", "Hresvelgr",
                "Simurgh", "Tezcatlipoca",
                "Malphas", "Naberius",
                "Alicanto", "Caladrius",
                "Nue (Aile d'air)", "Nue (Œil de faucon)",
                "Nue (Otshirvani)", "Nue (Ninurta)",
                "Nue (Vidofnir)", "Nue (Simurgh)",
                "Nue (Malphas)", "Nue (Alicanto)"
            });

            // 5: Fang
            InitCharWeapons(5, "wea_fan", new[]
            {
                "Lance à lame", "Glaive-lance",
                "Lance dragon", "Corne de dragon",
                "Pertuisane", "Rhomphaia",
                "Lance chamanique", "Hallebarde hérétique",
                "Punisseur", "Lance ciseaux",
                "Lance de Pandore", "Lance calamité",
                "Bâton dompteur", "Évangile de Vénus",
                "Gae Bolg", "Gungnir",
                "Lance de Kaïn (Lame)", "Lance de Kaïn (Dragon)",
                "Lance de Kaïn (Pertuisane)", "Lance de Kaïn (Chamanique)",
                "Lance de Kaïn (Punisseur)", "Lance de Kaïn (Pandore)",
                "Lance de Kaïn (Dompteur)", "Lance de Kaïn (Gae Bolg)"
            });
        }

        private static void InitCharWeapons(int charIdx, string prefix, string[] names)
        {
            WeaponsByChar[charIdx] = new WeaponCatalogEntry[24];
            for (int i = 0; i < 24; i++)
            {
                int num = i + 1;
                string id = string.Format("{0}_{1:000}", prefix, num);
                var entry = new WeaponCatalogEntry(charIdx, num, id, names[i]);
                WeaponsByChar[charIdx][i] = entry;
                WeaponById[id] = entry;
            }
        }

        public static string GetWeaponDisplayFr(string weaponId)
        {
            WeaponCatalogEntry e;
            if (WeaponById.TryGetValue(weaponId, out e)) return e.NameFr;
            return weaponId;
        }

        public static WeaponCatalogEntry GetEvolvedWeapon(WeaponCatalogEntry cur)
        {
            if (cur == null || cur.Tier >= 3) return cur;
            int nextNum;
            if (cur.Tier == 1) nextNum = cur.Number + 1;
            else nextNum = 17 + ((cur.Number - 2) / 2); // Tier 2 (2,4..16) -> Tier 3 (17..24)
            return WeaponsByChar[cur.CharIndex][nextNum - 1];
        }
    }
}
