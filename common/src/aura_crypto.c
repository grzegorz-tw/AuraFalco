#include "aura_crypto.h"

#include <string.h>

/* RFC 8439 Section 2.3 constant: "expand 32-byte k" in little-endian words. */
static const uint32_t AURA_CHACHA20_SIGMA[4] = {
    0x61707865u, 0x3320646eu, 0x79622d32u, 0x6b206574u
};

/* Maximum bytes encrypted with block counters 1..UINT32_MAX (counter 0 is OTK). */
static const uint64_t AURA_CHACHA20_MAX_BYTES = (uint64_t)UINT32_MAX * (uint64_t)AURA_CRYPTO_BLOCK_SIZE;

static uint32_t load_le32(const uint8_t* p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) |
           ((uint32_t)p[3] << 24u);
}

static void store_le32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8u) & 0xffu);
    p[2] = (uint8_t)((v >> 16u) & 0xffu);
    p[3] = (uint8_t)((v >> 24u) & 0xffu);
}

static void store_le64(uint8_t* p, uint64_t v) {
    store_le32(p, (uint32_t)(v & 0xffffffffu));
    store_le32(p + 4u, (uint32_t)(v >> 32u));
}

static uint32_t rotl32(uint32_t v, unsigned int n) {
    return (v << n) | (v >> (32u - n));
}

static void chacha20_quarter_round(uint32_t state[16],
                                   unsigned int a,
                                   unsigned int b,
                                   unsigned int c,
                                   unsigned int d) {
    state[a] += state[b];
    state[d] ^= state[a];
    state[d] = rotl32(state[d], 16u);

    state[c] += state[d];
    state[b] ^= state[c];
    state[b] = rotl32(state[b], 12u);

    state[a] += state[b];
    state[d] ^= state[a];
    state[d] = rotl32(state[d], 8u);

    state[c] += state[d];
    state[b] ^= state[c];
    state[b] = rotl32(state[b], 7u);
}

void aura_crypto_zeroize(void* buf, size_t len) {
    volatile uint8_t* p = (volatile uint8_t*)buf;
    if (p == NULL) {
        return;
    }
    while (len > 0u) {
        *p++ = 0u;
        len--;
    }
}

int aura_crypto_ct_equal(const uint8_t* a, const uint8_t* b, size_t len) {
    uint8_t diff = 0u;
    size_t i;
    if (a == NULL || b == NULL) {
        return 0;
    }
    for (i = 0u; i < len; i++) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return (diff == 0u) ? 1 : 0;
}

static void chacha20_block_internal(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                                    uint32_t counter,
                                    const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                                    uint8_t out[AURA_CRYPTO_BLOCK_SIZE]) {
    uint32_t init[16];
    uint32_t work[16];
    size_t i;

    init[0] = AURA_CHACHA20_SIGMA[0];
    init[1] = AURA_CHACHA20_SIGMA[1];
    init[2] = AURA_CHACHA20_SIGMA[2];
    init[3] = AURA_CHACHA20_SIGMA[3];

    for (i = 0u; i < 8u; i++) {
        init[4u + i] = load_le32(key + (i * 4u));
    }

    init[12] = counter;
    init[13] = load_le32(nonce);
    init[14] = load_le32(nonce + 4u);
    init[15] = load_le32(nonce + 8u);

    for (i = 0u; i < 16u; i++) {
        work[i] = init[i];
    }

    /* 20 rounds = 10 double rounds (column + diagonal). */
    for (i = 0u; i < 10u; i++) {
        chacha20_quarter_round(work, 0u, 4u, 8u, 12u);
        chacha20_quarter_round(work, 1u, 5u, 9u, 13u);
        chacha20_quarter_round(work, 2u, 6u, 10u, 14u);
        chacha20_quarter_round(work, 3u, 7u, 11u, 15u);

        chacha20_quarter_round(work, 0u, 5u, 10u, 15u);
        chacha20_quarter_round(work, 1u, 6u, 11u, 12u);
        chacha20_quarter_round(work, 2u, 7u, 8u, 13u);
        chacha20_quarter_round(work, 3u, 4u, 9u, 14u);
    }

    for (i = 0u; i < 16u; i++) {
        store_le32(out + (i * 4u), work[i] + init[i]);
    }

    aura_crypto_zeroize(init, sizeof(init));
    aura_crypto_zeroize(work, sizeof(work));
}

Status aura_chacha20_block(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                           uint32_t counter,
                           const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                           uint8_t out[AURA_CRYPTO_BLOCK_SIZE]) {
    if (key == NULL || nonce == NULL || out == NULL) {
        return STATUS_NULL_POINTER;
    }
    chacha20_block_internal(key, counter, nonce, out);
    return STATUS_OK;
}

Status aura_chacha20_xor(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                         uint32_t initial_counter,
                         const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                         const uint8_t* in,
                         size_t len,
                         uint8_t* out) {
    uint8_t block[AURA_CRYPTO_BLOCK_SIZE];
    uint32_t counter = initial_counter;
    size_t offset = 0u;
    size_t chunk;
    size_t i;

    if (key == NULL || nonce == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (len == 0u) {
        return STATUS_OK;
    }
    if (in == NULL || out == NULL) {
        return STATUS_NULL_POINTER;
    }

    while (offset < len) {
        chacha20_block_internal(key, counter, nonce, block);
        chunk = len - offset;
        if (chunk > AURA_CRYPTO_BLOCK_SIZE) {
            chunk = AURA_CRYPTO_BLOCK_SIZE;
        }
        for (i = 0u; i < chunk; i++) {
            out[offset + i] = (uint8_t)(in[offset + i] ^ block[i]);
        }
        offset += chunk;
        if (offset < len) {
            if (counter == UINT32_MAX) {
                aura_crypto_zeroize(block, sizeof(block));
                return STATUS_INVALID_ARGUMENT;
            }
            counter++;
        }
    }

    aura_crypto_zeroize(block, sizeof(block));
    return STATUS_OK;
}

/*
 * Portable 32-bit radix-2^26 Poly1305 implementation (poly1305-donna-32 style).
 * Zero 128-bit compiler extensions, constant-time final reduction.
 */
typedef struct AuraPoly1305Ctx {
    uint32_t r[5];
    uint32_t h[5];
    uint32_t pad[4];
    uint8_t buf[16];
    size_t leftover;
    uint8_t final_block;
} AuraPoly1305Ctx;

static void poly1305_init(AuraPoly1305Ctx* ctx, const uint8_t key[AURA_CRYPTO_KEY_SIZE]) {
    /* Load and clamp r in radix 2^26. */
    ctx->r[0] = (load_le32(key + 0u)) & 0x03ffffffu;
    ctx->r[1] = (load_le32(key + 3u) >> 2u) & 0x03ffff03u;
    ctx->r[2] = (load_le32(key + 6u) >> 4u) & 0x03ffc0ffu;
    ctx->r[3] = (load_le32(key + 9u) >> 6u) & 0x03f03fffu;
    ctx->r[4] = (load_le32(key + 12u) >> 8u) & 0x000fffffu;

    ctx->h[0] = 0u;
    ctx->h[1] = 0u;
    ctx->h[2] = 0u;
    ctx->h[3] = 0u;
    ctx->h[4] = 0u;

    ctx->pad[0] = load_le32(key + 16u);
    ctx->pad[1] = load_le32(key + 20u);
    ctx->pad[2] = load_le32(key + 24u);
    ctx->pad[3] = load_le32(key + 28u);

    memset(ctx->buf, 0, sizeof(ctx->buf));
    ctx->leftover = 0u;
    ctx->final_block = 0u;
}

static void poly1305_blocks(AuraPoly1305Ctx* ctx, const uint8_t* m, size_t bytes) {
    const uint32_t hibit = (ctx->final_block != 0u) ? 0u : (1u << 24u);
    uint32_t r0 = ctx->r[0];
    uint32_t r1 = ctx->r[1];
    uint32_t r2 = ctx->r[2];
    uint32_t r3 = ctx->r[3];
    uint32_t r4 = ctx->r[4];

    uint32_t s1 = r1 * 5u;
    uint32_t s2 = r2 * 5u;
    uint32_t s3 = r3 * 5u;
    uint32_t s4 = r4 * 5u;

    uint32_t h0 = ctx->h[0];
    uint32_t h1 = ctx->h[1];
    uint32_t h2 = ctx->h[2];
    uint32_t h3 = ctx->h[3];
    uint32_t h4 = ctx->h[4];

    while (bytes >= 16u) {
        uint64_t d0, d1, d2, d3, d4;
        uint32_t c;

        h0 += (load_le32(m + 0u)) & 0x03ffffffu;
        h1 += (load_le32(m + 3u) >> 2u) & 0x03ffffffu;
        h2 += (load_le32(m + 6u) >> 4u) & 0x03ffffffu;
        h3 += (load_le32(m + 9u) >> 6u) & 0x03ffffffu;
        h4 += (load_le32(m + 12u) >> 8u) | hibit;

        /* h *= r (mod 2^130 - 5) */
        d0 = ((uint64_t)h0 * r0) + ((uint64_t)h1 * s4) + ((uint64_t)h2 * s3) +
             ((uint64_t)h3 * s2) + ((uint64_t)h4 * s1);
        d1 = ((uint64_t)h0 * r1) + ((uint64_t)h1 * r0) + ((uint64_t)h2 * s4) +
             ((uint64_t)h3 * s3) + ((uint64_t)h4 * s2);
        d2 = ((uint64_t)h0 * r2) + ((uint64_t)h1 * r1) + ((uint64_t)h2 * r0) +
             ((uint64_t)h3 * s4) + ((uint64_t)h4 * s3);
        d3 = ((uint64_t)h0 * r3) + ((uint64_t)h1 * r2) + ((uint64_t)h2 * r1) +
             ((uint64_t)h3 * r0) + ((uint64_t)h4 * s4);
        d4 = ((uint64_t)h0 * r4) + ((uint64_t)h1 * r3) + ((uint64_t)h2 * r2) +
             ((uint64_t)h3 * r1) + ((uint64_t)h4 * r0);

        /* Partial carry propagation. */
        c = (uint32_t)(d0 >> 26u);
        h0 = (uint32_t)d0 & 0x03ffffffu;
        d1 += c;
        c = (uint32_t)(d1 >> 26u);
        h1 = (uint32_t)d1 & 0x03ffffffu;
        d2 += c;
        c = (uint32_t)(d2 >> 26u);
        h2 = (uint32_t)d2 & 0x03ffffffu;
        d3 += c;
        c = (uint32_t)(d3 >> 26u);
        h3 = (uint32_t)d3 & 0x03ffffffu;
        d4 += c;
        c = (uint32_t)(d4 >> 26u);
        h4 = (uint32_t)d4 & 0x03ffffffu;
        h0 += c * 5u;
        c = h0 >> 26u;
        h0 &= 0x03ffffffu;
        h1 += c;

        m += 16u;
        bytes -= 16u;
    }

    ctx->h[0] = h0;
    ctx->h[1] = h1;
    ctx->h[2] = h2;
    ctx->h[3] = h3;
    ctx->h[4] = h4;
}

static void poly1305_update(AuraPoly1305Ctx* ctx, const uint8_t* m, size_t bytes) {
    if (bytes == 0u || m == NULL) {
        return;
    }

    if (ctx->leftover > 0u) {
        size_t want = 16u - ctx->leftover;
        if (want > bytes) {
            want = bytes;
        }
        memcpy(ctx->buf + ctx->leftover, m, want);
        bytes -= want;
        m += want;
        ctx->leftover += want;
        if (ctx->leftover < 16u) {
            return;
        }
        poly1305_blocks(ctx, ctx->buf, 16u);
        ctx->leftover = 0u;
    }

    if (bytes >= 16u) {
        size_t want = bytes & ~(size_t)15u;
        poly1305_blocks(ctx, m, want);
        m += want;
        bytes -= want;
    }

    if (bytes > 0u) {
        memcpy(ctx->buf, m, bytes);
        ctx->leftover = bytes;
    }
}

static void poly1305_pad16(AuraPoly1305Ctx* ctx, size_t len) {
    static const uint8_t zeros[16] = {0};
    size_t rem = len & 15u;
    if (rem != 0u) {
        poly1305_update(ctx, zeros, 16u - rem);
    }
}

static void poly1305_finish(AuraPoly1305Ctx* ctx, uint8_t tag[AURA_CRYPTO_TAG_SIZE]) {
    uint32_t h0, h1, h2, h3, h4, c;
    uint32_t g0, g1, g2, g3, g4;
    uint32_t mask;
    uint64_t f;

    if (ctx->leftover > 0u) {
        size_t i = ctx->leftover;
        ctx->buf[i++] = 1u;
        while (i < 16u) {
            ctx->buf[i++] = 0u;
        }
        ctx->final_block = 1u;
        poly1305_blocks(ctx, ctx->buf, 16u);
    }

    h0 = ctx->h[0];
    h1 = ctx->h[1];
    h2 = ctx->h[2];
    h3 = ctx->h[3];
    h4 = ctx->h[4];

    /* Full carry chain. */
    c = h1 >> 26u;
    h1 &= 0x03ffffffu;
    h2 += c;
    c = h2 >> 26u;
    h2 &= 0x03ffffffu;
    h3 += c;
    c = h3 >> 26u;
    h3 &= 0x03ffffffu;
    h4 += c;
    c = h4 >> 26u;
    h4 &= 0x03ffffffu;
    h0 += c * 5u;
    c = h0 >> 26u;
    h0 &= 0x03ffffffu;
    h1 += c;

    /* Compute h + 5 - 2^130. */
    g0 = h0 + 5u;
    c = g0 >> 26u;
    g0 &= 0x03ffffffu;
    g1 = h1 + c;
    c = g1 >> 26u;
    g1 &= 0x03ffffffu;
    g2 = h2 + c;
    c = g2 >> 26u;
    g2 &= 0x03ffffffu;
    g3 = h3 + c;
    c = g3 >> 26u;
    g3 &= 0x03ffffffu;
    g4 = (h4 + c) - (1u << 26u);

    /* Constant-time select h if h < p (g4 negative), else g. */
    mask = (g4 >> 31u) - 1u;
    g0 &= mask;
    g1 &= mask;
    g2 &= mask;
    g3 &= mask;
    g4 &= mask;
    mask = ~mask;
    h0 = (h0 & mask) | g0;
    h1 = (h1 & mask) | g1;
    h2 = (h2 & mask) | g2;
    h3 = (h3 & mask) | g3;
    h4 = (h4 & mask) | g4;

    /* Pack h into 4 x 32-bit words (mod 2^128). */
    h0 = (h0 | (h1 << 26u)) & 0xffffffffu;
    h1 = ((h1 >> 6u) | (h2 << 20u)) & 0xffffffffu;
    h2 = ((h2 >> 12u) | (h3 << 14u)) & 0xffffffffu;
    h3 = ((h3 >> 18u) | (h4 << 8u)) & 0xffffffffu;

    /* Add s (pad) mod 2^128. */
    f = (uint64_t)h0 + ctx->pad[0];
    h0 = (uint32_t)f;
    f = (uint64_t)h1 + ctx->pad[1] + (f >> 32u);
    h1 = (uint32_t)f;
    f = (uint64_t)h2 + ctx->pad[2] + (f >> 32u);
    h2 = (uint32_t)f;
    f = (uint64_t)h3 + ctx->pad[3] + (f >> 32u);
    h3 = (uint32_t)f;

    store_le32(tag + 0u, h0);
    store_le32(tag + 4u, h1);
    store_le32(tag + 8u, h2);
    store_le32(tag + 12u, h3);

    aura_crypto_zeroize(ctx, sizeof(*ctx));
}

Status aura_poly1305_mac(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                         const uint8_t* msg,
                         size_t len,
                         uint8_t tag[AURA_CRYPTO_TAG_SIZE]) {
    AuraPoly1305Ctx ctx;
    if (key == NULL || tag == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (len > 0u && msg == NULL) {
        return STATUS_NULL_POINTER;
    }
    poly1305_init(&ctx, key);
    poly1305_update(&ctx, msg, len);
    poly1305_finish(&ctx, tag);
    return STATUS_OK;
}

static void aead_compute_tag(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                             const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                             const uint8_t* aad,
                             size_t aad_len,
                             const uint8_t* ciphertext,
                             size_t ciphertext_len,
                             uint8_t tag[AURA_CRYPTO_TAG_SIZE]) {
    uint8_t block0[AURA_CRYPTO_BLOCK_SIZE];
    uint8_t lens[16];
    AuraPoly1305Ctx ctx;

    /* RFC 8439 Section 2.6: Poly1305 one-time key is first 32 bytes of block 0. */
    chacha20_block_internal(key, 0u, nonce, block0);
    poly1305_init(&ctx, block0);
    aura_crypto_zeroize(block0, sizeof(block0));

    poly1305_update(&ctx, aad, aad_len);
    poly1305_pad16(&ctx, aad_len);
    poly1305_update(&ctx, ciphertext, ciphertext_len);
    poly1305_pad16(&ctx, ciphertext_len);

    store_le64(lens, (uint64_t)aad_len);
    store_le64(lens + 8u, (uint64_t)ciphertext_len);
    poly1305_update(&ctx, lens, sizeof(lens));
    poly1305_finish(&ctx, tag);
}

Status aura_aead_encrypt(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                         const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                         const uint8_t* aad,
                         size_t aad_len,
                         const uint8_t* plaintext,
                         size_t plaintext_len,
                         uint8_t* ciphertext,
                         uint8_t tag[AURA_CRYPTO_TAG_SIZE]) {
    Status st;
    if (key == NULL || nonce == NULL || tag == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (aad_len > 0u && aad == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (plaintext_len > 0u && (plaintext == NULL || ciphertext == NULL)) {
        return STATUS_NULL_POINTER;
    }
    if ((uint64_t)plaintext_len > AURA_CHACHA20_MAX_BYTES) {
        return STATUS_INVALID_ARGUMENT;
    }

    st = aura_chacha20_xor(key, 1u, nonce, plaintext, plaintext_len, ciphertext);
    if (st != STATUS_OK) {
        return st;
    }

    aead_compute_tag(key, nonce, aad, aad_len, ciphertext, plaintext_len, tag);
    return STATUS_OK;
}

Status aura_aead_decrypt(const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                         const uint8_t nonce[AURA_CRYPTO_NONCE_SIZE],
                         const uint8_t* aad,
                         size_t aad_len,
                         const uint8_t* ciphertext,
                         size_t ciphertext_len,
                         const uint8_t tag[AURA_CRYPTO_TAG_SIZE],
                         uint8_t* plaintext) {
    uint8_t expected_tag[AURA_CRYPTO_TAG_SIZE];
    int equal;

    if (key == NULL || nonce == NULL || tag == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (aad_len > 0u && aad == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (ciphertext_len > 0u && (ciphertext == NULL || plaintext == NULL)) {
        return STATUS_NULL_POINTER;
    }
    if ((uint64_t)ciphertext_len > AURA_CHACHA20_MAX_BYTES) {
        return STATUS_INVALID_ARGUMENT;
    }

    aead_compute_tag(key, nonce, aad, aad_len, ciphertext, ciphertext_len, expected_tag);
    equal = aura_crypto_ct_equal(expected_tag, tag, AURA_CRYPTO_TAG_SIZE);
    aura_crypto_zeroize(expected_tag, sizeof(expected_tag));
    if (!equal) {
        return STATUS_PERMISSION_DENIED;
    }

    return aura_chacha20_xor(key, 1u, nonce, ciphertext, ciphertext_len, plaintext);
}
