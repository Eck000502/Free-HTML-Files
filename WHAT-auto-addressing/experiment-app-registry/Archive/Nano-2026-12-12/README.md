# Archive — Nano / MRF24J40 example, set aside Dec 12, 2026

Summary: Gary's decision Dec 12, 2026 evening — set the Nano aside,
continue WHAT forward on the ESP32-C6. The Nano range example was
moved here byte-for-byte from
`library/WHAT_Experiment/examples/WHAT_RangeBeacon/` in the same
experiment folder. Nothing was deleted; this is history and a
witness, not the forward path.

- `WHAT_RangeBeacon/WHAT_RangeBeacon.ino` — Nano/MRF range beacon +
  light, exactly as last pushed (base 26121203). It does not fit
  the Nano with the library-held-table mechanism: 32,284 flash vs
  30,720 max (1,564 over), 1,833 RAM. That overflow, plus the
  feature queue still ahead (net-allow token/abort, rolling code),
  is why the Nano was set aside rather than dieted further.
- The MRF24J40 radio driver was NOT archived: it stays in
  `library/WHAT_Experiment/src/radio/`, architecture-guarded so a
  C6 build never compiles it. Reasons: no-delete rule, and the
  mixed MRF+C6 network witness story stays true in code.
- Live WHAT (`WHAT-auto-addressing/library/`, `rebuild/`, live
  range apps) was not touched by this move and remains as it was.
- Rolling code / replay counters: not implemented anywhere yet.
  Gary's view Dec 12, 2026: probably overkill, but the internet
  world will want it. Filed as a known remaining item in the
  experiment README.
