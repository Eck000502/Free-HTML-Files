# WHAT experiment: app-owned registry and link table (Dec 12, 2026)

## Summary

Gary's split, tried in a whole different folder: the library is
"hey, I received a message" plus the registry for the important
connection (MAC/infrastructure) messages; everything from preemie to
full network member stays in the library. The app owns its own
registry/table for its data messages, the link entries and what they
mean, and the dispatch functions. Information stays broadcast;
nothing commands another device — a receiver acts on what it hears,
gated by its own explicit entries.

Measured answer to "does it save space": for the same app
(RemoteControl, 16 entries) the split itself costs a little
(+142 bytes flash / +42 bytes RAM for the seam), but the experiment
as built is still slightly smaller than the live library
(-32 / -90) because the app table drops a RAM template copy the
live library pays. For WHAT by itself (base + mostly-empty app) it
saves a lot: **-2,996 bytes flash / -317 bytes RAM**, because an app
with no link meaning carries no table, no dispatch, and no
SET/GET/REPLY service at all. Details below.

This folder mirrors the live layout so the diff is easy to see:
`library/WHAT/` here vs `WHAT-auto-addressing/library/WHAT/` live.
Six files differ (WHAT.h, WHAT.cpp, WHAT_FullLink.h,
WHAT_FullLink.cpp, library.properties, examples/RemoteControl);
the radio drivers and WHAT_Command.h are byte-identical to live.
The live library/ and rebuild/ lines are untouched.

## What moved where

**Stays in the library**

- Radio layer (MRF24J + ESP32-C6 drivers, unchanged).
- MAC/connection registry: founding, joining, add-a-child,
  heartbeat, proofs, abandon, replacement, net allow/abort,
  identity (whoami/abilities transport; panel declared by the app).
- Linking-ritual infrastructure (WHAT_FullLink): joined gate,
  button hold, lamps, request/accept/remove, cancel, timeout.
- First-pass review of every incoming message by type (below).
- The IO value mailbox (gblLinkIO) and the reserved EEPROM block
  address, so existing tables and the whoami block keep their
  places. Tx_FORGET_ADDRESS_03 also stays: the forget notice is a
  MAC-side announcement; what receivers do with it is their app
  table's business.

**Moved to the app** (RemoteControl example, `App_Link*` section)

- The link entry table storage (`gblAppLink`), its EEPROM
  load/store, and the reset-on-preemie-reset blanking.
- Dispatch matching (`App_LinkDispatch`, called from the app loop
  right after Loop_WHAT), the value staging handlers
  (CMD_PWM01_04 / CMD_DIG01_04), and the directed-command legacy
  flags the app renders from.
- SET/GET/REPLY_LINK_ENTRY_03 service, including the paced reply
  dump and the reply-catching slot (now a seat in the app registry).
  **It works as before — same wire format, same semantics.**
- Rx_FORGET_ADDRESS_03, plus an app forget routine the library
  calls when this device confirms a child's abandon, so the parent
  still clears its own entries naming the departed child before
  broadcasting the forget notice.
- The ritual's table questions ("does any entry name this peer",
  "is a blank entry available") and the legacy fill/clear helpers
  (App_LinkFillFromPeer / App_LinkClearPeer / App_LinkPeerLinked).
  The library ritual asks through registered app routines and never
  invents entries; with no routines registered, no link can start.

## MAC vs data: the type field up top

No wire change. Classification is by message ID, decided before any
table search: the F0 page is infrastructure (MAC), one-byte IDs are
data, and the link-entry service IDs (SET/GET/REPLY_LINK_ENTRY_03,
FORGET_ADDRESS_03) classify as data because the table they serve is
the app's. Every registry entry — library MAC registry and app
registry alike — carries its type as its first field. A MAC message
scans only the library registry; a data message pops out to the app
registry untouched. Neither scan walks the other table.

Registry seats: library MAC registry 24 + RemoteControl app
registry 8 (6 used, 2 spare) = the same 32 total the live library
reserves in one shared registry. An app with no data meaning hands
over no registry and pays for no app seats.

## App-defined table size

`APP_LINK_ENTRIES` at the top of RemoteControl.ino sizes the table;
default 16 (the live count) for the size comparison. The app builds
its table however big or small the room left allows — tiny on a
Nano, huge on a C6. EEPROM persistence, index bounds, and
SET/GET/REPLY handling all follow the define. Limits that remain,
enforced at compile time:

- **Wire:** entry# is one byte and 0xFF means all/end-of-list, so
  at most **255 entries** are addressable.
- **EEPROM legacy block:** the reserved block at 0x74 holds 16
  entries before the whoami block. More than 16 must define
  `APP_LINK_EEPROM_LOCATION` past whoami (0x101) — the build
  errors otherwise instead of silently overwriting the name.
  From 0x101: Nano EEPROM (1024 B) fits **109 entries**; ESP32-C6
  EEPROM emulation as the library sizes it today (512 B) fits
  **36 entries** unless that sizing grows.
- **RAM:** per entry **8 bytes RAM** (output, source, command,
  channel, flags, lastValue — the live entry is 8-byte RAM /
  7-byte EEPROM, no stored value byte; lastValue is RAM-only) and
  **7 bytes EEPROM**. The app entry struct deliberately has no
  default member initializers: with them, this build paid a second
  RAM template copy of the table (16 bytes/entry measured);
  App_LinkLoadEEPROM initializes every entry before first use.

Verified by compiling variants of the same app: 4 entries =
29,706 flash / 1,574 RAM (exactly 96 RAM less than 16 entries:
12 x 8), 32 entries with relocation = 29,746 / 1,798 (exactly
128 RAM more: 16 x 8), and 32 entries without relocation fails
with the #error above.

## Measurements (Nano, arduino-cli, arduino:avr:nano, same options)

RemoteControl example, 16 entries both ways:

| Build | Flash | RAM (globals) |
|---|---|---|
| Live library 1.2.14 (base 26121101) | 29,768 | 1,760 |
| Experiment (base 26121201) | 29,736 | 1,670 |
| Delta | **-32** | **-90** |

Honest split of that delta: the seam itself (type field on every
registry entry, app-registry/reset/forget/query pointers, two-table
scan) costs **+142 flash / +42 RAM** — measured by also building
the live library with only the entry-initializer template removed
(29,594 / 1,628). The experiment's net saving comes from the app
table not paying that template copy, a trick the live library
could also take. So: same app, the split is roughly space-neutral
and buys flexibility; it is not a size win by itself.

WHAT by itself — base/library with a mostly-empty app (Serial
115200, WHAT_begin, Loop_WHAT, network button held LOW; no data
registry, no link meaning, nothing rendered). Identical sketch
both ways:

| Build | Flash | RAM (globals) |
|---|---|---|
| Live library | 26,718 | 1,614 |
| Experiment | 23,722 | 1,297 |
| Delta | **-2,996** | **-317** |

What each side links in, verified from the ELF symbol tables:
live base-only still carries the 16-entry table (gblLink 161 B),
staging/dispatch, SET/GET/REPLY handlers, EEPROM link store, and
the 32-seat shared registry (130 B). Experiment base-only carries
none of that — no table, no dispatch, no SET/GET/REPLY, gblLinkIO
also dropped by the linker — only the 24-seat MAC registry
(122 B), the ritual state (WHAT.cpp calls WHAT_LinkCheck), and the
seam pointers. That is the honest comparison Gary asked for: the
saving is exactly the app meaning an empty app no longer pays for.

Room-left math for Gary: base-only experiment leaves 30,720 -
23,722 = 6,998 bytes flash and 2,048 - 1,297 = 751 bytes RAM on a
Nano before the app spends anything; each link entry then costs
8 RAM / 7 EEPROM, each app registry seat 5 RAM.

Note: these baselines were measured here on the live code as
pushed (base 26121101, app 26121102). They differ from the
28,540 / 1,695 figure remembered from earlier — same toolchain and
options both ways is what the deltas rest on.

## Compatibility

Wire formats and the EEPROM entry layout are unchanged, and the
table block stays at 0x74 with the same magic, so an experiment
unit and a live-library unit should share one network, keep their
identities and tables across the flash, and answer each other's
SET/GET/REPLY and linking ritual. "Should" — that mixed bench run
is the test below; nothing here is bench-verified yet.

## Bench step (one step)

Pull, then compile the experiment RemoteControl against the
experiment library and flash **one** unit (unit1), leaving the
other on the live library:

```
arduino-cli compile --fqbn arduino:avr:nano \
  --libraries <repo>/WHAT-auto-addressing/experiment-app-registry/library \
  <repo>/WHAT-auto-addressing/experiment-app-registry/library/WHAT/examples/RemoteControl
```

(Or copy experiment `library/WHAT` over the Arduino libraries WHAT
folder — back the live one up first — and use the IDE as usual.)
Expected: 29,736 flash / 1,670 RAM. The observable that proves it:
unit1 comes back NetAlive with its identity and table intact, its
FETs still follow the peer's inputs through its app-owned entries,
and an unlink/relink cycle still writes/removes the pattern —
mixed experiment/live, no re-join, no table loss.

## Open questions this creates

- Mixed experiment/live bench witness (above), including a
  configurator SET/GET/REPLY round-trip against an experiment unit.
- Whether the feel differs enough to adopt: app authors now write
  a registry table and call App_LinkDispatch/App_LinkDumpCheck in
  their loop; cheapest-node apps that want configurator-written
  entries must include the app link section (it is copyable, but
  it is no longer automatic).
- EEPROM ownership: the library still reserves the legacy block
  and whoami placement; a >16-entry app relocates its table, and
  switching back to a live build would read the legacy block, not
  the relocated one.
- Registry seat counts (24 MAC / app-defined) are experiment
  sizing, not a ruling.
