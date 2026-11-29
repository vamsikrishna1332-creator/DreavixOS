#include "../src/net_protocol.h"
#include "../src/web_render.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 uint8_t eth[34]={0},icmp[8]={8,0,0,0,0,1,0,1},reply[8],dns[256],ip[4];drvx_ethernet e;drvx_ipv4 v;drvx_dns info;drvx_http_response h;
 eth[12]=8;eth[13]=0;assert(drvx_ethernet_parse(eth,sizeof eth,&e)&&e.ethertype==0x800);
 uint8_t *p=eth+14;p[0]=0x45;p[2]=0;p[3]=20;p[8]=64;p[9]=1;uint16_t sum=drvx_checksum(p,20);p[10]=sum>>8;p[11]=sum&255;
 assert(drvx_ipv4_parse(p,20,&v)&&v.protocol==1);p[10]^=1;assert(!drvx_ipv4_parse(p,20,&v));
 sum=drvx_checksum(icmp,8);icmp[2]=sum>>8;icmp[3]=sum&255;assert(drvx_icmp_echo_reply(icmp,8,reply,8)==8&&reply[0]==0);
 int n=drvx_dns_query_a("example.com",123,dns,sizeof dns);assert(n>20);assert(!drvx_dns_parse(dns,n,123,&info));
 memset(dns,0,sizeof dns);dns[0]=0;dns[1]=123;dns[2]=0x81;dns[3]=0x80;dns[5]=1;dns[7]=1;dns[12]=1;dns[13]='a';dns[14]=0;dns[15]=0;dns[16]=1;dns[17]=0;dns[18]=1;dns[19]=0xc0;dns[20]=12;dns[21]=0;dns[22]=1;dns[23]=0;dns[24]=1;dns[30]=4;dns[31]=1;dns[32]=2;dns[33]=3;dns[34]=4;
 assert(drvx_dns_first_a(dns,35,123,ip)&&ip[0]==1&&ip[3]==4);
 const char *http="HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n<h1>Hello</h1>";
 assert(drvx_http_parse(http,strlen(http),&h)&&h.status==200);
 char out[128];const char *html="<h1>Hello</h1><p>world &amp; friends</p>";assert(drvx_html_to_text(html,strlen(html),out,sizeof out)>0);
 unsigned color;assert(drvx_css_color("#AA11ff",7,&color)&&color==0xaa11ff);
 puts("browser protocol tests passed");return 0;
}
