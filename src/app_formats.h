#ifndef DRVX_APP_FORMATS_H
#define DRVX_APP_FORMATS_H
#include <stddef.h>
#include <stdint.h>
typedef enum {DRVX_APP_UNKNOWN=0,DRVX_APP_PE32=1,DRVX_APP_PE64=2,DRVX_APP_APK=3,DRVX_APP_DAPP1=4} drvx_app_kind;
drvx_app_kind drvx_app_detect(const uint8_t *data,size_t length);
const char *drvx_app_kind_name(drvx_app_kind kind);
#endif
