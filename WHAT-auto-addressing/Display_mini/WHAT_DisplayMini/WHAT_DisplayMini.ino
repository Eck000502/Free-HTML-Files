#define WHAT_DISPLAYMINI_VERSION 26122110   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Pin assignments
// TOC Mock tile pages
// TOC Draw screen
// TOC Handle button
// TOC Setup
// TOC Loop
// ***************************

// WHAT_DisplayMini slice 1 (Dec 21, 2026): HARDWARE PROOF ONLY.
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
//   Library: "GFX Library for Arduino" (Library Manager)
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
int page = 0;
bool kitchenOn = true;

bool screenOn = true;
unsigned long lastActivityMs = 0;

// Layout (landscape 320x172): arrow column on the right (drawn for
// the future touch version; BOOT button drives it for now).
#define ARROW_X 254
#define TILE_W  123
#define TILE_H  82

// TOC Draw screen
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
  gfx->setTextSize(3);
  gfx->setCursor(x + 8, y + 48);
  gfx->print(t.value);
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

  drawScreen();
  setBacklight(true);
  lastActivityMs = millis();
  Serial.printf("WHAT_DisplayMini slice1 v%d ready\n", WHAT_DISPLAYMINI_VERSION);
}

// TOC Loop
void loop() {
  unsigned long now = millis();

  if (screenOn && now - lastActivityMs > BLANK_AFTER_MS) {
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
  // Aura channel test (v10): cycle R,G,B,off 1 s each. If the aura
  // never changes, GPIO8 is not reaching the LED and the red was
  // the factory's last color, retained.
  static unsigned long auraMs = 0;
  static int auraStep = 0;
  if (now - auraMs > 1000) {
    auraMs = now;
    auraStep = (auraStep + 1) % 4;
    if (auraStep == 0) { neopixelWrite(RGB_LED, 64, 0, 0); Serial.println("aura R"); }
    if (auraStep == 1) { neopixelWrite(RGB_LED, 0, 64, 0); Serial.println("aura G"); }
    if (auraStep == 2) { neopixelWrite(RGB_LED, 0, 0, 64); Serial.println("aura B"); }
    if (auraStep == 3) { neopixelWrite(RGB_LED, 0, 0, 0);  Serial.println("aura off"); }
  }
  delay(10);
}
