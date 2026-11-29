#include "app_formats.h"
static uint16_t u16(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t u32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int match(const uint8_t *a,const char *b,size_t n){for(size_t i=0;i<n;i++)if(a[i]!=(uint8_t)b[i])return 0;return 1;}
int drvx_inspect_app(const uint8_t *d,size_t n,drvx_app_info *o){
 if(!o)return 0;
 o->format=DRVX_FORMAT_INVALID;o->machine=0;o->sections=0;o->entry_rva=0;o->zip_entries=0;
 if(!d)return 0;
 if(n>=64 && d[0]=='M' && d[1]=='Z'){
   uint32_t pe=u32(d+0x3c);
   if(pe>n || n-pe<24 || !match(d+pe,"PE\0\0",4))return 0;
   uint16_t opt=u16(d+pe+20);
   if(opt<20 || (size_t)pe+24>n || opt>n-(size_t)pe-24)return 0;
   const uint8_t *h=d+pe+24;
   uint16_t magic=u16(h);
   if(magic!=0x10b && magic!=0x20b)return 0;
   uint16_t sections=u16(d+pe+6);
   size_t sectoff=(size_t)pe+24+opt;
   if(sections>96 || sectoff>n || (size_t)sections>(n-sectoff)/40)return 0;
   o->format=magic==0x10b?DRVX_FORMAT_PE32:DRVX_FORMAT_PE64;
   o->machine=u16(d+pe+4);o->sections=sections;o->entry_rva=u32(h+16);
   return 1;
 }
 if(n>=4 && match(d,"PK\003\004",4)){
   /* ZIP local headers may include data descriptors. For now we only identify
      the container, not claim it is a valid APK or executable package. */
   o->format=DRVX_FORMAT_ZIP;return 1;
 }
 return 0;
}
