#ifndef AURA_CONFIG_H
#define AURA_CONFIG_H

#include <stddef.h>
#include <stdint.h>
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AURA_CONFIG_VERSION 1u
#define AURA_CONFIG_STORAGE_SIZE 4u
#define AURA_CONFIG_MIN_DIAGNOSTIC_MS 100u
#define AURA_CONFIG_MAX_DIAGNOSTIC_MS 60000u

typedef enum AuraConfigLogLevel {
    AURA_CONFIG_LOG_ERROR = 0,
    AURA_CONFIG_LOG_WARN = 1,
    AURA_CONFIG_LOG_INFO = 2,
    AURA_CONFIG_LOG_DEBUG = 3
} AuraConfigLogLevel;

typedef struct AuraConfig {
    AuraConfigLogLevel log_level;
    uint16_t diagnostic_period_ms;
} AuraConfig;

Status aura_config_defaults(AuraConfig* config);
Status aura_config_validate(const AuraConfig* config);
Status aura_config_encode(const AuraConfig* config, uint8_t* output, size_t capacity);
Status aura_config_decode(const uint8_t* input, size_t length, AuraConfig* config);

#ifdef __cplusplus
}
#endif

#endif
