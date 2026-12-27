#include "aura_crypto.h"
#include "aura_proto.h"
#include "aura_transport.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- Mock UART byte-stream transport ---- */
typedef struct MockUart {
    uint8_t tx_buf[1024];
    size_t tx_len;
    uint8_t rx_buf[1024];
    size_t rx_len;
    size_t rx_pos;
    size_t max_chunk; /* Simulates fragmented reads when > 0. */
    uint32_t clock_ms;
} MockUart;

static Status mock_uart_send(void* ctx, const uint8_t* data, size_t len, size_t* sent) {
    MockUart* u = (MockUart*)ctx;
    if (len > sizeof(u->tx_buf) - u->tx_len) {
        return STATUS_RESOURCE_BUSY;
    }
    memcpy(u->tx_buf + u->tx_len, data, len);
    u->tx_len += len;
    if (sent != NULL) {
        *sent = len;
    }
    return STATUS_OK;
}

static Status mock_uart_recv(void* ctx, uint8_t* buf, size_t cap, size_t* received) {
    MockUart* u = (MockUart*)ctx;
    size_t avail = u->rx_len - u->rx_pos;
    size_t take = avail;
    if (take > cap) {
        take = cap;
    }
    if (u->max_chunk > 0u && take > u->max_chunk) {
        take = u->max_chunk;
    }
    if (take > 0u) {
        memcpy(buf, u->rx_buf + u->rx_pos, take);
        u->rx_pos += take;
    }
    *received = take;
    return STATUS_OK;
}

static size_t mock_uart_poll(void* ctx) {
    MockUart* u = (MockUart*)ctx;
    return u->rx_len - u->rx_pos;
}

static uint32_t mock_uart_now_ms(void* ctx) {
    MockUart* u = (MockUart*)ctx;
    return u->clock_ms;
}

static const AuraTransportOps MOCK_UART_OPS = {
    .send = mock_uart_send,
    .recv = mock_uart_recv,
    .poll_rx_bytes = mock_uart_poll,
    .now_ms = mock_uart_now_ms
};

static void mock_uart_push_rx(MockUart* u, const uint8_t* data, size_t len) {
    assert(len <= sizeof(u->rx_buf) - u->rx_len);
    memcpy(u->rx_buf + u->rx_len, data, len);
    u->rx_len += len;
}

static void recompute_crc(uint8_t* frame, size_t frame_len) {
    uint16_t crc = aura_proto_crc16(frame, frame_len - AURA_PROTO_CRC_SIZE);
    frame[frame_len - 2u] = (uint8_t)(crc & 0xffu);
    frame[frame_len - 1u] = (uint8_t)((crc >> 8u) & 0xffu);
}

/* ---- Official RFC 8439 tests ---- */
static void test_rfc8439_vectors(void) {
    /* RFC 8439 Section 2.3.2: ChaCha20 block function test vector. */
    {
        static const uint8_t key[32] = {
            0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
            0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
            0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
            0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f
        };
        static const uint8_t nonce[12] = {
            0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x4a,
            0x00, 0x00, 0x00, 0x00
        };
        static const uint8_t expected_block[64] = {
            0x10, 0xf1, 0xe7, 0xe4, 0xd1, 0x3b, 0x59, 0x15,
            0x50, 0x0f, 0xdd, 0x1f, 0xa3, 0x20, 0x71, 0xc4,
            0xc7, 0xd1, 0xf4, 0xc7, 0x33, 0xc0, 0x68, 0x03,
            0x04, 0x22, 0xaa, 0x9a, 0xc3, 0xd4, 0x6c, 0x4e,
            0xd2, 0x82, 0x64, 0x46, 0x07, 0x9f, 0xaa, 0x09,
            0x14, 0xc2, 0xd7, 0x05, 0xd9, 0x8b, 0x02, 0xa2,
            0xb5, 0x12, 0x9c, 0xd1, 0xde, 0x16, 0x4e, 0xb9,
            0xcb, 0xd0, 0x83, 0xe8, 0xa2, 0x50, 0x3c, 0x4e
        };
        uint8_t out[64] = {0};
        assert(aura_chacha20_block(key, 1u, nonce, out) == STATUS_OK);
        assert(memcmp(out, expected_block, sizeof(expected_block)) == 0);
    }

    /* RFC 8439 Section 2.4.2: ChaCha20 encryption test vector. */
    {
        static const uint8_t key[32] = {
            0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
            0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
            0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
            0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f
        };
        static const uint8_t nonce[12] = {
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4a,
            0x00, 0x00, 0x00, 0x00
        };
        static const char pt[] =
            "Ladies and Gentlemen of the class of '99: If I could offer you "
            "only one tip for the future, sunscreen would be it.";
        static const uint8_t expected_ct[114] = {
            0x6e, 0x2e, 0x35, 0x9a, 0x25, 0x68, 0xf9, 0x80,
            0x41, 0xba, 0x07, 0x28, 0xdd, 0x0d, 0x69, 0x81,
            0xe9, 0x7e, 0x7a, 0xec, 0x1d, 0x43, 0x60, 0xc2,
            0x0a, 0x27, 0xaf, 0xcc, 0xfd, 0x9f, 0xae, 0x0b,
            0xf9, 0x1b, 0x65, 0xc5, 0x52, 0x47, 0x33, 0xab,
            0x8f, 0x59, 0x3d, 0xab, 0xcd, 0x62, 0xb3, 0x57,
            0x16, 0x39, 0xd6, 0x24, 0xe6, 0x51, 0x52, 0xab,
            0x8f, 0x53, 0x0c, 0x35, 0x9f, 0x08, 0x61, 0xd8,
            0x07, 0xca, 0x0d, 0xbf, 0x50, 0x0d, 0x6a, 0x61,
            0x56, 0xa3, 0x8e, 0x08, 0x8a, 0x22, 0xb6, 0x5e,
            0x52, 0xbc, 0x51, 0x4d, 0x16, 0xcc, 0xf8, 0x06,
            0x81, 0x8c, 0xe9, 0x1a, 0xb7, 0x79, 0x37, 0x36,
            0x5a, 0xf9, 0x0b, 0xbf, 0x74, 0xa3, 0x5b, 0xe6,
            0xb4, 0x0b, 0x8e, 0xed, 0xf2, 0x78, 0x5e, 0x42,
            0x87, 0x4d
        };
        uint8_t ct[114] = {0};
        uint8_t dec[114] = {0};
        assert(strlen(pt) == 114u);
        assert(aura_chacha20_xor(key, 1u, nonce, (const uint8_t*)pt, 114u, ct) == STATUS_OK);
        assert(memcmp(ct, expected_ct, 114u) == 0);
        assert(aura_chacha20_xor(key, 1u, nonce, ct, 114u, dec) == STATUS_OK);
        assert(memcmp(dec, pt, 114u) == 0);
        /* In-place XOR check. */
        assert(aura_chacha20_xor(key, 1u, nonce, dec, 114u, dec) == STATUS_OK);
        assert(memcmp(dec, expected_ct, 114u) == 0);
    }

    /* RFC 8439 Section 2.5.2: Poly1305 test vector. */
    {
        static const uint8_t key[32] = {
            0x85, 0xd6, 0xbe, 0x78, 0x57, 0x55, 0x6d, 0x33,
            0x7f, 0x44, 0x52, 0xfe, 0x42, 0xd5, 0x06, 0xa8,
            0x01, 0x03, 0x80, 0x8a, 0xfb, 0x0d, 0xb2, 0xfd,
            0x4a, 0xbf, 0xf6, 0xaf, 0x41, 0x49, 0xf5, 0x1b
        };
        static const char msg[] = "Cryptographic Forum Research Group";
        static const uint8_t expected_tag[16] = {
            0xa8, 0x06, 0x1d, 0xc1, 0x30, 0x51, 0x36, 0xc6,
            0xc2, 0x2b, 0x8b, 0xaf, 0x0c, 0x01, 0x27, 0xa9
        };
        uint8_t tag[16] = {0};
        assert(aura_poly1305_mac(key, (const uint8_t*)msg, strlen(msg), tag) == STATUS_OK);
        assert(memcmp(tag, expected_tag, 16u) == 0);
    }

    /* RFC 8439 Section 2.8.2: AEAD ChaCha20-Poly1305 test vector. */
    {
        static const uint8_t key[32] = {
            0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
            0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f,
            0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97,
            0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f
        };
        static const uint8_t nonce[12] = {
            0x07, 0x00, 0x00, 0x00, 0x40, 0x41, 0x42, 0x43,
            0x44, 0x45, 0x46, 0x47
        };
        static const uint8_t aad[12] = {
            0x50, 0x51, 0x52, 0x53, 0xc0, 0xc1, 0xc2, 0xc3,
            0xc4, 0xc5, 0xc6, 0xc7
        };
        static const char pt[] =
            "Ladies and Gentlemen of the class of '99: If I could offer you "
            "only one tip for the future, sunscreen would be it.";
        static const uint8_t expected_ct[114] = {
            0xd3, 0x1a, 0x8d, 0x34, 0x64, 0x8e, 0x60, 0xdb,
            0x7b, 0x86, 0xaf, 0xbc, 0x53, 0xef, 0x7e, 0xc2,
            0xa4, 0xad, 0xed, 0x51, 0x29, 0x6e, 0x08, 0xfe,
            0xa9, 0xe2, 0xb5, 0xa7, 0x36, 0xee, 0x62, 0xd6,
            0x3d, 0xbe, 0xa4, 0x5e, 0x8c, 0xa9, 0x67, 0x12,
            0x82, 0xfa, 0xfb, 0x69, 0xda, 0x92, 0x72, 0x8b,
            0x1a, 0x71, 0xde, 0x0a, 0x9e, 0x06, 0x0b, 0x29,
            0x05, 0xd6, 0xa5, 0xb6, 0x7e, 0xcd, 0x3b, 0x36,
            0x92, 0xdd, 0xbd, 0x7f, 0x2d, 0x77, 0x8b, 0x8c,
            0x98, 0x03, 0xae, 0xe3, 0x28, 0x09, 0x1b, 0x58,
            0xfa, 0xb3, 0x24, 0xe4, 0xfa, 0xd6, 0x75, 0x94,
            0x55, 0x85, 0x80, 0x8b, 0x48, 0x31, 0xd7, 0xbc,
            0x3f, 0xf4, 0xde, 0xf0, 0x8e, 0x4b, 0x7a, 0x9d,
            0xe5, 0x76, 0xd2, 0x65, 0x86, 0xce, 0xc6, 0x4b,
            0x61, 0x16
        };
        static const uint8_t expected_tag[16] = {
            0x1a, 0xe1, 0x0b, 0x59, 0x4f, 0x09, 0xe2, 0x6a,
            0x7e, 0x90, 0x2e, 0xcb, 0xd0, 0x60, 0x06, 0x91
        };
        uint8_t ct[114] = {0};
        uint8_t tag[16] = {0};
        uint8_t dec[114];
        memset(dec, 0xCC, sizeof(dec));

        assert(aura_aead_encrypt(key, nonce, aad, sizeof(aad),
                                 (const uint8_t*)pt, 114u, ct, tag) == STATUS_OK);
        assert(memcmp(ct, expected_ct, 114u) == 0);
        assert(memcmp(tag, expected_tag, 16u) == 0);

        /* Valid decrypt. */
        assert(aura_aead_decrypt(key, nonce, aad, sizeof(aad),
                                 ct, 114u, tag, dec) == STATUS_OK);
        assert(memcmp(dec, pt, 114u) == 0);

        /* Bad tag must NOT modify plaintext destination. */
        memset(dec, 0xAA, sizeof(dec));
        tag[0] ^= 0x01u;
        assert(aura_aead_decrypt(key, nonce, aad, sizeof(aad),
                                 ct, 114u, tag, dec) == STATUS_PERMISSION_DENIED);
        assert(dec[0] == 0xAAu && dec[113] == 0xAAu);

        /* Zero-length plaintext and AAD roundtrip. */
        assert(aura_aead_encrypt(key, nonce, NULL, 0u, NULL, 0u, NULL, tag) == STATUS_OK);
        assert(aura_aead_decrypt(key, nonce, NULL, 0u, NULL, 0u, tag, NULL) == STATUS_OK);
    }

    /* Constant-time equal & zeroize check. */
    {
        uint8_t a[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        uint8_t b[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        assert(aura_crypto_ct_equal(a, b, sizeof(a)) == 1);
        b[7] ^= 1u;
        assert(aura_crypto_ct_equal(a, b, sizeof(a)) == 0);
        assert(aura_crypto_ct_equal(NULL, b, sizeof(a)) == 0);
        aura_crypto_zeroize(a, sizeof(a));
        for (size_t i = 0u; i < sizeof(a); i++) {
            assert(a[i] == 0u);
        }
    }

    printf("[PASS] RFC 8439 ChaCha20, Poly1305, AEAD & crypto helpers\n");
}

static void test_crc16(void) {
    static const uint8_t check[] = "123456789";
    assert(aura_proto_crc16(check, 9u) == 0x29B1u);
    printf("[PASS] CRC-16/CCITT-FALSE standard vector (0x29B1)\n");
}

static void test_uart_roundtrip_all_channels(void) {
    static const uint8_t key[32] = {
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
        0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x01,
        0x12, 0x23, 0x34, 0x45, 0x56, 0x67, 0x78, 0x89,
        0x9a, 0xab, 0xbc, 0xcd, 0xde, 0xef, 0xf0, 0x02
    };
    AuraTxSession gc_tx, fc_tx;
    AuraLinkState fc_rx, gc_rx;
    MockUart uart;
    AuraTransport transport;
    AuraStreamFramer framer;
    uint8_t wire[AURA_PROTO_MAX_FRAME_SIZE];
    uint8_t encoded[AURA_TRANSPORT_MAX_ENCODED_SIZE];
    uint8_t rx_frame[AURA_PROTO_MAX_FRAME_SIZE];
    uint8_t plain[AURA_PROTO_MAX_PAYLOAD_SIZE];
    size_t wire_len = 0u, enc_len = 0u, rx_len = 0u, plain_len = 0u;
    AuraFrameHeader hdr;
    AuraRxResult rr = AURA_RX_BAD_ARGS;

    memset(&uart, 0, sizeof(uart));
    uart.max_chunk = 3u; /* Force heavy UART fragmentation. */
    uart.clock_ms = 1000u;
    transport.ops = &MOCK_UART_OPS;
    transport.ctx = &uart;
    aura_stream_framer_reset(&framer);

    assert(aura_tx_init(&gc_tx, AURA_ADDR_GC, AURA_ADDR_FC, key, 10u) == STATUS_OK);
    assert(aura_tx_init(&fc_tx, AURA_ADDR_FC, AURA_ADDR_GC, key, 20u) == STATUS_OK);
    assert(aura_link_init(&fc_rx, AURA_ADDR_FC, AURA_ADDR_GC, key, 1u, 500u, 1000u) == STATUS_OK);
    assert(aura_link_init(&gc_rx, AURA_ADDR_GC, AURA_ADDR_FC, key, 1u, 500u, 1000u) == STATUS_OK);
    assert(fc_rx.link_lost == 1u); /* Safe default before first valid packet. */

    /* Build GC->FC RC frame with noise prefix and corrupted frame before it. */
    {
        AuraRcPayload rc_in = { -250, 320, 650u, (uint8_t)AURA_MODE_STABILIZE, 1u, 1000u };
        AuraRcPayload rc_out;
        static const uint8_t noise[] = { 0xde, 0xad, 0x00, 0x01, 0x00, 0xff, 0x02, 0x00 };
        size_t sent = 0u;
        uint8_t got_frame = 0u;

        assert(aura_proto_send_rc(&gc_tx, &rc_in, AURA_FLAG_HAS_TIMESTAMP,
                                  wire, sizeof(wire), &wire_len) == STATUS_OK);
        assert(wire_len == (AURA_PROTO_OVERHEAD + AURA_RC_PAYLOAD_SIZE));
        assert(aura_cobs_encode_delimited(wire, wire_len, encoded, sizeof(encoded), &enc_len) == STATUS_OK);

        mock_uart_push_rx(&uart, noise, sizeof(noise));
        assert(aura_transport_send(&transport, encoded, enc_len, &sent) == STATUS_OK);
        assert(sent == enc_len);
        mock_uart_push_rx(&uart, uart.tx_buf, uart.tx_len);

        while (aura_transport_poll_rx_bytes(&transport) > 0u) {
            uint8_t chunk[8];
            size_t recvd = 0u;
            assert(aura_transport_recv(&transport, chunk, sizeof(chunk), &recvd) == STATUS_OK);
            for (size_t i = 0u; i < recvd; i++) {
                uint8_t ready = 0u;
                assert(aura_stream_framer_feed(&framer, chunk[i], rx_frame, sizeof(rx_frame),
                                               &rx_len, &ready) == STATUS_OK);
                if (ready != 0u) {
                    uint32_t now_ms = 0u;
                    assert(aura_transport_now_ms(&transport, &now_ms) == 1u);
                    assert(aura_proto_decode_frame(&fc_rx, rx_frame, rx_len, now_ms,
                                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
                    assert(rr == AURA_RX_OK);
                    assert(hdr.msg_type == (uint8_t)AURA_MSG_RC_CMD);
                    assert(aura_rc_decode(plain, plain_len, &rc_out) == STATUS_OK);
                    assert(rc_out.elevon_left == rc_in.elevon_left);
                    assert(rc_out.elevon_right == rc_in.elevon_right);
                    assert(rc_out.throttle == rc_in.throttle);
                    assert(rc_out.mode == rc_in.mode);
                    assert(rc_out.armed == rc_in.armed);
                    assert(rc_out.tx_uptime_ms == rc_in.tx_uptime_ms);
                    got_frame = 1u;
                }
            }
        }
        assert(got_frame == 1u);
        assert(fc_rx.link_lost == 0u);
        assert(fc_rx.status == AURA_LINK_OK);
        assert(framer.dropped_frames > 0u);
    }

    /* Telemetry FC->GC. */
    {
        AuraTelemetryPayload tel_in = { 5000u, 11400u, 8500, -120, 340, 1850u,
                                        (uint8_t)AURA_MODE_STABILIZE,
                                        AURA_TEL_FLAG_ARMED | AURA_TEL_FLAG_GPS_FIX, -78 };
        AuraTelemetryPayload tel_out;
        uint8_t payload[AURA_TELEMETRY_PAYLOAD_SIZE];
        size_t plen = 0u;
        assert(aura_telemetry_encode(&tel_in, payload, sizeof(payload), &plen) == STATUS_OK);
        assert(aura_proto_encode_frame(&fc_tx, (uint8_t)AURA_MSG_TELEMETRY,
                                       AURA_FLAG_HAS_TIMESTAMP, payload, plen,
                                       wire, sizeof(wire), &wire_len) == STATUS_OK);
        assert(aura_proto_decode_frame(&gc_rx, wire, wire_len, 1050u,
                                       &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
        assert(aura_telemetry_decode(plain, plain_len, &tel_out) == STATUS_OK);
        assert(tel_out.vbat_mv == 11400u && tel_out.current_ma == 8500 && tel_out.rssi_dbm == -78);
    }

    /* Config GC->FC. */
    {
        AuraConfigPayload cfg_in = { AURA_PROTO_CFG_VERSION, 2u, 1000u, 500u, 0u };
        AuraConfigPayload cfg_out;
        uint8_t payload[AURA_CONFIG_PAYLOAD_SIZE];
        size_t plen = 0u;
        assert(aura_config_payload_encode(&cfg_in, payload, sizeof(payload), &plen) == STATUS_OK);
        assert(aura_proto_encode_frame(&gc_tx, (uint8_t)AURA_MSG_CONFIG, AURA_FLAG_REQ_ACK,
                                       payload, plen, wire, sizeof(wire), &wire_len) == STATUS_OK);
        assert(aura_proto_decode_frame(&fc_rx, wire, wire_len, 1100u,
                                       &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
        assert(hdr.flags == AURA_FLAG_REQ_ACK);
        assert(aura_config_payload_decode(plain, plain_len, &cfg_out) == STATUS_OK);
        assert(cfg_out.diagnostic_period_ms == 1000u && cfg_out.link_timeout_ms == 500u);
    }

    /* Heartbeat + ACK. */
    {
        AuraHeartbeatPayload hb_in = { 5100u, 42u, (uint8_t)AURA_LINK_OK, 0u };
        AuraHeartbeatPayload hb_out;
        AuraAckPayload ack_in = { 2u, (uint8_t)AURA_MSG_CONFIG, (uint8_t)STATUS_OK, 0u };
        AuraAckPayload ack_out;
        uint8_t payload[8];
        size_t plen = 0u;

        assert(aura_heartbeat_encode(&hb_in, payload, sizeof(payload), &plen) == STATUS_OK);
        assert(aura_proto_encode_frame(&gc_tx, (uint8_t)AURA_MSG_HEARTBEAT,
                                       AURA_FLAG_HAS_TIMESTAMP, payload, plen,
                                       wire, sizeof(wire), &wire_len) == STATUS_OK);
        assert(aura_proto_decode_frame(&fc_rx, wire, wire_len, 1150u,
                                       &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
        assert(aura_heartbeat_decode(plain, plain_len, &hb_out) == STATUS_OK);
        assert(hb_out.rx_ok_count == 42u);

        assert(aura_ack_encode(&ack_in, payload, sizeof(payload), &plen) == STATUS_OK);
        assert(aura_proto_encode_frame(&fc_tx, (uint8_t)AURA_MSG_ACK, AURA_FLAG_IS_ACK,
                                       payload, plen, wire, sizeof(wire), &wire_len) == STATUS_OK);
        assert(aura_proto_decode_frame(&gc_rx, wire, wire_len, 1160u,
                                       &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
        assert(aura_ack_decode(plain, plain_len, &ack_out) == STATUS_OK);
        assert(ack_out.acked_seq == 2u && ack_out.acked_msg_type == (uint8_t)AURA_MSG_CONFIG);
    }

    aura_tx_zeroize(&gc_tx);
    aura_tx_zeroize(&fc_tx);
    aura_link_zeroize(&fc_rx);
    aura_link_zeroize(&gc_rx);
    printf("[PASS] Fragmented mock UART COBS roundtrip (RC, telemetry, config, HB, ACK)\n");
}

static void test_tamper_and_reflection(void) {
    static const uint8_t key[32] = { 0x42 };
    AuraTxSession gc_tx, fc_tx;
    AuraLinkState fc_rx;
    uint8_t wire[AURA_PROTO_MAX_FRAME_SIZE];
    uint8_t copy[AURA_PROTO_MAX_FRAME_SIZE];
    uint8_t plain[AURA_PROTO_MAX_PAYLOAD_SIZE];
    AuraFrameHeader hdr;
    size_t wire_len = 0u, plain_len = 0u;
    AuraRxResult rr = AURA_RX_OK;
    AuraRcPayload rc = { 100, -100, 300u, (uint8_t)AURA_MODE_MANUAL, 1u, 100u };

    assert(aura_tx_init(&gc_tx, AURA_ADDR_GC, AURA_ADDR_FC, key, 1u) == STATUS_OK);
    assert(aura_tx_init(&fc_tx, AURA_ADDR_FC, AURA_ADDR_GC, key, 1u) == STATUS_OK);
    assert(aura_link_init(&fc_rx, AURA_ADDR_FC, AURA_ADDR_GC, key, 1u, 500u, 0u) == STATUS_OK);

    assert(aura_proto_send_rc(&gc_tx, &rc, AURA_FLAG_HAS_TIMESTAMP,
                              wire, sizeof(wire), &wire_len) == STATUS_OK);

    memset(plain, 0x55, sizeof(plain));
    memset(&hdr, 0x55, sizeof(hdr));

    /* 1. Outer CRC bit flip (without recomputing CRC). */
    memcpy(copy, wire, wire_len);
    copy[wire_len - 1u] ^= 0x01u;
    assert(aura_proto_decode_frame(&fc_rx, copy, wire_len, 10u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_IO_ERROR);
    assert(rr == AURA_RX_CRC_ERR);
    assert(fc_rx.rx_crc_err == 1u);

    /* 2. Header (AAD) bit flip WITH valid recomputed CRC -> must fail AEAD auth! */
    memcpy(copy, wire, wire_len);
    copy[4] ^= AURA_FLAG_REQ_ACK; /* flags byte in AAD */
    recompute_crc(copy, wire_len);
    assert(aura_proto_decode_frame(&fc_rx, copy, wire_len, 10u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_AUTH_FAIL);

    /* 3. Ciphertext bit flip WITH valid recomputed CRC -> must fail AEAD auth! */
    memcpy(copy, wire, wire_len);
    copy[AURA_PROTO_HEADER_SIZE] ^= 0x80u;
    recompute_crc(copy, wire_len);
    assert(aura_proto_decode_frame(&fc_rx, copy, wire_len, 10u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_AUTH_FAIL);

    /* 4. Poly1305 tag bit flip WITH valid recomputed CRC -> must fail AEAD auth! */
    memcpy(copy, wire, wire_len);
    copy[AURA_PROTO_HEADER_SIZE + AURA_RC_PAYLOAD_SIZE] ^= 0x04u;
    recompute_crc(copy, wire_len);
    assert(aura_proto_decode_frame(&fc_rx, copy, wire_len, 10u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_AUTH_FAIL);

    /* Verify destination untouched and replay state still uninitialized after all failures. */
    assert(plain[0] == 0x55u && hdr.seq_counter == 0x55555555u);
    assert(fc_rx.replay.initialized == 0u);
    assert(fc_rx.rx_auth_fail == 3u);
    assert(fc_rx.rx_ok == 0u);

    /* 5. Reflected packet (FC->GC fed into FC receiver expecting GC->FC). */
    assert(aura_proto_send_rc(&fc_tx, &rc, AURA_FLAG_HAS_TIMESTAMP,
                              copy, sizeof(copy), &wire_len) == STATUS_OK);
    assert(aura_proto_decode_frame(&fc_rx, copy, wire_len, 20u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_ADDR_ERR);
    assert(fc_rx.rx_addr_err == 1u);

    printf("[PASS] Tamper (CRC/AAD/ciphertext/tag) & reflection rejection\n");
}

static void test_replay_window_and_epoch_reboot(void) {
    static const uint8_t key[32] = { 0x77, 0x88, 0x99 };
    AuraTxSession gc_tx, reboot_tx, old_tx;
    AuraLinkState fc_rx;
    uint8_t frames[70][AURA_PROTO_MAX_FRAME_SIZE];
    size_t flens[70];
    uint8_t forged[AURA_PROTO_MAX_FRAME_SIZE];
    uint8_t plain[AURA_PROTO_MAX_PAYLOAD_SIZE];
    AuraFrameHeader hdr;
    size_t plain_len = 0u;
    AuraRxResult rr = AURA_RX_OK;
    AuraRcPayload rc = { 0, 0, 0u, (uint8_t)AURA_MODE_MANUAL, 0u, 0u };

    assert(aura_tx_init(&gc_tx, AURA_ADDR_GC, AURA_ADDR_FC, key, 5u) == STATUS_OK);
    assert(aura_link_init(&fc_rx, AURA_ADDR_FC, AURA_ADDR_GC, key, 5u, 500u, 0u) == STATUS_OK);

    /* Generate 70 consecutive frames (seq 1..70). */
    for (int i = 0; i < 70; i++) {
        rc.tx_uptime_ms = (uint32_t)(i * 20);
        assert(aura_proto_send_rc(&gc_tx, &rc, AURA_FLAG_HAS_TIMESTAMP,
                                  frames[i], sizeof(frames[i]), &flens[i]) == STATUS_OK);
    }

    /* Accept seq 1 (index 0). */
    assert(aura_proto_decode_frame(&fc_rx, frames[0], flens[0], 10u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
    assert(hdr.seq_counter == 1u);

    /* Exact duplicate seq 1 rejected. */
    assert(aura_proto_decode_frame(&fc_rx, frames[0], flens[0], 12u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_REPLAY_DROP);

    /* Jump ahead to seq 70 (index 69). */
    assert(aura_proto_decode_frame(&fc_rx, frames[69], flens[69], 100u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
    assert(hdr.seq_counter == 70u);

    /* seq 6 (index 5) is diff = 64 -> outside 64-pkt window -> rejected. */
    assert(aura_proto_decode_frame(&fc_rx, frames[5], flens[5], 101u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_REPLAY_DROP);

    /* seq 7 (index 6) is diff = 63 -> edge of window -> accepted once, then rejected. */
    assert(aura_proto_decode_frame(&fc_rx, frames[6], flens[6], 102u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
    assert(hdr.seq_counter == 7u);
    assert(aura_proto_decode_frame(&fc_rx, frames[6], flens[6], 103u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_REPLAY_DROP);

    /* Out-of-order seq 68 (index 67) accepted once, rejected second time. */
    assert(aura_proto_decode_frame(&fc_rx, frames[67], flens[67], 104u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
    assert(aura_proto_decode_frame(&fc_rx, frames[67], flens[67], 105u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_REPLAY_DROP);

    /* Forged higher epoch (epoch=999) with bad tag must NOT advance max_epoch or corrupt window! */
    memcpy(forged, frames[68], flens[68]);
    forged[7] = 0xe7u;
    forged[8] = 0x03u;
    forged[9] = 0x00u;
    forged[10] = 0x00u;
    recompute_crc(forged, flens[68]);
    assert(aura_proto_decode_frame(&fc_rx, forged, flens[68], 110u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_AUTH_FAIL);
    assert(fc_rx.replay.max_epoch == 5u);
    assert(fc_rx.replay.max_seq == 70u);

    /* Valid older epoch (epoch=4) rejected. */
    assert(aura_tx_init(&old_tx, AURA_ADDR_GC, AURA_ADDR_FC, key, 4u) == STATUS_OK);
    assert(aura_proto_send_rc(&old_tx, &rc, 0u, forged, sizeof(forged), &plain_len) == STATUS_OK);
    assert(aura_proto_decode_frame(&fc_rx, forged, plain_len, 115u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_EPOCH_DROP);

    /* Valid higher epoch (epoch=6, seq=1) accepted and resets replay window! */
    assert(aura_tx_init(&reboot_tx, AURA_ADDR_GC, AURA_ADDR_FC, key, 6u) == STATUS_OK);
    assert(aura_proto_send_rc(&reboot_tx, &rc, AURA_FLAG_HAS_TIMESTAMP,
                              forged, sizeof(forged), &plain_len) == STATUS_OK);
    assert(aura_proto_decode_frame(&fc_rx, forged, plain_len, 120u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
    assert(fc_rx.replay.max_epoch == 6u);
    assert(fc_rx.replay.max_seq == 1u);

    /* Previous epoch frame (seq 69 from epoch 5) now rejected as old epoch. */
    assert(aura_proto_decode_frame(&fc_rx, frames[68], flens[68], 125u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_PERMISSION_DENIED);
    assert(rr == AURA_RX_EPOCH_DROP);

    /* Sequence exhaustion refuses to wrap (never reuse nonce). */
    gc_tx.next_seq = UINT32_MAX;
    assert(aura_proto_send_rc(&gc_tx, &rc, 0u, forged, sizeof(forged), &plain_len) == STATUS_OK);
    assert(gc_tx.exhausted == 1u);
    assert(aura_proto_send_rc(&gc_tx, &rc, 0u, forged, sizeof(forged), &plain_len) == STATUS_RESOURCE_UNAVAILABLE);

    printf("[PASS] 64-packet sliding replay window, epoch reboot, and nonce wrap guard\n");
}

static void test_failsafe_freshness_and_validation(void) {
    static const uint8_t key[32] = { 0xaa, 0xbb, 0xcc };
    AuraTxSession gc_tx;
    AuraLinkState fc_rx;
    uint8_t wire[AURA_PROTO_MAX_FRAME_SIZE];
    uint8_t plain[AURA_PROTO_MAX_PAYLOAD_SIZE];
    size_t wire_len = 0u, plain_len = 0u;
    AuraFrameHeader hdr;
    AuraRxResult rr = AURA_RX_OK;
    AuraRcPayload rc;

    assert(aura_tx_init(&gc_tx, AURA_ADDR_GC, AURA_ADDR_FC, key, 1u) == STATUS_OK);
    assert(aura_link_init(&fc_rx, AURA_ADDR_FC, AURA_ADDR_GC, key, 1u, 300u, 1000u) == STATUS_OK);
    aura_link_set_freshness_limit(&fc_rx, 250u);

    /* Failsafe defaults are neutral, zero throttle, disarmed. */
    aura_rc_failsafe_defaults(&rc);
    assert(aura_rc_validate(&rc) == STATUS_OK);
    assert(rc.elevon_left == 0 && rc.elevon_right == 0 && rc.throttle == 0u);
    assert(rc.mode == (uint8_t)AURA_MODE_FAILSAFE && rc.armed == 0u);

    /* Before first packet -> link_lost == 1. */
    assert(aura_link_update(&fc_rx, 1100u) == 1u);
    assert(fc_rx.status == AURA_LINK_INIT);
    assert(aura_link_update(&fc_rx, 1300u) == 1u);
    assert(fc_rx.status == AURA_LINK_LOST);

    /* Valid packet brings link UP. */
    rc.tx_uptime_ms = 5000u;
    assert(aura_proto_send_rc(&gc_tx, &rc, AURA_FLAG_HAS_TIMESTAMP,
                              wire, sizeof(wire), &wire_len) == STATUS_OK);
    assert(aura_proto_decode_frame(&fc_rx, wire, wire_len, 1350u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
    assert(aura_link_update(&fc_rx, 1649u) == 0u);
    assert(fc_rx.status == AURA_LINK_OK);

    /* Delayed/stale packet (local clock +400ms, tx clock only +20ms -> delta 380 > 250ms). */
    rc.tx_uptime_ms = 5020u;
    assert(aura_proto_send_rc(&gc_tx, &rc, AURA_FLAG_HAS_TIMESTAMP,
                              wire, sizeof(wire), &wire_len) == STATUS_OK);
    assert(aura_proto_decode_frame(&fc_rx, wire, wire_len, 1750u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_INVALID_ARGUMENT);
    assert(rr == AURA_RX_STALE_DROP);
    assert(fc_rx.rx_stale_drop == 1u);

    /* Link timeout transitions to LOST. */
    assert(aura_link_update(&fc_rx, 1650u) == 1u);
    assert(fc_rx.status == AURA_LINK_LOST);

    /* Fresh valid packet recovers link to OK. */
    rc.tx_uptime_ms = 5500u;
    assert(aura_proto_send_rc(&gc_tx, &rc, AURA_FLAG_HAS_TIMESTAMP,
                              wire, sizeof(wire), &wire_len) == STATUS_OK);
    assert(aura_proto_decode_frame(&fc_rx, wire, wire_len, 1850u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_OK);
    assert(fc_rx.link_lost == 0u && fc_rx.status == AURA_LINK_OK);

    /* Invalid version, oversized length, bad flags, out-of-range RC, NULLs, small buffers. */
    wire[2] = 99u; /* bad version */
    assert(aura_proto_decode_frame(&fc_rx, wire, wire_len, 1860u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_INVALID_ARGUMENT);
    assert(rr == AURA_RX_FORMAT_ERR);

    wire[2] = AURA_PROTO_VERSION;
    wire[15] = 200u; /* oversized payload_len */
    assert(aura_proto_decode_frame(&fc_rx, wire, wire_len, 1860u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_INVALID_ARGUMENT);
    assert(rr == AURA_RX_FORMAT_ERR);

    {
        AuraRcPayload bad_rc = { 1001, 0, 0u, 0u, 0u, 0u };
        assert(aura_rc_validate(&bad_rc) == STATUS_INVALID_ARGUMENT);
        bad_rc.elevon_left = -1001;
        assert(aura_rc_validate(&bad_rc) == STATUS_INVALID_ARGUMENT);
        bad_rc.elevon_left = 0;
        bad_rc.throttle = 1001u;
        assert(aura_rc_validate(&bad_rc) == STATUS_INVALID_ARGUMENT);
        bad_rc.throttle = 0u;
        bad_rc.armed = 2u;
        assert(aura_rc_validate(&bad_rc) == STATUS_INVALID_ARGUMENT);
        bad_rc.armed = 0u;
        bad_rc.mode = 99u;
        assert(aura_rc_validate(&bad_rc) == STATUS_INVALID_ARGUMENT);
        assert(aura_rc_encode(&bad_rc, plain, sizeof(plain), &plain_len) == STATUS_INVALID_ARGUMENT);
    }

    assert(aura_proto_encode_frame(NULL, (uint8_t)AURA_MSG_RC_CMD, 0u, NULL, 0u,
                                   wire, sizeof(wire), &wire_len) == STATUS_NULL_POINTER);
    assert(aura_proto_encode_frame(&gc_tx, (uint8_t)AURA_MSG_RC_CMD, 0u, NULL, 0u,
                                   wire, 10u, &wire_len) == STATUS_INVALID_ARGUMENT);
    assert(aura_proto_decode_frame(NULL, wire, wire_len, 0u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_NULL_POINTER);
    assert(aura_proto_decode_frame(&fc_rx, NULL, wire_len, 0u,
                                   &hdr, plain, sizeof(plain), &plain_len, &rr) == STATUS_NULL_POINTER);

    printf("[PASS] Failsafe timeout/recovery, freshness, and bounds/NULL validation\n");
}

int main(void) {
    test_rfc8439_vectors();
    test_crc16();
    test_uart_roundtrip_all_channels();
    test_tamper_and_reflection();
    test_replay_window_and_epoch_reboot();
    test_failsafe_freshness_and_validation();
    printf("ALL AURA_PROTO TESTS PASSED\n");
    return 0;
}
