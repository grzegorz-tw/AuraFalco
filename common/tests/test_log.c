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
    rewind(out);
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
