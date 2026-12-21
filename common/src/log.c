#include "log.h"

const char* const LogLevelTxt[] = {
	"[INFO]",
	"[WARN]",
	"[ERROR]",
	"[DEBUG]"
};

struct Log {
	FILE* Out;
	LogLevel MinLogLvl;
};

Status NewLog(HLog* TheLog, FILE* OUT, LogLevel MinLvl) {
    if (TheLog == NULL || OUT == NULL)
        return STATUS_NULL_POINTER;

    if (*TheLog != NULL)
    return STATUS_ALREADY_INITIALIZED;

    if (MinLvl < LOG_INFO || MinLvl >= LOG_LEVEL_COUNT)
        return STATUS_INVALID_ARGUMENT;

    *TheLog = malloc(sizeof(Log));

    if (*TheLog == NULL)
        return STATUS_OUT_OF_MEMORY;

    (*TheLog)->Out = OUT;
    (*TheLog)->MinLogLvl = MinLvl;

    return STATUS_OK;
}
Status SetLogLevel(HLog TheLog, LogLevel MinLvl) {
	if (TheLog == NULL)
	return STATUS_NULL_POINTER;
	if (MinLvl < LOG_INFO || MinLvl >= LOG_LEVEL_COUNT)
	return STATUS_INVALID_ARGUMENT;
	
	TheLog->MinLogLvl = MinLvl;
	return STATUS_OK;
}
Status LogThis(HLog TheLog, const char* message, LogLevel LogLvl) {
    if (TheLog == NULL || TheLog->Out == NULL)
        return STATUS_NULL_POINTER;
    if (LogLvl < LOG_INFO || LogLvl >= LOG_LEVEL_COUNT)
        return STATUS_INVALID_ARGUMENT;
    if (LogLvl < TheLog->MinLogLvl)
        return STATUS_OK;

    if (message == NULL)
        message = "[EMPTY]";

    if (fprintf(TheLog->Out, "%s %s\n",
                LogLevelTxt[LogLvl], message) < 0)
        return STATUS_IO_ERROR;

    return STATUS_OK;
}
Status DestroyLog(HLog* TheLog) {
	if (TheLog == NULL || *TheLog == NULL)
	return STATUS_NULL_POINTER;
	free(*TheLog);
	*TheLog = NULL;
	return STATUS_OK;
}
