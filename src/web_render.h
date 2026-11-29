#ifndef DRVX_WEB_RENDER_H
#define DRVX_WEB_RENDER_H
#include <stddef.h>
typedef struct { int status;const char *body;size_t body_len;int chunked; } drvx_http_response;
int drvx_http_parse(const char *data,size_t len,drvx_http_response *out);
int drvx_html_to_text(const char *html,size_t len,char *out,size_t capacity);
int drvx_css_color(const char *value,size_t len,unsigned *rgb);
#endif
