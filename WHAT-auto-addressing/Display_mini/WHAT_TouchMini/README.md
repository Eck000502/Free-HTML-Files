# WHAT_TouchMini

> Historical Dec 26, 2026 slice-1 proof notes. The current merged app is documented in `library/WHAT/examples/WHAT_TouchMini/README.md`; this file is kept as history.

Touch-screen WHAT member for the Waveshare ESP32-C6-Touch-LCD-1.47
(JD9853 panel, AXS5106L capacitive touch). Sibling of
WHAT_DisplayMini (non-touch ST7789 board) and WHAT_DisplayRange
(range instrument) - one sketch per board, no compile-time board
switches.

## Status

Slice 1 (v26122601): hardware proof only, mock tiles, no WHAT
network code. Recovered from the Dec 21, 2026 DisplayMini slice-1
build (commit b54f6f3), which was flashed onto the non-touch board
by mistake and never scored on genuine Touch hardware.

Score: panel lights in landscape, text upright (note USB direction),
arrows wrap Page1 -> Page2 -> Settings, tile presses toggle mock
values, touch dot lands where touched (serial prints raw/mapped),
blank after 20 s, wake touch ignored, second touch works.

Next slice merges the proven DisplayMini app (tiles, follower links,
alerts, network button) onto this glass.

## Build

- Board: ESP32C6 Dev Module, USB CDC On Boot: Enabled
- Serial: 115200
- Library: GFX Library for Arduino
- Panel: JD9853, SCK 1 MOSI 2 CS 14 DC 15 RST 22 BL 23
- Touch: AXS5106L I2C 0x63, SDA 18 SCL 19 RST 20 INT 21
