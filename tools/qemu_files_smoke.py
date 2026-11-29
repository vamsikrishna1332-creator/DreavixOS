"""Integration test: type a command in a real QEMU guest, inspect its disk change."""
from pathlib import Path
import shutil
import socket
import struct
import subprocess
import tempfile
import time

source=Path('build/draevix.img').resolve()
assert source.exists()
with tempfile.TemporaryDirectory(prefix='dreavix-files-') as temp:
    image=Path(temp)/'test.img'
    log=Path(temp)/'boot.log'
    mon=Path(temp)/'monitor.sock'
    shutil.copyfile(source,image)
    cmd=['qemu-system-i386','-machine','pc','-m','128M','-vga','std',
         '-display','none','-monitor',f'unix:{mon},server=on,wait=off',
         '-drive',f'file={image},format=raw,if=ide','-no-reboot',
         '-debugcon',f'file:{log}','-global','isa-debugcon.iobase=0xe9']
    proc=subprocess.Popen(cmd,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
    try:
        deadline=time.monotonic()+35
        while time.monotonic()<deadline:
            if proc.poll() is not None:raise RuntimeError('QEMU died before terminal input')
            if log.exists() and 'G' in log.read_text(errors='replace'):break
            time.sleep(.2)
        else:raise RuntimeError(f'kernel did not render: {log.read_text() if log.exists() else "no log"}')
        with socket.socket(socket.AF_UNIX,socket.SOCK_STREAM) as monitor:
            monitor.connect(str(mon))
            monitor.settimeout(4)
            monitor.recv(4096)
            def send(key):
                monitor.sendall(f'sendkey {key} 100\n'.encode())
                try: output=monitor.recv(4096).decode(errors='replace')
                except socket.timeout:output=''
                if 'Error' in output or 'unknown' in output:raise RuntimeError(f'QEMU sendkey {key}: {output}')
                time.sleep(.30)
            send('f1')
            for key in ['t','o','u','c','h','spc','c','i','dot','t','x','t','ret']:
                send(key)
        time.sleep(1)
    finally:
        proc.terminate()
        try:proc.wait(timeout=5)
        except subprocess.TimeoutExpired:proc.kill()
    data=image.read_bytes()
    found=[]
    for i in range(128):
        raw=data[(129*512+i*64):(129*512+i*64+64)]
        name,sector,size,typ,used,parent,_=struct.unpack('<32sIIBBH20s',raw)
        if used:found.append(name.split(b'\0')[0].decode('ascii',errors='replace'))
    print('Filesystem entries after QEMU typing:',found)
    assert 'ci.txt' in found, 'typed TOUCH command did not create persistent ci.txt'
    print('PASS: terminal PS/2 input + persistent disk write verified in QEMU')
