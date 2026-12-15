using System;

namespace PulseSave
{
    /// <summary>
    /// Handles Final Fantasy XIII save payload scrambling and checksum verification.
    /// Format specification based on public community documentation (Jappi88, Shademp, Bucanero).
    /// </summary>
    public static class SaveCrypto
    {
        public const int HeaderSize = 0x108;         // 264-byte plaintext metadata header
        public const int PayloadSize = 0x493B0;      // 299,952-byte payload
        public const int FullFileSize = 0x494B8;     // 300,216 bytes total

        public const ulong SeedXboxSwitch = 0x035CE4275CEE246AUL;
        public const ulong SeedPs3Pc = 0x1317FB09B9B42080UL;

        private const uint CipherConst = 0xA1652347U;

        private static byte[,] BuildKeyTable(ulong seed)
        {
            ulong k = ((seed & 0xFF00000000000000UL) >> 16)
                    | ((seed & 0x0000FF0000000000UL) << 16)
                    | (seed & 0x00FF00FFFFFFFFFFUL);

            k = ((k & 0x00000000FF00FF00UL) >> 8)
              | ((k & 0x0000000000FF00FFUL) << 8)
              | (k & 0xFFFFFFFF00000000UL);

            byte[] flat = new byte[256];
            Array.Copy(BitConverter.GetBytes(k), 0, flat, 0, 8);
            flat[0] = (byte)(flat[0] + 0x45);

            for (int j = 1; j < 8; j++)
            {
                uint a = (uint)(flat[j - 1] + flat[j]);
                uint b = (uint)((flat[j - 1] << 2) & 0x3FC);
                flat[j] = (byte)((((a + 0xD4) ^ b) & 0xFF) ^ 0x45);
            }

            ulong acc = BitConverter.ToUInt64(flat, 0);
            for (int j = 1; j < 32; j++)
            {
                acc += (acc << 2) & 0xFFFFFFFFFFFFFFFCUL;
                Array.Copy(BitConverter.GetBytes(acc), 0, flat, j * 8, 8);
            }

            byte[,] table = new byte[32, 8];
            for (int r = 0; r < 32; r++)
                for (int c = 0; c < 8; c++)
                    table[r, c] = flat[r * 8 + c];
            return table;
        }

        public static uint ComputeChecksum(byte[] decryptedPayload)
        {
            uint sum = 0;
            int limit = decryptedPayload.Length - 8;
            for (int i = 0; i < limit; i += 4)
            {
                sum += decryptedPayload[i];
            }
            return sum;
        }

        public static bool VerifyChecksum(byte[] decryptedPayload, out uint expected, out uint actual)
        {
            actual = ComputeChecksum(decryptedPayload);
            expected = BitConverter.ToUInt32(decryptedPayload, decryptedPayload.Length - 4);
            return actual == expected;
        }

        public static void UpdateChecksum(byte[] decryptedPayload)
        {
            uint sum = ComputeChecksum(decryptedPayload);
            Array.Copy(BitConverter.GetBytes(sum), 0, decryptedPayload, decryptedPayload.Length - 4, 4);
        }

        public static void DecryptInPlace(byte[] payload, ulong seed)
        {
            byte[,] keyTable = BuildKeyTable(seed);
            byte[] kb = new byte[8];
            int size = payload.Length;
            uint byteCounter = 0;
            uint blockCounter = 0;
            uint keyBlockCtr = 0;

            for (; byteCounter < size; blockCounter++, keyBlockCtr++, byteCounter += 8)
            {
                if (keyBlockCtr > 31) keyBlockCtr = 0;

                ulong cog64 = ((ulong)byteCounter) << 0x14;
                uint cogLo = (uint)(cog64 & 0xFFFFFFFFUL);
                uint cogHi = (uint)(cog64 >> 32);

                uint gear1 = cogLo | (byteCounter << 0x0A) | byteCounter;
                uint carry1 = (gear1 > ~CipherConst) ? 1U : 0U;
                gear1 += CipherConst;
                uint gear2 = ((blockCounter * 2U) | cogHi) + carry1;

                byte prev = 0;
                for (int b = 0; b < 8; b++)
                {
                    int idx = (int)byteCounter + b;
                    if (b == 0)
                    {
                        prev = payload[idx];
                        payload[idx] = (byte)(0x45 ^ blockCounter ^ payload[idx]);
                    }
                    else
                    {
                        byte next = (byte)(payload[idx] ^ prev);
                        prev = payload[idx];
                        payload[idx] = next;
                    }

                    for (int i = 0; i < 8; i++)
                    {
                        payload[idx] = (byte)(0x78 + payload[idx] - keyTable[keyBlockCtr, i]);
                    }
                }

                uint tA = BitConverter.ToUInt32(payload, (int)byteCounter);
                uint tB = BitConverter.ToUInt32(payload, (int)byteCounter + 4);

                for (int k = 0; k < 8; k++) kb[k] = keyTable[keyBlockCtr, k];
                uint kA = BitConverter.ToUInt32(kb, 0);
                uint kB = BitConverter.ToUInt32(kb, 4);

                uint carry2 = (tA < kA) ? 1U : 0U;
                tA = kA ^ gear1 ^ (tA - kA);
                tB = kB ^ gear2 ^ (tB - kB - carry2);

                Array.Copy(BitConverter.GetBytes(tB), 0, payload, (int)byteCounter, 4);
                Array.Copy(BitConverter.GetBytes(tA), 0, payload, (int)byteCounter + 4, 4);
            }
        }

        public static void EncryptInPlace(byte[] payload, ulong seed)
        {
            byte[,] keyTable = BuildKeyTable(seed);
            byte[] kb = new byte[8];
            int size = payload.Length;
            uint byteCounter = 0;
            uint blockCounter = 0;
            uint keyBlockCtr = 0;

            for (; byteCounter < size; blockCounter++, keyBlockCtr++, byteCounter += 8)
            {
                if (keyBlockCtr > 31) keyBlockCtr = 0;

                ulong cog64 = ((ulong)byteCounter) << 0x14;
                uint cogLo = (uint)(cog64 & 0xFFFFFFFFUL);
                uint cogHi = (uint)(cog64 >> 32);

                uint gear1 = cogLo | (byteCounter << 0x0A) | byteCounter;
                uint carry1 = (gear1 > ~CipherConst) ? 1U : 0U;
                gear1 += CipherConst;
                uint gear2 = ((blockCounter * 2U) | cogHi) + carry1;

                for (int k = 0; k < 8; k++) kb[k] = keyTable[keyBlockCtr, k];
                uint kA = BitConverter.ToUInt32(kb, 0);
                uint kB = BitConverter.ToUInt32(kb, 4);

                uint tB = kB ^ gear2 ^ BitConverter.ToUInt32(payload, (int)byteCounter);
                uint tA = kA ^ gear1 ^ BitConverter.ToUInt32(payload, (int)byteCounter + 4);

                uint carry2 = (tA > ~kA) ? 1U : 0U;
                tB += kB + carry2;
                tA += kA;

                Array.Copy(BitConverter.GetBytes(tA), 0, payload, (int)byteCounter, 4);
                Array.Copy(BitConverter.GetBytes(tB), 0, payload, (int)byteCounter + 4, 4);

                byte prev = 0;
                for (int b = 0; b < 8; b++)
                {
                    int idx = (int)byteCounter + b;
                    for (int i = 7; i >= 0; i--)
                    {
                        payload[idx] = (byte)(payload[idx] + keyTable[keyBlockCtr, i] - 0x78);
                    }

                    if (b == 0)
                    {
                        payload[idx] = (byte)(0x45 ^ blockCounter ^ payload[idx]);
                        prev = payload[idx];
                    }
                    else
                    {
                        payload[idx] = (byte)(payload[idx] ^ prev);
                        prev = payload[idx];
                    }
                }
            }
        }
    }
}
