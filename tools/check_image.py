"""Static checks only; QEMU boot is a separate runtime check."""
from pathlib import Path
import struct, sys
p = Path(sys.argv[1]); data = p.read_bytes()
assert len(data) == 8*1024*1024
assert data[510:512] == b'\x55\xaa'
assert data[128*512:128*512+7] == b'DRVXFS1'
entry = data[129*512:129*512+64]
name,start,size,typ,used,parent,_ = struct.unpack('<32sIIBBH20s', entry)
assert name.rstrip(b'\0') == b'Documents' and typ == 2 and used == 1 and parent == 65535
assert start == 512 and size == 0
print('PASS: image size, boot signature, filesystem signature, sample directory')
