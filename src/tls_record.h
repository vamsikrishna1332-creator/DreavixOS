#ifndef DRVX_TLS_RECORD_H
#define DRVX_TLS_RECORD_H
#include <stdint.h>
#include <stddef.h>
typedef struct {uint8_t type,major,minor;uint16_t length;const uint8_t *payload;} drvx_tls_record;
int drvx_tls_record_parse(const uint8_t *data,size_t len,drvx_tls_record *out,size_t *consumed);
#endif
