#ifndef DRVX_HTTP_CLIENT_H
#define DRVX_HTTP_CLIENT_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
 char host[256];
 char path[1024];
 uint16_t port;
 int tls;
} drvx_url;
int drvx_url_parse(const char *url,drvx_url *out);
int drvx_http_get_request(const drvx_url *url,char *out,size_t capacity);
int drvx_http_decode_chunked(const char *data,size_t len,char *out,size_t capacity,size_t *written);
#endif
