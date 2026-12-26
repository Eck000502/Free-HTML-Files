#define WHAT_DISPLAYRANGE_VERSION 26122601   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Pin assignments
// TOC Range state
// TOC Draw tiles
// TOC WHAT member
// TOC Tap RSSI watch
// TOC Virtual button
// TOC Setup
// TOC Loop
// ***************************

// WHAT_DisplayRange Dec 26, 2026: RANGE TESTER on the DisplayMini
// board (Gary's request). Four tiles, one page, NO blanking - a
// range tester that blanks is useless, so the backlight stays on.
//   Tile 1 (top-left):  RGB tile. Bind it in the configurator as
//     "RGB 1" (endpoint 3, aura LED mirrors it) or as "Tile 1.1"
//     (endpoint 4) to a CMD_COLOR stream - e.g. a bridge virtual
//     button's Color Light 1. Unbound = grey "Not Bound"; a bound
//     stream silent 25 s greys with the last color kept as a chip.
//   Tile 2 (top-right): RSSI, big. Last heard frame, in dBm (the
//     C6 driver stores rssi = dBm + 128; bigger byte = stronger),
//     with source address, parent RSSI, and a strength bar.
//   Tile 3 (bottom-left): last-heard age counting up, frame count,
//     weakest/strongest RSSI since reset (BOOT short press resets).
//   Tile 4 (bottom-right): network state word in lamp color, own
//     address, parent, PAN. Silver/Amber show here.
// RSSI reaches the app through the monitor tap (WHAT_SetTapEnabled,
// WHAT_TapFrame.rssi) - no library change needed. RSSI is
// diagnostic only, never a parent-choice input (Gary's ruling).
// Information stays broadcast; this receiver gates on its own link
// table. The bridge button broadcasts color; Gary configures the
// binding himself in the configurator.
// Tiles 2-4 are also honestly bindable monitors (DISP 1 = one
// 4-tile page, endpoints 4..7): a bound stream shows as a small
// sub-line under the range readout, same families DisplayMini
// accepts. Nothing phantom is declared: RGB 1 + DISP 1 only.
// BOOT: short press resets range stats; hold = network button
// (join allow / link ritual hold), released = released. Serial
// a=abandon x=replace-ready n=network press r=reset stats h=help,
// same as DisplayMini. Touch boards (arriving Dec 27) are a
// different panel/pins - this app targets the NON-touch board.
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

// Layout (landscape 320x172): 2x2 tiles, full width, no arrow
// column - one page, nothing to page to while walking.
#define TILE_W 154
#define TILE_H 82
void tileGeometry(int idx, int *x, int *y) {
  *x = 2 + (idx % 2) * (TILE_W + 4);
  *y = 2 + (idx / 2) * (TILE_H + 4);
}

// TOC Range state
// Endpoints (configurator numbering, Gary Dec 22-23, 2026):
// primary bank is 3 wide, RGB aura = endpoint 3, tiles from 4.
#define APP_LINK_ENTRIES 32
#define RGB_ENDPOINT (NUM_OUTPUTS + 0)        // 3: "RGB 1"
#define TILE_ENDPOINT_BASE (NUM_OUTPUTS + 1)  // 4..7: "Tile 1.1".."Tile 1.4"
static WHAT_LinkEntry appLinkTable[APP_LINK_ENTRIES];

// Tile 1 color state.
bool rgbBound = false;             // an entry names endpoint 3 or 4
uint16_t rgbColor565 = 0;          // last color heard
bool rgbHaveColor = false;
unsigned long rgbLastHeardMs = 0;  // 0 = never
uint16_t rgbSource = 0xFFFF;

// Monitor sub-lines for tiles 2-4 (bound stream value, if any).
char monitorText[3][20] = {"", "", ""};
unsigned long monitorHeardMs[3] = {0, 0, 0};

// Range statistics from the tap.
uint32_t frameCount = 0;
unsigned long lastFrameMs = 0;     // 0 = nothing heard yet
uint8_t lastRssiByte = 0;
uint16_t lastSource = 0xFFFF;
uint8_t minRssiByte = 255;         // weakest since reset
uint8_t maxRssiByte = 0;           // strongest since reset
uint8_t parentRssiByte = 0;
unsigned long parentHeardMs = 0;

void resetRangeStats(void) {
  frameCount = 0;
  minRssiByte = 255;
  maxRssiByte = 0;
  Serial.println(F("range stats reset"));
}

// TOC Draw tiles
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

// Tile 1: the RGB tile. Bound+fresh paints the heard color full
// tile; silent greys but keeps the last color as a chip so the
// walk-away moment still shows what was last received.
void Show_tileRgb(void) {
  int x, y; tileGeometry(0, &x, &y);
  bool silent = (!rgbBound || !rgbHaveColor ||
                 millis() - rgbLastHeardMs > 25000UL);
  tileFrame(0, silent ? 0x7BEF : rgbColor565);
  tileTitle(0, "RGB Tile");
  gfx->setTextSize(2);
  gfx->setCursor(x + 8, y + 30);
  if (!rgbBound) gfx->print("Not Bound");
  else if (!rgbHaveColor) gfx->print("waiting...");
  else gfx->printf("from %04X", rgbSource);
  gfx->setCursor(x + 8, y + 54);
  if (rgbBound && rgbHaveColor)
    gfx->printf("%s %lus", silent ? "silent" : "live",
                (millis() - rgbLastHeardMs) / 1000UL);
  if (silent && rgbHaveColor)   // last color chip
    gfx->fillRoundRect(x + TILE_W - 40, y + TILE_H - 34, 32, 26, 6, rgbColor565);
}

// Tile 2: RSSI big, source, parent RSSI, strength bar.
// Bar scale: -100 dBm (byte 28) empty .. -30 dBm (byte 98) full;
// a display scale only, the number is the truth.
void Show_tileRssi(void) {
  int x, y; tileGeometry(1, &x, &y);
  bool stale = (lastFrameMs == 0 || millis() - lastFrameMs > 25000UL);
  tileFrame(1, stale ? 0x7BEF : 0x19A7);
  tileTitle(1, "RSSI dBm");
  gfx->setTextSize(4);
  gfx->setCursor(x + 8, y + 26);
  if (lastFrameMs == 0) gfx->print("----");
  else gfx->printf("%d", (int)lastRssiByte - 128);
  gfx->setTextSize(2);
  gfx->setCursor(x + 96, y + 30);
  if (lastFrameMs) gfx->printf("%04X", lastSource);
  gfx->setCursor(x + 8, y + 58);
  if (parentHeardMs) gfx->printf("par %d", (int)parentRssiByte - 128);
  else gfx->print("par --");
  // Strength bar along the bottom edge.
  int barW = 0;
  if (lastFrameMs) {
    int v = (int)lastRssiByte - 28;
    if (v < 0) v = 0;
    if (v > 70) v = 70;
    barW = v * (TILE_W - 16) / 70;
  }
  gfx->drawRect(x + 8, y + TILE_H - 10, TILE_W - 16, 6, 0xFFFF);
  if (barW > 0) gfx->fillRect(x + 8, y + TILE_H - 10, barW, 6, 0x07E0);
  if (monitorText[0][0]) {
    gfx->setTextSize(1);
    gfx->setCursor(x + 96, y + 58);
    gfx->print(monitorText[0]);
  }
}

// Tile 3: age + count + weakest/strongest since reset.
void Show_tileAge(void) {
  int x, y; tileGeometry(2, &x, &y);
  unsigned long ageS = lastFrameMs ? (millis() - lastFrameMs) / 1000UL : 0;
  uint16_t bg = 0x19A7;
  if (lastFrameMs == 0 || ageS > 25) bg = 0xF800;       // lost: red
  else if (ageS > 10) bg = 0xB2A0;                      // fading: amber
  tileFrame(2, bg);
  tileTitle(2, "Age / Count");
  gfx->setTextSize(4);
  gfx->setCursor(x + 8, y + 26);
  if (lastFrameMs == 0) gfx->print("--s");
  else gfx->printf("%lus", ageS);
  gfx->setTextSize(2);
  gfx->setCursor(x + 8, y + 58);
  gfx->printf("n=%lu", (unsigned long)frameCount);
  gfx->setCursor(x + 84, y + 58);
  if (frameCount) gfx->printf("%d..%d", (int)minRssiByte - 128, (int)maxRssiByte - 128);
  if (monitorText[1][0]) {
    gfx->setTextSize(1);
    gfx->setCursor(x + 96, y + 30);
    gfx->print(monitorText[1]);
  }
}

// Tile 4: network state in lamp color + address/parent/PAN.
void Show_tileNet(void) {
  int x, y; tileGeometry(3, &x, &y);
  tileFrame(3, netLampColor());
  tileTitle(3, "Network");
  gfx->setTextSize(3);
  gfx->setCursor(x + 8, y + 28);
  gfx->print(netStateWord());
  gfx->setTextSize(2);
  gfx->setCursor(x + 8, y + 58);
  gfx->printf("%04X par %04X", mySourceAddress, gblNetwork.parentAddress);
  if (monitorText[2][0]) {
    gfx->setTextSize(1);
    gfx->setCursor(x + 96, y + 30);
    gfx->print(monitorText[2]);
  }
}

void drawScreen(void) {
  gfx->fillScreen(0x0000);
  Show_tileRgb();
  Show_tileRssi();
  Show_tileAge();
  Show_tileNet();
}

// TOC WHAT member
bool App_ValidateLinkEntry(uint8_t _output, uint16_t, uint16_t _command, uint8_t _channel, uint8_t)
{
  // RGB 1 and Tile 1.1 both take the color stream, channel 1.
  if ((_output == RGB_ENDPOINT || _output == TILE_ENDPOINT_BASE) &&
      (_command == CMD_COLOR00_05) && (_channel == 1))
    return true;
  // Tiles 1.2..1.4 (and 1.1): monitor families, same as DisplayMini.
  if (_output >= TILE_ENDPOINT_BASE && _output < TILE_ENDPOINT_BASE + 4) {
    return (_command == CMD_COLOR00_05) ||
           (_command == CMD_PWM01_04) || (_command == REPLY_PWM01_04) ||
           (_command == CMD_DIG01_04) || (_command == REPLY_DIG01_04) ||
           (_command == CMD_FET01_04) || (_command == REPLY_FET01_04) ||
           (_command == CMD_LIGHTS01_04) || (_command == CMD_TRIAC01_04) ||
           (_command == TEMPERATURE01_DEG_F_03);
  }
  return false;
}

void App_OnLinkMatch(uint8_t, uint8_t _output, uint16_t _source, uint16_t _command, uint8_t _channel, uint16_t _value, uint8_t)
{
  if ((_output == RGB_ENDPOINT || _output == TILE_ENDPOINT_BASE) &&
      (_command == CMD_COLOR00_05)) {
    rgbColor565 = _value;
    rgbHaveColor = true;
    rgbLastHeardMs = millis();
    rgbSource = _source;
    // Aura mirrors the tile (assignable RGB output, Gary Dec 21).
    neopixelWrite(RGB_LED, ((_value >> 11) & 0x1F) << 3,
                  ((_value >> 5) & 0x3F) << 2, (_value & 0x1F) << 3);
    Serial.printf("rgb tile <- %04X color %04X\n", _source, _value);
    Show_tileRgb();
    return;
  }
  if (_output > TILE_ENDPOINT_BASE && _output < TILE_ENDPOINT_BASE + 4) {
    int mi = _output - TILE_ENDPOINT_BASE - 1;   // tiles 2..4
    if (_command == CMD_COLOR00_05)
      snprintf(monitorText[mi], 20, "%04X #%04X", _source, _value);
    else if (_command == TEMPERATURE01_DEG_F_03)
      snprintf(monitorText[mi], 20, "%04X %dF", _source, (int)(int8_t)_value);
    else if (_command == CMD_PWM01_04 || _command == REPLY_PWM01_04 ||
             _command == CMD_TRIAC01_04)
      snprintf(monitorText[mi], 20, "%04X %u%%", _source, _value);
    else
      snprintf(monitorText[mi], 20, "%04X %s", _source, _value ? "ON" : "OFF");
    monitorHeardMs[mi] = millis();
    Serial.printf("monitor tile %d <- %04X cmd %02X ch %u val %u\n",
                  mi + 2, _source, _command, _channel, _value);
  }
}

// Bound state derives from the stored link table, checked once a
// second so a configurator bind/remove shows live (DisplayMini
// convention, Dec 23, 2026).
void refreshRgbBinding(void)
{
  bool found = false;
  for (int e = 0; e < APP_LINK_ENTRIES; e++) {
    WHAT_LinkEntry &en = appLinkTable[e];
    if ((en.output == RGB_ENDPOINT || en.output == TILE_ENDPOINT_BASE) &&
        en.source != 0xFFFF && en.command == CMD_COLOR00_05) {
      found = true;
      break;
    }
  }
  if (found != rgbBound) {
    rgbBound = found;
    Serial.printf("rgb tile %s\n", rgbBound ? "bound" : "Not Bound");
    Show_tileRgb();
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

// TOC Tap RSSI watch
// Drain the monitor tap: every frame the radio hears, with RSSI.
// Count only our PAN (once joined) and never our own transmissions
// (the tap hears received frames; source check is belt and braces).
// Before joining, PAN is unset - count anything heard so a preemie
// walking toward a network still shows life.
void Loop_TapRssi(void)
{
  while (gblTapRead != gblTapWrite) {
    WHAT_TapFrame &f = gblTapRing[gblTapRead];
    uint16_t src = f.source;
    uint16_t pan = f.panID;
    uint8_t rssi = f.rssi;
    gblTapRead = (gblTapRead + 1) % WHAT_TAP_RING_DEPTH;
    if (src == mySourceAddress) continue;
    if (gblNetwork.panID != 0xFFFF && pan != gblNetwork.panID) continue;
    unsigned long now = millis();
    frameCount++;
    lastFrameMs = now;
    lastRssiByte = rssi;
    lastSource = src;
    if (rssi < minRssiByte) minRssiByte = rssi;
    if (rssi > maxRssiByte) maxRssiByte = rssi;
    if (src == gblNetwork.parentAddress) {
      parentRssiByte = rssi;
      parentHeardMs = now;
    }
  }
}

// TOC Virtual button
// Serial virtual button, same keys as DisplayMini plus r=reset.
bool gblVirtualButtonDown = false;
static uint8_t _abandonStep = 0;
static unsigned long _abandonAt = 0;
static unsigned long _pressUntil = 0;
void Loop_VirtualButton(void)
{
  unsigned long now = millis();
  if (_abandonStep != 0 && now >= _abandonAt) {
    _abandonStep++; _abandonAt = now + 800;
    if (_abandonStep == 2) gblVirtualButtonDown = false;
    else if (_abandonStep == 3) gblVirtualButtonDown = true;
    else { gblVirtualButtonDown = false; _abandonStep = 0; }
  }
  if (_pressUntil && now >= _pressUntil) { gblVirtualButtonDown = false; _pressUntil = 0; }
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 'a' || c == 'A') {
      gblVirtualButtonDown = true;
      if (WHAT_RequestPreemieReset()) { _abandonStep = 1; _abandonAt = now + 800;
        Serial.println(F("Abandon: hold-release-press playing")); }
      else { gblVirtualButtonDown = false; Serial.println(F("Abandon: already preemie")); }
    } else if (c == 'x' || c == 'X') {
      Serial.println(WHAT_RequestReplaceReady() ? F("Replace-ready") : F("Replace-ready refused"));
    } else if (c == 'n' || c == 'N') {
      gblVirtualButtonDown = true; _pressUntil = now + 800;
      Serial.println(F("Network press (800 ms)"));
    } else if (c == 'r' || c == 'R') {
      resetRangeStats();
    } else if (c == 'h' || c == 'H' || c == '?') {
      Serial.println(F("a=abandon x=replace n=network r=reset stats h=help; BOOT short=reset, hold=network"));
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
  neopixelWrite(RGB_LED, 0, 0, 0);   // aura: assignable output, NOT network light

  if (!gfx->begin(80000000)) {
    Serial.println("LCD begin failed");
    while (true) delay(1000);
  }
  gfx->setRotation(1);        // landscape 320x172
  gfx->invertDisplay(true);

  { WHAT_AbilitiesBuilder ab;
    ab.name("WHAT Display Range").ability(ABILITY_RGB, 1).ability(ABILITY_DISP, 1).apply(); }   // DISP 1 = one 4-tile page
  WHAT_SetLinkTable(appLinkTable, APP_LINK_ENTRIES);
  WHAT_SetLinkMatchRoutine(&App_OnLinkMatch);
  WHAT_SetLinkValidateRoutine(&App_ValidateLinkEntry);
  WHAT_SetTapEnabled(true);   // RSSI watch: tap frames carry rssi
  WHAT_begin();
  refreshRgbBinding();        // tile follows the stored link table
  drawScreen();
  ledcWrite(LCD_BL, BL_DUTY); // never blanks: range tester
  Serial.printf("WHAT_DisplayRange v%d ready (no blanking)\n", WHAT_DISPLAYRANGE_VERSION);
  Serial.println(F("a=abandon x=replace n=network r=reset stats h=help; BOOT short=reset, hold=network"));
}

// TOC Loop
void loop() {
  unsigned long now = millis();
  Loop_VirtualButton();
  Loop_WHAT();
  Loop_TapRssi();

  // BOOT: hold = network button (join allow / link ritual),
  // short press = reset range stats. No paging, no blanking.
  static bool btnDown = false;
  static unsigned long downMs = 0;
  bool down = (digitalRead(BOOT_BTN) == LOW);
  if (down && !btnDown) { btnDown = true; downMs = now; }
  if (!down && btnDown) {
    btnDown = false;
    if (now - downMs > 40 && now - downMs <= 600) resetRangeStats();
  }
  gblMailbox.networkButton = gblVirtualButtonDown || (down && now - downMs > 600);

  // Repaint range tiles 4x/second: RSSI moves, age counts up.
  static unsigned long _paintMs = 0;
  if (now - _paintMs >= 250) {
    _paintMs = now;
    Show_tileRssi();
    Show_tileAge();
    Show_tileNet();
    Show_tileRgb();   // live/silent seconds + grey transition
  }
  static unsigned long _bindCheckMs = 0;
  if (now - _bindCheckMs > 1000) { _bindCheckMs = now; refreshRgbBinding(); }

  // Serial heartbeat for a tethered log: one line per 5 s.
  static unsigned long _logMs = 0;
  if (now - _logMs >= 5000) {
    _logMs = now;
    Serial.printf("range: state %s addr %04X par %04X rssi %d dBm src %04X age %lus n=%lu min %d max %d rgb %s\n",
                  netStateWord(), mySourceAddress, gblNetwork.parentAddress,
                  lastFrameMs ? (int)lastRssiByte - 128 : 0, lastSource,
                  lastFrameMs ? (now - lastFrameMs) / 1000UL : 0UL,
                  (unsigned long)frameCount,
                  frameCount ? (int)minRssiByte - 128 : 0,
                  frameCount ? (int)maxRssiByte - 128 : 0,
                  rgbBound ? (rgbHaveColor ? "live" : "bound") : "Not Bound");
  }
  delay(10);
}
