#include "aura_proto.h"

#include <string.h>

static uint16_t load_le16(const uint8_t* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t load_le32(const uint8_t* p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) |
           ((uint32_t)p[3] << 24u);
}

static void store_le16(uint8_t* p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8u) & 0xffu);
}

static void store_le32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8u) & 0xffu);
    p[2] = (uint8_t)((v >> 16u) & 0xffu);
    p[3] = (uint8_t)((v >> 24u) & 0xffu);
}

static int is_valid_src_addr(uint8_t addr) {
    return addr != AURA_ADDR_INVALID && addr != AURA_ADDR_BROADCAST;
}

static int is_valid_dst_addr(uint8_t addr) {
    return addr != AURA_ADDR_INVALID;
}

static int is_valid_msg_type(uint8_t msg_type) {
    return msg_type >= (uint8_t)AURA_MSG_RC_CMD && msg_type <= (uint8_t)AURA_MSG_ACK;
}

static int is_valid_mode(uint8_t mode) {
    return mode <= (uint8_t)AURA_MODE_FAILSAFE;
}

static void set_rx_result(AuraRxResult* out, AuraRxResult res) {
    if (out != NULL) {
        *out = res;
    }
}

uint16_t aura_proto_crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFFu;
    size_t i;
    unsigned int bit;

    if (data == NULL) {
        return crc;
    }

    for (i = 0u; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8u);
        for (bit = 0u; bit < 8u; bit++) {
            if ((crc & 0x8000u) != 0u) {
                crc = (uint16_t)(((unsigned int)crc << 1u) ^ 0x1021u);
            } else {
                crc = (uint16_t)((unsigned int)crc << 1u);
            }
        }
    }
    return crc;
}

Status aura_proto_build_nonce(const AuraFrameHeader* hdr,
                              uint8_t nonce[AURA_CRYPTO_NONCE_SIZE]) {
    if (hdr == NULL || nonce == NULL) {
        return STATUS_NULL_POINTER;
    }
    nonce[0] = hdr->src_addr;
    nonce[1] = hdr->dst_addr;
    nonce[2] = hdr->msg_type;
    nonce[3] = hdr->version;
    store_le32(nonce + 4u, hdr->session_epoch);
    store_le32(nonce + 8u, hdr->seq_counter);
    return STATUS_OK;
}

static void serialize_header(const AuraFrameHeader* hdr, uint8_t out[AURA_PROTO_HEADER_SIZE]) {
    out[0] = AURA_PROTO_MAGIC0;
    out[1] = AURA_PROTO_MAGIC1;
    out[2] = hdr->version;
    out[3] = hdr->msg_type;
    out[4] = hdr->flags;
    out[5] = hdr->src_addr;
    out[6] = hdr->dst_addr;
    store_le32(out + 7u, hdr->session_epoch);
    store_le32(out + 11u, hdr->seq_counter);
    out[15] = hdr->payload_len;
}

static int parse_header(const uint8_t* frame, size_t frame_len, AuraFrameHeader* out) {
    if (frame_len < AURA_PROTO_OVERHEAD) {
        return 0;
    }
    if (frame[0] != AURA_PROTO_MAGIC0 || frame[1] != AURA_PROTO_MAGIC1) {
        return 0;
    }
    out->version = frame[2];
    if (out->version != AURA_PROTO_VERSION) {
        return 0;
    }
    out->msg_type = frame[3];
    out->flags = frame[4];
    out->src_addr = frame[5];
    out->dst_addr = frame[6];
    out->session_epoch = load_le32(frame + 7u);
    out->seq_counter = load_le32(frame + 11u);
    out->payload_len = frame[15];

    if (out->payload_len > AURA_PROTO_MAX_PAYLOAD_SIZE) {
        return 0;
    }
    if (frame_len != (AURA_PROTO_OVERHEAD + (size_t)out->payload_len)) {
        return 0;
    }
    if (!is_valid_msg_type(out->msg_type)) {
        return 0;
    }
    if ((out->flags & (uint8_t)(~AURA_FLAG_VALID_MASK)) != 0u) {
        return 0;
    }
    return 1;
}

Status aura_tx_init(AuraTxSession* tx,
                    uint8_t local_addr,
                    uint8_t peer_addr,
                    const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                    uint32_t session_epoch) {
    if (tx == NULL || key == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (!is_valid_src_addr(local_addr) || !is_valid_dst_addr(peer_addr) || local_addr == peer_addr) {
        return STATUS_INVALID_ARGUMENT;
    }

    memset(tx, 0, sizeof(*tx));
    memcpy(tx->key, key, AURA_CRYPTO_KEY_SIZE);
    tx->local_addr = local_addr;
    tx->peer_addr = peer_addr;
    tx->session_epoch = session_epoch;
    tx->next_seq = 1u;
    tx->exhausted = 0u;
    return STATUS_OK;
}

void aura_tx_zeroize(AuraTxSession* tx) {
    if (tx == NULL) {
        return;
    }
    aura_crypto_zeroize(tx, sizeof(*tx));
}

Status aura_link_init(AuraLinkState* link,
                      uint8_t local_addr,
                      uint8_t expected_peer_addr,
                      const uint8_t key[AURA_CRYPTO_KEY_SIZE],
                      uint32_t min_epoch,
                      uint32_t timeout_ms,
                      uint32_t now_ms) {
    if (link == NULL || key == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (!is_valid_src_addr(local_addr) || !is_valid_src_addr(expected_peer_addr) ||
        local_addr == expected_peer_addr || timeout_ms == 0u) {
        return STATUS_INVALID_ARGUMENT;
    }

    memset(link, 0, sizeof(*link));
    memcpy(link->key, key, AURA_CRYPTO_KEY_SIZE);
    link->local_addr = local_addr;
    link->expected_peer_addr = expected_peer_addr;
    link->min_epoch = min_epoch;
    link->timeout_ms = timeout_ms;
    link->max_tx_age_ms = 0u;
    link->status = AURA_LINK_INIT;
    link->link_lost = 1u; /* Safe default: failsafe until first valid packet. */
    link->start_ms = now_ms;
    return STATUS_OK;
}

void aura_link_set_freshness_limit(AuraLinkState* link, uint32_t max_tx_age_ms) {
    if (link == NULL) {
        return;
    }
    link->max_tx_age_ms = max_tx_age_ms;
}

void aura_link_zeroize(AuraLinkState* link) {
    if (link == NULL) {
        return;
    }
    aura_crypto_zeroize(link, sizeof(*link));
}

uint8_t aura_link_update(AuraLinkState* link, uint32_t now_ms) {
    if (link == NULL) {
        return 1u;
    }
    if (link->has_valid_rx != 0u) {
        uint32_t elapsed = (uint32_t)(now_ms - link->last_valid_rx_ms);
        if (elapsed >= link->timeout_ms) {
            link->status = AURA_LINK_LOST;
            link->link_lost = 1u;
        }
    } else {
        uint32_t elapsed = (uint32_t)(now_ms - link->start_ms);
        if (elapsed >= link->timeout_ms) {
            link->status = AURA_LINK_LOST;
        }
        link->link_lost = 1u;
    }
    return link->link_lost;
}

AuraRxResult aura_replay_check(const AuraReplayState* state,
                               uint32_t min_epoch,
                               uint32_t epoch,
                               uint32_t seq) {
    if (state == NULL) {
        return AURA_RX_BAD_ARGS;
    }
    if (epoch < min_epoch) {
        return AURA_RX_EPOCH_DROP;
    }
    if (state->initialized == 0u) {
        return AURA_RX_OK;
    }
    if (epoch < state->max_epoch) {
        return AURA_RX_EPOCH_DROP;
    }
    if (epoch > state->max_epoch) {
        return AURA_RX_OK; /* Candidate reboot; committed ONLY after AEAD verifies. */
    }
    if (seq > state->max_seq) {
        return AURA_RX_OK;
    }
    {
        uint32_t diff = state->max_seq - seq;
        if (diff >= AURA_REPLAY_WINDOW_BITS) {
            return AURA_RX_REPLAY_DROP;
        }
        if (((state->window >> diff) & 1ull) != 0ull) {
            return AURA_RX_REPLAY_DROP;
        }
    }
    return AURA_RX_OK;
}

void aura_replay_commit(AuraReplayState* state, uint32_t epoch, uint32_t seq) {
    if (state == NULL) {
        return;
    }
    if (state->initialized == 0u || epoch > state->max_epoch) {
        state->initialized = 1u;
        state->max_epoch = epoch;
        state->max_seq = seq;
        state->window = 1ull;
        return;
    }
    if (epoch < state->max_epoch) {
        return;
    }
    if (seq > state->max_seq) {
        uint32_t shift = seq - state->max_seq;
        if (shift >= AURA_REPLAY_WINDOW_BITS) {
            state->window = 1ull;
        } else {
            state->window = (state->window << shift) | 1ull;
        }
        state->max_seq = seq;
    } else {
        uint32_t diff = state->max_seq - seq;
        if (diff < AURA_REPLAY_WINDOW_BITS) {
            state->window |= (1ull << diff);
        }
    }
}

Status aura_proto_encode_frame(AuraTxSession* tx,
                               uint8_t msg_type,
                               uint8_t flags,
                               const uint8_t* payload,
                               size_t payload_len,
                               uint8_t* out_frame,
                               size_t out_cap,
                               size_t* out_len) {
    AuraFrameHeader hdr;
    uint8_t nonce[AURA_CRYPTO_NONCE_SIZE];
    uint8_t* ciphertext;
    uint8_t* tag;
    size_t total_len;
    uint16_t crc;
    Status st;

    if (tx == NULL || out_frame == NULL || out_len == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (payload_len > 0u && payload == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (tx->exhausted != 0u) {
        return STATUS_RESOURCE_UNAVAILABLE;
    }
    if (!is_valid_msg_type(msg_type) ||
        (flags & (uint8_t)(~AURA_FLAG_VALID_MASK)) != 0u ||
        payload_len > AURA_PROTO_MAX_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }

    total_len = AURA_PROTO_OVERHEAD + payload_len;
    if (out_cap < total_len) {
        return STATUS_INVALID_ARGUMENT;
    }

    hdr.version = AURA_PROTO_VERSION;
    hdr.msg_type = msg_type;
    hdr.flags = flags;
    hdr.src_addr = tx->local_addr;
    hdr.dst_addr = tx->peer_addr;
    hdr.session_epoch = tx->session_epoch;
    hdr.seq_counter = tx->next_seq;
    hdr.payload_len = (uint8_t)payload_len;

    serialize_header(&hdr, out_frame);
    st = aura_proto_build_nonce(&hdr, nonce);
    if (st != STATUS_OK) {
        return st;
    }

    ciphertext = out_frame + AURA_PROTO_HEADER_SIZE;
    tag = ciphertext + payload_len;

    st = aura_aead_encrypt(tx->key, nonce, out_frame, AURA_PROTO_HEADER_SIZE,
                           payload, payload_len, ciphertext, tag);
    aura_crypto_zeroize(nonce, sizeof(nonce));
    if (st != STATUS_OK) {
        return st;
    }

    crc = aura_proto_crc16(out_frame, AURA_PROTO_HEADER_SIZE + payload_len + AURA_PROTO_TAG_SIZE);
    store_le16(tag + AURA_PROTO_TAG_SIZE, crc);

    /* Never reuse a (key, nonce): refuse to wrap seq_counter past UINT32_MAX. */
    if (tx->next_seq == UINT32_MAX) {
        tx->exhausted = 1u;
    } else {
        tx->next_seq++;
    }
    tx->tx_ok++;
    *out_len = total_len;
    return STATUS_OK;
}

static int extract_tx_timestamp(uint8_t msg_type,
                                const uint8_t* plaintext,
                                size_t len,
                                uint32_t* out_ts) {
    if (msg_type == (uint8_t)AURA_MSG_RC_CMD && len == AURA_RC_PAYLOAD_SIZE) {
        *out_ts = load_le32(plaintext + 8u);
        return 1;
    }
    if (msg_type == (uint8_t)AURA_MSG_TELEMETRY && len == AURA_TELEMETRY_PAYLOAD_SIZE) {
        *out_ts = load_le32(plaintext);
        return 1;
    }
    if (msg_type == (uint8_t)AURA_MSG_HEARTBEAT && len == AURA_HEARTBEAT_PAYLOAD_SIZE) {
        *out_ts = load_le32(plaintext);
        return 1;
    }
    return 0;
}

Status aura_proto_decode_frame(AuraLinkState* link,
                               const uint8_t* frame,
                               size_t frame_len,
                               uint32_t now_ms,
                               AuraFrameHeader* out_hdr,
                               uint8_t* out_payload,
                               size_t out_payload_cap,
                               size_t* out_payload_len,
                               AuraRxResult* out_rx_result) {
    AuraFrameHeader hdr;
    AuraRxResult rr;
    uint8_t nonce[AURA_CRYPTO_NONCE_SIZE];
    uint8_t plain_tmp[AURA_PROTO_MAX_PAYLOAD_SIZE];
    const uint8_t* ciphertext;
    const uint8_t* tag;
    uint16_t rx_crc;
    uint16_t calc_crc;
    uint32_t tx_ts = 0u;
    int has_ts = 0;
    Status st;

    if (link == NULL || frame == NULL || out_hdr == NULL || out_payload_len == NULL) {
        set_rx_result(out_rx_result, AURA_RX_BAD_ARGS);
        return STATUS_NULL_POINTER;
    }

    if (!parse_header(frame, frame_len, &hdr)) {
        link->rx_format_err++;
        set_rx_result(out_rx_result, AURA_RX_FORMAT_ERR);
        return STATUS_INVALID_ARGUMENT;
    }

    /* Fast link-layer corruption pre-filter (NOT cryptographic authentication). */
    calc_crc = aura_proto_crc16(frame, AURA_PROTO_HEADER_SIZE + (size_t)hdr.payload_len + AURA_PROTO_TAG_SIZE);
    rx_crc = load_le16(frame + AURA_PROTO_HEADER_SIZE + (size_t)hdr.payload_len + AURA_PROTO_TAG_SIZE);
    if (rx_crc != calc_crc) {
        link->rx_crc_err++;
        set_rx_result(out_rx_result, AURA_RX_CRC_ERR);
        return STATUS_IO_ERROR;
    }

    /* Reject reflected, spoofed-direction, or misrouted frames. */
    if (hdr.src_addr != link->expected_peer_addr || hdr.dst_addr != link->local_addr) {
        link->rx_addr_err++;
        set_rx_result(out_rx_result, AURA_RX_ADDR_ERR);
        return STATUS_PERMISSION_DENIED;
    }

    if (hdr.payload_len > out_payload_cap || (hdr.payload_len > 0u && out_payload == NULL)) {
        link->rx_format_err++;
        set_rx_result(out_rx_result, AURA_RX_BAD_ARGS);
        return STATUS_INVALID_ARGUMENT;
    }

    /* Read-only replay & epoch check before crypto (does NOT mutate state). */
    rr = aura_replay_check(&link->replay, link->min_epoch, hdr.session_epoch, hdr.seq_counter);
    if (rr == AURA_RX_EPOCH_DROP) {
        link->rx_epoch_drop++;
        set_rx_result(out_rx_result, AURA_RX_EPOCH_DROP);
        return STATUS_PERMISSION_DENIED;
    }
    if (rr == AURA_RX_REPLAY_DROP) {
        link->rx_replay_drop++;
        set_rx_result(out_rx_result, AURA_RX_REPLAY_DROP);
        return STATUS_PERMISSION_DENIED;
    }

    st = aura_proto_build_nonce(&hdr, nonce);
    if (st != STATUS_OK) {
        set_rx_result(out_rx_result, AURA_RX_BAD_ARGS);
        return st;
    }

    ciphertext = frame + AURA_PROTO_HEADER_SIZE;
    tag = ciphertext + hdr.payload_len;

    st = aura_aead_decrypt(link->key, nonce, frame, AURA_PROTO_HEADER_SIZE,
                           ciphertext, hdr.payload_len, tag, plain_tmp);
    aura_crypto_zeroize(nonce, sizeof(nonce));
    if (st != STATUS_OK) {
        aura_crypto_zeroize(plain_tmp, sizeof(plain_tmp));
        link->rx_auth_fail++;
        set_rx_result(out_rx_result, AURA_RX_AUTH_FAIL);
        return STATUS_PERMISSION_DENIED;
    }

    /* Optional relative freshness check on authenticated sender timestamps. */
    if ((hdr.flags & AURA_FLAG_HAS_TIMESTAMP) != 0u) {
        has_ts = extract_tx_timestamp(hdr.msg_type, plain_tmp, hdr.payload_len, &tx_ts);
        if (has_ts && link->max_tx_age_ms > 0u && link->has_ts_ref != 0u &&
            hdr.session_epoch == link->ref_epoch) {
            int64_t tx_delta = (int64_t)(int32_t)(tx_ts - link->ref_tx_uptime_ms);
            int64_t rx_delta = (int64_t)(uint32_t)(now_ms - link->ref_rx_local_ms);
            if (hdr.seq_counter > link->ref_seq && tx_delta < 0) {
                aura_crypto_zeroize(plain_tmp, sizeof(plain_tmp));
                link->rx_stale_drop++;
                set_rx_result(out_rx_result, AURA_RX_STALE_DROP);
                return STATUS_INVALID_ARGUMENT;
            }
            if ((rx_delta - tx_delta) > (int64_t)link->max_tx_age_ms) {
                aura_crypto_zeroize(plain_tmp, sizeof(plain_tmp));
                link->rx_stale_drop++;
                set_rx_result(out_rx_result, AURA_RX_STALE_DROP);
                return STATUS_INVALID_ARGUMENT;
            }
        }
    }

    /* Commit state ONLY after AEAD authentication AND freshness succeeded. */
    aura_replay_commit(&link->replay, hdr.session_epoch, hdr.seq_counter);
    link->last_valid_rx_ms = now_ms;
    link->has_valid_rx = 1u;
    link->link_lost = 0u;
    link->status = AURA_LINK_OK;
    link->rx_ok++;

    if (has_ts && (link->has_ts_ref == 0u || hdr.session_epoch > link->ref_epoch ||
                   (hdr.session_epoch == link->ref_epoch && hdr.seq_counter >= link->ref_seq))) {
        link->has_ts_ref = 1u;
        link->ref_epoch = hdr.session_epoch;
        link->ref_seq = hdr.seq_counter;
        link->ref_tx_uptime_ms = tx_ts;
        link->ref_rx_local_ms = now_ms;
    }

    *out_hdr = hdr;
    *out_payload_len = hdr.payload_len;
    if (hdr.payload_len > 0u) {
        memcpy(out_payload, plain_tmp, hdr.payload_len);
    }
    aura_crypto_zeroize(plain_tmp, sizeof(plain_tmp));
    set_rx_result(out_rx_result, AURA_RX_OK);
    return STATUS_OK;
}

/* ---- Typed payloads ---- */

void aura_rc_failsafe_defaults(AuraRcPayload* out) {
    if (out == NULL) {
        return;
    }
    out->elevon_left = 0;
    out->elevon_right = 0;
    out->throttle = 0u;
    out->mode = (uint8_t)AURA_MODE_FAILSAFE;
    out->armed = 0u;
    out->tx_uptime_ms = 0u;
}

Status aura_rc_validate(const AuraRcPayload* rc) {
    if (rc == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (rc->elevon_left < AURA_RC_AXIS_MIN || rc->elevon_left > AURA_RC_AXIS_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (rc->elevon_right < AURA_RC_AXIS_MIN || rc->elevon_right > AURA_RC_AXIS_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (rc->throttle > AURA_RC_THROTTLE_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (!is_valid_mode(rc->mode)) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (rc->armed > 1u) {
        return STATUS_INVALID_ARGUMENT;
    }
    return STATUS_OK;
}

Status aura_rc_encode(const AuraRcPayload* rc, uint8_t* out, size_t cap, size_t* out_len) {
    Status st;
    if (rc == NULL || out == NULL || out_len == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (cap < AURA_RC_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    st = aura_rc_validate(rc);
    if (st != STATUS_OK) {
        return st;
    }
    store_le16(out + 0u, (uint16_t)rc->elevon_left);
    store_le16(out + 2u, (uint16_t)rc->elevon_right);
    store_le16(out + 4u, rc->throttle);
    out[6] = rc->mode;
    out[7] = rc->armed;
    store_le32(out + 8u, rc->tx_uptime_ms);
    *out_len = AURA_RC_PAYLOAD_SIZE;
    return STATUS_OK;
}

Status aura_rc_decode(const uint8_t* in, size_t len, AuraRcPayload* out) {
    AuraRcPayload cand;
    Status st;
    if (in == NULL || out == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (len != AURA_RC_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    cand.elevon_left = (int16_t)load_le16(in + 0u);
    cand.elevon_right = (int16_t)load_le16(in + 2u);
    cand.throttle = load_le16(in + 4u);
    cand.mode = in[6];
    cand.armed = in[7];
    cand.tx_uptime_ms = load_le32(in + 8u);
    st = aura_rc_validate(&cand);
    if (st != STATUS_OK) {
        return st;
    }
    *out = cand;
    return STATUS_OK;
}

Status aura_telemetry_validate(const AuraTelemetryPayload* tel) {
    if (tel == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (tel->vbat_mv > AURA_TEL_VBAT_MV_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (tel->current_ma < AURA_TEL_CURRENT_MA_MIN || tel->current_ma > AURA_TEL_CURRENT_MA_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (tel->pitch_cdeg < AURA_TEL_PITCH_CDEG_MIN || tel->pitch_cdeg > AURA_TEL_PITCH_CDEG_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (tel->roll_cdeg < AURA_TEL_ROLL_CDEG_MIN || tel->roll_cdeg > AURA_TEL_ROLL_CDEG_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (tel->airspeed_cms > AURA_TEL_AIRSPEED_CMS_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (!is_valid_mode(tel->mode)) {
        return STATUS_INVALID_ARGUMENT;
    }
    if ((tel->flags & (uint8_t)(~AURA_TEL_FLAG_VALID_MASK)) != 0u) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (tel->rssi_dbm < AURA_TEL_RSSI_DBM_MIN || tel->rssi_dbm > AURA_TEL_RSSI_DBM_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    return STATUS_OK;
}

Status aura_telemetry_encode(const AuraTelemetryPayload* tel, uint8_t* out, size_t cap, size_t* out_len) {
    Status st;
    if (tel == NULL || out == NULL || out_len == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (cap < AURA_TELEMETRY_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    st = aura_telemetry_validate(tel);
    if (st != STATUS_OK) {
        return st;
    }
    store_le32(out + 0u, tel->uptime_ms);
    store_le16(out + 4u, tel->vbat_mv);
    store_le32(out + 6u, (uint32_t)tel->current_ma);
    store_le16(out + 10u, (uint16_t)tel->pitch_cdeg);
    store_le16(out + 12u, (uint16_t)tel->roll_cdeg);
    store_le16(out + 14u, tel->airspeed_cms);
    out[16] = tel->mode;
    out[17] = tel->flags;
    store_le16(out + 18u, (uint16_t)tel->rssi_dbm);
    *out_len = AURA_TELEMETRY_PAYLOAD_SIZE;
    return STATUS_OK;
}

Status aura_telemetry_decode(const uint8_t* in, size_t len, AuraTelemetryPayload* out) {
    AuraTelemetryPayload cand;
    Status st;
    if (in == NULL || out == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (len != AURA_TELEMETRY_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    cand.uptime_ms = load_le32(in + 0u);
    cand.vbat_mv = load_le16(in + 4u);
    cand.current_ma = (int32_t)load_le32(in + 6u);
    cand.pitch_cdeg = (int16_t)load_le16(in + 10u);
    cand.roll_cdeg = (int16_t)load_le16(in + 12u);
    cand.airspeed_cms = load_le16(in + 14u);
    cand.mode = in[16];
    cand.flags = in[17];
    cand.rssi_dbm = (int16_t)load_le16(in + 18u);
    st = aura_telemetry_validate(&cand);
    if (st != STATUS_OK) {
        return st;
    }
    *out = cand;
    return STATUS_OK;
}

Status aura_config_payload_validate(const AuraConfigPayload* cfg) {
    if (cfg == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (cfg->version != AURA_PROTO_CFG_VERSION) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (cfg->log_level > AURA_PROTO_CFG_LOG_MAX) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (cfg->diagnostic_period_ms < AURA_PROTO_CFG_DIAG_MIN_MS ||
        cfg->diagnostic_period_ms > AURA_PROTO_CFG_DIAG_MAX_MS) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (cfg->link_timeout_ms < AURA_PROTO_CFG_TIMEOUT_MIN_MS ||
        cfg->link_timeout_ms > AURA_PROTO_CFG_TIMEOUT_MAX_MS) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (cfg->reserved != 0u) {
        return STATUS_INVALID_ARGUMENT;
    }
    return STATUS_OK;
}

Status aura_config_payload_encode(const AuraConfigPayload* cfg, uint8_t* out, size_t cap, size_t* out_len) {
    Status st;
    if (cfg == NULL || out == NULL || out_len == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (cap < AURA_CONFIG_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    st = aura_config_payload_validate(cfg);
    if (st != STATUS_OK) {
        return st;
    }
    out[0] = cfg->version;
    out[1] = cfg->log_level;
    store_le16(out + 2u, cfg->diagnostic_period_ms);
    store_le16(out + 4u, cfg->link_timeout_ms);
    store_le16(out + 6u, cfg->reserved);
    *out_len = AURA_CONFIG_PAYLOAD_SIZE;
    return STATUS_OK;
}

Status aura_config_payload_decode(const uint8_t* in, size_t len, AuraConfigPayload* out) {
    AuraConfigPayload cand;
    Status st;
    if (in == NULL || out == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (len != AURA_CONFIG_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    cand.version = in[0];
    cand.log_level = in[1];
    cand.diagnostic_period_ms = load_le16(in + 2u);
    cand.link_timeout_ms = load_le16(in + 4u);
    cand.reserved = load_le16(in + 6u);
    st = aura_config_payload_validate(&cand);
    if (st != STATUS_OK) {
        return st;
    }
    *out = cand;
    return STATUS_OK;
}

Status aura_heartbeat_validate(const AuraHeartbeatPayload* hb) {
    if (hb == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (hb->link_state > (uint8_t)AURA_LINK_LOST || hb->reserved != 0u) {
        return STATUS_INVALID_ARGUMENT;
    }
    return STATUS_OK;
}

Status aura_heartbeat_encode(const AuraHeartbeatPayload* hb, uint8_t* out, size_t cap, size_t* out_len) {
    Status st;
    if (hb == NULL || out == NULL || out_len == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (cap < AURA_HEARTBEAT_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    st = aura_heartbeat_validate(hb);
    if (st != STATUS_OK) {
        return st;
    }
    store_le32(out + 0u, hb->uptime_ms);
    store_le16(out + 4u, hb->rx_ok_count);
    out[6] = hb->link_state;
    out[7] = hb->reserved;
    *out_len = AURA_HEARTBEAT_PAYLOAD_SIZE;
    return STATUS_OK;
}

Status aura_heartbeat_decode(const uint8_t* in, size_t len, AuraHeartbeatPayload* out) {
    AuraHeartbeatPayload cand;
    Status st;
    if (in == NULL || out == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (len != AURA_HEARTBEAT_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    cand.uptime_ms = load_le32(in + 0u);
    cand.rx_ok_count = load_le16(in + 4u);
    cand.link_state = in[6];
    cand.reserved = in[7];
    st = aura_heartbeat_validate(&cand);
    if (st != STATUS_OK) {
        return st;
    }
    *out = cand;
    return STATUS_OK;
}

Status aura_ack_validate(const AuraAckPayload* ack) {
    if (ack == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (!is_valid_msg_type(ack->acked_msg_type) || ack->reserved != 0u) {
        return STATUS_INVALID_ARGUMENT;
    }
    return STATUS_OK;
}

Status aura_ack_encode(const AuraAckPayload* ack, uint8_t* out, size_t cap, size_t* out_len) {
    Status st;
    if (ack == NULL || out == NULL || out_len == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (cap < AURA_ACK_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    st = aura_ack_validate(ack);
    if (st != STATUS_OK) {
        return st;
    }
    store_le32(out + 0u, ack->acked_seq);
    out[4] = ack->acked_msg_type;
    out[5] = ack->status_code;
    store_le16(out + 6u, ack->reserved);
    *out_len = AURA_ACK_PAYLOAD_SIZE;
    return STATUS_OK;
}

Status aura_ack_decode(const uint8_t* in, size_t len, AuraAckPayload* out) {
    AuraAckPayload cand;
    Status st;
    if (in == NULL || out == NULL) {
        return STATUS_NULL_POINTER;
    }
    if (len != AURA_ACK_PAYLOAD_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }
    cand.acked_seq = load_le32(in + 0u);
    cand.acked_msg_type = in[4];
    cand.status_code = in[5];
    cand.reserved = load_le16(in + 6u);
    st = aura_ack_validate(&cand);
    if (st != STATUS_OK) {
        return st;
    }
    *out = cand;
    return STATUS_OK;
}

Status aura_proto_send_rc(AuraTxSession* tx,
                          const AuraRcPayload* rc,
                          uint8_t flags,
                          uint8_t* out_frame,
                          size_t out_cap,
                          size_t* out_len) {
    uint8_t payload[AURA_RC_PAYLOAD_SIZE];
    size_t payload_len = 0u;
    Status st;

    st = aura_rc_encode(rc, payload, sizeof(payload), &payload_len);
    if (st != STATUS_OK) {
        return st;
    }
    st = aura_proto_encode_frame(tx, (uint8_t)AURA_MSG_RC_CMD, flags,
                                 payload, payload_len, out_frame, out_cap, out_len);
    aura_crypto_zeroize(payload, sizeof(payload));
    return st;
}
