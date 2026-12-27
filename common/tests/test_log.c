#include "log.h"
#include <assert.h>
#include <string.h>

int main(void) {
    HLog log = NULL;
    FILE* out = NULL;
    char contents[128] = {0};
#ifdef _WIN32
    if (tmpfile_s(&out) != 0)
        return 1;
#else
    out = tmpfile();
#endif
    assert(out != NULL);
    assert(aura_config_to_log_level(AURA_CONFIG_LOG_ERROR, NULL) == STATUS_NULL_POINTER);
    LogLevel mapped = LOG_DEBUG;
    assert(aura_config_to_log_level(AURA_CONFIG_LOG_ERROR, &mapped) == STATUS_OK);
    assert(mapped == LOG_ERR);
    assert(aura_config_to_log_level(AURA_CONFIG_LOG_WARN, &mapped) == STATUS_OK);
    assert(mapped == LOG_WARN);
    assert(aura_config_to_log_level(AURA_CONFIG_LOG_INFO, &mapped) == STATUS_OK);
    assert(mapped == LOG_INFO);
    assert(aura_config_to_log_level(AURA_CONFIG_LOG_DEBUG, &mapped) == STATUS_OK);
    assert(mapped == LOG_DEBUG);
    mapped = LOG_WARN;
    assert(aura_config_to_log_level((AuraConfigLogLevel)99, &mapped) == STATUS_INVALID_ARGUMENT);
    assert(mapped == LOG_WARN);

    assert(NewLog(&log, out, LOG_INFO) == STATUS_OK);
    assert(NewLog(&log, out, LOG_INFO) == STATUS_ALREADY_INITIALIZED);
    assert(LogThis(log, "hidden", LOG_DEBUG) == STATUS_OK);
    assert(LogThis(log, "shown", LOG_INFO) == STATUS_OK);
    assert(LogThis(log, "warning", LOG_WARN) == STATUS_OK);
    assert(SetLogLevel(log, LOG_DEBUG) == STATUS_OK);
    assert(LogThis(log, "detail", LOG_DEBUG) == STATUS_OK);
    assert(SetLogLevel(log, LOG_LEVEL_COUNT) == STATUS_INVALID_ARGUMENT);
    assert(LogThis(log, "invalid", LOG_LEVEL_COUNT) == STATUS_INVALID_ARGUMENT);
    assert(fflush(out) == 0);
    assert(fseek(out, 0, SEEK_SET) == 0);
    assert(fread(contents, 1, sizeof(contents)-1u, out) > 0u);
    assert(strstr(contents, "hidden") == NULL);
    assert(strstr(contents, "[INFO] shown") != NULL);
    assert(strstr(contents, "[WARN] warning") != NULL);
    assert(strstr(contents, "[DEBUG] detail") != NULL);
    assert(DestroyLog(&log) == STATUS_OK);
    assert(log == NULL);
    assert(fclose(out) == 0);
    return 0;
}
