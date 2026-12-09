#define WHAT_SERIAL_BRIDGE_VERSION 26120909   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Pin assignments
// TOC Setup
// TOC Loop
// TOC Network button and light
// TOC Bridge serial protocol
// TOC Tap drain
// ***************************

// SERIAL BRIDGE (Dec 5, 2026, Gary's design): this app turns one WHAT
// unit into the computer interface - a dumb pipe between the WHAT
// network and a PC. The unit does exactly three things:
//   1. It joins and lives on the network like any other node (that is
//      all base behavior - network button, network light, identity
//      answers, the link table - none of it is app code).
//   2. It drains the base monitor tap (WHAT_TAP - see gblTapRing in
//      z_WHAT.h and WHAT_TapDump in z_WHAT.ino) and prints every frame
//      that passes this app's PAN filter to the serial port as a TAP
//      line. The base hook does NO filtering and NO policy; the PAN
//      policy lives here, in the app (see the tap drain below).
//   3. It transmits raw WHAT messages the PC hands it on SEND lines.
// Everything else - census, rename, link editing, decoding replies in
// human terms - moved to the PC side (PC/bridge_server.py hosts
// PC/WHAT_Bridge.html on the home network). The base tester commands
// that used to live in this file (C census, N rename, RESIGN, S raw
// send, H help, Dec 3, 2026) were REMOVED Dec 5, 2026: the features
// were never the unit's - the tester app was composing them out of
// ordinary network messages, and the PC now composes the same messages
// and sends them through this pipe. A bridge unit carries no features
// at all, which is also what the Nano's flash budget wants.
//
// SERIAL PROTOCOL v1 (text lines at 115200, so Gary can hand-test the
// unit from a terminal like CoolTerm):
//   Unit -> PC, one line per tapped frame that passes the PAN filter:
//     TAP <src4> <dst4> <pan4> <rssi>: <payload hex bytes>
//     Addresses and PAN are 4 hex digits, zero-padded; rssi is decimal;
//     the payload is printed verbatim, its own length byte first.
//   PC -> Unit:
//     SEND <dst4> <payload hex bytes>
//     dst4 is the WHAT destination (FFFF = broadcast). The payload is
//     the complete WHAT message exactly as on the wire: byte 0 is the
//     total length (counting itself), byte 1 is total - 1, bytes 2-3
//     are the message ID, then the data bytes. The unit checks the two
//     length bytes against the byte count; a malformed SEND line is
//     answered with a single ERR line and nothing is transmitted.
//     Blank lines and any other lines are ignored silently.
//   Why the dst token rides OUTSIDE the payload: SET_WHOAMI_03 and
//   SET_LINK_ENTRY_03 are directed-only - their base handlers refuse
//   any frame not addressed to the receiving node - so a payload-only
//   line could never rename a node or write its link table. The
//   destination is envelope, not message; the payload stays
//   byte-for-byte the on-wire message.
//
// The base's own monitor dials (RX_MONITOR etc., z_WHAT.h) may also
// print on this serial port in bench builds; the PC server passes
// every line through and the page only parses TAP lines, so the two
// never collide.
//
// One known mismatch, carried over from the tester: the identity panel
// in z_WHAT.h (WHAT_COUNT_*) still declares the RemoteControl IO set
// (TMPTR 1, AI 3, DI 3, DO 3, RGB 1, FET_LOW 3). The board still HAS
// that hardware; this app just does not drive it, and the bridge
// unit's own identity replies report the panel as it stands. The panel
// lives in a base file, so changing it is a base edit, not an app edit.
//
// *** NEVER FORGET - KNOWN UNRESOLVED ISSUE (Dec 9, 2026, Gary) ***
// This bridge build, sitting in a NON-FOUNDER member seat, cannot
// originate a successful join: press its network button to allow a
// searching preemie and the allow is built correctly (narration
// verified: button seen, temp echo correct, offer correct) yet no
// other unit acts on it - the founder offers nothing and the preemie
// never takes this unit's offer. Pressing the founder's button joins
// the preemie instantly. Bench-proven repeatable on two physical
// units (unit3 and unit0) and two seats (0002 and 0001); the plain
// app build on the same hardware, same seat, works immediately, and
// this build as FOUNDER admits children normally. The mechanism was
// never named: desk diffs cleared the shared base (identical except
// the WHAT_TAP hook, the narration, and the version stamp), the temp
// echo, and the join cooldown; a transmit-queue bunching theory was
// considered and dismissed by Gary as too unlikely to explain a
// failure this repeatable. GARY'S RULING (Dec 9, 2026): a bridge is a
// window on the network - it should never need to found a network or
// button-allow a join, so the path is outside this app's job and the
// issue is PARKED, not fixed. Do not delete this note: if the symptom
// ever matters again, the full record is in the goal files
// (WHAT_Bridge_Page_And_Command_Entries_2026-12-07.md and
// WHAT_Bridge_LeafJoin_DeskDiff_2026-12-09.md). A matching marker
// sits at WHAT_TapDump in z_WHAT.ino - the tap is the bridge build's
// most visible difference, named there as a landmark, NOT as a
// proven cause.

#define USED_EEPROM_VALUE 0x81   // This value is stored in EEPROM_USED_FLAG_LOCATION to show this is not a fresh installation. (0x81, Dec 9, 2026: matches the full app's token on the rebuild base - 7-byte child records, link block at 0x74..0xF5 (8-byte entries with the value byte, command/value Slice A), whoami at 0xF6 - so a unit keeps its network identity when its app is swapped for the bridge; the bump wipes identity, tables and names once, so all units come up preemie with factory names on first boot.) The base reads this define from the app file.

#define NANO_REMOTE_BOARD  1

#define WHAT_TAP 1   // MONITOR TAP (Dec 5, 2026): the bridge is the tap's reason to exist - turn the base's monitor tap ON. The switch also CREATES the tap's 3-deep ring buffer (gblTapRing in z_WHAT.h) and hooks the receive path (WHAT_TapDump in z_WHAT.ino) - the buffer is a condition of the switch, so the hook never exists without somewhere to dump. Comment this line out and the tap vanishes from the build: no tap code, no ring RAM, and the tap drain below compiles away with it.

#include "z_WHAT.h"  // Wireless zigbee communications.
#include "z_WHAT_Command.h"      // zigbee communications definitions.
// FULLLINK LEFT OUT OF THE BRIDGE BUILD (Dec 9, 2026, Gary): the bridge will (maybe) never need to do a full link - it is a window on the network, not a pairing partner. The include is commented out, which also frees the ~2,260 bytes the linking narration (CHILD_MONITOR) needs in this folder. The FullLink files stay in the folder, dormant; restore by uncommenting. Page link editing is base link-table machinery and is unaffected.
//#include "z_WHAT_FullLink.h"   // -FULL LINK routine- as part of the WHAT system.

#ifdef NANO_REMOTE_BOARD
   #define WHAT_CHIP_SELECT 10   // Hardware chip select pin for hardware 220319
#endif
Mrf24j mrf(WHAT_CHIP_SELECT);   // The radio object - the base drives it (mrf.init() in WHAT_begin).

// TOC Pin assignments
// ************* Input/Output pin assignments *******************************
// **************************************************************************
// **************************************************************************
#ifdef NANO_REMOTE_BOARD
  #define o_FET1_PIN A0  //Active High Low side drive FET
  #define o_FET2_PIN A1
  #define o_FET3_PIN A2
  #define ANALOG1_PIN A3  // Analog input
  #define ANALOG2_PIN A4
  #define ANALOG3_PIN A5
  #define DIGITAL1_PIN A3 // the analog inputs can also be used as digital.
  #define DIGITAL2_PIN A4
  #define DIGITAL3_PIN A5
  #define DIGITALxtra1 6
  #define DIGITALxtra2 7
  #define DIGITALxtra3 8
  #define DIGITALxtra4 9
  #define BATTERYMEASUREPIN A6
  #define b_BUTTON_PIN 2

  // ************* Onboard LEDs ****************************************
  #define b_RED_RGB_PIN 5   // Remote zigbee hardware
  #define b_GREEN_RGB_PIN 4
  #define b_BLUE_RGB_PIN 3
  #define WHITE_RED_PERCENT 12   // White balance for WHAT_LIGHT_WHITE: the red die runs much brighter than green/blue at the same drive, so full-on red makes "white" read as red. 12% produces the same 225 PWM value as Ben's Arduino calibration (red scaled to 30/255). Green/blue stay full.
  #define YELLOW_RED_PERCENT 50   // Gary's bench calibration (Nov 29, 2026): yellow balance for WHAT_LIGHT_YELLOW (the Amber alert) - red + green, blue off.
#endif

// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC Setup
void setup() {
  Serial.begin(115200);
  // The FET pins sit as defined-off outputs (this app never drives them,
  // but the pins should not float if the FullLink tables name them).
  pinMode(o_FET1_PIN, OUTPUT);
  pinMode(o_FET2_PIN, OUTPUT);
  pinMode(o_FET3_PIN, OUTPUT);
  digitalWrite(o_FET1_PIN, LOW);
  digitalWrite(o_FET2_PIN, LOW);
  digitalWrite(o_FET3_PIN, LOW);

  Setup_LEDs(); // LEDs are used in network setup.
  Setup_Button_Light(); // This is IF the button/light is installed.
  Loop_Network_Button_Light(); //(this routine) monitors the pushbutton.

  WHAT_begin();
  Serial.println(F("WHAT_Began"));
  Serial.println(F("WHAT Serial Bridge - TAP out, SEND in (serial protocol v1)"));
  Serial.print(F("Bridge base v")); Serial.println(WHAT_SOFTWARE_VERSION);

#ifdef __WHAT_FULLLINK_h
  // FULL LINK: the link layer's pin tables, then begin (registers the
  // link messages and the value commands in the base). The bridge keeps
  // the link layer alive - the table itself lives in the base, and the
  // PC reads and writes it by message, through this pipe.
  gblLinkIO.inputPin[0] = ANALOG1_PIN;
  gblLinkIO.inputPin[1] = ANALOG2_PIN;
  gblLinkIO.inputPin[2] = ANALOG3_PIN;
  gblLinkIO.outputPin[0] = o_FET1_PIN;
  gblLinkIO.outputPin[1] = o_FET2_PIN;
  gblLinkIO.outputPin[2] = o_FET3_PIN;
  WHAT_LINK_begin();
#endif
}

// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC Loop
void loop() {
  Loop_Network_Button_Light();    // checks the RAW button reserved for networking, and outputs the light state.
  Loop_WHAT(); // WHAT.ino -  Monitors and communicates for Wireless Home Automation and Telemetry
  App_TapPrint();   // Bridge (this file only): drain the tap ring and print any frame that passes this app's PAN filter as a TAP line.
#ifdef __WHAT_FULLLINK_h
  Loop_WHAT_LINK(); // FullLink pairing state machine. Runs after Loop_WHAT so it sees this pass's packets.
#endif
  Loop_BridgeSerial();   // Bridge (this file only): SEND lines in, raw transmissions out.
}
// *********************************************************************
// ***************  Setup Routines *************************************
// *********************************************************************

void Setup_LEDs(void)
{
  pinMode(b_RED_RGB_PIN,OUTPUT);
  pinMode(b_GREEN_RGB_PIN,OUTPUT);
  pinMode(b_BLUE_RGB_PIN,OUTPUT);
  digitalWrite(b_RED_RGB_PIN,HIGH);  // Lights are active LOW
  digitalWrite(b_GREEN_RGB_PIN,HIGH);
  digitalWrite(b_BLUE_RGB_PIN,HIGH);
}
// *************
void  Setup_Button_Light(void)
{
  pinMode(b_BUTTON_PIN,INPUT_PULLUP);
}
// *********************************************************************
// ***************  Loop Routines **************************************
// *********************************************************************
// TOC Network button and light
void Loop_Network_Button_Light(void)    // checks the RAW button reserved for networking, and outputs the light state.
{
  /*  This does not make sense at first, however by operating the network button and light
   *   through variables, the Zigbee is passed a pointer to the variables, and the actual
   *   state of the light and button can be either hardwired, on a touchscreen, or even
   *   completely remote through the Zigbee connection!  The variables are the virtual state
   *   of the input and output no matter what form that I/O takes.
   */

  static uint8_t _LastNetworkStateColor = WHAT_LIGHT_OFF;   // initialize the value as invalid so it will get the initial color updated.
  gblMailbox.networkButton = !digitalRead(b_BUTTON_PIN);   // Button is active LOW.  Read the state of the physical button designated for networking, and put it in the holding variable.

  if(_LastNetworkStateColor != gblMailbox.networkStateColor )
  {
    _LastNetworkStateColor = gblMailbox.networkStateColor;
    switch(gblMailbox.networkStateColor)
    {
      case WHAT_LIGHT_OFF:
        digitalWrite(b_RED_RGB_PIN,HIGH);   //Light off.
        digitalWrite(b_GREEN_RGB_PIN,HIGH);
        digitalWrite(b_BLUE_RGB_PIN,HIGH);
        break;

     case WHAT_LIGHT_RED:
        digitalWrite(b_RED_RGB_PIN,LOW);    // Red light.
        digitalWrite(b_GREEN_RGB_PIN,HIGH);
        digitalWrite(b_BLUE_RGB_PIN,HIGH);
        break;

    case WHAT_LIGHT_GREEN:
        digitalWrite(b_RED_RGB_PIN,HIGH);  //Light Green
        digitalWrite(b_GREEN_RGB_PIN,LOW);
        digitalWrite(b_BLUE_RGB_PIN,HIGH);
        break;

    case WHAT_LIGHT_BLUE:
        digitalWrite(b_RED_RGB_PIN,HIGH);  //Light Blue
        digitalWrite(b_GREEN_RGB_PIN,HIGH);
        digitalWrite(b_BLUE_RGB_PIN,LOW);
        break;

    case WHAT_LIGHT_WHITE:
        analogWrite(b_RED_RGB_PIN, 255 - ((WHITE_RED_PERCENT * 255) / 100));  //Light White - red dimmed to WHITE_RED_PERCENT (active LOW: the PWM value is the OFF fraction). The other cases use digitalWrite on this pin, which cancels the PWM again.
        digitalWrite(b_GREEN_RGB_PIN,LOW);
        digitalWrite(b_BLUE_RGB_PIN,LOW);
        break;

    case WHAT_LIGHT_YELLOW:
        analogWrite(b_RED_RGB_PIN, 255 - ((YELLOW_RED_PERCENT * 255) / 100));  //Light Yellow (the Amber alert) - red dimmed to YELLOW_RED_PERCENT (active LOW: the PWM value is the OFF fraction, same convention as WHAT_LIGHT_WHITE).
        digitalWrite(b_GREEN_RGB_PIN,LOW);
        digitalWrite(b_BLUE_RGB_PIN,HIGH);
        break;

     default:
        Serial.print("Invalid Light State : 0x");Serial.println(gblMailbox.networkStateColor,HEX);
        gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
        break;
    }

  }
}

// *********************************************************************
// ***************  Bridge serial protocol (this app only) *************
// *********************************************************************
// TOC Bridge serial protocol
// The PC side of the pipe (see the file header for protocol v1). Lines
// collect until Enter, then run. A line that does not start with SEND
// is not ours - a dumb pipe does not chat, so it is ignored silently.
// A line that DOES start with SEND but does not parse earns one ERR
// line and transmits nothing: a hand-typed mistake in a terminal gets
// feedback instead of airtime.
void Bridge_PrintAddr(uint16_t _addr)
{ // WHAT addresses are written as 4 hex digits everywhere (0111, 1000) -
  // print them that way, zero-padded, so a TAP line reads as addresses
  // and not as decimal counts (Gary, Dec 3, 2026).
  if (_addr < 0x1000) Serial.print('0');
  if (_addr < 0x0100) Serial.print('0');
  if (_addr < 0x0010) Serial.print('0');
  Serial.print(_addr, HEX);
}

void Loop_BridgeSerial(void)
{
  static char _line[96];   // Longest valid line: "SEND " + dst + 28 payload bytes x 3 chars = 93 chars + the terminating 0.
  static uint8_t _len = 0;
  static bool _overflow = false;   // The line ran past the buffer: it cannot be a valid SEND (too long), but its prefix still decides ERR vs silence.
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
  // Match the SEND keyword (case-insensitive, like the old tester words).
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
  // The message must carry its own consistent lengths - byte 0 is the
  // total (counting itself), byte 1 is total - 1 - the base's own
  // discipline since the Nov 25, 2026 claim-check fix. A message that
  // disagrees with itself does not go on the air.
  if (_n < 4 || _bytes[0] != _n || _bytes[1] != _n - 1) { Serial.println(F("ERR")); return; }
  // Transmit the payload verbatim, as a data frame from this unit - the
  // same packet shape the base's own hand-built sends use (the tester's
  // S command built its packet through WHAT_TxStart; a verbatim payload
  // already carries its lengths and MID, so it is copied, not rebuilt).
  WHAT_Packet _pkt;  // Make a temporary transmit packet
  _pkt.WHAT_DATA_MESSAGE;
  _pkt.pan_id = gblNetwork.panID;
  _pkt.destination = _dst;
  _pkt.sourceaddress = mySourceAddress;
  for (uint8_t _i = 0; _i < _n; _i++) _pkt.payload[_i] = _bytes[_i];
  WHAT_TransmitPacket(_pkt);
}

// TOC Tap drain
// TAP DRAIN (Dec 5, 2026, this app only): drain the base's tap ring.
// The base hook did NO filtering - the PAN policy lives HERE, in the
// app: a frame passes if this unit has no PAN yet (preemie / founding,
// gblNetwork.panID == 0xFFFF), or the frame's PAN is ours, or the frame
// rode the broadcast PAN (0xFFFF - how PAN-less joining units knock).
// Passing frames print as protocol-v1 TAP lines (see the file header);
// non-passing frames are silently skipped, and the read index advances
// either way. With WHAT_TAP undefined (the define above commented out)
// this compiles to nothing at all.
// NON-BLOCKING DRAIN (Dec 9, 2026): the drain may not hold up the WHAT
// loop. The old drain printed EVERY waiting frame back to back, and
// Serial.print blocks when the UART TX buffer fills - so a busy radio
// window could stretch the loop (and delay the network button, which
// is only sampled at the top of it) by the whole backlog. Now: frames
// that fail the PAN filter are still skipped freely (skipping costs no
// serial time), but a passing frame's line is started ONLY when the
// TX buffer is completely empty, and at most ONE line is printed per
// call. A busy buffer leaves the frame waiting in the ring for the
// next pass; if the ring wraps first, that line is lost - the tap
// must never slow the network down (the Dec 5 note in WHAT_TapDump).
#ifdef SERIAL_TX_BUFFER_SIZE
  #define TAP_TX_EMPTY (SERIAL_TX_BUFFER_SIZE - 1)  // availableForWrite() reading when the TX buffer is empty.
#else
  #define TAP_TX_EMPTY 63
#endif
void App_TapPrint(void)
{
#ifdef WHAT_TAP
  while (gblTapRead != gblTapWrite)
  { // The ring has grown since our last cycle: pull the next frame.
    WHAT_TapFrame *_frame = &gblTapRing[gblTapRead];
    bool _pass = (gblNetwork.panID == 0xFFFF) || (_frame->panID == gblNetwork.panID) || (_frame->panID == GLOBAL_PANID);
    if (!_pass)
    { // Skipping is free: advance and keep looking for a frame to print.
      gblTapRead++;
      if (gblTapRead >= WHAT_TAP_RING_DEPTH) gblTapRead = 0;
      continue;
    }
    // A frame worth printing. Start its line only with an empty TX
    // buffer; if the buffer is still draining a previous line, leave
    // this frame in the ring and try again next pass.
    if (Serial.availableForWrite() < TAP_TX_EMPTY) return;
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
    gblTapRead++;
    if (gblTapRead >= WHAT_TAP_RING_DEPTH) gblTapRead = 0;
    return; // One printed line per pass, by design.
  }
#endif
}
