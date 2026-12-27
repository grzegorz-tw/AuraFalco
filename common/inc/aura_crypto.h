#ifndef AURA_CRYPTO_H
#define AURA_CRYPTO_H

#include <stddef.h>
#include <stdint.h>
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Self-contained RFC 8439 ChaCha20-Poly1305 AEAD module.
 *
 * - Pure C11, zero dynamic memory allocation, no MCU/OS dependencies.
 * - Uses 32-bit portable arithmetic (no 128-bit compiler extensions).
 * - On AEAD authentication failure, returns STATUS_PERMISSION_DENIED and
 *   never exposes unauthenticated plaintext to the caller.
 */

#define AURA_CRYPTO_KEY_SIZE 32u
#define AURA_CRYPTO_NONCE_SIZE 12u
#define AURA_CRYPTO_TAG_SIZE 16u
#define AURA_CRYPTO_BLOCK_SIZE 64u

/**
 * Overwrites sensitive memory in a way the compiler may not optimize away.
 */
void aura_crypto_zeroize(void* buf, size_t len);

/**
 * Constant-time byte buffer comparison.
 * Returns 1 if buffers are non-NULL and identical across len bytes, else 0.
 */
int aura_crypto_ct_equal(const uint8_t* a, const uint8_t* b, size_t len);

/**
 * Computes a single 64-byte RFC 8439 ChaCha20 block.
 */
Status aura_chacha20_block(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                           uint32_t counter,
                           const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                           uint8_t out[AURA_CRYPTO_BLOCK_SIZE]);

/**
 * Encrypts or decrypts data using RFC 8439 ChaCha20 stream cipher.
 * Supports in-place operation (in == out) and zero-length input.
 */
Status aura_chacha20_xor(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                         uint32_t initial_counter,
                         const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                         const uint8_t* in,
                         size_t len,
                         uint8_t* out);

/**
 * Computes an RFC 8439 Poly1305 one-time authenticator tag over msg.
 * Key must be unique per message.
 */
Status aura_poly1305_mac(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                         const uint8_t* msg,
                         size_t len,
                         uint8_t tag[AURA_CRYPTO_TAG_SIZE]);

/**
 * RFC 8439 AEAD ChaCha20-Poly1305 encryption.
 *
 * - aad may be NULL when aad_len == 0.
 * - plaintext and ciphertext may be NULL when plaintext_len == 0.
 * - In-place operation (plaintext == ciphertext) is supported.
 * - The (key, nonce) pair MUST be strictly unique for every encryption.
 */
Status aura_aead_encrypt(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                         const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                         const uint8_t* aad,
                         size_t aad_len,
                         const uint8_t* plaintext,
                         size_t plaintext_len,
                         uint8_t* ciphertext,
                         uint8_t tag[AURA_CRYPTO_TAG_SIZE]);

/**
 * RFC 8439 AEAD ChaCha20-Poly1305 authenticated decryption.
 *
 * - Verifies tag in constant time BEFORE decrypting into plaintext.
 * - Returns STATUS_PERMISSION_DENIED if authentication fails without
 *   modifying plaintext.
 * - aad may be NULL when aad_len == 0.
 * - ciphertext and plaintext may be NULL when ciphertext_len == 0.
 * - In-place operation (ciphertext == plaintext) is supported.
 */
Status aura_aead_decrypt(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                         const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                         const uint8_t* aad,
                         size_t aad_len,
                         const uint8_t* ciphertext,
                         size_t ciphertext_len,
                         const uint8_t tag[AURA_CRYPTO_TAG_SIZE],
                         uint8_t* plaintext);

#ifdef __cplusplus
}
#endif

#endif
