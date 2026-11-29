"""Verify DAPP1 package metadata and contents in generated raw disk image."""
from pathlib import Path
import struct

image = Path("build/draevix.img").read_bytes()
assert image[128*512:128*512+7] == b"DRVXFS1"
entries = []
for i in range(128):
    off = 129*512+i*64
    name, sector, size, kind, used, parent, _ = struct.unpack_from("<32sIIBBH20s", image, off)
    if used:
        entries.append((i, name.split(b"\0", 1)[0], sector, size, kind, parent))
apps = next(e for e in entries if e[1] == b"Apps")
assert apps[4] == 2
hello = next(e for e in entries if e[1] == b"Hello.dapp")
assert hello[5] == apps[0] and hello[4] == 1
data = image[hello[2]*512:hello[2]*512+hello[3]]
assert data.startswith(b"DAPP1\n")
assert b"PRINT HELLO" in data and data.endswith(b"EXIT\n")
print("PASS: DAPP1 application stored in Apps directory")
