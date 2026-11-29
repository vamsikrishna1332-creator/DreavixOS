# DRAEVIX Browser networking foundations

This change supplies freestanding, transport-independent building blocks:

- Ethernet II frame parsing
- IPv4 header validation and checksum; fragmented packets are rejected
- ICMP echo-request to echo-reply payload conversion
- DNS A-query construction and bounded response parsing
- HTTP/1.x response header parsing (no chunked decoding yet)
- Minimal HTML-to-text extraction and CSS hexadecimal color parsing

These are **library functions only**. They are not wired to a NIC, a TCP/IP connection manager, the kernel UI, or a web server. They do not establish a network connection or load websites.

## Still required
1. PCI enumeration, RTL8139 receive/transmit, interrupt or polling support
2. ARP, DHCP, IPv4 packet transmission and UDP
3. TCP state machine, retransmission, HTTP request transport and redirects
4. Robust HTML parser, layout engine, CSS cascade, fonts and images
5. TLS 1.2/1.3 with secure entropy, certificate validation and trusted roots
6. Sandboxed JavaScript engine, DOM, events, timers and web APIs

A JavaScript engine or HTTPS implementation cannot be honestly claimed from the current code.

Run tests on a development host:
`cc -std=c11 -Wall -Wextra -Werror src/net_protocol.c src/web_render.c tests/test_browser_protocol.c -o browser-test && ./browser-test`
