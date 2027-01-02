# WHAT_TouchMini (library example)

Touch-screen WHAT member for the Waveshare ESP32-C6-Touch-LCD-1.47
(JD9853 panel, AXS5106L capacitive touch). Two pages of four monitor
tiles plus a Settings page: each tile is a virtual button and a
virtual light following a chosen broadcast source through a
link-table entry made in the WHAT configurator. Information has
a source and followers. Configuration has a destination. Sibling of WHAT_DisplayMini (non-touch
ST7789 board) - one sketch per board, no compile-time board
switches.

Snapshot packaged Jan 2, 2027: app version 27010201
(`WHAT_TOUCHMINI_VERSION`), against WHAT library 2.0.29
(`WHAT_SOFTWARE_VERSION` 27010202).

## Canonical source - read this before editing

This example is a byte-identical mirror, not a fork. The canonical
app source is:

    WHAT-auto-addressing/Display_mini/WHAT_TouchMini/WHAT_TouchMini.ino

Edit there, bump `WHAT_TOUCHMINI_VERSION` there, then copy the file
over this example unchanged in the same push. Never edit the
example copy alone - that is how the two drift apart. If the two
files ever differ, the Display_mini copy wins and this one is
stale; re-copy it. (The README beside the canonical copy describes
the Dec 26 slice-1 hardware proof and is historical; this README
describes the current merged app.)

## Hardware / wiring

No external wiring: panel and touch are on the board. The sketch
drives them on these ESP32-C6 pins (all defined at the top of the
sketch, `// TOC Pin assignments`):

| Signal | GPIO | Notes |
|---|---|---|
| LCD SCK | 1 | JD9853 SPI clock |
| LCD MOSI | 2 | JD9853 SPI data |
| LCD CS | 14 | |
| LCD DC | 15 | |
| LCD RST | 22 | |
| LCD BL | 23 | backlight |
| SD CS | 4 | TF slot shares the SPI bus; held deselected |
| Touch SDA | 18 | AXS5106L I2C, address 0x63 |
| Touch SCL | 19 | 100 kHz |
| Touch RST | 20 | vendor reset timing in setup() |
| Touch INT | 21 | falling-edge interrupt |
| BOOT button | 9 | pressed = low; bench convenience only |

Panel is 320x172 landscape. The JD9853 needs Waveshare's vendor
register load (`lcd_reg_init()`) after `gfx->begin()`; the ST7789
driver class alone does not light this glass correctly.

## Libraries

- WHAT (this library) - sketch defines `WHAT_RADIO_ESP32C6`
  before `#include <WHAT.h>`; also includes `<WHAT_Command.h>`.
- GFX Library for Arduino (Arduino_GFX) - 1.6.9 is the version
  this snapshot was compile-checked against.
- Built into the ESP32 Arduino core: Wire, Preferences, SPI
  (via Arduino_GFX).

## Compile

Arduino IDE:

- Board: **ESP32C6 Dev Module**
- USB CDC On Boot: **Enabled** (do not switch this off)
- Serial Monitor: 115200 baud

or with arduino-cli:

    arduino-cli compile --fqbn esp32:esp32:esp32c6:CDCOnBoot=cdc WHAT_TouchMini

with this library and GFX Library for Arduino in the sketchbook
libraries folder. This snapshot compile-checked clean that way
(Jan 2, 2027, esp32 core 3.3.12): 489,818 bytes flash (37%),
37,156 bytes RAM (11%). A clean boot prints
`WHAT_TouchMini v27010201 ready (rotate 0, blank 3 min)` on serial
(version and values follow the stored settings).

## Clean defaults (fresh / erased NVS)

No tile follows a source and nothing is assumed on first boot:

- All 8 tiles read **No Source** until a follower entry is made
  in the configurator; tile endpoints are CMD_VIRT_DISP_04 (AA) index 1..8.
- WHOAMI name `WHAT TouchMini`; declares AI 8 (the tiles' virtual
  channels 1..8) and DISP 2 (the two 4-tile pages), all named
  commands, no RGB (this board has no aura).
- Link table: 32 entries, library-managed, app-sized.
- Blank timeout 3 min (Settings tile cycles
  30 s / 1 m / 3 m / 5 m / 10 m / Never), rotation 0 degrees;
  both persist in NVS (`what-touch`).
- Per tile: mode Digital toggle, step 10%, value format Auto,
  custom name / unit / line-2 empty (WHOAMI or No Source shows),
  alert thresholds none (-1); these persist in NVS
  (`what-alerts`) once set through the configurator's defined
  settings.
- Boots to the Settings page until network state is known, then
  Monitor 1 if alive, Settings if preemie / replacement / Amber /
  Silver.

## Use

- Arrows page Monitor 1 -> Monitor 2 -> Settings and wrap.
- Tap a tile that follows a source to press it: it broadcasts the opposite of the
  value it currently shows. Analog +/- tiles step by their step
  percent instead (configurator-set per tile).
- Analog pair recipe: a follower endpoint must follow BOTH stepping
  tiles' virtual-analog source channels, and each tile's feedback
  must follow the follower's actual-state reply source - otherwise Analog- believes
  0% and clamps.
- Settings: Network tile lift under 5 s = network (join) press,
  hold 5 s = service page; Set Alerts, Blank Timeout, and Rotate
  Display (flips panel and touch together, persisted).
- A blanked screen ignores the wake touch; the next touch works.
  Network trouble (Amber/Silver) and active alerts hold or wake
  the display.
