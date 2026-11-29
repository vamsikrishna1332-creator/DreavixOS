"""Host-assisted live web bridge for DRAEVIX COM1.

TLS verification happens on the host, not inside the guest OS.
Run this alongside QEMU with -serial tcp:127.0.0.1:4444,server=on,wait=off
"""
import argparse
import html.parser
import ipaddress
import socket
import ssl
import time
import urllib.parse
import urllib.request

MAX_RESPONSE = 65536
MAX_TEXT = 3500

class PlainText(html.parser.HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.parts = []
        self.skip = 0
    def handle_starttag(self, tag, attrs):
        if tag in ("script", "style", "noscript"):
            self.skip += 1
        if tag in ("p", "br", "div", "h1", "h2", "h3", "li", "title"):
            self.parts.append("\n")
    def handle_endtag(self, tag):
        if tag in ("script", "style", "noscript"):
            self.skip = max(0, self.skip - 1)
        if tag in ("p", "div", "h1", "h2", "h3", "li"):
            self.parts.append("\n")
    def handle_data(self, data):
        if not self.skip:
            self.parts.append(data)

def safe_url(url):
    p = urllib.parse.urlsplit(url)
    if p.scheme not in ("http", "https") or not p.hostname or p.username or p.password:
        raise ValueError("Only HTTP/HTTPS URLs without credentials are supported")
    if p.port is not None and p.port not in (80, 443, 8080, 8443):
        raise ValueError("Unsupported port")
    # Do not let a webpage redirect the bridge to private or local services.
    for info in socket.getaddrinfo(p.hostname, p.port or (443 if p.scheme == "https" else 80)):
        ip = ipaddress.ip_address(info[4][0])
        if not ip.is_global:
            raise ValueError("Private, loopback, and reserved addresses are blocked")
    return p

class CheckedRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        safe_url(newurl)
        return super().redirect_request(req, fp, code, msg, headers, newurl)

def fetch_page(url):
    safe_url(url)
    ctx = ssl.create_default_context()
    opener = urllib.request.build_opener(
        CheckedRedirect(), urllib.request.HTTPSHandler(context=ctx),
        urllib.request.ProxyHandler({}))
    request = urllib.request.Request(url, headers={
        "User-Agent": "DreavixOS-WebBridge/0.1",
        "Accept": "text/html, text/plain",
        "Accept-Encoding": "identity",
    })
    with opener.open(request, timeout=12) as response:
        raw = response.read(MAX_RESPONSE + 1)
        if len(raw) > MAX_RESPONSE:
            raise ValueError("Page too large")
        content_type = response.headers.get_content_type()
        if content_type not in ("text/html", "text/plain"):
            raise ValueError("Only HTML and plain text are supported")
        encoding = response.headers.get_content_charset() or "utf-8"
        body = raw.decode(encoding, errors="replace")
        if content_type == "text/html":
            parser = PlainText()
            parser.feed(body)
            body = "".join(parser.parts)
        lines = [" ".join(line.split()) for line in body.splitlines()]
        text = "\n".join(line for line in lines if line)
        return ("HTTP " + str(response.status) + "  " + url + "\n" + text)[:MAX_TEXT]

def serve(conn):
    pending = bytearray()
    while True:
        data = conn.recv(512)
        if not data:
            return
        for b in data:
            if b == 10:
                line = pending.decode("ascii", errors="replace").strip()
                pending.clear()
                if not line.startswith("GET "):
                    reply = "ERROR: invalid bridge request"
                else:
                    try:
                        reply = fetch_page(line[4:])
                    except Exception as exc:
                        reply = "ERROR: " + str(exc)[:180]
                # The guest uses a 5x7 ASCII font.
                payload = reply.encode("ascii", errors="replace")[:MAX_TEXT] + b"\0"
                for offset in range(0, len(payload), 8):
                    conn.sendall(payload[offset:offset + 8])
                    if conn.recv(1) != b'A':
                        return
            elif len(pending) < 1200 and b >= 32:
                pending.append(b)
            else:
                pending.clear()

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=4444)
    args = ap.parse_args()
    while True:
        try:
            with socket.create_connection((args.host, args.port), timeout=10) as conn:
                conn.settimeout(None)
                print("DRAEVIX web bridge connected to QEMU COM1", flush=True)
                serve(conn)
        except (OSError, EOFError) as exc:
            print(f"Waiting for QEMU serial socket: {exc}", flush=True)
            time.sleep(2)

if __name__ == "__main__":
    main()
