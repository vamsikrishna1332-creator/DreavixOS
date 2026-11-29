#include "http_client.h"
static int eqprefix(const char *s,const char *p){while(*p){if(*s++!=*p++)return 0;}return 1;}
static int ishost(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='.';}
int drvx_url_parse(const char *url,drvx_url *out){
 if(!url||!out)return 0;
 const char *p=url;int tls;
 if(eqprefix(p,"https://")){p+=8;tls=1;}
 else if(eqprefix(p,"http://")){p+=7;tls=0;}
 else return 0;
 size_t n=0;while(ishost(*p)){if(n+1>=sizeof(out->host))return 0;
 out->host[n++]=*p++;}
 if(!n||out->host[0]=='.'||out->host[n-1]=='.')return 0;
 out->host[n]=0;unsigned port=tls?443:80;
 if(*p==':'){p++;port=0;int digits=0;while(*p>='0'&&*p<='9'){port=port*10+(unsigned)(*p++-'0');if(port>65535)return 0;digits++;}if(!digits||!port)return 0;}
 if(*p&&*p!='/'&&*p!='?'&&*p!='#')return 0;
 out->port=(uint16_t)port;out->tls=tls;n=0;
 if(*p=='/') {while(*p&&*p!='#'){if(n+1>=sizeof(out->path)||((unsigned char)*p)<32)return 0;
 out->path[n++]=*p++;}}
 else {out->path[n++]='/';if(*p=='?'){while(*p&&*p!='#'){if(n+1>=sizeof(out->path)||((unsigned char)*p)<32)return 0;
 out->path[n++]=*p++;}}}
 out->path[n]=0;return 1;
}
static int add(char *dst,size_t cap,size_t *n,const char *src){while(*src){if(*n+1>=cap)return 0;dst[(*n)++]=*src++;}dst[*n]=0;return 1;}
int drvx_http_get_request(const drvx_url *u,char *out,size_t cap){
 if(!u||!out||cap<64||!u->host[0]||!u->path[0])return 0;
 size_t n=0;out[0]=0;
 if(!add(out,cap,&n,"GET ")||!add(out,cap,&n,u->path)||!add(out,cap,&n," HTTP/1.1\r\nHost: ")||!add(out,cap,&n,u->host))return 0;
 if((u->tls&&u->port!=443)||(!u->tls&&u->port!=80)){
  unsigned v=u->port;char digits[6];int k=0;do{digits[k++]=(char)('0'+v%10);v/=10;}while(v);
  if(!add(out,cap,&n,":"))return 0;
  while(k){if(n+1>=cap)return 0;
 out[n++]=digits[--k];out[n]=0;}
 }
 if(!add(out,cap,&n,"\r\nUser-Agent: DreavixOS/0.1\r\nAccept: text/html, text/plain\r\nConnection: close\r\n\r\n"))return 0;
 return (int)n;
}
static int hexval(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
int drvx_http_decode_chunked(const char *data,size_t len,char *out,size_t cap,size_t *written){
 if(!data||!out||!written)return 0;
 size_t p=0,w=0;
 *written=0;
 for(size_t chunks=0;chunks<4096;chunks++){
  size_t size=0;int digits=0;
  while(p<len){int v=hexval(data[p]);if(v<0)break;if(size>(SIZE_MAX-(size_t)v)/16)return 0;
 size=size*16+(size_t)v;p++;digits++;if(digits>16)return 0;}
  if(!digits)return 0;
  while(p<len&&data[p]!='\r'){if(data[p]!=';'&&data[p]!=' '&&data[p]!='\t'&&data[p]!='-'&&data[p]!='_'&&!(data[p]>='0'&&data[p]<='9')&&!((data[p]>='a'&&data[p]<='z')||(data[p]>='A'&&data[p]<='Z')))return 0;p++;}
  if(p+1>=len||data[p]!='\r'||data[p+1]!='\n')return 0;
 p+=2;
  if(!size){*written=w;return 1;}
  if(size>len-p||size>cap-w)return 0;
  for(size_t i=0;i<size;i++)out[w++]=data[p++];
  if(p+1>=len||data[p]!='\r'||data[p+1]!='\n')return 0;
 p+=2;
 }
 return 0;
}
