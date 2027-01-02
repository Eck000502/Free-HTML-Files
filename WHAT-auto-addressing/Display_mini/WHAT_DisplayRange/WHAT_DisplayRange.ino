#define WHAT_DISPLAYRANGE_VERSION 27010201   // Jan 2, 2027 (Gary): source/follower vocabulary (No Source glass label); behavior unchanged. Prior Jan 1, 2027 (Gary): abandon sequencer is the library helper now (WHAT_StartAbandonGesture/WHAT_AbandonGestureCheck); gblVirtualButtonDown library-owned. Prior 26123101   // Dec 31, 2026: comment audit only. Prior 26122803   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Pin assignments
// TOC Declaration
// TOC Range state
// TOC Draw pages
// TOC WHAT member
// TOC Tap copy watch
// TOC Virtual button
// TOC Setup
// TOC Loop
// ***************************

// WHAT_DisplayRange Dec 26, 2026: RANGE TESTER on the DisplayMini
// board, and an EXAMPLE of the declared/undeclared split (Gary's
// design, Dec 26, 2026):
//   Page 1 "Tiles"    - DECLARED. DISP 1 = one page of four
//     generic monitor tiles, follower endpoints AA/1..4, followable in the
//     configurator, grey "No Source" until following a source, honored as
//     monitors while following. This is the WHAT-convention page.
//   Page 2 "Range"    - UNDECLARED app page. Normal page
//     furniture (up/down arrows, same geometry, so touch never
//     strands the user) but the four tiles are instrument
//     readouts, not controls or follower endpoints: RGB color, COM5 RSSI, COM9 RSSI,
//     age/copies. Pressing them means nothing, so they are not
//     declared and the configurator never offers them.
//   Page 3 "Settings" - network button/light tile, own address,
//     parent. The network button lives on the setup screen.
// Declared = a follower endpoint the configurator may link. Undeclared = app meaning. A future app may
// own the whole glass in a completely app-specific way and pull
// in only the network button/light and the page frame; this app
// is the worked example of that boundary.
//
// THE WALK TEST this instrument scores (Gary, Dec 26, 2026):
// COM9 is a child of founder COM5 (0000). The display joins as a
// child of COM9 (power everything else off, boot display as
// preemie, press COM9's network button to accept it). Display
// RGB 1 follows COM5's RGB / Virtual RGB source (set once in the configurator) - COM5's Range app beacons that color every 500 ms whether
// anyone listens or not, so no configurator or virtual button
// is needed while walking. Clean rig: COM5 + COM9 + display
// only. NOTE Jan 1, 2027: leaves retransmit broadcast now, so a
// bridge leaf left on WOULD repeat too and make third copies,
// muddying the proof - power it off for this walk test. Any
// other member would repeat too, children or not.
// Close in, each COM5 color packet arrives TWICE at the display:
// direct from COM5 first, then COM9's verbatim repeat (same
// source 0000, same rolling counter, different RSSI - RSSI is
// measured at this antenna per frame, for whoever physically
// transmitted that copy). Far out, past COM5 direct range, only
// COM9's repeat arrives. Filing rule (Gary, Dec 26, 2026 - copy
// count and order, NEVER an RSSI comparison; RSSI is the
// measurement, not identification):
//   two copies of a counter -> first files under COM5,
//                              second under COM9.
//   one copy only           -> files under COM9. COM9 has a live
//     child so it repeats everything it hears; if the display
//     could hear COM5 direct, COM9 between them would have
//     heard it too and there would be two copies.
// A grey COM5 tile beside a live COM9 tile, color still
// following, is relay proven on glass. One honest hole: if COM9
// itself misses a frame the display hears direct, that lone
// direct copy files under COM9 for one cycle; the next counter
// corrects it. Ages on the tiles show it as a flicker.
// RSSI reaches the app through the monitor tap (WHAT_SetTapEnabled,
// WHAT_TapFrame.rssi) - no library change needed. RSSI is
// diagnostic only, never a parent-choice input (Gary's ruling).
// Information has a source and followers. Configuration has a destination; this follower gates on its own
// link table.
// BOOT: short press cycles pages; hold = network button (join
// allow / link ritual hold). No stat reset - power cycle is
// reset enough, and resetting mid-walk would erase the evidence.
// Serial a=abandon x=replace-ready n=network press h=help, same
// as DisplayMini. Backlight never blanks (full redraw still black-fills, unlike
// Dec 31 Touch/Display no-blank repaint): a range tester that
// goes dark is useless. No tile Name/Line2/Value/Unit defined
// settings or analog-tile behavior here - AA/1..4 are monitors.
// Monitor formatting is limited: PWM/TRIAC/AI as %, TMPTR degF,
// everything else ON/OFF (FET/LED percent duty not shown as %). Touch boards are a different panel/pins - this
// app targets the NON-touch board; arrows are drawn now so the
// page frame is touch-ready when that panel gets its own build.
//
// BUILD SETTINGS (Arduino IDE):
//   Board: "ESP32C6 Dev Module", USB CDC On Boot: Enabled
//   Serial Monitor: 115200 baud
//   Library: "GFX Library for Arduino" (Library Manager) + WHAT

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#define WHAT_RADIO_ESP32C6
#include <WHAT.h>
#include <WHAT_Command.h>

// TOC Pin assignments
// Non-touch ESP32-C6-LCD-1.47 (same as WHAT_DisplayMini, proven):
#define LCD_MOSI 6
#define LCD_SCK  7
#define LCD_CS   14
#define LCD_DC   15
#define LCD_RST  21
#define LCD_BL   22
#define SD_CS    4    // TF slot shares SPI; keep deselected
#define RGB_LED  8    // WS2812 aura
#define BOOT_BTN 9    // pressed = low

#define BL_DUTY 128   // backlight PWM ~50% (Waveshare heat caution)

Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI, -1 /*MISO*/);
Arduino_GFX *gfx = new Arduino_ST7789(bus, LCD_RST, 0 /*rotation set later*/,
                                      false /*IPS*/, 172, 320,
                                      34, 0, 34, 0);

// TOC Declaration
// WHAT this app declares, and what it deliberately does not:
//   RGB 1   - endpoint CMD_PHYS_RGB_05 index 1 (75/1), the aura.
//             Make RGB 1 follow COM5 Color Light 1.
//   DISP 1  - page 1, four generic tiles, endpoints AA/1..4.
//   Page 2 (Range instrument) and page 3 (Settings) declare
//   NOTHING. Their tiles are app readouts; no link entry may
//   name them, and the validator below refuses any endpoint
//   outside RGB 1 + the four declared tiles.
// BOOT_PAGE: the app decides which page shows first. Undefined
// means page 1. This app boots to the instrument.
#define BOOT_PAGE 2
#ifndef BOOT_PAGE
#define BOOT_PAGE 1
#endif
#define PAGE_COUNT 3
const char *pageNames[PAGE_COUNT] = {"Tiles", "Range", "Settings"};
int page = BOOT_PAGE - 1;   // 0-based inside; pages are 1-based on glass

// Hardcoded test-rig addresses - the unusual-test exception
// (Gary, Dec 26, 2026). These name THIS rig, not a WHAT
// convention; no other app should copy addresses into code.
// Only the source is needed: copies are filed by count/order.
#define RANGE_SRC_ADDR 0x0000   // COM5, the founder beaconing color
#define COPY_WINDOW_MS 100      // repeat lands 0-8 ms after direct;
                                // 100 ms is plenty inside the 500 ms
                                // color period

// Layout (landscape 320x172): 2x2 tiles + arrow column on the
// right, same geometry as DisplayMini. Show_ paints and btn_
// hit-tests these same coordinates (Gary's Teensy convention).
#define ARROW_X 254
#define TILE_W  123
#define TILE_H  82
void tileGeometry(int idx, int *x, int *y) {
  *x = 2 + (idx % 2) * (TILE_W + 4);
  *y = 2 + (idx / 2) * (TILE_H + 4);
}
// btn_hitTest: edge primitive for the future touch panel - given
// a touch point on the displayed page, return the tile slot, the
// arrow hit (4=up, 5=down), or -1. Instrument tiles are readouts,
// so a tile hit on page 2 does nothing; the arrows always work.
int btn_hitTest(int tx, int ty) {
  for (int i = 0; i < 4; i++) {
    int x, y; tileGeometry(i, &x, &y);
    if (tx >= x && tx < x + TILE_W && ty >= y && ty < y + TILE_H) return i;
  }
  if (tx >= ARROW_X && tx < ARROW_X + 64) {
    if (ty >= 2 && ty < 2 + TILE_H) return 4;
    if (ty >= 88 && ty < 88 + TILE_H) return 5;
  }
  return -1;
}

// TOC Range state
// Endpoints (Gary, Dec 28, 2026 endpoint-command ruling): identity is
// endpoint-command + endpoint-index 1-254. RGB aura = CMD_PHYS_RGB_05
// index 1 (75/1); tiles = CMD_VIRT_DISP_04 (AA) index 1..4. This app
// declares no primary bank.
#define APP_LINK_ENTRIES 32
static WHAT_LinkEntry appLinkTable[APP_LINK_ENTRIES];

// Page 1 generic monitor tiles (declared DISP 1).
struct MonitorTile {
  bool following;
  char name[12];          // source address label, or "No Source"
  char sub[8];            // channel label
  char value[16];
  unsigned long lastHeardMs;   // 0 = never; grey after 25 s
};
MonitorTile tiles[4] = {
  {false, "No Source", "", "--", 0},
  {false, "No Source", "", "--", 0},
  {false, "No Source", "", "--", 0},
  {false, "No Source", "", "--", 0},
};

// Page 2 RGB follower readout (page undeclared; paints what declared RGB 1 follows).
bool rgbFollowing = false;             // an entry names RGB 1 (75/1)
uint16_t rgbColor565 = 0;          // last color heard
bool rgbHaveColor = false;
unsigned long rgbLastHeardMs = 0;  // 0 = never
uint16_t rgbSource = 0xFFFF;

// Copy filing: one pending color frame waiting out its window.
struct HopStats {
  uint8_t rssiByte;          // last filed copy (dBm + 128)
  unsigned long lastFiledMs; // 0 = never filed
  uint32_t filedCount;
};
HopStats hopCom5 = {0, 0, 0};   // direct copies
HopStats hopCom9 = {0, 0, 0};   // repeat copies (incl. lone copies)
bool pendingValid = false;
uint16_t pendingCounter = 0;
uint8_t pendingRssiByte = 0;
unsigned long pendingSinceMs = 0;
uint8_t lastCopies = 0;          // copies of the last settled counter: 1 or 2
uint32_t extraCopies = 0;        // 3rd+ copies: rig contamination telltale
uint32_t colorFrames = 0;        // COM5 color frames heard, all copies
unsigned long lastColorMs = 0;   // last COM5 color frame, any copy
void fileHop(HopStats &hop, uint8_t rssiByte, unsigned long now);
void Show_tileHop(int idx, const char *title, HopStats &hop);

// TOC Draw pages
const char *netStateWord(void);   // defined in WHAT member section
uint16_t netLampColor(void);

void tileFrame(int idx, uint16_t bg) {
  int x, y; tileGeometry(idx, &x, &y);
  gfx->fillRoundRect(x, y, TILE_W, TILE_H, 8, bg);
  gfx->setTextWrap(false);
  gfx->setTextColor(0xFFFF);
}
void tileTitle(int idx, const char *title) {
  int x, y; tileGeometry(idx, &x, &y);
  gfx->setTextSize(2);
  gfx->setCursor(x + 8, y + 6);
  gfx->print(title);
}
void drawArrows(void) {
  gfx->fillRoundRect(ARROW_X, 2, 64, TILE_H, 8, 0x2945);
  gfx->fillRoundRect(ARROW_X, 88, 64, TILE_H, 8, 0x2945);
  gfx->fillTriangle(ARROW_X + 32, 22, ARROW_X + 14, 58, ARROW_X + 50, 58, 0xFFFF);
  gfx->fillTriangle(ARROW_X + 32, 150, ARROW_X + 14, 114, ARROW_X + 50, 114, 0xFFFF);
}

// Page 1: generic monitor tile. Grey + last value with no source
// or silent 25 s (DisplayMini convention).
void Show_tileMonitor(int idx) {
  int x, y; tileGeometry(idx, &x, &y);
  MonitorTile &t = tiles[idx];
  bool silent = (!t.following || t.lastHeardMs == 0 ||
                 millis() - t.lastHeardMs > 25000UL);
  uint16_t bg = silent ? 0x7BEF : 0x19A7;
  if (!silent && strcmp(t.value, "ON") == 0) bg = 0x2544;
  else if (!silent && strcmp(t.value, "OFF") == 0) bg = 0x2104;
  tileFrame(idx, bg);
  gfx->setTextSize(2);
  gfx->setCursor(x + 8, y + 8);
  gfx->print(t.name);
  if (t.sub[0]) {
    gfx->setCursor(x + 8, y + 26);
    gfx->print(t.sub);
  }
  gfx->setTextSize(strlen(t.value) > 6 ? 2 : 3);
  gfx->setCursor(x + 8, y + 48);
  gfx->print(t.value);
}

// The heard color is RGB565, and the aura (extracted channels)
// paints it true, but this panel swaps red/green when handed
// the raw 565 word (bench-witnessed Dec 26, 2026: aura green,
// glass red). Swap the channels back for glass only.
uint16_t glassColor565(uint16_t c) {
  uint16_t r = (c >> 11) & 0x1F;
  uint16_t g = (c >> 5) & 0x3F;
  uint16_t b = c & 0x1F;
  return (uint16_t)(((g >> 1) << 11) | (r << 6) | b);
}

// Page 2 tile 1: RGB readout. Following and fresh paints the heard color
// full tile; silent greys but keeps the last color as a chip so
// the walk-away moment still shows what was last received.
void Show_tileRgb(void) {
  int x, y; tileGeometry(0, &x, &y);
  bool silent = (!rgbFollowing || !rgbHaveColor ||
                 millis() - rgbLastHeardMs > 25000UL);
  tileFrame(0, silent ? 0x7BEF : glassColor565(rgbColor565));
  tileTitle(0, "RGB");
  gfx->setTextSize(2);
  gfx->setCursor(x + 8, y + 30);
  if (!rgbFollowing) gfx->print("No Source");
  else if (!rgbHaveColor) gfx->print("waiting..");
  else gfx->printf("from %04X", rgbSource);
  gfx->setCursor(x + 8, y + 54);
  if (rgbFollowing && rgbHaveColor)
    gfx->printf("%s %lus", silent ? "silent" : "live",
                (millis() - rgbLastHeardMs) / 1000UL);
  if (silent && rgbHaveColor)   // last color chip
    gfx->fillRoundRect(x + TILE_W - 40, y + TILE_H - 34, 32, 26, 6,
                       glassColor565(rgbColor565));
}

// Page 2 tiles 2-3: one hop's RSSI. Big dBm, age, filed count,
// strength bar. Grey when that hop has filed nothing for 25 s -
// the COM5 tile greying while COM9 stays live IS the relay proof.
// Bar scale: -100 dBm (byte 28) empty .. -30 dBm (byte 98) full;
// a display scale only, the number is the truth.
void Show_tileHop(int idx, const char *title, HopStats &hop) {
  int x, y; tileGeometry(idx, &x, &y);
  bool stale = (hop.lastFiledMs == 0 ||
                millis() - hop.lastFiledMs > 25000UL);
  tileFrame(idx, stale ? 0x7BEF : 0x19A7);
  tileTitle(idx, title);
  gfx->setTextSize(4);
  gfx->setCursor(x + 8, y + 24);
  if (hop.lastFiledMs == 0) gfx->print("----");
  else gfx->printf("%d", (int)hop.rssiByte - 128);
  gfx->setTextSize(2);
  gfx->setCursor(x + 8, y + 56);
  if (hop.lastFiledMs == 0) gfx->print("never");
  else gfx->printf("%lus n=%lu", (millis() - hop.lastFiledMs) / 1000UL,
                   (unsigned long)hop.filedCount);
  int barW = 0;
  if (hop.lastFiledMs) {
    int v = (int)hop.rssiByte - 28;
    if (v < 0) v = 0;
    if (v > 70) v = 70;
    barW = v * (TILE_W - 16) / 70;
  }
  gfx->drawRect(x + 8, y + TILE_H - 10, TILE_W - 16, 6, 0xFFFF);
  if (barW > 0) gfx->fillRect(x + 8, y + TILE_H - 10, barW, 6, 0x07E0);
}

// Page 2 tile 4: age since last COM5 color frame, copies of the
// last settled counter (2x close in, 1x relay-only), frame and
// extra-copy counts. Extra copies mean a third repeater is up.
void Show_tileAge(void) {
  int x, y; tileGeometry(3, &x, &y);
  unsigned long ageS = lastColorMs ? (millis() - lastColorMs) / 1000UL : 0;
  uint16_t bg = 0x19A7;
  if (lastColorMs == 0 || ageS > 25) bg = 0xF800;       // lost: red
  else if (ageS > 10) bg = 0xB2A0;                      // fading: amber
  tileFrame(3, bg);
  tileTitle(3, "Age/Copy");
  gfx->setTextSize(4);
  gfx->setCursor(x + 8, y + 24);
  if (lastColorMs == 0) gfx->print("--s");
  else gfx->printf("%lus", ageS);
  gfx->setTextSize(3);
  gfx->setCursor(x + 84, y + 28);
  if (lastCopies) gfx->printf("%ux", lastCopies);
  gfx->setTextSize(2);
  gfx->setCursor(x + 8, y + 56);
  gfx->printf("n=%lu", (unsigned long)colorFrames);
  if (extraCopies) {
    gfx->setCursor(x + 72, y + 56);
    gfx->printf("+%lu", (unsigned long)extraCopies);
  }
}

// Page 3: Settings. Network button/light tile (state word in
// lamp color), own address/parent, and the serial keys. The
// network button itself is BOOT hold / serial n for now; on
// touch it becomes this tile (btn_ hit-tests the same geometry).
void Show_tileSettings(int idx) {
  int x, y; tileGeometry(idx, &x, &y);
  if (idx == 0) {
    tileFrame(0, netLampColor());
    tileTitle(0, "Network");
    gfx->setTextSize(3);
    gfx->setCursor(x + 8, y + 28);
    gfx->print(netStateWord());
    gfx->setTextSize(2);
    gfx->setCursor(x + 8, y + 56);
    gfx->printf("%04X par %04X", mySourceAddress, gblNetwork.parentAddress);
  } else if (idx == 1) {
    tileFrame(1, 0x19A7);
    tileTitle(1, "Range");
    gfx->setTextSize(2);
    gfx->setCursor(x + 8, y + 30);
    gfx->printf("src %04X", RANGE_SRC_ADDR);
    gfx->setCursor(x + 8, y + 54);
    gfx->printf("copies %ux", lastCopies);
  } else if (idx == 2) {
    tileFrame(2, 0x2945);
    tileTitle(2, "Keys");
    gfx->setTextSize(2);
    gfx->setCursor(x + 8, y + 30);
    gfx->print("a abandon");
    gfx->setCursor(x + 8, y + 54);
    gfx->print("x replace");
  } else {
    tileFrame(3, 0x2945);
    tileTitle(3, "BOOT");
    gfx->setTextSize(2);
    gfx->setCursor(x + 8, y + 30);
    gfx->print("tap page");
    gfx->setCursor(x + 8, y + 54);
    gfx->print("hold net");
  }
}

void drawScreen(void) {
  gfx->fillScreen(0x0000);
  if (page == 0) {
    for (int i = 0; i < 4; i++) Show_tileMonitor(i);
  } else if (page == 1) {
    Show_tileRgb();
    Show_tileHop(1, "COM5 dBm", hopCom5);
    Show_tileHop(2, "COM9 dBm", hopCom9);
    Show_tileAge();
  } else {
    for (int i = 0; i < 4; i++) Show_tileSettings(i);
  }
  drawArrows();
  Serial.printf("page %d (%s)\n", page + 1, pageNames[page]);
}

// TOC WHAT member
bool App_ValidateLinkEntry(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t, uint16_t _command, uint8_t _channel, uint8_t)
{
  // RGB 1 (75/1) takes the color stream, channel 1. Nothing else may
  // name the instrument: page 2/3 tiles are undeclared readouts.
  if ((_endpointCommand == CMD_PHYS_RGB_05) && (_endpointIndex == 1) &&
      WHAT_CMD_IS_FAMILY(_command) &&
      (WHAT_CMD_ABILITY(_command) == ABILITY_RGB) && (_channel == 1))
    return true;
  // Declared tiles 1.1..1.4 (AA/1..4): monitor families.
  if ((_endpointCommand == CMD_VIRT_DISP_04) &&
      (_endpointIndex >= 1) && (_endpointIndex <= 4)) {
    return WHAT_CMD_IS_FAMILY(_command);   // Any ability family, physical/virtual cmd/reply.
  }
  return false;
}

void App_OnLinkMatch(uint8_t, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint16_t _value, uint8_t)
{
  if ((_endpointCommand == CMD_PHYS_RGB_05) && (_endpointIndex == 1) &&
      (WHAT_CMD_ABILITY(_command) == ABILITY_RGB)) {
    rgbColor565 = _value;
    rgbHaveColor = true;
    rgbLastHeardMs = millis();
    rgbSource = _source;
    // Aura mirrors the tile (assignable RGB follower endpoint driving the physical aura LED, Gary Dec 21).
    neopixelWrite(RGB_LED, ((_value >> 11) & 0x1F) << 3,
                  ((_value >> 5) & 0x3F) << 2, (_value & 0x1F) << 3);
    if (page == 1) Show_tileRgb();
    return;
  }
  if ((_endpointCommand == CMD_VIRT_DISP_04) &&
      (_endpointIndex >= 1) && (_endpointIndex <= 4)) {
    int ti = _endpointIndex - 1;
    MonitorTile &t = tiles[ti];
    t.following = true;
    t.lastHeardMs = millis();      // freshness: every match refreshes
    if (WHAT_CMD_ABILITY(_command) == ABILITY_PWM || WHAT_CMD_ABILITY(_command) == ABILITY_TRIAC ||
        WHAT_CMD_ABILITY(_command) == ABILITY_AI)
      snprintf(t.value, sizeof(t.value), "%u%%", _value);
    else if (WHAT_CMD_ABILITY(_command) == ABILITY_TMPTR)
      snprintf(t.value, sizeof(t.value), "%dF", (int)(int8_t)_value);
    else
      snprintf(t.value, sizeof(t.value), "%s", _value ? "ON" : "OFF");
    Serial.printf("tile %d <- %04X cmd %02X ch %u val %u\n",
                  ti, _source, _command, _channel, _value);
    if (page == 0) Show_tileMonitor(ti);
  }
}

// Following state derives from the stored link table, checked once a
// second so a configurator link/unlink shows live (DisplayMini
// convention, Dec 23, 2026). Inherited entries from another app
// that name declared endpoints are legitimate follower links here and
// show as such; entries naming undeclared endpoints were never
// valid in this app and the validator refuses new ones.
void refreshFollowers(void)
{
  bool rgbFound = false;
  for (int e = 0; e < APP_LINK_ENTRIES; e++) {
    WHAT_LinkEntry &en = appLinkTable[e];
    if (en.endpointCommand == CMD_PHYS_RGB_05 && en.endpointIndex == 1 &&
        en.source != 0xFFFF && WHAT_CMD_ABILITY(en.command) == ABILITY_RGB) {
      rgbFound = true;
      break;
    }
  }
  if (rgbFound != rgbFollowing) {
    rgbFollowing = rgbFound;
    Serial.printf("rgb tile %s\n", rgbFollowing ? "following" : "No Source");
    if (page == 1) Show_tileRgb();
  }
  for (int ti = 0; ti < 4; ti++) {
    bool found = false;
    for (int e = 0; e < APP_LINK_ENTRIES; e++) {
      WHAT_LinkEntry &en = appLinkTable[e];
      if (en.endpointCommand == CMD_VIRT_DISP_04 && en.endpointIndex == ti + 1 &&
          en.source != 0xFFFF) {
        if (!tiles[ti].following) {
          snprintf(tiles[ti].name, sizeof(tiles[ti].name), "%04X", en.source);
          snprintf(tiles[ti].sub, sizeof(tiles[ti].sub), "ch%u", en.channel);
          snprintf(tiles[ti].value, sizeof(tiles[ti].value), "--");
          tiles[ti].lastHeardMs = 0;
          Serial.printf("tile %d following source %04X cmd %02X ch %u\n",
                        ti, en.source, en.command, en.channel);
        }
        found = true;
        break;
      }
    }
    if (!found && tiles[ti].following) {
      snprintf(tiles[ti].name, sizeof(tiles[ti].name), "No Source");
      tiles[ti].sub[0] = 0;
      snprintf(tiles[ti].value, sizeof(tiles[ti].value), "--");
      tiles[ti].lastHeardMs = 0;
      Serial.printf("tile %d not following\n", ti);
    }
    if (found != tiles[ti].following) {
      tiles[ti].following = found;
      if (page == 0) Show_tileMonitor(ti);
    }
  }
}

const char *netStateWord(void)
{
  if (gblMailbox.parentLost) return "SILVER";
  if (gblMailbox.childLost) return "AMBER";
  switch (gblMailbox.networkState) {
    case WHAT_NET_ALIVE: return "Alive";
    case WHAT_PREEMIE_NETWORK_SEARCH:
    case WHAT_PRE_PREEMIE_NETWORK_SEARCH: return "Preemie";
    case WHAT_NETWORK_SEEN:
    case WHAT_NETWORK_SEEN_WAIT: return "Seen";
    case WHAT_NETWORK_CREATING: return "Founding";
    case WHAT_NETWORK_JOINING: return "Joining";
    default: return "Net...";
  }
}
uint16_t netLampColor(void)
{
  uint8_t b = gblMailbox.networkStateBrightness;
  switch (gblMailbox.networkStateColor) {
    case WHAT_LIGHT_RED:   return ((uint16_t)(b >> 3) << 11);
    case WHAT_LIGHT_GREEN: return ((uint16_t)(b >> 2) << 5);
    case WHAT_LIGHT_BLUE:  return (b >> 3);
    case WHAT_LIGHT_WHITE: return 0xFFFF;
    case WHAT_LIGHT_YELLOW:return ((uint16_t)(b >> 3) << 11) | ((uint16_t)((b * 40 / 100) >> 2) << 5);
    default: return 0x2104;
  }
}

// TOC Tap copy watch
// Drain the monitor tap: every frame the radio hears, with RSSI,
// copied before any filtering or counter dedupe. Only COM5's
// broadcast color frames count here; everything else (COM9's own
// broadcasts, bridge traffic, directed config) is filtered out
// by source/command, never by RSSI.
// Payload blocks: [total][blockLen][cmd][data...] repeated. The
// color block is [5][CMD_VIRT_RGB_05][channel][colorLo][colorHi];
// the rolling counter rides as trailing block
// [5][F1][66][counterLo][counterHi] (ROLLING_COUNTER_03).
void fileHop(HopStats &hop, uint8_t rssiByte, unsigned long now) {
  hop.rssiByte = rssiByte;
  hop.lastFiledMs = now;
  hop.filedCount++;
}
void settleLoneCopy(unsigned long now) {
  // Window expired (or a newer counter arrived) with one copy:
  // it belongs to COM9 (see header). COM5's tile ages from here.
  fileHop(hopCom9, pendingRssiByte, now);
  lastCopies = 1;
  pendingValid = false;
}
void Loop_TapCopyWatch(void)
{
  unsigned long now = millis();
  if (pendingValid && now - pendingSinceMs > COPY_WINDOW_MS)
    settleLoneCopy(now);
  while (gblTapRead != gblTapWrite) {
    WHAT_TapFrame &f = gblTapRing[gblTapRead];
    uint16_t src = f.source;
    uint16_t dst = f.destination;
    uint16_t pan = f.panID;
    uint8_t rssi = f.rssi;
    uint8_t len = f.length;
    uint8_t payload[NUM_PAYLOAD_BYTES];
    memcpy(payload, f.payload, sizeof(payload));
    gblTapRead = (gblTapRead + 1) % WHAT_TAP_RING_DEPTH;
    if (src != RANGE_SRC_ADDR || dst != 0xFFFF) continue;
    if (gblNetwork.panID != 0xFFFF && pan != gblNetwork.panID) continue;
    // Walk the blocks: need color ch1 + rolling counter.
    bool isColor = false;
    bool haveCounter = false;
    uint16_t counter = 0;
    for (int i = 1; i + 1 < len; ) {
      uint8_t blockLen = payload[i];
      if (blockLen < 2 || i + blockLen > len) break;
      uint8_t cmd = payload[i + 1];
      if (WHAT_CMD_IS_FAMILY(cmd) && WHAT_CMD_ABILITY(cmd) == ABILITY_RGB && blockLen >= 5 &&
          (payload[i + 2] == 1))
        isColor = true;
      if (blockLen >= 5 && payload[i + 1] == highByte(ROLLING_COUNTER_03) &&
          payload[i + 2] == lowByte(ROLLING_COUNTER_03)) {
        counter = payload[i + 3] | ((uint16_t)payload[i + 4] << 8);
        haveCounter = true;
      }
      i += blockLen;
    }
    if (!isColor || !haveCounter) continue;
    now = millis();
    colorFrames++;
    lastColorMs = now;
    if (pendingValid && counter == pendingCounter &&
        now - pendingSinceMs <= COPY_WINDOW_MS) {
      // Second copy: first was COM5 direct, this is COM9's repeat.
      fileHop(hopCom5, pendingRssiByte, now);
      fileHop(hopCom9, rssi, now);
      lastCopies = 2;
      pendingValid = false;
    } else if (!pendingValid && lastCopies == 2 &&
               counter == pendingCounter) {
      extraCopies++;   // third repeater up: rig is contaminated
    } else {
      if (pendingValid) settleLoneCopy(now);   // older counter, lone
      pendingValid = true;
      pendingCounter = counter;
      pendingRssiByte = rssi;
      pendingSinceMs = now;
    }
  }
}

// TOC Virtual button
// Serial virtual button, same keys as DisplayMini.
static unsigned long _pressUntil = 0;
void Loop_VirtualButton(void)
{
  unsigned long now = millis();
  WHAT_AbandonGestureCheck();   // Library sequencer (Jan 1, 2027).
  if (_pressUntil && now >= _pressUntil) { gblVirtualButtonDown = false; _pressUntil = 0; }
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 'a' || c == 'A') {
      if (WHAT_StartAbandonGesture())
        Serial.println(F("Abandon: hold-release-press playing"));
      else Serial.println(F("Abandon: already preemie"));
    } else if (c == 'x' || c == 'X') {
      Serial.println(WHAT_RequestReplaceReady() ? F("Replace-ready") : F("Replace-ready refused"));
    } else if (c == 'n' || c == 'N') {
      gblVirtualButtonDown = true; _pressUntil = now + 800;
      Serial.println(F("Network press (800 ms)"));
    } else if (c == 'h' || c == 'H' || c == '?') {
      Serial.println(F("a=abandon x=replace n=network h=help; BOOT tap=page, hold=network"));
    }
  }
}

// TOC Setup
void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);   // native USB CDC: never block the loop
  pinMode(SD_CS, OUTPUT); digitalWrite(SD_CS, HIGH);
  pinMode(BOOT_BTN, INPUT_PULLUP);
  ledcAttach(LCD_BL, 5000, 8);
  ledcWrite(LCD_BL, 0);
  neopixelWrite(RGB_LED, 0, 0, 0);   // aura: assignable RGB follower endpoint, NOT network light

  if (!gfx->begin(80000000)) {
    Serial.println("LCD begin failed");
    while (true) delay(1000);
  }
  gfx->setRotation(1);        // landscape 320x172
  gfx->invertDisplay(true);

  { WHAT_AbilitiesBuilder ab;
    ab.name("WHAT Display Range").ability(ABILITY_RGB, 1).ability(ABILITY_DISP, 1).apply(); }   // DISP 1 = page 1 only; Range/Settings undeclared
  WHAT_SetLinkTable(appLinkTable, APP_LINK_ENTRIES);
  WHAT_SetLinkMatchRoutine(&App_OnLinkMatch);
  WHAT_SetLinkValidateRoutine(&App_ValidateLinkEntry);
  WHAT_SetTapEnabled(true);   // copy watch: tap frames carry rssi + counter
  WHAT_begin();
  refreshFollowers();          // tiles follow the stored link table
  drawScreen();
  ledcWrite(LCD_BL, BL_DUTY); // never blanks: range tester
  Serial.printf("WHAT_DisplayRange v%d ready (boot page %d, no blanking)\n",
                WHAT_DISPLAYRANGE_VERSION, BOOT_PAGE);
  Serial.println(F("a=abandon x=replace n=network h=help; BOOT tap=page, hold=network"));
}

// TOC Loop
void loop() {
  unsigned long now = millis();
  Loop_VirtualButton();

  // BOOT: short press cycles pages, hold = network button (join
  // allow / link ritual). Hold engages after 600 ms, while held.
  static bool btnDown = false;
  static unsigned long downMs = 0;
  bool down = (digitalRead(BOOT_BTN) == LOW);
  if (down && !btnDown) { btnDown = true; downMs = now; }
  if (!down && btnDown) {
    btnDown = false;
    if (now - downMs > 40 && now - downMs <= 600) {
      page = (page + 1) % PAGE_COUNT;
      drawScreen();
    }
  }
  // Mailbox BEFORE Loop_WHAT (Dec 26 bench catch): serial 'a' arms
  // CHECK_PREEMIE_RESET and the virtual hold in the same pass; if
  // the mailbox updates after Loop_WHAT, the library samples the
  // button LOW, falls back to NET_ALIVE, and reads the hold as an
  // ordinary allow press - abandon never happens.
  gblMailbox.networkButton = gblVirtualButtonDown || (down && now - downMs > 600);
  Loop_WHAT();
  Loop_TapCopyWatch();

  // Repaint the visible page 4x/second: RSSI moves, ages count up.
  static unsigned long _paintMs = 0;
  if (now - _paintMs >= 250) {
    _paintMs = now;
    if (page == 0) {
      for (int i = 0; i < 4; i++) Show_tileMonitor(i);
    } else if (page == 1) {
      Show_tileRgb();
      Show_tileHop(1, "COM5 dBm", hopCom5);
      Show_tileHop(2, "COM9 dBm", hopCom9);
      Show_tileAge();
    } else {
      Show_tileSettings(0);   // network state word/lamp
      Show_tileSettings(1);   // copies readout
    }
  }
  static unsigned long _followerCheckMs = 0;
  if (now - _followerCheckMs > 1000) { _followerCheckMs = now; refreshFollowers(); }

  // Serial heartbeat for a tethered log: one line per 5 s.
  static unsigned long _logMs = 0;
  if (now - _logMs >= 5000) {
    _logMs = now;
    Serial.printf("range: state %s addr %04X par %04X page %d copies %ux "
                  "COM5 %d dBm age %lus n=%lu COM9 %d dBm age %lus n=%lu "
                  "colorAge %lus frames %lu extra %lu rgb %s\n",
                  netStateWord(), mySourceAddress, gblNetwork.parentAddress,
                  page + 1, lastCopies,
                  hopCom5.lastFiledMs ? (int)hopCom5.rssiByte - 128 : 0,
                  hopCom5.lastFiledMs ? (now - hopCom5.lastFiledMs) / 1000UL : 0UL,
                  (unsigned long)hopCom5.filedCount,
                  hopCom9.lastFiledMs ? (int)hopCom9.rssiByte - 128 : 0,
                  hopCom9.lastFiledMs ? (now - hopCom9.lastFiledMs) / 1000UL : 0UL,
                  (unsigned long)hopCom9.filedCount,
                  lastColorMs ? (now - lastColorMs) / 1000UL : 0UL,
                  (unsigned long)colorFrames, (unsigned long)extraCopies,
                  rgbFollowing ? (rgbHaveColor ? "live" : "following") : "No Source");
  }
  delay(10);
}
