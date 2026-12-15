# WHAT-auto-addressing

Summary: WHAT (Wireless Home Automation and Telemetry) - distributed automation where devices broadcast information and each receiver decides from its link table whether to use it.

## Where things live

- `library/WHAT/` - the active WHAT library (Apache-2.0). Examples: `WHAT_C6_Range`, `WHAT_C6_SerialBridge`. Gary's Arduino libraries folder junctions here, so a pull updates the IDE.
- `Configurator/` - WHAT Configurator PC app. Run `build_exe.bat` there; the exe lands in `Configurator/dist/WHAT_Configurator.exe`. Page: http://localhost:8420/
- `Hardware/` - KiCad board, datasheets, pinout image.
- `Archive/` - everything retired: Nano/MRF era, pre-promotion library, experiment registry, standalone sketches, old deck. History, not build source.

Bench units Dec 14, 2026: I am COM5 (0000 founder), I am COM8 (0002), bridge COM7 (0001).
