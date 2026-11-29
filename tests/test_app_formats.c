#include "../src/app_formats.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 uint8_t data[512]={0};
 assert(drvx_app_detect(data,sizeof(data))==DRVX_APP_UNKNOWN);
 memcpy(data,"DAPP1\n",6);
 assert(drvx_app_detect(data,sizeof(data))==DRVX_APP_DAPP1);
 memset(data,0,sizeof(data));
 memcpy(data,"PK\003\004",4);
 assert(drvx_app_detect(data,sizeof(data))==DRVX_APP_APK);
 memset(data,0,sizeof(data));
 data[0]='M';data[1]='Z';data[0x3c]=0x80;
 memcpy(data+0x80,"PE\0\0",4);
 data[0x80+24]=0x0b;data[0x80+25]=0x01;
 assert(drvx_app_detect(data,sizeof(data))==DRVX_APP_PE32);
 data[0x80+24]=0x0b;data[0x80+25]=0x02;
 assert(drvx_app_detect(data,sizeof(data))==DRVX_APP_PE64);
 data[0x3c]=0xff;data[0x3d]=0xff;data[0x3e]=0xff;data[0x3f]=0xff;
 assert(drvx_app_detect(data,sizeof(data))==DRVX_APP_UNKNOWN);
 puts("PASS: DAPP1, APK ZIP, PE32 and PE64 signature inspection");
 return 0;
}
