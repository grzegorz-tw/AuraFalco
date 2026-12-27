# Building the XIAO and Pi targets

CMake 3.21 or newer and Ninja are required for the supplied presets. Each target has its own build directory because the RP2350 firmware and Linux AV application use different toolchains. The legacy ground-control Qt target is not included in these presets.

## XIAO RP2350

Install the Arm GNU embedded compiler and Pico SDK 2.3.0 or newer. Put `arm-none-eabi-gcc` and `arm-none-eabi-g++` on PATH. Set `PICO_SDK_PATH` to the SDK checkout.

```powershell
cmake --preset fc-rp2350
cmake --build --preset fc-rp2350
```

The board is `seeed_xiao_rp2350`, using the Arm Cortex-M33 platform. The SDK selects the embedded compiler. With no `aura_fc/src/main.c` in the tree, the build produces `aura_fc_build_check.elf` only. This probe does not implement flight control. Place the application entry point at that path when available.

The check disables USB and UART output. Pico SDK may warn about the uninitialized TinyUSB submodule. Initialize the SDK submodules if the application needs USB. Optional Pico output formats can be enabled with `-DAURA_FC_EXTRA_OUTPUTS=ON`, which may require picotool.

## Raspberry Pi Zero 2 W

Build natively on Raspberry Pi OS with the `av-pi-native` preset. The operating system must be ARM Linux.

```sh
cmake --preset av-pi-native
cmake --build --preset av-pi-native
```

For cross builds, install the matching Linux cross compiler and provide a sysroot from the target OS. Choose `av-pi-aarch64` for 64-bit OS or `av-pi-armhf` for 32-bit OS. Set `AURA_PI_SYSROOT` to the sysroot path before configuring.

```sh
export AURA_PI_SYSROOT=/path/to/pi/sysroot
cmake --preset av-pi-aarch64
cmake --build --preset av-pi-aarch64
```

Without `aura_av/src/main.c`, the target is `aura_av_build_check`. It only verifies the Linux build. AV capture and encoding are not implemented. Add the application entry point at that path when available.

## Host unit tests (`common`)

Shared C11 modules under `common/` can be compiled and tested natively without a Pico SDK or Raspberry Pi sysroot using the `host-tests` preset (strict warnings with `-Werror` enabled automatically on Clang/GCC):

```powershell
cmake --preset host-tests
cmake --build --preset host-tests
ctest --preset host-tests --output-on-failure
```

You can also compile individual tests directly with Clang:

```sh
clang -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
  -I common/inc common/src/aura_config.c common/src/status.c common/tests/test_aura_config.c -o test_aura_config
clang -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
  -I common/inc common/src/log.c common/src/status.c common/tests/test_log.c -o test_log
```

Note: `AuraConfigLogLevel` and `LogLevel` have different numeric values (`AURA_CONFIG_LOG_ERROR == 0` vs `LOG_INFO == 0`). Always convert with `aura_config_to_log_level()` from `common/inc/log.h` rather than casting directly.

Python airframe study tools can be tested with:

```powershell
python -B -m unittest discover -s tools/airframe-study -p "test_*.py" -v
```

## Migration notes

The old STM32 toolchain (`toolchains/stm32.cmake`) is retired and fails intentionally when invoked. The legacy STM32F4 vendor/HAL directories (`aura_fc/stm32/` and `aura_fc/Drivers/`, ~189 MiB total across 2,111 files) are no longer referenced by any active build target and remain only as historical reference pending removal approval.

The shared `common` library is built once per target (`fc`, `av`, or `host`). The legacy ground-control Qt directory (`aura_gc/`) is not part of the active presets or CI workflow; its `CMakeLists.txt` references a missing `src/main.cpp` and uses `add_subdirectory(../common)` without a binary directory.

Default GitHub Actions CI runs `host-common-tests` and `airframe-study-tests`. Cross-builds for `fc-rp2350` and `av-pi-aarch64` are not yet provisioned in CI because they require Pico SDK 2.3.0+ (`PICO_SDK_PATH`) and a Raspberry Pi target sysroot (`AURA_PI_SYSROOT`).
