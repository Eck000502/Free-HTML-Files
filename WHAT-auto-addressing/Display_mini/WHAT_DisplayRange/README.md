# WHAT_DisplayRange — DisplayMini range tester

Gary's request, Dec 26, 2026: a range tester app in the
`Display_mini` folder — 4 tiles, RSSI value shown, one tile acting
like an RGB that changes color from a bridge virtual button he
configures himself.

Targets the **non-touch** Waveshare ESP32-C6-LCD-1.47 Gary has now
(ST7789, MOSI 6 / SCK 7 / CS 14 / DC 15 / RST 21 / BL 22, aura
NeoPixel GPIO 8, BOOT GPIO 9). The Touch-LCD-1.47 is a different
panel with different pins; porting is a later step.

## The four tiles (one page, never blanks)

- **Tile 1 — RGB Tile.** Bind in the configurator as **RGB 1**
  (endpoint 3; the aura LED mirrors it) or **Tile 1.1**
  (endpoint 4) to a color stream, e.g. a bridge virtual button's
  Color Light 1. Unbound shows grey "Not Bound". Bound and fresh,
  the tile paints the heard color. Silent 25 s, it greys and keeps
  the last color as a corner chip with a silent-seconds count.
- **Tile 2 — RSSI dBm.** Last heard frame, big number, source
  address, parent RSSI (`par`), strength bar. RSSI comes from the
  library monitor tap (`WHAT_TapFrame.rssi`); the C6 driver stores
  `rssi = dBm + 128`, so the tile shows real dBm. Diagnostic only,
  never a parent-choice input.
- **Tile 3 — Age / Count.** Seconds since the last heard frame
  (amber past 10 s, red past 25 s), total frame count, and
  weakest..strongest dBm since reset.
- **Tile 4 — Network.** State word in lamp color (Alive, Preemie,
  Seen, Joining, SILVER, AMBER), own address, parent address.

Declared abilities are honest: **RGB 1 + DISP 1** (DISP = 4-tile
pages, so endpoints 4–7). Tiles 2–4 are also bindable monitors —
a bound stream shows as a small sub-line under the range readout —
so the configurator offers nothing phantom.

## Controls

- **BOOT short press:** reset range stats (count, min/max).
- **BOOT hold:** network button (join allow / link ritual hold).
- **Serial (115200):** `a` abandon, `x` replace-ready, `n` network
  press, `r` reset stats, `h` help. A status line prints every 5 s
  for a tethered log.
- **No blanking.** A range tester that blanks is useless; the
  backlight stays on. (DisplayMini's 3-minute blank does not apply
  here.)

## Configure the bridge button → RGB tile

1. Flash, join the network (press a member's button to allow, as
   usual). Census should show **WHAT Display Range**, RGB 1,
   DISP 1.
2. In the configurator, open the device, open **RGB 1**, Changes
   ON, Add Link: pick the bridge virtual button's **Color
   Light 1** stream, Follow Color.
3. Toggle the virtual button: Tile 1 and the aura should change
   color together, within the button's broadcast cadence.

## Walk test — what to score

1. Tiles paint upright; Tile 4 shows Alive + address + parent.
2. RSSI number moves as you walk; source address names the
   strongest last-heard unit; age resets toward 0 while traffic
   flows.
3. Bridge button color change reaches Tile 1 + aura; unbind shows
   grey "Not Bound" live, rebind restores it.
4. At the range edge: age counts up, Tile 3 amber then red, RSSI
   tile greys after 25 s silence, Tile 4 shows SILVER after the
   parent-lost timeout. Walking back in: age resets, state returns
   to Alive without a press.
5. BOOT short press zeroes count and min/max.

## Build

Arduino IDE: board **ESP32C6 Dev Module**, USB CDC On Boot
**Enabled**, serial 115200. Libraries: GFX Library for Arduino +
WHAT (base 26122303 or later; no library change was needed —
RSSI already rides the tap frame).

Version: `WHAT_DISPLAYRANGE_VERSION 26122601`.
