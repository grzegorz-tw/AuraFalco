#ifndef STATUS_H
#define STATUS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum Status {
    STATUS_OK = 0,

    // General errors
    STATUS_ERROR,
    STATUS_INVALID_ARGUMENT,
    STATUS_NULL_POINTER,
    STATUS_OUT_OF_MEMORY,
    STATUS_NOT_INITIALIZED,

    // I/O errors
    STATUS_IO_ERROR,
    STATUS_FILE_NOT_FOUND,
    STATUS_PERMISSION_DENIED,

    // Resource errors
    STATUS_ALREADY_INITIALIZED,
    STATUS_RESOURCE_BUSY,
    STATUS_RESOURCE_UNAVAILABLE,

    // Internal errors
    STATUS_INTERNAL_ERROR,
    STATUS_NOT_IMPLEMENTED,

    STATUS_COUNT
} Status;

extern const char* const StatusTxt[];

#ifdef __cplusplus
}
#endif

#endif