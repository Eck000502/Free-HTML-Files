#define WHAT_C6_BRIDGE_VERSION 26123102   // Dec 31, 2026: x=replace-ready added, a/x/h need Enter (line protocol). Prior 26123101 comment audit only. Prior 26122805   // Dec 28, 2026: endpoint-command ruling (bridge declares RGB 1 = virtual color source A5 via configurator engine; endpoint identity is endpoint-command + index 1-254) - bridge itself has no bindable endpoint or defined settings, validator refuses all; configurator FA/FB/link traffic for other nodes rides SEND/TAP. Firmware exceptions: CLEARLOST signing, terminal abandon.   // Revision: YYMMDD## - bump ## on any change to this file.

// PC serial bridge, ported Dec 12, 2026 from the Nano
// WHAT_SerialBridge (now archived) to ESP32-C6. A PORT, not a rewrite: the
// serial line protocol the PC side speaks is unchanged, so
// bridge_server.py and the configurator page need no changes at
// all - only the unit on the end of the USB cable changed. What
// changed here versus the Nano app: the radio is the C6's native
// 802.15.4 behind the WHAT seam, the network light is
// the onboard WS2812, the monitor tap and the bridge-window gate
// are runtime handovers to the library (sketch defines cannot reach
// a library .cpp), and the link table follows the experiment split
// (library holds the mechanism, this app sizes it and owns the
// meaning - a bridge's meaning is deliberately none, see below).
#define APP_LINK_ENTRIES 32

// TOC Identity panel
// IDENTITY PANEL (Dec 1, 2026, Gary's design): this app's WHOAMI name
// and ability counts. A bridge declares what it is: a window with a
// network light and nothing else - no inputs, no outputs, no FETs.
// Counts are zero except RGB 1 (the onboard WS2812 network light).
// Setup_Abilities() hands this panel to the library at runtime.
#define WHAT_WHOAMI        "WHAT C6 Bridge"   // Factory name, max 24 characters.
#define WHAT_COUNT_TMPTR    0
#define WHAT_COUNT_AI       0
#define WHAT_COUNT_DI       0
#define WHAT_COUNT_DO       0
#define WHAT_COUNT_LED      0
#define WHAT_COUNT_RGB      1
#define WHAT_COUNT_FET_LOW  0
#define WHAT_COUNT_FET_HI   0
#define WHAT_COUNT_TRIAC    0
#define WHAT_COUNT_PWM      0
#define WHAT_COUNT_DISP     0
#define WHAT_NAMED_COMMAND_RESPOND_MASK 0   // Bridge BROADCASTS named commands via configurator Virtual Output; it has no bindable outputs, so it responds to none and Add Command stays grey here (Dec 28, 2026).

// ***************************
// TableOfContents:
// TOC Identity panel
// TOC Abilities builder
// TOC App link meaning
bool gblVirtualButtonDown = false;   // Temporary virtual button state (see Virtual button section).

// TOC Pin assignments
// TOC Setup
// TOC Loop
// TOC Network light
// TOC Bridge serial protocol
// TOC Tap drain
// TOC Virtual button
// ***************************

// SERIAL BRIDGE (Dec 5, 2026, Gary's design; C6 port Dec 12, 2026):
// this app turns one WHAT unit into the computer interface - a dumb
// pipe between the WHAT network and a PC. The unit does exactly
// three things:
//   1. It joins and lives on the network like any other node (base
//      behavior - identity answers, link table service - none of it
//      is app code).
//   2. It drains the library monitor tap and prints every frame
//      that passes this app's PAN filter to the serial port as a
//      TAP line. The library hook does NO filtering and NO policy;
//      the PAN policy lives here, in the app (see the tap drain).
//   3. It transmits raw WHAT messages the PC hands it on SEND lines.
// Everything else - census, rename, link editing, decoding replies
// in human terms - lives on the PC side (the Configurator folder beside this sketch: bridge_server.py hosts
// the configurator page, owns shared config + Virtual Outputs).
//
// A BRIDGE IS A WINDOW, NEVER A MASTER (Gary, Dec 9 + Dec 12,
// 2026): window mode is handed to the library in setup(), so this
// node never founds a network and its own button never broadcasts
// a net allow or arms a replacement offer. It joins an existing
// network when a real member's button allows it, like any preemie.
// There is deliberately NO physical network button: BOOT only
// prints status. Terminal abandon feeds the mailbox virtually
// and cannot found/allow in window mode. FullLink is not
// included - a window is not a pairing partner; page link editing
// is library link-table machinery and is unaffected.
//
// SERIAL PROTOCOL v1 (unchanged from the Nano bridge - text lines
// at 115200, hand-testable from a terminal like CoolTerm):
//   Unit -> PC, one line per tapped frame that passes the PAN
//   filter:
//     TAP <src4> <dst4> <pan4> <rssi>: <payload hex bytes>
//     Addresses and PAN are 4 hex digits, zero-padded; rssi is
//     decimal; the payload is verbatim, its own length byte first.
//   PC -> Unit:
//     SEND <dst4> <payload hex bytes>
//     dst4 is the WHAT destination (FFFF = broadcast). The payload
//     is the complete WHAT message exactly as on the wire: byte 0
//     is the total length (counting itself), byte 1 is total - 1,
//     bytes 2-3 are the message ID, then the data bytes. The unit
//     checks the two length bytes against the byte count; a
//     malformed SEND line is answered with a single ERR line and
//     nothing is transmitted. Blank lines and any other lines are
//     ignored silently.
//     CLEARLOST <parent4> <child4>   (Dec 26, 2026)
//     Ask the library to signed-clear one lost child slot. The PC
//     cannot sign - the security key never leaves firmware - so
//     this line is a request, and the bridge (a network member)
//     does the challenge/sign exchange itself. Malformed earns ERR.
//   Why the dst token rides OUTSIDE the payload: SET_WHOAMI_03 and
//   SET_LINK_ENTRY_0C are directed-only - their library handlers
//   refuse any frame not addressed to the receiving node - so a
//   payload-only line could never rename a node or write its link
//   table. The destination is envelope, not message; the payload
//   stays byte-for-byte the on-wire message. Information messages
//   the PC composes still broadcast as information; the receivers'
//   own link tables decide what to use. The bridge directs nothing
//   of its own.
//
// BUILD SETTINGS (Arduino IDE, esp32 package 3.3.x):
//   Board: "ESP32C6 Dev Module" - Gary's selection on his Super
//          Minis (works since Dec 10, 2026). Do not switch boards
//          for this sketch; local compiles also run under
//          "MakerGO ESP32 C6 SuperMini" as an equivalent, sizes
//          may differ slightly.
//   USB CDC On Boot: Enabled   <-- without this, Serial goes to
//          the UART0 pins and the PC server sees nothing.
//   Serial: 115200 baud (the PC server's default).
// Copy library/WHAT beside the live WHAT library (do
// not replace it); this sketch includes <WHAT.h>.
// NOTE: holding BOOT while powering up puts the C6 in download
// mode instead of running the sketch. Press BOOT only after boot.

#define USED_EEPROM_VALUE 0x80   // Same EEPROM token/layout as the other apps - a unit keeps its network identity when its app is swapped for the bridge.

#define WHAT_RADIO_ESP32C6   // Radio selection: this build drives the C6's native 802.15.4.
#include <WHAT.h>   // EXPERIMENT library (Dec 12, 2026) - not the live WHAT library.
#include <WHAT_Command.h>
// No WHAT_FullLink.h: a window does not pair (Dec 9,
// 2026, carried from the Nano bridge). The library's link-table
// service (SET/GET/REPLY) is in the base and unaffected.

// TOC Abilities builder
void Setup_Abilities(void)
{
  WHAT_AbilitiesBuilder _abilities;
  _abilities.name(WHAT_WHOAMI)
    .ability(ABILITY_TMPTR, WHAT_COUNT_TMPTR).ability(ABILITY_AI, WHAT_COUNT_AI).ability(ABILITY_DI, WHAT_COUNT_DI)
    .ability(ABILITY_DO, WHAT_COUNT_DO).ability(ABILITY_LED, WHAT_COUNT_LED).ability(ABILITY_RGB, WHAT_COUNT_RGB)
    .ability(ABILITY_FET_LOW, WHAT_COUNT_FET_LOW).ability(ABILITY_FET_HI, WHAT_COUNT_FET_HI).ability(ABILITY_TRIAC, WHAT_COUNT_TRIAC)
    .ability(ABILITY_PWM, WHAT_COUNT_PWM).ability(ABILITY_DISP, WHAT_COUNT_DISP)
    .respondsToNamed(WHAT_NAMED_COMMAND_RESPOND_MASK)
    .apply();
}

// TOC App link meaning
// LIBRARY HOLDS THE TABLE, APP CONTROLS SIZE + MEANING (Gary, Dec
// 12, 2026 evening): this app declares 32 entries of static storage
// and hands pointer+count to the library before WHAT_begin(), so
// the configurator can GET this node's table like any other. The
// meaning is deliberately none: the match callback actuates
// nothing and the validation callback refuses every SET - a
// window has no outputs to bind. The table therefore stays empty;
// census, rename, and other nodes' link editing ride through the
// SEND pipe, not through this table. No directed app registry is
// handed over either: unregistered directed messages are dropped
// by the library (default deny), while library services (identity,
// link SET/GET) still answer.
static WHAT_LinkEntry appLinkTable[APP_LINK_ENTRIES];
bool App_ValidateLinkEntry(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  (void)_endpointCommand; (void)_endpointIndex;
  (void)_source; (void)_command; (void)_channel; (void)_flags;
  return false;   // No outputs on a bridge - nothing to bind, any endpoint pair.
}
void App_OnLinkMatch(uint8_t _entry, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint16_t _value, uint8_t _flags)
{
  (void)_entry; (void)_endpointCommand; (void)_endpointIndex; (void)_source; (void)_command; (void)_channel; (void)_value; (void)_flags;
  // Deliberately nothing: a window does not actuate.
}
void Setup_LinkTable(void)
{
  WHAT_SetLinkTable(appLinkTable, APP_LINK_ENTRIES);
  WHAT_SetLinkMatchRoutine(&App_OnLinkMatch);
  WHAT_SetLinkValidateRoutine(&App_ValidateLinkEntry);
}

// TOC Pin assignments
// ESP32-C6 Super Mini: network light is the onboard WS2812
// (GPIO8); BOOT button is GPIO9, active LOW. No other wiring.
#define b_BUTTON_PIN 9    // BOOT button - status print only, NOT a network button (window mode).
#define RGB_LED_PIN 8     // Onboard WS2812 RGB LED - the network light.
#define LAMP_LEVEL 96     // WS2812 brightness 0-255, same as the C6 Range app.
#define WHITE_RED_PERCENT 12   // White balance (Ben's calibration): red scaled so white reads white.
#define YELLOW_GREEN_PERCENT 40  // Amber balance, recalibrated for the C6 WS2812 (Gary, Dec 12, 2026): the old Nano discrete-LED mix (red 50%, green 100%) read green on these; true amber is red full, green 40%.

// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC Setup
void setup() {
  Serial.begin(115200);   // USB CDC - needs "USB CDC On Boot: Enabled" in the board options.
  Serial.setTxTimeoutMs(0);   // NEVER block on prints (Dec 10, 2026, bench-found): native-USB CDC writes stall the loop when no monitor is reading. Timeout 0 = drop the print, keep the loop. TAP lines included: a dropped line beats a stalled bridge.
  pinMode(b_BUTTON_PIN, INPUT_PULLUP);
  rgbLedWrite(RGB_LED_PIN, 0, 0, 0);   // Network light off.

  Setup_Abilities();              // Identity panel, runtime handover.
  Setup_LinkTable();              // Table storage + callbacks, before WHAT_begin().
  WHAT_SetTapEnabled(true);       // Monitor tap on: copy every received frame to the ring.
  WHAT_SetBridgeWindowMode(true); // Window, never master: never found, never local allow.
  WHAT_begin();
  Serial.println(F("WHAT_Began"));
  Serial.println(F("WHAT C6 Serial Bridge - TAP out, SEND in (serial protocol v1)"));
  Serial.print(F("Bridge base v")); Serial.println(WHAT_SOFTWARE_VERSION);
  Serial.println(F("Virtual button (temporary, terminal only): a+Enter=abandon x+Enter=replace-ready (preemie) h+Enter=help"));
}

// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC Loop
void loop() {
  Loop_VirtualButton();   // TEMPORARY abandon auto-gesture sequencer (keys ride Bridge_RunLine).
  Loop_Network_Light();   // Render the mailbox network light on the WS2812.
  Loop_StatusButton();    // BOOT press prints one status line; never a network action.
  Loop_WHAT();            // Library: poll radio, classify, MAC/beacon/data/directed.
  App_TapPrint();         // Drain the tap ring: TAP lines out, PAN policy here.
  Loop_BridgeSerial();    // SEND lines in, raw transmissions out.
}

// TOC Network light
void Loop_Network_Light(void)
{
  static uint8_t _st_lastNetworkStateColor = WHAT_LIGHT_OFF;
  static uint8_t _st_lastNetworkStateBrightness = 255;
  // The mailbox button is fed ONLY by the temporary virtual
  // button (abandon ritual); there is no physical network button.
  // Window mode in the library is the second lock on the same
  // door: even a virtual press can never found or net-allow.
  gblMailbox.networkButton = gblVirtualButtonDown;
  if ((_st_lastNetworkStateColor != gblMailbox.networkStateColor) || (_st_lastNetworkStateBrightness != gblMailbox.networkStateBrightness))
  {
    _st_lastNetworkStateColor = gblMailbox.networkStateColor;
    _st_lastNetworkStateBrightness = gblMailbox.networkStateBrightness;
    uint8_t _lamp = (uint16_t)LAMP_LEVEL * gblMailbox.networkStateBrightness / 255;
    switch (gblMailbox.networkStateColor)
    {
      case WHAT_LIGHT_OFF:    rgbLedWrite(RGB_LED_PIN, 0, 0, 0); break;
      case WHAT_LIGHT_RED:    rgbLedWrite(RGB_LED_PIN, _lamp, 0, 0); break;
      case WHAT_LIGHT_GREEN:  rgbLedWrite(RGB_LED_PIN, 0, _lamp, 0); break;
      case WHAT_LIGHT_BLUE:   rgbLedWrite(RGB_LED_PIN, 0, 0, _lamp); break;
      case WHAT_LIGHT_WHITE:  rgbLedWrite(RGB_LED_PIN, (WHITE_RED_PERCENT * _lamp) / 100, _lamp, _lamp); break;
      case WHAT_LIGHT_YELLOW: rgbLedWrite(RGB_LED_PIN, _lamp, (YELLOW_GREEN_PERCENT * _lamp) / 100, 0); break;   // Amber: red full, green 40%.
      default:
        Serial.print(F("Invalid Light State : 0x")); Serial.println(gblMailbox.networkStateColor, HEX);
        gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
        break;
    }
  }
}

// BOOT button: one status line per press, for a human at a
// terminal. The PC page only parses TAP lines, so this never
// collides with the protocol.
void Loop_StatusButton(void)
{
  static bool _st_wasDown = false;
  bool _down = (digitalRead(b_BUTTON_PIN) == LOW);
  if (_down && !_st_wasDown)
  {
    Serial.print(F("Bridge status: addr "));
    Bridge_PrintAddr(mySourceAddress);
    Serial.print(F(" pan "));
    Bridge_PrintAddr(gblNetwork.panID);
    Serial.print(F(" parent "));
    Bridge_PrintAddr(gblNetwork.parentAddress);
    Serial.print(F(" state "));
    Serial.println((uint8_t)gblMailbox.networkState, DEC);
  }
  _st_wasDown = _down;
}

// *********************************************************************
// ***************  Bridge serial protocol (this app only) *************
// *********************************************************************
// TOC Bridge serial protocol
// The PC side of the pipe (see the file header for protocol v1),
// ported verbatim in behavior from the Nano bridge. Lines collect
// until Enter, then run. A line that does not start with SEND is
// not ours - a dumb pipe does not chat, so it is ignored silently.
// A line that DOES start with SEND but does not parse earns one
// ERR line and transmits nothing.
void Bridge_PrintAddr(uint16_t _addr)
{ // WHAT addresses are written as 4 hex digits everywhere - print
  // them that way, zero-padded (Gary, Dec 3, 2026).
  if (_addr < 0x1000) Serial.print('0');
  if (_addr < 0x0100) Serial.print('0');
  if (_addr < 0x0010) Serial.print('0');
  Serial.print(_addr, HEX);
}

void Loop_BridgeSerial(void)
{
  static char _line[128];   // Longest valid line: "SEND " + dst + 32 payload bytes x 3 chars = 105 chars + the terminating 0.
  static uint8_t _len = 0;
  static bool _overflow = false;   // The line ran past the buffer: it cannot be a valid SEND, but its prefix still decides ERR vs silence.
  while (Serial.available() > 0)
  {
    char _c = (char)Serial.read();
    if (_c == '\n' || _c == '\r')
    {
      if (_len > 0 || _overflow)
      {
        _line[_len] = 0;
        Bridge_RunLine(_line, _overflow);
        _len = 0;
        _overflow = false;
      }
    }
    else if (_len < (sizeof(_line) - 1))
    {
      _line[_len++] = _c;
    }
    else
    {
      _overflow = true;
    }
  }
}

// One hex digit, or -1. Shared by the SEND parser.
int8_t Bridge_HexDigit(char _c)
{
  if (_c >= '0' && _c <= '9') return (int8_t)(_c - '0');
  if (_c >= 'a' && _c <= 'f') return (int8_t)(_c - 'a' + 10);
  if (_c >= 'A' && _c <= 'F') return (int8_t)(_c - 'A' + 10);
  return -1;
}

void Bridge_RunLine(char *_line, bool _overflow)
{
  char *_p = _line;
  while (*_p == ' ') _p++;
  if (*_p == 0) return;   // Blank line: ignore silently.
  // Temporary virtual-button keys (single-char lines). The PC
  // server only ever sends SEND lines, so these cannot collide
  // with the protocol; they exist for a human at a terminal when
  // the server is not holding the port.
  if (_p[1] == 0 && (_p[0] == 'a' || _p[0] == 'A' || _p[0] == 'x' || _p[0] == 'X' || _p[0] == 'h' || _p[0] == 'H'))
  {
    VirtualButton_Key(_p[0]);
    return;
  }
  // CLEARLOST <parent4> <child4>: signed clear of one lost slot.
  // The bridge signs in firmware; the PC only names the slot.
  {
    const char *_cl = "CLEARLOST";
    bool _isClear = true;
    for (uint8_t _i = 0; _i < 9; _i++)
    {
      char _c = _p[_i];
      if (_c >= 'a' && _c <= 'z') _c -= 32;
      if (_c != _cl[_i]) { _isClear = false; break; }
    }
    if (_isClear)
    {
      if (_overflow) { Serial.println(F("ERR")); return; }
      const char *_q = _p + 9;
      uint16_t _addr[2];
      for (uint8_t _a = 0; _a < 2; _a++)
      {
        if (*_q != ' ') { Serial.println(F("ERR")); return; }
        while (*_q == ' ') _q++;
        _addr[_a] = 0;
        for (uint8_t _i = 0; _i < 4; _i++)
        {
          int8_t _v = Bridge_HexDigit(_q[_i]);
          if (_v < 0) { Serial.println(F("ERR")); return; }
          _addr[_a] = (uint16_t)((_addr[_a] << 4) | (uint8_t)_v);
        }
        _q += 4;
      }
      if (*_q != 0) { Serial.println(F("ERR")); return; }
      if (!WHAT_SecurityClearLostChild(_addr[0], _addr[1])) Serial.println(F("ERR no security key"));
      return;
    }
  }
  // Match the SEND keyword (case-insensitive).
  const char *_word = "SEND";
  for (uint8_t _i = 0; _i < 4; _i++)
  {
    char _c = _p[_i];
    if (_c >= 'a' && _c <= 'z') _c -= 32;
    if (_c != _word[_i]) return;   // Not a SEND line: ignore silently.
  }
  // The line claims to be a SEND: from here, malformed earns an ERR.
  if (_overflow) { Serial.println(F("ERR")); return; }
  _p += 4;
  if (*_p != ' ') { Serial.println(F("ERR")); return; }
  while (*_p == ' ') _p++;
  // Destination token: exactly 4 hex digits (FFFF = broadcast).
  uint16_t _dst = 0;
  for (uint8_t _i = 0; _i < 4; _i++)
  {
    int8_t _v = Bridge_HexDigit(_p[_i]);
    if (_v < 0) { Serial.println(F("ERR")); return; }
    _dst = (uint16_t)((_dst << 4) | (uint8_t)_v);
  }
  _p += 4;
  if (*_p != ' ' && *_p != 0) { Serial.println(F("ERR")); return; }
  // Payload tokens: exactly 2 hex digits each, one WHAT message's worth.
  uint8_t _bytes[NUM_PAYLOAD_BYTES];
  uint8_t _n = 0;
  while (*_p != 0)
  {
    while (*_p == ' ') _p++;
    if (*_p == 0) break;
    if (_n >= NUM_PAYLOAD_BYTES) { Serial.println(F("ERR")); return; }
    int8_t _hi = Bridge_HexDigit(_p[0]);
    int8_t _lo = Bridge_HexDigit(_p[1]);   // Safe at the string's end: _p[1] is the terminating 0, which is not a hex digit.
    if (_hi < 0 || _lo < 0) { Serial.println(F("ERR")); return; }
    _bytes[_n++] = (uint8_t)((_hi << 4) | _lo);
    _p += 2;
    if (*_p != ' ' && *_p != 0) { Serial.println(F("ERR")); return; }
  }
  // The message must carry its own consistent lengths - byte 0 is
  // the total (counting itself), byte 1 is total - 1. A message
  // that disagrees with itself does not go on the air.
  if (_n < 3 || _bytes[0] != _n || _bytes[1] != _n - 1) { Serial.println(F("ERR")); return; }
  // Transmit the payload verbatim, as a data frame from this unit.
  // The destination is envelope (see the file header); the payload
  // is byte-for-byte the on-wire message the PC composed.
  WHAT_Packet _pkt;
  _pkt.WHAT_DATA_MESSAGE;
  _pkt.pan_id = gblNetwork.panID;
  _pkt.destination = _dst;
  _pkt.sourceaddress = mySourceAddress;
  for (uint8_t _i = 0; _i < _n; _i++) _pkt.payload[_i] = _bytes[_i];
  WHAT_TransmitPacket(_pkt);
}

// TOC Tap drain
// TAP DRAIN (Dec 5, 2026 design, C6 port Dec 12, 2026): drain the
// library tap ring. The library hook did NO filtering - the PAN
// policy lives HERE, in the app: a frame passes if this unit has
// no PAN yet (preemie, gblNetwork.panID == 0xFFFF), or the frame's
// PAN is ours, or the frame rode the broadcast PAN (0xFFFF - how
// PAN-less joining units knock). Passing frames print as
// protocol-v1 TAP lines; non-passing frames are silently skipped.
// NON-BLOCKING DRAIN: at most FOUR lines are printed per call
// (Dec 12, 2026: one line per loop let dump+color bursts lap the
// ring; four keeps up without letting prints own the loop), and
// Serial.setTxTimeoutMs(0) means a full USB buffer drops the print
// instead of stalling the loop - the tap must never slow the
// network down. If the ring wraps first, that line is lost, by
// design; the ring is 8 deep on the C6 (the Nano bridge ran 3).
void App_TapPrint(void)
{
  uint8_t _printed = 0;
  while ((gblTapRead != gblTapWrite) && (_printed < 4))
  { // The ring has grown since our last cycle: pull the next frame.
    WHAT_TapFrame *_frame = &gblTapRing[gblTapRead];
    bool _pass = (gblNetwork.panID == 0xFFFF) || (_frame->panID == gblNetwork.panID) || (_frame->panID == GLOBAL_PANID);
    gblTapRead++;
    if (gblTapRead >= WHAT_TAP_RING_DEPTH) gblTapRead = 0;
    if (!_pass) continue;   // Skipping is free: keep looking for a frame to print.
    Serial.print(F("TAP "));
    Bridge_PrintAddr(_frame->source);
    Serial.print(' ');
    Bridge_PrintAddr(_frame->destination);
    Serial.print(' ');
    Bridge_PrintAddr(_frame->panID);
    Serial.print(' ');
    Serial.print(_frame->rssi, DEC);
    Serial.print(':');
    for (uint8_t _i = 0; _i < _frame->length; _i++)
    {
      Serial.print(F(" "));
      if (_frame->payload[_i] < 0x10) Serial.print('0');
      Serial.print(_frame->payload[_i], HEX);
    }
    Serial.println();
    _printed++;
  }
}

// TOC Virtual button
// TEMPORARY VIRTUAL BUTTON (Dec 12, 2026, Gary): BOOT at power is
// download mode, so the hold-at-power abandon gesture cannot run
// on a C6. Until real hardware is connected, single-char serial
// lines are the button: a = abandon
// (auto-plays hold-release-press into the library reset ritual:
// bounded ABANDON retries, wipe, whoami survives, link entries
// cleared), h = help. These are non-SEND lines the PC server never
// sends, so the TAP/SEND protocol is untouched; while the server
// holds the port, stop it to type keys from a terminal. Window
// mode still gates founding and net allow - a virtual press can
// abandon, never admit. Remove this section (and its loop call,
// mailbox feed, and Bridge_RunLine key check) with real hardware.
static uint8_t _st_abandonStep = 0;
static unsigned long _st_abandonAt = 0;
void VirtualButton_Key(char _c)
{
  if (_c == 'a' || _c == 'A')
  {
    gblVirtualButtonDown = true;   // Held BEFORE arming: the ritual samples the button first.
    if (WHAT_RequestPreemieReset())
    {
      _st_abandonStep = 1;
      _st_abandonAt = millis() + 800;
      Serial.println(F("Abandon: hold-release-press playing - watch for preemie restored"));
    }
    else
    {
      gblVirtualButtonDown = false;
      Serial.println(F("Abandon: already a preemie, nothing to abandon"));
    }
  }
  else if (_c == 'x' || _c == 'X')
  {
    if (WHAT_RequestReplaceReady()) Serial.println(F("Replace-ready: searching as replacement - steady white, flagged offers only"));
    else Serial.println(F("Replace-ready refused: not a preemie (abandon first)"));
  }
  else
  {
    Serial.println(F("Virtual button (temporary, terminal only): a+Enter=abandon x+Enter=replace-ready (preemie) h+Enter=help"));
  }
}
void Loop_VirtualButton(void)
{
  // Abandon auto-gesture sequencer: hold 800 ms, release 800 ms,
  // press 800 ms, release - the physical ritual, played by timer.
  if (_st_abandonStep != 0 && millis() >= _st_abandonAt)
  {
    _st_abandonStep++;
    _st_abandonAt = millis() + 800;
    if (_st_abandonStep == 2) gblVirtualButtonDown = false;
    else if (_st_abandonStep == 3) gblVirtualButtonDown = true;
    else { gblVirtualButtonDown = false; _st_abandonStep = 0; }
  }
}
