#include "rtl8139.h"
#include <stddef.h>
/* RTL8139 in QEMU, PIO, polled RX/TX. Flat 32-bit physical addressing.
 * Not a full IPv4/TCP stack; ARP targets QEMU user-net gateway 10.0.2.2.
 */
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline void outw(uint16_t p,uint16_t v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p));}
static inline void outl(uint16_t p,uint32_t v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t inb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline uint16_t inw(uint16_t p){uint16_t v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static inline uint32_t inl(uint16_t p){uint32_t v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static uint8_t rxring[8192+16+1500] __attribute__((aligned(16)));
static uint8_t txbuf[4][2048] __attribute__((aligned(16)));
static uint16_t io,rxpos;static unsigned txindex;
static drvx_rtl8139_status status;
static void cfg(uint32_t a){outl(0xcf8,a);}
static uint32_t cfgread(uint32_t a){cfg(a);return inl(0xcfc);}
static void cfgwrite(uint32_t a,uint32_t v){cfg(a);outl(0xcfc,v);}
static void put16(uint8_t *p,unsigned v){p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v;}
static void copy(uint8_t *dst,const uint8_t *src,size_t n){for(size_t i=0;i<n;i++)dst[i]=src[i];}
const drvx_rtl8139_status *drvx_rtl8139_get_status(void){return &status;}
int drvx_rtl8139_init(void){
 for(unsigned bus=0;bus<256;bus++)for(unsigned slot=0;slot<32;slot++){
  uint32_t base=0x80000000u|(bus<<16)|(slot<<11);
  if(cfgread(base)!=0x813910ecu)continue;
  status.present=1;
  uint32_t bar=cfgread(base+0x10);
  if(!(bar&1)||!(bar&0xfffcu))return 0;
  io=(uint16_t)(bar&0xfffcu);
  uint32_t cmd=cfgread(base+4);cfgwrite(base+4,cmd|5u);
  outb(io+0x52,0);outb(io+0x37,0x10);
  unsigned wait=1000000;while((inb(io+0x37)&0x10)&&wait--){}if(!wait)return 0;
  for(unsigned i=0;i<6;i++)status.mac[i]=inb(io+(uint16_t)i);
  outl(io+0x30,(uint32_t)(uintptr_t)rxring);
  outw(io+0x3c,0);outw(io+0x3e,0xffff);
  outl(io+0x44,(1u<<7)|(1u<<3)|(1u<<1)|1u);
  outw(io+0x38,0);outb(io+0x37,0x0c);
  rxpos=0;status.ready=1;return 1;
 }
 return 0;
}
static int send(const uint8_t *data,unsigned len){
 if(!status.ready||len<60||len>1514)return 0;
 unsigned t=txindex++&3u;uint16_t tsd=(uint16_t)(0x10+t*4);
 if(status.sent>=4&&!(inl(io+tsd)&((1u<<15)|(1u<<14))))return 0;
 copy(txbuf[t],data,len);
 outl(io+(uint16_t)(0x20+t*4),(uint32_t)(uintptr_t)txbuf[t]);
 outl(io+tsd,len);
 status.sent++;return 1;
}
int drvx_rtl8139_arp_probe(void){
 if(!status.ready)return 0;
 uint8_t frame[60]={0};
 for(unsigned i=0;i<6;i++){frame[i]=0xff;frame[i+6]=status.mac[i];frame[22+i]=status.mac[i];}
 frame[12]=0x08;frame[13]=0x06;
 put16(frame+14,1);put16(frame+16,0x0800);frame[18]=6;frame[19]=4;put16(frame+20,1);
 frame[28]=10;frame[29]=0;frame[30]=2;frame[31]=15;
 frame[38]=10;frame[39]=0;frame[40]=2;frame[41]=2;
 return send(frame,sizeof(frame));
}
void drvx_rtl8139_poll(void){
 if(!status.ready)return;
 uint16_t irq=inw(io+0x3e);if(irq)outw(io+0x3e,irq);
 for(unsigned count=0;count<16&&!(inb(io+0x37)&1);count++){
  unsigned p=rxpos&8191u;
  uint16_t flags=(uint16_t)(rxring[p]|((uint16_t)rxring[(p+1)&8191u]<<8));
  uint16_t length=(uint16_t)(rxring[(p+2)&8191u]|((uint16_t)rxring[(p+3)&8191u]<<8));
  if(!(flags&1)||length<4||length>1518){status.errors++;outb(io+0x37,0x04);break;}
  unsigned ethernet_len=(unsigned)length-4;
  if(ethernet_len>=42){
   uint8_t frame[42];for(unsigned i=0;i<42;i++)frame[i]=rxring[(p+4+i)&8191u];
   if(frame[12]==8&&frame[13]==6&&frame[20]==0&&frame[21]==2&&
      frame[28]==10&&frame[29]==0&&frame[30]==2&&frame[31]==2){
    copy(status.gateway_mac,frame+22,6);status.gateway_found=1;
   }
  }
  status.received++;
  rxpos=(uint16_t)((rxpos+length+4+3)&~3u);
  outw(io+0x38,(uint16_t)(rxpos-16));
 }
}
