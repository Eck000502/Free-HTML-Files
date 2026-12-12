#define WHAT_REMOTECONTROL_VERSION 26121201   // Revision: YYMMDD## - bump ## on any change to this file.

// EXPERIMENT (Dec 12, 2026, Gary's split): this app owns its link
// table, so this app sizes it. Default 16 = the live library's
// count, for the before/after size comparison. Per entry: 8 bytes
// RAM, 7 bytes EEPROM. Tiny on a Nano, huge on a C6 - build the
// table however big the room left allows. Limits (enforced in the
// App link table section below): at most 255 entries (wire entry#
// is one byte, 0xFF = all/end); more than 16 must move
// APP_LINK_EEPROM_LOCATION past the whoami block (0x101).
#define APP_LINK_ENTRIES 16

// TOC Identity panel
// IDENTITY PANEL (Dec 1, 2026, Gary's design): this app's WHOAMI name and
// ability counts - the whole identity a configurator can ask for, in one
// visible place. Each app carries its OWN panel: set the name and counts to
// what THIS board actually is. Declare what the board has and the app
// registers/handles, not what the code could do. Counts above 15 saturate
// at 15 when the abilities word is composed. Setup_Abilities() below hands
// this panel to the library at runtime, because sketch defines cannot reach
// the library .cpp.
#define WHAT_WHOAMI        "WHAT Generic IO"   // Factory name, max 24 characters.
#define WHAT_COUNT_TMPTR    1
#define WHAT_COUNT_AI      3
#define WHAT_COUNT_DI      3
#define WHAT_COUNT_DO      3
#define WHAT_COUNT_LED     0
#define WHAT_COUNT_RGB     1
#define WHAT_COUNT_FET_LOW 3
#define WHAT_COUNT_FET_HI  0
#define WHAT_COUNT_TRIAC   0
#define WHAT_COUNT_PWM     0
#define WHAT_COUNT_DISP    0
#define WHAT_NAMED_COMMAND_RESPOND_MASK 0   // Bit N = app has a registry routine for named command N; 0 = declare none.


// ***************************
// TableOfContents:
// TOC Identity panel
// TOC Abilities builder
// TOC App link routines
// TOC App link table
// TOC App message registry
// TOC App link EEPROM
// TOC Pin assignments
// TOC Setup
// TOC Loop
// TOC RemoteControl setup
// TOC Link bench test
// TOC FET output handlers
// TOC Apply linked outputs
// TOC Temperature
// TOC IO setup
// TOC Network button and light
// TOC Supply voltage
// TOC Read inputs
// TOC PWM interrupt
// TOC Monitor button light
// TOC Simulated inputs
// TOC Send data
// TOC Periodic transmit
// TOC App receive handlers
// ***************************

// FULL LINK MERGE (Nov 27, 2026, Gary's direction): WHAT_RemoteControl is
// now the leading WHAT project, and this folder carries every innovation
// to date in one build - the adopted trunk-addressing base with the
// lifecycle package, the replacement pairing lamps, the 400 Hz interrupt
// PWM, and FullLink REBUILT around Gary's per-output link table (16
// entries: output / source / command / channel / flags, change-detected,
// writable over the air by SET_LINK_ENTRY_03). The plain
// WHAT_RemoteControl folder stays as the known-good fallback. How the
// merge works: the link layer's staging handlers take the value
// commands (CMD_PWM01_04 / CMD_DIG01_04) - registered by
// App_LinkBegin in the base since the Nov 30, 2026 split, when
// the entry table moved into z_WHAT; App_LinkDispatch matches each
// packet against the entry table; and
// Loop_LinkApplyOutputs (in loop) renders the outcome - entry-driven
// outputs from the table (broadcasts a sender is named in), or this
// app's original direct control for packets DIRECTED at this device.
// A broadcast naming no entry does nothing (Gary's rule, Nov 27, 2026). The app's own broadcasts
// (Loop_SendData) are what other devices' entries listen to: a source
// needs no link code at all.

#define USED_EEPROM_VALUE 0x80   // This value is stored in EEPROM_USED_FLAG_LOCATION to show this is not a fresh installation. (0x80 to match the Nov 24, 2026 base EEPROM layout - 32-bit latchkeys.)

// PORTED to the WHAT_Remote base, Nov 24, 2026 (Muse, at Gary's direction):
// This app file is the Nov 11, 2026 fixed RemoteControl (all FIXED: changes kept),
// moved onto the current WHAT base files (rename pass + Step 1 security, v26112404).
// The old hardcoded PANID 0xFFFF / SOURCEADDRESS 0x5678 / DESTINATIONADDRESS 0x1234
// defines are GONE: the device now auto-addresses (preemie -> button-gated join, or
// founds its own network), its identity comes from EEPROM via WHAT_begin(), and its
// control messages are BROADCAST - on a two-board bench that behaves exactly like the
// old fixed peer link; on a bigger network, every member hears and decides.
#define TRANSMIT_DELAY 500
#define SEND_ON_CHANGE_PERCENT 5   // Send-on-change (Nov 30, 2026, Gary): Loop_SendData transmits when any channel's percent has moved at least this much since the last send...
#define TRANSMIT_REFRESH 10000     // ...or when this many ms have passed since the last send (slow refresh: missed packets self-heal, and a unit that just joined still learns the current values).

#define PWM_TICKS_PER_CYCLE 100  // Interrupt PWM (Nov 26, 2026): the Timer2 ISR ticks every 25 us; 100 ticks = one 2.5 ms cycle = 400 Hz, and 1 tick = 1% of duty. (Replaces SOFTWARE_PWM_PERIOD_MS - the old loop-driven software PWM ran at 100 ms / 10 Hz.)

//#define LINK_BENCH_TEST  // TEST (Nov 27, 2026): when enabled, this unit broadcasts ONE GET_LINK_ENTRY_03 (all entries) about 15 s after it reaches NET_ALIVE, so the GET/REPLY interrogation can be bench-tested with two stock units and no configurator app - the replies print on this unit's serial log under LINK_MONITOR. Leave commented out for normal use.

// APP_MONITOR (Nov 29, 2026): gates this app's raw debug dumps (A2D /
// temperature internals, payload bytes, test-send chatter). The event
// lines - Rx PWM_OUT, Rx FET, Rx LightControl, Sent PWM on change -
// always print. Uncomment to see the dumps.
#define APP_MONITOR   // ON in the shipped build (Nov 30, 2026, Gary): the app narrative (Sent PWM changes, bench-test line) ships on with the WHAT monitors, so a bench log explains itself without a toggle to remember.

#define SIMULATED_INPUTS  // TEST (Nov 24, 2026, Gary's request): simulate the analog inputs instead of reading the potentiometers on A3-A5 - the simulated value steps 0% to 100% in 10% steps every 5 seconds. Mutually exclusive with Loop_ReadInputs: only one of the two runs (see loop()), and both write the same analog_mV1/2/3 variables, so simulated values are transmitted exactly like real ones. Comment this line out to return to the real inputs.

/* W.H.A.T.
 *  REV: 200117
 *  ** Remote_WHAT **
 *  - MRF24J
 *  - Hardware: 

 This will allow 2 devices with manually assigned addresses 
 to use their input to control the output of the other device.
 Initially, all inputs and outputs are assumed BINARY.
 However, if an input is seen at a non-extreme value input is between .25v and 4.75v
 ( .25v < INPUT > 4.75v) they will convert to ANALOG, and will stay that way until power cycle.
 IT IS THE RESPONSIBILITY of the INPUT to send the ONLY appropriate message (analog or digital).
 The ouputs will go by the last message and generate a PWM or not.
 Also note that the outputs are low-side FETs. When commanded 1, they are OPEN, and 
 when commanded 0, they are short-to-ground.
 Output modes can also switch back and forth - when the analog output gets < 5% of VCC (~.25v), 
 the message should be switched to teh digital command and the output will remove all frequency component and
 just short to ground (digital LOW).  same with 95% of VCC (~4.75v) translates to digital HIGH.

 While they are binary, the INPUTS will send a CMD_DIG01_04 message every 100mS or ON CHANGE.
 The outputs will not send any signal.  Temperatures will be measured and transmitted every 5000mS

 When they are analog, the INPUTS will send a CMD_PWM01_01,CMD_PWM01_02, and CMD_PWM01_03 message (in a single broadcast)
 every 100mS or on >0% change from the last value transmitted but no faster than 10mS.


  
 *
 *  History:
 *  
 */

//#define TEENSY_ALARM_BOARD  1
#define NANO_REMOTE_BOARD  1

// (Library conversion, Dec 9, 2026: this app is now the WHAT library's
// RemoteControl example. Two things the library needs from the sketch sit
// right here, ahead of the include: the radio choice, and the identity
// panel.)
#define WHAT_RADIO_MRF24J   // Radio selection: this build drives the MRF24J40. (WHAT_RADIO_MRF24J is the only driver that exists today.)
// IDENTITY PANEL (Dec 9, 2026, Gary's direction: the name and counts
// describe THIS app's hardware, so they live with the app. Dec 10, 2026
// correction: the panel is handed over at runtime in setup() via
// WHAT_SetIdentityPanel() - sketch defines cannot reach the library's
// separately compiled .cpp, so defines here never arrived.)
#include <WHAT.h>  // Wireless zigbee communications.
#include <WHAT_Command.h>      // zigbee communications definitions.
#include <WHAT_FullLink.h>
#include <EEPROM.h>   // EXPERIMENT (Dec 12, 2026): the app persists its own link table.   // -FULL LINK routine- as part of the WHAT system. (ENABLED Nov 27, 2026 in this folder - see the merge note at the top.)

#ifdef NANO_REMOTE_BOARD
   #define WHAT_CHIP_SELECT 10   // Hardware chip select pin for hardware 220319
#endif
//bool gblMailbox.networkButton = false;      // Given to WHAT.ino to indicate the state of the physical or virtual netowrk button.
//WHAT_State gblMailbox.networkState = WHAT_STARTUP;   // Obtained from WHAT.ino:  Indicates the current network status for displaying to operator.
//WHAT_LedColor gblMailbox.networkStateColor = WHAT_LIGHT_OFF;    //Controlled in WHAT.ino to give a color indication to show device state.
//#define WHAT_CHIP_SELECT 7   // Hardware chip select pin for OLDER BOARDS (only a couple of boards)
Mrf24j mrf(WHAT_CHIP_SELECT);
WHAT_Packet WHAT_Tx_Packet;  // Make a temporary transmit packet

const char WHAT_Am_I[] PROGMEM  = {"WHAT Generic IO"};
// TOC Abilities builder
// APP ABILITIES BUILDER (Gary, Dec 11, 2026): declare only what this app
// registers/handles. Named-command can-respond mask is zero: this app has
// no named-command registry routines yet, so the configurator hard-gates
// Add Command for this device.
#define APP_RGB1_ENDPOINT (NUM_OUTPUTS + 0)   // Primary FET outputs 0-2, LED count 0, then RGB 1.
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

// TOC App link routines
// LIBRARY RITUAL / APP DETAILS (Gary, Dec 11, 2026): library confirms the
// link; this app decides the explicit entries it writes for that peer.
// EXPERIMENT (Dec 12, 2026): the entries themselves are this app's
// table now (App link table section below); the flag vocabulary
// moved here with it. Values unchanged - they are on the wire in
// SET/REPLY_LINK_ENTRY_03 and in EEPROM.
#define LINK_ENTRY_FLAG_TOGGLE 0x01
#define LINK_ENTRY_FLAG_VALUE 0x02
#define LINK_ENTRY_FLAG_INVERT 0x04
#define LINK_ENTRY_FLAG_FULLLINK 0x08
bool App_OnLinkEstablished(uint16_t _peer)
{
  bool _ok = true;
  for (uint8_t _o = 0; _o < NUM_OUTPUTS; _o++)
    _ok = App_LinkAdd(_o, _peer, CMD_PWM01_04, _o + 1, LINK_ENTRY_FLAG_FULLLINK) && _ok;
  // This example declares the RGB network lamp but registers no color-sink routine, so FullLink does not invent an RGB binding.
  return _ok;
}
bool App_OnLinkRemoved(uint16_t _peer)
{
  bool _removed = false;
  for (uint8_t _o = 0; _o < NUM_OUTPUTS; _o++)
    _removed = App_LinkRemove(_o, _peer, CMD_PWM01_04, _o + 1) || _removed;
  return _removed;
}


// TOC App link table
// EXPERIMENT (Dec 12, 2026, Gary's split): the link table lives in
// THIS APP now, not in the library. The library is radio + MAC /
// connection registry + linking-ritual infrastructure + first-pass
// message review by type (MAC vs data). This app owns its registry
// for data messages, the link entries and what they mean, and the
// dispatch functions. Information stays broadcast; this receiver
// acts only on what its own explicit entries name. The code below
// is the library's former link code, moved here and renamed
// WHAT_Link* -> App_Link* / gblLink -> gblAppLink; the wire formats
// (SET/GET/REPLY_LINK_ENTRY_03, FORGET_ADDRESS_03, CMD_PWM01_04,
// CMD_DIG01_04) and the EEPROM entry layout are unchanged, so an
// experiment unit and a live-library unit share one network and one
// table format.
//
// APP_LINK_ENTRIES (top of this file) sizes the table: default 16,
// the live library's count, for the before/after size comparison.
// Per entry: 8 bytes RAM (output, source, command, channel, flags,
// lastValue - AVR packing) and 7 bytes EEPROM (all but lastValue;
// there is no stored value byte). Limits: the wire entry# is one
// byte and 0xFF means all/end-of-list, so at most 255 entries are
// addressable; the legacy EEPROM block reserved in the library map
// holds 16 - a bigger table must define APP_LINK_EEPROM_LOCATION
// past the whoami block (0x101) and fit the device EEPROM (Nano
// 1024 bytes: 109 entries max from 0x101; ESP32-C6 emulation as the
// library sizes it today, 512 bytes: 36 entries max from 0x101).
#ifndef APP_LINK_EEPROM_LOCATION
#define APP_LINK_EEPROM_LOCATION WHAT_EEPROM_LINK_LOCATION   // Legacy block (0x74), shared with live-library builds.
#endif
#if (APP_LINK_ENTRIES < 1) || (APP_LINK_ENTRIES > 255)
#error APP_LINK_ENTRIES must be 1..255 (wire entry number is one byte, 0xFF = all/end)
#endif
#if (APP_LINK_ENTRIES > 16) && (APP_LINK_EEPROM_LOCATION == WHAT_EEPROM_LINK_LOCATION)
#error APP_LINK_ENTRIES > 16 overflows the legacy EEPROM block into whoami - define APP_LINK_EEPROM_LOCATION past the whoami block (0x101)
#endif
#define APP_LINK_ENTRY_MAGIC1 0x4C   // 'L' - same magic as the live library, so tables carry over.
#define APP_LINK_ENTRY_MAGIC2 0x32   // '2' - entry table layout version 2, unchanged.
struct App_LinkEntry
{
  // No default member initializers on purpose: they cost a second
  // RAM template copy of the whole table in this build (measured:
  // 16 bytes/entry instead of 8). App_LinkLoadEEPROM() initializes
  // every entry before first use, blank or loaded.
  uint8_t output;      // Which of THIS device's outputs (0-based). 0xFF = blank entry.
  uint16_t source;     // The address this output listens to. 0xFFFF = blank entry.
  uint16_t command;    // The message ID watched (e.g. CMD_PWM01_04, CMD_DIG01_04).
  uint8_t channel;     // Which of the source's channels this output follows (1-based).
  uint8_t flags;       // LINK_ENTRY_FLAG_* (defined with the app link routines above).
  uint8_t lastValue;   // RAM only: last value heard from this source+channel (0-100), 0xFF = none yet.
};
// Group: App_Link (instance gblAppLink) - the entry table and its working state.
struct App_Link
{
  App_LinkEntry entries[APP_LINK_ENTRIES];
  uint8_t lastAdoptedLevel[NUM_OUTPUTS];   // Set to 0xFF by App_LinkLoadEEPROM (no initializer - see App_LinkEntry note).
  uint8_t commandedOutputs = 0;
  uint8_t commandedDigMask = 0;
  uint8_t commandedPWM[NUM_OUTPUTS];
  uint16_t commandedSource;
  uint16_t commandedDestination;
  bool     dumpActive = false;
  uint16_t dumpRequester = 0xFFFF;
  uint8_t  dumpSelector = 0xFF;
  uint8_t  dumpNextEntry = 0;
  uint32_t dumpNextAt = 0;
  bool     dumpEndPending = false;
  uint16_t replyFrom = 0xFFFF;
  uint8_t  replyEntry = 0xFF;
  uint8_t  replyOutput = 0xFF;
  uint16_t replySource = 0xFFFF;
  uint16_t replyCommand = 0xFFFF;
  uint8_t  replyChannel = 0xFF;
  uint8_t  replyFlags = 0xFF;
};
App_Link gblAppLink;
// Group: App_LinkRxFlags (instance gblAppLinkRxFlags) - "a message arrived" flags.
struct App_LinkRxFlags
{
  bool f_CMD_DIG01_04 = false;
  bool f_CMD_PWM01_04 = false;
  bool f_LINK_OUTPUTS_APPLIED = false;
  bool f_LINK_LEGACY_PWM = false;
  bool f_LINK_LEGACY_DIG = false;
  bool f_REPLY_LINK_ENTRY_03 = false;
};
App_LinkRxFlags gblAppLinkRxFlags;
// Monitor print helpers live in the library; declared here for the
// moved code's LINK_MONITOR/LINK_VERBOSE prints.
void WHAT_MonHexC(const __FlashStringHelper* _label, uint16_t _value);
void WHAT_MonDecC(const __FlashStringHelper* _label, uint32_t _value);
void App_LinkStoreEEPROM(void);
void App_LinkReset(void);
bool App_LinkPeerLinked(uint16_t _peer);
bool App_LinkHasBlankEntry(void);
uint8_t App_LinkFirstBlankEntry(void);
bool App_LinkClearPeer(uint16_t _peer);
void App_LinkDispatch(void);
void App_LinkDumpCheck(void);
void Rx_CMD_DIG01_04 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_CMD_PWM01_04 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_FORGET_ADDRESS_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_SET_LINK_ENTRY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_GET_LINK_ENTRY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_REPLY_LINK_ENTRY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Tx_REPLY_LINK_ENTRY_03 (uint16_t _destination, uint8_t _entry);
void App_HoldingFunction(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index) { (void)_WHAT_Rx_Packet; (void)_index; }

// TOC App message registry
// The app's own registry/table for its data messages (Dec 12, 2026):
// the library's first-pass review classifies each message MAC vs
// data by its ID, scans its MAC registry for MAC, and pops data
// messages out to THIS table untouched. Type field up top, same
// shape as the library registry. 8 seats: 6 used, 2 spare - with
// the library's 24 MAC seats that is the same 32 total the live
// library reserves in one shared registry.
#define APP_REGISTRY_ENTRIES 8
#define APP_LINK_REPLY_SLOT 5   // Armed to REPLY_LINK_ENTRY_03 by Tx_GET_LINK_ENTRY_03.
WHAT_AppMessage gblAppRegistry[APP_REGISTRY_ENTRIES] = {
  {WHAT_MSG_DATA, CMD_PWM01_04,        &Rx_CMD_PWM01_04},
  {WHAT_MSG_DATA, CMD_DIG01_04,        &Rx_CMD_DIG01_04},
  {WHAT_MSG_DATA, SET_LINK_ENTRY_03,   &Rx_SET_LINK_ENTRY_03},
  {WHAT_MSG_DATA, GET_LINK_ENTRY_03,   &Rx_GET_LINK_ENTRY_03},
  {WHAT_MSG_DATA, FORGET_ADDRESS_03,   &Rx_FORGET_ADDRESS_03},
  {WHAT_MSG_DATA, 0xFFFF,              &App_HoldingFunction},  // Reply slot, parked.
  {WHAT_MSG_DATA, 0xFFFF,              NULL},                   // Spare seat.
  {WHAT_MSG_DATA, 0xFFFF,              NULL},                   // Spare seat.
};

// TOC App link EEPROM
// Load/store follow APP_LINK_ENTRIES. Layout unchanged from the
// live library: 2 magic bytes, then 7 bytes per entry.
void App_LinkLoadEEPROM(void)
{
  for (uint8_t _o = 0; _o < NUM_OUTPUTS; _o++) gblAppLink.lastAdoptedLevel[_o] = 0xFF;
  if ((EEPROM.read(APP_LINK_EEPROM_LOCATION) == APP_LINK_ENTRY_MAGIC1) && (EEPROM.read(APP_LINK_EEPROM_LOCATION + 1) == APP_LINK_ENTRY_MAGIC2))
  {
    uint16_t _loc = APP_LINK_EEPROM_LOCATION + 2;
    for (uint16_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
    {
      gblAppLink.entries[_i].output = EEPROM.read(_loc++);
      gblAppLink.entries[_i].source = EEPROM.read(_loc++) + EEPROM.read(_loc++) * 0x100;
      gblAppLink.entries[_i].command = EEPROM.read(_loc++) + EEPROM.read(_loc++) * 0x100;
      gblAppLink.entries[_i].channel = EEPROM.read(_loc++);
      gblAppLink.entries[_i].flags = EEPROM.read(_loc++);
      gblAppLink.entries[_i].lastValue = 0xFF;
    }
  }
  else
  {
    for (uint16_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
    {
      gblAppLink.entries[_i].output = 0xFF;
      gblAppLink.entries[_i].source = 0xFFFF;
      gblAppLink.entries[_i].command = 0;
      gblAppLink.entries[_i].channel = 0;
      gblAppLink.entries[_i].flags = 0;
      gblAppLink.entries[_i].lastValue = 0xFF;
    }
  }
}
void App_LinkStoreEEPROM(void)
{
  uint16_t _loc = APP_LINK_EEPROM_LOCATION;
  EEPROM.write(_loc++, APP_LINK_ENTRY_MAGIC1); EEPROM.write(_loc++, APP_LINK_ENTRY_MAGIC2);
  for (uint16_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
  {
    EEPROM.write(_loc++, gblAppLink.entries[_i].output);
    EEPROM.write(_loc++, lowByte(gblAppLink.entries[_i].source)); EEPROM.write(_loc++, highByte(gblAppLink.entries[_i].source));
    EEPROM.write(_loc++, lowByte(gblAppLink.entries[_i].command)); EEPROM.write(_loc++, highByte(gblAppLink.entries[_i].command));
    EEPROM.write(_loc++, gblAppLink.entries[_i].channel);
    EEPROM.write(_loc++, gblAppLink.entries[_i].flags);
  }
#ifdef ARDUINO_ARCH_ESP32
  EEPROM.commit();   // ESP32 emulation persists on commit; AVR needs none.
#endif
}
void App_LinkReset(void)
{
  // Called by the library when identity defaults are restored
  // (preemie reset / first boot): the app table blanks and persists,
  // exactly as the library table did before the split. Whoami is
  // not touched - the name belongs to the room.
  for (uint16_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
  {
    gblAppLink.entries[_i].output = 0xFF;
    gblAppLink.entries[_i].source = 0xFFFF;
    gblAppLink.entries[_i].command = 0;
    gblAppLink.entries[_i].channel = 0;
    gblAppLink.entries[_i].flags = 0;
    gblAppLink.entries[_i].lastValue = 0xFF;
  }
  App_LinkStoreEEPROM();
}
bool App_LinkHasBlankEntry(void) { return (App_LinkFirstBlankEntry() != 0xFF); }

// TOC Link entry helpers
bool App_LinkHas(uint8_t _output, uint16_t _source, uint16_t _command, uint8_t _channel)
{
  for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
  {
    App_LinkEntry *_e = &gblAppLink.entries[_i];
    if ((_e->output == _output) && (_e->source == _source) && (_e->command == _command) && (_e->channel == _channel)) return true;
  }
  return false;
}

bool App_LinkAdd(uint8_t _output, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  if ((_output >= WHAT_MAX_OUTPUT_ENDPOINTS) || (_source == 0xFFFF)) return false;
  uint8_t _slot = 0xFF;
  for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
  {
    App_LinkEntry *_e = &gblAppLink.entries[_i];
    if ((_e->output == _output) && (_e->source == _source) && (_e->command == _command) && (_e->channel == _channel)) { _slot = _i; break; }
    if ((_slot == 0xFF) && (_e->source == 0xFFFF)) _slot = _i;
  }
  if (_slot == 0xFF) return false;
  App_LinkEntry *_e = &gblAppLink.entries[_slot];
  _e->output = _output; _e->source = _source; _e->command = _command;
  _e->channel = _channel; _e->flags = _flags; _e->lastValue = 0xFF;
  App_LinkStoreEEPROM();
  return true;
}

bool App_LinkRemove(uint8_t _output, uint16_t _source, uint16_t _command, uint8_t _channel)
{
  bool _removed = false;
  for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
  {
    App_LinkEntry *_e = &gblAppLink.entries[_i];
    if ((_e->output == _output) && (_e->source == _source) && (_e->command == _command) && (_e->channel == _channel))
    {
      _e->output = 0xFF; _e->source = 0xFFFF; _e->command = 0; _e->channel = 0; _e->flags = 0; _e->lastValue = 0xFF;
      _removed = true;
    }
  }
  if (_removed) App_LinkStoreEEPROM();
  return _removed;
}


// *************************************************************************
// TOC Link table begin
// EXPERIMENT (Dec 12, 2026): this whole section moved OUT of the
// library into this app. The library reviews each message by type
// first (MAC vs data); data messages pop out to the app registry
// below, untouched. (History: Nov 30, 2026 the table moved INTO the
// base; this experiment tries Gary's Dec 12 split the other way.)
void App_LinkBegin (void)
{
  // EXPERIMENT (Dec 12, 2026): no registrations happen here anymore.
  // The app registry below is a static table the app owns; this call
  // hands it (plus the reset routine and the ritual's table queries)
  // to the library before WHAT_begin(). The EEPROM table load is
  // App_LinkLoadEEPROM(), called after WHAT_begin() so the ESP32
  // EEPROM emulation is sized first.
  WHAT_SetAppRegistry(gblAppRegistry, APP_REGISTRY_ENTRIES);
  WHAT_SetAppResetRoutine(&App_LinkReset);
  WHAT_SetAppForgetRoutine(&App_LinkClearPeer);
  WHAT_SetLinkAppQueries(&App_LinkPeerLinked, &App_LinkHasBlankEntry);
}

// *************************************************************************
// TOC Link table messages
void Rx_CMD_DIG01_04 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // Value staging (Nov 27, 2026). CMD_DIG01_04 format (z_WHAT_Command.h):
  // [length][MID][MASK][STATES] - the MASK says which channels this
  // message commands; the STATES byte carries their on/off bits. Stage
  // both bytes (and the source, captured with them); App_LinkDispatch
  // extracts per-entry channel values, mask-gated. (The original draft
  // handler read a packed byte at _index + 4 from a format this command
  // never used, and was never registered; this one is.)
  gblJoining.sourceAddress = _WHAT_Rx_Packet.sourceaddress;
  gblAppLink.commandedSource = _WHAT_Rx_Packet.sourceaddress;
  gblAppLink.commandedDestination = _WHAT_Rx_Packet.destination;
  gblAppLink.commandedDigMask = _WHAT_Rx_Packet.payload[_index + 2];
  gblAppLink.commandedOutputs = _WHAT_Rx_Packet.payload[_index + 3];
  gblAppLinkRxFlags.f_CMD_DIG01_04 = true;
   #ifdef LINK_VERBOSE
   Serial.println(F("Rx Digital staged"));   // Arrival only (Nov 30, 2026): staging is not application - App_LinkDispatch reports an applied change as "Rx Digital Command" under LINK_MONITOR. (Renamed Nov 30, 2026, so the arrival line and the applied line cannot be confused.)
   #endif
}

void Rx_CMD_PWM01_04 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // Value staging (Nov 27, 2026): a source's analog values arrive as
  // CMD_PWM01_04 blocks (the same blocks WHAT_RemoteControl sends) -
  // channel at _index + 2, value (0-100) at _index + 3. The payload
  // handler calls this once per block in the packet. Values stage into
  // gblAppLink.commandedPWM[] with the source captured alongside;
  // App_LinkDispatch matches them against the entry table.
  gblJoining.sourceAddress = _WHAT_Rx_Packet.sourceaddress;
  gblAppLink.commandedSource = _WHAT_Rx_Packet.sourceaddress;
  gblAppLink.commandedDestination = _WHAT_Rx_Packet.destination;
  uint8_t _channel = _WHAT_Rx_Packet.payload[_index + 2];
  if ((_channel >= 1) && (_channel <= NUM_OUTPUTS))
  {
    gblAppLink.commandedPWM[_channel - 1] = _WHAT_Rx_Packet.payload[_index + 3];
  }
  gblAppLinkRxFlags.f_CMD_PWM01_04 = true;
   #ifdef LINK_VERBOSE
   Serial.println(F("Rx PWM staged"));   // Arrival only (Nov 30, 2026): whether it changed anything is reported by App_LinkDispatch as "Rx PWM Command" under LINK_MONITOR. (Renamed Nov 30, 2026, so the arrival line and the applied line cannot be confused.)
   #endif
}

void Rx_FORGET_ADDRESS_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // FORGET ON ABANDON (Nov 30, 2026, Gary's ruling): a parent whose
  // child verifiably abandoned broadcasts this notice; clear every
  // link entry naming the departed address (App_LinkClearPeer
  // persists if it cleared anything). A notice naming MY OWN address
  // is ignored: I know whether I left, and a forged notice must not
  // strip a live member's table. Lost declarations never send this -
  // a lost child may return, and a replacement at its address keeps
  // the inherited entries.
  uint16_t _forgotten = _WHAT_Rx_Packet.payload[_index + 3] + _WHAT_Rx_Packet.payload[_index + 4] * 0x100;
  if (_forgotten == mySourceAddress) return;
  if (App_LinkClearPeer(_forgotten))
  {
    #ifdef LINK_MONITOR
      WHAT_MonHex(F("forgot "), _forgotten);
    #endif
  }
}

// TOC Link entry messages
// *****************
// TOC Link entry messages (Nov 27, 2026): SET_LINK_ENTRY_03 writes ONE
// entry of the receiving device's link table. Directed only - a
// broadcast set would reconfigure every device that hears it, so the
// handler refuses anything not addressed to this device. A set naming
// source 0xFFFF CLEARS the entry. The write persists to EEPROM in the
// handler (the abandon lesson: a state change is not done until it is
// stored). There is deliberately no reply message yet - the sender
// can be read back with GET_LINK_ENTRY_03 / REPLY_LINK_ENTRY_03
// (0xF062 / 0xF063, below) - the interrogation pair Gary asked for.
void Rx_SET_LINK_ENTRY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_WHAT_Rx_Packet.destination != mySourceAddress) return;  // Directed only.
  uint8_t _entry = _WHAT_Rx_Packet.payload[_index + 3];
  if (_entry >= APP_LINK_ENTRIES) return;
  uint8_t _output = _WHAT_Rx_Packet.payload[_index + 4];
  uint16_t _source = _WHAT_Rx_Packet.payload[_index + 5] + _WHAT_Rx_Packet.payload[_index + 6] * 0x100;
  uint16_t _command = _WHAT_Rx_Packet.payload[_index + 7] + _WHAT_Rx_Packet.payload[_index + 8] * 0x100;
  uint8_t _channel = _WHAT_Rx_Packet.payload[_index + 9];
  uint8_t _flags = _WHAT_Rx_Packet.payload[_index + 10];
  App_LinkEntry *_e = &gblAppLink.entries[_entry];
  if (_source == 0xFFFF)
  { // A set naming the blank source clears the entry.
    _e->output = 0xFF; _e->source = 0xFFFF; _e->command = 0; _e->channel = 0; _e->flags = 0; _e->lastValue = 0xFF;
  }
  else
  {
    if (_output >= WHAT_MAX_OUTPUT_ENDPOINTS) return;  // Explicit endpoints include app LED/RGB endpoints past the primary bank (Dec 11, 2026).
    _e->output = _output; _e->source = _source; _e->command = _command; _e->channel = _channel; _e->flags = _flags; _e->lastValue = 0xFF;  // lastValue reset: the next packet from the (new) source counts as a change.
  }
  App_LinkStoreEEPROM();  // Persist the table (the function keeps its Nov 24 name; it stores the entry table now).
   #ifdef LINK_VERBOSE
   WHAT_MonDecC(F("entry "), _entry); WHAT_MonDecC(F(" out "), _e->output); WHAT_MonHexC(F(" src "), _e->source); WHAT_MonHexC(F(" cmd "), _e->command); WHAT_MonDecC(F(" ch "), _e->channel); WHAT_MonHex(F(" flags "), _e->flags);
   #endif
}

void Tx_SET_LINK_ENTRY_03 (uint16_t _destination, uint8_t _entry, uint8_t _output, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  // The sending half of SET_LINK_ENTRY_03, for configurator apps (a
  // Teensy app arranging a smaller device's outputs, or a device
  // arranging its own table through the same path). Byte-counted
  // twice, per the claim-check lesson: 8 data bytes after a 2-byte
  // MID; block size 11 counts from the size byte; total payload 12
  // counts the total-length byte itself.
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  _WHAT_Tx_Packet.WHAT_DATA_MESSAGE;
  _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
  _WHAT_Tx_Packet.destination = _destination;   // Directed: exactly one device applies a set.
  _WHAT_Tx_Packet.sourceaddress = mySourceAddress;
  uint8_t _index = 0;
  _WHAT_Tx_Packet.payload[_index++] = 12; //Total payload length (including this byte)
  _WHAT_Tx_Packet.payload[_index++] = 11; //Block length (including this byte): 1 + 2 MID + 8 data
  _WHAT_Tx_Packet.payload[_index++] = highByte(SET_LINK_ENTRY_03);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(SET_LINK_ENTRY_03);
  _WHAT_Tx_Packet.payload[_index++] = _entry;
  _WHAT_Tx_Packet.payload[_index++] = _output;
  _WHAT_Tx_Packet.payload[_index++] = lowByte(_source);
  _WHAT_Tx_Packet.payload[_index++] = highByte(_source);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(_command);
  _WHAT_Tx_Packet.payload[_index++] = highByte(_command);
  _WHAT_Tx_Packet.payload[_index++] = _channel;
  _WHAT_Tx_Packet.payload[_index++] = _flags;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

// TOC Link interrogation
// *****************
// TOC Link interrogation (Nov 27, 2026, Gary's semantics): a GET
// directed at a unit gets THAT unit's entries; a GET broadcast to
// 0xFFFF prompts EVERY unit that has any link entries to reply (a
// unit with an empty table stays silent, and a preemie never answers).
// Answers are REPLY_LINK_ENTRY_03 packets, directed back to the
// asker, one per entry, in the same data layout as SET - plus a final
// entry#-0xFF packet marking the end of that unit's list. Because a
// broadcast GET could make many units answer at once, the replies are
// paced by App_LinkDumpCheck(): each unit waits (its address % 16) x
// LINK_DUMP_JITTER_MS before starting, then sends one entry every
// LINK_REPLY_SPACING_MS - the heartbeat's transmit-when-quiet idiom.
// (The two defines live in z_WHAT.h since Dec 8, 2026: the wireless
// squawk arms its paced reply from WHAT_begin, ahead of this section.)

void Rx_GET_LINK_ENTRY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (mySourceAddress >= 0xFFFF) return;  // A preemie has no list to give, and no name to give it under.
  uint8_t _selector = _WHAT_Rx_Packet.payload[_index + 3];
  bool _broadcast = (_WHAT_Rx_Packet.destination >= 0xFFFF);
  if (_broadcast)
  { // Broadcast asks only units WITH entries (Gary's rule). A single
    // entry ask stays silent if that entry is blank; an "all" ask
    // stays silent if the whole table is blank.
    if (_selector < APP_LINK_ENTRIES)
    {
      if (gblAppLink.entries[_selector].source == 0xFFFF) return;
    }
    else
    {
      bool _any = false;
      for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
      {
        if (gblAppLink.entries[_i].source != 0xFFFF) { _any = true; break; }
      }
      if (!_any) return;
    }
  }
  gblAppLink.dumpRequester = _WHAT_Rx_Packet.sourceaddress;
  gblAppLink.dumpSelector = _selector;
  gblAppLink.dumpNextEntry = (_selector < APP_LINK_ENTRIES) ? _selector : 0;
  gblAppLink.dumpEndPending = false;
  gblAppLink.dumpNextAt = millis() + (_broadcast ? (uint32_t)(mySourceAddress % 16) * LINK_DUMP_JITTER_MS : 0);
  gblAppLink.dumpActive = true;
   #ifdef LINK_MONITOR
   WHAT_MonHexC(F("GET entries from "), _WHAT_Rx_Packet.sourceaddress); WHAT_MonDec(F(" selector "), _selector);
   #endif
}

void App_LinkDumpCheck(void)
{
  if (!gblAppLink.dumpActive) return;
  if ((int32_t)(millis() - gblAppLink.dumpNextAt) < 0) return;

  if (gblAppLink.dumpEndPending)
  {
    Tx_REPLY_LINK_ENTRY_03(gblAppLink.dumpRequester, 0xFF);  // End of this unit's list.
    gblAppLink.dumpActive = false;
    return;
  }

  if (gblAppLink.dumpSelector < APP_LINK_ENTRIES)
  { // A single entry was asked for (a directed ask gets it even if blank - the blank IS the answer).
    Tx_REPLY_LINK_ENTRY_03(gblAppLink.dumpRequester, gblAppLink.dumpSelector);
    gblAppLink.dumpEndPending = true;
    gblAppLink.dumpNextAt = millis() + LINK_REPLY_SPACING_MS;
    return;
  }

  while ((gblAppLink.dumpNextEntry < APP_LINK_ENTRIES) && (gblAppLink.entries[gblAppLink.dumpNextEntry].source == 0xFFFF))
    gblAppLink.dumpNextEntry++;
  if (gblAppLink.dumpNextEntry < APP_LINK_ENTRIES)
  {
    Tx_REPLY_LINK_ENTRY_03(gblAppLink.dumpRequester, gblAppLink.dumpNextEntry);
    gblAppLink.dumpNextEntry++;
  }
  else
  {
    gblAppLink.dumpEndPending = true;
  }
  gblAppLink.dumpNextAt = millis() + LINK_REPLY_SPACING_MS;
}

void Tx_REPLY_LINK_ENTRY_03 (uint16_t _destination, uint8_t _entry)
{
  // One entry, reported in SET's exact data layout so a configurator
  // parses both the same way. Entry 0xFF = end-of-list marker (all
  // fields blank). Byte count: 8 data bytes after a 2-byte MID; block
  // 11; total 12 - the same arithmetic as SET_LINK_ENTRY_03.
  uint8_t _output = 0xFF;
  uint16_t _source = 0xFFFF;
  uint16_t _command = 0xFFFF;
  uint8_t _channel = 0xFF;
  uint8_t _flags = 0xFF;
  if (_entry < APP_LINK_ENTRIES)
  {
    _output = gblAppLink.entries[_entry].output;
    _source = gblAppLink.entries[_entry].source;
    _command = gblAppLink.entries[_entry].command;
    _channel = gblAppLink.entries[_entry].channel;
    _flags = gblAppLink.entries[_entry].flags;
  }
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, REPLY_LINK_ENTRY_03, 12);   // Directed back to the asker.
  _WHAT_Tx_Packet.payload[_index++] = _entry;
  _WHAT_Tx_Packet.payload[_index++] = _output;
  _WHAT_Tx_Packet.payload[_index++] = lowByte(_source);
  _WHAT_Tx_Packet.payload[_index++] = highByte(_source);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(_command);
  _WHAT_Tx_Packet.payload[_index++] = highByte(_command);
  _WHAT_Tx_Packet.payload[_index++] = _channel;
  _WHAT_Tx_Packet.payload[_index++] = _flags;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

void Tx_GET_LINK_ENTRY_03 (uint16_t _destination, uint8_t _selector)
{
  // The asking half, for configurator apps: _destination is one unit,
  // or 0xFFFF to census every unit with entries; _selector is an
  // entry#, or 0xFF for all. Byte count: 1 data byte after a 2-byte
  // MID; block 4; total 5.
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  // Arm the link layer's reusable slot to catch the REPLY (Nov 30, 2026:
  // REPLY_LINK_ENTRY_03 is received on the slot, not a permanent entry -
  // the one window this device opens itself, per Gary's rotation rule.
  // The permanent seat it used to hold now belongs to FORGET_ADDRESS_03.)
  gblAppRegistry[APP_LINK_REPLY_SLOT].MessageID = REPLY_LINK_ENTRY_03;
  gblAppRegistry[APP_LINK_REPLY_SLOT].callback = &Rx_REPLY_LINK_ENTRY_03;
  gblAppLinkRxFlags.f_REPLY_LINK_ENTRY_03 = false;    // Clear the message flag so only new messages will be used.
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, GET_LINK_ENTRY_03, 5);
  _WHAT_Tx_Packet.payload[_index++] = _selector;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

void Rx_REPLY_LINK_ENTRY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // Stage the reply for the asking app; LINK_MONITOR prints it, which
  // is also how a bench census reads out on the asker's serial log.
  gblAppLink.replyFrom = _WHAT_Rx_Packet.sourceaddress;
  gblAppLink.replyEntry = _WHAT_Rx_Packet.payload[_index + 3];
  gblAppLink.replyOutput = _WHAT_Rx_Packet.payload[_index + 4];
  gblAppLink.replySource = _WHAT_Rx_Packet.payload[_index + 5] + _WHAT_Rx_Packet.payload[_index + 6] * 0x100;
  gblAppLink.replyCommand = _WHAT_Rx_Packet.payload[_index + 7] + _WHAT_Rx_Packet.payload[_index + 8] * 0x100;
  gblAppLink.replyChannel = _WHAT_Rx_Packet.payload[_index + 9];
  gblAppLink.replyFlags = _WHAT_Rx_Packet.payload[_index + 10];
  gblAppLinkRxFlags.f_REPLY_LINK_ENTRY_03 = true;
   #ifdef LINK_MONITOR
   if (gblAppLink.replyEntry >= 0xFF)
   {
     WHAT_MonHex(F("list end from "), gblAppLink.replyFrom);
   }
   else
   {
     WHAT_MonHexC(F("entry from "), gblAppLink.replyFrom); WHAT_MonDecC(F(" #"), gblAppLink.replyEntry); WHAT_MonDecC(F(" out "), gblAppLink.replyOutput); WHAT_MonHexC(F(" src "), gblAppLink.replySource); WHAT_MonHexC(F(" cmd "), gblAppLink.replyCommand); WHAT_MonDecC(F(" ch "), gblAppLink.replyChannel); WHAT_MonHex(F(" flags "), gblAppLink.replyFlags);
   }
   #endif
}


// TOC Link entry helpers
// *****************
// TOC Link entry helpers (Nov 27, 2026). These replace isLinkAvailable()
// and the links[] array: the pairing machine's questions are now "is
// there a blank entry", "does any entry name this peer", "fill entries
// from this peer", "clear this peer's entries".
// SPLIT (Nov 30, 2026): App_LinkFirstBlankEntry and App_LinkClearPeer
// moved to z_WHAT.ino with the table; the two helpers below stayed with
// the pairing ritual.
bool App_LinkPeerLinked(uint16_t _peer)
{
  if (_peer == 0xFFFF) return false;
  for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
  {
    if (gblAppLink.entries[_i].source == _peer) return true;
  }
  return false;
}

bool App_LinkFillFromPeer(uint16_t _peer)
{
  // A full link: one entry per output, all naming the peer, watching
  // CMD_PWM01_04, channels straight across, adopt behavior. An entry
  // that already says exactly that is refreshed in place; otherwise
  // the first blank entry is used. Returns true if at least one output
  // got its entry (a nearly-full table fills what it can).
  uint8_t _written = 0;
  for (uint8_t _o = 0; _o < NUM_OUTPUTS; _o++)
  {
    uint8_t _slot = 0xFF;
    for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
    {
      if ((gblAppLink.entries[_i].output == _o) && (gblAppLink.entries[_i].source == _peer) && (gblAppLink.entries[_i].command == CMD_PWM01_04) && (gblAppLink.entries[_i].channel == _o + 1)) { _slot = _i; break; }
    }
    if (_slot == 0xFF) _slot = App_LinkFirstBlankEntry();
    if (_slot == 0xFF) break;  // Table full - the remaining outputs stay unlinked.
    gblAppLink.entries[_slot].output = _o;
    gblAppLink.entries[_slot].source = _peer;
    gblAppLink.entries[_slot].command = CMD_PWM01_04;
    gblAppLink.entries[_slot].channel = _o + 1;
    gblAppLink.entries[_slot].flags = 0;
    gblAppLink.entries[_slot].lastValue = 0xFF;
    _written++;
  }
  if (_written > 0) App_LinkStoreEEPROM();
  return (_written > 0);
}



// *************************************************************************
// TOC Link entry helpers
// (Nov 30, 2026: the two table primitives the base itself needs - the
// first blank entry, for SET; and clear-a-peer, for FORGET and for the
// pairing ritual. The ritual's other two questions -
// App_LinkPeerLinked and App_LinkFillFromPeer - stayed in
// z_WHAT_FullLink.ino with the ritual.)
uint8_t App_LinkFirstBlankEntry(void)
{
  for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
  {
    if (gblAppLink.entries[_i].source == 0xFFFF) return _i;
  }
  return 0xFF;
}

bool App_LinkClearPeer(uint16_t _peer)
{
  // Blank every entry naming this peer (a peer can hold several -
  // one per output, plus any hand-set entries). Returns true if the
  // table changed; persists when it did.
  bool _changed = false;
  for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
  {
    if (gblAppLink.entries[_i].source == _peer)
    {
      gblAppLink.entries[_i].output = 0xFF;
      gblAppLink.entries[_i].source = 0xFFFF;
      gblAppLink.entries[_i].command = 0;
      gblAppLink.entries[_i].channel = 0;
      gblAppLink.entries[_i].flags = 0;
      gblAppLink.entries[_i].lastValue = 0xFF;
      _changed = true;
    }
  }
  if (_changed) App_LinkStoreEEPROM();
  return _changed;
}

// TOC Link dispatch
// *****************
// TOC Link dispatch (Nov 27, 2026): match a staged value packet against
// the entry table. Gary's rule: an output is driven by whichever of its
// sources CHANGED last - each entry remembers its source's last value,
// and an unchanged re-send has no vote (a board re-sends all its values
// when any one moves, and again at boot; neither may steal an output).
// A value entry ADOPTS its new value; a TOGGLE entry flips its output
// between off and the last adopted level.
// WHICH packets may drive outputs at all is also Gary's rule (clarified
// Nov 27, 2026): (1) a packet DIRECTED at this device (destination ==
// mySourceAddress) is a command - it applies directly, all channels,
// bypassing the table; the legacy flags hand it to the app, whose
// handlers are the pre-link direct control. (2) a BROADCAST packet
// (destination 0xFFFF) applies ONLY through the table, per output - a
// broadcast from a source no entry names does nothing at all. (Packets
// directed at OTHER devices never reach the handlers - the base's
// DATA-frame destination check sees to that.)
void App_LinkDispatch(void)
{
  if (gblAppLinkRxFlags.f_CMD_PWM01_04)
  {
    gblAppLinkRxFlags.f_CMD_PWM01_04 = false;
    if (gblAppLink.commandedDestination == mySourceAddress)
    {
      gblAppLinkRxFlags.f_LINK_LEGACY_PWM = true;  // Directed command: the app applies it directly.
    }
    else if (gblAppLink.commandedDestination == 0xFFFF)
    {
      bool _applied = false;
      for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
      {
        App_LinkEntry *_e = &gblAppLink.entries[_i];
        if ((_e->source == 0xFFFF) || (_e->source != gblAppLink.commandedSource) || (_e->command != CMD_PWM01_04)) continue;
        if ((_e->output >= NUM_OUTPUTS) || (_e->channel < 1) || (_e->channel > NUM_OUTPUTS)) continue;  // Primary dispatch only; app endpoints are handled by app routines.
        uint8_t _v = gblAppLink.commandedPWM[_e->channel - 1];
        if (_v != _e->lastValue)
        {
          _e->lastValue = _v;
          if (_e->flags & LINK_ENTRY_FLAG_TOGGLE)
          {
            gblLinkIO.outputValue[_e->output] = (gblLinkIO.outputValue[_e->output] == 0) ? ((gblAppLink.lastAdoptedLevel[_e->output] <= 100) ? gblAppLink.lastAdoptedLevel[_e->output] : 100) : 0;
          }
          else
          {
            gblLinkIO.outputValue[_e->output] = _v;
            gblAppLink.lastAdoptedLevel[_e->output] = _v;
          }
          _applied = true;
        }
      }
      if (_applied) gblAppLinkRxFlags.f_LINK_OUTPUTS_APPLIED = true;
       #ifdef LINK_MONITOR
       if (_applied) Serial.println(F("Rx PWM Command"));   // Change-only (Nov 30, 2026, Gary): a broadcast that changed no output stays silent.
       #endif
      // A broadcast that matched nothing is simply not for this device.
    }
  }
  if (gblAppLinkRxFlags.f_CMD_DIG01_04)
  {
    gblAppLinkRxFlags.f_CMD_DIG01_04 = false;
    if (gblAppLink.commandedDestination == mySourceAddress)
    {
      gblAppLinkRxFlags.f_LINK_LEGACY_DIG = true;  // Directed command: the app applies it directly.
    }
    else if (gblAppLink.commandedDestination == 0xFFFF)
    {
      bool _applied = false;
      for (uint8_t _i = 0; _i < APP_LINK_ENTRIES; _i++)
      {
        App_LinkEntry *_e = &gblAppLink.entries[_i];
        if ((_e->source == 0xFFFF) || (_e->source != gblAppLink.commandedSource) || (_e->command != CMD_DIG01_04)) continue;
        if ((_e->output >= NUM_OUTPUTS) || (_e->channel < 1) || (_e->channel > 8)) continue;  // Primary dispatch only; app endpoints are handled by app routines.
        if (!(gblAppLink.commandedDigMask & (1 << (_e->channel - 1)))) continue;  // This message does not command this channel - no change, no vote.
        uint8_t _v = (gblAppLink.commandedOutputs & (1 << (_e->channel - 1))) ? 100 : 0;
        if (_v != _e->lastValue)
        {
          _e->lastValue = _v;
          if (_e->flags & LINK_ENTRY_FLAG_TOGGLE)
          {
            gblLinkIO.outputValue[_e->output] = (gblLinkIO.outputValue[_e->output] == 0) ? ((gblAppLink.lastAdoptedLevel[_e->output] <= 100) ? gblAppLink.lastAdoptedLevel[_e->output] : 100) : 0;
          }
          else
          {
            gblLinkIO.outputValue[_e->output] = _v;
            gblAppLink.lastAdoptedLevel[_e->output] = _v;
          }
          _applied = true;
        }
      }
      if (_applied) gblAppLinkRxFlags.f_LINK_OUTPUTS_APPLIED = true;
       #ifdef LINK_MONITOR
       if (_applied) Serial.println(F("Rx Digital Command"));   // Change-only (Nov 30, 2026), as for PWM above.
       #endif
      // A broadcast that matched nothing is simply not for this device.
    }
  }
}



// TOC Pin assignments
// ************* Input/Output pin assignments *******************************
// **************************************************************************
// **************************************************************************
#ifdef NANO_REMOTE_BOARD
  //#define TMPTR1_PIN A7  //LM61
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
  //#define b_BUTTON_LIGHT_PIN A5
  #define b_BUTTON_PIN 2

  // ************* Onboard LEDs **@define****************************
  #define b_RED_RGB_PIN 5   // Remote zigbee hardware
  #define b_GREEN_RGB_PIN 4
  #define b_BLUE_RGB_PIN 3
  #define WHITE_RED_PERCENT 12   // White balance for WHAT_LIGHT_WHITE (added with the adopted base, Nov 26, 2026 - same value as WHAT_Remote): the red die runs much brighter than green/blue at the same drive, so full-on red makes "white" read as red. 12% produces the same 225 PWM value as Ben's Arduino calibration (red scaled to 30/255). Green/blue stay full.
  #define YELLOW_RED_PERCENT 50   // Gary's bench calibration (Nov 29, 2026): 12 read wrong, 50 is the yellow he wants.   // Yellow balance for WHAT_LIGHT_YELLOW (the Amber alert, added Nov 29, 2026): red + green, blue off. Starting point is the same 12% as WHITE - Ben's calibration says red at 12% roughly matches green at full, which is what yellow wants. Tune on the bench if it reads green or orange.
  // ************* AtoD Calibration *******************************
 // #define MAX_A2D_VOLTS 0.833 // Call getSupplyVoltage routine to calculate this! 
  #define MAX_A2D_COUNTS 175
  //#define MAX_A2D_VOLTS 5.0   // Call getSupplyVoltage routine to calculate this! 
  //#define MAX_A2D_COUNTS 1023.0
  uint16_t analog_mV1 = 0xFFFF;   // Millivolts (INTEGER MATH, Nov 30, 2026: was float analog_in1, in volts)
  uint16_t analog_mV2 = 0xFFFF;
  uint16_t analog_mV3 = 0xFFFF;
  bool b_o_FET1 = LOW;   // Externally controlled.
  bool b_o_FET2 = LOW;   // Externally controlled.
  bool b_o_FET3 = LOW;   // Externally controlled.
  volatile uint8_t PWM_OUT_1 = 0;    // Externally controlled. (volatile: read by the PWM timer ISR.)
  volatile uint8_t PWM_OUT_2 = 0;    // Externally controlled. (volatile: read by the PWM timer ISR.)
  volatile uint8_t PWM_OUT_3 = 0;   // Externally controlled. (volatile: read by the PWM timer ISR.)

  #define PWM_OUTPUTS 1
  #define DIGITAL_OUTPUTS 0
  volatile bool analog_control = DIGITAL_OUTPUTS; //  Default the output operation to DIGITAL outputs. (volatile: read by the PWM timer ISR.)

  //    / ************    Setup for Temperature Sensor ****************** /
  //#define TMPTR_MAX_A2D_VOLTS 3.18    // Call getSupplyVoltage routine to calculate this!  // Teensy4.0 values
  //#define TMPTR_MAX_A2D_COUNTS 1024   // Teensy values
 // #define TMPTR_MAX_A2D_VOLTS 4.616      // Call getSupplyVoltage routine to calculate this! // Nano Values
  #define TMPTR_MAX_A2D_COUNTS 1023   // Nano Values

  #define TMPTR1_PIN A7  //LM61
  #define C_TO_F ((9.0/5.0)+32.0)
  int16_t tmprtr_DegC_x10_local_1 = 9999;   // Tenths of a degree (INTEGER MATH, Nov 30, 2026: was float degrees)
  int16_t tmprtr_DegF_x10_local_1 = 9999;

  // ************* Supply voltage measurement *******************************
  uint16_t gbl_SupplyMillivolts = 0;  // Measured supply (battery) voltage, in millivolts (INTEGER MATH, Nov 30, 2026: was float gbl_Volts).
  bool gbl_b_belowVthreshold = true; // Indicates batteries are discharging - no solar or charging voltage present.
  bool gbl_b_belowVshutdown = false; // When supply voltage drops below this, all outputs are turned off to conserve the battery.
 // #define VOLTAGECAL_A2D 940    //AtoD counts when the input voltage is at "VOLTAGECAL_VOLT" (below)
//  #define VOLTAGECAL_VOLT 15.0  // Voltage that creates the AtoD counts for "VOLTAGECAL_A2D" (above)
  #define A2D_to_MILLIVOLTS (getSupplyMillivolts()/1024)   // Millivolts per A2D count (was A2D_to_VOLTS, from the float era).
  #define VOLTAGETHRESHOLD 12.7 // Below this voltage, the batteries are discharging - no solar or charging voltage present.
//  #define VOLTAGESHUTOFF 11.0   // When supply voltage drops below this, all outputs are turned off to conserve the battery.
#endif

// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC Setup
void setup() {
  Serial.begin(115200);
  // put your setup code here, to run once:
  //pinMode(BATTERYMEASUREPIN,INPUT);
  // Initialize FET pins as outputs
  pinMode(o_FET1_PIN, OUTPUT);
  pinMode(o_FET2_PIN, OUTPUT);
  pinMode(o_FET3_PIN, OUTPUT);

  // (Port: no myPANID assignment - the PANID is restored from EEPROM by WHAT_begin(), or assigned when this device founds/joins a network.)

  Setup_LEDs(); // LEDs are used in network setup.
  Setup_Button_Light(); // This is IF the button/light is installed.
   Loop_Network_Button_Light(); //(this routine) monitors the pushbutton.
//  WHAT_begin(/*bool *_network_button */ gblMailbox.networkButton , /*bool *_network_light */gblMailbox.networkState, /*uint_8 *NetLightColor*/gblMailbox.networkStateColor);
 
  // Identity panel (runtime handover, Dec 10, 2026): factory name plus
  // ability counts in dictionary order - TMPTR, AI, DI, DO, LED, RGB,
  // FET_LOW, FET_HI, TRIAC, PWM, DISP.
  Setup_Abilities();
  WHAT_SetLinkAppRoutines(&App_OnLinkEstablished, &App_OnLinkRemoved);
  App_LinkBegin();   // EXPERIMENT (Dec 12, 2026): hand the library this app's data registry, reset routine, and ritual table queries - before WHAT_begin().
  WHAT_begin();
  App_LinkLoadEEPROM();   // Load this app's link table (after WHAT_begin sizes ESP32 EEPROM emulation).
  Serial.println("WHAT_Began");
  //Setup_ZigBee_Rx();

  //**********************  NEO Pixels   ***************************/
  //FastLED.addLeds<WS2811, NEOPIXEL_DATA_PIN, GRB>(leds, 1);   //****NOTE *** NEOPixels are GRB (NOT RGB)!!!!
  //leds[0] = lightcolor[0];
  //FastLED.show(); // Lamp test.  Show each possible color for an instant.
   
// ******** Local setup routines ********************** //  
  Setup_Tmptr();
  //Setup_Analog_In();
  //Setup_FET_Out();
  Setup_COMM(); // Register messages and other setup in there.
  #ifdef DX_ONLY
  Serial.print(F("gblMailbox.networkStateColor:")); Serial.println(gblMailbox.networkStateColor,DEC);
  Serial.print(F("gblMailbox.networkState:")); Serial.println(gblMailbox.networkState,DEC);
  #endif

  Setup_remoteControl();

#ifdef __WHAT_FULLLINK_h
  // FULL LINK (Nov 27, 2026): the link layer's pin tables (its transmit
  // side is unused here - WHAT_LINK_APP_SENDS_VALUES is defined in this
  // folder's z_WHAT_FullLink.h because Loop_SendData already broadcasts
  // this app's inputs), then begin: registers the link messages, the
  // entry message, and the value commands.
  gblLinkIO.inputPin[0] = ANALOG1_PIN;
  gblLinkIO.inputPin[1] = ANALOG2_PIN;
  gblLinkIO.inputPin[2] = ANALOG3_PIN;
  gblLinkIO.outputPin[0] = o_FET1_PIN;
  gblLinkIO.outputPin[1] = o_FET2_PIN;
  gblLinkIO.outputPin[2] = o_FET3_PIN;
  WHAT_LINK_begin();
#endif

  Setup_PWMInterrupt();  // INTERRUPT PWM (Nov 26, 2026): arm the 400 Hz Timer2 PWM for the FET outputs.

}

// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC Loop
void loop() {
  // put your main code here, to run repeatedly:
  Loop_Network_Button_Light();    // checks the RAW button reserved for networking, and outputs the light state. (PORT Nov 24, 2026: call enabled - it was commented out, which left BOTH the network button unread and the RGB network light dark.)
  Loop_WHAT(); // WHAT.ino -  Monitors and communicates for Wireless Home Automation and Telemetry
  App_LinkDispatch();   // EXPERIMENT (Dec 12, 2026): match this pass's staged value packets against THIS APP's entry table.
  App_LinkDumpCheck();  // Pace out REPLY packets for a pending GET.
#ifdef __WHAT_FULLLINK_h
  Loop_WHAT_LINK(); // FullLink pairing state machine (Nov 27, 2026). Runs after Loop_WHAT so it sees this pass's packets.
  Loop_LinkApplyOutputs(); // Render the dispatch's decision: entry-driven outputs, or legacy direct control.
#endif
  //checkVoltage(); //(this routine)  Measures the voltage powering this device.
  //Loop_Tmptr();
#ifdef SIMULATED_INPUTS
  Loop_SimulatedInputs();  // TEST: simulated inputs (see the SIMULATED_INPUTS define). Mutually exclusive with the real reader below.
#else
  Loop_ReadInputs();
#endif
  // INTERRUPT PWM (Nov 26, 2026): in PWM mode the Timer2 ISR drives the FET
  // outputs from PWM_OUT_1/2/3, so the loop has nothing to do here. In DIGITAL
  // mode the Rx_CMD_DIG01_04_FET handler writes the FET pins directly and the
  // ISR stands down. (The loop-driven setFetOutputs() call used to live here.)

  Loop_SendData();
#ifdef LINK_BENCH_TEST
  Loop_LinkBenchTest();  // TEST only (see the LINK_BENCH_TEST define): one broadcast GET-all shortly after joining.
#endif

//  Loop_MonitorButtonLight();
  //PeriodicTx();
//  slowUpdate();
}
// *********************************************************************
// ***************  Setup Routines *************************************
// *********************************************************************


// TOC RemoteControl setup
void  Setup_remoteControl(void)
{
  // register messages
  // FULL LINK MERGE (Nov 27, 2026): CMD_PWM01_04 and CMD_DIG01_04 are NOT
  // registered here anymore - the link table's staging handlers take
  // them (registered by App_LinkBegin in the base since the
  // Nov 30, 2026 split; WHAT_LINK_begin before that), and this app's handlers (below, renamed
  // _FET and fed staged values) run as the dispatch's legacy path when a
  // packet names no link entry. (In the plain WHAT_RemoteControl folder
  // these two registrations stand as they were.)
  //RegisterWHATMessage (CMD_PWM01_04, &Rx_CMD_PWM01_04); // This is an entry that will not change.
  //RegisterWHATMessage (CMD_DIG01_04, &Rx_CMD_DIG01_04_FET); // FIXED: this registration was missing, so received digital (on/off) messages were thrown away.
//  RegisterWHATMessage (CMD_PWM01_01, &Rx_CMD_PWM01_01); // This is an entry that will not change.
//  RegisterWHATMessage (CMD_PWM01_02, &Rx_CMD_PWM01_02); // This is an entry that will not change.
//  RegisterWHATMessage (CMD_PWM01_03, &Rx_CMD_PWM01_03); // This is an entry that will not change.

  gbl_SupplyMillivolts = getSupplyMillivolts();  // Measured supply (battery) voltage.
}

#ifdef LINK_BENCH_TEST
// TOC Link bench test
void Loop_LinkBenchTest(void)
{
  // Fire once, ~15 s after this unit first settles into NET_ALIVE:
  // long enough for a peer to be up and listening. The replies stage
  // in the link layer and print under LINK_MONITOR as they arrive.
  static bool _st_fired = false;
  static uint32_t _st_aliveSince = 0;
  if (_st_fired) return;
  if (gblMailbox.networkState != WHAT_NET_ALIVE) { _st_aliveSince = 0; return; }
  if (_st_aliveSince == 0) { _st_aliveSince = millis(); return; }
  if (millis() - _st_aliveSince >= 15000)
  {
    _st_fired = true;
    Serial.println(F("BENCH TEST: broadcasting GET link entries (all)"));
    Tx_GET_LINK_ENTRY_03(0xFFFF, 0xFF);
  }
}
#endif

// TOC FET output handlers
void Rx_CMD_DIG01_04_FET (void)
{
  // FULL LINK MERGE (Nov 27, 2026): this was the registered CMD_DIG01_04
  // handler taking (WHAT_Packet, _index). In this folder the link layer
  // registers that command and stages the packet; this function is now
  // the DIRECT path, called by Loop_LinkApplyOutputs when a digital
  // packet was DIRECTED at this device, and it reads the staged bytes
  // (gblAppLink.commandedDigMask / gblAppLink.commandedOutputs) instead of the
  // packet. The body below is otherwise the Nov 24, 2026 fixed handler,
  // unchanged: it was renamed _FET on Nov 24 because z_WHAT_FullLink.ino
  // defines its own Rx_CMD_DIG01_04 (the staging handler).
  // This hardware only has 3 outputs, so inputs 0,1,&2 will control them as digital.
  // Recivieng a digital message will also revert the outputs to digital.
  analog_control = DIGITAL_OUTPUTS;
  // FIXED: per z_WHAT_Command.h a CMD_DIG01_04 message is [length][command][MASK][HIGH/LOW states].
  // The old code read the MASK byte (payload[_index + 2]) as if it were the states,
  // wrote output #0 ON in both branches, and wrote outputs #1/#2 backwards.
  // The MASK says which outputs this message commands; the states byte carries the on/off bits.
  uint8_t _mask   = gblAppLink.commandedDigMask;
  uint8_t _states = gblAppLink.commandedOutputs;
  // FETs are active HIGH (see Setup_FET_Out): state bit set = FET ON = HIGH, bit clear = OFF = LOW.
  // PWM_OUT_x and b_o_FETx are kept in step so the rest of the sketch sees the same output state.
  // OUTPUT #0
  if(_mask & (0b00000001))
  {
    digitalWrite(o_FET1_PIN, (_states & 0b00000001) ? HIGH : LOW);
    PWM_OUT_1 = (_states & 0b00000001) ? 100 : 0;
    b_o_FET1  = (_states & 0b00000001) ? HIGH : LOW;
  }
  // OUTPUT #1
  if(_mask & (0b00000010))
  {
    digitalWrite(o_FET2_PIN, (_states & 0b00000010) ? HIGH : LOW);
    PWM_OUT_2 = (_states & 0b00000010) ? 100 : 0;
    b_o_FET2  = (_states & 0b00000010) ? HIGH : LOW;
  }
  // OUTPUT #2
  if(_mask & (0b00000100))
  {
    digitalWrite(o_FET3_PIN, (_states & 0b00000100) ? HIGH : LOW);
    PWM_OUT_3 = (_states & 0b00000100) ? 100 : 0;
    b_o_FET3  = (_states & 0b00000100) ? HIGH : LOW;
  }

}

void Rx_CMD_PWM01_04_FET (void)
{
  // FULL LINK MERGE (Nov 27, 2026): this was the registered CMD_PWM01_04
  // handler taking (WHAT_Packet, _index), called once per block in a
  // packet, writing PWM_OUT_x per channel. In this folder the link layer
  // registers that command and stages the packet's three channel values
  // (gblAppLink.commandedPWM[]); this function is now the DIRECT path,
  // called by Loop_LinkApplyOutputs when a PWM packet was DIRECTED at
  // this device, and it applies all three staged values at once - the same
  // end state the per-block calls produced. Renamed _FET because
  // z_WHAT_FullLink.ino defines its own Rx_CMD_PWM01_04 (the staging
  // handler) - the same collision the digital handler was renamed for
  // on Nov 24, 2026.
  analog_control = PWM_OUTPUTS; // FIXED: a PWM message puts the outputs back into PWM mode (the digital handler above does the reverse).
  PWM_OUT_1 = gblAppLink.commandedPWM[0];
  PWM_OUT_2 = gblAppLink.commandedPWM[1];
  PWM_OUT_3 = gblAppLink.commandedPWM[2];
  Serial.print(F("Rx PWM_OUT: ")); Serial.print(PWM_OUT_1); Serial.print(F(", ")); Serial.print(PWM_OUT_2); Serial.print(F(", ")); Serial.println(PWM_OUT_3);
}

// TOC Apply linked outputs
void Loop_LinkApplyOutputs(void)
{
  // FULL LINK (Nov 27, 2026): App_LinkDispatch (in Loop_WHAT_LINK, just
  // before this in loop) sorted the last value packet into its outcome,
  // and this renders it (Gary's rule, Nov 27, 2026):
  //  - a BROADCAST the table names: entries drove outputs - copy the
  //    table's values to the PWM duties (a digital entry's 0/100 renders
  //    as a duty too - the FET cannot tell the difference);
  //  - a packet DIRECTED at this device: this app's original direct
  //    control, through the handlers below, exactly as before links.
  //  - a broadcast naming no entry never reaches this function.
  if (gblAppLinkRxFlags.f_LINK_OUTPUTS_APPLIED)
  {
    gblAppLinkRxFlags.f_LINK_OUTPUTS_APPLIED = false;
    analog_control = PWM_OUTPUTS;
    PWM_OUT_1 = gblLinkIO.outputValue[0];
    PWM_OUT_2 = gblLinkIO.outputValue[1];
    PWM_OUT_3 = gblLinkIO.outputValue[2];
  }
  else if (gblAppLinkRxFlags.f_LINK_LEGACY_PWM)
  {
    gblAppLinkRxFlags.f_LINK_LEGACY_PWM = false;
    Rx_CMD_PWM01_04_FET();
  }
  else if (gblAppLinkRxFlags.f_LINK_LEGACY_DIG)
  {
    gblAppLinkRxFlags.f_LINK_LEGACY_DIG = false;
    Rx_CMD_DIG01_04_FET();
  }
}

// TOC Temperature
void Setup_Tmptr(void)
{
  pinMode(TMPTR1_PIN,INPUT);
}

// *************
// TOC IO setup
void Setup_Analog_In(void)
{
  pinMode(ANALOG1_PIN,INPUT);
  pinMode(ANALOG2_PIN,INPUT);
  pinMode(ANALOG3_PIN,INPUT);
}

// *************
void Setup_FET_Out(void)
{
  pinMode(o_FET1_PIN,OUTPUT);
  digitalWrite(o_FET1_PIN,LOW);  // FETs are active HIGH
  pinMode(o_FET2_PIN,OUTPUT);
  digitalWrite(o_FET2_PIN,LOW);  // FETs are active HIGH
  pinMode(o_FET3_PIN,OUTPUT);
  digitalWrite(o_FET3_PIN,LOW);  // FETs are active HIGH
}

// *************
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
//  pinMode(b_BUTTON_LIGHT_PIN,OUTPUT);
//  digitalWrite(b_BUTTON_LIGHT_PIN,LOW); // Lights are active HIGH
  pinMode(b_BUTTON_PIN,INPUT_PULLUP);
}
// *************
void Setup_COMM(void)
{
  //RegisterZIGMessage(CMD_COLOR0n_04, &RxLightControl);
  //RegisterZIGMessage(CMD_FET01_04, &RxFETControl);
  //RegisterWHATMessage(CMD_COLOR0n_04, &RxLightControl);
  //RegisterWHATMessage(CMD_FET01_04, &RxFETControl);
  // (CMD_DIG01_04 is registered in Setup_remoteControl, handled by Rx_CMD_DIG01_04_FET.)
  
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
#ifdef __DISPLAY_ILI9341_T3__    // If there is a display defined, handle this routine differently
  #define _NETWORK_BUTTON_UPDATE_RATE 1000  // this will update the network button even if its state does not change.
  static uint64_t t_network_button_update = millis();
  String _line2Text = "        ";

   if(t_network_button_update <= millis())
  {
    t_network_button_update = millis()+ _NETWORK_BUTTON_UPDATE_RATE;
    _LastNetworkStateColor = WHAT_LIGHT_OFF;
  }
  
  btn_NETWORK();  //(z_Display_main.ino) checks the state of the virtual pushbutton on the touchscreen and feeds that to the button variable. 
  //Serial.println("Virtual Network Button");

#else      
  gblMailbox.networkButton = !digitalRead(b_BUTTON_PIN);   // Button is active LOW.  Read the state of the physical button designated for networking, and put it in the holding variable.
  //Serial.println("Physical Network Button");
#endif

  if(_LastNetworkStateColor != gblMailbox.networkStateColor )
  {
    _LastNetworkStateColor = gblMailbox.networkStateColor;
    switch(gblMailbox.networkStateColor)
    {
      case WHAT_LIGHT_OFF:
        digitalWrite(b_RED_RGB_PIN,HIGH);   //Light off.
        digitalWrite(b_GREEN_RGB_PIN,HIGH); 
        digitalWrite(b_BLUE_RGB_PIN,HIGH);
        // Show_btn_NETWORK(/*Color of the button*/ILI9341_DARKGREY, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ "Network",/*line2 Text*/ "  OFF   ");
        break;
      
     case WHAT_LIGHT_RED:
        digitalWrite(b_RED_RGB_PIN,LOW);    // Red light.
        digitalWrite(b_GREEN_RGB_PIN,HIGH); 
        digitalWrite(b_BLUE_RGB_PIN,HIGH);
//        Show_btn_NETWORK(/*Color of the button*/ILI9341_RED, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ "Network",/*line2 Text*/ "FAILED");
        break;
 
    case WHAT_LIGHT_GREEN:
        digitalWrite(b_RED_RGB_PIN,HIGH);  //Light Green
        digitalWrite(b_GREEN_RGB_PIN,LOW); 
        digitalWrite(b_BLUE_RGB_PIN,HIGH);
        // Show_btn_NETWORK(/*Color of the button*/ILI9341_DARK_RED, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ "Network",/*line2 Text*/ "PENDING");
        break;
 
    case WHAT_LIGHT_BLUE:
        digitalWrite(b_RED_RGB_PIN,HIGH);  //Light Blue
        digitalWrite(b_GREEN_RGB_PIN,HIGH); 
        digitalWrite(b_BLUE_RGB_PIN,LOW);
        // Show_btn_NETWORK(/*Color of the button*/ILI9341_DARK_RED, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ "Network",/*line2 Text*/ "PENDING");
        break;

    case WHAT_LIGHT_WHITE:
        analogWrite(b_RED_RGB_PIN, 255 - ((WHITE_RED_PERCENT * 255) / 100));  //Light White - red dimmed to WHITE_RED_PERCENT (active LOW: the PWM value is the OFF fraction). The other cases use digitalWrite on this pin, which cancels the PWM again.
        digitalWrite(b_GREEN_RGB_PIN,LOW); 
        digitalWrite(b_BLUE_RGB_PIN,LOW);
        // Adopted base (Nov 26, 2026): a preemie searching as a replacement shows steady WHITE.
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
// void checkVoltage(void)
// {
//   #define VOLTAGEDELAYRATE 1000
//   static double t_VOLTAGEDelay = millis();

//   if(t_VOLTAGEDelay <= millis())
//   {
//     t_VOLTAGEDelay = millis() + VOLTAGEDELAYRATE;
//     gbl_Volts = (analogRead(BATTERYMEASUREPIN) * A2D_to_VOLTS);
//       //Serial.print(volts);Serial.print("  ");
//       //Serial.println(analogRead(BATTERYMEASUREPIN));
//     if(gbl_Volts>VOLTAGETHRESHOLD)
//     {
//       //gbl_t_light_on_time = gbl_t_light_on_reset;
//       gbl_b_belowVthreshold = false;
//     }
//     else
//     {
//       gbl_b_belowVthreshold = true; // Indicate to the rest of the program that the timer should be active.
//     }
//     if(gbl_Volts<VOLTAGESHUTOFF)
//     {
//       gbl_b_belowVshutdown = true;    //
//       //gbl_purpleLight_Percent = 0;  // this takes the place of gbl_Light_ON
//       //gbl_buttonLight_Percent = 0;  // this is the brightness of the button backlight.        
//       //gbl_floorLight_Percent = 0;
//       //gbl_b_buttonBlinking = false;
//     }
//     else
//     {
//        gbl_b_belowVshutdown = false;  //If above the shutdown threshold, change the flag
//     }
//       //Serial.print("Voltage:");Serial.println(gbl_Volts);
//   }
// }

// TOC Supply voltage
uint16_t getSupplyMillivolts(void) {
    // Read 1.1V reference against AVcc
    // set the reference to Vcc and the multiplexer to the 1.1V internal bandgap
    #if defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
        ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
    #elif defined(__AVR_ATmega32U4__) || defined(__AVR_ATmega32U4RUM__)
        ADMUX = _BV(REFS0) | _BV(MUX4) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
        ADCSRB = 0; // Ensure MUX5 is cleared
    #endif

    delay(2); // Wait for Vref to settle
    ADCSRA |= _BV(ADSC); // Start conversion
    while (bit_is_set(ADCSRA, ADSC)); // Measuring...

    uint8_t low  = ADCL; // Must read ADCL first - it locks the registers
    uint8_t high = ADCH; // Unlocks both

    long result = (high << 8) | low;

    // Calculate Vcc (in millivolts); 1125300 = 1.1V * 1023 * 1000
    // (You can tweak 1125300 slightly if your chip's specific internal 1.1V is actually 1.09V or 1.11V)
    // INTEGER MATH (Nov 30, 2026): was float vcc = 1125300.0 / result, returned in volts. 
    return (uint16_t)((1125300L + result / 2) / result); // Return Vcc in millivolts (the + result/2 rounds to the nearest)
}

// *********************************************************************
void Loop_Tmptr(void)
{
  // This is for an LM61.  Vo = (+10 mV/°C x T °C) + 600 mV.
  //                       Tmptr = (Vo-600mV)/10mV/°C 
  //                       Vo = (5v/A2D_5V)* rawA2Dcounts  
  //                       so Tmptr(°C) = ((rawA2Dcounts * (5v/A2D_5V))-600mV)/10
  //  The datasheet also has a table of values.
  //  -30C = 0.3v       100C = 1.6v
  // This can be used in the MAP function.
  
 // ************ Setup for Temperature Sensor ****************** 
//#define TMPTR_MAX_A2D_VOLTS 4.5    // Call getSupplyVoltage routine to calculate this! // Nano Values
//#define TMPTR_MAX_A2D_COUNTS 500.0 // Nano Values
//#define TMPTR1_PIN A7              // LM61

// *********************************************************************
    #define TMPTR_DELAY 10000
    static unsigned long tmptr_delay = millis(); // Use unsigned long for millis()

    if(millis() >= tmptr_delay) 
    {
      
        tmptr_delay = millis() + TMPTR_DELAY; // Reset the timer

        // 1. Read the raw ADC value first
        uint16_t _rawA2Dcounts = analogRead(TMPTR1_PIN);
        #ifdef APP_MONITOR
        Serial.print("Raw A2D:"); Serial.println(_rawA2Dcounts);
        #endif

        // 2. Convert raw counts to millivolts (INTEGER MATH, Nov 30, 2026: was float volts)
        uint16_t _volts_mV = (uint16_t)(((uint32_t)_rawA2Dcounts * getSupplyMillivolts() + TMPTR_MAX_A2D_COUNTS / 2) / TMPTR_MAX_A2D_COUNTS);

        // 3. Convert millivolts to Celsius based on LM61 formula: Voc = (10mV * C) + 600mV
        // In tenths of a degree it falls straight out: DegC x10 = mV - 600.
        tmprtr_DegC_x10_local_1 = (int16_t)_volts_mV - 600;

        // 4. Convert Celsius to Fahrenheit, still in tenths: DegF x10 = DegC x10 * 9 / 5 + 320 (rounded to nearest)
        int16_t _degC9 = tmprtr_DegC_x10_local_1 * 9;
        tmprtr_DegF_x10_local_1 = (int16_t)((_degC9 + (_degC9 >= 0 ? 2 : -2)) / 5) + 320;

        #ifdef APP_MONITOR
        Serial.print("DegF:"); Serial.print(tmprtr_DegF_x10_local_1 / 10); Serial.print(F(".")); Serial.println(abs(tmprtr_DegF_x10_local_1 % 10));
        Serial.print("Supply Voltage mV:"); Serial.println(getSupplyMillivolts());
        #endif
    }
}


// ***************
// TOC Read inputs
void Loop_ReadInputs(void)
{
  #define ANALOG_DELAY 1000  
  static unsigned long analog1_delay = millis();
  static unsigned long analog2_delay = millis() + 100;
  static unsigned long analog3_delay = millis() + 200;
  
  if(analog1_delay <= millis())
  {
  analog1_delay = millis() + ANALOG_DELAY;  // Reset the delay timer for this channel
  analog_mV1 = (uint16_t)(((uint32_t)analogRead(ANALOG1_PIN) * getSupplyMillivolts() + MAX_A2D_COUNTS / 2) / MAX_A2D_COUNTS);
  // INTEGER MATH (Nov 30, 2026): millivolts keep the resolution map() once lost to
  // whole-volt steps - one A2D count is ~29 mV on this divider, and the value keeps
  // all of it. Stores Analog 1 in millivolts for later broadcast.
  } 
  if(analog2_delay <= millis())
  {
  analog2_delay = millis() + ANALOG_DELAY;  // Reset the delay timer for this channel
  analog_mV2 = (uint16_t)(((uint32_t)analogRead(ANALOG2_PIN) * getSupplyMillivolts() + MAX_A2D_COUNTS / 2) / MAX_A2D_COUNTS);
  // Integer millivolts, as for channel 1. Stores Analog 2 in millivolts for later broadcast.
  } 
  if(analog3_delay <= millis())
  {
 analog3_delay = millis() + ANALOG_DELAY;  // Reset the delay timer for this channel
  analog_mV3 = (uint16_t)(((uint32_t)analogRead(ANALOG3_PIN) * getSupplyMillivolts() + MAX_A2D_COUNTS / 2) / MAX_A2D_COUNTS);
  // Integer millivolts, as for channel 1. Stores Analog 3 in millivolts for later broadcast.
  } 
}
// ***************

// *********************************************************************
// INTERRUPT PWM (Nov 26, 2026, Gary's call): a Timer2 compare interrupt
// drives the three FET outputs at 400 Hz, independent of loop() load.
// This replaces setFetOutputs(), which ran from loop() and timed its
// edges with millis() - any long loop pass (radio bursts, transmits,
// serial prints) stretched or cut a pulse, the rogue widths on the
// scope (Nov 26, 2026). Here the hardware timer owns the edges: one
// tick every 25 us, 100 ticks per 2.5 ms cycle, each tick = 1% of
// duty. The Rx handlers only write PWM_OUT_1/2/3 and analog_control;
// the ISR does the rest. In DIGITAL mode the ISR stands down and the
// digital Rx handler owns the pins, exactly as before. 0% and 100%
// still fall out of the same comparison as steady off / steady on.
// *********************************************************************
volatile uint8_t _pwmTick = 0;   // 0..99 within the current 2.5 ms cycle.

// TOC PWM interrupt
void Setup_PWMInterrupt(void)
{
  // Timer2 in CTC mode: the 16 MHz clock / 8 prescaler = 2 MHz (0.5 us
  // per count); OCR2A = 49 gives a compare every 50 counts = 25 us.
  // Timer2 is otherwise unused here - it would only conflict with
  // analogWrite on pins 3 and 11, which this sketch never uses (the
  // network light's analogWrite is pin 5, a Timer0 pin), and millis()
  // and delay() run on Timer0, unaffected.
  cli();
  TCCR2A = 0;
  TCCR2B = 0;
  TCNT2 = 0;
  OCR2A = 49;
  TCCR2A |= (1 << WGM21);    // CTC: clear the timer on compare match.
  TCCR2B |= (1 << CS21);     // Prescaler 8.
  TIMSK2 |= (1 << OCIE2A);   // Enable the compare-A interrupt.
  sei();
}

ISR(TIMER2_COMPA_vect)
{
  if (analog_control != PWM_OUTPUTS) return;  // DIGITAL mode: the Rx handler owns the pins.
  // A0/A1/A2 are PORTC bits 0/1/2 on the Nano. One port write lands all
  // three edges at the same instant; the mask preserves the other PORTC
  // pins (A3-A5 are the analog inputs - their state must not change).
  uint8_t _port = PORTC & ~0x07;
  if (_pwmTick < PWM_OUT_1) _port |= 0x01;
  if (_pwmTick < PWM_OUT_2) _port |= 0x02;
  if (_pwmTick < PWM_OUT_3) _port |= 0x04;
  PORTC = _port;
  if (++_pwmTick >= PWM_TICKS_PER_CYCLE) _pwmTick = 0;
}



// ***************
// TOC Monitor button light
void Loop_MonitorButtonLight(void)
{
  // This will send an update of the button state every second, and immediately when it changes state.
  static bool _lastButtonState = false;
  #define _BUTTON_DELAY 5000 
  static unsigned long _button_delay = millis();
  #define _THIS_BUTTON_MASK 0b00000001
  //bool _thisButton = digitalRead(b_BUTTON_PIN);
  bool _thisButton = (analogRead(b_BUTTON_PIN)<500);
  //Serial.println(_thisButton);

  //digitalWrite(b_BUTTON_LIGHT_PIN, !_thisButton); // Reflect the button status on the light.
  if(_lastButtonState != _thisButton)
  { // The button state has changed, so update the message immediately
    _button_delay = millis(); // Reset the delay so this will update immediately.
    Serial.println("NewButton");
  }
  if(_button_delay <= millis())
  { // If it is time, send the state of the button as a stand alone message.
    _button_delay = millis()+_BUTTON_DELAY; // Reset the delay so this will update immediately.
    uint8_t _index =0;
    WHAT_Tx_Packet.payload[_index++] = 4;
    WHAT_Tx_Packet.payload[_index++] = CMD_DIG01_04;
    WHAT_Tx_Packet.payload[_index++] = _THIS_BUTTON_MASK;
    WHAT_Tx_Packet.payload[_index++] = _thisButton;
    WHAT_Tx_Packet.pan_id = gblNetwork.panID;         // PORT: header fields the current base requires (was filled by defaults in the old base).
    WHAT_Tx_Packet.destination = 0xFFFF;
    WHAT_Tx_Packet.sourceaddress = mySourceAddress;

    WHAT_TransmitPacket(WHAT_Tx_Packet);
    digitalWrite(b_RED_RGB_PIN,!(bool)(_thisButton));

    //Serial.println("Tx Button");
    //mrf.send16(GLOBAL_DESTINATION, _payload);
  }
  _lastButtonState = _thisButton;
  //digitalWrite(b_BUTTON_LIGHT_PIN,_thisButton);
}

// ***************
// TOC Simulated inputs
void Loop_SimulatedInputs(void)
{
  // TEST (Nov 24, 2026, Gary's request): stands in for Loop_ReadInputs when
  // SIMULATED_INPUTS is defined - the two never run together. Steps a simulated
  // input from 0% to 100% in 10% steps, one step every 5 seconds, then wraps
  // back to 0%. All three channels get the same value. Writes the SAME
  // variables the real reader writes (analog_mV1/2/3, in millivolts, as a fraction
  // of the measured supply - exactly what a pot wiper would produce), so the
  // normal transmit path sends the simulated values as if pots were attached.
  static uint8_t _st_simPercent = 0;
  static unsigned long _st_simTimer = millis();
  uint16_t _sim_mV = (uint16_t)(((uint32_t)getSupplyMillivolts() * _st_simPercent + 50) / 100);
  analog_mV1 = _sim_mV;
  analog_mV2 = _sim_mV;
  analog_mV3 = _sim_mV;
  if(_st_simTimer <= millis())
  {
    _st_simTimer = millis() + 5000;  // Next step in 5 seconds.
    _st_simPercent += 10;
    if(_st_simPercent > 100) _st_simPercent = 0;
  }
}

// TOC Send data
void Loop_SendData(void)
{

  static unsigned long _transmit_delay = millis();
  static uint8_t _st_sent1 = 0xFF, _st_sent2 = 0xFF, _st_sent3 = 0xFF;   // Last transmitted percents (0xFF = never sent, so the first check always sends).
  static unsigned long _st_lastSendAt = 0;   // millis() of the last transmission, for the slow refresh.

  if(_transmit_delay <= millis())
  {
    _transmit_delay = millis() + TRANSMIT_DELAY;  // Re-arm the check first: every path below (gate, no-change, send) leaves it set.
    // PORT (Nov 24, 2026, Gary's call): joined-only send gate. A device that has not
    // joined a network yet (still a preemie, address 0xFFFF) stays silent - the old
    // code had no network state and broadcast unconditionally, which would let two
    // un-joined boards drive each other's FETs during setup.
    if(mySourceAddress >= 0xFFFF)
    {
      return;  // (The check timer was re-armed at the top of this pass.)
    }
    WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
    _WHAT_Tx_Packet.WHAT_DATA_MESSAGE; 
    _WHAT_Tx_Packet.pan_id = gblNetwork.panID;        // PORT: the network this device actually joined (was the hardcoded PANID define).
    _WHAT_Tx_Packet.destination = 0xFFFF;             // PORT: broadcast (was the fixed DESTINATIONADDRESS peer).
    _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // PORT: my auto-addressed identity (was the hardcoded SOURCEADDRESS define).

    uint8_t _index = 1;
    // SEND-ON-CHANGE (Nov 30, 2026, Gary's call): the percents are computed first,
    // and the packet below is built and sent only when one of them has moved at
    // least SEND_ON_CHANGE_PERCENT since the last send - or when TRANSMIT_REFRESH
    // ms have passed since the last send (the slow refresh). Before this, the app
    // broadcast every TRANSMIT_DELAY whether or not anything had changed.
    uint16_t _supply_mV = getSupplyMillivolts();  // One supply snapshot for all three channels (the float code re-measured per channel).
    uint8_t _pwm1 = (uint8_t)constrain(((uint32_t)analog_mV1 * 100 + _supply_mV / 2) / _supply_mV, 0, 100);   // INTEGER MATH (Nov 30, 2026): the + _supply_mV/2 term IS the Nov 26, 2026 rounding fix (was +0.5 before the float conversion, which truncated - 29.97% was sent as 29). Values still round to the nearest percent.
    uint8_t _pwm2 = (uint8_t)constrain(((uint32_t)analog_mV2 * 100 + _supply_mV / 2) / _supply_mV, 0, 100);   // Integer rounding, as channel 1.
    uint8_t _pwm3 = (uint8_t)constrain(((uint32_t)analog_mV3 * 100 + _supply_mV / 2) / _supply_mV, 0, 100);   // Integer rounding, as channel 1.
    bool _moved = (abs((int)_pwm1 - (int)_st_sent1) >= SEND_ON_CHANGE_PERCENT) || (abs((int)_pwm2 - (int)_st_sent2) >= SEND_ON_CHANGE_PERCENT) || (abs((int)_pwm3 - (int)_st_sent3) >= SEND_ON_CHANGE_PERCENT);
    if (!_moved && ((millis() - _st_lastSendAt) < TRANSMIT_REFRESH)) return;   // Nothing to say, and the refresh is not due.
    _st_sent1 = _pwm1; _st_sent2 = _pwm2; _st_sent3 = _pwm3; _st_lastSendAt = millis();
    // Serial.print("Channel:");Serial.println(mrf.read_long(MRF_RFCON0));
    //Build payload
    //#define PAYLOAD_SIZE 10 //(Including this byte)
 
    // FIXED (all three blocks): the length byte is the total bytes in the block INCLUDING
    // the length byte itself (the "_04" in CMD_PWM01_04 = 4 bytes). It was 3, so the
    // receiver's parser stepped 1 byte short and only ever delivered channel 1.
    // FIXED: channels 2 and 3 were sending PWM_OUT_2 / PWM_OUT_3 (this board's own output
    // state) instead of this board's inputs; each channel now sends its own analog input.
    // FIXED: percent is taken against the measured supply voltage (was a hardcoded 5).
    _WHAT_Tx_Packet.payload[_index++] = 4;                    // Length of analog in1 message block
    _WHAT_Tx_Packet.payload[_index++] = CMD_PWM01_04;  //MID
    _WHAT_Tx_Packet.payload[_index++] = 1;
    _WHAT_Tx_Packet.payload[_index++] = _pwm1;   // Data Value (percent, computed above)
    uint8_t _sent1 = _pwm1;  // Kept so the print after the send can show the actual values transmitted.

    _WHAT_Tx_Packet.payload[_index++] = 4;                    // Length of analog in2 message block
    _WHAT_Tx_Packet.payload[_index++] = CMD_PWM01_04;  //MID
    _WHAT_Tx_Packet.payload[_index++] = 2;
    _WHAT_Tx_Packet.payload[_index++] = _pwm2;   // Data Value
    uint8_t _sent2 = _pwm2;

    _WHAT_Tx_Packet.payload[_index++] = 4;                    // Length of analog in3 message block
    _WHAT_Tx_Packet.payload[_index++] = CMD_PWM01_04;  //MID
    _WHAT_Tx_Packet.payload[_index++] = 3;
    _WHAT_Tx_Packet.payload[_index++] = _pwm3;   // Data Value
    uint8_t _sent3 = _pwm3;

    // // Send the temperature from the local sensor:
    // _WHAT_Tx_Packet.payload[_index++] = 3;        // Length of the temperature message
    // _WHAT_Tx_Packet.payload[_index++] = TEMPERATURE01_DEG_C_03;  //MID 
    // _WHAT_Tx_Packet.payload[_index++] = (int8_t)tmprtr_DegC_local_1;   // Data Value - DegC as a SIGNED INTEGER
    // Serial.print("TxTemperature ");Serial.println(tmprtr_DegC_local_1);
    // Serial.print("DegF:");Serial.println(tmprtr_DegF_local_1);
/*     
    // Send Analog In 1 (order of messages does not matter)
    _WHAT_Tx_Packet.payload[_index++] = 6;                    // Length of analog in1
    _WHAT_Tx_Packet.payload[_index++] = REPLY_ANALOG01_06;  //MID 
    float2byte.myFloat = analog_in1;
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[0];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[1];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[2];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[3];   // Data Value

    // Send Analog In 2 (order of messages does not matter)
    _WHAT_Tx_Packet.payload[_index++] = 6;                    // Length of analog in1
    _WHAT_Tx_Packet.payload[_index++] = REPLY_ANALOG01_06;  //MID 
    float2byte.myFloat = analog_in2;
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[0];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[1];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[2];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[3];   // Data Value
    
    // Send Analog In 3 (order of messages does not matter)
    _WHAT_Tx_Packet.payload[_index++] = 6;                    // Length of analog in1
    _WHAT_Tx_Packet.payload[_index++] = REPLY_ANALOG01_06;  //MID 
    float2byte.myFloat = analog_in3;
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[0];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[1];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[2];   // Data Value
    _WHAT_Tx_Packet.payload[_index++] = float2byte.myBytes[3];   // Data Value

   // Send digital information (pack bits into a single byte)
    _WHAT_Tx_Packet.payload[_index++] = 3;            // Length of analog in1
    _WHAT_Tx_Packet.payload[_index++] = REPLY_DIG01_03;  //MID 
    _WHAT_Tx_Packet.payload[_index++] = (digitalRead(DIGITAL1_PIN)+(digitalRead(DIGITAL2_PIN)<<1)+(digitalRead(DIGITAL3_PIN)<<2) + (digitalRead(DIGITAL3_PIN)<<2));

   // Send FET state as part of the transmission (pack bits into a single byte)
    _WHAT_Tx_Packet.payload[_index++] = 3;            // Length of analog in1
    _WHAT_Tx_Packet.payload[_index++] = REPLY_FET01_03;  //MID 
    _WHAT_Tx_Packet.payload[_index++] = (b_o_FET1+(b_o_FET2<<1)+(b_o_FET3<<2));

    // Send LED state (pack bits into a single byte)
    _WHAT_Tx_Packet.payload[_index++] = 4;            // Length of analog in1
    _WHAT_Tx_Packet.payload[_index++] = REPLY_COLOR01_0n;  //MID 
    _WHAT_Tx_Packet.payload[_index++] = 01;  // Number of LEDs
    _WHAT_Tx_Packet.payload[_index++] = 01;  // THIS LED number
    // This is all-on for each color, so if this color is active, set all its bits ON in the 16 bit color, otherwise, turn those bits off. 
    _WHAT_Tx_Packet.payload[_index++] = (((!digitalRead(b_RED_RGB_PIN)*0b11111)<<12) + ((!digitalRead(b_GREEN_RGB_PIN)*0b111111)<<5) + ((!digitalRead(b_BLUE_RGB_PIN)*0b11111)));  // LED number
    _WHAT_Tx_Packet.payload[_index++] = 0xFF;
*/
    // Now that the payload is filled, send the message.
    _WHAT_Tx_Packet.payload[0] = _index; // The total payload length is captured in the first byte of the payload.

    WHAT_TransmitPacket(_WHAT_Tx_Packet);
    // Show the values just transmitted when they moved (Nov 29, 2026 log diet:
    // print on change only - the identical repeats drowned the monitor narrative.
    // Nov 30, 2026: the send decision above already knows they moved; a
    // slow-refresh retransmission of unchanged values stays silent.)
    if (_moved)
    { Serial.print(F("Sent PWM: ")); Serial.print(_sent1); Serial.print(F(", ")); Serial.print(_sent2); Serial.print(F(", ")); Serial.println(_sent3); }
  }
}
/*
// TOC Periodic transmit
void PeriodicTx (void)
{
  #define BCAST_RATE 5000
  static double _Broadcast_Time = millis();
  static uint8_t _datavalue = 0;
  
  if(_Broadcast_Time <= millis())
  {
    _Broadcast_Time = millis() + BCAST_RATE;
    uint8_t _index =0;
    WHAT_Tx_Packet.payload[_index++] = 3;
    WHAT_Tx_Packet.payload[_index++] = _datavalue++;
    WHAT_Tx_Packet.payload[_index++] = 0xFF;
    WHAT_TransmitPacket(WHAT_Tx_Packet);
    //Serial.println(Mrf24j_Read(MRF24J_BBREG2),HEX);

    #ifdef APP_MONITOR
    Serial.println("Transmitting");
    #endif

    uint8_t _payload[4];
    
    _payload[0] = 3;
    _payload[1] = NETWORK_BUTTON_02;
    _payload[2] = _datavalue;
    _payload[3] = 0xFF;
    mrf.send16(GLOBAL_DESTINATION, _payload);

  }
}
*/
// *********************************************************************
// ***************  WHAT Rx Routines *********************************
// *********************************************************************
/*
//void RxLightControl (ZIG_Packet _ZigBee_Rx_Packet,uint8_t _index)
// TOC App receive handlers
void RxLightControl (WHAT_Packet _WHAT_Rx_Packet,uint8_t _index)
{
  // This is a Light control MID
  // Structure is #bytes, MID, LED number, 16Bit color, LED number, 16Bit color,...
  uint8_t _bytes_left = _WHAT_Rx_Packet.payload[COMMAND_NUM_BYTES] - 2;  // 
  uint8_t _commandIndex = 0; // This will track which light entry is being evaluated while the command is evaluated.
  uint8_t _LED_Number = _WHAT_Rx_Packet.payload[COMMAND_DB1];
  uint16_t _LED_COLOR = _WHAT_Rx_Packet.payload[COMMAND_DB2]*0x100 + _WHAT_Rx_Packet.payload[COMMAND_DB3];

  Serial.println("Rx LightControl");

  // This hardware only supports 1 LED (number 1) with red, green, blue and annode pins.
  while(_bytes_left >1)
  { // Step thru all the commanded LED numbers and see if any target LED #1 (for this hardware)
    if(_LED_Number == 1)
    {
      // This singles out each color, and if ANY portion of that color is active, the LED turns on, since I am not PWMing the pins.
      digitalWrite(b_RED_RGB_PIN,!((_LED_COLOR & 0b1111100000000000) > 0b0000010000000000)); // If red portion of color has any value, turn it on.
      digitalWrite(b_GREEN_RGB_PIN,!(((_LED_COLOR & 0b0000011111100000) < 0b0000100000000000) & ((_LED_COLOR & 0b0000011111100000) > 0b0000000000010000)));
      digitalWrite(b_BLUE_RGB_PIN,!((_LED_COLOR & 0b0000000000011111) > 0b0000000000010000));
    }

    _bytes_left -=2;
    if(_bytes_left>0)
    {
    _commandIndex +=2;
    _LED_Number = _WHAT_Rx_Packet.payload[COMMAND_DB1 + _commandIndex];
    _LED_COLOR = _WHAT_Rx_Packet.payload[COMMAND_DB2 + _commandIndex]*0x100 + _WHAT_Rx_Packet.payload[COMMAND_DB3 + _commandIndex];
    }
  }
}

//void RxFETControl (ZIG_Packet _ZigBee_Rx_Packet,uint8_t _index)
void RxFETControl (WHAT_Packet _WHAT_Rx_Packet,uint8_t _index)
{
  Serial.println("Rx FET");

  // This is a FET control MID
  b_o_FET1 = (_WHAT_Rx_Packet.payload[COMMAND_DB1] && 0b00000001);     // FETs are active LOW.
  b_o_FET2 = (_WHAT_Rx_Packet.payload[COMMAND_DB1] && 0b00000010)>>1;
  b_o_FET3 = (_WHAT_Rx_Packet.payload[COMMAND_DB1] && 0b00000100)>>2;
}

void RxDigitalInput(WHAT_Packet _WHAT_Rx_Packet,uint8_t _index)
{
    // This is specifically written to act upon the remote digital input,
    //  which for this project will be DIGITAL 0.
    #define _BUTTON_MASK 0b00000001
    #ifdef APP_MONITOR
    Serial.println("DigitalControl");
    Serial.print(" _INDEX : ");Serial.println(_index);
    Serial.print(" payload[_index] : ");Serial.println(_WHAT_Rx_Packet.payload[_index],HEX);
    Serial.print(" payload[_index +1] : ");Serial.println(_WHAT_Rx_Packet.payload[_index+1],HEX);
    Serial.print(" payload[_index +2] : ");Serial.println(_WHAT_Rx_Packet.payload[_index+2],HEX);
    Serial.print(" payload[_index +3] : ");Serial.println(_WHAT_Rx_Packet.payload[_index+3],HEX);
    Serial.print(" payload[_index +4] : ");Serial.println(_WHAT_Rx_Packet.payload[_index+4],HEX);
    #endif
    
    if((_WHAT_Rx_Packet.payload[_index+3] & _BUTTON_MASK))
    {
      digitalWrite(o_FET1_PIN,HIGH);
    }
    else
    {
      digitalWrite(o_FET1_PIN,LOW);
    }
}
*/
