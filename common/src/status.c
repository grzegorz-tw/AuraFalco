#include "status.h"

const char* const StatusTxt[STATUS_COUNT] = {
    [STATUS_OK]                   = "OK",
    [STATUS_ERROR]                = "General error",
    [STATUS_INVALID_ARGUMENT]     = "Invalid argument",
    [STATUS_NULL_POINTER]         = "Null pointer",
    [STATUS_OUT_OF_MEMORY]        = "Out of memory",
    [STATUS_NOT_INITIALIZED]      = "Not initialized",
    [STATUS_IO_ERROR]             = "I/O error",
    [STATUS_FILE_NOT_FOUND]       = "File not found",
    [STATUS_PERMISSION_DENIED]    = "Permission denied",
    [STATUS_ALREADY_INITIALIZED]  = "Already initialized",
    [STATUS_RESOURCE_BUSY]        = "Resource busy",
    [STATUS_RESOURCE_UNAVAILABLE] = "Resource unavailable",
    [STATUS_INTERNAL_ERROR]       = "Internal error",
    [STATUS_NOT_IMPLEMENTED]      = "Not implemented"
};