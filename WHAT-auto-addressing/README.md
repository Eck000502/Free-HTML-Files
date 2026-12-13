# WHAT-auto-addressing

**Forward platform: ESP32-C6** (Gary, Dec 12, 2026 evening). The
Nano/MRF24J40 hardware is put away; all Nano-specific material
moved byte-for-byte to `Archive/Nano-2026-12-12/` (index README
there, original paths preserved). Nothing was deleted.

Forward tree:
- `experiment-app-registry/` — WHAT_Experiment library (v1.6.0)
  plus WHAT_C6_Range and WHAT_C6_SerialBridge examples. Start
  with its README.
- `WHAT_C6/`, `WHAT_C6_Range/` — live-library C6 apps.
- `library/WHAT/` — dual-platform library core + RemoteControl_C6
  example (MRF driver dormant inside, architecture-guarded).
- `rebuild/WHAT_SerialBridge/PC/` — PC bridge server +
  configurator page; works with the C6 bridge unchanged
  (TAP/SEND serial protocol v1).
- `Hardware/` — C6 board/pinouts/datasheets + shared parts.
- `Archive/` — history, including the Nano era above.

Board selection (Gary): **ESP32C6 Dev Module**, USB CDC On Boot
Enabled, 115200 baud. Temporary serial virtual network button
(p/r/a/h) is in both C6 examples until real button hardware is
connected — BOOT-at-power is download mode, so the abandon
gesture needs the stand-in.
