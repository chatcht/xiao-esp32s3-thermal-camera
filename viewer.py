import argparse
import base64
import http.server
import json
import pathlib
import threading
import time
import webbrowser

import serial
from serial.tools import list_ports

frame = photo = None


def detect():
    ports = [
        p.device for p in list_ports.comports() if p.vid == 0x303A and p.pid == 0x1001
    ]
    if len(ports) != 1:
        raise ValueError("Connect one XIAO or specify --port. Matches: " + str(ports))
    return ports[0]


def consume(line):
    global frame, photo
    try:
        if line.startswith(b"J:"):
            jpg = base64.b64decode(line[2:].strip(), validate=True)
            if jpg.startswith(b"\xff\xd8") and jpg.endswith(b"\xff\xd9"):
                photo = (time.monotonic(), jpg)
        elif line.count(b",") == 191:
            values = list(map(float, line.split(b",")))
            data = json.dumps(values, allow_nan=False).encode()
            frame = (time.monotonic(), data)
        elif line and len(line) < 60:
            print(line.decode(errors="replace").strip())
    except ValueError:
        pass  # Ignore a partial packet on reconnect.


def read(device):
    while True:
        try:
            with serial.Serial(device or detect(), 115200, timeout=2) as port:
                print("Reading", port.name, flush=True)
                buf = b""
                while True:
                    buf += port.read(min(port.in_waiting or 1, 65536))
                    *lines, buf = buf.split(b"\n")
                    for line in lines:
                        consume(line)
                    if len(buf) > 200000:
                        buf = b""
        except (OSError, ValueError) as error:
            print(error, flush=True)
            time.sleep(2)


class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        if self.headers.get("Host") not in ("127.0.0.1:8765", "localhost:8765"):
            return self.send_error(403)
        f = frame
        if self.path == "/frame":
            data = f[1] if f and time.monotonic() - f[0] < 2 else b"null"
            kind = "application/json"
        elif self.path == "/visible.jpg":
            j = photo
            if not j or time.monotonic() - j[0] > 2:
                return self.send_error(503)
            data = j[1]
            kind = "image/jpeg"
        elif self.path == "/":
            data = pathlib.Path(__file__).with_name("viewer.html").read_bytes()
            kind = "text/html; charset=utf-8"
        else:
            return self.send_error(404)
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Cross-Origin-Resource-Policy", "same-origin")
        self.end_headers()
        self.wfile.write(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", help="Serial device, e.g. COM4 or /dev/ttyACM0")
    parser.add_argument("--no-browser", action="store_true")
    args = parser.parse_args()
    with http.server.ThreadingHTTPServer(("127.0.0.1", 8765), Handler) as server:
        threading.Thread(target=read, args=(args.port,), daemon=True).start()
        url = "http://127.0.0.1:8765/"
        print(url, flush=True)
        if not args.no_browser:
            webbrowser.open(url)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
