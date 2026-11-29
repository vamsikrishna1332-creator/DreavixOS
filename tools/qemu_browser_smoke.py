"""QEMU integration test: F4 opens the native Browser and changes the framebuffer."""
from pathlib import Path
import os
import socket
import subprocess
import tempfile
import time

image = Path("build/draevix.img").resolve()
assert image.exists(), "Build the image first"

def command(sock, value):
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.settimeout(5)
        s.connect(sock)
        s.recv(8192)
        s.sendall((value + "\n").encode())
        time.sleep(.4)
        return s.recv(8192)

def ppm(path):
    raw = Path(path).read_bytes()
    parts = raw.split(b"\n", 3)
    assert parts[0] == b"P6"
    width, height = map(int, parts[1].split())
    assert len(parts[3]) >= width * height * 3
    return width, height, parts[3]

with tempfile.TemporaryDirectory(prefix="drvx-browser-") as td:
    sock = os.path.join(td, "monitor.sock")
    before = os.path.join(td, "desktop.ppm")
    after = os.path.join(td, "browser.ppm")
    proc = subprocess.Popen([
        "qemu-system-i386", "-machine", "pc", "-m", "128M", "-vga", "std",
        "-display", "none", "-monitor", f"unix:{sock},server=on,wait=off",
        "-drive", f"file={image},format=raw,if=ide", "-no-reboot"
    ], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    try:
        for _ in range(100):
            if os.path.exists(sock):
                break
            if proc.poll() is not None:
                raise RuntimeError("QEMU exited before monitor ready")
            time.sleep(.1)
        else:
            raise TimeoutError("QEMU monitor unavailable")
        time.sleep(5)
        command(sock, f"screendump {before}")
        command(sock, "sendkey f4")
        time.sleep(2)
        command(sock, f"screendump {after}")
        a = ppm(before)
        b = ppm(after)
        assert a[:2] == b[:2], "Display resolution changed unexpectedly"
        w, h = a[:2]
        # Browser draws a large near-white central panel.
        x, y = w // 2, h // 2
        offset = (y * w + x) * 3
        center = b[2][offset:offset+3]
        changed = sum(a[2][i:i+3] != b[2][i:i+3]
                      for i in range(0, min(len(a[2]), len(b[2])), 384))
        assert changed > 100, f"F4 did not visibly open Browser ({changed} changes)"
        assert all(channel > 170 for channel in center), f"Browser center is not light: {center!r}"
        print(f"PASS: F4 opened Browser at {w}x{h}; changed samples={changed}; center={center!r}")
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=3)
        except subprocess.TimeoutExpired:
            proc.kill()
