#ifndef DRVX_RTL8139_H
#define DRVX_RTL8139_H
#include <stdint.h>
typedef struct {int present;int ready;unsigned received;unsigned sent;unsigned errors;uint8_t mac[6];uint8_t gateway_mac[6];int gateway_found;} drvx_rtl8139_status;
int drvx_rtl8139_init(void);
void drvx_rtl8139_poll(void);
int drvx_rtl8139_arp_probe(void);
const drvx_rtl8139_status *drvx_rtl8139_get_status(void);
#endif
