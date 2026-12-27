# RC Link Threat Model — Aura Falco (868 MHz Control & Telemetry)

> **Asana tasks covered:** `1220629871256241` (RC link threat model) & `1219701456547273` (encrypted communication layer)  
> **Implementation:** [`common/inc/aura_crypto.h`](../../common/inc/aura_crypto.h), [`common/src/aura_crypto.c`](../../common/src/aura_crypto.c), [`common/inc/aura_transport.h`](../../common/inc/aura_transport.h), [`common/inc/aura_proto.h`](../../common/inc/aura_proto.h), [`common/src/aura_proto.c`](../../common/src/aura_proto.c)

---

## 1. Scope & Assets

The RC/telemetry link connects **Ground Control (GC, node `0x01`, Raspberry Pi 5)** and the **Flight Controller (FC, node `0x02`, Seeed Studio XIAO RP2350)** over a modular **868 MHz** transceiver (UART or SPI adapter, e.g., SX1262 / SX1276). Optional node `0x03` is reserved for the airborne AV unit.

### Protected assets
- **Control authority** (`AURA_MSG_RC_CMD`): elevons, throttle, flight mode, arm/disarm state.
- **Configuration** (`AURA_MSG_CONFIG`): logging level, diagnostic period, failsafe link timeout.
- **Telemetry integrity & privacy** (`AURA_MSG_TELEMETRY`): battery voltage/current, attitude, airspeed, mode, flags, RSSI (note: GPS coordinates, if added later, must stay encrypted to avoid leaking launch/aircraft position).
- **Pre-shared symmetric keys** (256-bit ChaCha20-Poly1305 PSK) and **monotonic session epoch** counter.
- **Safety invariant**: physical aircraft must enter a predictable failsafe state on sustained link loss or active attack rather than executing forged, stale, or out-of-range commands.

---

## 2. Explicit Distinction: CRC ≠ Cryptographic Security

| Mechanism | Purpose | Defends against | Does **NOT** defend against |
|---|---|---|---|
| **CRC-16/CCITT-FALSE** (2 B outer trailer) | Fast link-layer pre-filter | Accidental RF noise, bit errors, UART glitches | Forgery, spoofing, intentional tampering, replay, eavesdropping |
| **ChaCha20-Poly1305 AEAD** (128-bit tag + 256-bit key) | Confidentiality + authenticity + integrity | Forgery, spoofing, header/payload/tag tampering, eavesdropping | RF jamming / physical denial-of-service, key extraction from physical device |
| **Epoch + 64-packet sliding window + nonce binding** | Freshness & replay resistance | Duplicate replay, delayed old frames, cross-direction reflection, post-reboot nonce reuse | Live RF jamming, compromise of the active PSK |

> **Rule:** CRC-16 failure drops a frame early (`rx_crc_err`) to save CPU cycles. Passing CRC-16 grants **zero** trust — every frame must still pass address binding, epoch/replay checks, and constant-time Poly1305 verification before decrypting or updating state.

---

## 3. Security Goals

1. **Authenticity**: Only a peer holding the valid 256-bit PSK can produce accepted RC, telemetry, config, heartbeat, or ACK frames.
2. **Integrity**: Any single-bit modification to header fields (AAD), ciphertext, or authentication tag is rejected before plaintext is exposed.
3. **Confidentiality**: Payloads are encrypted with RFC 8439 ChaCha20.
4. **Anti-replay & direction binding**: Replayed, out-of-window, or reflected frames (e.g., FC→GC echoed back to FC) are rejected.
5. **Deterministic safety (failsafe)**: Link silence, sustained jamming, or continuous invalid frames trigger `AURA_LINK_LOST` and safe actuator defaults within `link_timeout_ms`.
6. **Constrained-target discipline**: Pure C11, zero heap allocation, portable 32-bit math (no `__uint128_t`), minimal wire overhead for EU868 duty-cycle budgets (RC frame = **46 bytes** total on wire).

---

## 4. Constraints & Non-Goals

- **MCU**: XIAO RP2350 (3.3 V logic, limited SRAM/flash; no external HSM currently fitted).
- **Spectrum**: EU868 / Poland UKE (ERC 70-03) duty-cycle and power limits (1% @ 25 mW in most sub-bands, 10% @ 500 mW in 869.4–869.65 MHz). Frame overhead must stay compact.
- **No dynamic memory**: No `malloc`/`calloc`/`free` inside `common/`.
- **No dynamic PKI / TLS**: Too heavy for 868 MHz narrowband airtime and unnecessary for a single-operator paired aircraft.
- **Out of scope for protocol layer**: Physical RF jamming resilience (requires FHSS/diversity/regulatory margins + failsafe), tamper-proof flash readout protection (requires RP2350 OTP/secure boot setup), and broadband AV link security (handled separately by OpenHD/WFB-ng/WebRTC/SRT).

---

## 5. Threat Matrix & Mitigations

| ID | Threat | Likelihood | Impact | Mitigation in `aura_proto` / `aura_crypto` | Residual Risk / Next Action |
|---|---|---|---|---|---|
| **T1** | **Command spoofing** (attacker transmits fake RC/config frames) | Medium | Critical | 256-bit ChaCha20-Poly1305 AEAD; header (version, msg_type, flags, src/dst, epoch, seq, len) authenticated as AAD; strict `src_addr`/`dst_addr` check | Key compromise enables spoofing → see Section 7 (provisioning & zeroize). |
| **T2** | **Replay attack** (capture valid `ARM`/throttle frame and retransmit later) | High | Critical | Monotonic `session_epoch` + 32-bit `seq_counter` + 64-packet `uint64_t` sliding replay bitmap + optional relative `tx_uptime_ms` freshness check (`max_tx_age_ms`) | First frame after long silence still needs persistent epoch on reboot (see Section 8). |
| **T3** | **Reflection attack** (echo valid FC→GC frame back to FC or vice versa) | Medium | High | 96-bit nonce includes `src_addr`, `dst_addr`, `msg_type`, `version`; RX strictly enforces `src == expected_peer && dst == local` | Mitigated (also consider separate directional keys `K_GC2FC` / `K_FC2GC` in v2). |
| **T4** | **Frame tampering** (bit flips on header, ciphertext, tag, or length) | Medium | Critical | Constant-time Poly1305 verify *before* decryption; unverified plaintext never copied to caller; replay/epoch state and `last_valid_rx_ms` never mutated on failure | Mitigated. |
| **T5** | **Forged high-epoch DoS** (attacker sends fake `epoch=UINT32_MAX` to lock out GC) | Medium | High | Candidate epoch advance is checked read-only before AEAD and committed **only after** Poly1305 verification succeeds | Mitigated. |
| **T6** | **Accidental RF/UART interference & corruption** | High | Medium | COBS byte-stream framing (`AuraStreamFramer`) resyncs on `0x00`; CRC-16/CCITT-FALSE pre-filters corrupted frames cheaply | Sustained heavy noise becomes T7 (link loss). |
| **T7** | **Link loss / intentional RF jamming** | High | High | `AuraLinkState` monotonic timeout tracker transitions to `AURA_LINK_LOST` and safe defaults (`aura_rc_failsafe_defaults`: neutral elevons, throttle `0`, `MODE_FAILSAFE`, `armed=0`) | Fixed-wing flight-controller logic must decide glide/RTL/motor-cut profile in flight tests. |
| **T8** | **Malformed/out-of-range payload** (DoS, integer overflow, actuator hard-over) | Medium | High | Explicit LE codecs (zero struct-padding casts), strict integer permille bounds (`elevon ±1000`, `throttle 0..1000`, `armed ∈ {0,1}`, valid modes/flags), no floats/NaN | Mitigated. |
| **T9** | **Device takeover / stolen GC or FC flash dump** | Low–Med | Critical | `aura_crypto_zeroize` wipes session keys from RAM on teardown; no keys committed to git | Needs RP2350 OTP/readout lock + encrypted key storage on RPi 5 (e.g., restricted root-only `0600` file or hardware token). |
| **T10** | **Nonce reuse after reboot or counter wrap** | High (if unmitigated) | Critical | TX refuses to wrap `seq_counter` past `UINT32_MAX` (`exhausted=1`, returns `STATUS_RESOURCE_UNAVAILABLE`); `session_epoch` separates boots | **MUST** implement persistent monotonic epoch storage in flash/FRAM before flight! |

---

## 6. Wire Overhead & 868 MHz Airtime Snapshot

| Message | Payload (B) | Header + Tag + CRC (B) | Raw Wire (B) | COBS UART (max B) |
|---|---:|---:|---:|---:|
| `RC_CMD` | 12 | 34 | **46** | 48 |
| `TELEMETRY` | 20 | 34 | **54** | 56 |
| `CONFIG` | 8 | 34 | **42** | 44 |
| `HEARTBEAT` | 8 | 34 | **42** | 44 |
| `ACK` | 8 | 34 | **42** | 44 |
| Max frame | 128 | 34 | **162** | 164 |

Header = 16 B (`magic[2], version, msg_type, flags, src, dst, epoch[4], seq[4], payload_len`).  
Trailer = 16 B Poly1305 tag + 2 B CRC-16/CCITT-FALSE.

---

## 7. Key Provisioning & Handling

1. **Generation**: Generate a unique 256-bit (32-byte) CSPRNG key per aircraft–GC pair offline (e.g., `openssl rand -hex 32` or OS CSPRNG). **Never** hardcode default keys in firmware or commit keys to git.
2. **Directional keys (recommended upgrade)**: Current API supports independent `AuraTxSession` / `AuraLinkState` keys per direction — provisioning distinct `K_GC2FC` and `K_FC2GC` adds defense-in-depth on top of `src_addr`/`dst_addr` nonce separation.
3. **Storage**:
   - **GC (RPi 5)**: Store in root-only file (`chmod 0600`) outside the repo; wipe working buffers with `aura_crypto_zeroize()`.
   - **FC (RP2350)**: Store in dedicated protected flash/OTP region (enable RP2350 secure boot / debug lock for field units).
4. **Rotation**: Rotate keys by provisioning a new PSK and resetting `session_epoch` to `1` on both endpoints together (or after any suspected device compromise or `seq_counter` exhaustion).

---

## 8. Reboot Nonce Persistence & Epoch Strategy

ChaCha20-Poly1305 breaks catastrophically if a `(key, nonce)` pair is ever reused. Because the nonce is:

```text
src_addr(1) || dst_addr(1) || msg_type(1) || version(1) || session_epoch(4 LE) || seq_counter(4 LE)
```

every transmitter **must** guarantee a strictly increasing `session_epoch` across resets/power cycles:

- **GC (RPi 5)**: Persist `session_epoch` in an atomic file (`write temp -> fsync -> rename`) before sending the first frame after boot, incrementing by `+1` on every startup.
- **FC (RP2350)**: Store `session_epoch` in a wear-leveled flash log (e.g., ring of 32-bit slots across two 4 KB sectors, ~100k+ boots) and advance **before** enabling TX.
- **Receiver persistence**: FC should persist the highest authenticated GC `min_epoch` (periodically or on epoch bump) so an attacker cannot wait for an FC reboot and replay frames from a previous GC session.
- **Hard failure mode**: If persistent epoch storage fails to load or commit, refuse to arm/transmit (`exhausted` / safe mode).

---

## 9. Failsafe Behavior

| State | Trigger | Required Aircraft Action |
|---|---|---|
| `AURA_LINK_INIT` | Boot, before first authenticated packet (`link_lost = 1`) | Remain disarmed; ESC throttle = minimum/0; elevons neutral |
| `AURA_LINK_OK` | Valid authenticated, non-replayed, fresh packet within `timeout_ms` | Follow validated RC command (subject to flight controller envelope limits) |
| `AURA_LINK_LOST` | `now_ms - last_valid_rx_ms >= timeout_ms` (e.g., 500–1000 ms) | Apply `aura_rc_failsafe_defaults()` (or flight-controller RTL/safe glide once validated); keep disarm latched if failsafe duration exceeds threshold |
| Recovery | New valid authenticated packet with `epoch >= max_epoch` and acceptable `seq` | Return `status = AURA_LINK_OK`, require explicit re-arm or safe mode transition per FC policy |

Note: Do **not** let CRC errors, auth failures, or replayed packets refresh `last_valid_rx_ms`. Only fully authenticated packets reset the failsafe timer.

---

## 10. Verification Status & Remaining Hardware Validation

### Completed in software (`common/tests/test_aura_proto.c`)
- Official RFC 8439 test vectors: ChaCha20 block (§2.3.2), ChaCha20 stream (§2.4.2), Poly1305 (§2.5.2), AEAD encrypt/decrypt (§2.8.2).
- CRC-16/CCITT-FALSE standard check vector (`"123456789"` → `0x29B1`).
- Fragmented mock UART COBS roundtrip with noise prefixes and corrupted bytes for all 5 message types.
- Bit-flip tamper tests on outer CRC, header (AAD), ciphertext, and Poly1305 tag (destination & state untouched on failure).
- 64-packet sliding replay window (duplicate, edge-of-window, out-of-window, out-of-order once-only), reflected-packet rejection, epoch reboot handling, forged high-epoch non-poisoning, and `seq_counter` wrap guard.
- Failsafe timeout/recovery, relative timestamp freshness drop, version/length/flags/RC-range/NULL/buffer bounds checks.

### Remaining hardware / system validation items
- [ ] **RP2350 benchmark**: Measure ChaCha20-Poly1305 encrypt/decrypt cycles and stack usage on Cortex-M33 @ 150 MHz (expected ~tens of µs per 46 B RC frame).
- [ ] **868 MHz bench test**: Verify airtime, packet loss rate, COBS/UART framing or SPI radio adapter timing under EU868 duty-cycle limits (1% / 10%).
- [ ] **Persistent epoch driver**: Implement atomic epoch counter storage on RP2350 flash and RPi 5 filesystem.
- [ ] **RF failsafe test**: Power-off GC mid-test on bench (prop removed!) and measure time from TX cutoff to `AURA_LINK_LOST` and safe PWM output.
- [ ] **Active fuzzing / replay bench**: Inject captured RF packets via SDR/second transceiver and verify `rx_replay_drop` / `rx_auth_fail` counters increment with zero actuator movement.
- [ ] **Key provisioning script & debug lock**: Add offline key-pair generator and verify no keys exist in repo history.
