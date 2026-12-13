# WHAT experiment — ESP32-C6 forward; Nano archived Dec 12, 2026

Summary first: Gary's decision Dec 12, 2026 evening — set the Nano
aside, archive ALL the Nano stuff, continue WHAT forward on the
ESP32-C6. His Nano hardware is put away. This folder is the
forward path: the `WHAT_Experiment` library (v1.6.1, base
26121206) plus two examples, `WHAT_C6_Range` (beacon + light, so
two C6 units form the complete range/link pair) and
`WHAT_C6_SerialBridge` (the PC bridge, ported from the Nano app —
the TAP/SEND serial protocol is unchanged, so the PC server and
configurator page needed no changes). All Nano/MRF material
outside Archive moved byte-for-byte to
`WHAT-auto-addressing/Archive/Nano-2026-12-12/` (140 files, index
README there); nothing was deleted. A temporary serial virtual
network button (p/r/a/h) is in both C6 examples until real button
hardware is connected, because BOOT-at-power is download mode and
the hold-at-power abandon gesture cannot run on a C6.

Diagnostic build Dec 12, 2026 evening (v1.6.1 / base 26121206):
first all-C6 link ritual did not complete per spec. Clear bug
found and fixed: registry seats were 28, but base registers 25
messages and FullLink 4 more (29) — the boot "Message Reception
buffer Overflow" print was REMOVE_FULL_LINK registration being
refused, breaking unlink reception. Seats restored to 32 (live
library value). LINK_MONITOR is ON in this build so the bench
log narrates Tx/Rx request/accept/remove, peer and timeouts;
comment it out in WHAT_Experiment.h for production. Repeat:
flash both C6 units, hold initiator BOOT full 5 s (green
flashing, then blue/green), release, press second unit BOOT
once — expect both solid green ~5 s, NetAlive, both stepping
colors. Then initiate from either unit (other flashes green =
already linked), press other — both red ~5 s, colors stop.
Send the initiator log either way.

Why: the library-held-table mechanism does not fit the Nano
(archived example: 32,284 flash vs 30,720 max, 1,564 over; 1,833
RAM), and the feature queue still ahead — net-allow token/abort,
rolling code — will not fit either. On the C6 the same library is
at 29% flash / 7% RAM. The architecture is unchanged: the library
polls the hardware, buffers and classifies messages (MAC / beacon /
data / directed-config), acts on MAC itself, and holds/manages the
link table mechanism; the app controls table size (32 entries),
declares static storage, and owns meaning through one match
callback. Information is broadcast, receiver-gated by explicit
entries (including RGB endpoint 3); it is never directed.

## Layout

- `library/WHAT_Experiment/` — temporary separate library, own
  name/headers (`WHAT_Experiment.h`, `WHAT_Experiment_Command.h`,
  `WHAT_Experiment_FullLink.h`) so the IDE cannot silently pick
  live WHAT. `src/WHAT.cpp` + `src/WHAT_FullLink.cpp` + radio
  seam/drivers.
- `library/WHAT_Experiment/examples/WHAT_C6_Range/` — range light
  + beacon in one app (v26121205). Broadcasts `CMD_COLOR00_05`
  every 250 ms cycling red/green/blue/white, paints the onboard
  WS2812 only when an explicit RGB entry links that sender, FET
  entries, ritual lamp stand-down, `Serial.setTxTimeoutMs(0)`
  kept. Two C6 units = full pair test. Temporary virtual button:
  serial keys p (press/hold), r (release), a (abandon
  auto-gesture), h (help), OR'd with the physical BOOT button.
- `library/WHAT_Experiment/examples/WHAT_C6_SerialBridge/` — PC
  serial bridge (v26121206), ported from the archived Nano
  `WHAT_SerialBridge`. Same protocol v1: TAP lines out, SEND lines
  in, 115200 baud; `bridge_server.py` + configurator page (kept
  forward at `rebuild/WHAT_SerialBridge/PC/`) work unchanged.
  Window mode handed to the library: never founds, never
  button-allows. Link table handed over (32 entries) with
  validate-refuses-all and a no-op match callback — a window has
  no outputs. Temporary virtual-button keys ride as single-char
  non-SEND lines (p/r/a/h) the PC server never sends; while the
  server holds the port, stop it to type keys from a terminal.
- `Archive/Nano-2026-12-12/` — archived Nano/MRF example +
  archive README explaining the move. History/witness, not the
  forward path.
- MRF24J40 driver decision: kept in the library, dormant.
  `src/radio/WHAT_Radio_MRF24J.cpp` and its private headers stay,
  architecture-guarded (`WHAT_Radio.h` selects by target), so a C6
  build never compiles them and never pulls in `mrf24j_G.h`.
  Reasons: Gary's no-delete rule, and the mixed MRF+C6 network
  witness story stays true in code. No capability was cut.

Install/select beside live WHAT: copy `library/WHAT_Experiment`
into the Arduino libraries folder next to the live `WHAT` folder
(do not replace it). The example includes `<WHAT_Experiment.h>` /
`<WHAT_Experiment_FullLink.h>`, so the IDE resolves this library;
live sketches including `<WHAT.h>` keep resolving live WHAT.

## Interface exactly as built

App side, before `WHAT_begin()`:

```cpp
#define APP_LINK_ENTRIES 32
static WHAT_LinkEntry appLinkTable[APP_LINK_ENTRIES];
WHAT_SetLinkTable(appLinkTable, APP_LINK_ENTRIES);   // pointer+count
WHAT_SetLinkMatchRoutine(&App_OnLinkMatch);          // meaning
WHAT_SetLinkValidateRoutine(&App_ValidateLinkEntry); // SET gate
WHAT_SetAppRegistry(gblAppDirectedRegistry, 2);      // directed, default deny
WHAT_SetLinkAppRoutines(&App_OnLinkEstablished, &App_OnLinkRemoved);
WHAT_begin();
```

- `WHAT_LinkEntry`: output, source, command, channel, flags,
  lastValue (RAM-only) — 8 B RAM, 7 B EEPROM per entry. Flags:
  `LINK_ENTRY_FLAG_TOGGLE/VALUE/INVERT/FULLLINK`. Toggle is an
  entry flag delivering target state; there is no toggle command.
- Match callback:
  `void (uint8_t entry, uint8_t output, uint16_t source, uint16_t command, uint8_t channel, uint16_t value, uint8_t flags)`.
  The decoder scans the entire table; last change wins; value is
  uint16_t (RGB565 color, percent, tmptr at 1 °C). For primary
  outputs the library also writes `gblLinkIO.outputValue[output]`.
- Validation callback:
  `bool (uint8_t output, uint16_t source, uint16_t command, uint8_t channel, uint8_t flags)`.
  The C6 app accepts FET outputs 0–2 with PWM/DIG channels 1–3 and
  RGB endpoint 3 with color channel 1; named commands rejected
  (mask 0). Stale rows invalid against this are cleared on
  load/scan, reported, and persisted.
- Library API: `WHAT_LinkTableCount`, `WHAT_LinkEntryAt`,
  `WHAT_LinkHas`, `WHAT_LinkAdd`, `WHAT_LinkRemove`,
  `WHAT_LinkPeerLinked`, `WHAT_LinkHasBlankEntry`,
  `WHAT_LinkFirstBlankEntry`, `WHAT_LinkClearPeer`,
  `WHAT_LinkFillFromPeer`, `Tx_SET_LINK_ENTRY_03`,
  `Tx_GET_LINK_ENTRY_03`. The app does not poke the array
  directly. Mutations requested inside the match callback are
  deferred until the scan completes (queue of 4).
- Empty table: handing over count 0 deliberately is a range
  extender (member, relay, identify, directed commands still
  work). Never handing over prints `LinkTbl: NOT handed over` and
  actuates nothing. Preemie: no app/data send or receive until
  member; MAC join traffic excepted. Abandon purges entries
  network-wide (FORGET); loss/replacement does not purge — the
  network may answer a replaced address and the replacement's own
  links are redone manually. Outputs sit at their default boot
  state until the first update.

## Checksum / header / EEPROM

Whole-table CRC16 (poly 0x1021, init 0xFFFF) in a fixed 8-byte
header at the BEGINNING of the block at EEPROM `0x101` (past
whoami at `0xE6`–`0x100`; 8 + 32×7 = 232 bytes, ends 0x1E9 — fits
C6 512-byte emulation): magic `'L','3'`, version 3, stored count,
capacity, reserved 0, CRC low, CRC high. CRC covers version,
stored count, capacity, reserved, then the stored entry bytes.
Store writes entries first, header next, CRC bytes LAST as the
commit point, so a torn write fails CRC at boot and loads blank
with a plain print instead of half a table. Size changes report
plainly (`LinkTbl: size changed stored=N app=32
truncated/grown`), loading min(stored, app). Migration: a legacy
16-entry table (`'L','2'` at `0x74`) is read and rewritten in the
new format on first experiment boot; identity and whoami survive
untouched. Do not redefine `APP_LINK_EEPROM_LOCATION` in an app —
the library translation unit cannot see sketch defines; the
location is fixed at `0x101`.

Compile guards (in the header, when the app defines
`APP_LINK_ENTRIES` before including it): above 32 is an `#error`
(raise deliberately); EEPROM overflow is an `#error`.

## Compile results (this push, verified locally)

Board selection: Gary uses **ESP32C6 Dev Module** (COM5, USB CDC
On Boot Enabled) on his Super Minis — that works, do not switch.
Local compiles run both that FQBN
(`esp32:esp32:esp32c6:CDCOnBoot=cdc`) and MakerGO ESP32-C6
SuperMini as an equivalent; sizes differ by 40 flash bytes.

- `WHAT_C6_Range` (Dev Module): **392,818 flash (29%) / 25,700
  RAM (7%)**. MakerGO: 391,618 / 25,668.
- `WHAT_C6_SerialBridge` (Dev Module): **380,262 flash (29%) /
  25,468 RAM (7%)**. MakerGO: 379,196 / 25,468.
- Verbose builds confirm only `WHAT_Experiment` 1.6.1 resolved
  (no live WHAT, no `mrf24j_G`).
- TOC check: both examples 0 single-occurrence entries; new
  library entries (Monitor tap, Bridge window mode, Preemie reset
  request) paired list+site. Pre-existing cross-file singles in
  WHAT.cpp/WHAT_Experiment.h unchanged. No TEMP tokens.
- Nothing here is hardware-verified yet. No hardware was flashed
  for this push.

## Temporary virtual button (both C6 examples)

BOOT works as the network button after boot, but hold-at-power
enters download mode, so the abandon gesture needs a stand-in
until real hardware is wired. Serial keys (Range: single keys, no
Enter; Bridge: single-char lines + Enter, terminal only while
the PC server is stopped):

- `p` — virtual press and hold (link ritual hold, net allow)
- `r` — virtual release
- `a` — abandon: auto-plays hold-release-press into the library
  reset ritual (bounded ABANDON retries, wipe, whoami survives,
  link entries cleared); watch for "preemie restored"
- `h` — help

Remove the Virtual button sections when a real button is
connected. Library door: `WHAT_RequestPreemieReset()`.

## Bench next step (one step at a time)

Pull, copy `library/WHAT_Experiment` beside live WHAT (replace the
older experiment copy, not live WHAT), compile `WHAT_C6_Range`
with your usual **ESP32C6 Dev Module** selection (USB CDC On Boot
Enabled), expect about 392,818 / 25,700 and no live WHAT in the
library list. Then flash ONE C6 unit and report: boot squawk
version (base v26121206), `LinkTbl:` report (migrated/blank, 32
entries, used count), whoami survives, returns NetAlive without
re-join, virtual-button help line at boot. Score every observable
before calling it a pass; link/unlink/relink, the bridge unit,
and the second C6 come after.

## Open items (each with a home: this list)

- **Rolling code / replay counters: NOT implemented.** Gary,
  Dec 12, 2026: probably overkill, but the internet world will
  want it. Known remaining item; design when Gary says go.
- Net-allow forgery: token rotation on birth announcement + abort
  on invalid allow, fail closed — remembered, NOT in this build.
  Spoofed messages: held off by Gary.
- Bench witness owed: migration, unlink/relink against the
  library-held table, configurator GET/SET/REPLY against the
  32-entry header/CRC table, power-cycle persistence, two-C6 pair
  range walk (the Nano-vs-C6 range baseline question now becomes
  C6-vs-C6 plus extender/whip-antenna options, e.g.
  ESP32-C6-WROOM-1U).
- C6 preemie-reset gesture: temporary serial virtual button
  (p/r/a/h) stands in until real button hardware is connected;
  a physical gesture is still undesigned (BOOT-at-power is
  download mode). Identify stagger collides for addresses sharing a low
  nibble (address % 16 × 150 ms). Whole-table CRC failure loads
  blank — one torn SET can lose the whole table, accepted for
  now. Directed registration gates command ID, not sender.
  Any-source (0xFFFE) entries widen unauthenticated broadcast
  acceptance. Deferred-mutation queue capacity is 4; overflow
  behavior untested.
