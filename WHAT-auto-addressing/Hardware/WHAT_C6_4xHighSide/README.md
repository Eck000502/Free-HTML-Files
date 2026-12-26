# WHAT C6 4x High-Side (up to 30V)
4 high-side P-FET outputs: source = VIN_PROT, drain = switched + to load, load- = GND.
Gate pulled up to VIN_PROT through 10k (fail-safe OFF at boot/reset); BSS138 pulls the
gate down through 1k when the 74AHCT245 output (5V logic from IO18-21) goes high.
SS34 flyback from GND to each output for inductive loads.
Power section identical to the low-side board.
No onboard input fuse by design - the supply feeding the board is fused (Gary, Dec 26, 2026).
TBD: P-FET choice (IRF9540N drawn as placeholder, any TO-220 P-channel; check
Rds(on) at Vgs = -VIN for low VIN use, and gate Vgs(max) at 30V - a gate clamp
zener may be wanted if VIN really goes to 30V).

## Analog input network (Gary, Dec 26, 2026)
4 channels, AIn0-AIn3 to C6 analog pins IO2/IO3/IO4/IO5. Per channel:
AInXs terminal -> Ri 1k series -> node; node -> Rs (3.3k ch0/1, 1k ch2/3) ->
AInX pin; node -> Rd 1k pull-down through jumper B1 (ch0/1) / B2 (ch2/3) to
GND; node -> Ru 200k pull-up to 3V3. Resistors can provide pull-up, pull-down,
series current limiting, and input voltage division - change values to suit
analog, digital, or switch inputs.
LM61 tmptr on IO0, placed at the **edge of the board**, away from heat sources.
VSENSE on IO1.

## Shared family section (all three boards)
- **J_C6 socket**: ESP32-C6 Super Mini plugs in (two pin rows). Underside mounting OK;
  standoffs may rise above the C6 for upside-down enclosure mounting. Antenna
  orientation risk accepted by Gary (Dec 26, 2026) - no hardware test yet.
- Board receives power and provides **+5V to the C6 socket**; 3V3 comes from the C6 board.
- GPIO map: OUT1-4 = IO18/19/20/21, AIn0-3 = IO2/IO3/IO4/IO5 (analog network below),
  LM61 tmptr = IO0 (board edge), VSENSE = IO1, NeoPixel chain data = IO14, network button = IO23.
  IO8 (onboard pixel) and IO9 (BOOT) stay on the C6 board, not in the socket.
- Wired schematic style: real wires for local clusters, labels only for rails/long runs.
  Generator self-checks connectivity before writing the .kicad_sch.
- Build rules: 1206 passives, SOIC where applicable, TO-220 power devices.

## Assumptions / TBD - Gary to confirm
1. **Super Mini socket pinout is ASSUMED** (5V,GND,3V3,IO0-7 / IO10,11,14,15,18-23,EN).
   Verify against the ACEIRMC board silkscreen before any PCB layout.
2. **Connectors TBD**: Gary's modular buildable unpluggable connectors (part numbers
   at home). Terminal blocks drawn are placeholders.
3. No PCB yet - schematic only. Nothing ordered.

## DIY / open
Shared free for the DIY space (Gary, Dec 26, 2026). Work in progress - schematic only, **not yet fab-verified**. Verify socket pinout, connectors, and values before building.
