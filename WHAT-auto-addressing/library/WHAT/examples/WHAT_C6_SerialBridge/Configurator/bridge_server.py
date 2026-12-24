#!/usr/bin/env python3
"""WHAT Configurator - PC host.

Serves the WHAT Configurator page (WHAT_Configurator.html) on the home network and
relays between the page and one WHAT bridge unit plugged into this PC.

    bridge unit --(USB serial, TAP/SEND line protocol v1)--> this host
    this host   --(HTTP + Server-Sent Events)--> any browser in the house

The basement-PC-hosts, everything-else-looks model: this program owns
the COM port; phones, laptops and desktops just open the page. All the
WHAT smarts (census, decode, link editing) live in the page - this host
is a pipe, exactly like the unit at the other end of the cable.

Usage:
    pip install pyserial segno
    python bridge_server.py --port COM5
    python bridge_server.py                 (first serial port found)
    python bridge_server.py --port COM5 --http-port 8420

Dependencies: pyserial for the USB unit and segno for QR codes.
Everything else is the standard library.
"""

import argparse
import io
import json
import queue
import re
import socket
import sys
import threading
import time
from collections import deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    print("pyserial is not installed. Install it with:")
    print("    pip install pyserial segno")
    sys.exit(1)

try:
    import segno
except ImportError:
    segno = None  # The page still serves; only QR generation is unavailable.

def resource_path(name):
    """Locate a bundled data file such as WHAT_Configurator.html.

    When this program is frozen into an .exe by PyInstaller, files added
    with --add-data are unpacked to sys._MEIPASS at run time. When it
    runs as a plain script, they sit next to this file. Everything that
    needs a bundled file goes through here so the difference lives in
    exactly one place.
    """
    if getattr(sys, "frozen", False):
        return Path(sys._MEIPASS) / name
    return Path(__file__).resolve().parent / name


PAGE_FILE = resource_path("WHAT_Configurator.html")
# Shared page config (virtual buttons/outputs) lives on the bridge
# machine, next to the exe/script, so every browser - laptop, phone,
# Mrs.E - sees the same buttons (Gary, Dec 23, 2026). NOT in the
# PyInstaller bundle: it must survive rebuilds.
CONFIG_FILE = (Path(sys.executable).resolve().parent if getattr(sys, "frozen", False)
               else Path(__file__).resolve().parent) / "what_config.json"
HISTORY_LINES = 200          # Serial lines replayed to a page on connect.
DST_RE = re.compile(r"^[0-9A-Fa-f]{4}$")
BYTE_RE = re.compile(r"^[0-9A-Fa-f]{2}$")


class Bridge:
    """Owns the serial port and the fan-out to browser clients."""

    def __init__(self, port, baud, http_port=8420):
        self.port_name = port
        self.baud = baud
        self.http_port = http_port
        self.ser = None
        self.write_lock = threading.Lock()
        self.clients = set()
        self.clients_lock = threading.Lock()
        self.history = deque(maxlen=HISTORY_LINES)

    def clear_history(self):
        """Forget every serial line heard so far (Dec 8, 2026): the page's
        Clear button calls this so a fresh start is really fresh - without
        it, the replay on connect would resurrect every ghost device and
        log line the operator just cleared."""
        self.history.clear()

    def connect_url(self):
        """The home-network URL another device should open, if known."""
        ip = lan_ip()
        return f"http://{ip}:{self.http_port}/" if ip else None

    def qr_svg(self):
        """SVG QR code for connect_url(), or None if unavailable."""
        url = self.connect_url()
        if not url or segno is None:
            return None
        out = io.BytesIO()
        segno.make(url, error="m").save(out, kind="svg", scale=8, border=2)
        return out.getvalue()

    # -- serial ------------------------------------------------------
    def open_serial(self):
        if not self.port_name:
            print("No serial port found - serving the page with no unit attached.")
            print("Plug the bridge unit in and restart with --port <its COM port>.")
            return False
        try:
            self.ser = serial.Serial(self.port_name, self.baud, timeout=0.5)
        except serial.SerialException as exc:
            print(f"Could not open {self.port_name}: {exc}")
            print("Serving the page with no unit attached.")
            return False
        print(f"Unit on {self.port_name} at {self.baud} baud.")
        return True

    def reader_loop(self):
        while True:
            if self.ser is None:
                # No unit right now: powered off, unplugged, or not plugged
                # in yet. Keep trying quietly and pick it up when it comes
                # back - no bridge restart needed. (Dec 8, 2026: the old
                # loop RETURNED on the first read failure, so one unplug
                # killed the feed for good while /status kept claiming
                # "connected" forever.)
                if not self.port_name:
                    found = list_ports.comports()
                    self.port_name = found[0].device if found else None
                if self.port_name:
                    try:
                        self.ser = serial.Serial(self.port_name, self.baud, timeout=0.5)
                        print(f"Unit connected on {self.port_name} at {self.baud} baud.")
                    except (serial.SerialException, OSError):
                        self.ser = None
                if self.ser is None:
                    time.sleep(2)
                continue
            try:
                raw = self.ser.readline()
            except (serial.SerialException, OSError) as exc:
                print(f"Serial read failed: {exc}")
                print("Unit disconnected - will reconnect when it comes back.")
                try:
                    self.ser.close()
                except Exception:
                    pass
                self.ser = None
                continue
            if not raw:
                continue
            line = raw.decode("utf-8", errors="replace").strip("\r\n")
            if line:
                self.broadcast(line)

    def send_message(self, dst, payload_bytes):
        """Write one SEND line. Returns (ok, error)."""
        if self.ser is None:
            return False, "no unit connected"
        hexpart = " ".join(f"{b:02X}" for b in payload_bytes)
        line = f"SEND {dst.upper()} {hexpart}\n"
        with self.write_lock:
            try:
                self.ser.write(line.encode("ascii"))
            except serial.SerialException as exc:
                return False, f"serial write failed: {exc}"
        return True, None

    # -- fan-out ------------------------------------------------------
    def broadcast(self, line):
        self.history.append(line)
        with self.clients_lock:
            clients = list(self.clients)
        for q in clients:
            q.put(line)

    def subscribe(self):
        q = queue.Queue()
        with self.clients_lock:
            self.clients.add(q)
        for line in list(self.history):
            q.put(line)
        return q

    def unsubscribe(self, q):
        with self.clients_lock:
            self.clients.discard(q)


class QuietHTTPServer(ThreadingHTTPServer):
    """ThreadingHTTPServer that stays quiet when a BROWSER goes away.

    Reloading or closing the page aborts its connections mid-request;
    the stock server prints a scary ConnectionAbortedError traceback
    for that, which reads like a crash and is not one. (Dec 8, 2026.)
    Real server errors still print as usual."""

    def handle_error(self, request, client_address):
        exc = sys.exc_info()[1]
        if isinstance(exc, (ConnectionAbortedError, ConnectionResetError, BrokenPipeError)):
            return
        super().handle_error(request, client_address)


def validate_send(body):
    """Validate a POST /send JSON body. Returns (dst, payload_bytes, error)."""
    try:
        data = json.loads(body)
    except (ValueError, UnicodeDecodeError):
        return None, None, "body is not JSON"
    dst = str(data.get("dst", ""))
    if not DST_RE.match(dst):
        return None, None, "dst must be 4 hex digits (FFFF = broadcast)"
    tokens = str(data.get("payload", "")).split()
    if not (4 <= len(tokens) <= 28):
        return None, None, "payload must be 4 to 28 bytes"
    payload = []
    for tok in tokens:
        if not BYTE_RE.match(tok):
            return None, None, f"bad hex byte: {tok!r}"
        payload.append(int(tok, 16))
    if payload[0] != len(payload) or payload[1] != len(payload) - 1:
        return None, None, "length bytes disagree with the byte count"
    return dst.upper(), payload, None


def make_handler(bridge):
    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, fmt, *args):  # Keep the console quiet.
            pass

        def _reply(self, code, body, content_type="application/json"):
            raw = body.encode("utf-8") if isinstance(body, str) else body
            self.send_response(code)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

        def do_GET(self):
            if self.path in ("/", "/WHAT_Configurator.html", "/WHAT_Bridge.html"):
                try:
                    html = PAGE_FILE.read_bytes()
                except OSError:
                    self._reply(500, "WHAT_Configurator.html not found (bundled page missing)", "text/plain")
                    return
                self._reply(200, html, "text/html; charset=utf-8")
            elif self.path == "/connect-info":
                self._reply(200, json.dumps({
                    "name": "WHAT Configurator",
                    "url": bridge.connect_url(),
                    "qr_available": bridge.qr_svg() is not None,
                }))
            elif self.path.startswith("/qr.svg"):
                svg = bridge.qr_svg()
                if svg is None:
                    self._reply(503, json.dumps({"ok": False, "error": "QR code unavailable"}))
                else:
                    self._reply(200, svg, "image/svg+xml; charset=utf-8")
            elif self.path == "/config":
                try:
                    self._reply(200, CONFIG_FILE.read_bytes())
                except OSError:
                    self._reply(200, b"{}")
            elif self.path == "/events":
                self._events()
            elif self.path == "/status":
                self._reply(200, json.dumps({
                    "unit_connected": bridge.ser is not None,
                    "port": bridge.port_name,
                    "baud": bridge.baud,
                    "browsers": len(bridge.clients),
                }))
            else:
                self._reply(404, json.dumps({"ok": False, "error": "not found"}))

        def _events(self):
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Cache-Control", "no-cache")
            self.send_header("Connection", "keep-alive")
            self.end_headers()
            q = bridge.subscribe()
            try:
                while True:
                    try:
                        line = q.get(timeout=15)
                        self.wfile.write(f"data: {line}\n\n".encode("utf-8"))
                    except queue.Empty:
                        self.wfile.write(b": heartbeat\n\n")
                    self.wfile.flush()
            except (BrokenPipeError, ConnectionResetError, OSError):
                pass
            finally:
                bridge.unsubscribe(q)

        def do_POST(self):
            if self.path == "/clear":
                bridge.clear_history()
                self._reply(200, json.dumps({"ok": True}))
                return
            if self.path == "/config":
                length = int(self.headers.get("Content-Length") or 0)
                body = self.rfile.read(length) if length else b"{}"
                try:
                    json.loads(body)   # validate before storing
                    CONFIG_FILE.write_bytes(body)
                    self._reply(200, json.dumps({"ok": True}))
                except (ValueError, OSError) as exc:
                    self._reply(400, json.dumps({"ok": False, "error": str(exc)}))
                return
            if self.path != "/send":
                self._reply(404, json.dumps({"ok": False, "error": "not found"}))
                return
            length = int(self.headers.get("Content-Length") or 0)
            body = self.rfile.read(length) if length else b""
            dst, payload, error = validate_send(body)
            if error:
                self._reply(400, json.dumps({"ok": False, "error": error}))
                return
            ok, error = bridge.send_message(dst, payload)
            if ok:
                self._reply(200, json.dumps({"ok": True}))
            else:
                self._reply(503, json.dumps({"ok": False, "error": error}))

    return Handler


def lan_ip():
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        ip = s.getsockname()[0]
        s.close()
        return ip
    except OSError:
        return None


def main():
    parser = argparse.ArgumentParser(description="WHAT Configurator host")
    parser.add_argument("--port", default=None,
                        help="serial port of the bridge unit (e.g. COM5); default: first port found")
    parser.add_argument("--baud", type=int, default=115200, help="serial baud (default 115200)")
    parser.add_argument("--host", default="0.0.0.0", help="HTTP bind address (default 0.0.0.0 - the whole home network)")
    parser.add_argument("--http-port", type=int, default=8420, help="HTTP port (default 8420)")
    args = parser.parse_args()

    port = args.port
    if port is None:
        found = list_ports.comports()
        port = found[0].device if found else None

    bridge = Bridge(port, args.baud, args.http_port)
    bridge.open_serial()
    threading.Thread(target=bridge.reader_loop, daemon=True).start()

    server = QuietHTTPServer((args.host, args.http_port), make_handler(bridge))
    server.daemon_threads = True
    print(f"WHAT Configurator:  http://localhost:{args.http_port}/", flush=True)
    url = bridge.connect_url()
    if url:
        print(f"From other devices on the home network:  {url}", flush=True)
        if segno is not None:
            print("Point a phone camera at this QR code to open WHAT Configurator:", flush=True)
            segno.make(url, error="m").terminal(compact=True)
        else:
            print("QR code unavailable: install segno to enable it (pip install segno).")
    print("Ctrl+C to stop.")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")
    finally:
        server.shutdown()
        if bridge.ser is not None:
            bridge.ser.close()


if __name__ == "__main__":
    main()
