# Archive — Nano era, set aside Dec 12, 2026

Summary first: Gary's decision Dec 12, 2026 evening — the Nano /
MRF24J40 hardware is put away and WHAT continues forward on the
ESP32-C6. Everything Nano-specific that was still sitting in the
live tree moved here, byte-for-byte, nothing deleted. Original
relative paths are preserved under this folder, so
`Archive/Nano-2026-12-12/rebuild/WHAT_SerialBridge/...` is exactly
what used to live at `rebuild/WHAT_SerialBridge/...`. To retrieve
anything, copy it back to its original path (or read it in place);
git history also holds every pre-move state.

Why: the current WHAT library mechanism does not fit the Nano
(32,284 flash vs 30,720 max in the experiment build) and the
feature queue still ahead — net-allow token/abort, rolling code —
will not fit either. The C6 port already runs the same protocol
on the native 802.15.4 radio with room to spare. The Nano units
proved the architecture; they are witnesses now, not the platform.

## What moved here (140 files, pure renames)

- `rebuild/WHAT_RemoteControlFullLink/` — Nano RemoteControl app
  (the bench-proven line; frozen history).
- `rebuild/WHAT_RemoteControlDiag/` — Nano diagnostic variant.
- `rebuild/WHAT_SerialBridge/` — Nano bridge firmware only (the
  `.ino` + `z_WHAT*` base copies). The PC side did NOT move: it is
  platform-neutral and stays forward at
  `rebuild/WHAT_SerialBridge/PC/` (bridge_server.py + configurator
  page). The C6 bridge speaks the identical TAP/SEND serial
  protocol, so the PC side needed no changes.
- `rebuild/WHAT_SerialBridgeCanary/` — Nano canary variant,
  including its older PC page copy (superseded by the
  configurator page kept forward).
- `rebuild/WHAT_SerialBridgeTrap/` — Nano trap diagnostic variant.
- `WHAT_RangeBeacon/` — Nano range beacon app. The C6 Range app
  is beacon + light in one, so the pair test needs no Nano.
- `library/WHAT/examples/RemoteControl/` — the live library's
  Nano example. The C6 example and the dual-platform library core
  stayed forward; the MRF24J40 driver inside both libraries stays
  dormant and architecture-guarded (no-delete rule; a C6 build
  never compiles it).
- `Hardware/Nano/` — Nano remote KiCad board project. C6 hardware
  and shared datasheets stayed in `Hardware/`.
- `Libraries/` — the Nano/Teensy-era third-party library shelf
  (Gary's modified `mrf24j_G` in the MRF24J40 library, FlexCAN,
  ILI9341_t3, XPT2046_Touchscreen, dtostrf, mcu_8bit_magic,
  Teensy shortcuts, one PNG). Nothing forward references these;
  the C6 core supplies its own equivalents.

## What stayed forward (not Nano)

- `experiment-app-registry/` — the C6 forward path:
  WHAT_Experiment library + WHAT_C6_Range + WHAT_C6_SerialBridge.
- `WHAT_C6/`, `WHAT_C6_Range/` — live-library C6 apps.
- `library/WHAT/` core + `examples/RemoteControl_C6/` —
  dual-platform library; MRF driver dormant inside it.
- `rebuild/WHAT_SerialBridge/PC/` — PC bridge server +
  configurator page (platform-neutral; works with the C6 bridge
  unchanged).
- `Hardware/` C6 board, pinouts, module datasheet, shared FET /
  level-shifter datasheets.
- `README.md`, `WHAT Webpage.pptx` — shared docs.
- The pre-existing `Archive/` contents from earlier housekeeping
  were left exactly as they were.

## Open items carried forward (homes: experiment README)

Rolling code / replay counters (Gary: probably overkill, the
internet world will want it), net-allow token + abort fail-closed,
C6 bench witness for the bridge + range pair, C6 preemie-reset
gesture. None of these needs the Nano hardware back out of its
box.
