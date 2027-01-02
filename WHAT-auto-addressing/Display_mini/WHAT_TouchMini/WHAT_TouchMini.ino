#define WHAT_TOUCHMINI_VERSION 27010201   // Jan 2, 2027 (Gary): source/follower vocabulary (No Source glass label); behavior unchanged. Prior Jan 1, 2027 (Gary): abandon sequencer is the library helper now (WHAT_StartAbandonGesture/WHAT_AbandonGestureCheck); gblVirtualButtonDown library-owned. Prior 26123111   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Pin assignments
// TOC Blank timeout
// TOC Panel init (JD9853)
// TOC Tile pages
// TOC Draw screen
// TOC Analog tiles
// TOC Alerts
// TOC Handle button
// TOC Handle touch
// TOC Touch read (AXS5106L)
// TOC Service page
// TOC WHAT member
// TOC Virtual button
// TOC Defined settings
// TOC Setup
// TOC Loop
// ***************************

// WHAT_TouchMini merged app (Dec 27, 2026, Gary: "the word!").
// Summary: the proven DisplayMini app (tiles, configurator follower links,
// WHOAMI names, virtual button, alerts, network mailbox) on the
// genuine Touch-LCD-1.47 glass. One sketch per board, no compile
// switches: DisplayMini = non-touch board, TouchMini = this one.
// Touch slice 1 PASS Dec 27 (v26122701): glass upright, touch
// mx=rawY my=rawX, rotate flips panel+touch, wake touch ignored.
// This merge adds: tile tap = onPress (visible page only), arrows
// page, Settings Network tile lift <5 s = network press, hold 5 s =
// service page; alert arrows move highlight/window, alert text
// marquees at size 3; Rotate Display tile persisted in NVS.
// Analog pair: follower endpoint follows BOTH tile sources CMD_VIRT_AI channels
// (Tile 1.1 = VA1, Tile 1.3 = VA3); each tile follows the
// follower actual-state reply source for feedback, else Analog- clamps at 0.
// No aura on this board: RGB ability not declared. Tiles are
// endpoints CMD_VIRT_DISP_04 (AA) index 1..8 (Tile1.1 = AA/1 -
// Gary endpoint-command ruling Dec 28, 2026, replacing that
// morning's 0x41 space-bit bytes), same as DisplayMini, whose
// aura is CMD_PHYS_RGB_05 index 1 (75/1).
// Information has a source and followers. Configuration has a destination;
// directed SET_ALERT/DISMISS_ALERT are config class (F2 page).
//
// BUILD SETTINGS (Arduino IDE):
//   Board: "ESP32C6 Dev Module", USB CDC On Boot: Enabled
//   Serial Monitor: 115200 baud
//   Libraries: "GFX Library for Arduino" + WHAT library
//   (junction to repo library; pull updates it)

#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#define WHAT_RADIO_ESP32C6
#include <WHAT.h>
#include <WHAT_Command.h>
#include <Preferences.h>   // alert thresholds + tile mode/step/name/value/unit/line-2 persist in what-alerts NVS (Gary, Dec 25, 2026)

// Forward declarations (Dec 29, 2026 compile fix): Arduino inserts
// auto-prototypes after the includes, before struct Tile exists, so
// tileSyncFeedback(Tile &) failed to compile. Declare Tile (and, on
// TouchMini, readTouch used by Loop_AnalogHold) up front.
struct Tile;
static void tileResyncStale(Tile &tile);   // defined at Analog sync (Gary, Dec 31, 2026)
bool readTouch(int &mx, int &my, bool quiet);

// TOC Pin assignments
// Genuine Touch-LCD-1.47 (JD9853 panel, AXS5106L touch), proven
// Dec 27, 2026. No RGB aura on this board.
#define LCD_SCK  1
#define LCD_MOSI 2
#define LCD_CS   14
#define LCD_DC   15
#define LCD_RST  22
#define LCD_BL   23
#define SD_CS    4    // TF slot shares SPI; keep deselected
#define TP_SDA   18
#define TP_SCL   19
#define TP_RST   20
#define TP_INT   21
#define TP_ADDR  0x63
#define BOOT_BTN 9    // pressed = low; bench convenience only

// TOC Blank timeout
// Gary Dec 28, 2026: Settings tile cycles 30s/1m/3m/5m/10m/Never,
// persisted in NVS, default 3 min. Never = 0 = no blanking. MAC
// states and active alerts still hold the display on (Dec 21/25).
static const unsigned long blankChoicesMs[6] = {30000UL, 60000UL, 180000UL, 300000UL, 600000UL, 0UL};
static const char *blankChoiceLabels[6] = {"30 sec", "1 min", "3 min", "5 min", "10 min", "Never"};
uint8_t blankChoice = 2;   // default 3 min until NVS loads
unsigned long blankAfterMs(void) { return blankChoicesMs[blankChoice]; }

Arduino_DataBus *bus = new Arduino_HWSPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI);
Arduino_GFX *gfx = new Arduino_ST7789(bus, LCD_RST, 0 /*rotation set later*/,
                                      false /*IPS*/, 172, 320,
                                      34, 0, 34, 0);
bool rotated180 = false;  // persisted; flips panel+touch (Gary, Dec 27)
volatile bool touchReady = false;
void IRAM_ATTR touchIRQ() { touchReady = true; }

// TOC Panel init (JD9853)
// Waveshare's vendor register load for the JD9853 glass, from their
// official Arduino demo. The ST7789 class alone does not light this
// panel correctly; this sequence must run after gfx->begin().
void lcd_reg_init(void) {
  static const uint8_t init_operations[] = {
    BEGIN_WRITE,
    WRITE_COMMAND_8, 0x11,
    END_WRITE,
    DELAY, 120,
    BEGIN_WRITE,
    WRITE_C8_D16, 0xDF, 0x98, 0x53,
    WRITE_C8_D8, 0xB2, 0x23,
    WRITE_COMMAND_8, 0xB7,
    WRITE_BYTES, 4, 0x00, 0x47, 0x00, 0x6F,
    WRITE_COMMAND_8, 0xBB,
    WRITE_BYTES, 6, 0x1C, 0x1A, 0x55, 0x73, 0x63, 0xF0,
    WRITE_C8_D16, 0xC0, 0x44, 0xA4,
    WRITE_C8_D8, 0xC1, 0x16,
    WRITE_COMMAND_8, 0xC3,
    WRITE_BYTES, 8, 0x7D, 0x07, 0x14, 0x06, 0xCF, 0x71, 0x72, 0x77,
    WRITE_COMMAND_8, 0xC4,
    WRITE_BYTES, 12, 0x00, 0x00, 0xA0, 0x79, 0x0B, 0x0A, 0x16, 0x79, 0x0B, 0x0A, 0x16, 0x82,
    WRITE_COMMAND_8, 0xC8,
    WRITE_BYTES, 32,
      0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28,
      0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
      0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28,
      0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
    WRITE_COMMAND_8, 0xD0,
    WRITE_BYTES, 5, 0x04, 0x06, 0x6B, 0x0F, 0x00,
    WRITE_C8_D16, 0xD7, 0x00, 0x30,
    WRITE_C8_D8, 0xE6, 0x14,
    WRITE_C8_D8, 0xDE, 0x01,
    WRITE_COMMAND_8, 0xB7,
    WRITE_BYTES, 5, 0x03, 0x13, 0xEF, 0x35, 0x35,
    WRITE_COMMAND_8, 0xC1,
    WRITE_BYTES, 3, 0x14, 0x15, 0xC0,
    WRITE_C8_D16, 0xC2, 0x06, 0x3A,
    WRITE_C8_D16, 0xC4, 0x72, 0x12,
    WRITE_C8_D8, 0xBE, 0x00,
    WRITE_C8_D8, 0xDE, 0x02,
    WRITE_COMMAND_8, 0xE5,
    WRITE_BYTES, 3, 0x00, 0x02, 0x00,
    WRITE_COMMAND_8, 0xE5,
    WRITE_BYTES, 3, 0x01, 0x02, 0x00,
    WRITE_C8_D8, 0xDE, 0x00,
    WRITE_C8_D8, 0x35, 0x00,
    WRITE_C8_D8, 0x3A, 0x05,
    WRITE_COMMAND_8, 0x2A,
    WRITE_BYTES, 4, 0x00, 0x22, 0x00, 0xCD,
    WRITE_COMMAND_8, 0x2B,
    WRITE_BYTES, 4, 0x00, 0x00, 0x01, 0x3F,
    WRITE_C8_D8, 0xDE, 0x02,
    WRITE_COMMAND_8, 0xE5,
    WRITE_BYTES, 3, 0x00, 0x02, 0x00,
    WRITE_C8_D8, 0xDE, 0x00,
    WRITE_C8_D8, 0x36, 0x00,
    WRITE_COMMAND_8, 0x21,
    END_WRITE,
    DELAY, 10,
    BEGIN_WRITE,
    WRITE_COMMAND_8, 0x29,
    END_WRITE
  };
  bus->batchOperation(init_operations, sizeof(init_operations));
}

// TOC Tile pages
// Monitor tiles: 2 pages x 4 = 8 tiles, endpoints CMD_VIRT_DISP_04
// (AA) index 1..8 (Gary endpoint-command ruling Dec 28, 2026).
// Index 0 = none. No aura on this board.
#define TILE_PAGES 2
// Tile-as-data (Dec 23, 2026): one row per tile; Show_tile paints
// any row, btn_ hit-tests the same geometry. onPress is the btn_
// callback (Gary's Teensy pattern): generic tiles share one,
// unique controls get their own. Geometry is computed from index
// on this tiny display; x/y/w/h fields join the row when a large
// display needs varied shapes.
struct Tile {
  char name[28];       // WHOAMI (24) or address label; line 1 scrolls
  char sub[12];        // line 2: channel ("ch1")
  char value[16];
  bool following;
  unsigned long lastHeardMs;   // 0 = never heard
  void (*onPress)(int tileIndex);
  uint8_t sendValue;      // virtual button broadcast value 0..100
  uint8_t actualValue;    // last followed actual-state value
  bool haveActual;
  int16_t alertHi;        // -1 = none; alert when value > hi
  int16_t alertLo;        // -1 = none; alert when value < lo
  int16_t lastNumeric;    // last numeric monitored value
  bool alertActive;       // value currently beyond threshold
  bool alertLatched;      // shown until touched or blank timeout
  unsigned long alertInactiveMs;  // when it went inactive (0=active)
  bool alertSuppressed;   // dismissed while active: ignore until inactive, then re-arm
  // Hi and Lo are independent alerts (Gary, Dec 25, 2026):
  // dismissing high never dismisses low.
  bool hiLatched, hiActive, hiSuppressed; unsigned long hiInactiveMs;
  bool loLatched, loActive, loSuppressed; unsigned long loInactiveMs;
  uint16_t followedCommand;  // family command this tile follows (0 = none); picks the RPLY_VIRT mirror
  bool namedState;     // named-command state latched: event, no 25 s grey decay (Gary, Dec 28, 2026)
  uint16_t rgbValue;      // last RGB565 heard (RGB-family tiles paint it, broadcast it back)
  uint8_t tileMode;       // analog tiles (Gary Dec 29, 2026): 0 digital toggle, 1 analog +, 2 analog -, 3 analog tap + / hold -
  uint8_t stepPercent;    // per-tile step, configurator-set, NVS persisted
  uint8_t pendingValue;   // commanded value awaiting feedback (rapid presses accumulate)
  bool pendingActive;
  unsigned long pendingMs;
  char customName[25];    // tile name defined text setting, 24 chars + 0 (Gary, Dec 30-31, 2026); empty = WHOAMI/No Source default
  uint8_t valueFormat;    // value display defined setting: 0 Auto, 1 Percent, 2 Raw, 3 On/Off, 4 Hidden
  char unitText[9];       // unit suffix defined text setting, appended in Auto/Raw (empty = none)
  uint16_t lastRawValue;  // last monitored raw value, re-formats on format/unit change
  unsigned long actualMs; // when actualValue feedback last arrived (stale-commanded guard, Gary Dec 31, 2026)
  char line2Text[25];     // line-2 defined text setting, 24 chars + 0 (Gary, Dec 31, 2026); empty = default ch<channel> / second named word
  bool sendKnown;         // sendValue is real (pressed, or feedback adopted); false at boot = unknown, stay silent (Gary, Dec 31, 2026)
};
void btn_TilePress(int tileIndex);   // defined in Handle button
void broadcastVirtualButtons(bool force, int pressedTile = -1);   // defined in Virtual button
Tile tiles[TILE_PAGES * 4] = {
  {"No Source", "--", "", false, 0, btn_TilePress, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false, 0, 10, 0, false, 0},
  {"No Source", "--", "", false, 0, btn_TilePress, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false, 0, 10, 0, false, 0},
  {"No Source", "--", "", false, 0, btn_TilePress, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false, 0, 10, 0, false, 0},
  {"No Source", "--", "", false, 0, btn_TilePress, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false, 0, 10, 0, false, 0},
  {"No Source", "--", "", false, 0, btn_TilePress, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false, 0, 10, 0, false, 0},
  {"No Source", "--", "", false, 0, btn_TilePress, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false, 0, 10, 0, false, 0},
  {"No Source", "--", "", false, 0, btn_TilePress, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false, 0, 10, 0, false, 0},
  {"No Source", "--", "", false, 0, btn_TilePress, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0}
};
// Settings slots (Gary Dec 28, 2026): Blank Timeout bottom-left,
// away from paging arrows, so stepping pages cannot change it.
#define SETTINGS_IDX_NETWORK 0
#define SETTINGS_IDX_ALERTS  1
#define SETTINGS_IDX_BLANK   2
#define SETTINGS_IDX_FOURTH  3
struct Tile settingsTiles[4] = {
  {"Network", "", "", false, 0, nullptr, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false},
  {"Set Alerts", "", "", false, 0, nullptr, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false},
  {"Blank Timeout", "", "", false, 0, nullptr, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0, false},
  {"Rotate Display", "", "", false, 0, nullptr, 0, 0, false, -1, -1, 0, false, false, 0, false, false,false,false,0, false,false,false,0, 0, 0}
};
const char *pageNames[3] = {"Monitor 1", "Monitor 2", "Settings"};
int page = 2;   // boot: Settings until state known (Gary Dec 28, 2026)
bool bootPagePending = true;   // Alive member -> Page 1; preemie/replacement/Amber/Silver -> Settings

bool screenOn = true;
unsigned long lastActivityMs = 0;

// Layout (landscape 320x172): 64 px arrow column on the right,
// finger-sized (Gary, Dec 21, 2026); touch drives it now.
#define ARROW_X 254
#define TILE_W  123
#define TILE_H  82

// TOC Draw screen
const char *netStateWord(void);   // defined in WHAT member section
uint16_t netLampColor(void);
// Show_tile: paints slot idx of the displayed page. Geometry here
// is the single source btn_ hit-testing uses - they cannot drift.
void tileGeometry(int idx, int *x, int *y) {
  *x = 2 + (idx % 2) * (TILE_W + 4);
  *y = 2 + (idx / 2) * (TILE_H + 4);
}
bool anyAlertLatched(void);   // defined in Alerts
bool serviceActive = false;   // service page owns display (Gary Dec 28, 2026)
void Show_service(void);      // defined in Service page
void Show_alerts(void);
// Scroll window offset: hold 4 s, scroll 350 ms/char, hold 1 s.
int tileScrollOffset(int len) {
  if (len <= 9) return 0;
  int span = len - 9;
  unsigned long cycle = 5000UL + (unsigned long)span * 350UL;
  unsigned long ph = millis() % cycle;
  if (ph >= 4000UL && ph < 4000UL + (unsigned long)span * 350UL)
    return 1 + (int)((ph - 4000UL) / 350UL);
  if (ph >= 4000UL + (unsigned long)span * 350UL) return span;
  return 0;
}
void Show_tile(int idx) {
  if (anyAlertLatched() || serviceActive) return;   // alert screen owns display (Gary, Dec 25)
  int x, y; tileGeometry(idx, &x, &y);
  Tile &t = (page < TILE_PAGES) ? tiles[page * 4 + idx] : settingsTiles[idx];
  // Color language: green=on, amber=open/alert-ish,
  // blue=analog/info, dark=off, mid-grey=silent (grey+last value).
  uint16_t bg = 0x19A7;                       // default blue
  bool silent = (page < TILE_PAGES) && !t.namedState &&
                (!t.following || t.lastHeardMs == 0 ||
                 millis() - t.lastHeardMs > 25000UL);
  if (page < TILE_PAGES && (t.hiSuppressed || t.loSuppressed)) bg = 0xE38E;  // pale red: dismissed but active (Gary, Dec 25)
  else if (silent) bg = 0x7BEF;                    // grey: no source/silent
  else if (strcmp(t.value, "ON") == 0) bg = 0x2544;    // green
  else if (strcmp(t.value, "OFF") == 0) bg = 0x2104;   // near-black
  else if (strcmp(t.value, "OPEN") == 0) bg = 0xB2A0;  // amber
  uint16_t fg = 0xFFFF;
  // RGB-family tile paints the colour it follows (Dec 28, 2026).
  if (page < TILE_PAGES && !silent && WHAT_CMD_IS_FAMILY(t.followedCommand) &&
      WHAT_CMD_ABILITY(t.followedCommand) == ABILITY_RGB) {
    bg = t.rgbValue;
    fg = (((t.rgbValue >> 5) & 0x3F) > 32) ? 0x0000 : 0xFFFF;
  }
  const char *value = t.value;
  if (page == 2 && idx == SETTINGS_IDX_BLANK) { value = blankChoiceLabels[blankChoice]; }
  if (page == 2 && idx == SETTINGS_IDX_NETWORK) { bg = netLampColor(); value = netStateWord(); }
  if (page == 2 && idx == SETTINGS_IDX_FOURTH) { value = rotated180 ? "180 deg" : "0 deg"; }
  // Corner-only clear (Gary, Dec 31, 2026): whole-tile black
  // bbox before repaint flickered on scroll ticks.
    gfx->fillRect(x, y, 8, 8, 0x0000); gfx->fillRect(x + TILE_W - 8, y, 8, 8, 0x0000);
    gfx->fillRect(x, y + TILE_H - 8, 8, 8, 0x0000); gfx->fillRect(x + TILE_W - 8, y + TILE_H - 8, 8, 8, 0x0000);
  gfx->fillRoundRect(x, y, TILE_W, TILE_H, 8, bg);
  gfx->setTextWrap(false);
  gfx->setTextColor(fg);
  // Names larger (Gary Dec 21): built-in font at size 2, wrapped at
  // the space into two lines. (GFX Library ships no FreeSans header;
  // v26122105 failed to compile on it - do not re-add.)
  gfx->setTextSize(2);
  // Line 1: WHOAMI, first 9 chars mostly stationary, occasional
  // scroll through the rest, ending back at the first 9 (Gary,
  // Dec 23, 2026). Cycle: hold 4 s, scroll 350 ms/char, hold 1 s.
  const char *dispName = (page < TILE_PAGES && t.customName[0]) ? t.customName : t.name;
  int nameLen = (int)strlen(dispName);
  int offset = tileScrollOffset(nameLen);
  gfx->setCursor(x + 8, y + 8);
  for (int i = 0; i < 9 && dispName[offset + i]; i++) gfx->write((uint8_t)dispName[offset + i]);
  // Line 2: channel (Gary, Dec 23, 2026), or the tile's Line 2
  // defined text setting when set (Gary, Dec 31, 2026).
  const char *dispSub = (page < TILE_PAGES && t.line2Text[0]) ? t.line2Text : t.sub;
  if (dispSub[0]) {
    // Line 2 scrolls like line 1 when longer than 9 (Gary, Dec 31,
    // 2026: 24-char text, glass scrolls for the extras).
    int subLen = (int)strlen(dispSub);
    int subOffset = tileScrollOffset(subLen);
    gfx->setCursor(x + 8, y + 26);
    for (int i = 0; i < 9 && dispSub[subOffset + i]; i++) gfx->write((uint8_t)dispSub[subOffset + i]);
  }
  gfx->setTextSize(strlen(value) > 6 ? 2 : 3);   // long state words fit
  gfx->setCursor(x + 8, y + 48);
  gfx->print(value);
}

// No-blank repaint (Gary, Dec 31, 2026): screens used to
// fillScreen black then repaint - visible flicker. Tiles and
// arrows now paint over themselves (black bbox first so rounded
// corners clear), and only the thin gaps between them are
// painted black. Tile/service redraws paint over themselves, no black fillScreen; alert first entry fills red once, later updates repaint changed rows only.
void paintGaps(void) {
  gfx->fillRect(0, 0, 320, 2, 0x0000);
  gfx->fillRect(0, 170, 320, 2, 0x0000);
  gfx->fillRect(0, 84, 320, 4, 0x0000);
  gfx->fillRect(0, 0, 2, 172, 0x0000);
  gfx->fillRect(125, 0, 4, 172, 0x0000);
  gfx->fillRect(252, 0, 2, 172, 0x0000);
  gfx->fillRect(318, 0, 2, 172, 0x0000);
}
void paintArrows(void) {
  gfx->fillRect(ARROW_X, 2, 64, TILE_H, 0x0000);
  gfx->fillRect(ARROW_X, 88, 64, TILE_H, 0x0000);
  gfx->fillRoundRect(ARROW_X, 2, 64, TILE_H, 8, 0x2945);
  gfx->fillRoundRect(ARROW_X, 88, 64, TILE_H, 8, 0x2945);
  gfx->fillTriangle(ARROW_X + 32, 22, ARROW_X + 14, 58, ARROW_X + 50, 58, 0xFFFF);
  gfx->fillTriangle(ARROW_X + 32, 150, ARROW_X + 14, 114, ARROW_X + 50, 114, 0xFFFF);
}
extern bool alertScreenDrawn;   // defined with Show_alerts below
void drawScreen() {
  if (anyAlertLatched()) { Show_alerts(); return; }
  if (serviceActive) { Show_service(); return; }
  alertScreenDrawn = false;   // tiles paint over alerts; next alert entry repaints full
  paintGaps();
  for (int i = 0; i < 4; i++) Show_tile(i);
  paintArrows();
  Serial.printf("page %d (%s)\n", page, pageNames[page]);
}

// TOC Alerts
// Alerts (Gary, Dec 25, 2026): time-based hysteresis. Crossing a
// threshold latches the alert and de-blanks; ACTIVE holds display
// on indefinitely; inactive stays shown until touched or blank
// timeout, then clears; re-crossing (even a moment) re-alerts.
// List up to 15, highlight one, scroll, touch elsewhere dismisses.
int alertHighlight = 0;
int alertWindowStart = 0;   // first shown row; scrolls like tile pages (Gary, Dec 26)
bool anyAlertLatched(void){
  for (int i=0;i<TILE_PAGES*4;i++) if (tiles[i].hiLatched||tiles[i].loLatched) return true;
  return false;
}
bool anyAlertActive(void){
  for (int i=0;i<TILE_PAGES*4;i++) if ((tiles[i].hiLatched&&tiles[i].hiActive)||(tiles[i].loLatched&&tiles[i].loActive)) return true;
  return false;
}
// Alert repaint cache (Gary, Dec 31, 2026): full fillScreen on
// every scroll tick flickered. First entry paints the whole red
// screen once; after that only rows whose visible text or
// highlight changed are repainted (row background + glyphs), so
// the screen is never blanked. drawScreen() clears the flag
// when it paints tiles over the alert screen.
bool alertScreenDrawn = false;
char alertRowText[4][14] = {};
bool alertRowHi[4] = {};
void Show_alerts(void){
  // Alert text larger + scrolling like tile names (Gary, Dec 31,
  // 2026): size 3 (was 2), 13 chars visible beside the arrows,
  // 4 rows; a longer line holds 4 s, scrolls 350 ms/char, holds
  // 1 s at the end, then returns - same cycle as tile line 1.
  // The Loop name-scroll repaint drives the motion.
  gfx->setTextWrap(false);
  if (!alertScreenDrawn) {
    gfx->fillScreen(0xF800);   // red alert screen (deck), first entry only
    gfx->setTextColor(0xFFFF);
    gfx->setTextSize(3); gfx->setCursor(8,6); gfx->print("ALERT");
    gfx->fillRoundRect(ARROW_X,2,64,TILE_H,8,0x2945);
    gfx->fillRoundRect(ARROW_X,88,64,TILE_H,8,0x2945);
    gfx->fillTriangle(ARROW_X+32,22,ARROW_X+14,58,ARROW_X+50,58,0xFFFF);
    gfx->fillTriangle(ARROW_X+32,150,ARROW_X+14,114,ARROW_X+50,114,0xFFFF);
    for (int r=0;r<4;r++){ alertRowText[r][0]='\0'; alertRowHi[r]=false; }
    alertScreenDrawn = true;
  }
  int total=0;
  for (int i=0;i<TILE_PAGES*4;i++){ if(tiles[i].hiLatched)total++; if(tiles[i].loLatched)total++; }
  if (alertHighlight >= total) alertHighlight = total ? total-1 : 0;
  if (alertHighlight < alertWindowStart) alertWindowStart = alertHighlight;
  if (alertHighlight > alertWindowStart + 3) alertWindowStart = alertHighlight - 3;
  char wantText[4][14] = {};
  bool wantHi[4] = {};
  int row=0, shown=0;
  for (int i=0;i<TILE_PAGES*4 && shown<15;i++){
    for(int dir=0;dir<2 && shown<15;dir++){
      Tile &t=tiles[i];
      bool latched = dir? t.loLatched : t.hiLatched;
      if(!latched) continue;
      if (shown >= alertWindowStart && row < 4) {
        bool active = dir? t.loActive : t.hiActive;
        char line[72];
        snprintf(line,sizeof(line),"%s %s %s %s%s",
                 t.customName[0] ? t.customName : t.name,
                 t.line2Text[0] ? t.line2Text : t.sub,
                 dir?"LOW":"HIGH", t.value, active?"":" (clear)");
        int len=(int)strlen(line), offset=0;
        if (len > 13) {
          int span=len-13;
          unsigned long cycle=5000UL+(unsigned long)span*350UL;
          unsigned long ph=millis()%cycle;
          if (ph>=4000UL && ph<4000UL+(unsigned long)span*350UL)
            offset=1+(int)((ph-4000UL)/350UL);
          else if (ph>=4000UL+(unsigned long)span*350UL)
            offset=span;
        }
        int c=0;
        for (;c<13 && line[offset+c];c++) wantText[row][c]=line[offset+c];
        wantText[row][c]='\0';
        wantHi[row] = (shown==alertHighlight);
        row++;
      }
      shown++;
    }
  }
  for (int r=0;r<4;r++){
    if (strcmp(wantText[r],alertRowText[r])==0 && wantHi[r]==alertRowHi[r]) continue;
    int y=42+r*32;
    gfx->fillRect(2,y-3,246,30,wantHi[r]?0xFFFF:0xF800);
    gfx->setTextColor(wantHi[r]?0xF800:0xFFFF);
    gfx->setTextSize(3); gfx->setCursor(8,y);
    gfx->print(wantText[r]);
    strcpy(alertRowText[r],wantText[r]);
    alertRowHi[r]=wantHi[r];
  }
}
void alertDismissHighlighted(void){
  int shown=0;
  for (int i=0;i<TILE_PAGES*4;i++){
    for(int dir=0;dir<2;dir++){
      Tile &t=tiles[i];
      bool &latched = dir? t.loLatched : t.hiLatched;
      if(!latched) continue;
      if(shown==alertHighlight){
        bool &active = dir? t.loActive : t.hiActive;
        bool &supp = dir? t.loSuppressed : t.hiSuppressed;
        supp = active; latched=false; active=false;
        Serial.printf("alert dismissed tile %d %s\n",i,dir?"LOW":"HIGH");
        if(alertHighlight>0) alertHighlight--;
        if(anyAlertLatched()) Show_alerts(); else drawScreen();
        return;
      }
      shown++;
    }
  }
}
void alertScroll(int dir){
  int count=0; for(int i=0;i<TILE_PAGES*4;i++){ if(tiles[i].hiLatched)count++; if(tiles[i].loLatched)count++; }
  if(count) alertHighlight=(alertHighlight+dir+count)%count;   // wraps, window follows in Show_alerts
  Show_alerts();
}
void alertEvaluateDir(int ti, int dir){
  Tile &t=tiles[ti];
  bool beyond = dir ? (t.alertLo>=0 && t.lastNumeric<t.alertLo)
                    : (t.alertHi>=0 && t.lastNumeric>t.alertHi);
  bool &latched = dir? t.loLatched : t.hiLatched;
  bool &active = dir? t.loActive : t.hiActive;
  bool &supp = dir? t.loSuppressed : t.hiSuppressed;
  unsigned long &inactiveMs = dir? t.loInactiveMs : t.hiInactiveMs;
  if(!beyond) supp=false;
  if(beyond && supp) return;
  if(beyond && !latched){
    latched=true; active=true; inactiveMs=0;
    Serial.printf("ALERT tile %d %s %s value %d\n",ti,t.name,dir?"LOW":"HIGH",t.lastNumeric);
    screenOn=true; setBacklight(true); lastActivityMs=millis(); Show_alerts();
  } else if(beyond){ active=true; inactiveMs=0; if(anyAlertLatched()) Show_alerts(); }
  else if(latched && active){
    active=false; inactiveMs=millis();
    Serial.printf("alert inactive tile %d %s (latched)\n",ti,dir?"LOW":"HIGH");
    Show_alerts();
  }
}
void alertEvaluate(int ti){ alertEvaluateDir(ti,0); alertEvaluateDir(ti,1); }
// Threshold persistence + configurator set (Gary, Dec 25, 2026):
// directed SET_ALERT_08 (F2 page): tile, hi int16 LE, lo int16 LE (-1 none).
// Tile byte is 0-based internally = endpoint-index - 1
// (Dec 28, 2026: Tile1.1 is AA/1, alert tile 0 - the alert byte
// is unchanged by the endpoint-command ruling);
// DISMISS_ALERT_05 and the
// ALERT_STATE_08 broadcast use the same 0-based tile index.
void alertSave(void){
  Preferences prefs; prefs.begin("what-alerts", false);
  for(int i=0;i<TILE_PAGES*4;i++){
    char k[8]; snprintf(k,sizeof(k),"hi%d",i); prefs.putShort(k,tiles[i].alertHi);
    snprintf(k,sizeof(k),"lo%d",i); prefs.putShort(k,tiles[i].alertLo);
    snprintf(k,sizeof(k),"mode%d",i); prefs.putUChar(k,tiles[i].tileMode);
    snprintf(k,sizeof(k),"step%d",i); prefs.putUChar(k,tiles[i].stepPercent);
    snprintf(k,sizeof(k),"name%d",i); prefs.putString(k,tiles[i].customName);
    snprintf(k,sizeof(k),"fmt%d",i); prefs.putUChar(k,tiles[i].valueFormat);
    snprintf(k,sizeof(k),"unit%d",i); prefs.putString(k,tiles[i].unitText);
    snprintf(k,sizeof(k),"line2%d",i); prefs.putString(k,tiles[i].line2Text);
  }
  prefs.end();
}
void alertLoad(void){
  Preferences prefs; prefs.begin("what-alerts", true);
  for(int i=0;i<TILE_PAGES*4;i++){
    char k[8]; snprintf(k,sizeof(k),"hi%d",i); tiles[i].alertHi=prefs.getShort(k,-1);
    snprintf(k,sizeof(k),"lo%d",i); tiles[i].alertLo=prefs.getShort(k,-1);
    snprintf(k,sizeof(k),"mode%d",i); tiles[i].tileMode=prefs.getUChar(k,0);
    snprintf(k,sizeof(k),"step%d",i); tiles[i].stepPercent=prefs.getUChar(k,10);
    if(tiles[i].stepPercent<1||tiles[i].stepPercent>100) tiles[i].stepPercent=10;
    if(tiles[i].tileMode>3) tiles[i].tileMode=0;
    snprintf(k,sizeof(k),"name%d",i); prefs.getString(k,tiles[i].customName,sizeof(tiles[i].customName));
    snprintf(k,sizeof(k),"fmt%d",i); tiles[i].valueFormat=prefs.getUChar(k,0);
    if(tiles[i].valueFormat>4) tiles[i].valueFormat=0;
    snprintf(k,sizeof(k),"unit%d",i); prefs.getString(k,tiles[i].unitText,sizeof(tiles[i].unitText));
    snprintf(k,sizeof(k),"line2%d",i); prefs.getString(k,tiles[i].line2Text,sizeof(tiles[i].line2Text));
    if(tiles[i].alertHi>=0||tiles[i].alertLo>=0)
      Serial.printf("alert tile %d hi %d lo %d (stored)\n",i,tiles[i].alertHi,tiles[i].alertLo);
  }
  prefs.end();
}
void alertBroadcast(void){
  if (mySourceAddress >= 0xFFFF) return;
  for(int i=0;i<TILE_PAGES*4;i++) for(int dir=0;dir<2;dir++){
    Tile &t=tiles[i];
    bool latched=dir?t.loLatched:t.hiLatched;
    bool active=dir?t.loActive:t.hiActive;
    bool supp=dir?t.loSuppressed:t.hiSuppressed;
    uint8_t state = supp?3:(latched?(active?1:2):0);
    if(!state) continue;
    uint8_t data[5]={(uint8_t)i,(uint8_t)dir,state,
      (uint8_t)(t.lastNumeric&0xFF),(uint8_t)((t.lastNumeric>>8)&0xFF)};
    WHAT_TxAddBroadcast(ALERT_STATE_08,data,5);
  }
}
void Loop_Alerts(void){
  static unsigned long _alertBcMs=0;
  if(millis()-_alertBcMs>10000UL){ _alertBcMs=millis(); alertBroadcast(); }
  if (anyAlertActive()) {   // ACTIVE holds display on + de-blanks
    if (!screenOn) { screenOn=true; setBacklight(true); Show_alerts();
      Serial.println(F("alert woke display")); }
    lastActivityMs = millis();
  }
  // Inactive latched alerts clear after blank timeout (Gary rule 2/4).
  bool changed=false;
  for(int i=0;i<TILE_PAGES*4;i++){
    Tile &t=tiles[i];
    if(t.hiLatched && !t.hiActive && t.hiInactiveMs && blankAfterMs() && millis()-t.hiInactiveMs>blankAfterMs()){
      t.hiLatched=false; changed=true; Serial.printf("alert HIGH cleared by blank timeout tile %d\n",i);
    }
    if(t.loLatched && !t.loActive && t.loInactiveMs && blankAfterMs() && millis()-t.loInactiveMs>blankAfterMs()){
      t.loLatched=false; changed=true; Serial.printf("alert LOW cleared by blank timeout tile %d\n",i);
    }
  }
  if(changed){ if(anyAlertLatched()) Show_alerts(); else if(screenOn) drawScreen(); }
}

void setBacklight(bool on) {
  digitalWrite(LCD_BL, on ? HIGH : LOW);   // proven on touch glass Dec 27
}

// TOC Handle button
// btn_TilePress: generic tile callback - commands the tile and
// force-broadcasts known tile values. Touch/serial presses only
// for a tile on the displayed page (visibility rule, Gary Dec 23:
// a button not visible is not touchable); serial 1-8 bench presses
// bypass page visibility.
void btn_TilePress(int tileIndex) {
  // Virtual button: digital press = opposite of actual; analog
  // press steps from actual/pending (below). The
  // broadcast is CMD_VIRT_AI_04 channel tile+1 percent from this device
  // (Dec 28, 2026 redesign; was a physical PWM command); followers
  // gate on their link tables (follower entry adopts the tile source; tile follows actual state for feedback).
  Tile &t = tiles[tileIndex];
// TOC Analog tiles
  // Gary Dec 29, 2026: mode 0 digital opposite-of-actual; 1/3 step
  // up, 2 steps down, by stepPercent. Base: pending if <5 s old and
  // not stale-resynced, else actual if heard, else retained
  // sendValue (0 at boot, pre-refollow value after refollow). Mode 3 is
  // tap + / hold - on TouchMini, + only on DisplayMini.
  // Broadcast CMD_VIRT_AI percent clamped 0..100 (existing path).
  tileResyncStale(t);   // stranded commanded yields to actual (Gary, Dec 31, 2026)
  bool pendingFresh = t.pendingActive && (millis() - t.pendingMs < 5000UL);
  uint8_t base = pendingFresh ? t.pendingValue
               : (t.haveActual ? t.actualValue : t.sendValue);
  int next;
  if (t.tileMode == 1 || t.tileMode == 3) next = (int)base + t.stepPercent;
  else if (t.tileMode == 2) next = (int)base - t.stepPercent;
  else next = (base >= 50) ? 0 : 100;
  if (next < 0) next = 0;
  if (next > 100) next = 100;
  t.sendValue = (uint8_t)next;
  t.pendingValue = t.sendValue; t.pendingActive = true; t.pendingMs = millis(); t.sendKnown = true;
  Serial.printf("tile %d press (%s) -> send %u%%\n", tileIndex, t.name, t.sendValue);
  broadcastVirtualButtons(true, tileIndex);
}
// btn_hitTest: edge primitive for the future touch panel - given a
// touch point, return the displayed-page slot hit, or -1. Uses
// tileGeometry, the same coordinates Show_tile paints.
int btn_hitTest(int tx, int ty) {
  for (int i = 0; i < 4; i++) {
    int x, y; tileGeometry(i, &x, &y);
    if (tx >= x && tx < x + TILE_W && ty >= y && ty < y + TILE_H) return i;
  }
  return -1;
}
void alertDismissHighlighted(void);   // defined in Alerts
// Analog mode 3 single-tile (Gary Dec 29, 2026): tap = +, hold
// 700 ms = -. Tap is deferred until release/hold decides.
static int analogHoldTile = -1;
static unsigned long analogHoldMs = 0;
static bool analogHoldFired = false;
void Loop_AnalogHold(void){
  if (analogHoldTile < 0) return;
  int mx, my;
  bool down = screenOn && readTouch(mx, my, true);
  if (down && !analogHoldFired && millis() - analogHoldMs >= 700UL) {
    analogHoldFired = true;
    Tile &t = tiles[analogHoldTile];
    uint8_t savedMode = t.tileMode; t.tileMode = 2;   // decrement once
    btn_TilePress(analogHoldTile);
    t.tileMode = savedMode;
    Serial.printf("tile %d hold -> analog -\n", analogHoldTile);
  }
  if (!down) {
    if (!analogHoldFired) btn_TilePress(analogHoldTile);   // tap = +
    analogHoldTile = -1; analogHoldFired = false;
  }
}
void networkPress(void);              // defined in Virtual button
// TOC Handle touch
// One tap, one action, visible page only (Gary, Dec 23, 2026).
// Alerts own the screen: arrows scroll, any other touch dismisses
// the highlighted alert (Gary rule 6, Dec 25, 2026).
void handleTouch(int tx, int ty) {
  lastActivityMs = millis();
  if (serviceActive) return;   // Loop_Service polls level: hold/flash/second-touch
  if (anyAlertLatched()) {
    if (tx >= ARROW_X) alertScroll(ty < 86 ? -1 : 1);
    else alertDismissHighlighted();
    return;
  }
  if (tx >= ARROW_X) {
    page = (ty < 86) ? (page + 2) % 3 : (page + 1) % 3;   // wrap
    drawScreen();
    return;
  }
  int idx = btn_hitTest(tx, ty);
  if (idx < 0) return;
  Serial.printf("touch tile page %d idx %d\n", page, idx);
  if (page < TILE_PAGES) {
    int ti = page * 4 + idx;
    if (tiles[ti].tileMode == 3) { analogHoldTile = ti; analogHoldMs = millis(); analogHoldFired = false; }
    else if (tiles[ti].onPress) tiles[ti].onPress(ti);
  } else if (idx == SETTINGS_IDX_NETWORK) {
    // Network tile: Loop_Service polls level - lift <5 s = 800 ms
    // network press, hold 5 s = service page (Gary Dec 28, 2026).
  } else if (idx == SETTINGS_IDX_BLANK) {
    blankChoice = (blankChoice + 1) % 6;
    Preferences prefs; prefs.begin("what-touch", false);
    prefs.putUChar("blankChoice", blankChoice); prefs.end();
    Serial.printf("blank timeout %s (stored)\n", blankChoiceLabels[blankChoice]);
    drawScreen();
  } else if (idx == SETTINGS_IDX_FOURTH) {
    rotated180 = !rotated180;
    gfx->setRotation(rotated180 ? 3 : 1);
    Preferences prefs; prefs.begin("what-touch", false);
    prefs.putBool("rot180", rotated180); prefs.end();
    Serial.printf("rotate %s (stored)\n", rotated180 ? "180" : "0");
    drawScreen();
  } else {
    Serial.printf("settings tile %d (%s): not built yet\n", idx, settingsTiles[idx].name);
  }
}
// TOC Touch read (AXS5106L)
// Proven Dec 27, 2026: mx=rawY, my=rawX; rotate flips both.
bool readTouch(int &mx, int &my, bool quiet = false) {
  uint8_t data[14];
  Wire.beginTransmission(TP_ADDR);
  Wire.write(0x01);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint8_t)TP_ADDR, (uint8_t)14) != 14) return false;
  for (int i = 0; i < 14; i++) data[i] = Wire.read();
  if (data[1] == 0) return false;
  int rawX = ((data[2] & 0x0F) << 8) | data[3];
  int rawY = ((data[4] & 0x0F) << 8) | data[5];
  mx = rawY;
  my = rawX;
  if (rotated180) { mx = 319 - mx; my = 171 - my; }
  if (!quiet) Serial.printf("touch raw (%d,%d) mapped (%d,%d)\n", rawX, rawY, mx, my);
  return (mx >= 0 && mx < 320 && my >= 0 && my < 172);
}


// TOC Service page
// Gary Dec 28, 2026: boot-touch window removed. Hold the Network
// tile 5 s on Settings (screen on, no alert latched) -> service
// page OUTSIDE the page rotation (alert screen outranks service):
// Make Preemie / Make Replacement / Normal Operation. 30 s
// untouched returns to normal. Full Link is NOT a display option.
// Make Preemie/Replacement mirror the library reset ritual on the
// tile itself: press/hold flashes red/white/blue/green, release
// fast-green-blinks (armed), second touch executes. The gesture
// feeds gblMailbox.networkButton, so the library abandon
// handshake (bounded retries, wipe incl. link table, whoami
// survives) is the mechanism - no parallel path. Replacement is
// a full feature even as a member: abandon, then an NVS flag
// consumed at boot declares replace intent, comes up white.
#define APP_LINK_ENTRIES 32
static WHAT_LinkEntry appLinkTable[APP_LINK_ENTRIES];
bool svcButtonDown = false;          // service gesture -> networkButton
static int svcReturnPage = 0;
static unsigned long svcLastTouchMs = 0;
static uint8_t svcAction = 0;        // 0 none, 1 preemie, 2 replacement
static uint8_t svcPhase = 0;         // 0 idle, 1 holding, 2 armed, 3 executing
static unsigned long svcPhaseMs = 0;
static unsigned long svcSuppressUntil = 0;
static bool svcFingerDown = false;
static int svcFingerIdx = -1;
static unsigned long svcFingerMs = 0;
static bool svcNetHoldFired = false;
static uint8_t svcPendingReboot = 0; // action awaiting preemie state
void networkPress(void);             // defined in Virtual button

static const char *svcNames[4] = {"Make", "Make", "Normal", "Service"};
static const char *svcSub[4] = {"Preemie", "Replacement", "Operation", "hold 5s = here"};
void Show_service(void) {
  alertScreenDrawn = false;   // service paints over alerts
  paintGaps();
  gfx->fillRect(ARROW_X, 0, 66, 172, 0x0000);   // no arrows on service page
  static const uint16_t flashCols[4] = {0xF800, 0xFFFF, 0x001F, 0x07E0};
  for (int i = 0; i < 4; i++) {
    int x, y; tileGeometry(i, &x, &y);
    uint16_t bg = (i == 2) ? 0x2544 : (i == 3) ? 0x2945 : 0x19A7;
    if (svcPhase == 1 && svcAction == i + 1)
      bg = flashCols[(millis() / 250) % 4];            // red/white/blue/green
    if (svcPhase == 2 && svcAction == i + 1)
      bg = ((millis() / 150) % 2) ? 0x07E0 : 0x2104;   // fast green blink
    if (svcPhase == 3 && svcAction == i + 1) bg = 0x07E0;
    uint16_t fg = (bg == 0xFFFF) ? 0x0000 : 0xFFFF;
    // Corner-only clear (Gary, Dec 31, 2026): whole-tile black
    // bbox before repaint flickered on scroll ticks.
    gfx->fillRect(x, y, 8, 8, 0x0000); gfx->fillRect(x + TILE_W - 8, y, 8, 8, 0x0000);
    gfx->fillRect(x, y + TILE_H - 8, 8, 8, 0x0000); gfx->fillRect(x + TILE_W - 8, y + TILE_H - 8, 8, 8, 0x0000);
    gfx->fillRoundRect(x, y, TILE_W, TILE_H, 8, bg);
    gfx->setTextWrap(false); gfx->setTextColor(fg); gfx->setTextSize(2);
    gfx->setCursor(x + 8, y + 8);  gfx->print(svcNames[i]);
    gfx->setCursor(x + 8, y + 26); gfx->print(svcSub[i]);
    gfx->setTextSize(2); gfx->setCursor(x + 8, y + 52);
    if (svcPhase == 1 && svcAction == i + 1) gfx->print("release..");
    else if (svcPhase == 2 && svcAction == i + 1) gfx->print("touch again");
    else if (svcPhase == 3 && svcAction == i + 1) gfx->print("working..");
  }
}
static void svcEnter(void) {
  svcReturnPage = page; serviceActive = true;
  svcAction = 0; svcPhase = 0; svcLastTouchMs = millis();
  lastActivityMs = millis();
  Serial.println(F("service: page open (30 s untouched timeout)"));
  drawScreen();
}
static void svcExit(const char *why) {
  serviceActive = false; svcAction = 0; svcPhase = 0; svcButtonDown = false;
  page = svcReturnPage; lastActivityMs = millis();
  Serial.printf("service: exit (%s) -> page %d\n", why, page);
  drawScreen();
}
static void svcEraseFollowerLinks(void) {
  int n = 0;
  for (int e = 0; e < APP_LINK_ENTRIES; e++) {
    WHAT_LinkEntry &en = appLinkTable[e];
    if (en.source != 0xFFFF &&
        WHAT_LinkRemove(en.endpointCommand, en.endpointIndex, en.source, en.command, en.channel)) n++;
  }
  Serial.printf("service: erased %d follower link(s)\n", n);
}
static void svcFinishReboot(uint8_t action) {
  if (action == 2) {
    Preferences prefs; prefs.begin("what-touch", false);
    prefs.putBool("svcReplace", true); prefs.end();
    Serial.println(F("service: replacement flag stored - rebooting white"));
  } else {
    Serial.println(F("service: rebooting as preemie, follower links erased"));
  }
  Serial.flush(); delay(100); ESP.restart();
}
static void svcExecute(void) {
  // Second touch: button press completes the library ritual
  // (member) or executes directly (already preemie).
  svcPhase = 3; svcPhaseMs = millis(); Show_service();
  if (mySourceAddress < 0xFFFF) {
    svcButtonDown = true;             // second press: abandon handshake
    svcPendingReboot = svcAction;
    Serial.printf("service: %s confirmed - abandon handshake running\n",
                  svcAction == 2 ? "Make Replacement" : "Make Preemie");
  } else {
    svcEraseFollowerLinks();               // preemie: follower links still erased
    svcFinishReboot(svcAction);
  }
}
void Loop_Service(void) {
  unsigned long now = millis();
  // Pending reboot: library wipe done when address is preemie again.
  if (svcPendingReboot && mySourceAddress >= 0xFFFF) {
    uint8_t a = svcPendingReboot; svcPendingReboot = 0;
    svcButtonDown = false;
    Serial.println(F("service: abandon complete, preemie restored"));
    svcFinishReboot(a);
  }
  if (svcPhase == 3 && now - svcPhaseMs > 15000UL) {
    svcPendingReboot = 0; svcButtonDown = false;
    svcExit("execute timeout - check network state");
    return;
  }
  // Level poll (never IRQ edge) at ~50 ms: hold timing lives here.
  static unsigned long lastPollMs = 0;
  if (now - lastPollMs < 50UL) {
    if (serviceActive && (svcPhase == 1 || svcPhase == 2)) Show_service();
    return;
  }
  lastPollMs = now;
  int mx, my;
  bool down = screenOn && !anyAlertLatched() && readTouch(mx, my, true);
  int idx = down ? btn_hitTest(mx, my) : -1;
  if (down) { lastActivityMs = now; if (serviceActive) svcLastTouchMs = now; }

  if (!serviceActive) {
    // Network tile (Settings slot SETTINGS_IDX_NETWORK): lift <5 s = normal 800 ms
    // press; hold 5 s = service page. Other pages: no gesture.
    if (down && page == 2 && idx == SETTINGS_IDX_NETWORK) {
      if (!svcFingerDown) { svcFingerDown = true; svcFingerIdx = 2; svcFingerMs = now; svcNetHoldFired = false; }
      else if (!svcNetHoldFired && now - svcFingerMs >= 5000UL) {
        svcNetHoldFired = true; svcSuppressUntil = now + 1000;
        Serial.println(F("service: Network held 5 s"));
        svcEnter();
      }
    } else {
      if (svcFingerDown && !svcNetHoldFired && page == 2) {
        Serial.println(F("service: Network tap -> network press"));
        networkPress();
      }
      svcFingerDown = false; svcFingerIdx = -1;
    }
    return;
  }

  // Service page active.
  if (svcPhase == 0 && now - svcLastTouchMs > 30000UL) { svcExit("30 s untouched"); return; }
  if (svcPhase == 2 && now - svcPhaseMs > 10000UL) {
    svcButtonDown = false; svcAction = 0; svcPhase = 0;
    Serial.println(F("service: armed wait expired - back to choices"));
    Show_service(); return;
  }
  if (down && !svcFingerDown) {
    svcFingerDown = true; svcFingerIdx = idx;
    if (svcPhase == 2 && idx == svcAction - 1) { svcExecute(); return; }
    if (svcPhase == 0 && (idx == 0 || idx == 1)) {
      svcAction = (uint8_t)(idx + 1); svcPhase = 1; svcPhaseMs = now;
      if (mySourceAddress < 0xFFFF) {
        WHAT_RequestPreemieReset();   // arm library ritual
        svcButtonDown = true;         // hold = ritual first press
      }
      Serial.printf("service: holding %s - flashing, release to arm\n",
                    svcAction == 2 ? "Make Replacement" : "Make Preemie");
      Show_service();
    } else if (svcPhase == 0 && idx == 2) {
      svcExit("Normal Operation");
    }
  } else if (!down && svcFingerDown) {
    svcFingerDown = false; svcSuppressUntil = now + 500;
    if (svcPhase == 1) {
      // Gary Dec 28, 2026: armed 10 s window starts HERE, on release -
      // never at hold start. Library timer2 now does the same.
      svcPhase = 2; svcPhaseMs = now; svcButtonDown = false;  // release arms
      Serial.println(F("service: released - fast green blink, touch again to confirm"));
      Show_service();
    }
  }
  if (svcPhase == 1 || svcPhase == 2) Show_service();   // flash/blink repaint
}

// TOC WHAT member
// No aura here, so no entry is ever an aura entry; the helper keeps
// the tile scans identical to DisplayMini.
static bool isAuraEntry(uint8_t, uint8_t, uint16_t, uint8_t) { return false; }

// Named commands (0x00..0x08) are words, not ability families:
// source FFFE (ANY) must never reach the glass (Gary, Dec 28, 2026).
static bool isNamedCommand(uint16_t c){ return c <= ARRIVE_FROM_VACATION_02; }
static const char *namedCommandName(uint16_t c){
  static const char *names[] = {"Good Morning","Goodnight","I Arrived","I'm Leaving",
    "Everyone Leaving","Away X Hours","Away X Days","Leave Vacation","Arrive Vacation"};
  return isNamedCommand(c) ? names[c] : "";
}
bool App_ValidateLinkEntry(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t, uint16_t _command, uint8_t _channel, uint8_t)
{
  // Tiles are CMD_VIRT_DISP_04 (AA) index 1..8: Tile1.1 = AA/1.
  // A tile may follow any ability family, physical or virtual,
  // command or reply (7x/8x/Ax/Bx): percent/state, tmptr, RGB, AI.
  if ((_endpointCommand == CMD_VIRT_DISP_04) &&
      (_endpointIndex >= 1) && (_endpointIndex <= TILE_PAGES * 4)) {
    return WHAT_CMD_IS_FAMILY(_command) || (_command <= ARRIVE_FROM_VACATION_02) ||
           (_command == SET_SETTING_VALUE_06);   // Named commands; FB01 defined-setting value stream, channel = setting id (Gary, Dec 29, 2026).
  }
  return false;
}
// Analog sync (Gary Dec 29, 2026): feedback matching commanded
// clears pending; stale feedback (<1.5 s, not yet our value) does
// not overwrite commanded; later differing feedback is another
// control intervening - resync send to actual.
static void tileSyncFeedback(Tile &tile){
  tile.sendKnown = true;   // feedback heard: sendValue now tracks a real actual (Gary, Dec 31, 2026)
  if (tile.pendingActive && tile.actualValue == tile.pendingValue) {
    tile.pendingActive = false; tile.sendValue = tile.actualValue;
  } else if (tile.pendingActive && millis() - tile.pendingMs < 1500UL) {
    // stale: keep commanded sendValue, actualValue already updated
  } else {
    tile.pendingActive = false; tile.sendValue = tile.actualValue;
  }
}
// Stale-commanded guard (Gary, Dec 31, 2026): Tile 1.3 Analog -
// stepped the FET to 50%, then Tile 1.1's periodic Virtual Analog
// rebroadcast reasserted its stranded commanded 100% and the PWM
// returned to 100. Differing feedback inside the 1.5 s stale window
// leaves sendValue commanded; if no later feedback resyncs it, the
// periodic (or next press-forced, all-tiles) broadcast must not
// reassert it. Commanded yields to actual when feedback heard AFTER
// the press still differs once the stale window has passed. No
// feedback after the press = commanded kept: rapid presses still
// accumulate and a missed press packet still heals on rebroadcast.
static void tileResyncStale(Tile &tile){
  if (!tile.haveActual || tile.sendValue == tile.actualValue) return;
  if (tile.pendingActive &&
      (tile.actualMs <= tile.pendingMs || millis() - tile.pendingMs < 1500UL))
    return;   // awaiting feedback, or still inside the stale window
  Serial.printf("tile resync stale send %u%% -> actual %u%%\n",
                tile.sendValue, tile.actualValue);
  tile.pendingActive = false; tile.sendValue = tile.actualValue;
}
// Value display format (Gary, Dec 30, 2026): defined setting per
// tile. Auto = as before (percent/ON-OFF/degF/volts/hex); Percent =
// monitored 0..100 with %; Raw = numeric as received (degF, AI
// centivolts, percent number) plus unit suffix; On/Off = nonzero;
// Hidden = blank. Unit suffix appends in Auto and Raw only.
static void formatTileValue(int ti){
  Tile &tile = tiles[ti];
  if (tile.valueFormat == 4) { tile.value[0] = 0; return; }
  if (tile.valueFormat == 3) {
    snprintf(tile.value, sizeof(tile.value), "%s", tile.lastNumeric ? "ON" : "OFF");
    return;
  }
  if (tile.valueFormat == 1) {
    int pct = tile.haveActual ? tile.actualValue
              : (tile.lastNumeric < 0 ? 0 : (tile.lastNumeric > 100 ? 100 : tile.lastNumeric));
    snprintf(tile.value, sizeof(tile.value), "%d%%", pct);
    return;
  }
  if (tile.valueFormat == 2) {
    snprintf(tile.value, sizeof(tile.value), "%d%s", tile.lastNumeric, tile.unitText);
    return;
  }
  uint16_t cmd = tile.followedCommand;
  uint8_t ability = isNamedCommand(cmd) ? 0xFF : WHAT_CMD_ABILITY(cmd);
  bool isPercent = (ability == ABILITY_TRIAC) || (ability == ABILITY_PWM) ||
                   (ability == ABILITY_FET_LOW) || (ability == ABILITY_FET_HI) ||
                   (ability == ABILITY_LED) ||
                   (cmd == CMD_VIRT_AI_04) || (cmd == RPLY_VIRT_AI_04);
  char base[16];
  if (isNamedCommand(cmd)) snprintf(base, sizeof(base), "%s", tile.lastRawValue ? "ON" : "OFF");
  else if (ability == ABILITY_TMPTR) snprintf(base, sizeof(base), "%dF", (int)(int8_t)tile.lastRawValue);
  else if (cmd == CMD_PHYS_AI_07 || cmd == RPLY_PHYS_AI_07)
    snprintf(base, sizeof(base), "%u.%02uV", (unsigned)(tile.lastRawValue / 100), (unsigned)(tile.lastRawValue % 100));
  else if (ability == ABILITY_RGB) snprintf(base, sizeof(base), "#%04X", (unsigned)tile.lastRawValue);
  else if (isPercent) snprintf(base, sizeof(base), "%u%%", (unsigned)tile.lastRawValue);
  else snprintf(base, sizeof(base), "%s", tile.lastRawValue ? "ON" : "OFF");
  snprintf(tile.value, sizeof(tile.value), "%s%s", base, tile.unitText);
}
void App_OnLinkMatch(uint8_t, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint16_t _value, uint8_t)
{
  if ((_endpointCommand == CMD_VIRT_DISP_04) &&
      (_endpointIndex >= 1) && (_endpointIndex <= TILE_PAGES * 4)) {
    int ti = _endpointIndex - 1;
    Tile &tile = tiles[ti];
    tile.following = true;
    tile.followedCommand = _command;
    tile.lastHeardMs = millis();      // freshness: every match refreshes
    bool isNamed = isNamedCommand(_command);
    tile.namedState = isNamed;   // named latches until opposite word; stream re-arms grey
    uint8_t ability = isNamed ? 0xFF : WHAT_CMD_ABILITY(_command);
    bool isReply = ((_command >> 4) == 0x8) || ((_command >> 4) == 0xB);
    // FET_LOW/FET_HI/LED replies carry percent duty, not boolean
    // (Gary Dec 30, 2026: treating FET 95% as boolean 100 made
    // Analog + step straight back to 100 after Analog - stepped down).
    bool isPercent = (ability == ABILITY_TRIAC) || (ability == ABILITY_PWM) ||
                     (ability == ABILITY_FET_LOW) || (ability == ABILITY_FET_HI) ||
                     (ability == ABILITY_LED) ||
                     (_command == CMD_VIRT_AI_04) || (_command == RPLY_VIRT_AI_04);
    if (isNamed) {   // seen=100, inverted entry delivers 0: sync press to actual
      tile.actualValue = _value ? 100 : 0; tile.haveActual = true; tile.actualMs = millis(); tileSyncFeedback(tile);
    }
    if (isReply && (isPercent || ability == ABILITY_DI || ability == ABILITY_DO ||
                    ability == ABILITY_LED || ability == ABILITY_FET_LOW ||
                    ability == ABILITY_FET_HI || ability == ABILITY_DISP)) {
      // Sync: sent value tracks the followed actual state, so a press means
      // the opposite of now. Unchanged rebroadcast has no vote at
      // adopt entries, so tracking cannot phantom-toggle. Physical
      // AI replies are centivolts, not percent, so they never sync.
      tile.actualValue = isPercent ? (uint8_t)min(_value, (uint16_t)100)
                                   : (_value ? 100 : 0);
      tile.haveActual = true; tile.actualMs = millis();
      tileSyncFeedback(tile);
    }
    tile.lastRawValue = _value;
    if (ability == ABILITY_TMPTR) tile.lastNumeric = (int)(int8_t)_value;
    else if (ability == ABILITY_RGB) { tile.rgbValue = _value; tile.lastNumeric = 0; }  // colour has no alert numeric
    else tile.lastNumeric = (int)_value;   // physical AI: centivolts (alert thresholds likewise)
    formatTileValue(ti);   // Auto/Percent/Raw/On-Off/Hidden + unit (Gary, Dec 30, 2026)
    Serial.printf("tile %d <- %04X cmd %02X ch %u val %u\n", ti, _source, _command, _channel, _value);
    if (ability != ABILITY_RGB) alertEvaluate(ti);
    if (!anyAlertLatched() && screenOn && page == ti / 4) Show_tile(ti % 4);
  }
}
// WHOAMI name cache (Dec 23, 2026): address -> name, learned by
// directed ask (WHAT_AskWhoami) and by watching directed
// SET_WHOAMI / REPLY_WHOAMI traffic to followed source devices on the tap
// (Gary, Dec 23: a rename sent to a linked device updates tiles).
#define NAME_CACHE_ENTRIES 16
struct NameEntry { uint16_t addr; char name[25]; unsigned long askedMs; uint8_t asks; };
static NameEntry nameCache[NAME_CACHE_ENTRIES];
const char *cachedName(uint16_t addr) {
  for (int i = 0; i < NAME_CACHE_ENTRIES; i++)
    if (nameCache[i].addr == addr && nameCache[i].name[0]) return nameCache[i].name;
  return nullptr;
}
void learnName(uint16_t addr, const char *name) {
  if (!name || !name[0]) return;
  int slot = -1;
  for (int i = 0; i < NAME_CACHE_ENTRIES; i++) {
    if (nameCache[i].addr == addr) { slot = i; break; }
    if (slot < 0 && nameCache[i].addr == 0) slot = i;
  }
  if (slot < 0) slot = 0;
  if (nameCache[slot].addr == addr && strcmp(nameCache[slot].name, name) == 0) return;
  nameCache[slot].addr = addr;
  snprintf(nameCache[slot].name, sizeof(nameCache[slot].name), "%s", name);
  Serial.printf("whoami %04X = %s\n", addr, name);
  // Refresh any visible tile following this source.
  for (int ti = 0; ti < TILE_PAGES * 4; ti++) {
    if (!tiles[ti].following) continue;
    for (int e = 0; e < APP_LINK_ENTRIES; e++) {
      if (appLinkTable[e].endpointCommand == CMD_VIRT_DISP_04 &&
          appLinkTable[e].endpointIndex == ti + 1 &&
          appLinkTable[e].source == addr &&
          !isAuraEntry(appLinkTable[e].endpointCommand, appLinkTable[e].endpointIndex,
                       appLinkTable[e].command,
                       appLinkTable[e].channel)) {
        snprintf(tiles[ti].name, sizeof(tiles[ti].name), "%s", name);
        if (screenOn && page == ti / 4) Show_tile(ti % 4);
        break;
      }
    }
  }
}
void App_OnWhoami(uint16_t source, const char *name) { learnName(source, name); }
bool isFollowedSource(uint16_t addr) {
  for (int e = 0; e < APP_LINK_ENTRIES; e++)
    if (appLinkTable[e].source == addr &&
        appLinkTable[e].endpointCommand == CMD_VIRT_DISP_04 &&
        appLinkTable[e].endpointIndex >= 1 &&
        appLinkTable[e].endpointIndex <= TILE_PAGES * 4 &&
        !isAuraEntry(appLinkTable[e].endpointCommand, appLinkTable[e].endpointIndex,
                       appLinkTable[e].command,
                     appLinkTable[e].channel)) return true;
  return false;
}
// Tap watch: directed rename/reply traffic involving linked
// devices. Payload: [0]=length [1]=block len [2..3]=MID [4..]=name.
void Loop_NameWatch(void) {
  while (gblTapRead != gblTapWrite) {
    WHAT_TapFrame &f = gblTapRing[gblTapRead];
    gblTapRead = (gblTapRead + 1) % WHAT_TAP_RING_DEPTH;
    if (f.length < 5) continue;
    uint16_t mid = ((uint16_t)f.payload[2] << 8) | f.payload[3];
    if (mid == DISMISS_ALERT_05 && f.destination == mySourceAddress && f.length >= 6) {
      int ti=f.payload[4], dir=f.payload[5];
      if(ti>=0 && ti<TILE_PAGES*4){
        Tile &t=tiles[ti];
        if(dir==0){ t.hiSuppressed=t.hiActive; t.hiLatched=false; t.hiActive=false; }
        else { t.loSuppressed=t.loActive; t.loLatched=false; t.loActive=false; }
        Serial.printf("alert dismissed tile %d %s (configurator)\n",ti,dir?"LOW":"HIGH");
        if(anyAlertLatched()) Show_alerts(); else if(screenOn) drawScreen();
        alertBroadcast();
      }
      continue;
    }
    if (mid == SET_ALERT_08 && f.destination == mySourceAddress && f.length >= 9) {
      int ti = f.payload[4];
      if (ti >= 0 && ti < TILE_PAGES * 4) {
        tiles[ti].alertHi = (int16_t)(f.payload[5] | (f.payload[6] << 8));
        tiles[ti].alertLo = (int16_t)(f.payload[7] | (f.payload[8] << 8));
        tiles[ti].hiSuppressed=false; tiles[ti].loSuppressed=false;
        alertSave();
        Serial.printf("alert set tile %d hi %d lo %d (configurator)\n", ti, tiles[ti].alertHi, tiles[ti].alertLo);
        alertEvaluate(ti);
      }
      continue;
    }
    char name[25]; int n = 0;
    for (int i = 4; i < f.length && n < 24 && f.payload[i]; i++) name[n++] = (char)f.payload[i];
    name[n] = 0;
    if (!n) continue;
    if (mid == SET_WHOAMI_03 && isFollowedSource(f.destination))
      learnName(f.destination, name);          // rename sent to a linked device
    else if (mid == REPLY_WHOAMI_03 && isFollowedSource(f.source))
      learnName(f.source, name);               // overheard reply/squawk
  }
}
// Ask followed sources we cannot name yet: once Alive, paced, few retries.
void Loop_NameAsk(void) {
  if (gblMailbox.networkState != WHAT_NET_ALIVE) return;
  static unsigned long lastAskMs = 0;
  unsigned long now = millis();
  if (now - lastAskMs < 700) return;
  for (int e = 0; e < APP_LINK_ENTRIES; e++) {
    uint16_t src = appLinkTable[e].source;
    if (src == 0xFFFF || src == 0xFFFE || appLinkTable[e].endpointCommand != CMD_VIRT_DISP_04 ||
        appLinkTable[e].endpointIndex < 1 ||
        appLinkTable[e].endpointIndex > TILE_PAGES * 4 ||
        isAuraEntry(appLinkTable[e].endpointCommand, appLinkTable[e].endpointIndex,
                       appLinkTable[e].command,
                    appLinkTable[e].channel)) continue;
    if (cachedName(src)) continue;
    int slot = -1;
    for (int i = 0; i < NAME_CACHE_ENTRIES; i++) {
      if (nameCache[i].addr == src) { slot = i; break; }
      if (slot < 0 && nameCache[i].addr == 0) slot = i;
    }
    if (slot < 0) return;
    if (nameCache[slot].addr != src) { nameCache[slot].addr = src; nameCache[slot].name[0] = 0; nameCache[slot].asks = 0; nameCache[slot].askedMs = 0; }
    if (nameCache[slot].asks >= 3) continue;
    if (now - nameCache[slot].askedMs < 3000) continue;
    nameCache[slot].askedMs = now; nameCache[slot].asks++;
    lastAskMs = now;
    Serial.printf("asking whoami %04X (try %u)\n", src, nameCache[slot].asks);
    WHAT_AskWhoami(src);
    return;   // one ask per pacing interval
  }
}

// Derive tile following/name from the link table (Dec 23, 2026):
// configurator-written entries are the truth; a tile with no entry
// is grey No Source. Name from WHOAMI cache / named word / Any
// Source / address; sub from channel or second named word; custom
// Name/Line 2 settings override display. Refollow resets heard/
// actual/send-known (retained sendValue stays off wire until sync).
// Called at setup and once a second, so configurator link/unlink
// shows live without reboot.
void refreshTileFollowers(void)
{
  static uint16_t prevSrc[TILE_PAGES*4], prevCmd[TILE_PAGES*4], prevCmd2[TILE_PAGES*4];
  static uint8_t prevChan[TILE_PAGES*4];
  for (int ti = 0; ti < TILE_PAGES * 4; ti++) {
    bool found = false; char wantName[28] = ""; char wantSub[12] = "";
    uint16_t sigSrc = 0xFFFF, sigCmd = 0, sigCmd2 = 0xFFFF; uint8_t sigChan = 0;
    for (int e = 0; e < APP_LINK_ENTRIES; e++) {
      WHAT_LinkEntry &en = appLinkTable[e];
      if (en.endpointCommand != CMD_VIRT_DISP_04 || en.endpointIndex != ti + 1 ||
          en.source == 0xFFFF ||
          isAuraEntry(en.endpointCommand, en.endpointIndex, en.command, en.channel)) continue;
      if (!found) {
        found = true; sigSrc = en.source; sigCmd = en.command; sigChan = en.channel;
        tiles[ti].followedCommand = en.command;
        if (isNamedCommand(en.command)) {
          snprintf(wantName, sizeof(wantName), "%s", namedCommandName(en.command));
          wantSub[0] = 0;   // no ch1: channel is meaningless for named words
        } else {
          const char *nm = (en.source == 0xFFFE) ? nullptr : cachedName(en.source);
          if (nm) snprintf(wantName, sizeof(wantName), "%s", nm);
          else if (en.source == 0xFFFE) snprintf(wantName, sizeof(wantName), "Any Source");
          else snprintf(wantName, sizeof(wantName), "%04X", en.source);
          snprintf(wantSub, sizeof(wantSub), "ch%u", en.channel);
        }
      } else if (isNamedCommand(en.command) && sigCmd2 == 0xFFFF) {
        sigCmd2 = en.command;   // second named word (e.g. Goodnight) on line 2
        snprintf(wantSub, sizeof(wantSub), "%s", namedCommandName(en.command));
      }
    }
    if (!found) tiles[ti].followedCommand = 0;
    bool sigChanged = (sigSrc != prevSrc[ti] || sigCmd != prevCmd[ti] ||
                       sigCmd2 != prevCmd2[ti] || sigChan != prevChan[ti]);
    if (found && (!tiles[ti].following || sigChanged)) {
      snprintf(tiles[ti].value, sizeof(tiles[ti].value), "--");   // grey until heard
      tiles[ti].lastHeardMs = 0; tiles[ti].haveActual = false; tiles[ti].namedState = false;
      tiles[ti].sendKnown = false; tiles[ti].pendingActive = false;   // (re)following: value unknown until feedback or press
      Serial.printf("tile %d following source %04X cmd %02X ch %u (%s)\n", ti, sigSrc, sigCmd, sigChan, wantName);
    }
    if (found && (strcmp(tiles[ti].name, wantName) || strcmp(tiles[ti].sub, wantSub))) {
      snprintf(tiles[ti].name, sizeof(tiles[ti].name), "%s", wantName);
      snprintf(tiles[ti].sub, sizeof(tiles[ti].sub), "%s", wantSub);
      if (screenOn && page == ti / 4) Show_tile(ti % 4);
    }
    if (!found && tiles[ti].following) {
      snprintf(tiles[ti].name, sizeof(tiles[ti].name), "No Source");
      tiles[ti].sub[0] = 0;
      snprintf(tiles[ti].value, sizeof(tiles[ti].value), "--");
      tiles[ti].lastHeardMs = 0; tiles[ti].namedState = false;
      Serial.printf("tile %d not following\n", ti);
    }
    prevSrc[ti]=sigSrc; prevCmd[ti]=sigCmd; prevCmd2[ti]=sigCmd2; prevChan[ti]=sigChan;
    if (found != tiles[ti].following) {
      tiles[ti].following = found;
      if (screenOn && page == ti / 4) Show_tile(ti % 4);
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

// TOC Virtual button
// Virtual button broadcasts (slice 4, Dec 23, 2026; Dec 28, 2026
// redesign): every KNOWN tile is a virtual source. Press/refresh
// sends CMD_VIRT_AI_04 channel tile+1 percent, plus RPLY_VIRT mirror
// of the family it follows. Unknown tiles (boot/refollow, no press or
// reply/named sync yet) send neither - except a heard TMPTR/RGB
// mirror may send alone. Known tiles with no source mirror as AI;
// unknown tiles with no source are silent. Max 8 + 8 blocks.
// Press packet carries ONLY the pressed tile; 10 s refresh
// announces every known tile (all synced by then). Declared as AI abilities so
// the configurator offers the tiles as sources a follower may follow.
void broadcastVirtualButtons(bool force, int pressedTile) {
  if (mySourceAddress >= 0xFFFF) return;   // not joined: stay silent
  static unsigned long lastSendMs = 0;
  unsigned long now = millis();
  if (!force && now - lastSendMs < 10000UL) return;
  lastSendMs = now;
  // Resync every tile first: a stranded commanded value on a sibling
  // tile is the Dec 31 override vector.
  for (int i = 0; i < TILE_PAGES * 4; i++) tileResyncStale(tiles[i]);
  // Press packet carries ONLY the pressed tile (Gary, Dec 31, 2026):
  // a sibling analog tile's sendValue merely tracks feedback, so in
  // an all-tiles press packet its previous-actual value (90%) rode
  // after the pressed tile's new value (100%), counted as a changed
  // vote at the output, and overwrote it - then unchanged rebroadcasts
  // never restored 100, so Analog+ stopped at 90. The 10 s refresh
  // still announces every tile, by then all synced to the same actual.
  // Pre-buffer (Gary, Dec 23, 2026): cram selected known tiles; overflow
  // sends and starts fresh. Press flushes now; refresh drains paced.
  for (int i = 0; i < TILE_PAGES * 4; i++) {
    if (force && pressedTile >= 0 && i != pressedTile) continue;
    uint8_t channel = (uint8_t)(i + 1);   // tile virtual channel 1..8
    uint8_t ability = WHAT_CMD_IS_FAMILY(tiles[i].followedCommand)
                        ? WHAT_CMD_ABILITY(tiles[i].followedCommand)
                        : ABILITY_AI;
    // Boot/refollow: sendValue is unknown (0 at boot, retained across
    // refollow), not a command - announcing 0 drove COM5 to 0% on
    // power cycle before its reply was adopted (Gary, Dec 31, 2026).
    // Silent until press or reply/named sync; command-family
    // feedback alone does not make it known.
    // TMPTR/RGB mirrors carry heard data, known once heard.
    bool mirrorKnown = (ability == ABILITY_TMPTR || ability == ABILITY_RGB)
                         ? (tiles[i].lastHeardMs != 0) : tiles[i].sendKnown;
    if (!tiles[i].sendKnown && !mirrorKnown) continue;
    if (tiles[i].sendKnown)
      WHAT_TxAddBroadcastByte(CMD_VIRT_AI_04, channel, tiles[i].sendValue);
    if (!mirrorKnown) continue;
    switch (ability) {
      case ABILITY_TMPTR:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_TMPTR_04, channel,
                                (uint8_t)(int8_t)tiles[i].lastNumeric); break;
      case ABILITY_DI:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_DI_04, channel, tiles[i].sendValue); break;
      case ABILITY_DO:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_DO_04, channel, tiles[i].sendValue); break;
      case ABILITY_LED:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_LED_04, channel, tiles[i].sendValue); break;
      case ABILITY_RGB: {
        uint8_t data[3] = {channel, (uint8_t)(tiles[i].rgbValue & 0xFF),
                           (uint8_t)(tiles[i].rgbValue >> 8)};
        WHAT_TxAddBroadcast(RPLY_VIRT_RGB_05, data, 3); break;
      }
      case ABILITY_FET_LOW:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_FET_LOW_04, channel, tiles[i].sendValue); break;
      case ABILITY_FET_HI:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_FET_HI_04, channel, tiles[i].sendValue); break;
      case ABILITY_TRIAC:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_TRIAC_04, channel, tiles[i].sendValue); break;
      case ABILITY_PWM:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_PWM_04, channel, tiles[i].sendValue); break;
      case ABILITY_DISP:
        WHAT_TxAddBroadcastByte(RPLY_VIRT_DISP_04, channel, tiles[i].sendValue); break;
      default:   // ABILITY_AI
        WHAT_TxAddBroadcastByte(RPLY_VIRT_AI_04, channel, tiles[i].sendValue); break;
    }
  }
  if (force) WHAT_TxFlush();
  if (force) Serial.println(F("virtual buttons broadcast"));
}
// gblVirtualButtonDown is library-owned (Jan 1, 2027).
void networkPress(void);   // fwd: press state lives below
static unsigned long _pressUntil = 0;
void networkPress(void) {
  gblVirtualButtonDown = true;
  _pressUntil = millis() + 800;
  Serial.println(F("Network press (800 ms)"));
}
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
      networkPress();
    } else if (c >= '1' && c <= '8') {
      int ti = c - '1';
      if (ti < TILE_PAGES * 4 && tiles[ti].onPress) tiles[ti].onPress(ti);
    } else if (c == '+') {
      tiles[0].alertHi = 50; alertSave(); Serial.println(F("alert: tile0 hi=50 (bench, stored)"));
      alertEvaluate(0);
    } else if (c == '-') {
      tiles[0].alertHi = -1; alertSave(); tiles[0].hiLatched=false; tiles[0].loLatched=false;
      Serial.println(F("alert: tile0 cleared (bench)")); if(screenOn) drawScreen();
    } else if (c == 'd' || c == 'D') {
      if (anyAlertLatched()) alertDismissHighlighted();
    } else if (c == 'u' || c == 'U') {
      if (anyAlertLatched()) alertScroll(-1);
    } else if (c == 'j' || c == 'J') {
      if (anyAlertLatched()) alertScroll(1);
    } else if (c == 'h' || c == 'H' || c == '?') {
      Serial.println(F("a=abandon x=replace n=network 1-8=tile +=alert hi50 tile0 -=clear d=dismiss u/j=scroll h=help"));
    }
  }
  gblMailbox.networkButton = gblVirtualButtonDown || svcButtonDown;
}


// TOC Defined settings
// Tile mode/step/name/value-format/unit/line-2 are FA/FB defined
// settings (Gary, Dec 29-31, 2026), not library commands: id 1+i*2 = Tile
// mode (choice), id 2+i*2 = Tile step % (step-value 1..100),
// id 17+i = Tile name (text, empty = WHOAMI/No Source default),
// id 25+i = Tile value format (choice Auto/Percent/Raw/On-Off/
// Hidden), id 33+i = Tile unit suffix (text), id 41+i = Tile
// line 2 text (empty = default ch<channel>). Configurator renders
// generic controls from these declarations; values persist in
// what-alerts NVS.
static char tileSettingNames[TILE_PAGES * 4][6][16];
static const char * const tileModeChoices[4] =
  { "Digital toggle", "Analog +", "Analog -", "Tap + / hold -" };
static const char * const tileValueChoices[5] =
  { "Auto", "Percent", "Raw", "On/Off", "Hidden" };
void App_OnSetting(uint8_t id, int16_t value, const char *text) {
  int ti;
  if (id >= 1 && id <= TILE_PAGES * 8) {
    ti = (id - 1) / 2;
    if (id % 2 == 1) tiles[ti].tileMode = (value >= 0 && value <= 3) ? (uint8_t)value : 0;
    else tiles[ti].stepPercent = (value >= 1 && value <= 100) ? (uint8_t)value : 10;
    tiles[ti].pendingActive = false;
  } else if (id >= 17 && id < 17 + TILE_PAGES * 4) {
    ti = id - 17;
    snprintf(tiles[ti].customName, sizeof(tiles[ti].customName), "%s", text ? text : "");
  } else if (id >= 25 && id < 25 + TILE_PAGES * 4) {
    ti = id - 25;
    tiles[ti].valueFormat = (value >= 0 && value <= 4) ? (uint8_t)value : 0;
    formatTileValue(ti);
  } else if (id >= 33 && id < 33 + TILE_PAGES * 4) {
    ti = id - 33;
    snprintf(tiles[ti].unitText, sizeof(tiles[ti].unitText), "%s", text ? text : "");
    formatTileValue(ti);
  } else if (id >= 41 && id < 41 + TILE_PAGES * 4) {
    ti = id - 41;
    snprintf(tiles[ti].line2Text, sizeof(tiles[ti].line2Text), "%s", text ? text : "");
  } else return;
  alertSave();
  Serial.printf("tile setting id %u value %d text %s (defined setting)\n",
                id, value, text ? text : "");
  if (screenOn) drawScreen();   // name/line-2/format/unit redraw now (visible unless service page owns glass; alert row updates if alerts latched) (Gary, Dec 31, 2026)
}
void declareTileSettings(void) {
  WHAT_SettingsBuilder sb;
  sb.onChange(&App_OnSetting);
  for (int i = 0; i < TILE_PAGES * 4; i++) {
    snprintf(tileSettingNames[i][0], 16, "Tile %d.%d Mode", i / 4 + 1, i % 4 + 1);
    snprintf(tileSettingNames[i][1], 16, "Tile %d.%d Step %%", i / 4 + 1, i % 4 + 1);
    snprintf(tileSettingNames[i][2], 16, "Tile %d.%d Name", i / 4 + 1, i % 4 + 1);
    snprintf(tileSettingNames[i][3], 16, "Tile %d.%d Value", i / 4 + 1, i % 4 + 1);
    snprintf(tileSettingNames[i][4], 16, "Tile %d.%d Unit", i / 4 + 1, i % 4 + 1);
    snprintf(tileSettingNames[i][5], 16, "Tile %d.%d Line 2", i / 4 + 1, i % 4 + 1);
    sb.choice(1 + i * 2, tileSettingNames[i][0], tileModeChoices, 4, tiles[i].tileMode);
    sb.step(2 + i * 2, tileSettingNames[i][1], 1, 100, 1, tiles[i].stepPercent);
    sb.text(17 + i, tileSettingNames[i][2], tiles[i].customName);
    sb.choice(25 + i, tileSettingNames[i][3], tileValueChoices, 5, tiles[i].valueFormat);
    sb.text(33 + i, tileSettingNames[i][4], tiles[i].unitText);
    sb.text(41 + i, tileSettingNames[i][5], tiles[i].line2Text);
  }
  sb.apply();
}

// TOC Setup
void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);   // native USB CDC: never block the loop
  pinMode(SD_CS, OUTPUT); digitalWrite(SD_CS, HIGH);
  pinMode(BOOT_BTN, INPUT_PULLUP);
  pinMode(LCD_BL, OUTPUT); setBacklight(false);

  { Preferences prefs; prefs.begin("what-touch", true);
    rotated180 = prefs.getBool("rot180", false);
    blankChoice = prefs.getUChar("blankChoice", 2);
    if (blankChoice > 5) blankChoice = 2;
    prefs.end(); }

  if (!gfx->begin()) {
    Serial.println("LCD begin failed");
    while (true) delay(1000);
  }
  lcd_reg_init();             // JD9853 vendor register load
  gfx->setRotation(rotated180 ? 3 : 1);
  gfx->invertDisplay(true);

  Wire.begin(TP_SDA, TP_SCL);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, LOW);  delay(200);     // vendor reset timing
  digitalWrite(TP_RST, HIGH); delay(300);
  pinMode(TP_INT, INPUT);
  attachInterrupt(digitalPinToInterrupt(TP_INT), touchIRQ, FALLING);

  alertLoad();             // thresholds + tile mode/step/name/value/unit/line-2 survive power cycles
  declareTileSettings();   // FA/FB defined settings (Gary, Dec 29-31, 2026)
  { WHAT_AbilitiesBuilder ab;
    ab.name("WHAT TouchMini").allNamed().ability(ABILITY_AI, TILE_PAGES * 4).ability(ABILITY_DISP, TILE_PAGES).apply(); }   // no RGB: no aura here; AI 8 = tile virtual channels 1..8; DISP = 4-tile pages (tiles AA/1..8)
  WHAT_SetLinkTable(appLinkTable, APP_LINK_ENTRIES);
  WHAT_SetLinkMatchRoutine(&App_OnLinkMatch);
  WHAT_SetLinkValidateRoutine(&App_ValidateLinkEntry);
  WHAT_SetWhoamiRoutine(&App_OnWhoami);
  WHAT_SetTapEnabled(true);   // watch renames to followed source devices
  WHAT_begin();
  { Preferences prefs; prefs.begin("what-touch", false);
    if (prefs.getBool("svcReplace", false)) {
      prefs.putBool("svcReplace", false);   // consumed once
      Serial.println(WHAT_RequestReplaceReady()
        ? F("service: replacement intent declared - searching white")
        : F("service: replacement flag but not preemie - refused"));
    }
    prefs.end(); }
    refreshTileFollowers();   // tiles follow the stored link table
  drawScreen();
  setBacklight(true);
  lastActivityMs = millis();
  Serial.printf("WHAT_TouchMini v%d ready (rotate %s, blank %s)\n", WHAT_TOUCHMINI_VERSION, rotated180 ? "180" : "0", blankChoiceLabels[blankChoice]);
}

// TOC Loop
void loop() {
  unsigned long now = millis();
  Loop_Service();
  Loop_AnalogHold();
  Loop_VirtualButton();
  Loop_WHAT();
  Loop_NameWatch();
  Loop_NameAsk();
  broadcastVirtualButtons(false);
  Loop_Alerts();
  static WHAT_State _lastState = WHAT_STARTUP;
  static WHAT_LedColor _lastColor = WHAT_LIGHT_OFF;
  static bool _lastAmber = false, _lastSilver = false;
  if (gblMailbox.networkState != _lastState || gblMailbox.networkStateColor != _lastColor ||
      gblMailbox.childLost != _lastAmber || gblMailbox.parentLost != _lastSilver) {
    _lastState = gblMailbox.networkState; _lastColor = gblMailbox.networkStateColor;
    _lastAmber = gblMailbox.childLost; _lastSilver = gblMailbox.parentLost;
    Serial.printf("net state %d color %d amber %d silver %d word %s addr %04X\n",
                  (int)_lastState, (int)_lastColor, _lastAmber, _lastSilver, netStateWord(),
                  mySourceAddress);
    if (bootPagePending && _lastState != WHAT_STARTUP) {
      bootPagePending = false;
      page = (_lastState != WHAT_NET_ALIVE || _lastAmber || _lastSilver) ? 2 : 0;
      Serial.printf("boot page %d (%s)\n", page, pageNames[page]);
      if (screenOn) drawScreen();
    }
    if ((_lastAmber || _lastSilver) && !serviceActive) {   // Amber/Silver wake + show Settings
      if (!screenOn) { screenOn = true; setBacklight(true); }
      lastActivityMs = now; page = 2; drawScreen();
    } else if (screenOn && page == 2 && !serviceActive) {
      Show_tile(SETTINGS_IDX_NETWORK);  // NetAlive etc: update in place, never wake (slot moved Dec 28 swap)
    }
  }

  // Name scroll: repaint visible long-name tiles as window moves.
  static unsigned long _scrollMs = 0;
  if (screenOn && now - _scrollMs > 350) {
    _scrollMs = now;
    if (anyAlertLatched()) Show_alerts();   // alert lines scroll like tile names (Gary, Dec 31, 2026)
    else for (int i = 0; i < 4 && !serviceActive; i++) {
      Tile &t = (page < TILE_PAGES) ? tiles[page * 4 + i] : settingsTiles[i];
      // Repaint only when a scroll window moved (Gary, Dec 31,
      // 2026): repainting every 350 ms tick, holds included,
      // flickered the whole tile page.
      static int _lastOff[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
      int o1 = tileScrollOffset((int)strlen(t.customName[0] ? t.customName : t.name));
      int o2 = tileScrollOffset((int)strlen(t.line2Text[0] ? t.line2Text : t.sub));
      if (o1 != _lastOff[i][0] || o2 != _lastOff[i][1]) {
        _lastOff[i][0] = o1; _lastOff[i][1] = o2; Show_tile(i);
      }
    }
  }
  static unsigned long _followerCheckMs = 0;
  if (now - _followerCheckMs > 1000) { _followerCheckMs = now; refreshTileFollowers(); }

  // Grey transition: redraw a visible tile crossing 25 s silence.
  static unsigned long _greyCheckMs = 0;
  if (screenOn && page < TILE_PAGES && now - _greyCheckMs > 1000) {
    _greyCheckMs = now;
    static bool _wasSilent[8] = {true,true,true,true,true,true,true,true};
    for (int i = 0; i < 4; i++) {
      Tile &tile = tiles[page * 4 + i];
      int ti = page * 4 + i;
      bool silent = !tile.namedState &&
                    (!tile.following || tile.lastHeardMs == 0 ||
                     now - tile.lastHeardMs > 25000UL);
      if (silent != _wasSilent[ti]) { _wasSilent[ti] = silent; Show_tile(i); }
    }
  }

  // No blanking during MAC operations (Gary Dec 21): only a settled
  // NetAlive screen may blank; preemie/joining/Amber/Silver stay lit.
  bool macBusy = serviceActive || (gblMailbox.networkState != WHAT_NET_ALIVE) ||
                 gblMailbox.childLost || gblMailbox.parentLost;
  if (screenOn && !macBusy && !anyAlertActive() && blankAfterMs() && now - lastActivityMs > blankAfterMs()) {
    screenOn = false;
    setBacklight(false);
    Serial.println("blanked");
  }

  // Touch: wake touch ignored (deck ruling), then one tap one action.
  static unsigned long _lastTapMs = 0;
  if (touchReady) {
    touchReady = false;
    int tx, ty;
    if (serviceActive || now < svcSuppressUntil || (page == 2 && svcFingerDown)) {
      touchReady = false;   // service/Network-hold finger is not a tap
    } else if (readTouch(tx, ty) && now - _lastTapMs > 300) {
      _lastTapMs = now;
      lastActivityMs = now;
      if (!screenOn) {
        screenOn = true;
        drawScreen();                 // repaint: values moved while blank
        setBacklight(true);
        Serial.println("woke (touch ignored)");
      } else {
        handleTouch(tx, ty);
      }
    }
  }

  // BOOT short press: bench convenience, dismisses highlighted alert.
  static bool btnDown = false;
  static unsigned long downMs = 0;
  bool down = (digitalRead(BOOT_BTN) == LOW);
  if (down && !btnDown) { btnDown = true; downMs = now; }
  else if (!down && btnDown) {
    btnDown = false;
    if (now - downMs > 40 && now - downMs < 600) {
      lastActivityMs = now;
      if (!screenOn) {
        screenOn = true; drawScreen(); setBacklight(true);
        Serial.println("woke (press ignored)");
      } else if (anyAlertLatched()) {
        alertDismissHighlighted();
      }
    }
  }
  delay(10);
}
