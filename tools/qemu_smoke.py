"""Headless QEMU graphics smoke test for CI; tests a rendered desktop, not interactions."""
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import time

image = Path('build/draevix.img').resolve()
assert image.exists()
with tempfile.TemporaryDirectory(prefix='dreavix-qemu-') as td:
    sockpath = os.path.join(td, 'monitor.sock')
    screenshot = str(Path('build/smoke.ppm').resolve())
    debuglog = str(Path('build/boot-debug.log').resolve())
    cmd = ['qemu-system-i386', '-machine', 'pc', '-m', '128M', '-vga', 'std',
           '-display', 'none', '-monitor', f'unix:{sockpath},server=on,wait=off',
           '-drive', f'file={image},format=raw,if=ide', '-no-reboot',
           '-debugcon', f'file:{debuglog}', '-global', 'isa-debugcon.iobase=0xe9']
    proc = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    try:
        deadline = time.monotonic()+12
        while time.monotonic()<deadline and not os.path.exists(sockpath):
            if proc.poll() is not None: raise RuntimeError('QEMU exited early')
            time.sleep(.1)
        assert os.path.exists(sockpath), 'QEMU monitor failed to start'
        time.sleep(3)
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as monitor:
            monitor.connect(sockpath)
            monitor.settimeout(3)
            monitor.recv(8192)
            monitor.sendall(f'screendump {screenshot}\n'.encode())
            monitor.recv(8192)
        deadline=time.monotonic()+5
        while not os.path.exists(screenshot) and time.monotonic()<deadline:
            time.sleep(.2)
        raw=Path(screenshot).read_bytes()
        assert raw.startswith(b'P6\n'), 'QEMU did not produce a PPM image'
        # PPM header is P6, dimensions, max value followed by RGB bytes.
        fields=raw.split(b'\n',3)
        width,height=map(int,fields[1].split())
        assert width>=640 and height>=480, f'unexpected video mode {width}x{height}'
        rgb=fields[3]
        sampled=0
        for y in range(height//8,height*7//8,11):
            for x in range(width//8,width*7//8,11):
                pos=(y*width+x)*3
                if pos+2<len(rgb):
                    r,g,b=rgb[pos:pos+3]
                    if b>r and r>35 and b>100: sampled+=1
        first=rgb[:3]
        stage=Path(debuglog).read_text(errors='replace') if Path(debuglog).exists() else '(no debug log)'
        print(f'Debug chars from boot/kernel: {stage!r}; screenshot: {width}x{height}; first_pixel={first!r}; sampled={sampled}',flush=True)
        assert sampled>150, f'could not detect desktop purple background ({sampled} pixels); stages={stage!r}'
        print(f'PASS: QEMU rendered DreavixOS desktop at {width}x{height}; purple samples: {sampled}')
    finally:
        proc.terminate()
        try:proc.wait(timeout=3)
        except subprocess.TimeoutExpired: proc.kill()
