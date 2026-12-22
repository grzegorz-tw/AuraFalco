# Application configuration

The shared C module in `inc/aura_config.h` provides defaults, validation and a versioned storage representation. Version 1 contains a one-byte version, a one-byte log level and a two-byte little-endian diagnostic period in milliseconds. The period is limited to 100–60000 ms. Defaults are informational logging and a 1000 ms diagnostic period.

The log level values belong to this configuration format. Translate them explicitly when connecting to the existing logger. Unknown versions, invalid values and incorrectly sized input are rejected without changing the destination. Call `aura_config_defaults` when a default configuration is desired.

The fields and limits are initial design choices. Application integration and storage on flash or EEPROM remain open until the target storage is selected. This module does not write to a device.

To run the native tests from `common` with Clang

```sh
clang -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -I inc src/aura_config.c tests/test_aura_config.c -o test_aura_config
./test_aura_config
```

The shared logger preserves its public enum values and uses an explicit severity ordering for filtering. Translate configuration log levels to the corresponding logger enum when integrating the application. The logger test can be compiled with the same flags using `src/log.c tests/test_log.c`.
