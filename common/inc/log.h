#ifndef LOG_H
#define LOG_H

#include "cbasics.h"
#include "aura_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Log Log;
typedef Log* HLog;
typedef enum LogLevel {
	LOG_INFO = 0,
	LOG_WARN = 1,
	LOG_ERR = 2,
	LOG_DEBUG = 3,
	
	LOG_LEVEL_COUNT = 4
} LogLevel;

extern const char* const LogLevelTxt[];

Status aura_config_to_log_level(AuraConfigLogLevel config_level, LogLevel* out_level);
Status NewLog(HLog* log, FILE* out, LogLevel minimum);
Status SetLogLevel(HLog log, LogLevel minimum);
Status LogThis(HLog log, const char* message, LogLevel level);
Status DestroyLog(HLog* log);

#ifdef __cplusplus
}
#endif

#endif
