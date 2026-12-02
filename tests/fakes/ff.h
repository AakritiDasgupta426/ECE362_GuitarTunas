#pragma once
#include <stdint.h>
typedef unsigned UINT;
typedef uint32_t FSIZE_t;
typedef int FRESULT;
typedef struct { int unused; } FATFS;
typedef struct { FSIZE_t size; } FIL;
#define FR_OK 0
#define FR_NO_FILE 4
#define FR_NO_PATH 5
#define FR_DISK_ERR 1
#define FA_READ 1
#define f_size(file) ((file)->size)
FRESULT f_mount(FATFS *filesystem, const char *path, unsigned immediate);
FRESULT f_open(FIL *file, const char *path, unsigned mode);
FRESULT f_read(FIL *file, void *data, UINT length, UINT *received);
FRESULT f_close(FIL *file);
