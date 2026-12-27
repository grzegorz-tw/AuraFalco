#include "log.h"

const char* const LogLevelTxt[LOG_LEVEL_COUNT] = {
    [LOG_INFO] = "[INFO]",
    [LOG_WARN] = "[WARN]",
    [LOG_ERR] = "[ERROR]",
    [LOG_DEBUG] = "[DEBUG]"
};

struct Log {
    FILE* out;
    LogLevel minimum;
};

/* Preserve the public enum values while ordering levels by severity. */
static int log_level_rank(LogLevel level) {
    switch (level) {
    case LOG_DEBUG: return 0;
    case LOG_INFO: return 1;
    case LOG_WARN: return 2;
    case LOG_ERR: return 3;
    default: return -1;
    }
}

Status aura_config_to_log_level(AuraConfigLogLevel config_level, LogLevel* out_level) {
    if (out_level == NULL)
        return STATUS_NULL_POINTER;
    switch (config_level) {
    case AURA_CONFIG_LOG_ERROR:
        *out_level = LOG_ERR;
        return STATUS_OK;
    case AURA_CONFIG_LOG_WARN:
        *out_level = LOG_WARN;
        return STATUS_OK;
    case AURA_CONFIG_LOG_INFO:
        *out_level = LOG_INFO;
        return STATUS_OK;
    case AURA_CONFIG_LOG_DEBUG:
        *out_level = LOG_DEBUG;
        return STATUS_OK;
    default:
        return STATUS_INVALID_ARGUMENT;
    }
}

Status NewLog(HLog* log, FILE* out, LogLevel minimum) {
    HLog created;
    if (log == NULL || out == NULL)
        return STATUS_NULL_POINTER;
    if (*log != NULL)
        return STATUS_ALREADY_INITIALIZED;
    if (log_level_rank(minimum) < 0)
        return STATUS_INVALID_ARGUMENT;

    created = malloc(sizeof(*created));
    if (created == NULL)
        return STATUS_OUT_OF_MEMORY;
    created->out = out;
    created->minimum = minimum;
    *log = created;
    return STATUS_OK;
}

Status SetLogLevel(HLog log, LogLevel minimum) {
    if (log == NULL)
        return STATUS_NULL_POINTER;
    if (log_level_rank(minimum) < 0)
        return STATUS_INVALID_ARGUMENT;
    log->minimum = minimum;
    return STATUS_OK;
}

Status LogThis(HLog log, const char* message, LogLevel level) {
    int rank = log_level_rank(level);
    if (log == NULL || log->out == NULL)
        return STATUS_NULL_POINTER;
    if (rank < 0)
        return STATUS_INVALID_ARGUMENT;
    if (rank < log_level_rank(log->minimum))
        return STATUS_OK;
    if (message == NULL)
        message = "[EMPTY]";
    if (fprintf(log->out, "%s %s\n", LogLevelTxt[level], message) < 0)
        return STATUS_IO_ERROR;
    return STATUS_OK;
}

Status DestroyLog(HLog* log) {
    if (log == NULL || *log == NULL)
        return STATUS_NULL_POINTER;
    free(*log);
    *log = NULL;
    return STATUS_OK;
}

