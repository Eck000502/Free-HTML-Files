# WHAT_DisplayRange — range tester + declared/undeclared example

Range tester on the DisplayMini board (non-touch ESP32-C6-LCD-1.47),
built Dec 26, 2026 for the COM5 → COM9 → display relay walk. It is
also the worked example of the WHAT declaration split:

- **Page 1 "Tiles" — declared.** `DISP 1` = one page of four generic
  monitor tiles (follower endpoints AA/1..4), followable in the configurator, grey
  "No Source" until following a source, honored as monitors while following.
- **Page 2 "Range" — undeclared app page.** Normal page furniture
  (up/down arrows, same geometry, so touch never strands the user),
  but the four tiles are instrument **readouts**, not follower endpoints: RGB color, COM5 RSSI,
  COM9 RSSI, age/copies. Pressing them means nothing, so they are not
  declared and the configurator never offers them.
- **Page 3 "Settings" — undeclared.** Network button/light tile, own
  address, parent. The network button lives on the setup screen.

**Declared = a follower endpoint the configurator may link. Undeclared = app meaning.**

Information has a source and followers. Configuration has a destination. A future app may
own the whole glass in a completely app-specific way and pull in only
the network button/light and the page frame. `BOOT_PAGE` picks the
first page shown (undefined = page 1; this app boots to page 2).

## The walk test

Rig: COM5 (founder, 0000) → COM9 (child of COM5) → display (child of
COM9). Everything else off — any other member with live children
repeats too and makes third copies (the Age/Copy tile counts those as
`+n`; if it climbs, the rig is contaminated). Power the bridge off for
this walk: since Jan 1, 2027 leaves retransmit broadcasts too.

1. Power off everything except COM9. Boot the display as a preemie
   (serial `a` if it holds an old identity), press COM9's network
   button, and let COM9 accept it as its child.
2. Power COM5 back up. In the configurator, make the display's
   **RGB 1** follow COM5's **Color Light 1** once. COM5's Range app
   beacons that color every 500 ms whether anyone listens or not —
   no configurator or virtual button is needed while walking.
3. Walk. Close in, each COM5 color packet arrives **twice**: direct
   from COM5 first, then COM9's verbatim repeat (same source, same
   rolling counter, different RSSI). The app files first-copy RSSI
   under COM5, second under COM9. A **lone** copy files under COM9:
   COM9 has a live child so it repeats everything it hears — if the
   display could hear COM5 direct, COM9 between them would have
   heard it too and there would be two copies. Filing is by copy
   count and order, never by comparing RSSI values.
4. Leave COM9 where it can still see COM5, carry the display farther.
   Copies drop 2x → 1x, the COM5 tile ages and greys, the COM9 tile
   stays live, and the RGB tile keeps following COM5's color. That
   is relay proven on glass.

One honest hole: if COM9 itself misses a frame the display hears
direct, that lone direct copy files under COM9 for one cycle; the
next counter corrects it. Tile ages show it as a flicker, not a trend.

## Controls

- BOOT tap: cycle pages. BOOT hold: network button.
- Serial 115200: `a` abandon, `x` replace-ready, `n` network press,
  `h` help. A status line prints every 5 s.
- No stat reset — power cycle is reset enough, and resetting mid-walk
  would erase the evidence. Screen never blanks.

## Build

Arduino IDE: board **ESP32C6 Dev Module**, USB CDC On Boot
**Enabled**, libraries **GFX Library for Arduino** + **WHAT**
(base 26122303 or newer). The hardcoded `RANGE_SRC_ADDR` names this
test rig only — an unusual-test exception, not a convention to copy.
