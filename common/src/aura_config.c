#include "aura_config.h"

Status aura_config_defaults(AuraConfig* config) {
    if (config == NULL)
        return STATUS_NULL_POINTER;
    config->log_level = AURA_CONFIG_LOG_INFO;
    config->diagnostic_period_ms = 1000u;
    return STATUS_OK;
}

Status aura_config_validate(const AuraConfig* config) {
    if (config == NULL)
        return STATUS_NULL_POINTER;
    switch (config->log_level) {
    case AURA_CONFIG_LOG_ERROR:
    case AURA_CONFIG_LOG_WARN:
    case AURA_CONFIG_LOG_INFO:
    case AURA_CONFIG_LOG_DEBUG:
        break;
    default:
        return STATUS_INVALID_ARGUMENT;
    }
    if (config->diagnostic_period_ms < AURA_CONFIG_MIN_DIAGNOSTIC_MS ||
        config->diagnostic_period_ms > AURA_CONFIG_MAX_DIAGNOSTIC_MS)
        return STATUS_INVALID_ARGUMENT;
    return STATUS_OK;
}

Status aura_config_encode(const AuraConfig* config, uint8_t* output, size_t capacity) {
    Status status;
    uint32_t period;
    if (config == NULL || output == NULL)
        return STATUS_NULL_POINTER;
    if (capacity < AURA_CONFIG_STORAGE_SIZE)
        return STATUS_INVALID_ARGUMENT;
    status = aura_config_validate(config);
    if (status != STATUS_OK)
        return status;
    period = config->diagnostic_period_ms;
    output[0] = AURA_CONFIG_VERSION;
    output[1] = (uint8_t)config->log_level;
    output[2] = (uint8_t)(period & 0xffu);
    output[3] = (uint8_t)((period >> 8u) & 0xffu);
    return STATUS_OK;
}

Status aura_config_decode(const uint8_t* input, size_t length, AuraConfig* config) {
    AuraConfig candidate;
    Status status;
    if (input == NULL || config == NULL)
        return STATUS_NULL_POINTER;
    if (length != AURA_CONFIG_STORAGE_SIZE || input[0] != AURA_CONFIG_VERSION)
        return STATUS_INVALID_ARGUMENT;
    candidate.log_level = (AuraConfigLogLevel)input[1];
    candidate.diagnostic_period_ms = (uint16_t)((uint32_t)input[2] |
                                               ((uint32_t)input[3] << 8u));
    status = aura_config_validate(&candidate);
    if (status != STATUS_OK)
        return status;
    *config = candidate;
    return STATUS_OK;
}
