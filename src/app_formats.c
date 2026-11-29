#include "app_formats.h"
static uint16_t u16(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t u32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
drvx_app_kind drvx_app_detect(const uint8_t *p,size_t n){
 if(!p)return DRVX_APP_UNKNOWN;
 if(n>=6&&p[0]=='D'&&p[1]=='A'&&p[2]=='P'&&p[3]=='P'&&p[4]=='1'&&p[5]=='\n')return DRVX_APP_DAPP1;
 if(n>=4&&p[0]=='P'&&p[1]=='K'&&p[2]==3&&p[3]==4)return DRVX_APP_APK;
 if(n<0x40||p[0]!='M'||p[1]!='Z')return DRVX_APP_UNKNOWN;
 uint32_t pe=u32(p+0x3c);
 if(pe>n||n-pe<26||p[pe]!='P'||p[pe+1]!='E'||p[pe+2]!=0||p[pe+3]!=0)return DRVX_APP_UNKNOWN;
 uint16_t magic=u16(p+pe+24);
 if(magic==0x10b)return DRVX_APP_PE32;
 if(magic==0x20b)return DRVX_APP_PE64;
 return DRVX_APP_UNKNOWN;
}
const char *drvx_app_kind_name(drvx_app_kind k){
 switch(k){case DRVX_APP_PE32:return "WINDOWS PE32 EXE";case DRVX_APP_PE64:return "WINDOWS PE32+ EXE";case DRVX_APP_APK:return "ANDROID APK / ZIP CONTAINER";case DRVX_APP_DAPP1:return "DRAEVIX DAPP1 SCRIPT";default:return "UNKNOWN FORMAT";}
}
