#include "tls_record.h"
/* TLS framing only. This does NOT implement handshake, encryption or authentication. */
int drvx_tls_record_parse(const uint8_t *data,size_t len,drvx_tls_record *out,size_t *consumed){
 if(!data||!out||!consumed||len<5)return 0;
 uint8_t type=data[0],major=data[1],minor=data[2];
 if(type<20||type>23||major!=3||minor>4)return 0;
 unsigned size=((unsigned)data[3]<<8)|data[4];
 if(size>16384+2048||size>len-5)return 0;
 out->type=type;out->major=major;out->minor=minor;out->length=(uint16_t)size;out->payload=data+5;*consumed=size+5;return 1;
}
