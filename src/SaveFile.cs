using System;
using System.Collections.Generic;
using System.IO;
using System.Text;

namespace PulseSave
{
    public enum SaveFormatKind
    {
        EncryptedXboxSwitch,
        EncryptedPs3Pc,
        DecryptedRaw
    }

    public class CharacterDef
    {
        public string Name;
        public int BaseOffset;
        public byte PartyId;

        public CharacterDef(string name, int baseOffset, byte partyId)
        {
            Name = name;
            BaseOffset = baseOffset;
            PartyId = partyId;
        }
    }

    public class CharacterStats
    {
        public string Name;
        public uint Cp;
        public uint Hp;
        public uint Str;
        public uint Mag;
        public int AtbSegments;
    }

    public class InventoryEntry
    {
        public int SlotIndex;
        public int Offset;
        public string RawId;
        public string DisplayName;
        public uint Quantity;
    }

    public class EquippedWeaponInfo
    {
        public int CharIndex;
        public int EquipSlotIndex;
        public string WeaponId;
        public string DisplayName;
        public int Level;
        public uint Exp;
        public int Tier;
        public int MaxLevel;
    }

    public class SaveFile
    {
        // Verified decrypted payload offsets (Big-Endian)
        public const int OffsetGil = 0x46B4;
        public const int OffsetCrystarium = 0x472C;      // uint32 BE (1..10)
        public const int OffsetPartySlots = 0x1BE1E;     // 6 x uint32 BE
        public const int OffsetBattleSlots = 0x1BE36;    // 3 x uint32 BE
        public const int OffsetPartyLeader = 0x1BE42;    // uint32 BE
        public const int OffsetPartySize = 0x1BE4C;      // byte
        public const int OffsetBattleSize = 0x1BE4D;     // byte
        public const int OffsetTp = 0x1BE4F;             // uint32 BE (0..5000)
        public const int OffsetItems = 0x37298;          // 50 slots x 20 bytes
        public const int OffsetComponents = 0x3A634;     // 200 slots x 20 bytes
        public const int OffsetEquipment = 0x45388;      // 512 slots x 28 bytes
        public const int CharEquipWeaponRelOffset = 0x108;

        public const int MaxItemSlots = 50;
        public const int MaxComponentSlots = 200;
        public const int MaxEquipmentSlots = 512;

        public static readonly CharacterDef[] Characters = new[]
        {
            new CharacterDef("Lightning", 0x27CC1, 13),
            new CharacterDef("Snow",      0x2A541, 16),
            new CharacterDef("Vanille",   0x2B2C1, 17),
            new CharacterDef("Sazh",      0x28A41, 14),
            new CharacterDef("Hope",      0x261C1, 11),
            new CharacterDef("Fang",      0x246C1, 9)
        };

        public string FilePath { get; private set; }
        public SaveFormatKind FormatKind { get; private set; }
        public byte[] Header { get; private set; }
        public byte[] Payload { get; private set; }
        public string HeaderSummary { get; private set; }

        public static SaveFile Load(string path)
        {
            byte[] raw = File.ReadAllBytes(path);
            var sf = new SaveFile { FilePath = path };

            if (raw.Length == SaveCrypto.FullFileSize)
            {
                sf.Header = new byte[SaveCrypto.HeaderSize];
                Array.Copy(raw, 0, sf.Header, 0, SaveCrypto.HeaderSize);
                sf.HeaderSummary = ParseHeaderSummary(sf.Header);

                byte[] encrypted = new byte[SaveCrypto.PayloadSize];
                Array.Copy(raw, SaveCrypto.HeaderSize, encrypted, 0, SaveCrypto.PayloadSize);

                byte[] attempt1 = (byte[])encrypted.Clone();
                SaveCrypto.DecryptInPlace(attempt1, SaveCrypto.SeedXboxSwitch);
                uint exp, act;
                if (SaveCrypto.VerifyChecksum(attempt1, out exp, out act))
                {
                    sf.Payload = attempt1;
                    sf.FormatKind = SaveFormatKind.EncryptedXboxSwitch;
                    return sf;
                }

                byte[] attempt2 = (byte[])encrypted.Clone();
                SaveCrypto.DecryptInPlace(attempt2, SaveCrypto.SeedPs3Pc);
                if (SaveCrypto.VerifyChecksum(attempt2, out exp, out act))
                {
                    sf.Payload = attempt2;
                    sf.FormatKind = SaveFormatKind.EncryptedPs3Pc;
                    return sf;
                }

                throw new InvalidDataException("Impossible de déchiffrer la sauvegarde ou somme de contrôle invalide.");
            }
            else if (raw.Length == SaveCrypto.PayloadSize)
            {
                uint exp, act;
                if (!SaveCrypto.VerifyChecksum(raw, out exp, out act))
                    throw new InvalidDataException(string.Format("Somme de contrôle invalide (attendu {0:X8}, obtenu {1:X8}).", exp, act));

                sf.Header = null;
                sf.Payload = (byte[])raw.Clone();
                sf.FormatKind = SaveFormatKind.DecryptedRaw;
                sf.HeaderSummary = Path.GetFileName(path) + " (déchiffré brut)";
                return sf;
            }
            else
            {
                throw new InvalidDataException(string.Format(
                    "Taille de fichier non prise en charge : {0} octets.\nTailles attendues : {1} octets (ff13-##.dat) ou {2} octets (déchiffré).",
                    raw.Length, SaveCrypto.FullFileSize, SaveCrypto.PayloadSize));
            }
        }

        public void Save(string outputPath, bool createBackup)
        {
            if (createBackup && File.Exists(outputPath))
            {
                string bakPath = outputPath + ".bak";
                if (!File.Exists(bakPath)) File.Copy(outputPath, bakPath, false);
            }

            byte[] outPayload = (byte[])Payload.Clone();
            SaveCrypto.UpdateChecksum(outPayload);

            if (FormatKind == SaveFormatKind.DecryptedRaw)
            {
                File.WriteAllBytes(outputPath, outPayload);
            }
            else
            {
                ulong seed = (FormatKind == SaveFormatKind.EncryptedXboxSwitch)
                    ? SaveCrypto.SeedXboxSwitch
                    : SaveCrypto.SeedPs3Pc;

                SaveCrypto.EncryptInPlace(outPayload, seed);

                byte[] full = new byte[SaveCrypto.FullFileSize];
                Array.Copy(Header, 0, full, 0, SaveCrypto.HeaderSize);
                Array.Copy(outPayload, 0, full, SaveCrypto.HeaderSize, SaveCrypto.PayloadSize);
                File.WriteAllBytes(outputPath, full);
            }

            FilePath = outputPath;
        }

        private static string ParseHeaderSummary(byte[] header)
        {
            int end = 8;
            while (end < header.Length && header[end] != 0) end++;
            if (end <= 8) return "";

            string text = Encoding.UTF8.GetString(header, 8, end - 8);
            var sb = new StringBuilder();
            foreach (char ch in text)
            {
                if (ch == '\n' || ch == '\r') sb.Append("  |  ");
                else if (ch >= 32 && ch != 0xFFFD && ch != '`') sb.Append(ch);
            }
            string cleaned = sb.ToString().Trim();
            while (cleaned.EndsWith("|")) cleaned = cleaned.Substring(0, cleaned.Length - 1).Trim();
            return cleaned;
        }

        private uint ReadBE32(int offset)
        {
            return ((uint)Payload[offset] << 24)
                 | ((uint)Payload[offset + 1] << 16)
                 | ((uint)Payload[offset + 2] << 8)
                 | Payload[offset + 3];
        }

        private void WriteBE32(int offset, uint value)
        {
            Payload[offset]     = (byte)((value >> 24) & 0xFF);
            Payload[offset + 1] = (byte)((value >> 16) & 0xFF);
            Payload[offset + 2] = (byte)((value >> 8) & 0xFF);
            Payload[offset + 3] = (byte)(value & 0xFF);
        }

        private void WriteAsciiFixed(int offset, int fieldLen, string text)
        {
            for (int i = 0; i < fieldLen; i++) Payload[offset + i] = 0;
            byte[] bytes = Encoding.ASCII.GetBytes(text ?? "");
            int n = Math.Min(fieldLen - 1, bytes.Length);
            Array.Copy(bytes, 0, Payload, offset, n);
        }

        // Global properties
        public uint Gil
        {
            get { return ReadBE32(OffsetGil); }
            set { WriteBE32(OffsetGil, Math.Min(value, 999999999U)); }
        }

        public int CrystariumStage
        {
            get { return Math.Max(1, Math.Min(10, (int)ReadBE32(OffsetCrystarium))); }
            set { WriteBE32(OffsetCrystarium, (uint)Math.Max(1, Math.Min(10, value))); }
        }

        public uint TpRaw
        {
            get { return Math.Min(5000U, ReadBE32(OffsetTp)); }
            set { WriteBE32(OffsetTp, Math.Min(5000U, value)); }
        }

        // Character stats
        public CharacterStats GetCharacterStats(int index)
        {
            var def = Characters[index];
            int b = def.BaseOffset;
            int atbRaw = (int)ReadBE32(b + 0x14);
            int atbSeg = Math.Max(2, Math.Min(6, atbRaw / 10));
            return new CharacterStats
            {
                Name = def.Name,
                Cp = ReadBE32(b + 0x00),
                Hp = ReadBE32(b + 0x0C),
                AtbSegments = atbSeg,
                Str = ReadBE32(b + 0x1C),
                Mag = ReadBE32(b + 0x20)
            };
        }

        public void SetCharacterStats(int index, CharacterStats stats)
        {
            var def = Characters[index];
            int b = def.BaseOffset;
            WriteBE32(b + 0x00, Math.Min(stats.Cp, 999999999U));
            WriteBE32(b + 0x0C, Math.Max(1U, Math.Min(stats.Hp, 999999U)));
            int atbSeg = Math.Max(2, Math.Min(6, stats.AtbSegments));
            WriteBE32(b + 0x14, (uint)(atbSeg * 10));
            WriteBE32(b + 0x1C, Math.Max(1U, Math.Min(stats.Str, 99999U)));
            WriteBE32(b + 0x20, Math.Max(1U, Math.Min(stats.Mag, 99999U)));
        }

        // =====================================================================
        // ARMES & AMÉLIORATION (Table équipement 0x45388, 512 x 28 octets)
        // =====================================================================
        public EquippedWeaponInfo GetEquippedWeapon(int charIndex)
        {
            int slotIdx = (int)ReadBE32(Characters[charIndex].BaseOffset + CharEquipWeaponRelOffset);
            if (slotIdx < 0 || slotIdx >= MaxEquipmentSlots) return null;

            int eo = OffsetEquipment + slotIdx * 28;
            string wid = Encoding.ASCII.GetString(Payload, eo, 16).TrimEnd('\0');
            int lvl = Payload[eo + 17];
            if (lvl < 1) lvl = 1;
            uint exp = ReadBE32(eo + 20);

            WeaponCatalogEntry cat;
            CatalogFr.WeaponById.TryGetValue(wid, out cat);

            return new EquippedWeaponInfo
            {
                CharIndex = charIndex,
                EquipSlotIndex = slotIdx,
                WeaponId = wid,
                DisplayName = (cat != null) ? cat.NameFr : wid,
                Level = lvl,
                Exp = exp,
                Tier = (cat != null) ? cat.Tier : 1,
                MaxLevel = (cat != null) ? cat.MaxLevel : 100
            };
        }

        /// <summary>
        /// Changes the character's equipped weapon to the chosen weaponId (in-place on the equipped slot or by equipping/creating a slot).
        /// </summary>
        public void SetEquippedWeapon(int charIndex, string newWeaponId, int level, uint exp)
        {
            int slotIdx = (int)ReadBE32(Characters[charIndex].BaseOffset + CharEquipWeaponRelOffset);
            if (slotIdx < 0 || slotIdx >= MaxEquipmentSlots)
            {
                slotIdx = FindFirstEmptyEquipSlot();
                if (slotIdx < 0) throw new InvalidOperationException("Inventaire d'équipement plein (512 emplacements).");
                WriteBE32(Characters[charIndex].BaseOffset + CharEquipWeaponRelOffset, (uint)slotIdx);
            }

            int eo = OffsetEquipment + slotIdx * 28;
            WriteAsciiFixed(eo, 16, newWeaponId);
            Payload[eo + 16] = 1; // Équipée
            Payload[eo + 17] = (byte)Math.Max(1, Math.Min(100, level));
            Payload[eo + 18] = 0;
            Payload[eo + 19] = 0;
            WriteBE32(eo + 20, Math.Min(9999999U, exp));
            WriteBE32(eo + 24, 0U);
        }

        public int AddWeaponToInventory(string weaponId, int level, uint exp)
        {
            int slot = FindFirstEmptyEquipSlot();
            if (slot < 0) return -1;
            int eo = OffsetEquipment + slot * 28;
            WriteAsciiFixed(eo, 16, weaponId);
            Payload[eo + 16] = 0; // Non équipée
            Payload[eo + 17] = (byte)Math.Max(1, Math.Min(100, level));
            Payload[eo + 18] = 0;
            Payload[eo + 19] = 0;
            WriteBE32(eo + 20, Math.Min(9999999U, exp));
            WriteBE32(eo + 24, 0U);
            return slot;
        }

        private int FindFirstEmptyEquipSlot()
        {
            for (int i = 0; i < MaxEquipmentSlots; i++)
            {
                int eo = OffsetEquipment + i * 28;
                if (Payload[eo] == 0) return i;
            }
            return -1;
        }

        // Party helpers
        public int GetPartySlot(int slotIndex)
        {
            uint val = ReadBE32(OffsetPartySlots + slotIndex * 4);
            return (val == 0xFFFFFFFFU) ? -1 : (int)val;
        }

        public void SetPartySlot(int slotIndex, int partyId)
        {
            WriteBE32(OffsetPartySlots + slotIndex * 4, (partyId < 0) ? 0xFFFFFFFFU : (uint)partyId);
        }

        public int GetBattleSlot(int slotIndex)
        {
            uint val = ReadBE32(OffsetBattleSlots + slotIndex * 4);
            return (val == 0xFFFFFFFFU) ? -1 : (int)val;
        }

        public void SetBattleSlot(int slotIndex, int partyId)
        {
            WriteBE32(OffsetBattleSlots + slotIndex * 4, (partyId < 0) ? 0xFFFFFFFFU : (uint)partyId);
        }

        public int GetPartyLeader()
        {
            uint val = ReadBE32(OffsetPartyLeader);
            return (val == 0xFFFFFFFFU) ? -1 : (int)val;
        }

        public void SetPartyLeader(int partyId)
        {
            WriteBE32(OffsetPartyLeader, (partyId < 0) ? 0xFFFFFFFFU : (uint)partyId);
        }

        public void RecalculatePartySizes()
        {
            byte partyCount = 0;
            for (int i = 0; i < 6; i++) if (GetPartySlot(i) >= 0) partyCount++;
            byte battleCount = 0;
            for (int i = 0; i < 3; i++) if (GetBattleSlot(i) >= 0) battleCount++;
            Payload[OffsetPartySize] = partyCount;
            Payload[OffsetBattleSize] = battleCount;
        }

        // =====================================================================
        // INVENTAIRE : OBJETS (50 slots) & MATÉRIAUX (200 slots) + AJOUT
        // =====================================================================
        public List<InventoryEntry> ReadInventory(int baseOffset, int maxSlots, bool isItems)
        {
            var list = new List<InventoryEntry>();
            for (int i = 0; i < maxSlots; i++)
            {
                int off = baseOffset + i * 20;
                if (Payload[off] == 0) continue;
                string rawId = Encoding.ASCII.GetString(Payload, off, 16).TrimEnd('\0');
                if (string.IsNullOrWhiteSpace(rawId)) continue;

                string display = rawId;
                string mapped;
                if (isItems && CatalogFr.ItemNameById.TryGetValue(rawId, out mapped))
                    display = mapped + " (" + rawId + ")";
                else if (!isItems && CatalogFr.ComponentNameById.TryGetValue(rawId, out mapped))
                    display = mapped + " (" + rawId + ")";

                list.Add(new InventoryEntry
                {
                    SlotIndex = i,
                    Offset = off,
                    RawId = rawId,
                    DisplayName = display,
                    Quantity = ReadBE32(off + 16)
                });
            }
            return list;
        }

        public void WriteInventoryQuantity(InventoryEntry entry, uint qty)
        {
            uint clamped = Math.Max(1U, Math.Min(99U, qty));
            WriteBE32(entry.Offset + 16, clamped);
            entry.Quantity = clamped;
        }

        /// <summary>
        /// Adds an item/component if not present, or updates its quantity if already owned.
        /// Returns true if added/updated, false if inventory table is full.
        /// </summary>
        public bool AddOrUpdateInventory(int baseOffset, int maxSlots, string rawId, uint quantity)
        {
            uint clamped = Math.Max(1U, Math.Min(99U, quantity));
            int firstEmpty = -1;

            for (int i = 0; i < maxSlots; i++)
            {
                int off = baseOffset + i * 20;
                if (Payload[off] == 0)
                {
                    if (firstEmpty < 0) firstEmpty = i;
                    continue;
                }
                string existing = Encoding.ASCII.GetString(Payload, off, 16).TrimEnd('\0');
                if (string.Equals(existing, rawId, StringComparison.OrdinalIgnoreCase))
                {
                    WriteBE32(off + 16, clamped);
                    return true;
                }
            }

            if (firstEmpty < 0) return false;
            int targetOff = baseOffset + firstEmpty * 20;
            WriteAsciiFixed(targetOff, 16, rawId);
            WriteBE32(targetOff + 16, clamped);
            return true;
        }
    }
}
