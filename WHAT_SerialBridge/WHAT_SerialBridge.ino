#define WHAT_BASE_TESTER_VERSION 26120502   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Pin assignments
// TOC Setup
// TOC Loop
// TOC Network button and light
// TOC Tester setup
// TOC Tester serial commands
// TOC Tester identity replies
// TOC Tap proof print
// ***************************

// BASE TESTER (Dec 3, 2026, Gary's direction): this app replaces the
// RemoteControl app in the lead folder. The RemoteControl behaviors - the
// PWM sweep, simulated inputs, FET output handlers, temperature sends -
// are OUT (the full app survives in the frozen WHAT_RemoteControlFullLink
// folder). What remains is the hardware shell every app needs (network
// button, network light, radio object) plus a serial command set for
// exercising the WHAT BASE: identity census, rename, resign, and a raw
// message send. EVERYTHING tester-specific lives in THIS app file - the
// base files are untouched, and a production app would not carry any of
// it. The same build loads into every bench unit; a unit's identity
// comes from its EEPROM, not from different code.
//
// Serial commands (type into the Serial Monitor at 115200, Enter sends):
//   C              - census: broadcast GET_IDENTITY (abilities + whoami);
//                    replies print DECODED (see Tester identity replies).
//   N 1001 Name    - rename unit 1001 to Name (directed SET_WHOAMI).
//                    No name (just "N 1001") erases its EEPROM name.
//   RESIGN         - this unit sends its parent the ABANDON (the same
//                    message the button ritual sends), gives the parent
//                    a grace window to blank and save the slot, then
//                    restores itself to preemie. Local to the unit the
//                    cable is plugged into - nothing about the command
//                    crosses the air. A founder resets directly (it has
//                    no parent to tell); a preemie does nothing.
//   S 1001 F034 03 - raw send: destination, message ID (hex), then
//                    payload bytes (hex, one byte per token). Any
//                    message in the dictionary can be sent this way.
//   H              - print the command list again.
//
// The sniffer Gary used to run is the base's RX_MONITOR dial: it prints
// raw traffic as it arrives, before the PAN filter, so a tester unit
// hears the whole channel, not just its own mail - and this one can talk
// back. The bench build runs with RX_MONITOR + PROOF_MONITOR +
// IDENTITY_MONITOR dialed in (see the monitor panel in z_WHAT.h).
//
// MONITOR TAP PROOF (Dec 5, 2026): this folder is the serial bridge's
// home. The base now carries Gary's monitor tap (WHAT_TAP - see
// gblTapRing in z_WHAT.h and WHAT_TapDump in z_WHAT.ino): the base hook
// does NO filtering and NO policy - it just dumps every received frame
// into a 3-deep ring buffer and carries on. This app defines WHAT_TAP
// (below), drains the ring on its cycle, applies the PAN filter HERE,
// in the app (App_TapPrint), and prints each passing frame raw - the
// first proof that a bridge unit can SEE the whole network. The full
// bridge app (serial pass-through both ways, the PC page) comes later.
//
// One known mismatch, Gary's call when he wants it: the identity panel
// in z_WHAT.h (WHAT_COUNT_*) still declares the RemoteControl IO set
// (TMPTR 1, AI 3, DI 3, DO 3, RGB 1, FET_LOW 3). The board still HAS
// that hardware; this app just does not drive it. The panel lives in a
// base file, so changing it is a base edit, not an app edit.

#define USED_EEPROM_VALUE 0x7D   // This value is stored in EEPROM_USED_FLAG_LOCATION to show this is not a fresh installation. (0x7D to match the Nov 24, 2026 base EEPROM layout - 32-bit latchkeys.) The base reads this define from the app file.

#define NANO_REMOTE_BOARD  1

#define WHAT_TAP 1   // MONITOR TAP (Dec 5, 2026): this app is the bridge proof - turn the base's monitor tap ON. The switch also CREATES the tap's 3-deep ring buffer (gblTapRing in z_WHAT.h) and hooks the receive path (WHAT_TapDump in z_WHAT.ino) - the buffer is a condition of the switch, so the hook never exists without somewhere to dump. Comment this line out and the tap vanishes from the build: no tap code, no ring RAM, and App_TapPrint below compiles away with it.

#include "z_WHAT.h"  // Wireless zigbee communications.
#include "z_WHAT_Command.h"      // zigbee communications definitions.
#include "z_WHAT_FullLink.h"   // -FULL LINK routine- as part of the WHAT system.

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

  Setup_Tester();   // Register the identity reply handlers + print the command list.

#ifdef __WHAT_FULLLINK_h
  // FULL LINK: the link layer's pin tables, then begin (registers the
  // link messages and the value commands in the base). The tester keeps
  // the pairing ritual available; it just generates no value traffic of
  // its own for the tables to dispatch.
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
  App_TapPrint();   // MONITOR TAP proof (this file only): drain the tap ring and print any frame that passes this app's PAN filter.
#ifdef __WHAT_FULLLINK_h
  Loop_WHAT_LINK(); // FullLink pairing state machine. Runs after Loop_WHAT so it sees this pass's packets.
#endif
  Loop_TesterSerial();   // The tester's serial command set (this file only).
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
// ***************  Tester (this app only - NOT base) ******************
// *********************************************************************
// TOC Tester setup
void Setup_Tester(void)
{
  // The base deliberately registers NO handler for the identity replies -
  // interpretation lives on the asking side (the configurator's job).
  // The tester is that asking side: it registers its own decoders.
  RegisterWHATMessage (REPLY_ABILITIES_03, &App_Rx_REPLY_ABILITIES_03);
  RegisterWHATMessage (REPLY_WHOAMI_03, &App_Rx_REPLY_WHOAMI_03);
  Tester_Help();
}

void Tester_Help(void)
{
  Serial.println(F("BASE TESTER commands: C = census | N 1001 Name = rename | RESIGN = abandon + preemie | S 1001 F034 03 = raw send | H = help"));
}

// TOC Tester serial commands
bool _resignPending = false;    // A RESIGN is inside its grace window (see the R command).
uint32_t _resignAt = 0;         // millis() when the grace window ends and the reset fires.
void Tester_PrintAddr(uint16_t _addr)
{ // WHAT addresses are written as 4 hex digits everywhere (0111, 1000) -
  // print them that way, zero-padded, so a census reads as addresses and
  // not as decimal counts (Gary, Dec 3, 2026). MIDs print the same way.
  if (_addr < 0x1000) Serial.print('0');
  if (_addr < 0x0100) Serial.print('0');
  if (_addr < 0x0010) Serial.print('0');
  Serial.print(_addr, HEX);
}
// Line-based: characters collect until Enter, then the line runs.
// Addresses and message IDs are typed in hex - the same digits the
// bench already reads (address 1001 is hex 1001 in WHAT's storage).
void Loop_TesterSerial(void)
{
  static char _line[48];
  static uint8_t _len = 0;
  if (_resignPending && (int32_t)(millis() - _resignAt) >= 0)
  { // The RESIGN grace window has run out: the parent has had its chance to blank and save the slot.
    _resignPending = false;
    WHAT_CompletePreemieReset();
  }
  while (Serial.available() > 0)
  {
    char _c = (char)Serial.read();
    if (_c == '\n' || _c == '\r')
    {
      if (_len > 0)
      {
        _line[_len] = 0;
        Tester_RunLine(_line);
        _len = 0;
      }
    }
    else if (_len < (sizeof(_line) - 1))
    {
      _line[_len++] = _c;
    }
  }
}

void Tester_RunLine(char *_line)
{
  // Split off the first token (the command word).
  char *_p = _line;
  while (*_p == ' ') _p++;
  char _cmd = *_p;
  if (_cmd >= 'a' && _cmd <= 'z') _cmd -= 32;   // Commands are case-insensitive.
  char *_rest = _p + 1;
  while (*_rest == ' ') _rest++;

  if (_cmd == 'H' || _cmd == '?')
  {
    Tester_Help();
    return;
  }
  if (_cmd == 'C')
  { // Census: ask every member for abilities + whoami. Replies print decoded as they arrive.
    Tx_GET_IDENTITY_03(GLOBAL_DESTINATION, 3);
    Serial.println(F("census asked - replies follow"));
    // Note: a unit never hears its own broadcast, so the asker does not
    // appear in its own census - run C from another unit to see it. (A
    // self-print was tried Dec 3, 2026 and cut: it cost ~500 bytes of
    // flash this chip does not have to spare. The Teensy configurator
    // has room for it.)
    return;
  }
  if (_cmd == 'N')
  { // Rename: N <addr> <name...> - the name is the rest of the line and may contain spaces; no name erases the EEPROM name.
    char *_name;
    uint16_t _addr = (uint16_t)Tester_HexToken(_rest, &_name);
    while (*_name == ' ') _name++;
    Tx_SET_WHOAMI_03(_addr, _name);
    Serial.print(F("rename sent to "));
    Tester_PrintAddr(_addr);
    Serial.print(F(": '"));
    Serial.print(_name);
    Serial.println(F("'"));
    return;
  }
  if (_cmd == 'R')
  { // RESIGN: the whole word is required - a stray single character on the serial line must not be able to resign a unit. Anything else starting with R is refused with a hint.
    const char *_word = "RESIGN";
    bool _isResign = true;
    for (uint8_t _i = 0; _i < 6; _i++)
    {
      char _c = _p[_i];
      if (_c >= 'a' && _c <= 'z') _c -= 32;
      if (_c != _word[_i]) { _isResign = false; break; }
    }
    if (_isResign && _p[6] != 0 && _p[6] != ' ') _isResign = false;
    if (!_isResign)
    {
      Serial.println(F("did you mean RESIGN? (the whole word resigns this unit)"));
      return;
    }
    if (mySourceAddress == 0xFFFF)
    {
      Serial.println(F("RESIGN: already a preemie - nothing to resign"));
      return;
    }
    if (mySourceAddress == 0)
    { // Founder: nobody to hand the slot back to - reset directly. The
      // test is my OWN address, NOT parentAddress: the founder's
      // address is 0, so a founder's CHILD also has parentAddress 0 -
      // and it has a real parent to abandon to. (Bench catch, Dec 3,
      // 2026: the first version tested parentAddress and read a
      // founder's child as the founder - it reset without ever sending
      // the abandon, the founder never released 0001, the rejoin took
      // 0003, and the stale record lit Amber. Same trap as the
      // ADDRESS-0 note in the base's Silver watch - same day, same fix.)
      Serial.println(F("RESIGN: founder - resetting to preemie directly"));
      WHAT_CompletePreemieReset();
      return;
    }
    // Member: send the same ABANDON the button ritual sends (proof of
    // the latchkey, never the latchkey), then reset after a grace window.
    // The parent blanks and saves the slot when the ABANDON arrives -
    // that is the half that matters to the network. The ritual's own
    // confirmation wait reads base-internal state (gblRxFlags lives in
    // z_WHAT.ino, not the header), so an app cannot enter it honestly;
    // this reaches the same end state the ritual reaches when its
    // retries run out - and leaving is a local act, never hostage to
    // the parent, by Gary's design.
    Serial.print(F("RESIGN: abandon sent to parent "));
    Tester_PrintAddr(gblNetwork.parentAddress);
    Serial.println(F(" - resetting in 2 s"));
    Tx_ABANDON_TO_PARENT();
    _resignAt = millis() + 2000;
    _resignPending = true;
    return;
  }
  if (_cmd == 'S')
  { // Raw send: S <dest> <MID> <byte> <byte> ... - bytes are hex, one byte per token.
    char *_tok;
    uint16_t _dest = (uint16_t)Tester_HexToken(_rest, &_tok);
    uint16_t _mid = (uint16_t)Tester_HexToken(_tok, &_tok);
    uint8_t _bytes[24];
    uint8_t _n = 0;
    while (*_tok && _n < sizeof(_bytes))
    {
      char *_next;
      uint32_t _v = Tester_HexToken(_tok, &_next);
      if (_next == _tok) break;   // No hex digits here - stop.
      _bytes[_n++] = (uint8_t)_v;
      _tok = _next;
    }
    WHAT_Packet _pkt;  // Make a temporary transmit packet
    uint8_t _index = WHAT_TxStart(_pkt, true, _dest, mySourceAddress, _mid, 4 + _n);
    for (uint8_t _i = 0; _i < _n; _i++) _pkt.payload[_index++] = _bytes[_i];
    WHAT_TransmitPacket(_pkt);
    Serial.print(F("sent to "));
    Tester_PrintAddr(_dest);
    Serial.print(F(" MID "));
    Tester_PrintAddr(_mid);
    Serial.print(F(" bytes "));
    Serial.println(_n, DEC);
    return;
  }
  Serial.println(F("unknown command - H for the list"));
}

// Parse one hex token at *_s (digits 0-9 A-F, optional 0x). Returns the
// value; *_next points just past the token (and any following space).
uint32_t Tester_HexToken(char *_s, char **_next)
{
  while (*_s == ' ') _s++;
  uint32_t _v = 0;
  if (_s[0] == '0' && (_s[1] == 'x' || _s[1] == 'X')) _s += 2;
  while ((*_s >= '0' && *_s <= '9') || (*_s >= 'a' && *_s <= 'f') || (*_s >= 'A' && *_s <= 'F'))
  {
    _v <<= 4;
    if (*_s >= '0' && *_s <= '9') _v |= (uint32_t)(*_s - '0');
    else if (*_s >= 'a' && *_s <= 'f') _v |= (uint32_t)(*_s - 'a' + 10);
    else _v |= (uint32_t)(*_s - 'A' + 10);
    _s++;
  }
  *_next = _s;
  return _v;
}

// TOC Tester identity replies
// The decoders for the census. Data starts at payload[_index + 3] - the
// same offset every base receive handler uses.
void App_Rx_REPLY_ABILITIES_03(WHAT_Packet _pkt, uint8_t _index)
{
  uint8_t *_d = &_pkt.payload[_index + 3];   // 24 data bytes: 4 version BCD, 8 abilities word, 2 parent, 10 spare.
  Serial.print(F("IDENTITY "));
  Tester_PrintAddr(_pkt.sourceaddress);
  Serial.print(F(" v"));
  for (uint8_t _i = 0; _i < 4; _i++)
  {
    if (_d[_i] < 0x10) Serial.print('0');
    Serial.print(_d[_i], HEX);
  }
  Serial.print(F(" parent "));
  uint16_t _parent = ((uint16_t)_d[12] << 8) | _d[13];
  // The parent label matters (bench catch, Dec 3, 2026): a parent field
  // of 0 is the FOUNDER's address - on the founder itself it reads
  // "(founder)", on any other unit it means child of the founder.
  if (_parent == 0 && _pkt.sourceaddress != 0) Serial.print(F("0 (the founder)"));
  else if (_parent == 0) Serial.print(F("(founder)"));
  else if (_parent == 0xFFFF) Serial.print(F("(preemie)"));
  else Tester_PrintAddr(_parent);
  Serial.print(F(":"));
  bool _any = false;
  for (uint8_t _a = 0; _a < 16; _a++)
  { // The abilities word: byte _a/2, high nibble for even _a, low for odd (dictionary order, z_WHAT_Command.h).
    uint8_t _byte = _d[4 + (_a / 2)];
    uint8_t _count = (_a % 2 == 0) ? (_byte >> 4) : (_byte & 0x0F);
    if (_count == 0) continue;
    _any = true;
    Serial.print(F(" "));
    Serial.print(App_AbilityName(_a));
    Serial.print(_count, DEC);
  }
  if (!_any) Serial.print(F(" (no abilities)"));
  Serial.println();
}

const __FlashStringHelper *App_AbilityName(uint8_t _a)
{ // The ability dictionary (z_WHAT_Command.h) - append-only, never renumber.
  switch (_a)
  {
    case 0: return F("TMPTR");
    case 1: return F("AI");
    case 2: return F("DI");
    case 3: return F("DO");
    case 4: return F("LED");
    case 5: return F("RGB");
    case 6: return F("FET_LOW");
    case 7: return F("FET_HI");
    case 8: return F("TRIAC");
    case 9: return F("PWM");
    case 10: return F("DISP");
    default: return F("AB?");
  }
}

void App_Rx_REPLY_WHOAMI_03(WHAT_Packet _pkt, uint8_t _index)
{
  Serial.print(F("WHOAMI "));
  Tester_PrintAddr(_pkt.sourceaddress);
  Serial.print(F(": "));
  uint8_t _i = _index + 3;
  while (_pkt.payload[_i] != 0 && _i < NUM_PAYLOAD_BYTES)
  {
    Serial.print((char)_pkt.payload[_i]);
    _i++;
  }
  Serial.println();
}

// TOC Tap proof print
// MONITOR TAP PROOF (Dec 5, 2026, this app only): drain the base's tap
// ring. The base hook did NO filtering - the PAN policy lives HERE, in
// the app: a frame passes if this unit has no PAN yet (preemie /
// founding, gblNetwork.panID == 0xFFFF), or the frame's PAN is ours, or
// the frame rode the broadcast PAN (0xFFFF - how PAN-less joining units
// knock). Passing frames print - source, destination, PAN, RSSI, and
// the raw payload in hex; non-passing frames are silently skipped, and
// the read index advances either way. With WHAT_TAP undefined (the
// define above commented out) this compiles to nothing at all.
void App_TapPrint(void)
{
#ifdef WHAT_TAP
  while (gblTapRead != gblTapWrite)
  { // The ring has grown since our last cycle: pull the next frame.
    WHAT_TapFrame *_frame = &gblTapRing[gblTapRead];
    bool _pass = (gblNetwork.panID == 0xFFFF) || (_frame->panID == gblNetwork.panID) || (_frame->panID == GLOBAL_PANID);
    if (_pass)
    {
      Serial.print(F("TAP src "));
      Tester_PrintAddr(_frame->source);
      Serial.print(F(" dst "));
      Tester_PrintAddr(_frame->destination);
      Serial.print(F(" pan "));
      Tester_PrintAddr(_frame->panID);
      Serial.print(F(" rssi "));
      Serial.print(_frame->rssi, DEC);
      Serial.print(F(":"));
      for (uint8_t _i = 0; _i < _frame->length; _i++)
      {
        Serial.print(F(" "));
        if (_frame->payload[_i] < 0x10) Serial.print('0');
        Serial.print(_frame->payload[_i], HEX);
      }
      Serial.println();
    }
    gblTapRead++;
    if (gblTapRead >= WHAT_TAP_RING_DEPTH) gblTapRead = 0;
  }
#endif
}
