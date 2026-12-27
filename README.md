# Aura Falco

A homemade fixed-wing tailless flying-wing RC drone system with encrypted 868 MHz control/telemetry, digital 1080p30 video, and full-duplex Opus audio.

## Architecture

| Subsystem | Hardware | Language / Stack |
|---|---|---|
| **Airframe** | Tailless flying wing, **1.50 m span**, MH45 reflex section, pusher motor (`Redox BL 2000/900`), 2× elevons (`Hitec HS-311`), no VTOL | Foam core + carbon spar + 3D-printed mounts |
| **Flight Controller (`aura_fc`)** | **Seeed Studio XIAO RP2350** (dual Cortex-M33 @ 150 MHz, 3.3 V logic) | C11, Pico SDK 2.3.0+ |
| **Airborne AV (`aura_av`)** | **Raspberry Pi Zero 2 W** + dual-band **`RTL8812AU`** | C/Linux, **`WFB-ng` + `RTP/H.264 + Opus`** |
| **Ground Control (`aura_gc`)** | **Raspberry Pi 5** + **`RTL8812AU`** | C++ / Qt6 HUD + optional web stream |
| **RC / Telemetry Link** | **Ebyte `E22-900M22S`** (SX1262, 868 MHz, SPI, 3.3 V) | Custom **`aura_proto`** (RFC 8439 ChaCha20-Poly1305 AEAD + 64-pkt anti-replay + COBS) |
| **Sensors & Power** | `modGY-87` (MPU6050/QMC5883L/BMP180), `GY-GPSV3-NEO-M8N`, `INA226` + 0.5 mΩ shunt, 3S 3300 mAh LiPo | I²C / UART / dedicated 5 V UBEC & AV buck |

## Repository Layout

- `common/` — Shared zero-heap C11 libraries:
  - `aura_crypto.{h,c}` — Self-contained RFC 8439 ChaCha20-Poly1305 AEAD
  - `aura_proto.{h,c}` — Wire codec, nonce binding, anti-replay window, CRC-16 pre-filter, failsafe tracker
  - `aura_transport.h` — Hardware-agnostic UART/SPI vtable + COBS byte-stream framer
  - `aura_config.{h,c}`, `log.{h,c}`, `status.{h,c}`
  - `tests/` — Host unit tests (`test_aura_config`, `test_log`, `test_aura_proto`)
- `aura_fc/` — Seeed XIAO RP2350 firmware target (build probe)
- `aura_av/` — Raspberry Pi Zero 2 W Linux AV target (build probe)
- `aura_gc/` — Ground Control (legacy Qt6 target)
- `hardware/mounts/` — Parametric OpenSCAD mounts (`vendor_mounts.scad`) built from vendor datasheets
- `tools/airframe-study/` — Python endurance, scenario, and 1.50 m wing/CG/spar calculators (`wing_calc.py`)
- `docs/` — [RC threat model](docs/security/rc_threat_model.md), [RF/AV & transceiver comparisons](docs/rf_av/), [1.50 m efficiency study](docs/airframe/efficiency_1_5m_study.md), [vendor mount dimensions](docs/hardware/vendor_mount_dimensions.md)
- `toolchains/pi-linux.cmake` — Linux ARM cross-toolchain for `aura_av`

## Quick Start — Host Tests

```sh
# C11 shared library & encrypted protocol tests (requires Clang/GCC, CMake 3.21+, Ninja)
CC=clang cmake --preset host-tests -DAURA_WARNINGS_AS_ERRORS=ON
cmake --build --preset host-tests --parallel
ctest --preset host-tests --output-on-failure

# Airframe engineering calculations
python -B -m unittest discover -s tools/airframe-study -p "test_*.py" -v
```

For cross-building the **XIAO RP2350** (`fc-rp2350`) and **Raspberry Pi** (`av-pi-native` / `av-pi-aarch64` / `av-pi-armhf`) targets, see [BUILDING.md](BUILDING.md).

## CI

GitHub Actions (`.github/workflows/main.yml`) runs:
- **`host-common-tests`**: Clang C11 build with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror` + CTest.
- **`airframe-study-tests`**: Python unit tests.

## Safety Note

This repository contains prototype engineering code, calculations, and hardware studies. It is **not** a flight-certified package. Always verify power protection, failsafe behavior, legal radio power/duty-cycle limits (UKE/EU868), and CG/structural integrity on the bench with the propeller removed before flight.

## License

See [LICENSE](LICENSE).
