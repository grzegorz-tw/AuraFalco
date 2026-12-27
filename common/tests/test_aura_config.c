#include "aura_config.h"
#include <assert.h>
#include <string.h>

int main(void) {
    AuraConfig config;
    AuraConfig decoded;
    uint8_t bytes[AURA_CONFIG_STORAGE_SIZE] = {0};
    const uint8_t expected[] = {1u, 2u, 0xe8u, 0x03u};
    assert(aura_config_defaults(NULL) == STATUS_NULL_POINTER);
    assert(aura_config_defaults(&config) == STATUS_OK);
    assert(aura_config_validate(&config) == STATUS_OK);
    assert(aura_config_encode(&config, bytes, sizeof(bytes)) == STATUS_OK);
    assert(memcmp(bytes, expected, sizeof(bytes)) == 0);
    assert(aura_config_decode(bytes, sizeof(bytes), &decoded) == STATUS_OK);
    assert(decoded.log_level == config.log_level);
    assert(decoded.diagnostic_period_ms == config.diagnostic_period_ms);

    config.diagnostic_period_ms = AURA_CONFIG_MIN_DIAGNOSTIC_MS;
    assert(aura_config_validate(&config) == STATUS_OK);
    config.diagnostic_period_ms = AURA_CONFIG_MAX_DIAGNOSTIC_MS;
    assert(aura_config_validate(&config) == STATUS_OK);
    config.diagnostic_period_ms = 99u;
    assert(aura_config_validate(&config) == STATUS_INVALID_ARGUMENT);
    config.diagnostic_period_ms = 60001u;
    assert(aura_config_validate(&config) == STATUS_INVALID_ARGUMENT);
    assert(aura_config_encode(&config, bytes, sizeof(bytes)) == STATUS_INVALID_ARGUMENT);
    assert(memcmp(bytes, expected, sizeof(bytes)) == 0);

    assert(aura_config_encode(&decoded, bytes, 3u) == STATUS_INVALID_ARGUMENT);
    assert(aura_config_decode(bytes, 3u, &decoded) == STATUS_INVALID_ARGUMENT);
    bytes[0] = 2u;
    assert(aura_config_decode(bytes, sizeof(bytes), &decoded) == STATUS_INVALID_ARGUMENT);
    bytes[0] = AURA_CONFIG_VERSION;
    bytes[1] = 255u;
    assert(aura_config_decode(bytes, sizeof(bytes), &decoded) == STATUS_INVALID_ARGUMENT);
    assert(decoded.log_level == AURA_CONFIG_LOG_INFO);
    assert(decoded.diagnostic_period_ms == 1000u);
    assert(aura_config_validate(NULL) == STATUS_NULL_POINTER);
    assert(aura_config_encode(NULL, bytes, sizeof(bytes)) == STATUS_NULL_POINTER);
    assert(aura_config_decode(NULL, sizeof(bytes), &decoded) == STATUS_NULL_POINTER);
    return 0;
}
