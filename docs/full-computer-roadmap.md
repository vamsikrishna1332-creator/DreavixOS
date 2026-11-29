# DRAEVIX OS: toward a usable standalone computer

PR #8 currently improves the **native browser and desktop appearance**. This is not yet a production-ready general-purpose operating system.

## Desktop and graphics
- [x] Refresh desktop icon tiles, dock, clock and browser home page styling in source.
- [ ] Compile and visually validate changes in QEMU.
- [ ] Fix 24/32-bpp compositing, flicker and mouse cursor corruption.
- [ ] Implement anti-aliased fonts, Unicode text, scalable icons and window manager.
- [ ] 1080p/4K modes with correct DPI scaling, input and performance tests.

## Online access
- [ ] PCI enumeration, RTL8139 driver, DMA RX/TX, interrupt/polling, link status.
- [ ] Ethernet/ARP, IPv4, DHCP, UDP, ICMP and DNS.
- [ ] TCP sockets with state machine, retransmissions, checksums and timeouts.
- [ ] HTTP/1.1 GET and response streaming, redirects, chunked decoding.
- [ ] TLS with cryptographically secure entropy, certificate validation and trust store.
- [ ] Browser integration, HTML parser/layout, CSS cascade, images, JavaScript sandbox.

## App installation and execution
- [ ] Native app format, executable loader and user-mode process isolation.
- [ ] Memory protection, permissions, filesystem and package manager.
- [ ] Local/offline app installation and sample app tests before online catalog.
- [ ] Secure update/signature verification and rollback.
- [ ] Windows PE/Win32 compatibility and Android APK/ART compatibility are separate long-term projects; parsing files is not execution.

## Testing gates
1. CI builds a bootable image and QEMU smoke test passes.
2. Mouse, keyboard, Files, Terminal, Browser and persistent disk work.
3. Network tests with a deterministic local HTTP server.
4. App install/uninstall tests and permission boundaries.
5. Only then describe the OS as suitable for browsing and app installation.

QEMU example: `qemu-system-i386 -machine pc -m 256M -vga std -nic user,model=rtl8139 -drive file=draevix.img,format=raw,if=ide`.

**This command exposes an emulated NIC; it does not supply an OS network driver.**
