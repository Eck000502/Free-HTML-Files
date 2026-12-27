#define WHAT_TOUCHMINI_VERSION 26122701   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Pin assignments
// TOC Panel init (JD9853)
// TOC Touch read (AXS5106L)
// TOC Mock tile pages
// TOC Draw screen
// TOC Handle touch
// TOC Setup
// TOC Loop
// ***************************

// WHAT_TouchMini slice 1 (Dec 26, 2026): HARDWARE PROOF ONLY.
// Recovered from the Dec 21, 2026 TouchMini slice-1 build
// (commit b54f6f3), which was flashed onto the NON-touch board
// by mistake and never scored on genuine Touch hardware.
// Display_mini/WHAT_TouchMini stays the non-touch ST7789 app;
// this folder is the Touch-LCD-1.47 (JD9853 + AXS5106L) app.
// WHAT network/tile/alert logic merges in after glass+touch pass.
// Waveshare ESP32-C6-Touch-LCD-1.47 (JD9853 panel, AXS5106L touch).
// Proves: panel in landscape, touch coordinates, 4-tile pages with
// up/down arrows wrapping through a settings page, blank after a
// timeout, first touch wakes and is ignored. Mock tile values only -
// no WHAT network code yet (slice 2).
//
// BUILD SETTINGS (Arduino IDE):
//   Board: "ESP32C6 Dev Module"
//   USB CDC On Boot: Enabled
//   Serial Monitor: 115200 baud
//   Library: "GFX Library for Arduino" (Library Manager)
//            Waveshare's docs pin v1.5.9; newer should work, tell
//            Daneel the version if compile complains.
//
// WHAT TO SCORE (report each):
//   1. Screen lights, text readable, not mirrored/upside down.
//      Note which way the USB connector points when text is upright.
//   2. Arrows cycle Page1 -> Page2 -> Settings -> Page1 (and reverse).
//   3. Tile presses toggle the mock value (Kitchen ON/OFF, HallWay
//      +5% steps, Garage OPEN/CLOSED). Grey tile press does nothing
//      visible except serial log (silent example).
//   4. Touch lands where you touched (a white dot flashes at the
//      mapped point; serial prints raw and mapped coordinates).
//   5. Screen blanks after 20 s idle; first touch wakes it and does
//      NOT press the tile under your finger; second touch works.

#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>

// TOC Pin assignments
#define LCD_DC   15
#define LCD_CS   14
#define LCD_SCK  1
#define LCD_MOSI 2
#define LCD_RST  22
#define LCD_BL   23
#define SD_CS    4    // TF slot shares SPI; keep deselected
#define TP_SDA   18
#define TP_SCL   19
#define TP_RST   20
#define TP_INT   21
#define TP_ADDR  0x63

#define BLANK_AFTER_MS 20000UL

Arduino_DataBus *bus = new Arduino_HWSPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI);
Arduino_GFX *gfx = new Arduino_ST7789(bus, LCD_RST, 0 /*rotation set later*/,
                                      false /*IPS*/, 172, 320,
                                      34, 0, 34, 0);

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
    {"Make Connections", "", false},
    {"Network Button", "grey", false},
    {"Rotate Display", "0 deg", false} }
};
const char *pageNames[3] = {"Monitor 1", "Monitor 2", "Settings"};
int page = 0;
int hallwayPct = 55;
bool kitchenOn = true;
bool garageOpen = true;

bool screenOn = true;
bool rotated180 = false;  // Settings tile flips panel+touch 180 (Gary, Dec 27)
unsigned long lastTouchMs = 0;
volatile bool touchReady = false;
void IRAM_ATTR touchIRQ() { touchReady = true; }

// Layout (landscape 320x172): arrow column on the right.
#define ARROW_X 274
#define TILE_W  133
#define TILE_H  82

// TOC Draw screen
void drawTile(int idx) {
  int col = idx % 2, row = idx / 2;
  int x = 2 + col * (TILE_W + 4);
  int y = 2 + row * (TILE_H + 4);
  Tile &t = pages[page][idx];
  uint16_t bg = t.grey ? 0x4208 : 0x19A7;      // grey vs slate blue
  uint16_t fg = t.grey ? 0xBDF7 : 0xFFFF;
  gfx->fillRoundRect(x, y, TILE_W, TILE_H, 8, bg);
  gfx->setTextWrap(false);
  gfx->setTextColor(fg);
  gfx->setTextSize(2);   // name readable without magnification (Gary, Dec 27)
  gfx->setCursor(x + 8, y + 6);
  char _nm[22]; snprintf(_nm, sizeof(_nm), "%.10s", t.name); gfx->print(_nm);
  if (strlen(t.name) > 10) { gfx->setCursor(x + 8, y + 24); snprintf(_nm, sizeof(_nm), "%.10s", t.name + 10); gfx->print(_nm); }
  gfx->setTextSize(3);
  gfx->setCursor(x + 8, y + 44);
  gfx->print(t.value);
}

void drawScreen() {
  gfx->fillScreen(0x0000);
  for (int i = 0; i < 4; i++) drawTile(i);
  // Arrows: up top half, down bottom half of the right column.
  gfx->fillRoundRect(ARROW_X, 2, 44, TILE_H, 8, 0x2945);
  gfx->fillRoundRect(ARROW_X, 88, 44, TILE_H, 8, 0x2945);
  gfx->fillTriangle(ARROW_X + 22, 22, ARROW_X + 8, 58, ARROW_X + 36, 58, 0xFFFF);
  gfx->fillTriangle(ARROW_X + 22, 150, ARROW_X + 8, 114, ARROW_X + 36, 114, 0xFFFF);
  Serial.printf("page %d (%s)\n", page, pageNames[page]);
}

// TOC Handle touch
void handleTouch(int x, int y) {
  if (x >= ARROW_X) {
    if (y < 86) page = (page + 2) % 3;        // up: previous, wraps
    else        page = (page + 1) % 3;        // down: next, wraps
    drawScreen();
    return;
  }
  int col = (x > 137) ? 1 : 0;
  int row = (y > 86) ? 1 : 0;
  int idx = row * 2 + col;
  Serial.printf("tile press page %d idx %d (%s)\n", page, idx, pages[page][idx].name);
  if (page == 0 && idx == 0) {                // analog increment mock
    hallwayPct += 5; if (hallwayPct > 100) hallwayPct = 100;
    snprintf(pages[0][0].value, 16, "%d%%", hallwayPct);
  } else if (page == 0 && idx == 1) {
    garageOpen = !garageOpen;
    snprintf(pages[0][1].value, 16, "%s", garageOpen ? "OPEN" : "CLOSED");
  } else if (page == 2 && idx == 3) {          // rotate 180
    rotated180 = !rotated180;
    gfx->setRotation(rotated180 ? 3 : 1);
    snprintf(pages[2][3].value, 16, "%s", rotated180 ? "180 deg" : "0 deg");
    drawScreen(); return;
  } else if (page == 0 && idx == 2) {
    kitchenOn = !kitchenOn;
    snprintf(pages[0][2].value, 16, "%s", kitchenOn ? "ON" : "OFF");
  }
  drawTile(idx);
}

// TOC Touch read (AXS5106L)
// Read 14 bytes from register 0x01 after INT falls (Waveshare demo
// protocol). Raw coordinates are portrait: x 0..171, y 0..319.
// Mapped here for landscape rotation 1; serial logs both so a wrong
// mapping is one bench report away from fixed.
bool readTouch(int &mx, int &my) {
  uint8_t data[14];
  Wire.beginTransmission(TP_ADDR);
  Wire.write(0x01);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint8_t)TP_ADDR, (uint8_t)14) != 14) return false;
  for (int i = 0; i < 14; i++) data[i] = Wire.read();
  if (data[1] == 0) return false;             // no touch points
  int rawX = ((data[2] & 0x0F) << 8) | data[3];
  int rawY = ((data[4] & 0x0F) << 8) | data[5];
  mx = rawY;                                  // 0..319 across
  my = rawX;                                  // bench Dec 27: was top/bottom mirrored
  if (rotated180) { mx = 319 - mx; my = 171 - my; }
  Serial.printf("touch raw (%d,%d) mapped (%d,%d)\n", rawX, rawY, mx, my);
  return (mx >= 0 && mx < 320 && my >= 0 && my < 172);
}

// TOC Setup
void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);   // native USB CDC: never block the loop
  pinMode(SD_CS, OUTPUT); digitalWrite(SD_CS, HIGH);
  pinMode(LCD_BL, OUTPUT); digitalWrite(LCD_BL, LOW);

  if (!gfx->begin()) {
    Serial.println("LCD begin failed");
    while (true) delay(1000);
  }
  lcd_reg_init();
  gfx->setRotation(1);        // landscape 320x172
  gfx->invertDisplay(true);

  Wire.begin(TP_SDA, TP_SCL);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, LOW);  delay(200);     // vendor reset timing
  digitalWrite(TP_RST, HIGH); delay(300);
  pinMode(TP_INT, INPUT);
  attachInterrupt(digitalPinToInterrupt(TP_INT), touchIRQ, FALLING);

  drawScreen();
  digitalWrite(LCD_BL, HIGH);
  lastTouchMs = millis();
  Serial.printf("WHAT_TouchMini slice1 v%d ready\n", WHAT_TOUCHMINI_VERSION);
}

// TOC Loop
void loop() {
  static unsigned long lastTapMs = 0;
  unsigned long now = millis();

  if (screenOn && now - lastTouchMs > BLANK_AFTER_MS) {
    screenOn = false;
    digitalWrite(LCD_BL, LOW);
    Serial.println("blanked");
  }

  if (touchReady) {
    touchReady = false;
    int x, y;
    if (readTouch(x, y) && now - lastTapMs > 300) {
      lastTapMs = now;
      lastTouchMs = now;
      if (!screenOn) {                        // wake touch is ignored
        screenOn = true;
        digitalWrite(LCD_BL, HIGH);
        Serial.println("woke (touch ignored)");
      } else {
        handleTouch(x, y);
        gfx->fillCircle(x, y, 4, 0xFFFF);     // where it thought you touched
      }
    }
  }
  delay(10);
}
