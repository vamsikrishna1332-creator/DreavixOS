#ifndef DRVX_NET_PROTOCOL_H
#define DRVX_NET_PROTOCOL_H
#include <stdint.h>
#include <stddef.h>
typedef struct { uint8_t dst[6],src[6];uint16_t ethertype;const uint8_t *payload;size_t length; } drvx_ethernet;
typedef struct { uint8_t protocol,src[4],dst[4];const uint8_t *payload;size_t length; } drvx_ipv4;
typedef struct { uint16_t id;uint8_t qr,rcode;uint16_t questions,answers; } drvx_dns;
uint16_t drvx_checksum(const uint8_t *data,size_t len);
int drvx_ethernet_parse(const uint8_t *data,size_t len,drvx_ethernet *out);
int drvx_ipv4_parse(const uint8_t *data,size_t len,drvx_ipv4 *out);
int drvx_icmp_echo_reply(const uint8_t *request,size_t len,uint8_t *reply,size_t capacity);
int drvx_dns_query_a(const char *hostname,uint16_t id,uint8_t *out,size_t cap);
int drvx_dns_parse(const uint8_t *packet,size_t len,uint16_t expected_id,drvx_dns *out);
int drvx_dns_first_a(const uint8_t *packet,size_t len,uint16_t expected_id,uint8_t ip[4]);
#endif
