#ifndef LOG_H
#define LOG_H

#include "cbasics.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum Status {
	OK,
	
} Status;
typedef struct Log Log;
typedef Log* HLog;
typedef enum LogLevel {
	LOG_INFO = 0,
	LOG_WARN = 1,
	LOG_ERR = 2,
	LOG_DEBUG = 3,
	
	LOG_LEVEL_COUNT
} LogLevel;

extern const char* const LogLevelTxt[];

Status NewLog(HLog* TheLog, FILE* OUT, LogLevel MinLvl);
Status SetLogLevel(HLog* TheLog, LogLevel MinLvl);
Status LogThis(HLog TheLog, const char* message, LogLevel LogLvl);
Status DestroyLog(HLog* TheLog);

#ifdef __cplusplus
}
#endif

#endif