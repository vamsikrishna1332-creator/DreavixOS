# PR12: Live HTTP and HTTPS text browsing (host-assisted)

DRAEVIX now supports an **optional QEMU serial web bridge**. The guest sends a URL
over COM1, and a Python process on the Windows/Linux host downloads the page
and returns plain text. This works around the guest's missing TCP driver.

## Run on Windows CMD

1. Download/build `draevix.img` from the latest PR12 GitHub Actions artifact.
2. Open **CMD window 1** in the folder containing `draevix.img`:

```bat
qemu-system-i386 -machine pc -m 256M -vga std -display sdl -nic user,model=rtl8139 -drive file=draevix.img,format=raw,if=ide -serial tcp:127.0.0.1:4444,server=on,wait=off
```

3. Open **CMD window 2** in the repository directory:

```bat
python tools\web_bridge.py
```

4. In DRAEVIX press **F4**, click the address bar, enter
`https://example.com/`, then press Enter or GO.

The browser displays extracted HTML text. It does not support layout, CSS,
images, JavaScript, login sessions or full web navigation.

## Security and trust boundary

- **TLS is NOT implemented in the DRAEVIX kernel.** The host Python bridge
  performs HTTPS TLS negotiation and certificate validation with the system CA
  trust store via `ssl.create_default_context()`.
- **The COM1 link is unencrypted and unauthenticated** between guest and host.
  This feature is suitable for QEMU development, not passwords, banking,
  private accounts or untrusted host machines.
- The bridge limits response sizes, rejects non-HTTP(S) schemes, blocks
  non-public destination addresses and limits allowed ports.
- The bridge is a separate host program. Running DRAEVIX without it remains
  offline. Standalone networking requires a NIC driver, IP, TCP and a native
  TLS stack with certificate verification.

## Test

```sh
python3 -m unittest discover -s tests -p 'test_web_bridge.py'
```
