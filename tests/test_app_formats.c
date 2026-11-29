#include "../src/app_formats.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void){
 uint8_t b[512]={0};drvx_app_info o;
 assert(!drvx_inspect_app(b,sizeof b,&o));
 b[0]='M';b[1]='Z';b[0x3c]=0x80;
 memcpy(b+0x80,"PE\0\0",4);b[0x84]=0x4c;b[0x85]=1;
 b[0x86]=1;b[0x94]=0xe0;
 b[0x98]=0x0b;b[0x99]=1;b[0xa8]=0x34;
 assert(drvx_inspect_app(b,sizeof b,&o));
 assert(o.format==DRVX_FORMAT_PE32 && o.sections==1 && o.entry_rva==0x34);
 b[0x98]=0x0b;b[0x99]=2;
 assert(drvx_inspect_app(b,sizeof b,&o)&&o.format==DRVX_FORMAT_PE64);
 b[0x3c]=0xff;assert(!drvx_inspect_app(b,100,&o));
 memset(b,0,sizeof b);memcpy(b,"PK\003\004",4);
 assert(drvx_inspect_app(b,sizeof b,&o)&&o.format==DRVX_FORMAT_ZIP);
 assert(!drvx_inspect_app(NULL,0,&o));
 puts("app format inspector tests passed");return 0;
}
