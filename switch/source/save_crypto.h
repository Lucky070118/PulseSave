#ifndef PULSESAVE_CRYPTO_H
#define PULSESAVE_CRYPTO_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define PS_HEADER_SIZE     0x108
#define PS_PAYLOAD_SIZE    0x493B0
#define PS_FULL_FILE_SIZE  0x494B8

#define PS_SEED_XBOX_SWITCH 0x035CE4275CEE246AULL
#define PS_SEED_PS3_PC      0x1317FB09B9B42080ULL

uint32_t ps_compute_checksum(const uint8_t *decrypted_payload, size_t len);
bool     ps_verify_checksum(const uint8_t *decrypted_payload, size_t len, uint32_t *expected_out, uint32_t *actual_out);
void     ps_update_checksum(uint8_t *decrypted_payload, size_t len);

void     ps_decrypt_in_place(uint8_t *payload, size_t len, uint64_t seed);
void     ps_encrypt_in_place(uint8_t *payload, size_t len, uint64_t seed);

#endif
