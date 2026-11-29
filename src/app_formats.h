#ifndef DREAVIX_APP_FORMATS_H
#define DREAVIX_APP_FORMATS_H
#include <stdint.h>
#include <stddef.h>
typedef enum { DRVX_FORMAT_INVALID=0, DRVX_FORMAT_PE32=1, DRVX_FORMAT_PE64=2, DRVX_FORMAT_APK=3, DRVX_FORMAT_ZIP=4 } drvx_format;
typedef struct { drvx_format format; uint16_t machine; uint16_t sections; uint32_t entry_rva; uint32_t zip_entries; } drvx_app_info;
/* Read-only inspection only. Does not execute or install apps. */
int drvx_inspect_app(const uint8_t *data, size_t length, drvx_app_info *out);
#endif
