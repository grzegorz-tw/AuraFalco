#ifndef AURA_TRANSPORT_H
#define AURA_TRANSPORT_H

#include <stddef.h>
#include <stdint.h>
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Hardware-agnostic transport interface and bounded COBS byte-stream framer.
 *
 * - Zero dynamic allocation, no MCU/HAL/radio dependencies.
 * - Packet-oriented adapters (e.g. SPI SX1262 / RFM95W) pass raw protocol
 *   wire frames directly via AuraTransportOps.
 * - Stream-oriented adapters (e.g. UART transparent radio, USB serial, RPi-FC
 *   UART) wrap wire frames with COBS + 0x00 delimiter using the bounded
 *   AuraStreamFramer helpers below to recover cleanly from fragmentation,
 *   noise prefixes, and corrupted bytes.
 */

#define AURA_TRANSPORT_MAX_FRAME_SIZE 162u
#define AURA_TRANSPORT_COBS_OVERHEAD(len) ((len) + ((len) / 254u) + 2u)
#define AURA_TRANSPORT_MAX_ENCODED_SIZE AURA_TRANSPORT_COBS_OVERHEAD(AURA_TRANSPORT_MAX_FRAME_SIZE)

typedef struct AuraTransportOps {
    /** Transmits up to len bytes; writes number actually accepted to *sent (if non-NULL). */
    Status (*send)(void* ctx, const uint8_t* data, size_t len, size_t* sent);
    /** Receives up to cap bytes without blocking; writes byte count to *received. */
    Status (*recv)(void* ctx, uint8_t* buf, size_t cap, size_t* received);
    /** Returns an estimate of pending unread RX bytes (0 if unknown/empty). */
    size_t (*poll_rx_bytes)(void* ctx);
    /** Returns monotonic milliseconds from the platform clock. */
    uint32_t (*now_ms)(void* ctx);
} AuraTransportOps;

typedef struct AuraTransport {
    const AuraTransportOps* ops;
    void* ctx;
} AuraTransport;

static inline Status aura_transport_send(const AuraTransport* t,
                                         const uint8_t* data,
                                         size_t len,
                                         size_t* sent) {
    if (t == NULL || t->ops == NULL || t->ops->send == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (len > 0u && data == NULL) {
        return STATUS_NULL_POINTER;
    }
    return t->ops->send(t->ctx, data, len, sent);
}

static inline Status aura_transport_recv(const AuraTransport* t,
                                         uint8_t* buf,
                                         size_t cap,
                                         size_t* received) {
    if (t == NULL || t->ops == NULL || t->ops->recv == NULL || received == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (cap > 0u && buf == NULL) {
        return STATUS_NULL_POINTER;
    }
    return t->ops->recv(t->ctx, buf, cap, received);
}

static inline size_t aura_transport_poll_rx_bytes(const AuraTransport* t) {
    if (t == NULL || t->ops == NULL || t->ops->poll_rx_bytes == NULL) {
        return 0u;
    }
    return t->ops->poll_rx_bytes(t->ctx);
}

static inline uint32_t aura_transport_now_ms(const AuraTransport* t, uint32_t* out_ms) {
    if (t == NULL || t->ops == NULL || t->ops->now_ms == NULL || out_ms == NULL) {
        return 0u;
    }
    *out_ms = t->ops->now_ms(t->ctx);
    return 1u;
}

/**
 * Encodes a raw frame using COBS and appends a trailing 0x00 frame delimiter.
 */
static inline Status aura_cobs_encode_delimited(const uint8_t* in,
                                                size_t in_len,
                                                uint8_t* out,
                                                size_t out_cap,
                                                size_t* out_len) {
    size_t read_idx = 0u;
    size_t write_idx = 1u;
    size_t code_idx = 0u;
    uint8_t code = 1u;
    size_t required;

    if (in == NULL || out == NULL || out_len == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (in_len == 0u || in_len > AURA_TRANSPORT_MAX_FRAME_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    required = AURA_TRANSPORT_COBS_OVERHEAD(in_len);
    if (out_cap < required) {
        return STATUS_INVALID_ARGUMENT;
    }

    while (read_idx < in_len) {
        if (in[read_idx] == 0u) {
            out[code_idx] = code;
            code_idx = write_idx++;
            code = 1u;
        } else {
            out[write_idx++] = in[read_idx];
            code++;
            if (code == 0xffu) {
                out[code_idx] = code;
                code_idx = write_idx++;
                code = 1u;
            }
        }
        read_idx++;
    }

    out[code_idx] = code;
    out[write_idx++] = 0u; /* Frame delimiter */
    *out_len = write_idx;
    return STATUS_OK;
}

/**
 * Decodes a single COBS payload (WITHOUT the trailing 0x00 delimiter).
 */
static inline Status aura_cobs_decode(const uint8_t* in,
                                      size_t in_len,
                                      uint8_t* out,
                                      size_t out_cap,
                                      size_t* out_len) {
    size_t read_idx = 0u;
    size_t write_idx = 0u;

    if (in == NULL || out == NULL || out_len == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (in_len == 0u || in_len > AURA_TRANSPORT_MAX_ENCODED_SIZE - 1u) {
        return STATUS_INVALID_ARGUMENT;
    }

    while (read_idx < in_len) {
        uint8_t code = in[read_idx++];
        uint8_t i;
        if (code == 0u) {
            return STATUS_INVALID_ARGUMENT;
        }
        if (read_idx + (size_t)(code - 1u) > in_len) {
            return STATUS_INVALID_ARGUMENT;
        }
        for (i = 1u; i < code; i++) {
            if (in[read_idx] == 0u || write_idx >= out_cap) {
                return STATUS_INVALID_ARGUMENT;
            }
            out[write_idx++] = in[read_idx++];
        }
        if (code < 0xffu && read_idx < in_len) {
            if (write_idx >= out_cap) {
                return STATUS_INVALID_ARGUMENT;
            }
            out[write_idx++] = 0u;
        }
    }

    if (write_idx == 0u) {
        return STATUS_INVALID_ARGUMENT;
    }
    *out_len = write_idx;
    return STATUS_OK;
}

/**
 * Bounded static-buffer byte-stream framer for UART/serial links.
 */
typedef struct AuraStreamFramer {
    uint8_t buf[AURA_TRANSPORT_MAX_ENCODED_SIZE];
    size_t len;
    uint8_t overflow;
    uint32_t dropped_frames;
} AuraStreamFramer;

static inline void aura_stream_framer_reset(AuraStreamFramer* framer) {
    if (framer == NULL) {
        return;
    }
    framer->len = 0u;
    framer->overflow = 0u;
    framer->dropped_frames = 0u;
}

/**
 * Feeds one byte from a UART/byte stream into the framer.
 * Sets *frame_ready = 1 and writes decoded bytes to out_frame/out_len when a
 * complete valid COBS frame is received. Malformed/overflowed frames are
 * dropped cleanly and the framer immediately resyncs on the next 0x00 byte.
 */
static inline Status aura_stream_framer_feed(AuraStreamFramer* framer,
                                             uint8_t byte,
                                             uint8_t* out_frame,
                                             size_t out_cap,
                                             size_t* out_len,
                                             uint8_t* frame_ready) {
    if (framer == NULL || out_frame == NULL || out_len == NULL || frame_ready == NULL) {
        return STATUS_NULL_POINTER;
    }
    *frame_ready = 0u;

    if (byte == 0u) {
        Status st = STATUS_OK;
        if (framer->overflow != 0u) {
            framer->dropped_frames++;
        } else if (framer->len > 0u) {
            size_t decoded_len = 0u;
            st = aura_cobs_decode(framer->buf, framer->len, out_frame, out_cap, &decoded_len);
            if (st == STATUS_OK) {
                *out_len = decoded_len;
                *frame_ready = 1u;
            } else {
                framer->dropped_frames++;
                st = STATUS_OK; /* Resync silently for stream callers. */
            }
        }
        framer->len = 0u;
        framer->overflow = 0u;
        return st;
    }

    if (framer->overflow != 0u) {
        return STATUS_OK;
    }
    if (framer->len >= (AURA_TRANSPORT_MAX_ENCODED_SIZE - 1u)) {
        framer->overflow = 1u;
        return STATUS_OK;
    }
    framer->buf[framer->len++] = byte;
    return STATUS_OK;
}

#ifdef __cplusplus
}
#endif

#endif
