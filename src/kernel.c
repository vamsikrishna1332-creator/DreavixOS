/* DreavixOS Genesis: standalone 32-bit x86 hobby kernel (no hosted runtime). */
#include <stdint.h>
#include "app_formats.h"
#include "rtl8139.h"
#include <stddef.h>

#define RGB(r,g,b) (((uint32_t)(r)<<16)|((uint32_t)(g)<<8)|(uint32_t)(b))
#define ROOT 65535u
#define ENTRY_COUNT 128
#define ENTRY_SECTORS 16
#define TABLE_LBA 129u
#define HEADER_LBA 128u
#define DATA_LBA 512u
#define DATA_BLOCKS 64u
#define MAX_FILE (DATA_BLOCKS*512u)
#define WALLPAPER_LBA 9000u
#define WALLPAPER_SECTORS (1024u*768u*2u/512u)
#define WALLPAPER_BUFFER ((volatile uint16_t*)(uintptr_t)0x00500000)
#define ARRAY_SIZE(a) (sizeof(a)/sizeof((a)[0]))

typedef struct __attribute__((packed)) { uint32_t address; uint16_t pitch,width,height; uint8_t bpp; } Video;
typedef struct __attribute__((packed)) {
    char name[32];
    uint32_t start_sector, size;
    uint8_t type, used;
    uint16_t parent;
    uint8_t reserved[20];
} Entry;
typedef char entry_size_must_be_64[(sizeof(Entry)==64)?1:-1];
extern uint8_t __bss_start, __bss_end;

static volatile uint32_t *fb;
static volatile uint32_t *screen_fb;
static int drawing_offscreen=0;
#define DREAVIX_BACKBUFFER ((volatile uint32_t*)(uintptr_t)0x01000000)

static int sw=1024,sh=768,stride=1024,pitchbytes=4096,depth=32;
static Entry entries[ENTRY_COUNT];
static uint8_t sector[512],fbuf[MAX_FILE];
static uint16_t cwd=ROOT;
static int fs_ready=0,wallpaper_loaded=0;
static int ui=0, file_sel=0, file_top=0, file_mode=0;
static char file_input[40];
static int mouse_x=540,mouse_y=320,mouse_ready=0,mouse_bytes=0,mouse_left=0;
static uint8_t mouse_packet[3];
static uint32_t cursor_cache[16*16];
static int shifted=0, caps=0;

static char history[22][84];
static int history_count=0;
static char command[128];
static unsigned cmdlen=0;
static char status_msg[90]="";
static char browser_url[128]="dreavix://home";
static char browser_history[8][128]={{"dreavix://home"}};
static int browser_pos=0,browser_count=1,browser_edit=0;
static char browser_notice[100]="HOST WEB BRIDGE OPTIONAL";

static inline uint8_t inb(uint16_t port){uint8_t b;__asm__ volatile("inb %1,%0":"=a"(b):"Nd"(port));return b;}
static inline uint16_t inw(uint16_t port){uint16_t b;__asm__ volatile("inw %1,%0":"=a"(b):"Nd"(port));return b;}
static inline void outb(uint16_t port,uint8_t b){__asm__ volatile("outb %0,%1"::"a"(b),"Nd"(port));}
static inline void outw(uint16_t port,uint16_t w){__asm__ volatile("outw %0,%1"::"a"(w),"Nd"(port));}
static inline void outl(uint16_t port,uint32_t value){__asm__ volatile("outl %0,%1"::"a"(value),"Nd"(port));}
static inline uint32_t inl(uint16_t port){uint32_t value;__asm__ volatile("inl %1,%0":"=a"(value):"Nd"(port));return value;}
static int starts(const char *s,const char *prefix);
/* COM1 host-assisted web transport. HTTPS is verified by the host bridge,
 * not by the DRAEVIX kernel. Do not use for passwords or sensitive sessions. */
#define WEB_MAX_TEXT 4096
static char web_text[WEB_MAX_TEXT];
static int web_loaded=0;
static int serial_available=0;
static void serial_init(void){
 outb(0x3f9,0);outb(0x3fb,0x80);outb(0x3f8,1);outb(0x3f9,0);
 outb(0x3fb,3);outb(0x3fa,0xc7);outb(0x3fc,3);
 serial_available=(inb(0x3fd)!=0xff);
}
static int serial_put(char c){
 for(unsigned i=0;i<2000000;i++)if(inb(0x3fd)&0x20){outb(0x3f8,(uint8_t)c);return 1;}
 return 0;
}
static int serial_get(char *c){
 for(unsigned i=0;i<10000000;i++)if(inb(0x3fd)&1){*c=(char)inb(0x3f8);return 1;}
 return 0;
}
static int web_bridge_get(const char *url){
 if(!serial_available)return 0;
 const char *p=url;if(!starts(p,"http://")&&!starts(p,"https://"))return 0;
 for(int i=0;p[i];i++)if((unsigned char)p[i]<33||(unsigned char)p[i]>126)return 0;
 const char *prefix="GET ";while(*prefix)if(!serial_put(*prefix++))return 0;
 for(int i=0;p[i];i++)if(!serial_put(p[i]))return 0;
 if(!serial_put('\n'))return 0;
 int n=0;char c;
 int received=0;
 while(n<WEB_MAX_TEXT-1&&serial_get(&c)){
  received++;
  if(c=='\0'){serial_put('A');break;}
  if(c!='\r')web_text[n++]=c;
  if(received%8==0)serial_put('A');
 }
 web_text[n]=0;
 return n>0;
}
static int rtl8139_detected=0;
static void pci_scan_network(void){
 for(unsigned bus=0;bus<256;bus++)for(unsigned slot=0;slot<32;slot++){
  outl(0xcf8,0x80000000u|(bus<<16)|(slot<<11));
  uint32_t id=inl(0xcfc);
  if(id==0x813910ecu){rtl8139_detected=1;return;}
 }
}
void *memcpy(void *dest,const void *src,size_t n){uint8_t *d=dest;const uint8_t *s=src;while(n--)*d++=*s++;return dest;}
static void memcopy(void *dest,const void *src,unsigned n){(void)memcpy(dest,src,n);}
void *memset(void *dest,int value,size_t n){volatile uint8_t *p=(volatile uint8_t*)dest;while(n--)*p++=(uint8_t)value;return dest;}
static void memzero(void *dest,unsigned n){uint8_t *d=dest;while(n--)*d++=0;}
static int slen(const char *s){int i=0;while(s[i])i++;return i;}
static int eq(const char *a,const char *b){while(*a&&*b&&*a==*b){a++;b++;}return *a==*b;}
static int starts(const char *s,const char *prefix){while(*prefix){if(*s++!=*prefix++)return 0;}return 1;}
static void scopy(char *dst,const char *src,int cap){int i=0;if(cap<1)return;while(i<cap-1&&src[i]){dst[i]=src[i];i++;}dst[i]=0;}
static void append(char *dst,const char *src,int cap){int l=slen(dst);if(l<cap)scopy(dst+l,src,cap-l);}
static void intstring(unsigned n,char *dst){char temp[12];int j=0,i=0;do{temp[j++]=(char)('0'+n%10);n/=10;}while(n&&j<11);while(j)dst[i++]=temp[--j];dst[i]=0;}
static char *strip(char *p){while(*p==' ')p++;int l=slen(p);while(l>0&&p[l-1]==' ')p[--l]=0;return p;}

/* ATA PIO IDE primary master: QEMU-oriented minimal persistent sector I/O. */
static int ata_wait(void){for(unsigned timeout=0;timeout<1000000;timeout++){uint8_t s=inb(0x1f7);if(s==0xff||s==0)return 0;if(!(s&0x80)){if(s&0x21)return 0;if(s&0x08)return 1;}}return 0;}
static void ata_begin(uint32_t lba,uint8_t cmd){outb(0x1f6,(uint8_t)(0xe0|((lba>>24)&15)));outb(0x1f2,1);outb(0x1f3,(uint8_t)lba);outb(0x1f4,(uint8_t)(lba>>8));outb(0x1f5,(uint8_t)(lba>>16));outb(0x1f7,cmd);}
static int ata_read(uint32_t lba,uint8_t *dst){ata_begin(lba,0x20);if(!ata_wait())return 0;for(int i=0;i<256;i++){uint16_t w=inw(0x1f0);dst[2*i]=w&255;dst[2*i+1]=w>>8;}return 1;}
static int ata_write(uint32_t lba,const uint8_t *src){ata_begin(lba,0x30);if(!ata_wait())return 0;for(int i=0;i<256;i++)outw(0x1f0,(uint16_t)(src[2*i]|(src[2*i+1]<<8)));outb(0x1f7,0xe7);for(unsigned k=0;k<100000;k++){uint8_t s=inb(0x1f7);if(!(s&0x80))return !(s&1);}return 0;}
static int fs_load(void){if(!ata_read(HEADER_LBA,sector)||!starts((const char*)sector,"DRVXFS1"))return 0;for(unsigned s=0;s<ENTRY_SECTORS;s++){if(!ata_read(TABLE_LBA+s,sector))return 0;memcopy(((uint8_t*)entries)+s*512,sector,512);}return 1;}
static int fs_save(void){if(!fs_ready)return 0;for(unsigned s=0;s<ENTRY_SECTORS;s++){memcopy(sector,((uint8_t*)entries)+s*512,512);if(!ata_write(TABLE_LBA+s,sector))return 0;}return 1;}
static int fs_find(uint16_t parent,const char *name){for(int i=0;i<ENTRY_COUNT;i++)if(entries[i].used&&entries[i].parent==parent&&eq(entries[i].name,name))return i;return -1;}
static int fs_new(uint16_t parent,const char *name,int folder){if(!fs_ready||!name[0]||slen(name)>31||fs_find(parent,name)>=0)return -1;for(int i=0;i<ENTRY_COUNT;i++)if(!entries[i].used){memzero(&entries[i],sizeof(Entry));scopy(entries[i].name,name,32);entries[i].parent=parent;entries[i].type=folder?2:1;entries[i].used=1;entries[i].start_sector=DATA_LBA+(uint32_t)i*DATA_BLOCKS;return fs_save()?i:-1;}return -1;}
static int fs_remove(int idx){if(idx<0||!entries[idx].used)return 0;if(entries[idx].type==2){for(int i=0;i<ENTRY_COUNT;i++)if(entries[i].used&&entries[i].parent==idx)return 0;}entries[idx].used=0;return fs_save();}
static int fs_read_file(int idx,uint8_t *dest){if(idx<0||entries[idx].type!=1||entries[idx].size>MAX_FILE)return -1;unsigned size=entries[idx].size;for(unsigned s=0;s<(size+511)/512;s++)if(!ata_read(entries[idx].start_sector+s,dest+s*512))return -1;return (int)size;}
static int fs_write_file(int idx,const uint8_t *data,unsigned size){if(idx<0||entries[idx].type!=1||size>MAX_FILE)return 0;for(unsigned s=0;s<(size+511)/512;s++){memzero(sector,512);unsigned off=s*512,n=size-off;if(n>512)n=512;memcopy(sector,data+off,n);if(!ata_write(entries[idx].start_sector+s,sector))return 0;}entries[idx].size=size;return fs_save();}
static int resolve(const char *path){if(eq(path,"."))return (int)cwd;if(eq(path,"..")){if(cwd==ROOT)return (int)ROOT;return entries[cwd].parent;}if(eq(path,"/"))return (int)ROOT;uint16_t parent=path[0]=='/'?ROOT:cwd;const char *p=path;if(*p=='/')p++;char item[32];while(*p){int n=0;while(*p&&*p!='/'){if(n<31)item[n++]=*p;p++;}item[n]=0;if(!n)return (int)parent;if(eq(item,".")){}else if(eq(item,"..")){if(parent!=ROOT)parent=entries[parent].parent;}else{int i=fs_find(parent,item);if(i<0)return -1;parent=(uint16_t)i;}if(*p=='/')p++;if(*p&&parent!=ROOT&&entries[parent].type!=2)return -1;}return (int)parent;}
static void path_text(uint16_t dir,char *dest,int cap){if(dir==ROOT){scopy(dest,"/",cap);return;}if(entries[dir].parent!=ROOT)path_text(entries[dir].parent,dest,cap);else scopy(dest,"/",cap);append(dest,entries[dir].name,cap);append(dest,"/",cap);}

/* 5x7 bitmap font, A-Z, digits and common punctuation. */
static const uint8_t glyphs[48][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,14},{17,17,17,31,17,17,17},
{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
{0,0,0,0,0,0,0},{0,4,4,4,0,4,0},{0,0,0,31,0,0,0},{0,0,0,0,0,12,12},{0,0,0,4,0,0,0},{0,0,2,4,8,16,0},{0,0,0,0,0,0,0},
{0,2,4,8,4,2,0},{0,0,31,0,31,0,0},{0,4,10,17,0,0,0},{0,0,0,0,0,0,4},{0,4,0,0,4,0,0}
};
static int glyph(char c){if(c>='A'&&c<='Z')return c-'A';if(c>='a'&&c<='z')return c-'a';if(c>='0'&&c<='9')return 26+c-'0';if(c=='!')return 37;if(c=='-')return 38;if(c=='.')return 39;if(c==':')return 40;if(c=='/')return 41;if(c=='<')return 43;if(c=='=')return 44;if(c=='^')return 45;if(c==',')return 46;if(c=='|')return 47;return 36;}
static void pixel(int x,int y,uint32_t c){
    if((unsigned)x>=(unsigned)sw||(unsigned)y>=(unsigned)sh)return;
    if(drawing_offscreen){fb[y*sw+x]=c;return;}if(depth==32){fb[y*stride+x]=c;return;}
    volatile uint8_t *p=((volatile uint8_t*)fb)+y*pitchbytes+x*3;
    p[0]=(uint8_t)c;p[1]=(uint8_t)(c>>8);p[2]=(uint8_t)(c>>16);
}
static uint32_t readpixel(int x,int y){
    if((unsigned)x>=(unsigned)sw||(unsigned)y>=(unsigned)sh)return 0;
    if(drawing_offscreen)return fb[y*sw+x];if(depth==32)return fb[y*stride+x];
    volatile uint8_t *p=((volatile uint8_t*)fb)+y*pitchbytes+x*3;
    return RGB(p[2],p[1],p[0]);
}
static void rect(int x,int y,int w,int h,uint32_t c){if(w<=0||h<=0)return;for(int j=0;j<h;j++)for(int i=0;i<w;i++)pixel(x+i,y+j,c);}
static void outline(int x,int y,int w,int h,uint32_t c){rect(x,y,w,2,c);rect(x,y+h-2,w,2,c);rect(x,y,2,h,c);rect(x+w-2,y,2,h,c);}
static void circle(int x,int y,int r,uint32_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)pixel(x+i,y+j,c);}
static void line(int x,int y,int a,int b,uint32_t c){int dx=a>x?a-x:x-a,sx=x<a?1:-1,dy=-(b>y?b-y:y-b),sy=y<b?1:-1,err=dx+dy;for(;;){pixel(x,y,c);if(x==a&&y==b)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}}
static void text(int x,int y,const char *s,uint32_t c,int scale){for(;*s;s++,x+=6*scale){int g=glyph(*s);for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(glyphs[g][j]&(16>>i))rect(x+i*scale,y+j*scale,scale,scale,c);}}
static void terminal_line(const char *s){if(history_count==22){for(int i=1;i<22;i++)memcopy(history[i-1],history[i],84);history_count=21;}scopy(history[history_count++],s,84);}
static void report(const char *s){terminal_line(s);scopy(status_msg,s,sizeof(status_msg));}
static void report_error(const char *s){report(s);}
static void append_num(char *s,unsigned n,int cap){char t[12];intstring(n,t);append(s,t,cap);}
static uint8_t rtc(int reg){outb(0x70,(uint8_t)reg);return inb(0x71);}
static unsigned from_bcd(unsigned b){return (b&15)+10*(b>>4);}
static void datetime(char *s){unsigned hour=from_bcd(rtc(4)),minute=from_bcd(rtc(2)),day=from_bcd(rtc(7)),month=from_bcd(rtc(8)),year=from_bcd(rtc(9));scopy(s,"20",45);append_num(s,year,45);append(s,"/",45);append_num(s,month,45);append(s,"/",45);append_num(s,day,45);append(s," ",45);append_num(s,hour,45);append(s,":",45);if(minute<10)append(s,"0",45);append_num(s,minute,45);}

/* Tiny bounded DAPP1 interpreted application format: no arbitrary native code execution.
 * Each line is PRINT <text>, ECHO <text>, or EXIT. All file I/O is read-only.
 * This is a first app execution milestone, not a process or security boundary. */
static void run_dapp(const char *name){
 int i=resolve(name);
 if(i<0||i==(int)ROOT||entries[i].type!=1){report_error("APP FILE NOT FOUND");return;}
 int n=fs_read_file(i,fbuf);
 if(n<6||n>4096){report_error("APP READ FAILED / TOO LARGE");return;}
 if(fbuf[0]!='D'||fbuf[1]!='A'||fbuf[2]!='P'||fbuf[3]!='P'||fbuf[4]!='1'||fbuf[5]!='\n'){
  report_error("NOT A DAPP1 APPLICATION");return;
 }
 int pc=6,steps=0;
 while(pc<n&&steps++<64){
  char instruction[84];int k=0;
  while(pc<n&&fbuf[pc]!='\n'&&k<83){char c=(char)fbuf[pc++];if(c>=32&&c<=126)instruction[k++]=c;}
  instruction[k]=0;
  while(pc<n&&fbuf[pc]!='\n')pc++;
  if(pc<n)pc++;
  if(eq(instruction,"EXIT")){report("APP EXITED");return;}
  if(starts(instruction,"PRINT "))terminal_line(instruction+6);
  else if(starts(instruction,"ECHO "))terminal_line(instruction+5);
  else if(instruction[0]){report_error("APP INVALID INSTRUCTION");return;}
 }
 if(steps>=64)report_error("APP STEP LIMIT");
 else report("APP FINISHED");
}

static void inspect_app(const char *name){
 int i=resolve(name);
 if(i<0||i==(int)ROOT||entries[i].type!=1){report_error("FILE NOT FOUND");return;}
 int n=fs_read_file(i,fbuf);
 if(n<0){report_error("READ FAILED");return;}
 drvx_app_kind kind=drvx_app_detect(fbuf,(size_t)n);
 report(drvx_app_kind_name(kind));
 if(kind==DRVX_APP_PE32||kind==DRVX_APP_PE64)report("EXE EXECUTION NEEDS PE LOADER AND WIN32 RUNTIME");
 else if(kind==DRVX_APP_APK)report("APK EXECUTION NEEDS ANDROID RUNTIME");
 else if(kind==DRVX_APP_DAPP1)report("USE RUN <PATH> TO EXECUTE DAPP1");
}
/* Genuine kernel command dispatcher, not a simulated POSIX shell. */
static void run_command(char *command_line){
    char original[128];scopy(original,strip(command_line),sizeof(original));
    if(!original[0])return;
    char echoed[84]="DRAEVIX> ";append(echoed,original,sizeof(echoed));terminal_line(echoed);
    char *arg=original;while(*arg&&*arg!=' ')arg++;if(*arg){*arg++=0;arg=strip(arg);}else arg="";
    if(eq(original,"help")){terminal_line("HELP CLEAR LS DIR PWD CD CAT TYPE");terminal_line("TOUCH MKDIR WRITE RM ECHO DATE RUN INSPECT");terminal_line("VER UNAME ABOUT REBOOT SHUTDOWN");terminal_line("F1 TERMINAL F2 ABOUT F3 FILES");}
    else if(eq(original,"clear")||eq(original,"cls"))history_count=0;
    else if(eq(original,"about")||eq(original,"ver")||eq(original,"version")||eq(original,"uname"))report("DREAVIXOS GENESIS - NATIVE X86 KERNEL");
    else if(eq(original,"run"))run_dapp(arg);
    else if(eq(original,"inspect"))inspect_app(arg);
    else if(eq(original,"echo"))report(arg);
    else if(eq(original,"date")){char s[45];datetime(s);report(s);}
    else if(eq(original,"pwd")){char path[128];path_text(cwd,path,sizeof(path));report(path);}
    else if(eq(original,"ls")||eq(original,"dir")){uint16_t dir=cwd;if(arg[0]){int index=resolve(arg);if(index<0){report_error("PATH NOT FOUND");return;}dir=(uint16_t)index;}char path[128];path_text(dir,path,sizeof(path));terminal_line(path);int count=0;for(int i=0;i<ENTRY_COUNT;i++)if(entries[i].used&&entries[i].parent==dir){char entry[84];scopy(entry,entries[i].type==2?"[DIR] ":"[FILE] ",84);append(entry,entries[i].name,84);if(entries[i].type==1){append(entry,"  ",84);append_num(entry,entries[i].size,84);append(entry," B",84);}terminal_line(entry);count++;}if(!count)terminal_line("(EMPTY DIRECTORY)");}
    else if(eq(original,"cd")){int index=resolve(arg[0]?arg:"/");if(index<0||(index!=(int)ROOT&&entries[index].type!=2))report_error("NOT A DIRECTORY");else cwd=(uint16_t)index;}
    else if(eq(original,"mkdir")||eq(original,"touch")){if(!arg[0]||slen(arg)>31||arg[0]=='/'||eq(arg,".."))report_error("USAGE: MKDIR/TOUCH <NAME> (CURRENT DIR)");else if(fs_new(cwd,arg,eq(original,"mkdir"))<0)report_error("CREATE FAILED / NAME EXISTS");else report("CREATED");}
    else if(eq(original,"rm")||eq(original,"del")){int i=resolve(arg);if(i<0||i==(int)ROOT)report_error("FILE NOT FOUND");else if(!fs_remove(i))report_error("DELETE FAILED (DIRECTORY NOT EMPTY?)");else report("REMOVED");}
    else if(eq(original,"cat")||eq(original,"type")){int i=resolve(arg);if(i<0||i==(int)ROOT||entries[i].type!=1)report_error("FILE NOT FOUND");else{int n=fs_read_file(i,fbuf);if(n<0)report_error("DISK READ FAILED");else{char current[80];int j=0;for(int p=0;p<n&&p<4096;p++){char c=(char)fbuf[p];if(c=='\r')continue;if(c=='\n'||j==70){current[j]=0;terminal_line(current);j=0;}if(c!='\n'&&c>=32&&c<127&&j<71)current[j++]=c;}if(j){current[j]=0;terminal_line(current);}if(n>4096)terminal_line("(FILE TRUNCATED IN VIEW)");}}}
    else if(eq(original,"write")){char *data=arg;while(*data&&*data!=' ')data++;if(!*data){report_error("USAGE: WRITE <NAME> <TEXT>");return;}*data++=0;int i=resolve(arg);if(i<0&&slen(arg)<32)i=fs_new(cwd,arg,0);if(i<0||i==(int)ROOT||entries[i].type!=1)report_error("UNABLE TO WRITE FILE");else if(fs_write_file(i,(const uint8_t*)data,(unsigned)slen(data)))report("FILE SAVED TO DISK");else report_error("DISK WRITE FAILED");}
    else if(eq(original,"reboot")){outb(0x64,0xfe);report("REBOOT REQUESTED");}
    else if(eq(original,"shutdown")||eq(original,"poweroff")){outw(0x604,0x2000);outw(0xb004,0x2000);report("SHUTDOWN REQUESTED (QEMU)");}
    else if(eq(original,"exe")||eq(original,"apk")||eq(original,"wine")){report("NOT SUPPORTED: NO WIN32/ANDROID RUNTIME");}
    else{report_error("UNKNOWN COMMAND. TYPE HELP");}
}

/* Original graphical desktop inspired by the supplied purple Deepin reference. */
static void wallpaper_fallback(void){
    for(int y=0;y<sh;y++){for(int x=0;x<sw;x++){int red=127-x*113/sw-y*20/sh,blue=224-x*130/sw+y*12/sh;pixel(x,y,RGB(red,0,blue));}}
    int cx=sw*54/100,cy=sh*52/100;
    for(int orbit=0;orbit<6;orbit++){
        int rx=sw*(25+orbit*4)/100,ry=sh*(11+orbit*3)/100;
        for(int phase=0;phase<1024;phase++){
            int x=cx-rx+2*rx*phase/1024;
            int f=phase<512?phase:1024-phase;
            int q=(int)(((int64_t)ry*4*f*(512-f))/(512*512));
            int slope=(x-cx)/3;
            pixel(x,cy-q-slope,RGB(122,66,190));
            pixel(x,cy+q-slope,RGB(100,69,169));
        }
    }
    int px=sw*46/100,py=sh*41/100,r=sh/8;
    for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++)if(x*x+y*y<=r*r){int l=(r-x-y)/3;int rr=118+l*2,gg=30+l,bb=216+l;if(rr<0)rr=0;if(rr>255)rr=255;if(gg<0)gg=0;if(gg>255)gg=255;if(bb<0)bb=0;if(bb>255)bb=255;pixel(px+x,py+y,RGB(rr,gg,bb));}
    for(int x=-r*13/10;x<r*15/10;x++){int y=py+r/3-x/3+(x*x)/(r*10);for(int z=-8;z<=8;z++)pixel(px+x,y+z,RGB(248,(unsigned)(140+z*3),(unsigned)(182+z*3)));}
    circle(px+r/5,py-r/3,r/7,RGB(102,28,230));circle(px-r/2,py-r/5,r/11,RGB(130,56,215));
    circle(sw*79/100,sh*29/100,sh/29,RGB(204,69,233));
    circle(sw*60/100,sh*72/100,sh/37,RGB(239,111,215));
    line(sw*60/100+7,sh*72/100,sw*60/100+12,sh*65/100,RGB(252,111,201));
    circle(sw*34/100,sh*72/100,sh/67,RGB(225,89,224));
    line(sw*34/100+3,sh*72/100,sw*34/100+6,sh*67/100,RGB(251,133,207));
    circle(sw*23/100,sh*80/100,sh/84,RGB(230,114,224));
}
static void wallpaper(void){
    if(!wallpaper_loaded||sw!=1024||sh!=768){wallpaper_fallback();return;}
    for(int y=0;y<768;y++){
        for(int x=0;x<1024;x++){
            uint16_t v=WALLPAPER_BUFFER[y*1024+x];
            uint8_t r=(uint8_t)(((v>>11)&31)*255/31);
            uint8_t g=(uint8_t)(((v>>5)&63)*255/63);
            uint8_t b=(uint8_t)((v&31)*255/31);
            pixel(x,y,RGB(r,g,b));
        }
    }
}
static void load_wallpaper(void){
    for(unsigned s=0;s<WALLPAPER_SECTORS;s++){
        if(!ata_read(WALLPAPER_LBA+s,sector)){wallpaper_loaded=0;return;}
        for(unsigned j=0;j<256;j++)WALLPAPER_BUFFER[s*256+j]=(uint16_t)(sector[2*j]|(sector[2*j+1]<<8));
    }
    wallpaper_loaded=1;
}
static void browser_round_rect(int x,int y,int w,int h,int r,uint32_t color);
static void tile(int x,int y,int id){
 uint32_t colors[]={RGB(67,109,221),RGB(34,165,154),RGB(126,78,209),RGB(74,100,231),RGB(56,143,189)};
 browser_round_rect(x+1,y+2,36,36,9,RGB(47,25,99));
 browser_round_rect(x,y,36,36,9,colors[id%5]);
 if(id==0){rect(x+8,y+9,20,14,RGB(224,240,255));rect(x+10,y+11,16,10,RGB(41,73,142));rect(x+16,y+24,4,4,RGB(241,243,255));rect(x+12,y+28,12,2,RGB(241,243,255));}
 else if(id==1){browser_round_rect(x+11,y+7,14,23,3,RGB(232,253,250));rect(x+14,y+11,8,2,RGB(34,165,154));}
 else if(id==2){text(x+14,y+14,"A",RGB(255,255,255),1);}
 else if(id==3){circle(x+18,y+18,11,RGB(229,242,255));circle(x+21,y+15,8,colors[id%5]);}
 else{browser_round_rect(x+7,y+9,22,19,4,RGB(226,248,255));rect(x+11,y+13,14,11,RGB(56,143,189));}
}
static void dock(void){
 int dw=382,dx=(sw-dw)/2,dy=sh-55;
 browser_round_rect(dx+3,dy+4,dw,50,15,RGB(38,18,83));
 browser_round_rect(dx,dy,dw,50,15,RGB(231,221,249));
 for(int i=0;i<9;i++)tile(dx+15+i*39,dy+6,i%5);
 char date[45];datetime(date);
 browser_round_rect(sw-150,12,140,30,10,RGB(58,33,114));
 text(sw-141,23,date,RGB(244,234,255),1);
}
static void desktop(void){
 wallpaper();
 const char *names[]={"COMPUTER","MANUAL","TRANSLATE","BROWSER","DREAVIX HOME"};
 for(int i=0;i<5;i++){
  int y=18+i*96;
  browser_round_rect(18,y-5,100,82,12,RGB(61,30,123));
  tile(48,y,i);
  text(24,y+46,names[i],RGB(255,255,255),1);
 }
 dock();
}
static void frame(int x,int y,int w,int h,const char *title){rect(x,y,w,h,RGB(27,18,59));rect(x,y,w,39,RGB(91,31,158));outline(x,y,w,h,RGB(143,82,200));text(x+17,y+12,title,RGB(248,245,255),2);text(x+w-34,y+12,"X",RGB(255,154,178),2);}
static void draw_terminal(void){int x=sw/8,y=sh/8,w=sw*3/4,h=sh*3/4;frame(x,y,w,h,"DREAVIX TERMINAL");text(x+18,y+52,"NATIVE COMMAND CONSOLE  -  TYPE HELP",RGB(107,242,211),1);int rows=(h-132)/17;if(rows>19)rows=19;int start=history_count-rows;if(start<0)start=0;for(int j=start;j<history_count;j++)text(x+18,y+75+(j-start)*17,history[j],RGB(227,216,249),1);char prompt[146]="DREAVIX> ";append(prompt,command,sizeof(prompt));text(x+18,y+h-33,prompt,RGB(128,241,199),1);}
static int file_list(int *items){int count=0;for(int i=0;i<ENTRY_COUNT;i++)if(entries[i].used&&entries[i].parent==cwd)items[count++]=i;return count;}
static void browser_round_rect(int x,int y,int w,int h,int r,uint32_t color);
static void draw_files(void){
 int x=sw/7,y=sh/9,w=sw*5/7,h=sh*7/9;
 browser_round_rect(x+6,y+8,w,h,15,RGB(27,18,58));
 browser_round_rect(x,y,w,h,14,RGB(250,249,254));
 browser_round_rect(x,y,w,57,14,RGB(78,51,148));
 rect(x,y+36,w,21,RGB(78,51,148));
 text(x+22,y+21,"DRAEVIX  /  FILES",RGB(255,255,255),2);
 browser_round_rect(x+w-47,y+13,30,29,7,RGB(242,217,231));
 text(x+w-38,y+22,"X",RGB(151,62,99),1);
 rect(x,y+57,w,55,RGB(241,238,249));
 char path[128];path_text(cwd,path,sizeof(path));
 browser_round_rect(x+20,y+69,w-40,31,8,RGB(255,255,255));
 text(x+33,y+80,path,RGB(73,55,125),1);
 rect(x+0,y+112,142,h-170,RGB(237,233,247));
 text(x+18,y+135,"QUICK ACCESS",RGB(106,84,149),1);
 text(x+19,y+171,"HOME",RGB(82,62,136),1);
 text(x+19,y+203,"DOCUMENTS",RGB(82,62,136),1);
 text(x+19,y+235,"DOWNLOADS",RGB(82,62,136),1);
 text(x+19,y+282,"F3  FILES",RGB(120,109,150),1);
 text(x+19,y+304,"F4  WEB",RGB(120,109,150),1);
 text(x+159,y+133,"NAME",RGB(111,101,143),1);
 text(x+w-91,y+133,"SIZE",RGB(111,101,143),1);
 rect(x+151,y+147,w-166,1,RGB(222,217,235));
 int items[ENTRY_COUNT],count=file_list(items);
 if(file_sel>=count)file_sel=count?count-1:0;
 if(file_sel<file_top)file_top=file_sel;
 int rows=(h-238)/26;if(rows<1)rows=1;
 if(file_sel>=file_top+rows)file_top=file_sel-rows+1;
 int end=file_top+rows;if(end>count)end=count;
 for(int j=file_top;j<end;j++){
  int i=items[j],cy=y+159+(j-file_top)*26;
  if(j==file_sel)browser_round_rect(x+152,cy-5,w-166,25,6,RGB(222,214,245));
  browser_round_rect(x+163,cy-2,20,18,4,entries[i].type==2?RGB(224,183,97):RGB(106,163,216));
  text(x+169,cy+4,entries[i].type==2?"D":"F",RGB(255,255,255),1);
  text(x+192,cy+3,entries[i].name,RGB(58,49,94),1);
  if(entries[i].type==1){char size[16];intstring(entries[i].size,size);text(x+w-92,cy+3,size,RGB(105,94,135),1);}
 }
 if(!count)text(x+180,y+206,"THIS FOLDER IS EMPTY",RGB(132,120,155),1);
 rect(x,y+h-58,w,58,RGB(239,235,249));
 text(x+18,y+h-43,"UP/DOWN  ENTER OPEN  BACKSPACE UP",RGB(85,67,131),1);
 text(x+18,y+h-24,"N FILE   M FOLDER   R RENAME   D DELETE",RGB(85,67,131),1);
 if(file_mode){
  browser_round_rect(x+68,y+h/2-56,w-136,112,12,RGB(85,59,151));
  text(x+87,y+h/2-35,file_mode==1?"NEW FILE":file_mode==2?"NEW FOLDER":"RENAME",RGB(255,255,255),2);
  browser_round_rect(x+87,y+h/2-4,w-174,39,8,RGB(250,248,255));
  text(x+99,y+h/2+9,file_input,RGB(65,42,130),1);
 }
}
static void redraw(void);
static void browser_round_rect(int x,int y,int w,int h,int r,uint32_t color){
 if(w<=0||h<=0)return;
 if(r<0)r=0;if(r>w/2)r=w/2;if(r>h/2)r=h/2;
 rect(x+r,y,w-2*r,h,color);rect(x,y+r,r,h-2*r,color);rect(x+w-r,y+r,r,h-2*r,color);
 for(int dy=0;dy<r;dy++)for(int dx=0;dx<r;dx++){
  int xx=r-dx-1,yy=r-dy-1;
  if(xx*xx+yy*yy<=r*r){
   pixel(x+dx,y+dy,color);pixel(x+w-1-dx,y+dy,color);
   pixel(x+dx,y+h-1-dy,color);pixel(x+w-1-dx,y+h-1-dy,color);
  }
 }
}
static void browser_button(int x,int y,const char *glyph,int active){
 browser_round_rect(x,y,38,36,8,active?RGB(224,218,245):RGB(239,236,249));
 text(x+14,y+13,glyph,active?RGB(77,48,145):RGB(119,111,143),1);
}
static void draw_browser(void){
 int x=sw/14,y=sh/16,w=sw*6/7,h=sh*7/8;
 if(w<590){x=12;w=sw-24;}if(h<430){y=12;h=sh-24;}
 /* Light browser chrome, independent of the desktop's pixel-art window frame. */
 browser_round_rect(x+5,y+7,w,h,15,RGB(28,14,68));
 browser_round_rect(x,y,w,h,14,RGB(249,248,253));
 rect(x,y+15,w,101,RGB(249,248,253));
 browser_round_rect(x+14,y+12,176,36,9,RGB(230,223,247));
 text(x+28,y+25,"DREAVIX  /  NEW TAB",RGB(71,42,128),1);
 browser_round_rect(x+w-48,y+13,30,29,7,RGB(251,221,229));
 text(x+w-38,y+21,"X",RGB(167,65,100),1);
 rect(x,y+52,w,1,RGB(226,221,239));
 browser_button(x+16,y+64,"<",browser_pos>0);
 browser_button(x+59,y+64,">",browser_pos+1<browser_count);
 browser_button(x+102,y+64,"R",1);
 browser_round_rect(x+151,y+64,w-224,36,10,browser_edit?RGB(223,215,246):RGB(238,235,247));
 text(x+165,y+77,browser_url,RGB(62,50,91),1);
 if(browser_edit)text(x+w-93,y+77,"|",RGB(105,58,183),1);
 browser_round_rect(x+w-62,y+64,44,36,10,RGB(115,68,204));
 text(x+w-47,y+77,"GO",RGB(255,255,255),1);
 rect(x,y+114,w,h-114,RGB(250,249,254));
 /* Native home page. Keep text at 1x instead of scaling the 5x7 bitmap to 3x. */
 int cx=x+w/2;
 circle(cx,y+215,43,RGB(230,221,252));
 circle(cx,y+215,29,RGB(129,78,215));
 circle(cx-9,y+208,9,RGB(204,179,252));
 text(cx-49,y+280,"D R E A V I X",RGB(73,43,139),2);
 text(cx-65,y+317,"YOUR WEB STARTS HERE",RGB(119,107,150),1);
 browser_round_rect(cx-185,y+347,370,49,13,RGB(239,235,249));
 text(cx-164,y+365,"TYPE AN ADDRESS ABOVE TO EXPLORE",RGB(96,80,133),1);
 browser_round_rect(cx-185,y+418,370,76,12,RGB(248,232,239));
 text(cx-167,y+435,"NETWORK STATUS",RGB(125,52,89),1);
 text(cx-167,y+457,drvx_rtl8139_get_status()->gateway_found?"ETHERNET ARP GATEWAY FOUND":serial_available?"HOST WEB BRIDGE / COM1":"NO GATEWAY - OFFLINE",RGB(150,67,102),1);
 if(web_loaded){
  int left=x+44,top=y+138,limit=y+h-70,at=0,row=0;
  browser_round_rect(x+20,y+122,w-40,h-173,9,RGB(255,255,255));
  text(left,top,"WEB PAGE TEXT  /  HOST VERIFIED",RGB(87,58,155),1);
  top+=27;
  while(web_text[at]&&top+13<limit&&row++<32){
   char line[110];int j=0;
   while(web_text[at]&&web_text[at]!='\n'&&j<92)line[j++]=web_text[at++];
   if(web_text[at]=='\n')at++;
   line[j]=0;text(left,top,line,RGB(65,55,90),1);top+=16;
  }
 }
 if(!eq(browser_url,"dreavix://home")){
  browser_round_rect(cx-185,y+511,370,42,10,RGB(239,235,249));
  text(cx-165,y+527,browser_notice,RGB(115,65,144),1);
 }
 text(x+25,y+h-29,"DRAEVIX NATIVE ENGINE  |  PREVIEW",RGB(140,132,158),1);
}
static void browser_navigate(void){
 browser_edit=0;
 if(!browser_url[0])scopy(browser_url,"dreavix://home",sizeof(browser_url));
 if(eq(browser_url,"dreavix://home")){web_loaded=0;scopy(browser_notice,"WELCOME TO THE OFFLINE START PAGE",sizeof(browser_notice));}
 else{
  web_loaded=web_bridge_get(browser_url);
  scopy(browser_notice,web_loaded?"LOADED VIA HOST WEB BRIDGE":"WEB BRIDGE UNAVAILABLE",sizeof(browser_notice));
 }
 if(browser_pos<7){browser_pos++;browser_count=browser_pos+1;}else{for(int i=1;i<8;i++)scopy(browser_history[i-1],browser_history[i],128);browser_pos=7;browser_count=8;}
 scopy(browser_history[browser_pos],browser_url,128);
}
static void browser_key(uint8_t sc,char letter){
 if(sc==0x0e&&browser_edit){int n=slen(browser_url);if(n)browser_url[n-1]=0;}
 else if(sc==0x1c)browser_navigate();
 else if(letter&&browser_edit){int n=slen(browser_url);if(n<sizeof(browser_url)-2){browser_url[n]=letter;browser_url[n+1]=0;}}
 redraw();
}
static void draw_about(void){int x=sw/4,y=sh/4,w=sw/2,h=sh/2;frame(x,y,w,h,"ABOUT DREAVIX");text(x+24,y+68,"DREAVIXOS 3.0 GENESIS",RGB(208,163,255),2);text(x+24,y+110,"STANDALONE 32 BIT X86 KERNEL",RGB(205,228,247),1);text(x+24,y+134,"NO LINUX / NO PYTHON RUNTIME",RGB(205,228,247),1);text(x+24,y+165,"PROJECT: VAMSIKRISHNA1332-CREATOR",RGB(154,237,225),1);text(x+24,y+192,"AI ASSISTANCE: OPENAI CHATGPT",RGB(154,237,225),1);text(x+24,y+231,fs_ready?"PERSISTENT DRIVE: READY":"PERSISTENT DRIVE: UNAVAILABLE",RGB(250,214,168),1);}
static void mouse_erase(void){if(!mouse_ready)return;for(int j=0;j<16;j++)for(int i=0;i<16;i++)if((unsigned)(mouse_x+i)<(unsigned)sw&&(unsigned)(mouse_y+j)<(unsigned)sh)pixel(mouse_x+i,mouse_y+j,cursor_cache[j*16+i]);}
static void mouse_draw(void){if(!mouse_ready)return;for(int j=0;j<16;j++)for(int i=0;i<16;i++){int x=mouse_x+i,y=mouse_y+j;cursor_cache[j*16+i]=readpixel(x,y);}for(int j=0;j<15;j++)for(int i=0;i<13-j/2;i++)if(i==0||j==0||i==12-j/2||i<3)pixel(mouse_x+i,mouse_y+j,RGB(250,250,255));}
static void draw(void){fb=DREAVIX_BACKBUFFER;drawing_offscreen=1;desktop();if(ui==1)draw_terminal();else if(ui==2)draw_about();else if(ui==3)draw_files();else if(ui==4)draw_browser();if(status_msg[0]){rect(0,sh-67,sw,23,RGB(42,26,95));text(16,sh-60,status_msg,RGB(248,227,255),1);}mouse_draw();
 drawing_offscreen=0;fb=screen_fb;
 if(depth==32){for(int y=0;y<sh;y++)for(int x=0;x<sw;x++)screen_fb[y*stride+x]=DREAVIX_BACKBUFFER[y*sw+x];}
 else {volatile uint8_t *dst=(volatile uint8_t*)screen_fb;for(int y=0;y<sh;y++)for(int x=0;x<sw;x++){uint32_t c=DREAVIX_BACKBUFFER[y*sw+x];size_t at=(size_t)y*(size_t)pitchbytes+(size_t)x*3;dst[at]=(uint8_t)c;dst[at+1]=(uint8_t)(c>>8);dst[at+2]=(uint8_t)(c>>16);}}
}
static void redraw(void){draw();}
static void open_ui(int mode){ui=mode;file_mode=0;status_msg[0]=0;redraw();}

static char key_decode(uint8_t sc){static const char basic[128]={[0x02]='1',[0x03]='2',[0x04]='3',[0x05]='4',[0x06]='5',[0x07]='6',[0x08]='7',[0x09]='8',[0x0a]='9',[0x0b]='0',[0x0c]='-',[0x0d]='=',[0x10]='q',[0x11]='w',[0x12]='e',[0x13]='r',[0x14]='t',[0x15]='y',[0x16]='u',[0x17]='i',[0x18]='o',[0x19]='p',[0x1a]='[',[0x1b]=']',[0x1e]='a',[0x1f]='s',[0x20]='d',[0x21]='f',[0x22]='g',[0x23]='h',[0x24]='j',[0x25]='k',[0x26]='l',[0x27]=';',[0x28]='\'',[0x2b]='\\',[0x2c]='z',[0x2d]='x',[0x2e]='c',[0x2f]='v',[0x30]='b',[0x31]='n',[0x32]='m',[0x33]=',',[0x34]='.',[0x35]='/',[0x39]=' '};char c=basic[sc];if(c>='a'&&c<='z')return (shifted^caps)?(char)(c-32):c;if(shifted){if(c=='-')return '_';if(c=='=')return '+';if(c=='/')return '?';if(c=='.')return '>';if(c==',')return '<';if(c=='1')return '!';}return c;}
static void files_key(uint8_t sc,char letter){if(file_mode){int n=slen(file_input);if(sc==0x01){file_mode=0;}else if(sc==0x0e&&n)file_input[n-1]=0;else if(sc==0x1c){if(file_mode==3){int items[ENTRY_COUNT];int count=file_list(items);if(file_sel<count&&file_input[0]&&slen(file_input)<32&&fs_find(cwd,file_input)<0){scopy(entries[items[file_sel]].name,file_input,32);fs_save();scopy(status_msg,"RENAMED",sizeof(status_msg));}}else{int i=fs_new(cwd,file_input,file_mode==2);scopy(status_msg,i>=0?"CREATED":"CREATE FAILED",sizeof(status_msg));}file_mode=0;}else if(letter&&n<31){file_input[n]=letter;file_input[n+1]=0;}redraw();return;}
    int items[ENTRY_COUNT],count=file_list(items);if(sc==0x48&&file_sel>0)file_sel--;else if(sc==0x50&&file_sel<count-1)file_sel++;else if(sc==0x0e){if(cwd!=ROOT)cwd=entries[cwd].parent;file_sel=file_top=0;}else if(sc==0x1c&&file_sel<count){int idx=items[file_sel];if(entries[idx].type==2){cwd=(uint16_t)idx;file_sel=file_top=0;}else{int n=fs_read_file(idx,fbuf);if(n>=0){open_ui(1);char s[84]="OPEN: ";append(s,entries[idx].name,84);terminal_line(s);char t[80];int j=0;for(int k=0;k<n&&k<1024;k++){char c=fbuf[k];if(c=='\n'||j>70){t[j]=0;terminal_line(t);j=0;}if(c>=32&&c<127)t[j++]=c;}if(j){t[j]=0;terminal_line(t);}redraw();return;}}}
    else if(letter=='n'||letter=='N'||letter=='m'||letter=='M'||letter=='r'||letter=='R'){file_mode=(letter=='n'||letter=='N')?1:(letter=='m'||letter=='M')?2:3;file_input[0]=0;}
    else if((letter=='d'||letter=='D')&&file_sel<count){if(fs_remove(items[file_sel]))scopy(status_msg,"DELETED",sizeof(status_msg));else scopy(status_msg,"DELETE FAILED - FOLDER NOT EMPTY",sizeof(status_msg));}
    redraw();}
static void keyboard(uint8_t sc){if(sc==0x2a||sc==0x36){shifted=1;return;}if(sc==0xaa||sc==0xb6){shifted=0;return;}if(sc&128)return;if(sc==0x3a){caps^=1;return;}if(sc==0x01){open_ui(0);return;}if(sc==0x3b){open_ui(1);return;}if(sc==0x3c){open_ui(2);return;}if(sc==0x3d){open_ui(3);return;}if(sc==0x3e){open_ui(4);return;}char c=key_decode(sc);if(ui==3){files_key(sc,c);return;}if(ui==4){browser_key(sc,c);return;}if(ui!=1)return;if(sc==0x0e&&cmdlen){command[--cmdlen]=0;}else if(sc==0x1c){command[cmdlen]=0;run_command(command);command[0]=0;cmdlen=0;}else if(c&&cmdlen<sizeof(command)-2){command[cmdlen++]=c;command[cmdlen]=0;}redraw();}

/* PS/2 auxiliary mouse, optional: nonfatal if missing. */
static int ps2_wait_input(void){for(int i=0;i<200000;i++)if(!(inb(0x64)&2))return 1;return 0;}
static int ps2_wait_output(void){for(int i=0;i<200000;i++)if(inb(0x64)&1)return 1;return 0;}
static void ps2_cmd(uint8_t b){if(ps2_wait_input())outb(0x64,b);}
static void ps2_data(uint8_t b){if(ps2_wait_input())outb(0x60,b);}
static void mouse_send(uint8_t b){ps2_cmd(0xd4);ps2_data(b);if(ps2_wait_output())(void)inb(0x60);}
static void mouse_init(void){ps2_cmd(0xa8);ps2_cmd(0x20);if(!ps2_wait_output())return;uint8_t b=inb(0x60);ps2_cmd(0x60);ps2_data((uint8_t)(b|2));mouse_send(0xf6);mouse_send(0xf4);mouse_ready=1;mouse_x=sw/2;mouse_y=sh/2;}
static void mouse_click(void){int y=mouse_y,x=mouse_x;if(ui){int ox=ui==1?sw/8:ui==2?sw/4:ui==4?sw/14:sw/7,oy=ui==1?sh/8:ui==2?sh/4:ui==4?sh/16:sh/9;int ww=ui==1?sw*3/4:ui==2?sw/2:ui==4?sw*6/7:sw*5/7;if(x>ox+ww-44&&x<ox+ww&&y>=oy&&y<oy+42){open_ui(0);return;}}if(ui==0){if(x<120&&y<5*96+40){int index=y/96;if(index==0||index==4)open_ui(3);else if(index==1)open_ui(2);else if(index==3)open_ui(4);else open_ui(1);}else if(y>sh-55&&x>sw/2-176&&x<sw/2+176){int i=(x-(sw/2-176)-15)/39;if(i<0||i>8)return;open_ui(i==2?3:i==3?4:i==4?2:1);}}else if(ui==4){int ox=sw/14,oy=sh/16,ww=sw*6/7;if(ww<590){ox=12;ww=sw-24;}if(y>=oy+64&&y<oy+102){if(x>=ox+151&&x<ox+ww-72){browser_edit=1;}else if(x>=ox+16&&x<ox+54&&browser_pos>0){browser_pos--;scopy(browser_url,browser_history[browser_pos],sizeof(browser_url));}else if(x>=ox+59&&x<ox+97&&browser_pos+1<browser_count){browser_pos++;scopy(browser_url,browser_history[browser_pos],sizeof(browser_url));}else if(x>=ox+102&&x<ox+140){browser_navigate();}else if(x>=ox+ww-62&&x<ox+ww-18){browser_navigate();}redraw();}}else if(ui==3){int ox=sw/7,oy=sh/9,ww=sw*5/7;if(x>ox+10&&x<ox+ww-10&&y>oy+90&&y<oy+90+18*21){int list=file_top+(y-(oy+90))/21;int items[ENTRY_COUNT],count=file_list(items);if(list<count){file_sel=list;redraw();}}}}
static void mouse_input(uint8_t b){if(mouse_bytes==0&&!(b&8))return;mouse_packet[mouse_bytes++]=b;if(mouse_bytes<3)return;mouse_bytes=0;uint8_t f=mouse_packet[0];if(f&0xc0)return;int dx=(int8_t)mouse_packet[1],dy=(int8_t)mouse_packet[2];mouse_erase();mouse_x+=dx;mouse_y-=dy;if(mouse_x<0)mouse_x=0;if(mouse_y<0)mouse_y=0;if(mouse_x>sw-16)mouse_x=sw-16;if(mouse_y>sh-16)mouse_y=sh-16;mouse_draw();int new_left=(f&1)!=0;if(new_left&&!mouse_left)mouse_click();mouse_left=new_left;}

__attribute__((section(".text.entry"))) void kernel_main(Video *video){
    outb(0xe9,'K');outb(0xe9,(uint8_t)('0'+video->bpp/8));
    for(uint8_t *p=&__bss_start;p<&__bss_end;p++)*p=0;
    if((video->bpp!=32&&video->bpp!=24)||video->width<640||video->height<480){volatile uint8_t *v=(volatile uint8_t*)0xa0000;for(unsigned i=0;i<64000;i++)v[i]=(uint8_t)((i/320/8)%16);for(;;)__asm__ volatile("hlt");}
    fb=(volatile uint32_t*)(uintptr_t)video->address;screen_fb=fb;depth=video->bpp;pitchbytes=video->pitch;stride=video->pitch/4;sw=video->width;sh=video->height;
    memzero(entries,sizeof(entries));memzero(history,sizeof(history));
    serial_init();pci_scan_network();drvx_rtl8139_init();drvx_rtl8139_arp_probe();outb(0xe9,rtl8139_detected?'N':'n');
    fs_ready=fs_load();outb(0xe9,fs_ready?'F':'f');
    load_wallpaper();outb(0xe9,wallpaper_loaded?'W':'w');
    terminal_line("WELCOME TO DREAVIXOS GENESIS");
    terminal_line("NATIVE X86 SYSTEM - NO HOST OPERATING SYSTEM");
    terminal_line(fs_ready?"DISK-BACKED FILESYSTEM ONLINE":"DISK OFFLINE: FILE COMMANDS DISABLED");
    terminal_line("TYPE HELP FOR COMMANDS");
    mouse_init();draw();outb(0xe9,'G');
    for(;;){drvx_rtl8139_poll();uint8_t status=inb(0x64);if(status&1){uint8_t value=inb(0x60);if(status&0x20)mouse_input(value);else keyboard(value);}__asm__ volatile("pause");}
}
