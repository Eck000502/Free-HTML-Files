#define WHAT_DISPLAYMINI_VERSION 26122114   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Pin assignments
// TOC Mock tile pages
// TOC Draw screen
// TOC Handle button
// TOC Setup
// TOC Loop
// TOC WHAT member
// TOC Virtual button
// ***************************

// WHAT_DisplayMini slice 2 (Dec 21, 2026): WHAT MEMBER.
// Normal member via library mailbox; network light rendered on
// screen (Network tile, words+colors); serial virtual button
// a=abandon x=replace-ready n=network press h=help (Gary Dec 21:
// BOOT generally unused until touch boards arrive; network button
// target is the touch screen). Aura = assignable RGB output.
// Slice 1 hardware proof (below) closed Dec 21, 2026.
// Board identity corrected Dec 21: Gary's boards (2 of them) are the
// NON-touch Waveshare ESP32-C6-LCD-1.47 - ST7789 panel, RGB aura LED
// on GPIO8, no touch controller. (The Touch-LCD-1.47 is a different
// board with different pins; v26122101/02 targeted it and the glass
// kept the factory image because MOSI/SCLK/RST/BL all differ.)
// Proves: panel in landscape, 4-tile pages, BOOT button cycling
// pages (short press) and toggling a mock tile (long press), blank
// after a timeout, first press wakes and is ignored, RGB aura as a
// stand-in network light. Mock values only - no WHAT code yet.
//
// BUILD SETTINGS (Arduino IDE):
//   Board: "ESP32C6 Dev Module", USB CDC On Boot: Enabled
//   Serial Monitor: 115200 baud
//   Library: "GFX Library for Arduino" (Library Manager) + WHAT
//   library copied to Arduino libraries folder (base 26121803)
//
// WHAT TO SCORE (report each):
//   1. Tiles replace the factory screen; text upright/readable.
//      Note which way the USB connector points when text is upright.
//   2. Aura LED turns dim green (not light blue).
//   3. BOOT short press cycles Monitor1 -> Monitor2 -> Settings ->
//      Monitor1. Long press (>0.6 s) toggles Kitchen Light ON/OFF
//      on Monitor 1.
//   4. Screen blanks after 20 s idle; first BOOT press wakes it and
//      does NOT cycle the page; next press works.

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#define WHAT_RADIO_ESP32C6
#include <WHAT.h>
#include <WHAT_Command.h>

// TOC Pin assignments
// Non-touch ESP32-C6-LCD-1.47 (Waveshare docs):
#define LCD_MOSI 6
#define LCD_SCK  7
#define LCD_CS   14
#define LCD_DC   15
#define LCD_RST  21
#define LCD_BL   22
#define SD_CS    4    // TF slot shares SPI; keep deselected
#define RGB_LED  8    // WS2812 aura
#define BOOT_BTN 9    // pressed = low

#define BLANK_AFTER_MS 20000UL
#define BL_DUTY 128   // backlight PWM ~50% (Waveshare heat caution)

Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI, -1 /*MISO*/);
Arduino_GFX *gfx = new Arduino_ST7789(bus, LCD_RST, 0 /*rotation set later*/,
                                      false /*IPS*/, 172, 320,
                                      34, 0, 34, 0);

// TOC Mock tile pages
struct Tile {
  const char *name;
  char value[16];
  bool grey;        // silent-stream example: grey + last value
};
Tile pages[3][4] = {
  { {"HallWay Analog", "55%", false},
    {"Garage Door", "OPEN", false},
    {"Kitchen Light", "ON", false},
    {"Refrigerator", "36F", true} },
  { {"Basement Analog3", "43%", false},
    {"Basement Analog4", "37%", false},
    {"Bedroom Light", "OFF", false},
    {"Freezer", "30F", false} },
  { {"Set Alerts", "", false},
    {"Make Links", "", false},
    {"Network", "grey", false},
    {"Add Page", "", false} }
};
const char *pageNames[3] = {"Monitor 1", "Monitor 2", "Settings"};
int page = 2;   // pre-membership default: Settings (deck ruling)
bool kitchenOn = true;

bool screenOn = true;
unsigned long lastActivityMs = 0;

// Layout (landscape 320x172): arrow column on the right (drawn for
// the future touch version; BOOT button drives it for now).
#define ARROW_X 254
#define TILE_W  123
#define TILE_H  82

// TOC Draw screen
const char *netStateWord(void);   // defined in WHAT member section
uint16_t netLampColor(void);
void drawTile(int idx) {
  int col = idx % 2, row = idx / 2;
  int x = 2 + col * (TILE_W + 4);
  int y = 2 + row * (TILE_H + 4);
  Tile &t = pages[page][idx];
  // Color language (mock): green=on, amber=open/alert-ish,
  // blue=analog/info, dark=off, mid-grey=silent (grey+last value).
  uint16_t bg = 0x19A7;                       // default blue
  if (t.grey) bg = 0x7BEF;                    // silent grey
  else if (strcmp(t.value, "ON") == 0) bg = 0x2544;    // green
  else if (strcmp(t.value, "OFF") == 0) bg = 0x2104;   // near-black
  else if (strcmp(t.value, "OPEN") == 0) bg = 0xB2A0;  // amber
  uint16_t fg = 0xFFFF;
  const char *value = t.value;
  if (page == 2 && idx == 2) { bg = netLampColor(); value = netStateWord(); }
  gfx->fillRoundRect(x, y, TILE_W, TILE_H, 8, bg);
  gfx->setTextWrap(false);
  gfx->setTextColor(fg);
  // Names larger (Gary Dec 21): built-in font at size 2, wrapped at
  // the space into two lines. (GFX Library ships no FreeSans header;
  // v26122105 failed to compile on it - do not re-add.)
  gfx->setTextSize(2);
  const char *sp = strchr(t.name, ' ');
  // Two lines at size 2, each truncated to what fits (9 chars).
  const char *line2 = sp ? sp + 1 : "";
  int len1 = sp ? (int)(sp - t.name) : (int)strlen(t.name);
  if (len1 > 9) len1 = 9;
  gfx->setCursor(x + 8, y + 8);
  for (int i = 0; i < len1; i++) gfx->write((uint8_t)t.name[i]);
  if (line2[0]) {
    gfx->setCursor(x + 8, y + 26);
    for (int i = 0; i < 9 && line2[i]; i++) gfx->write((uint8_t)line2[i]);
  }
  gfx->setTextSize(strlen(value) > 6 ? 2 : 3);   // long state words fit
  gfx->setCursor(x + 8, y + 48);
  gfx->print(value);
}

void drawScreen() {
  gfx->fillScreen(0x0000);
  for (int i = 0; i < 4; i++) drawTile(i);
  gfx->fillRoundRect(ARROW_X, 2, 64, TILE_H, 8, 0x2945);
  gfx->fillRoundRect(ARROW_X, 88, 64, TILE_H, 8, 0x2945);
  gfx->fillTriangle(ARROW_X + 32, 22, ARROW_X + 14, 58, ARROW_X + 50, 58, 0xFFFF);
  gfx->fillTriangle(ARROW_X + 32, 150, ARROW_X + 14, 114, ARROW_X + 50, 114, 0xFFFF);
  Serial.printf("page %d (%s)\n", page, pageNames[page]);
}

void setBacklight(bool on) {
  ledcWrite(LCD_BL, on ? BL_DUTY : 0);
}

// TOC Handle button
void handleButton(bool longPress) {
  if (longPress) {
    if (page == 0) {
      kitchenOn = !kitchenOn;
      snprintf(pages[0][2].value, 16, "%s", kitchenOn ? "ON" : "OFF");
      drawTile(2);
      Serial.printf("long press: Kitchen %s\n", kitchenOn ? "ON" : "OFF");
    } else {
      Serial.println("long press (no action on this page)");
    }
  } else {
    page = (page + 1) % 3;
    drawScreen();
  }
}

// TOC WHAT member
#define APP_LINK_ENTRIES 32
#define APP_RGB_ENDPOINT (NUM_OUTPUTS + 0)
static WHAT_LinkEntry appLinkTable[APP_LINK_ENTRIES];
bool App_ValidateLinkEntry(uint8_t _output, uint16_t, uint16_t _command, uint8_t _channel, uint8_t)
{
  return (_output == APP_RGB_ENDPOINT) && (_command == CMD_COLOR00_05) && (_channel == 1);
}
void App_OnLinkMatch(uint8_t, uint8_t _output, uint16_t, uint16_t _command, uint8_t, uint16_t _value, uint8_t)
{
  if ((_output == APP_RGB_ENDPOINT) && (_command == CMD_COLOR00_05))
    neopixelWrite(RGB_LED, ((_value >> 11) & 0x1F) << 3,
                  ((_value >> 5) & 0x3F) << 2, (_value & 0x1F) << 3);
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
    } else if (c == 'h' || c == 'H' || c == '?') {
      Serial.println(F("Virtual button: a=abandon x=replace-ready n=network press h=help"));
    }
  }
  gblMailbox.networkButton = gblVirtualButtonDown;
}

// TOC Setup
void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);   // native USB CDC: never block the loop
  pinMode(SD_CS, OUTPUT); digitalWrite(SD_CS, HIGH);
  pinMode(BOOT_BTN, INPUT_PULLUP);
  ledcAttach(LCD_BL, 5000, 8);
  setBacklight(false);
  neopixelWrite(RGB_LED, 0, 0, 0);   // aura: assignable output, NOT network light (Gary Dec 21)

  if (!gfx->begin(80000000)) {
    Serial.println("LCD begin failed");
    while (true) delay(1000);
  }
  gfx->setRotation(1);        // landscape 320x172
  gfx->invertDisplay(true);

  { WHAT_AbilitiesBuilder ab;
    ab.name("WHAT DisplayMini").ability(ABILITY_RGB, 1).ability(ABILITY_DISP, 1).apply(); }
  WHAT_SetLinkTable(appLinkTable, APP_LINK_ENTRIES);
  WHAT_SetLinkMatchRoutine(&App_OnLinkMatch);
  WHAT_SetLinkValidateRoutine(&App_ValidateLinkEntry);
  WHAT_begin();
  drawScreen();
  setBacklight(true);
  lastActivityMs = millis();
  Serial.printf("WHAT_DisplayMini slice2 v%d ready\n", WHAT_DISPLAYMINI_VERSION);
}

// TOC Loop
void loop() {
  unsigned long now = millis();
  Loop_VirtualButton();
  Loop_WHAT();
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
    if (_lastAmber || _lastSilver) {   // Amber/Silver wake + show Settings
      if (!screenOn) { screenOn = true; setBacklight(true); }
      lastActivityMs = now; page = 2; drawScreen();
    } else if (screenOn && page == 2) {
      drawTile(2);                     // NetAlive etc: update in place, never wake
    }
  }

  // No blanking during MAC operations (Gary Dec 21): only a settled
  // NetAlive screen may blank; preemie/joining/Amber/Silver stay lit.
  bool macBusy = (gblMailbox.networkState != WHAT_NET_ALIVE) ||
                 gblMailbox.childLost || gblMailbox.parentLost;
  if (screenOn && !macBusy && now - lastActivityMs > BLANK_AFTER_MS) {
    screenOn = false;
    setBacklight(false);
    Serial.println("blanked");
  }

  // BOOT button with simple debounce + short/long discrimination.
  static bool btnDown = false;
  static bool longFired = false;
  static unsigned long downMs = 0;
  bool down = (digitalRead(BOOT_BTN) == LOW);
  if (down && !btnDown) {
    btnDown = true;
    longFired = false;
    downMs = now;
  } else if (down && btnDown && !longFired && now - downMs > 600) {
    longFired = true;                      // fire while still held
    lastActivityMs = now;
    if (!screenOn) {
      screenOn = true;
      setBacklight(true);
      Serial.println("woke (press ignored)");
    } else {
      handleButton(true);
    }
  } else if (!down && btnDown) {
    btnDown = false;
    unsigned long held = now - downMs;
    if (!longFired && held > 40) {         // short press, ignore bounce
      lastActivityMs = now;
      if (!screenOn) {                     // wake press is ignored
        screenOn = true;
        setBacklight(true);
        Serial.println("woke (press ignored)");
      } else {
        handleButton(false);
      }
    }
  }
  delay(10);
}
