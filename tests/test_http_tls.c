#include "../src/http_client.h"
#include "../src/tls_record.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){
 drvx_url u;char request[2048];size_t written;
 assert(drvx_url_parse("http://example.com/hello?q=1",&u));
 assert(!u.tls&&u.port==80&&!strcmp(u.host,"example.com")&&!strcmp(u.path,"/hello?q=1"));
 assert(drvx_http_get_request(&u,request,sizeof(request))>0);
 assert(strstr(request,"GET /hello?q=1 HTTP/1.1\r\nHost: example.com\r\n")!=NULL);
 assert(drvx_url_parse("https://example.org:8443",&u)&&u.tls&&u.port==8443);
 assert(drvx_http_get_request(&u,request,sizeof(request))>0);
 assert(strstr(request,"Host: example.org:8443\r\n")!=NULL);
 assert(!drvx_url_parse("ftp://example.org",&u));
 assert(!drvx_url_parse("http://example.org:0",&u));
 assert(!drvx_url_parse("http://example.org:99999",&u));
 assert(!drvx_url_parse("http://example.org:80@evil.test",&u));
 char decoded[32];
 const char *chunked="4\r\nWiki\r\n5\r\npedia\r\n0\r\n\r\n";
 assert(drvx_http_decode_chunked(chunked,strlen(chunked),decoded,sizeof(decoded),&written));
 assert(written==9&&!memcmp(decoded,"Wikipedia",9));
 assert(!drvx_http_decode_chunked("5\r\nHi\r\n0\r\n\r\n",13,decoded,sizeof(decoded),&written));
 const uint8_t record[]={22,3,3,0,4,1,2,3,4};
 drvx_tls_record parsed;size_t consumed=0;
 assert(drvx_tls_record_parse(record,sizeof(record),&parsed,&consumed));
 assert(parsed.type==22&&parsed.length==4&&consumed==sizeof(record));
 assert(!drvx_tls_record_parse(record,7,&parsed,&consumed));
 puts("PASS: HTTP URL, request, chunked decoding, TLS framing");
 return 0;
}
