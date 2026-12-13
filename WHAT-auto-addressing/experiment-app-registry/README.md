# WHAT experiment — library holds the table, app controls size + meaning

Summary first: this is the temporary `WHAT_Experiment` library (v1.4.0,
base 26121203) Gary approved Dec 12, 2026 evening. The library polls
the hardware, buffers and classifies messages (MAC / beacon / data /
directed-config), acts on MAC itself, and holds/manages the link
table mechanism. The app controls the table size (32 entries for now
in both range examples), declares the static storage, and owns the
meaning through one match callback. Information is broadcast,
receiver-gated by explicit entries (including RGB endpoint 3); it is
never directed. Live `library/`, `rebuild/`, and the live range apps
are untouched — everything here is inside
`WHAT-auto-addressing/experiment-app-registry/`.

**Nano flash warning, plainly:** `WHAT_RangeBeacon` does NOT fit the
Nano yet: 32,284 bytes vs 30,720 max (1,564 over), globals 1,833
(215 left for locals). Shrinking the table does not fix flash (entry
count is RAM/EEPROM, not code). Priced options, Gary's pick, none
taken silently: drop the app's directed legacy PWM/DIG handlers
(−248), drop deferred callback mutations (−212, breaks a ruling),
drop the LinkTbl boot prints (−456, breaks plain reporting), drop
legacy migration (−74), or make the Nano example a leaner
beacon+light vehicle instead of full RemoteControl+range. Even
several together may not close 1,564 — the generic mechanism costs
more than the constant-folded app copy it replaces. The C6 example
fits easily (below) and can bench first.

## Layout

- `library/WHAT_Experiment/` — temporary separate library, own
  name/headers (`WHAT_Experiment.h`, `WHAT_Experiment_Command.h`,
  `WHAT_Experiment_FullLink.h`) so the IDE cannot silently pick live
  WHAT. `src/WHAT.cpp` + `src/WHAT_FullLink.cpp` + radio seam/drivers.
- `library/WHAT_Experiment/examples/WHAT_RangeBeacon/` — Nano/MRF
  range beacon + light (full RemoteControl app + range pair behavior:
  color broadcast every 250 ms, explicit RGB entry gates paint, FET
  entries, ritual lamp stand-down, WHITE_RED_PERCENT).
- `library/WHAT_Experiment/examples/WHAT_C6_Range/` — ESP32-C6 range
  light + beacon, onboard WS2812, `Serial.setTxTimeoutMs(0)` kept.
- The old RemoteControl example and `library/WHAT` from the first
  experiment push are gone, replaced by this layout.

Install/select beside live WHAT: copy `library/WHAT_Experiment` into
the Arduino libraries folder next to the live `WHAT` folder (do not
replace it). The examples `#include <WHAT_Experiment.h>` /
`<WHAT_Experiment_FullLink.h>`, so the IDE resolves this library;
live sketches including `<WHAT.h>` keep resolving live WHAT. Gary's
modified `mrf24j_G` is still required for MRF builds, never stock.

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
  `LINK_ENTRY_FLAG_TOGGLE/VALUE/INVERT/FULLLINK`. Toggle is an entry
  flag delivering target state; there is no toggle command.
- Match callback:
  `void (uint8_t entry, uint8_t output, uint16_t source, uint16_t command, uint8_t channel, uint16_t value, uint8_t flags)`.
  The decoder scans the entire table; last change wins; value is
  uint16_t (RGB565 color, percent, tmptr at 1 °C). For primary
  outputs the library also writes `gblLinkIO.outputValue[output]`.
- Validation callback:
  `bool (uint8_t output, uint16_t source, uint16_t command, uint8_t channel, uint8_t flags)`.
  Range apps accept FET outputs 0–2 with PWM/DIG channels 1–3 and
  RGB endpoint 3 with color channel 1; named commands rejected
  (mask 0). Stale rows invalid against this are cleared on load/scan,
  reported, and persisted.
- Library API: `WHAT_LinkTableCount`, `WHAT_LinkEntryAt`,
  `WHAT_LinkHas`, `WHAT_LinkAdd`, `WHAT_LinkRemove`,
  `WHAT_LinkPeerLinked`, `WHAT_LinkHasBlankEntry`,
  `WHAT_LinkFirstBlankEntry`, `WHAT_LinkClearPeer`,
  `WHAT_LinkFillFromPeer`, `Tx_SET_LINK_ENTRY_03`,
  `Tx_GET_LINK_ENTRY_03`. The app does not poke the array directly.
  Mutations requested inside the match callback are deferred until
  the scan completes (queue of 4).
- Empty table: handing over count 0 deliberately is a range
  extender (member, relay, identify, directed commands still work).
  Never handing over prints `LinkTbl: NOT handed over` and actuates
  nothing. Preemie: no app/data send or receive until member; MAC
  join traffic excepted. Abandon purges entries network-wide
  (FORGET); loss/replacement does not purge — the network may answer
  a replaced address and the replacement's own links are redone
  manually. Outputs sit at their default boot state until the first
  update.

## Checksum / header / EEPROM

Whole-table CRC16 (poly 0x1021, init 0xFFFF) in a fixed 8-byte header
at the BEGINNING of the block at EEPROM `0x101` (past whoami at
`0xE6`–`0x100`; 8 + 32×7 = 232 bytes, ends 0x1E9 — fits Nano 1024
and C6 512 emulation): magic `'L','3'`, version 3, stored count,
capacity, reserved 0, CRC low, CRC high. CRC covers version, stored
count, capacity, reserved, then the stored entry bytes. Store writes
entries first, header next, CRC bytes LAST as the commit point, so a
torn write fails CRC at boot and loads blank with a plain print
instead of half a table. Size changes report plainly
(`LinkTbl: size changed stored=N app=32 truncated/grown`), loading
min(stored, app). Migration: a legacy 16-entry table (`'L','2'` at
`0x74`) is read and rewritten in the new format on first experiment
boot; identity and whoami survive untouched. Do not redefine
`APP_LINK_EEPROM_LOCATION` in an app — the library translation unit
cannot see sketch defines; the location is fixed at `0x101`.

Compile guards (in the header, when the app defines
`APP_LINK_ENTRIES` before including it): above 32 is an `#error`
(raise deliberately); EEPROM overflow is an `#error`; on AVR above
16 entries a `#pragma message` notes 8 B RAM + 7 B EEPROM per entry
and tight Nano stack. Proven in a /tmp copy: 33 entries and an
overflowing location both fail with the intended `#error`, and the
>16 note appears in the shipped 32-entry Nano compile.

## Compile sizes (same toolchain as baselines)

- RangeBeacon, Nano (`arduino:avr:nano`), WHAT_Experiment 1.4.0 +
  mrf24j_G only: **32,284 flash / 1,833 RAM — 1,564 OVER** the
  30,720 max, 215 B left for locals. Baselines: live 30,534/1,786;
  Reading-A 16-entry 30,486/1,696; Reading-A 32-entry pre-checksum
  30,494/1,824. Delta vs live: +1,750/+47. The mechanism (generic
  scan, header CRC, migration, deferred mutations, validation,
  classification, plain boot reporting) costs more code than the
  constant-folded app-owned copy; monitors were already off as
  shipped, and APP_MONITOR off measured no change.
- WHAT_C6_Range, MakerGO ESP32-C6 SuperMini `CDCOnBoot=cdc`:
  **390,612 flash / 25,324 RAM** (29% / 7%). Baselines: live
  387,552/25,140; Reading-A 387,910/25,164. Delta vs live:
  +3,060/+184.
- Host-side model test (Python, simulating EEPROM bytes) passed:
  CRC round-trip, torn entry byte and torn CRC both load blank,
  truncation, growth, legacy shape, stale-row detection. It proves
  the header/CRC arithmetic, not Arduino EEPROM or hardware.

## Open items

- Net-allow forgery: token rotation on birth announcement + abort on
  invalid allow, fail closed — remembered, NOT in this build.
  Spoofed messages: held off by Gary.
- Bench witness owed: migration, mixed experiment/live operation,
  unlink/relink against the library-held table, configurator
  GET/SET/REPLY against the 32-entry header/CRC table, power-cycle
  persistence. Nothing here is hardware-verified yet.
- Nano flash overflow (above) needs Gary's pick before the Nano half
  of the pair can flash.
- C6 preemie-reset gesture still open (BOOT-at-power is download
  mode). Identify stagger collides for addresses sharing a low
  nibble (address % 16 × 150 ms). Whole-table CRC failure loads
  blank — one torn SET can lose the whole table, accepted for now.
  Directed registration gates command ID, not sender. Any-source
  (0xFFFE) entries widen unauthenticated broadcast acceptance.
