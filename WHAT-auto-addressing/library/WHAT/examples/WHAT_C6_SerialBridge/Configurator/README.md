# WHAT Configurator — PC side

Lives under the WHAT_C6_SerialBridge example so it ships with the WHAT library. Shortcuts at the repository root and WHAT-auto-addressing root point to `dist\WHAT_Configurator.exe` after building.

**Vocabulary (Gary, Jan 2, 2027): Information has a source and followers. Configuration has a destination.** The page therefore shows **Sources** (what a device announces) and **Followers** (endpoints that choose a source to follow), and the bridge's software announcements are **Virtual Sources**. "Destination" is reserved for directed configuration and the literal frame-destination field; broadcast information has followers, not a destination. Stored keys (`whatVirtualOutputs`, the `outputs` key in `what_config.json`, the `/virtual` request's `vo` key) keep their old names for compatibility.

## Summary

The computer interface for a WHAT network, in three dumb pieces:

1. **The bridge unit** (the `WHAT_SerialBridge` sketch one folder up): a
   WHAT node whose app does nothing but print every network frame it
   hears to its USB serial port as a `TAP` line, and transmit raw WHAT
   messages the PC hands it on `SEND` lines. No features live in the
   unit — by design.
2. **`bridge_server.py`** (this folder): a single-file Python host that
   owns the unit's COM port on the basement PC, serves the page to the
   whole home network, streams the unit's lines to every open page, and
   passes sends back down the cable. Its dependencies are pyserial and segno (for QR codes);
   everything else is the Python standard library (HTTP via
   `http.server`, live feed via Server-Sent Events — no websocket
   library).
3. **`WHAT_Configurator.html`** (this folder): the page. This is where the
   features live now — the census, the identity decode, rename, and
   link-table reading/writing that used to be the Nano tester app's
   serial commands (C / N / RESIGN / S / H, removed from the firmware
   Dec 5, 2026). The page composes the same base messages the tester
   composed and sends them through the pipe.

```
WHAT network ~~~~radio~~~~ bridge unit --USB serial--> bridge_server.py --HTTP--> any browser in the house
              <~~~radio~~~~            <--SEND lines--                    <--POST /send--
```

The unit is a window, never a master: it originates nothing, filters
nothing in the base, and the network runs fine with the PC off.

## Run it

```
pip install pyserial segno
python bridge_server.py --port COM5
```

- `--port` — the bridge unit's serial port (e.g. `COM5` on Windows,
  `/dev/ttyUSB0` on Linux). Default: the first serial port found.
- `--baud` — default 115200 (Gary's standing rule for all projects).
- `--http-port` — default 8420. `--host` — default `0.0.0.0`, i.e. the
  page is reachable from other devices on the home network at
  `http://<basement-pc-address>:8420/`. The server prints both the
  localhost and LAN URLs at startup, plus a QR code for the LAN URL
  that a phone camera can scan. The page also has a Show QR code
  button for handing the address to another device.
- If pyserial is missing, the server prints the pip instruction and
  exits. If segno is missing, the page still serves but QR generation
  is unavailable. If the serial port can't be opened (unit unplugged), the page
  still serves, marked "not connected" — plug the unit in and restart.

## Run it without Python (executable)

On Windows the bridge can be packaged as a single program,
`WHAT_Configurator.exe`, with the page bundled inside it — after that, no
Python is needed to run it. (An .exe has to be built on Windows, so
the build happens once, on the Windows PC itself.)

1. Pull this folder to the Windows PC.
2. Double-click **`build_exe.bat`** (in this folder). It checks for
   Python, installs the build tools (PyInstaller, pyserial and segno)
   if they're missing, and builds the program. Python is needed only
   for this one-time build.
3. Run **`dist\WHAT_Configurator.exe`**. Copy it anywhere you like first —
   it's a single self-contained file.

- The .exe takes exactly the same options as the Python version:
  `WHAT_Configurator.exe --port COM5`, `--http-port 8420`, and so on. With
  no `--port` it uses the first serial port it finds.
- It runs in a console window that prints the localhost and LAN URLs
  and a QR code for the LAN URL, same as the Python version. To stop it, close the window (or
  Ctrl+C).
- The first time it runs, Windows Firewall may ask whether to allow
  it on your home network — say yes (private network). That one
  allowance is what lets your phone and other devices open the page;
  without it the page only works on the PC itself.
- There is no password. To prevent accidental changes, the page starts
  with **Changes: OFF** on every load. Viewing, census, link reading,
  log copying and QR display work while OFF; renaming, link editing,
  clearing data and raw sends require pressing the change-enable
  button first.
- Packaging was proven on Linux (a one-file build of the same script
  served the bundled page correctly); the Windows .exe is built by
  the same PyInstaller command in `build_exe.bat`, with the Windows
  data-file separator.

## Hand-testing the unit from a terminal

Open the unit's port in CoolTerm (or any terminal) at 115200, press
Enter on an empty line (nothing should happen), then:

```
SEND FFFF 05 04 F0 34 03
```

That is a broadcast GET_IDENTITY — every member answers, and each
answer comes back as a TAP line. A directed rename of node 1001:

```
SEND 1001 0C 0B F0 3A 4B 69 74 63 68 65 6E 00
```

("Kitchen" + the terminating 0; total length 0x0C = 12 bytes.)
A malformed line — bad hex, or length bytes that disagree with the
byte count — is answered with a single `ERR` and nothing is
transmitted. Lines that don't start with SEND are ignored silently.

## Serial protocol v1 (unit ↔ PC, text lines at 115200)

**Unit → PC** — one line per tapped frame that passes the bridge app's
PAN filter (the unit's own PAN, the broadcast PAN, or everything while
the unit has no PAN yet):

```
TAP <src4> <dst4> <pan4> <rssi>: <payload hex bytes>
```

Addresses and PAN are 4 hex digits, zero-padded; RSSI is the radio's
value in decimal; the payload is verbatim, its own length byte first.

**PC → Unit:**

```
SEND <dst4> <payload hex bytes>
```

`dst4` is the literal frame destination (FFFF = broadcast information, which has followers, not a destination; a specific address is for directed configuration). The payload is the
complete WHAT message exactly as on the wire (formats below).

> **Protocol decision, flagged:** the destination rides in the SEND
> line, outside the payload. It has to: SET_WHOAMI_03 and
> SET_LINK_ENTRY_03 are directed-only — their base handlers refuse any
> frame not addressed to the receiving node (`Rx_SET_WHOAMI_03`,
> `Rx_SET_LINK_ENTRY_03` in z_WHAT.ino) — so a payload-only line could
> never rename a node or write its link table. The payload itself stays
> byte-for-byte the on-wire message.

## WHAT wire formats (as implemented here)

Every WHAT message payload has the same 4-byte head (WHAT_TxStart,
z_WHAT.ino):

| Byte | Meaning |
|---|---|
| 0 | Total payload length, counting this byte (max 28 — NUM_PAYLOAD_BYTES) |
| 1 | Block length = total − 1 |
| 2–3 | Message ID, high byte first |
| 4… | Data |

### Identity (z_WHAT_Command.h; handlers in z_WHAT.ino)

- **GET_IDENTITY_03** `0xF034`, total 5: data = `[selector]` —
  1 = abilities, 2 = whoami, 3 = both (the receiver masks it with
  0x03). Directed asks one node; broadcast asks every member, replies
  paced with an address-keyed stagger. A preemie never answers.
- **REPLY_ABILITIES_03** `0xF036`, total 28: 24 data bytes —
  `[0..3]` software version as 4 BCD bytes (the node's
  WHAT_SOFTWARE_VERSION, YYMMDD## — the bytes read as hex digits, e.g.
  `26 12 05 03` = 26120503), `[4..11]` the abilities word (8 bytes,
  most significant first; one nibble per ability in dictionary order —
  position 0 is the high nibble of byte 4), `[12..13]` parent address,
  high byte first, `[14..23]` spare, zero.
- **REPLY_WHOAMI_03** `0xF038`, total 5 + name length: data = the
  node's name bytes + a terminating 0.
- **SET_WHOAMI_03** `0xF03A`, total 5 + name length: data = name bytes
  + a terminating 0. **Directed only** — a broadcast rename is refused.
  Names are capped at 24 characters; a name with no 0 inside 25 bytes
  is refused whole. An empty name (just the 0) erases the node's EEPROM
  name, back to its factory name. The node stores the name in EEPROM
  and answers with REPLY_WHOAMI_03.

**Ability dictionary** (z_WHAT_Command.h, append-only — the nibble's
value is the count of that ability on the node, saturating at 15):

| Pos | Ability | Pos | Ability |
|---|---|---|---|
| 0 | TMPTR | 6 | FET_LOW |
| 1 | AI | 7 | FET_HI |
| 2 | DI | 8 | TRIAC |
| 3 | DO | 9 | PWM |
| 4 | LED | 10 | DISP |
| 5 | RGB | 11–15 | reserved |

### Link table (per-follower entries; handlers in the WHAT library)

Table size is 16 entries (WHAT_MAX_LINK_ENTRIES); this hardware has 3
FET follower endpoints (NUM_OUTPUTS, a legacy library name).

- **GET_LINK_ENTRY_03** `0xF062`, total 5: data = `[selector]` — an
  entry number, or `0xFF` for all. Directed: that unit answers (a
  single-entry ask gets the entry even if blank — the blank is the
  answer). Broadcast: only units that have entries answer, paced with
  jitter + 40 ms spacing.
- **REPLY_LINK_ENTRY_03** `0xF063`, total 12, one packet per entry,
  directed back to the asker, in SET's layout. Entry `0xFF` = end of
  that unit's list (its other fields are blank: endpoint FF, source
  FFFF, command FFFF, channel FF, flags FF).
- **SET_LINK_ENTRY_03** `0xF061`, total 12, **directed only**. Data:

  | Byte | Field |
  |---|---|
  | 4 | entry number (0–15) |
  | 5 | follower endpoint |
  | 6–7 | source address, **low byte first** |
  | 8–9 | command (message ID), **low byte first** |
  | 10 | channel |
  | 11 | flags |

  A source of `0xFFFF` clears the entry. Otherwise a follower endpoint ≥ the
  node's NUM_OUTPUTS is refused. The write persists to EEPROM in the
  handler. There is no reply to a SET — read the entry back with GET to
  confirm.

Note the byte-order split, straight from the base code: message IDs in
the 4-byte head are high byte first; the source and command fields
inside a link entry are low byte first (`Rx_SET_LINK_ENTRY_03` reads
`payload[i] + payload[i+1] * 0x100`).

## What the page does

- **Node list** — every source address heard in TAP traffic, with last
  heard time, last RSSI, and a message count. Built purely by
  listening. The Census button broadcasts GET_IDENTITY selector 3.
- **Node page** (click an address) — "Ask who it is" sends a directed
  GET_IDENTITY selector 3 and displays the replies: WHOAMI name,
  abilities decoded to text (e.g. `3× AI`), software version, parent.
  Rename (≤24 chars) and Erase-name buttons send directed SET_WHOAMI.
- **Links** — "Get links" sends GET_LINK_ENTRY (all) and renders the
  REPLY_LINK_ENTRY packets as a table until the end-of-list marker.
  Each row has a Clear button (a SET with source FFFF). The form below
  composes a SET_LINK_ENTRY for any entry/follower/source/command/
  channel/flags.
- **Raw send** — frame destination + payload hex, with the length bytes
  checked in the page before sending (the server and the unit check
  them again).
- **Raw traffic log** — every line from the unit (TAP lines, ERR,
  boot banners), newest last, capped at 300 lines; the page's own
  sends appear as blue `>> SEND …` lines. The server also replays the
  last 200 lines to a page when it connects, so a freshly opened page
  shows recent traffic and the nodes it names.

## HTTP endpoints (bridge_server.py)

| Endpoint | Meaning |
|---|---|
| `GET /` | This page. |
| `GET /events` | Server-Sent Events stream: one `data:` event per serial line. |
| `GET /status` | JSON: unit connected?, port, baud, browser count. |
| `POST /send` | JSON `{"dst": "1001", "payload": "05 04 F0 34 03"}` → writes the SEND line. 400 on a malformed message, 503 when no unit is connected. |

## Unverified — read before trusting

- **Nothing in this PC chain has run against real WHAT hardware yet.**
  The page's decoders are written from the base code. The identity
  decode (offsets, BCD version, abilities nibble order, parent) mirrors
  the old tester app's decoders, which *were* bench-verified on
  Dec 3, 2026 — the link decode follows `Rx_SET_LINK_ENTRY_03` /
  `Tx_REPLY_LINK_ENTRY_03` directly and has not been bench-checked.
  First bench pass: pull, flash the bridge unit, run the server, press
  Census, and compare one node's page against its tester-era census.
- The TAP line format follows the serial protocol as specified Dec 5,
  2026; it is *not* identical to the earlier tap proof print (which
  carried `src`/`dst`/`pan` labels). The firmware, this server, and
  this page all speak the format above; a terminal log from the older
  proof build will not parse here.
- RSSI is the radio's raw value, printed decimal by the unit and shown
  as-is — same convention as the bench monitors.
- What a link entry's (command, channel) pair *does* is decided by the
  base's link dispatch on the node, not by this page. The page edits
  the table; it does not promise behavior.
