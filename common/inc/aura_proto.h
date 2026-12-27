#ifndef AURA_PROTO_H
#define AURA_PROTO_H

#include <stddef.h>
#include <stdint.h>
#include "aura_crypto.h"
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Aura Falco hardware-agnostic encrypted communication protocol (v1).
 *
 * Wire format (explicit little-endian, NO packed struct casts):
 *   Offset  Size  Field           Protected by
 *   ------  ----  -----           ------------
 *   0       2     magic (A5 5A)   AAD + CRC-16
 *   2       1     version (0x01)  AAD + CRC-16
 *   3       1     msg_type        AAD + Nonce + CRC-16
 *   4       1     flags           AAD + CRC-16
 *   5       1     src_addr        AAD + Nonce + CRC-16
 *   6       1     dst_addr        AAD + Nonce + CRC-16
 *   7       4     session_epoch   AAD + Nonce + CRC-16
 *   11      4     seq_counter     AAD + Nonce + CRC-16
 *   15      1     payload_len     AAD + CRC-16
 *   16      L     ciphertext      ChaCha20 + Poly1305 + CRC-16
 *   16+L    16    tag             Poly1305 + CRC-16
 *   32+L    2     crc16           CRC-16/CCITT-FALSE over [0..32+L)
 *
 * IMPORTANT: CRC-16 is strictly a fast link-layer pre-filter for accidental
 * RF/UART corruption. It provides ZERO cryptographic security. Integrity,
 * authenticity, and confidentiality come exclusively from ChaCha20-Poly1305.
 *
 * 96-bit deterministic nonce:
 *   [0]     src_addr        (prevents cross-direction nonce reuse)
 *   [1]     dst_addr        (binds intended peer)
 *   [2]     msg_type        (channel domain separation)
 *   [3]     version         (protocol version binding)
 *   [4..7]  session_epoch   (LE uint32, MUST increment on reboot/rekey)
 *   [8..11] seq_counter     (LE uint32, strictly monotonic, never wraps)
 */

#define AURA_PROTO_MAGIC0 0xA5u
#define AURA_PROTO_MAGIC1 0x5Au
#define AURA_PROTO_VERSION 1u

#define AURA_PROTO_HEADER_SIZE 16u
#define AURA_PROTO_TAG_SIZE AURA_CRYPTO_TAG_SIZE
#define AURA_PROTO_CRC_SIZE 2u
#define AURA_PROTO_OVERHEAD (AURA_PROTO_HEADER_SIZE + AURA_PROTO_TAG_SIZE + AURA_PROTO_CRC_SIZE)
#define AURA_PROTO_MAX_PAYLOAD_SIZE 128u
#define AURA_PROTO_MAX_FRAME_SIZE (AURA_PROTO_OVERHEAD + AURA_PROTO_MAX_PAYLOAD_SIZE)

/* Node addresses (src_addr must never be BROADCAST or INVALID). */
#define AURA_ADDR_INVALID 0x00u
#define AURA_ADDR_GC 0x01u
#define AURA_ADDR_FC 0x02u
#define AURA_ADDR_AV 0x03u
#define AURA_ADDR_BROADCAST 0xFFu

/* Message types / channels. */
typedef enum AuraMsgType {
    AURA_MSG_RC_CMD = 1,
    AURA_MSG_TELEMETRY = 2,
    AURA_MSG_CONFIG = 3,
    AURA_MSG_HEARTBEAT = 4,
    AURA_MSG_ACK = 5
} AuraMsgType;

/* Header flags bitmask. */
#define AURA_FLAG_REQ_ACK 0x01u
#define AURA_FLAG_IS_ACK 0x02u
#define AURA_FLAG_HAS_TIMESTAMP 0x04u
#define AURA_FLAG_FAILSAFE_ACTIVE 0x08u
#define AURA_FLAG_VALID_MASK 0x0Fu

/* Flight modes for RC and telemetry payloads. */
typedef enum AuraFlightMode {
    AURA_MODE_MANUAL = 0,
    AURA_MODE_STABILIZE = 1,
    AURA_MODE_RTL = 2,
    AURA_MODE_FAILSAFE = 3
} AuraFlightMode;

/* RC command bounds (integer permille, NaN-free). */
#define AURA_RC_AXIS_MIN (-1000)
#define AURA_RC_AXIS_MAX 1000
#define AURA_RC_THROTTLE_MIN 0u
#define AURA_RC_THROTTLE_MAX 1000u

/* Telemetry bounds. */
#define AURA_TEL_VBAT_MV_MAX 25000u
#define AURA_TEL_CURRENT_MA_MIN (-100000)
#define AURA_TEL_CURRENT_MA_MAX 100000
#define AURA_TEL_PITCH_CDEG_MIN (-9000)
#define AURA_TEL_PITCH_CDEG_MAX 9000
#define AURA_TEL_ROLL_CDEG_MIN (-18000)
#define AURA_TEL_ROLL_CDEG_MAX 18000
#define AURA_TEL_AIRSPEED_CMS_MAX 10000u
#define AURA_TEL_RSSI_DBM_MIN (-140)
#define AURA_TEL_RSSI_DBM_MAX 20

/* Telemetry flag bits. */
#define AURA_TEL_FLAG_ARMED 0x01u
#define AURA_TEL_FLAG_FAILSAFE 0x02u
#define AURA_TEL_FLAG_GPS_FIX 0x04u
#define AURA_TEL_FLAG_LOW_BAT 0x08u
#define AURA_TEL_FLAG_VALID_MASK 0x0Fu

/* Config bounds (aligned with common/inc/aura_config.h). */
#define AURA_PROTO_CFG_VERSION 1u
#define AURA_PROTO_CFG_LOG_MAX 3u
#define AURA_PROTO_CFG_DIAG_MIN_MS 100u
#define AURA_PROTO_CFG_DIAG_MAX_MS 60000u
#define AURA_PROTO_CFG_TIMEOUT_MIN_MS 100u
#define AURA_PROTO_CFG_TIMEOUT_MAX_MS 10000u

/* Serialized payload sizes. */
#define AURA_RC_PAYLOAD_SIZE 12u
#define AURA_TELEMETRY_PAYLOAD_SIZE 20u
#define AURA_CONFIG_PAYLOAD_SIZE 8u
#define AURA_HEARTBEAT_PAYLOAD_SIZE 8u
#define AURA_ACK_PAYLOAD_SIZE 8u

/* Anti-replay window depth (64-bit bitmap). */
#define AURA_REPLAY_WINDOW_BITS 64u

typedef enum AuraLinkStatus {
    AURA_LINK_INIT = 0,
    AURA_LINK_OK = 1,
    AURA_LINK_LOST = 2
} AuraLinkStatus;

typedef enum AuraRxResult {
    AURA_RX_OK = 0,
    AURA_RX_BAD_ARGS,
    AURA_RX_FORMAT_ERR,
    AURA_RX_CRC_ERR,
    AURA_RX_ADDR_ERR,
    AURA_RX_EPOCH_DROP,
    AURA_RX_REPLAY_DROP,
    AURA_RX_AUTH_FAIL,
    AURA_RX_STALE_DROP
} AuraRxResult;

typedef struct AuraFrameHeader {
    uint8_t version;
    uint8_t msg_type;
    uint8_t flags;
    uint8_t src_addr;
    uint8_t dst_addr;
    uint32_t session_epoch;
    uint32_t seq_counter;
    uint8_t payload_len;
} AuraFrameHeader;

typedef struct AuraReplayState {
    uint8_t initialized;
    uint32_t max_epoch;
    uint32_t max_seq;
    uint64_t window; /* bit k = 1 means (max_seq - k) has been accepted. */
} AuraReplayState;

typedef struct AuraTxSession {
    uint8_t key[AURA_CRYPTO_KEY_SIZE];
    uint8_t local_addr;
    uint8_t peer_addr;
    uint32_t session_epoch;
    uint32_t next_seq;
    uint8_t exhausted;
    uint32_t tx_ok;
} AuraTxSession;

typedef struct AuraLinkState {
    uint8_t key[AURA_CRYPTO_KEY_SIZE];
    uint8_t local_addr;
    uint8_t expected_peer_addr;
    uint32_t min_epoch;
    uint32_t timeout_ms;
    uint32_t max_tx_age_ms; /* 0 disables relative TX-uptime freshness check. */

    AuraReplayState replay;

    uint8_t has_valid_rx;
    uint8_t link_lost;
    AuraLinkStatus status;
    uint32_t start_ms;
    uint32_t last_valid_rx_ms;

    uint8_t has_ts_ref;
    uint32_t ref_epoch;
    uint32_t ref_seq;
    uint32_t ref_tx_uptime_ms;
    uint32_t ref_rx_local_ms;

    /* Diagnostic counters. */
    uint32_t rx_ok;
    uint32_t rx_crc_err;
    uint32_t rx_format_err;
    uint32_t rx_addr_err;
    uint32_t rx_auth_fail;
    uint32_t rx_replay_drop;
    uint32_t rx_epoch_drop;
    uint32_t rx_stale_drop;
} AuraLinkState;

/* Typed payloads (explicit little-endian codecs, strict validation). */
typedef struct AuraRcPayload {
    int16_t elevon_left;
    int16_t elevon_right;
    uint16_t throttle;
    uint8_t mode;
    uint8_t armed;
    uint32_t tx_uptime_ms;
} AuraRcPayload;

typedef struct AuraTelemetryPayload {
    uint32_t uptime_ms;
    uint16_t vbat_mv;
    int32_t current_ma;
    int16_t pitch_cdeg;
    int16_t roll_cdeg;
    uint16_t airspeed_cms;
    uint8_t mode;
    uint8_t flags;
    int16_t rssi_dbm;
} AuraTelemetryPayload;

/* Mirrors common/inc/aura_config.h fields without requiring aura_config.c linkage. */
typedef struct AuraConfigPayload {
    uint8_t version;
    uint8_t log_level;
    uint16_t diagnostic_period_ms;
    uint16_t link_timeout_ms;
    uint16_t reserved;
} AuraConfigPayload;

typedef struct AuraHeartbeatPayload {
    uint32_t uptime_ms;
    uint16_t rx_ok_count;
    uint8_t link_state;
    uint8_t reserved;
} AuraHeartbeatPayload;

typedef struct AuraAckPayload {
    uint32_t acked_seq;
    uint8_t acked_msg_type;
    uint8_t status_code;
    uint16_t reserved;
} AuraAckPayload;

/* CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF). Link pre-filter ONLY, NOT crypto. */
uint16_t aura_proto_crc16(const uint8_t* data, size_t len);

/* Nonce construction (exposed for testing and audit). */
Status aura_proto_build_nonce(const AuraFrameHeader* hdr,
                              uint8_t nonce[AURA_CRYPTO_NONCE_SIZE]);

/* TX session management. */
Status aura_tx_init(AuraTxSession* tx,
                    uint8_t local_addr,
                    uint8_t peer_addr,
                    const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                    uint32_t session_epoch);
void aura_tx_zeroize(AuraTxSession* tx);

/* RX link state / failsafe management. */
Status aura_link_init(AuraLinkState* link,
                      uint8_t local_addr,
                      uint8_t expected_peer_addr,
                      const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                      uint32_t min_epoch,
                      uint32_t timeout_ms,
                      uint32_t now_ms);
void aura_link_set_freshness_limit(AuraLinkState* link, uint32_t max_tx_age_ms);
void aura_link_zeroize(AuraLinkState* link);

/**
 * Updates failsafe link-loss tracking against current monotonic time.
 * Returns 1 if link is currently lost (including before first valid packet),
 * 0 if link is healthy.
 */
uint8_t aura_link_update(AuraLinkState* link, uint32_t now_ms);

/* Anti-replay window helpers (exposed for testing/inspection). */
AuraRxResult aura_replay_check(const AuraReplayState* state,
                               uint32_t min_epoch,
                               uint32_t epoch,
                               uint32_t seq);
void aura_replay_commit(AuraReplayState* state, uint32_t epoch, uint32_t seq);

/**
 * Encrypts and serializes a frame using tx->session_epoch and tx->next_seq.
 * Increments tx->next_seq on success and refuses to wrap past UINT32_MAX.
 */
Status aura_proto_encode_frame(AuraTxSession* tx,
                               uint8_t msg_type,
                               uint8_t flags,
                               const uint8_t* payload,
                               size_t payload_len,
                               uint8_t* out_frame,
                               size_t out_cap,
                               size_t* out_len);

/**
 * Validates, authenticates, replay-checks, and decrypts an incoming wire frame.
 *
 * - Never writes to out_hdr or out_payload unless ALL checks succeed.
 * - Never advances replay state or last_valid_rx_ms on failed/forged frames.
 * - Optional tx_uptime_ms freshness check is applied when AURA_FLAG_HAS_TIMESTAMP
 *   is set on RC/telemetry/heartbeat payloads and link->max_tx_age_ms > 0.
 * - Writes exact rejection reason to *out_rx_result (if non-NULL).
 */
Status aura_proto_decode_frame(AuraLinkState* link,
                               const uint8_t* frame,
                               size_t frame_len,
                               uint32_t now_ms,
                               AuraFrameHeader* out_hdr,
                               uint8_t* out_payload,
                               size_t out_payload_cap,
                               size_t* out_payload_len,
                               AuraRxResult* out_rx_result);

/* Payload validators and explicit little-endian codecs. */
void aura_rc_failsafe_defaults(AuraRcPayload* out);
Status aura_rc_validate(const AuraRcPayload* rc);
Status aura_rc_encode(const AuraRcPayload* rc, uint8_t* out, size_t cap, size_t* out_len);
Status aura_rc_decode(const uint8_t* in, size_t len, AuraRcPayload* out);

Status aura_telemetry_validate(const AuraTelemetryPayload* tel);
Status aura_telemetry_encode(const AuraTelemetryPayload* tel, uint8_t* out, size_t cap, size_t* out_len);
Status aura_telemetry_decode(const uint8_t* in, size_t len, AuraTelemetryPayload* out);

Status aura_config_payload_validate(const AuraConfigPayload* cfg);
Status aura_config_payload_encode(const AuraConfigPayload* cfg, uint8_t* out, size_t cap, size_t* out_len);
Status aura_config_payload_decode(const uint8_t* in, size_t len, AuraConfigPayload* out);

Status aura_heartbeat_validate(const AuraHeartbeatPayload* hb);
Status aura_heartbeat_encode(const AuraHeartbeatPayload* hb, uint8_t* out, size_t cap, size_t* out_len);
Status aura_heartbeat_decode(const uint8_t* in, size_t len, AuraHeartbeatPayload* out);

Status aura_ack_validate(const AuraAckPayload* ack);
Status aura_ack_encode(const AuraAckPayload* ack, uint8_t* out, size_t cap, size_t* out_len);
Status aura_ack_decode(const uint8_t* in, size_t len, AuraAckPayload* out);

/* Convenience end-to-end encrypted RC helpers. */
Status aura_proto_send_rc(AuraTxSession* tx,
                          const AuraRcPayload* rc,
                          uint8_t flags,
                          uint8_t* out_frame,
                          size_t out_cap,
                          size_t* out_len);

#ifdef __cplusplus
}
#endif

#endif
