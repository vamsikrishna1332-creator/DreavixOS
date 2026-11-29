"""Produce a QEMU IDE raw disk image containing DRAEVIX and a persistent mini filesystem."""
from pathlib import Path
import struct, sys

BOOT_SECTORS = 112
ENTRY_COUNT = 128
TABLE_LBA = 129
DATA_LBA = 512
DATA_BLOCKS = 64
IMG_SIZE = 8 * 1024 * 1024
WALLPAPER_LBA = 9000

boot = Path(sys.argv[1]).read_bytes()
kernel = Path(sys.argv[2]).read_bytes()
wallpaper = Path(sys.argv[3]).read_bytes()
assert len(boot) == 512 and boot[-2:] == b'\x55\xaa', 'invalid BIOS boot sector'
assert len(kernel) <= BOOT_SECTORS * 512, 'kernel exceeds bootloader read limit'
assert 1 + BOOT_SECTORS < 128, 'kernel overlaps filesystem metadata'
image = bytearray(IMG_SIZE)
image[:512] = boot
image[512:512+len(kernel)] = kernel
assert len(wallpaper) == 1024*768*2, 'invalid wallpaper size'
image[WALLPAPER_LBA*512:WALLPAPER_LBA*512+len(wallpaper)] = wallpaper
image[128*512:128*512+8] = b'DRVXFS1\x00'
entries = []

def add(name, parent, folder=False, data=b''):
    i = len(entries)
    name_bytes = name.encode('ascii')
    assert len(name_bytes) < 32
    assert len(data) <= DATA_BLOCKS * 512
    entry = struct.pack('<32sIIBBH20s', name_bytes, DATA_LBA+i*DATA_BLOCKS, len(data), 2 if folder else 1, 1, parent, b'')
    assert len(entry) == 64
    entries.append(entry)
    if data:
        offset = (DATA_LBA+i*DATA_BLOCKS)*512
        image[offset:offset+len(data)] = data
    return i

root = 65535
docs = add('Documents', root, folder=True)
add('Downloads', root, folder=True)
apps = add('Apps', root, folder=True)
add('Hello.dapp', apps, data=(
    b'DAPP1\n'
    b'PRINT HELLO FROM DRAEVIX NATIVE APP\n'
    b'PRINT FILES AND APPS ARE WORKING\n'
    b'EXIT\n'
))
add('DreavixOS.txt', root, data=(
    b'DreavixOS GENESIS\n'
    b'Native hobby operating system.\n'
    b'F1 Terminal, F2 About, F3 Files.\n'
    b'No Linux kernel involved.\n'
    b'Windows EXE and Android APK execution not implemented.\n'
))
add('Welcome.txt', docs, data=(
    b'Welcome to your persistent DreavixOS Documents folder.\n'
    b'Create files using TOUCH and WRITE commands.\n'
    b'This drive is saved inside the QEMU disk image.\n'
))
table = b''.join(entries).ljust(ENTRY_COUNT*64, b'\0')
image[TABLE_LBA*512:TABLE_LBA*512+len(table)] = table
output = Path('build/draevix.img')
output.write_bytes(image)
print(f'Created {output}: {len(image)} bytes; kernel={len(kernel)} bytes; files={len(entries)}')
