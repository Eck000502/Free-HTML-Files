# WHAT Configurator — PC side

The computer window into a WHAT network. It lives under the
WHAT_C6_SerialBridge example so it ships with the WHAT library.
Shortcuts at the repository root and the WHAT-auto-addressing root
point to `dist\WHAT_Configurator.exe` after building (see below).

**Vocabulary (Gary, Jan 2, 2027): "Information has a source and followers. Configuration has a destination."** The page therefore
shows **Sources** (what a device announces) and **Followers**
(endpoints that choose a source to follow), and the bridge host's
software announcements are **Virtual Sources**. "Destination" is
reserved for directed configuration and the literal frame-destination
field; broadcast information has followers, not a destination.

Inputs and outputs still identify hardware — that is traditional,
and the page keeps those names where they mean a pin or a physical
ability (Analog Input, Digital Input, FET Low, and so on). They just
have a more ambiguous meaning on the air: a switch pin is an input
to its device, but what it broadcasts is a source stream; a FET is
an output, but what it broadcasts is its actual state for followers
to watch. "Monitor" wording is fine and stays where it is.

Stored names from before the vocabulary pass are kept for
compatibility: the `whatVirtualOutputs` and `whatVirtualButtons`
browser keys, the `outputs` key in `what_config.json`, and the
`/virtual` request's `vo` key (the host also accepts `vs`). Renaming
those would orphan saved configuration for no user benefit.

## The three pieces

1. **The bridge unit** — the `WHAT_C6_SerialBridge` sketch one folder
   up, running on an ESP32-C6. It joins the network as a window: a
   leaf that never founds a network, never offers a child address,
   and whose button never allows a join or arms a replacement
   (never-parent + never-allow traits). A real member's button press
   lets it join, like any preemie. Once on the network it does three
   things: prints every frame that passes its PAN filter to USB
   serial as a `TAP` line, transmits raw WHAT messages the PC hands
   it on `SEND` lines, and signs clear-lost-child requests in
   firmware on `CLEARLOST` lines (the security key never leaves the
   unit). It has no follower endpoints of its own — link entries
   written to it are refused — and the network runs fine with the PC
   off. The window is never a master.
2. **`bridge_server.py`** — a single-file Python host that owns the
   unit's serial port, serves the page on the home network, streams
   the unit's lines to every open page (Server-Sent Events), and
   passes sends back down the cable. It also owns the shared page
   configuration (`what_config.json`, beside the script or exe, never
   inside the exe bundle) and runs the Virtual Sources, so every
   browser — desktop, phone — sees the same buttons and state.
   Dependencies: pyserial (required) and segno (optional, QR codes
   only); everything else is the Python standard library.
3. **`WHAT_Configurator.html`** — the page. Census, device identity,
   rename, Sources/Followers, link editing, defined settings,
   alerts, Virtual Buttons, the replacement guide, raw send, and the
   traffic log all live here. The page composes WHAT messages and
   sends them through the pipe; the footer shows the page build
   (`PAGE_BUILD`, YYMMDD##) so a stale page is recognizable.

```
WHAT network ~~~~radio~~~~ bridge unit --USB serial--> bridge_server.py --HTTP--> any browser in the house
              <~~~radio~~~~            <--SEND lines--                    <--POST /send--
```

## Run it with Python

```
pip install pyserial segno
python bridge_server.py --port COM7
```

Options, from the host's own argument parser:

- `--port` — the bridge unit's serial port (`COM7` on Windows,
  `/dev/ttyUSB0` on Linux). Default: the first serial port found.
- `--baud` — default 115200.
- `--host` — default `0.0.0.0`, reachable from the whole home
  network. `--http-port` — default 8420.

At startup the host prints the localhost URL, the home-network URL,
and a QR code for the LAN URL (when segno is installed) that a phone
camera can scan; the page also has a Show QR code button. If
pyserial is missing the host prints the pip instruction and exits.
If segno is missing the page still serves, without QR generation.
If the unit is unplugged or the port cannot be opened, the page
still serves marked not connected, and the host keeps retrying the
same port — plug the unit back in and it reconnects. If the unit
comes back on a different COM number, restart with `--port`.

There is no password; anyone on the home network can open the page.
The guard against accidental changes is the **Changes** gate: it
starts OFF on every page load. Viewing, census, link reading, log
copying, QR display, pressing a configured Virtual Button, Stop,
and alert Dismiss work while OFF. Renaming, link/setting/alert
editing, resolving a lost child, clearing data, raw sends, and
starting/sending/stepping/playing a Virtual Source require Changes
ON. Button names and Virtual Source parameters can be edited while
OFF.

## Run it as an executable (Windows)

`build_exe.bat` in this folder packages `bridge_server.py` and the
page into one program, `dist\WHAT_Configurator.exe`, that needs no
Python to run:

1. Pull the repository.
2. Close any running `WHAT_Configurator.exe`.
3. Run **`build_exe.bat`**. It checks for Python (needed only for
   the build, with "Add python.exe to PATH" ticked), installs
   PyInstaller, pyserial, and segno, and builds the exe.
4. Run **`dist\WHAT_Configurator.exe`**, then reload the page and
   check the footer page build matches the pulled
   `WHAT_Configurator.html`.

The page is **bundled inside the exe at build time**. Pulling a
newer `WHAT_Configurator.html` beside the exe changes nothing the
exe serves — after any page change, close the exe, rerun
`build_exe.bat`, run the fresh exe, and reload. Restarting the host
stops Virtual Source broadcasts and drops the serial connection;
the bridge unit reconnects on the same port. `what_config.json`
lives beside the exe, outside the bundle, so shared buttons and
Virtual Sources survive rebuilds — if you copy the exe somewhere
else, its configuration file is created beside the copy.

The exe takes the same options as the Python version
(`WHAT_Configurator.exe --port COM7`, `--http-port 8420`, and so
on); with no `--port` it uses the first serial port found. It runs
in a console window printing the URLs and QR code; close the window
or Ctrl+C to stop. The first run, Windows Firewall may ask whether
to allow it on the home network — allow it on the private network,
or the page will only work on the PC itself.

## What the page does

**Main** — configured Virtual Buttons (only configured ones show;
pressing one drives its bridge-owned Virtual Source, and works with
Changes OFF), the device list built purely by listening (address,
name when known, last heard; a device quiet for 30 s goes grey),
**Census** (broadcasts GET_IDENTITY selector 3 — abilities plus
whoami — and every member answers), and **Clear page data** (wipes
the list, the traffic log, and the host's replay memory so no
ghosts return on reload).

**Settings** — the Changes gate explained, Virtual Button
configuration (16 buttons; name and configured state are
bridge-shared in `what_config.json`, with a local browser copy), and
the **Virtual Sources**: software announcements broadcast from the
bridge address at a set rate, or stepped, or played through a list
of states with dwell and loop. Families: Color Light, PWM percent,
Digital Input, Light, FET Low, Triac, and Named command, each on a
channel 1–254. Make a follower follow one in Add Link (source:
Virtual Source — bridge), then start it and watch the follower
follow; parents with children repeat it across hops, so it doubles
as the range/relay test instrument. Broadcasts survive page reload;
they stop on Stop, Changes OFF, or host restart. Parameters persist
in the shared config; starting/sending/stepping/playing need
Changes ON, Stop always works.

**Device page** (click a device) — address, abilities decoded to
text (a count of 15 means 15 or more), software version, parent,
and who it is looking for, with a **Resolve** action for a lost
child slot (signed clear; press the parent unit's network button
within 30 seconds when prompted). **Rename** (up to 24 characters,
stored in the device's own EEPROM) and **Erase name** (back to the
factory name) are directed configuration. Below: **Sources**, what
this device announces, including actual-state streams ("FET Low
actual", "PWM actual") — the truth a tile light should follow;
**Followers**, the endpoints you click to choose their source, with
tile alert thresholds and tile Mode/Step/Name/Line 2/Value/Unit
grouped with each tile; and **Defined Settings**, knobs the device
app itself declares over FA/FB (toggle / step / choice / text),
rendered generically from the device's own definitions — no
app-specific page code. A numeric setting's value is also broadcast
(FB01), so a follower can follow a setting itself.

**Follower page** — what this follower currently follows, read back
from the device's link table. **Add Link** offers source candidates
grouped by device name (Expand a device, then Follow / Follow
Inverted / Follow Color; REMOVE deletes the entry from this
follower). Heard streams are marked heard; declared-but-not-heard
sources are still followable, and a 15+ ability takes a typed
channel 16–254. **Add Command** binds a named command (Good
Morning, Goodnight, I'm Leaving, …) with Turn On / Turn Off / a
percent stored in the link entry — the command itself carries no
value, and its state latches.

**Traffic** — Census and Clear again, the **Replacement Guide**
(walks a lost-unit replacement one verified step at a time,
watching the network confirm each step), **Send** (raw frame
destination plus payload hex, length bytes checked in the page, the
host, and the unit), and the **raw traffic log**: every line from
the unit, newest last, capped at 300 lines, with Copy log and a
Hide data messages filter (system/MAC only). The page's own sends
appear as `>> SEND …` lines. On connect the host replays the last
200 serial lines, so a fresh page shows recent traffic and the
devices it names.

**HELP** — contextual help that follows the view you are in: a
quick summary, with a deeper explanation that expands in place,
including the tile two-halves recipe (button is a source, light is
a follower, each needs its own link entry) and the PWM +/− pair
recipe.

## Serial protocol v1 (unit ↔ PC, text lines at 115200)

**Unit → PC** — one line per tapped frame that passes the bridge
app's PAN filter (the unit's own PAN, the broadcast PAN, or
everything while the unit has no PAN yet):

```
TAP <src4> <dst4> <pan4> <rssi>: <payload hex bytes>
```

Addresses and PAN are 4 hex digits, zero-padded; RSSI is the
radio's value in decimal; the payload is verbatim, its own length
byte first. Other lines (boot banner, status, `ERR`) are for humans;
the page parses TAP lines.

**PC → Unit:**

```
SEND <dst4> <payload hex bytes>
CLEARLOST <parent4> <child4>
```

`dst4` is the literal frame destination: `FFFF` is broadcast
information, which has followers, not a destination; a specific
address is directed configuration. It rides outside the payload
because directed-only messages (rename, link-table write) are
refused by their handlers unless the frame is addressed to the
receiving node — a payload-only line could never rename a node or
write its link table. The payload stays byte-for-byte the on-wire
message. A malformed SEND (bad hex, length bytes disagreeing with
the byte count) is answered with a single `ERR` and nothing is
transmitted; lines that are not SEND/CLEARLOST are ignored silently,
except the terminal keys `a` (abandon the bridge unit itself) and
`h` (help) for a human at a terminal while the host is not holding
the port. There is no replace key: a bridge is a window, never a
replacement. BOOT on the unit prints one status line; holding BOOT
while powering up is C6 download mode, not the sketch.

Hand-testing from a terminal at 115200 (host stopped, so the port
is free):

```
SEND FFFF 05 04 F2 34 03
```

Broadcast GET_IDENTITY selector 3 — every member answers, each
answer a TAP line. A directed rename of node 1001 to "Kitchen":

```
SEND 1001 0C 0B F2 3A 4B 69 74 63 68 65 6E 00
```

(name bytes plus terminating 0; total length 0x0C = 12 bytes.)

## Wire format, as much as this page composes

A WHAT message is one or more blocks. Each block is
`[total length][command…][data…]`, where the length counts itself
and the command suffix in the library header is that same total
(`SET_LINK_ENTRY_0C` is a 12-byte block). A command byte above
`0xEF` means another command byte follows, so configuration commands
are two bytes (`F2 61`) while information families are one. The
families the page labels and follows:

- **7x** physical command, **8x** physical reply, **Ax** virtual
  command, **Bx** virtual reply. The low nibble is the ability
  (0 TMPTR, 1 AI, 2 DI, 3 DO, 4 LED, 5 RGB, 6 FET_LOW, 7 FET_HI,
  8 TRIAC, 9 PWM, A DISP), and a channel byte after the command
  indexes 1–254 within the family. Inputs are commands — something
  should act; actual output changes are replies — the follower
  announcing what it is really doing.
- **Identity** (`F2` page): GET_IDENTITY `F2 34` with a selector
  mask (1 abilities, 2 whoami, 3 both); REPLY_ABILITIES `F2 36`
  (software version, abilities word — one count nibble per ability
  in the dictionary order above, 15 = 15 or more — parent, named-
  command mask); REPLY_WHOAMI `F2 38`; SET_WHOAMI `F2 3A`, directed
  only, empty name erases to factory.
- **Link table** (`F2` page): SET_LINK_ENTRY `F2 61`, directed only,
  12 bytes — entry number, endpoint-command, endpoint-index 1–254,
  source address low byte first, stream command low byte first,
  channel, flags. A source of `FFFF` clears the entry. The endpoint
  pair names the follower (tile = `AA`/index, FET_LOW 3 = `76`/3,
  aura RGB 1 = `75`/1); the source/stream/channel name what it
  follows. GET_LINK_ENTRY `F2 62` takes an entry number or `FF` for
  all; REPLY_LINK_ENTRY `F2 63` answers one packet per entry in
  SET's layout, ending with an entry-`FF` marker carrying the
  entries in use and the table capacity. Table size is the app's
  choice, capped at 32 entries in the library; the page reads the
  real capacity from that marker. There is no reply to a SET — the
  page reads the entry back to confirm.
- **Defined settings** (`FA`/`FB` pages): definition ask/replies
  `FA 01`–`FA 04`, value set/get/reply `FB 01`–`FB 03`, text
  set/reply `FB 04`/`FB 05`. Ask, set, and get are directed
  configuration; the `FB 01` value broadcast is information a
  follower can follow.

The full command dictionary is `WHAT_Command.h` in the library;
this page composes the same messages and decodes the same replies,
it does not define its own dialect.

## HTTP endpoints (bridge_server.py)

| Endpoint | Meaning |
|---|---|
| `GET /` (also `/WHAT_Configurator.html`, `/WHAT_Bridge.html`) | The page. |
| `GET /events` | Server-Sent Events: one `data:` event per serial line, last 200 replayed on connect. |
| `GET /status` | JSON: host version, unit connected?, port, baud, browser count. |
| `GET /connect-info` | JSON: page name, LAN URL, QR available? |
| `GET /qr.svg` | QR code for the LAN URL as SVG; 503 when segno or the LAN address is unavailable. |
| `GET /config` | The shared `what_config.json` (`{}` when none saved yet). |
| `POST /config` | Replace the shared config (validated as JSON before storing). |
| `GET /virtual-state` | JSON: which Virtual Sources are running, by index and mode. |
| `POST /virtual` | Start/stop a Virtual Source: `{"idx": n, "action": "stop"}` or `{"idx": n, "mode": "rate"\|"list", "vo": {...}}` (`vs` also accepted). |
| `POST /clear` | Forget the host's replay history. |
| `POST /send` | `{"dst": "1001", "payload": "05 04 F2 34 03"}` writes a SEND line; `{"line": "CLEARLOST pppp cccc"}` is the only raw-line shape forwarded. 400 on malformed, 503 with no unit connected. |

## Honest limits

- The bridge unit must join the network before the page sees
  anything beyond its own traffic: a member's button press allows
  it in. Until then the census is empty, correctly.
- The page's picture is built by listening. A device that has not
  been heard since Clear, or whose replies were dropped on a busy
  USB link (the unit drops prints rather than stall), is absent or
  stale until heard again. Census is the remedy.
- No password and a LAN-wide bind by default: treat the page as
  trusted-home-network only. The Changes gate is accident
  protection, not security.
- A Virtual Source is only as present as the bridge host: host
  restart, Changes OFF, or Stop ends the broadcast, and followers
  hold their last followed value until something else announces.
- This README describes the code as of configurator page build
  27010202 and bridge_server 27010201 (Jan 2, 2027). That build was
  compile-checked and byte-verified when pushed, not yet
  bench-proven; the footer page build is the check that the page
  you are looking at is the page this describes.
