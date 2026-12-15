#include "save_crypto.h"
#include <string.h>

#define PS_CIPHER_CONST 0xA1652347U

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static void write_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
    p[3] = (uint8_t)((v >> 24) & 0xFF);
}

static uint64_t read_le64(const uint8_t *p) {
    return (uint64_t)read_le32(p) | ((uint64_t)read_le32(p + 4) << 32);
}

static void write_le64(uint8_t *p, uint64_t v) {
    write_le32(p, (uint32_t)(v & 0xFFFFFFFFULL));
    write_le32(p + 4, (uint32_t)(v >> 32));
}

static void build_key_table(uint8_t table[32][8], uint64_t seed) {
    uint64_t k = ((seed & 0xFF00000000000000ULL) >> 16)
               | ((seed & 0x0000FF0000000000ULL) << 16)
               | (seed & 0x00FF00FFFFFFFFFFULL);

    k = ((k & 0x00000000FF00FF00ULL) >> 8)
      | ((k & 0x0000000000FF00FFULL) << 8)
      | (k & 0xFFFFFFFF00000000ULL);

    uint8_t flat[256];
    memset(flat, 0, sizeof(flat));
    write_le64(flat, k);
    flat[0] = (uint8_t)(flat[0] + 0x45);

    for (int j = 1; j < 8; j++) {
        uint32_t a = (uint32_t)flat[j - 1] + (uint32_t)flat[j];
        uint32_t b = ((uint32_t)flat[j - 1] << 2) & 0x3FCU;
        flat[j] = (uint8_t)((((a + 0xD4U) ^ b) & 0xFFU) ^ 0x45U);
    }

    uint64_t acc = read_le64(flat);
    for (int j = 1; j < 32; j++) {
        acc += (acc << 2) & 0xFFFFFFFFFFFFFFFCULL;
        write_le64(flat + j * 8, acc);
    }

    for (int r = 0; r < 32; r++) {
        memcpy(table[r], flat + r * 8, 8);
    }
}

uint32_t ps_compute_checksum(const uint8_t *decrypted_payload, size_t len) {
    uint32_t sum = 0;
    if (len < 8) return 0;
    size_t limit = len - 8;
    for (size_t i = 0; i < limit; i += 4) {
        sum += decrypted_payload[i];
    }
    return sum;
}

bool ps_verify_checksum(const uint8_t *decrypted_payload, size_t len, uint32_t *expected_out, uint32_t *actual_out) {
    if (len < 8) return false;
    uint32_t actual = ps_compute_checksum(decrypted_payload, len);
    uint32_t expected = read_le32(decrypted_payload + len - 4);
    if (expected_out) *expected_out = expected;
    if (actual_out) *actual_out = actual;
    return actual == expected;
}

void ps_update_checksum(uint8_t *decrypted_payload, size_t len) {
    if (len < 8) return;
    uint32_t sum = ps_compute_checksum(decrypted_payload, len);
    write_le32(decrypted_payload + len - 4, sum);
}

void ps_decrypt_in_place(uint8_t *payload, size_t len, uint64_t seed) {
    uint8_t key_table[32][8];
    build_key_table(key_table, seed);

    uint32_t byte_counter = 0;
    uint32_t block_counter = 0;
    uint32_t key_block_ctr = 0;

    for (; (size_t)byte_counter < len; block_counter++, key_block_ctr++, byte_counter += 8) {
        if (key_block_ctr > 31) key_block_ctr = 0;

        uint64_t cog64 = ((uint64_t)byte_counter) << 0x14;
        uint32_t cog_lo = (uint32_t)(cog64 & 0xFFFFFFFFULL);
        uint32_t cog_hi = (uint32_t)(cog64 >> 32);

        uint32_t gear1 = cog_lo | (byte_counter << 0x0A) | byte_counter;
        uint32_t carry1 = (gear1 > ~PS_CIPHER_CONST) ? 1U : 0U;
        gear1 += PS_CIPHER_CONST;
        uint32_t gear2 = ((block_counter * 2U) | cog_hi) + carry1;

        uint8_t prev = 0;
        for (int b = 0; b < 8; b++) {
            size_t idx = (size_t)byte_counter + (size_t)b;
            if (b == 0) {
                prev = payload[idx];
                payload[idx] = (uint8_t)(0x45U ^ block_counter ^ payload[idx]);
            } else {
                uint8_t next = (uint8_t)(payload[idx] ^ prev);
                prev = payload[idx];
                payload[idx] = next;
            }

            for (int i = 0; i < 8; i++) {
                payload[idx] = (uint8_t)(0x78 + payload[idx] - key_table[key_block_ctr][i]);
            }
        }

        uint32_t tA = read_le32(payload + byte_counter);
        uint32_t tB = read_le32(payload + byte_counter + 4);
        uint32_t kA = read_le32(key_table[key_block_ctr]);
        uint32_t kB = read_le32(key_table[key_block_ctr] + 4);

        uint32_t carry2 = (tA < kA) ? 1U : 0U;
        tA = kA ^ gear1 ^ (tA - kA);
        tB = kB ^ gear2 ^ (tB - kB - carry2);

        write_le32(payload + byte_counter, tB);
        write_le32(payload + byte_counter + 4, tA);
    }
}

void ps_encrypt_in_place(uint8_t *payload, size_t len, uint64_t seed) {
    uint8_t key_table[32][8];
    build_key_table(key_table, seed);

    uint32_t byte_counter = 0;
    uint32_t block_counter = 0;
    uint32_t key_block_ctr = 0;

    for (; (size_t)byte_counter < len; block_counter++, key_block_ctr++, byte_counter += 8) {
        if (key_block_ctr > 31) key_block_ctr = 0;

        uint64_t cog64 = ((uint64_t)byte_counter) << 0x14;
        uint32_t cog_lo = (uint32_t)(cog64 & 0xFFFFFFFFULL);
        uint32_t cog_hi = (uint32_t)(cog64 >> 32);

        uint32_t gear1 = cog_lo | (byte_counter << 0x0A) | byte_counter;
        uint32_t carry1 = (gear1 > ~PS_CIPHER_CONST) ? 1U : 0U;
        gear1 += PS_CIPHER_CONST;
        uint32_t gear2 = ((block_counter * 2U) | cog_hi) + carry1;

        uint32_t kA = read_le32(key_table[key_block_ctr]);
        uint32_t kB = read_le32(key_table[key_block_ctr] + 4);

        uint32_t tB = kB ^ gear2 ^ read_le32(payload + byte_counter);
        uint32_t tA = kA ^ gear1 ^ read_le32(payload + byte_counter + 4);

        uint32_t carry2 = (tA > ~kA) ? 1U : 0U;
        tB += kB + carry2;
        tA += kA;

        write_le32(payload + byte_counter, tA);
        write_le32(payload + byte_counter + 4, tB);

        uint8_t prev = 0;
        for (int b = 0; b < 8; b++) {
            size_t idx = (size_t)byte_counter + (size_t)b;
            for (int i = 7; i >= 0; i--) {
                payload[idx] = (uint8_t)(payload[idx] + key_table[key_block_ctr][i] - 0x78);
            }

            if (b == 0) {
                payload[idx] = (uint8_t)(0x45U ^ block_counter ^ payload[idx]);
                prev = payload[idx];
            } else {
                payload[idx] = (uint8_t)(payload[idx] ^ prev);
                prev = payload[idx];
            }
        }
    }
}
