#!/usr/bin/env python3
"""WHAT Configurator - PC host.

Serves the WHAT Configurator page (WHAT_Configurator.html) on the home network and
relays between the page and one WHAT bridge unit plugged into this PC.

    bridge unit --(USB serial, TAP/SEND line protocol v1)--> this host
    this host   --(HTTP + Server-Sent Events)--> any browser in the house

The bridge host owns the COM port, shared page configuration
(what_config.json), Virtual Source cycles, history replay, and QR
connect info; browsers provide census, decode, and link editing.
The USB unit relays network traffic and signs clear-lost requests
in firmware. Packaged exe bundles WHAT_Configurator.html at build
time - editing/pulling HTML beside the exe does NOT update the
served page; rebuild and restart the exe after page changes.

Usage:
    pip install pyserial segno
    python bridge_server.py --port COM5
    python bridge_server.py                 (first serial port found)
    python bridge_server.py --port COM5 --http-port 8420

Dependencies: pyserial for the USB unit; segno optional, QR only.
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
    runs as a plain script, they sit next to this file. Frozen mode
    reads ONLY sys._MEIPASS, never an adjacent updated HTML file -
    a page change requires rebuilding the exe. Shared
    what_config.json is deliberately outside the bundle.
    """
    if getattr(sys, "frozen", False):
        return Path(sys._MEIPASS) / name
    return Path(__file__).resolve().parent / name


BRIDGE_SERVER_VERSION = "27010201"   # Jan 2, 2027: Virtual Source vocabulary; stored/HTTP keys kept   # YYMMDD##; bump on any change here (independent of configurator PAGE_BUILD)
PAGE_FILE = resource_path("WHAT_Configurator.html")
# Shared page config (virtual buttons/sources; stored "outputs" key kept) lives on the bridge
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
                # in yet. Keep retrying the SAME COM port; if the unit
                # returns on a different COM number, restart with --port.
                # With no initial port, search for first serial port. (Dec 8, 2026: the old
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

    def send_clearlost(self, parent, child):
        """Write one CLEARLOST line (Dec 26, 2026). The bridge signs
        in firmware; the host only names the slot. Returns (ok, error)."""
        if self.ser is None:
            return False, "no unit connected"
        line = f"CLEARLOST {parent.upper()} {child.upper()}\n"
        with self.write_lock:
            try:
                self.ser.write(line.encode("ascii"))
            except serial.SerialException as exc:
                return False, f"serial write failed: {exc}"
        return True, None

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


# Bridge Virtual Sources are CMD_VIRT commands (Ax page, Gary,
# Dec 28, 2026; Ax unchanged by the endpoint-command ruling):
# low nibble = ability, channel byte = index 1-254, block
# [len][cmd][channel][value...]. No mask banks.
# color=CMD_VIRT_RGB_05, pwm=CMD_VIRT_PWM_04, digital=CMD_VIRT_DI_04,
# lights=CMD_VIRT_LED_04, fet=CMD_VIRT_FET_LOW_04, triac=CMD_VIRT_TRIAC_04.
# Endpoint-command ruling (Gary, Dec 28, 2026) does not change
# this host's behaviour: link entries name a follower endpoint by
# (endpoint-command, endpoint-index) - e.g. Tile 1.1 = CMD_VIRT_DISP
# 0xAA/01, FET_LOW3 = CMD_PHYS_FET_LOW 0x76/03, aura = 0x75/01 -
# in SET_LINK_ENTRY (F2 61) data [entry#, endpoint-command,
# endpoint-index, sourceLo, sourceHi, streamCmdLo, streamCmdHi,
# channel, flags], REPLY_LINK_ENTRY (F2 63) same layout, GET_LINK
# query unchanged. The page writes those bytes and the device app
# gates on them; the bridge relays SEND/TAP bytes opaque (its
# payload check admits 12-byte SET_LINK block and max-length
# 30-byte FB04 text-setting blocks (24-char text); FA/FB opaque),
# and its own Virtual Sources are broadcast source streams, not follower
# endpoints. Information has a source and followers. Configuration
# has a destination. ESCAPE LAW: a command byte > 0xEF means another
# command byte follows (two-byte command, e.g. F2 61) - the page
# parses that in REPLY_LINK; the opaque relay needs no change.
VIRTUAL_FAMILIES = {"color":0xA5,"pwm":0xA9,"digital":0xA2,"lights":0xA4,"fet":0xA6,"triac":0xA8}
VIRTUAL_COLORS = {"black":"#000000","white":"#ffffff","red":"#ff0000","green":"#00ff00",
  "blue":"#0000ff","yellow":"#ffff00","cyan":"#00ffff","magenta":"#ff00ff","orange":"#ff8000"}
def _rgb565(hexcolor):
    try: n = int(str(hexcolor).lstrip("#"), 16)
    except ValueError: n = 0xFFFFFF
    return (((n>>16)&0xFF)>>3)<<11 | (((n>>8)&0xFF)>>2)<<5 | ((n&0xFF)>>3)
def _vs_payload(vs):
    fam = vs.get("family","color")
    ch = max(1, min(254, int(vs.get("channel",1))))   # channel byte, not a mask
    if fam == "named":
        mid = int(vs.get("namedMid",0))
        if mid in (5,6): return [4,3,mid,max(0,min(255,round(vs.get("percent",0))))]
        return [3,2,mid]
    mid = VIRTUAL_FAMILIES.get(fam,0xA5)
    if fam == "color":
        c = _rgb565(vs.get("color","#ffffff")); return [6,5,mid,ch,c&0xFF,(c>>8)&0xFF]   # RGB565 LE
    if fam == "pwm": return [5,4,mid,ch,max(0,min(100,round(vs.get("percent",0))))]
    return [5,4,mid,ch,100 if vs.get("on") else 0]   # uint8 percent/state
def _vs_states(vs):
    out=[]
    for raw in str(vs.get("statesText","")).split(","):
        t=raw.strip(); low=t.lower()
        if not t: continue
        fam=vs.get("family","color")
        if fam=="color":
            if low in VIRTUAL_COLORS: out.append(VIRTUAL_COLORS[low])
            elif len(low.lstrip("#"))==6:
                try: int(low.lstrip("#"),16); out.append("#"+low.lstrip("#"))
                except ValueError: pass
        elif fam=="pwm":
            try: out.append(max(0,min(100,float(t))))
            except ValueError: pass
        elif fam=="named":
            try: out.append(int(t))
            except ValueError: pass
        else:
            if low in ("on","1","true","yes"): out.append(True)
            elif low in ("off","0","false","no"): out.append(False)
    return out

class VirtualEngine:
    """Bridge-owned Virtual Sources (Gary, Dec 23, 2026): the cycle
    runs on the bridge machine, not in a browser page, so every
    device sees the same button state and any device can toggle."""
    def __init__(self, bridge):
        self.bridge = bridge
        self.running = {}   # idx -> {"mode":..., "stop": Event}
        self.lock = threading.Lock()
    def state(self):
        with self.lock:
            return {str(i): r["mode"] for i, r in self.running.items()}
    def _announce(self):
        self.bridge.broadcast("VIRTUALSTATE " + json.dumps(self.state()))
    def stop(self, idx):
        with self.lock:
            r = self.running.pop(idx, None)
        if r: r["stop"].set()
        self._announce()
    def start(self, idx, mode, vs):
        self.stop(idx)
        stop = threading.Event()
        with self.lock:
            self.running[idx] = {"mode": mode, "stop": stop}
        threading.Thread(target=self._run, args=(idx, mode, dict(vs), stop), daemon=True).start()
        self._announce()
    def _run(self, idx, mode, vs, stop):
        if mode == "list":
            states = _vs_states(vs)
            if not states:
                self.stop(idx); return
            i = 0
            while not stop.is_set():
                v = states[i % len(states)]; i += 1
                fam = vs.get("family","color")
                if fam=="color": vs["color"]=v
                elif fam=="pwm": vs["percent"]=v
                elif fam=="named": vs["namedMid"]=v
                else: vs["on"]=v
                self.bridge.send_message("FFFF", _vs_payload(vs))
                if i >= len(states) and not vs.get("loop", True): break
                stop.wait(max(0.25, vs.get("dwellMs",2000)/1000.0))
        else:
            rate = vs.get("rateMs",1000)
            if not rate:
                self.bridge.send_message("FFFF", _vs_payload(vs))
            else:
                while not stop.is_set():
                    self.bridge.send_message("FFFF", _vs_payload(vs))
                    # auto-step percent: bridge implements wrap/stop only;
                    # bounce is NOT implemented here (percent clamps in payload)
                    if vs.get("family") in ("pwm","named") and vs.get("autoMode") not in (None,"off"):
                        vs["percent"] = vs.get("percent",0) + vs.get("stepInc",10)
                        if vs["autoMode"]=="wrap": vs["percent"] %= 100
                        elif vs["autoMode"]=="stop": vs["percent"]=max(0,min(100,vs["percent"]))
                    stop.wait(rate/1000.0)
        with self.lock:
            if self.running.get(idx,{}).get("stop") is stop:
                self.running.pop(idx, None)
        self._announce()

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


CLEARLOST_RE = re.compile(r"^CLEARLOST ([0-9A-Fa-f]{4}) ([0-9A-Fa-f]{4})$")


def validate_clearlost(body):
    """Validate a POST /send {"line": "CLEARLOST pppp cccc"} body.
    Only that exact shape may reach the serial line - no other raw
    line is ever forwarded. Returns (parent, child, error)."""
    try:
        data = json.loads(body)
    except (ValueError, UnicodeDecodeError):
        return None, None, "body is not JSON"
    m = CLEARLOST_RE.match(str(data.get("line", "")).strip())
    if not m:
        return None, None, "line must be CLEARLOST <parent4> <child4>"
    return m.group(1).upper(), m.group(2).upper(), None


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
    # Minimum 3: total-length byte + smallest block (len+cmd, e.g.
    # named GOODMORNING_02 = 03 02 00). Length consistency below
    # still rejects garbage. (Gary, Dec 28, 2026.)
    if not (3 <= len(tokens) <= 32):
        return None, None, "payload must be 3 to 32 bytes"
    payload = []
    for tok in tokens:
        if not BYTE_RE.match(tok):
            return None, None, f"bad hex byte: {tok!r}"
        payload.append(int(tok, 16))
    if payload[0] != len(payload) or payload[1] != len(payload) - 1:
        return None, None, "length bytes disagree with the byte count"
    return dst.upper(), payload, None


def make_handler(bridge):
    if not hasattr(bridge, "virtual"):
        bridge.virtual = VirtualEngine(bridge)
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
            elif self.path == "/virtual-state":
                self._reply(200, json.dumps(bridge.virtual.state()))
            elif self.path == "/events":
                self._events()
            elif self.path == "/status":
                self._reply(200, json.dumps({
                    "bridge_server_version": BRIDGE_SERVER_VERSION,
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
            if self.path == "/virtual":
                length = int(self.headers.get("Content-Length") or 0)
                body = self.rfile.read(length) if length else b"{}"
                try:
                    req = json.loads(body)
                    idx = int(req.get("idx", 0))
                    if req.get("action") == "stop":
                        bridge.virtual.stop(idx)
                    else:
                        bridge.virtual.start(idx, req.get("mode") or "rate", req.get("vo") or req.get("vs") or {})
                    self._reply(200, json.dumps({"ok": True, "state": bridge.virtual.state()}))
                except (ValueError, TypeError) as exc:
                    self._reply(400, json.dumps({"ok": False, "error": str(exc)}))
                return
            if self.path != "/send":
                self._reply(404, json.dumps({"ok": False, "error": "not found"}))
                return
            length = int(self.headers.get("Content-Length") or 0)
            body = self.rfile.read(length) if length else b""
            if b'"line"' in body:
                parent, child, error = validate_clearlost(body)
                if error:
                    self._reply(400, json.dumps({"ok": False, "error": error}))
                    return
                ok, error = bridge.send_clearlost(parent, child)
                if ok:
                    self._reply(200, json.dumps({"ok": True}))
                else:
                    self._reply(503, json.dumps({"ok": False, "error": error}))
                return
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
    print(f"WHAT Configurator (bridge_server {BRIDGE_SERVER_VERSION}):  http://localhost:{args.http_port}/", flush=True)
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
