#define WHAT_C6_VERSION 26123102   // Dec 31, 2026: comment audit only.

// Library holds/manages the link table; this app controls its size
// (32 entries) and owns the meaning through one match callback.
// (Dec 12, 2026 split, now the standing design - not temporary.)
#define APP_LINK_ENTRIES 32

// TOC Identity panel
// IDENTITY PANEL (Dec 1, 2026, Gary's design): this app's WHOAMI name and
// ability counts - the whole identity a configurator can ask for, in one
// visible place. Each app carries its OWN panel: set the name and counts to
// what THIS board actually is. Declare what the board has and the app
// registers/handles, not what the code could do. Counts above 15 saturate
// at 15 when the abilities word is composed. Setup_Abilities() below hands
// this panel to the library at runtime, because sketch defines cannot reach
// the library .cpp.
#define WHAT_WHOAMI        "WHAT C6 Range"   // Factory name, max 24 characters.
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
#define WHAT_NAMED_COMMAND_RESPOND_MASK 0   // Legacy panel mask, unused here: abilities builder below calls .allNamed(), which is the live declaration.


// ***************************
// TableOfContents:
// TOC Identity panel
// TOC Abilities builder
// TOC App link routines
// TOC App link meaning
// TOC App directed registry
// TOC Range light
// TOC Range beacon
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
// TOC Virtual button
// TOC Supply voltage
// TOC Read inputs
// TOC PWM outputs
// TOC Monitor button light
// TOC Simulated inputs
// TOC Send data
// ***************************

// WHAT_C6 (Dec 10, 2026, Gary's direction): the RemoteControl app - the
// WHAT library's example, FullLink and all - running on an ESP32-C6
// Super Mini through the library's native-radio driver
// (src/radio/WHAT_Radio_ESP32C6.cpp). Same base, same link table, same
// on-air frames as the Nano/MRF24J40 nodes; the radio is the C6's own
// 802.15.4. This is the first C6 integration step: prove a C6 node can
// found/join a WHAT network and trade messages with MRF nodes.
//
// BUILD SETTINGS (Arduino IDE, esp32 package 3.3.x):
//   Board: "ESP32C6 Dev Module" - Gary's selection on his Super
//          Minis (COM5, works since Dec 10, 2026). Do not switch
//          boards for this sketch; local compiles also run under
//          "MakerGO ESP32 C6 SuperMini" as an equivalent, sizes
//          may differ slightly.
//   USB CDC On Boot: Enabled   <-- without this, Serial goes to the
//          UART0 pins and the USB Serial Monitor stays empty
//   Serial Monitor: 115200 baud
// The WHAT library must be in the Arduino libraries folder (copy
// WHAT-auto-addressing/library/WHAT from the repo) - this sketch is not
// self-contained the way the old z_WHAT folders were.
//
// HARDWARE (ACEIRMC ESP32-C6 Super Mini, common layout - go by the
// silkscreen on your board if it differs): no wiring needed for first
// light. The network button is the board's BOOT button (GPIO9) and the
// network light is the onboard WS2812 RGB LED (GPIO8). Inputs are
// SIMULATED as shipped (same as the Nano example), so the node
// broadcasts stepping values with nothing attached. FET outputs are
// bare GPIO18/19/20 - LEDs + resistors, or the AHCT245 + bin FETs of
// the KiCad board design, when you want to see them work.
//   NOTE: holding BOOT while powering up puts the C6 in download mode
//   instead of running the sketch - the Nano's hold-at-power preemie
//   reset gesture does not carry over. Press BOOT only after boot.
//   (A use serial a abandon ritual after boot, or BOOT as network button after boot; hold-at-power does not carry over.)

#define USED_EEPROM_VALUE 0x80   // Same EEPROM token/layout as the Nano apps - identity storage is the base's, unchanged.

#define TRANSMIT_DELAY 500
#define SEND_ON_CHANGE_PERCENT 5   // Send-on-change (Nov 30, 2026, Gary): Loop_SendData transmits when any channel's percent has moved at least this much since the last send...
#define TRANSMIT_REFRESH 10000     // ...or when this many ms have passed since the last send (slow refresh: missed packets self-heal, and a unit that just joined still learns the current values).

//#define LINK_BENCH_TEST  // TEST: broadcast ONE GET_LINK_ENTRY_04 (all entries) about 15 s after reaching NET_ALIVE. Leave commented out for normal use.

//#define APP_MONITOR   // PRODUCTION OFF (Gary, Dec 14, 2026): app narrative; uncomment for bench story.

#define SIMULATED_INPUTS  // TEST (Nov 24, 2026, Gary's request): simulate the analog inputs - steps 0% to 100% in 10% steps every 5 seconds. Comment out to read the real input pins.

// The radio name is documentation of intent - the board picked in the
// IDE is what actually selects the driver (see WHAT_Radio.h). The
// identity panel describing THIS app's hardware is handed to the base
// at runtime in setup() via WHAT_SetIdentityPanel(): sketch defines
// cannot reach the library's separately compiled .cpp (bench-found
// Dec 10, 2026 - the panel defines that used to sit here never arrived,
// and the node squawked the library default name).
#define WHAT_RADIO_ESP32C6   // Radio selection: this build drives the C6's native 802.15.4.
#include <WHAT.h>   // TEMPORARY experiment library (Dec 12, 2026) - not the live WHAT library.
#include <WHAT_Command.h>
#include <WHAT_FullLink.h>

// (C6 PORT: no Mrf24j object and no chip-select define - there is no
// external radio chip. The base's mrf.init() call compiles away on this
// build; Mrf24j_begin() brings the native radio up behind the seam.)
WHAT_Packet WHAT_Tx_Packet;  // Make a temporary transmit packet

const char WHAT_Am_I[] PROGMEM  = {"WHAT C6 Range"};
// TOC Abilities builder
// APP ABILITIES BUILDER (Gary, Dec 11, 2026): declare only what this app
// registers/handles. Named commands: all declared via builder (Dec 28, 2026); library decodes seen=100, INVERT=Turn Off.
// Endpoint identity (Gary, Dec 28, 2026 endpoint-command ruling):
// RGB 1 = CMD_PHYS_RGB_05 index 1 (75/1); the primary bank is
// CMD_PHYS_FET_LOW_04 index 1..3 (FET_LOW 3 = 76/3). The old
// endpoint-3 overlap (primary output 3 AND RGB 1 in one byte) is
// gone - identity is the pair, so validate/match test the pair.
void Setup_Abilities(void)
{
  WHAT_AbilitiesBuilder _abilities;
  _abilities.name(WHAT_WHOAMI)
    .ability(ABILITY_TMPTR, WHAT_COUNT_TMPTR).ability(ABILITY_AI, WHAT_COUNT_AI).ability(ABILITY_DI, WHAT_COUNT_DI)
    .ability(ABILITY_DO, WHAT_COUNT_DO).ability(ABILITY_LED, WHAT_COUNT_LED).ability(ABILITY_RGB, WHAT_COUNT_RGB)
    .ability(ABILITY_FET_LOW, WHAT_COUNT_FET_LOW).ability(ABILITY_FET_HI, WHAT_COUNT_FET_HI).ability(ABILITY_TRIAC, WHAT_COUNT_TRIAC)
    .ability(ABILITY_PWM, WHAT_COUNT_PWM).ability(ABILITY_DISP, WHAT_COUNT_DISP)
    .allNamed()   // FET/RGB outputs respond to all named commands; Turn On/Off via INVERT flag
    .apply();
}

// TOC App link routines
// LIBRARY RITUAL / APP DETAILS (Gary, Dec 11, 2026): library confirms the
// link; this app decides the explicit entries it writes for that peer.
bool App_OnLinkEstablished(uint16_t _peer)
{
  bool _ok = true;
  for (uint8_t _o = 0; _o < NUM_OUTPUTS; _o++)
    _ok = WHAT_LinkAdd(CMD_PHYS_FET_LOW_04, _o + 1, _peer, CMD_PHYS_PWM_04, _o + 1, LINK_ENTRY_FLAG_FULLLINK) && _ok;   // FET_LOW 1..3 follow peer PWM 1..3.
  _ok = WHAT_LinkAdd(CMD_PHYS_RGB_05, 1, _peer, CMD_VIRT_RGB_05, 1, LINK_ENTRY_FLAG_FULLLINK) && _ok;   // RGB 1 (75/1) follows peer virtual RGB channel 1.
  return _ok;
}
bool App_OnLinkRemoved(uint16_t _peer)
{
  bool _removed = false;
  for (uint8_t _o = 0; _o < NUM_OUTPUTS; _o++)
    _removed = WHAT_LinkRemove(CMD_PHYS_FET_LOW_04, _o + 1, _peer, CMD_PHYS_PWM_04, _o + 1) || _removed;
  _removed = WHAT_LinkRemove(CMD_PHYS_RGB_05, 1, _peer, CMD_VIRT_RGB_05, 1) || _removed;
  return _removed;
}

// TOC App link meaning
// LIBRARY HOLDS THE TABLE, APP CONTROLS SIZE + MEANING (Gary, Dec 12,
// 2026 evening): this app declares 32 entries of static storage and
// hands pointer+count to the library before WHAT_begin(). The
// library owns EEPROM/header-CRC, SET/GET/REPLY, scan/decode and
// add/remove. This app owns what a match DOES (one callback below),
// which outputs/channels are real (validation callback), and its
// directed commands (explicit registry, default deny). Broadcast
// information is receiver-gated by explicit entries incl. RGB 1.
static WHAT_LinkEntry appLinkTable[APP_LINK_ENTRIES];
static uint8_t _rangeR = 0, _rangeG = 0, _rangeB = 0;
static unsigned long _rangeUntil = 0;
struct App_LinkFlags
{
  bool f_LINK_OUTPUTS_APPLIED = false;
  bool f_LINK_LEGACY_PWM = false;
  bool f_LINK_LEGACY_DIG = false;
};
App_LinkFlags gblAppLinkFlags;
static uint8_t gblDirectedPWM[NUM_OUTPUTS] = {0, 0, 0};
static uint8_t gblDirectedDigMask = 0;
static uint8_t gblDirectedOutputs = 0;
bool App_ValidateLinkEntry(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  (void)_source; (void)_flags;
  // RGB 1 (75/1): RGB-family stream on channel 1 only.
  if ((_endpointCommand == CMD_PHYS_RGB_05) && (_endpointIndex == 1) &&
      WHAT_CMD_IS_FAMILY(_command) && (WHAT_CMD_ABILITY(_command) == ABILITY_RGB))
    return (_channel == 1);
  if ((_endpointCommand == CMD_PHYS_FET_LOW_04) &&
      (_endpointIndex >= 1) && (_endpointIndex <= NUM_OUTPUTS))   // FET_LOW 1..3.
    return ((_command <= ARRIVE_FROM_VACATION_02) ||   // Named commands: seen=100, INVERT=Turn Off.
            (_command == SET_SETTING_VALUE_06) ||   // FB01 defined-setting value stream, channel = setting id (Gary, Dec 29, 2026).
            (WHAT_CMD_IS_FAMILY(_command) && (WHAT_CMD_ABILITY(_command) != ABILITY_RGB))) &&
           ((_command <= ARRIVE_FROM_VACATION_02) || (_command == SET_SETTING_VALUE_06) ||
            (WHAT_CMD_ABILITY(_command) != ABILITY_TMPTR)) && (_channel >= 1) && (_channel <= 254);
  return false;
}
void App_OnLinkMatch(uint8_t _entry, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint16_t _value, uint8_t _flags)
{
  (void)_entry; (void)_source; (void)_channel; (void)_flags;
  if ((_endpointCommand == CMD_PHYS_RGB_05) && (_endpointIndex == 1) &&
      (WHAT_CMD_ABILITY(_command) == ABILITY_RGB))
  {
    _rangeR = ((_value >> 11) & 0x1F) << 3;
    _rangeG = ((_value >> 5) & 0x3F) << 2;
    _rangeB = (_value & 0x1F) << 3;
    _rangeUntil = millis() + 1000;
  }
  else if ((_endpointCommand == CMD_PHYS_FET_LOW_04) &&
           (_endpointIndex >= 1) && (_endpointIndex <= NUM_OUTPUTS))
  {
    // Library already wrote gblLinkIO.outputValue[_endpointIndex - 1]
    // (target state for toggle entries); Loop_LinkApplyOutputs
    // renders it.
    gblAppLinkFlags.f_LINK_OUTPUTS_APPLIED = true;
  }
}
// TOC App directed registry
// Destination-specific app commands, explicitly registered = the
// gate. Unregistered directed messages are dropped by the library.
void Rx_Directed_CMD_PHYS_PWM_04(WHAT_Packet _pkt, uint8_t _index)
{
  uint8_t _channel = _pkt.payload[_index + 2];
  if ((_channel >= 1) && (_channel <= NUM_OUTPUTS))
    gblDirectedPWM[_channel - 1] = _pkt.payload[_index + 3];
  gblAppLinkFlags.f_LINK_LEGACY_PWM = true;
}
void Rx_Directed_CMD_PHYS_DI_04(WHAT_Packet _pkt, uint8_t _index)
{
  uint8_t _channel = _pkt.payload[_index + 2];   // Per-channel (Dec 28, 2026): no bulk mask.
  if ((_channel >= 1) && (_channel <= NUM_OUTPUTS))
  {
    if (_pkt.payload[_index + 3]) gblDirectedOutputs |= (1 << (_channel - 1));
    else gblDirectedOutputs &= ~(1 << (_channel - 1));
    gblDirectedDigMask |= (1 << (_channel - 1));
  }
  gblAppLinkFlags.f_LINK_LEGACY_DIG = true;
}
static const WHAT_AppMessage gblAppDirectedRegistry[2] = {
  {WHAT_MSG_DIRECTED, CMD_PHYS_PWM_04, &Rx_Directed_CMD_PHYS_PWM_04},
  {WHAT_MSG_DIRECTED, CMD_PHYS_DI_04, &Rx_Directed_CMD_PHYS_DI_04},
};
void Setup_LinkTable(void)
{
  WHAT_SetLinkTable(appLinkTable, APP_LINK_ENTRIES);
  WHAT_SetLinkMatchRoutine(&App_OnLinkMatch);
  WHAT_SetLinkValidateRoutine(&App_ValidateLinkEntry);
  WHAT_SetAppRegistry(gblAppDirectedRegistry, 2);
}

// TOC Pin assignments
// ************* Input/Output pin assignments (ESP32-C6 Super Mini) ******
// Header pins, common layout: left TX(16) RX(17) 0 1 2 3 4 5 6 7,
// right 5V GND 3V3 20 19 18 15 14 9 8. ADC1 lives on GPIO0-6.
// Strapping pins to treat gently: GPIO4, 5, 8, 9, 15.
#define o_FET1_PIN 18  // Active High Low side drive FET (bare GPIO on the bench; gate drive via AHCT245 on the KiCad board)
#define o_FET2_PIN 19
#define o_FET3_PIN 20
#define ANALOG1_PIN 0  // Analog input (ADC1)
#define ANALOG2_PIN 1
#define ANALOG3_PIN 2
#define DIGITAL1_PIN 0 // the analog inputs can also be used as digital.
#define DIGITAL2_PIN 1
#define DIGITAL3_PIN 2
#define DIGITALxtra1 6
#define DIGITALxtra2 7
#define DIGITALxtra3 14
#define DIGITALxtra4 15   // (Also the board's user status LED.)
#define TMPTR1_PIN 3  // LM61 (ADC1)
#define b_BUTTON_PIN 9    // Network button = the board's BOOT button, active LOW. Move to a free GPIO (e.g. 14) for an external button.
#define RGB_LED_PIN 8     // Onboard WS2812 RGB LED - the network light, no wiring.
#define LAMP_LEVEL 96     // WS2812 brightness 0-255. Full 255 is blinding on a bench; Gary's call to raise it.
#define WHITE_RED_PERCENT 12   // White balance (Ben's calibration, Nov 26, 2026): red scaled so white reads white, not red.
#define YELLOW_GREEN_PERCENT 40   // Amber balance, recalibrated for the C6 WS2812 (Gary, Dec 12, 2026): the old Nano discrete-LED mix (red 50%, green 100%) read green on these; true amber is red full, green 40%.

uint16_t analog_mV1 = 0xFFFF;   // Millivolts at the input pin
uint16_t analog_mV2 = 0xFFFF;
uint16_t analog_mV3 = 0xFFFF;
bool b_o_FET1 = LOW;   // Externally controlled.
bool b_o_FET2 = LOW;
bool b_o_FET3 = LOW;
uint8_t PWM_OUT_1 = 0;    // Externally controlled, percent 0-100.
uint8_t PWM_OUT_2 = 0;
uint8_t PWM_OUT_3 = 0;

#define PWM_OUTPUTS 1
#define DIGITAL_OUTPUTS 0
bool analog_control = DIGITAL_OUTPUTS; //  Default the output operation to DIGITAL outputs.

#define C_TO_F ((9.0/5.0)+32.0)
int16_t tmprtr_DegC_x10_local_1 = 9999;   // Tenths of a degree
int16_t tmprtr_DegF_x10_local_1 = 9999;

uint16_t gbl_SupplyMillivolts = 3300;  // The C6 runs from a regulated 3.3V rail (see getSupplyMillivolts).
bool gbl_b_belowVthreshold = true;
bool gbl_b_belowVshutdown = false;
#define VOLTAGETHRESHOLD 12.7 // (Carried from the Nano app; the RV battery sense divider is a KiCad-board feature, not wired here.)

// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC Setup
void setup() {
  Serial.begin(115200);   // USB CDC - needs "USB CDC On Boot: Enabled" in the board options.
  Serial.setTxTimeoutMs(0);   // NEVER block on prints (Dec 10, 2026, bench-found): native-USB CDC writes stall the loop when no monitor is reading the port - the node went census-deaf untethered while its transmits kept working. Timeout 0 = drop the print, keep the loop.
  pinMode(o_FET1_PIN, OUTPUT);
  pinMode(o_FET2_PIN, OUTPUT);
  pinMode(o_FET3_PIN, OUTPUT);
  digitalWrite(o_FET1_PIN, LOW);
  digitalWrite(o_FET2_PIN, LOW);
  digitalWrite(o_FET3_PIN, LOW);

  Setup_LEDs(); // LEDs are used in network setup.
  Setup_Button_Light();
  Loop_Network_Button_Light();

  // Identity panel (runtime handover, Dec 10, 2026): factory name plus
  // ability counts in dictionary order - TMPTR, AI, DI, DO, LED, RGB,
  // FET_LOW, FET_HI, TRIAC, PWM, DISP. Named apart from the Nano units'
  // "WHAT Generic IO" so a census shows which node is the C6.
  Setup_Abilities();
  WHAT_SetLinkAppRoutines(&App_OnLinkEstablished, &App_OnLinkRemoved);
  Setup_LinkTable();   // Hand table storage+callbacks to WHAT before WHAT_begin().
  WHAT_begin();
  Serial.println("WHAT_Began");
  Serial.println(F("Virtual button (temporary): a=abandon x=replace-ready (preemie) h=help"));
  // CMD_VIRT_RGB_05 is a seat in this app's registry (App message registry above) - no RegisterWHATMessage in the experiment split.

  Setup_Tmptr();
  Setup_COMM();
  Setup_remoteControl();

#ifdef __WHAT_FULLLINK_h
  gblLinkIO.inputPin[0] = ANALOG1_PIN;
  gblLinkIO.inputPin[1] = ANALOG2_PIN;
  gblLinkIO.inputPin[2] = ANALOG3_PIN;
  gblLinkIO.outputPin[0] = o_FET1_PIN;
  gblLinkIO.outputPin[1] = o_FET2_PIN;
  gblLinkIO.outputPin[2] = o_FET3_PIN;
  WHAT_LINK_begin();
#endif

  Setup_PWMOutputs();  // C6 PORT: LEDC hardware PWM at 400 Hz replaces the Nano's Timer2 interrupt PWM.
}

// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC Loop
void loop() {
  Loop_VirtualButton();   // TEMPORARY serial virtual network button (see below).
  Loop_Network_Button_Light();    // checks the RAW button reserved for networking, and outputs the light state.
  Loop_RangeLight();
  Loop_RangeBeacon();  // RANGE TEST: a heard CMD_VIRT_RGB_05 paints the pixel over the network light.
  Loop_WHAT(); // WHAT base - monitors and communicates
#ifdef __WHAT_FULLLINK_h
  Loop_WHAT_LINK(); // FullLink pairing state machine. Runs after Loop_WHAT so it sees this pass's packets.
  Loop_LinkApplyOutputs(); // Render the dispatch's decision: entry-driven outputs, or legacy direct control.
#endif
#ifdef SIMULATED_INPUTS
  Loop_SimulatedInputs();
#else
  Loop_ReadInputs();
#endif
  Loop_PWMOutputs();   // C6 PORT: render PWM_OUT_x / digital states onto the LEDC channels.
  Loop_SendData();
#ifdef LINK_BENCH_TEST
  Loop_LinkBenchTest();
#endif
}
// *********************************************************************
// ***************  Setup Routines *************************************
// *********************************************************************

// TOC RemoteControl setup
void  Setup_remoteControl(void)
{
  // CMD_PHYS_PWM_04 and CMD_PHYS_DI_04 are registered by the link table in
  // the base (WHAT_LinkTableBegin); this app's handlers below run as
  // the dispatch's legacy/direct path. Same as the Nano example.
  gbl_SupplyMillivolts = getSupplyMillivolts();
}

#ifdef LINK_BENCH_TEST
// TOC Link bench test
void Loop_LinkBenchTest(void)
{
  static bool _st_fired = false;
  static uint32_t _st_aliveSince = 0;
  if (_st_fired) return;
  if (gblMailbox.networkState != WHAT_NET_ALIVE) { _st_aliveSince = 0; return; }
  if (_st_aliveSince == 0) { _st_aliveSince = millis(); return; }
  if (millis() - _st_aliveSince >= 15000)
  {
    _st_fired = true;
    Serial.println(F("BENCH TEST: broadcasting GET link entries (all)"));
    Tx_GET_LINK_ENTRY_04(0xFFFF, 0xFF);
  }
}
#endif

// TOC FET output handlers
void Rx_CMD_PHYS_DI_04_FET (void)
{
  // Direct path, called by Loop_LinkApplyOutputs when a digital packet
  // was DIRECTED at this device; reads the staged mask/states. Same
  // handler as the Nano example, except the pins are rendered by
  // Loop_PWMOutputs (LEDC owns the pins on this build), so this only
  // records state.
  analog_control = DIGITAL_OUTPUTS;
  uint8_t _mask   = gblDirectedDigMask;
  uint8_t _states = gblDirectedOutputs;
  if(_mask & (0b00000001))
  {
    PWM_OUT_1 = (_states & 0b00000001) ? 100 : 0;
    b_o_FET1  = (_states & 0b00000001) ? HIGH : LOW;
  }
  if(_mask & (0b00000010))
  {
    PWM_OUT_2 = (_states & 0b00000010) ? 100 : 0;
    b_o_FET2  = (_states & 0b00000010) ? HIGH : LOW;
  }
  if(_mask & (0b00000100))
  {
    PWM_OUT_3 = (_states & 0b00000100) ? 100 : 0;
    b_o_FET3  = (_states & 0b00000100) ? HIGH : LOW;
  }
}

void Rx_CMD_PHYS_PWM_04_FET (void)
{
  analog_control = PWM_OUTPUTS;
  PWM_OUT_1 = gblDirectedPWM[0];
  PWM_OUT_2 = gblDirectedPWM[1];
  PWM_OUT_3 = gblDirectedPWM[2];
  Serial.print(F("Rx PWM_OUT: ")); Serial.print(PWM_OUT_1); Serial.print(F(", ")); Serial.print(PWM_OUT_2); Serial.print(F(", ")); Serial.println(PWM_OUT_3);
}

// TOC Apply linked outputs
void Loop_LinkApplyOutputs(void)
{
  // Gary's rule (Nov 27, 2026), same as the Nano example: a broadcast
  // the table names drives outputs from the table; a packet directed
  // at this device takes the original direct-control path; a broadcast
  // naming no entry never reaches this function.
  if (gblAppLinkFlags.f_LINK_OUTPUTS_APPLIED)
  {
    gblAppLinkFlags.f_LINK_OUTPUTS_APPLIED = false;
    analog_control = PWM_OUTPUTS;
    PWM_OUT_1 = gblLinkIO.outputValue[0];
    PWM_OUT_2 = gblLinkIO.outputValue[1];
    PWM_OUT_3 = gblLinkIO.outputValue[2];
  }
  else if (gblAppLinkFlags.f_LINK_LEGACY_PWM)
  {
    gblAppLinkFlags.f_LINK_LEGACY_PWM = false;
    Rx_CMD_PHYS_PWM_04_FET();
  }
  else if (gblAppLinkFlags.f_LINK_LEGACY_DIG)
  {
    gblAppLinkFlags.f_LINK_LEGACY_DIG = false;
    Rx_CMD_PHYS_DI_04_FET();
  }
}

// TOC Temperature
void Setup_Tmptr(void)
{
  pinMode(TMPTR1_PIN,INPUT);
}

void Loop_Tmptr(void)
{
  // LM61: Vo = (+10 mV/°C x T °C) + 600 mV. C6 PORT: analogReadMilliVolts
  // gives calibrated pin millivolts directly - no supply-ratio math.
  #define TMPTR_DELAY 10000
  static unsigned long tmptr_delay = millis();
  if(millis() >= tmptr_delay)
  {
    tmptr_delay = millis() + TMPTR_DELAY;
    uint16_t _volts_mV = (uint16_t)analogReadMilliVolts(TMPTR1_PIN);
    #ifdef APP_MONITOR
    Serial.print("Tmptr mV:"); Serial.println(_volts_mV);
    #endif
    tmprtr_DegC_x10_local_1 = (int16_t)_volts_mV - 600;
    int16_t _degC9 = tmprtr_DegC_x10_local_1 * 9;
    tmprtr_DegF_x10_local_1 = (int16_t)((_degC9 + (_degC9 >= 0 ? 2 : -2)) / 5) + 320;
    #ifdef APP_MONITOR
    Serial.print("DegF:"); Serial.print(tmprtr_DegF_x10_local_1 / 10); Serial.print(F(".")); Serial.println(abs(tmprtr_DegF_x10_local_1 % 10));
    #endif
  }
}

// *************
// TOC IO setup
void Setup_Analog_In(void)
{
  pinMode(ANALOG1_PIN,INPUT);
  pinMode(ANALOG2_PIN,INPUT);
  pinMode(ANALOG3_PIN,INPUT);
}

// ***************
void Setup_FET_Out(void)
{
  pinMode(o_FET1_PIN,OUTPUT);
  digitalWrite(o_FET1_PIN,LOW);  // FETs are active HIGH
  pinMode(o_FET2_PIN,OUTPUT);
  digitalWrite(o_FET2_PIN,LOW);
  pinMode(o_FET3_PIN,OUTPUT);
  digitalWrite(o_FET3_PIN,LOW);
}

// ***************
void Setup_LEDs(void)
{
  rgbLedWrite(RGB_LED_PIN, 0, 0, 0);   // Network light off. (Onboard WS2812 - the core's rgbLedWrite drives it, no library needed.)
}
// ***************
void  Setup_Button_Light(void)
{
  pinMode(b_BUTTON_PIN,INPUT_PULLUP);
}
// ***************
void Setup_COMM(void)
{
  // (CMD_PHYS_DI_04 / CMD_PHYS_PWM_04 are registered by the link table in the base.)
}
// *********************************************************************
// ***************  Loop Routines **************************************
// *********************************************************************
// TOC Virtual button
// TEMPORARY VIRTUAL NETWORK BUTTON (Dec 12, 2026, Gary): the C6
// BOOT button works as the network button after boot, but the
// hold-at-power preemie-reset/abandon gesture enters download
// mode, so until real hardware is connected the serial monitor is
// a second button. Single keys, no Enter needed:
//   a = abandon: auto-plays hold-release-press into the library
//       reset ritual (bounded ABANDON retries, wipe, whoami
//       survives, link entries cleared)
//   h = print this help
// The virtual state ORs into gblMailbox.networkButton alongside
// the physical BOOT button. Remove this whole section (and its
// loop call + mailbox OR) when a real button is wired.
bool gblVirtualButtonDown = false;
static uint8_t _st_abandonStep = 0;        // 0 idle; 1 holding; 2 released; 3 re-pressed.
static unsigned long _st_abandonAt = 0;
void VirtualButton_PrintHelp(void)
{
  Serial.println(F("Virtual button (temporary): a=abandon x=replace-ready (preemie) h=help"));
}
void Loop_VirtualButton(void)
{
  // Abandon auto-gesture sequencer: hold 800 ms, release 800 ms,
  // press 800 ms, release - the physical ritual, played by timer.
  if (_st_abandonStep != 0 && millis() >= _st_abandonAt)
  {
    _st_abandonStep++;
    _st_abandonAt = millis() + 800;
    if (_st_abandonStep == 2) gblVirtualButtonDown = false;       // Release.
    else if (_st_abandonStep == 3) gblVirtualButtonDown = true;   // Press again.
    else { gblVirtualButtonDown = false; _st_abandonStep = 0; }   // Done.
  }
  while (Serial.available() > 0)
  {
    char _c = (char)Serial.read();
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
    else if (_c == 'h' || _c == 'H' || _c == '?')
    {
      VirtualButton_PrintHelp();
    }
    // Any other key is ignored silently.
  }
}

// TOC Network button and light
void Loop_Network_Button_Light(void)
{
  static uint8_t _LastNetworkStateColor = WHAT_LIGHT_OFF;
  static uint8_t _LastNetworkStateBrightness = 255;
  gblMailbox.networkButton = (!digitalRead(b_BUTTON_PIN)) || gblVirtualButtonDown;   // Button is active LOW; virtual button ORs in (temporary).

  if((_LastNetworkStateColor != gblMailbox.networkStateColor) || (_LastNetworkStateBrightness != gblMailbox.networkStateBrightness))
  {
    _LastNetworkStateColor = gblMailbox.networkStateColor;
    _LastNetworkStateBrightness = gblMailbox.networkStateBrightness;
    uint8_t _lamp = (uint16_t)LAMP_LEVEL * gblMailbox.networkStateBrightness / 255; // Cooldown breathing dims through mailbox brightness.
    // C6 PORT: the lamp is the onboard WS2812, driven by rgbLedWrite.
    // Same color meanings as the Nano's discrete RGB, but the Amber
    // mix is recalibrated for the WS2812 (see YELLOW_GREEN_PERCENT);
    // LAMP_LEVEL is the overall brightness.
    switch(gblMailbox.networkStateColor)
    {
      case WHAT_LIGHT_OFF:
        rgbLedWrite(RGB_LED_PIN, 0, 0, 0);
        break;
      case WHAT_LIGHT_RED:
        rgbLedWrite(RGB_LED_PIN, _lamp, 0, 0);
        break;
      case WHAT_LIGHT_GREEN:
        rgbLedWrite(RGB_LED_PIN, 0, _lamp, 0);
        break;
      case WHAT_LIGHT_BLUE:
        rgbLedWrite(RGB_LED_PIN, 0, 0, _lamp);
        break;
      case WHAT_LIGHT_WHITE:
        rgbLedWrite(RGB_LED_PIN, (WHITE_RED_PERCENT * _lamp) / 100, _lamp, _lamp);
        break;
      case WHAT_LIGHT_YELLOW:
        rgbLedWrite(RGB_LED_PIN, _lamp, (YELLOW_GREEN_PERCENT * _lamp) / 100, 0);   // Amber: red full, green 40% (Dec 12, 2026 WS2812 recalibration).
        break;
      default:
        Serial.print("Invalid Light State : 0x");Serial.println(gblMailbox.networkStateColor,HEX);
        gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
        break;
    }
  }
}

// TOC Supply voltage
uint16_t getSupplyMillivolts(void) {
    // C6 PORT: the Nano measures its 5V rail against the AVR bandgap.
    // The C6 runs from a regulated 3.3V LDO and its ADC reads calibrated
    // millivolts, so the "supply" the percent math divides by is 3300.
    return 3300;
}

// ***************
// TOC Read inputs
void Loop_ReadInputs(void)
{
  // C6 PORT: analogReadMilliVolts gives pin millivolts directly. On the
  // KiCad board the input divider scales a 12V feed into this range;
  // on the bare Super Mini these are raw pin volts (max 3.3V - NOT 5V
  // tolerant).
  #define ANALOG_DELAY 1000
  static unsigned long analog1_delay = millis();
  static unsigned long analog2_delay = millis() + 100;
  static unsigned long analog3_delay = millis() + 200;

  if(analog1_delay <= millis())
  {
    analog1_delay = millis() + ANALOG_DELAY;
    analog_mV1 = (uint16_t)analogReadMilliVolts(ANALOG1_PIN);
  }
  if(analog2_delay <= millis())
  {
    analog2_delay = millis() + ANALOG_DELAY;
    analog_mV2 = (uint16_t)analogReadMilliVolts(ANALOG2_PIN);
  }
  if(analog3_delay <= millis())
  {
    analog3_delay = millis() + ANALOG_DELAY;
    analog_mV3 = (uint16_t)analogReadMilliVolts(ANALOG3_PIN);
  }
}

// *********************************************************************
// TOC PWM outputs
// C6 PORT: the Nano drives its FETs from a 400 Hz Timer2 interrupt
// (Nov 26, 2026 - loop-timed edges had rogue widths). The C6 has LEDC
// hardware PWM, which owns the edges the same way with no interrupt:
// attach each FET pin at 400 Hz, 8-bit, and write duties when they
// change. PWM mode renders PWM_OUT_x percents; DIGITAL mode renders
// b_o_FETx as steady 0/100 - the FET cannot tell the difference, and
// one renderer owning the pins avoids digitalWrite fighting LEDC.
// *********************************************************************
void Setup_PWMOutputs(void)
{
  ledcAttach(o_FET1_PIN, 400, 8);   // 400 Hz, 8-bit duty (0-255)
  ledcAttach(o_FET2_PIN, 400, 8);
  ledcAttach(o_FET3_PIN, 400, 8);
  ledcWrite(o_FET1_PIN, 0);
  ledcWrite(o_FET2_PIN, 0);
  ledcWrite(o_FET3_PIN, 0);
}

void Loop_PWMOutputs(void)
{
  static uint8_t _last1 = 0xFF, _last2 = 0xFF, _last3 = 0xFF;   // Last rendered percents (0xFF = never rendered).
  uint8_t _p1, _p2, _p3;
  if (analog_control == PWM_OUTPUTS)
  {
    _p1 = PWM_OUT_1; _p2 = PWM_OUT_2; _p3 = PWM_OUT_3;
  }
  else
  {
    _p1 = b_o_FET1 ? 100 : 0;
    _p2 = b_o_FET2 ? 100 : 0;
    _p3 = b_o_FET3 ? 100 : 0;
  }
  if (_p1 != _last1) { _last1 = _p1; ledcWrite(o_FET1_PIN, ((uint16_t)_p1 * 255 + 50) / 100); }
  if (_p2 != _last2) { _last2 = _p2; ledcWrite(o_FET2_PIN, ((uint16_t)_p2 * 255 + 50) / 100); }
  if (_p3 != _last3) { _last3 = _p3; ledcWrite(o_FET3_PIN, ((uint16_t)_p3 * 255 + 50) / 100); }
}

// TOC Monitor button light
void Loop_MonitorButtonLight(void)
{
  // Not called from loop() as shipped - same as the Nano example.
  static bool _lastButtonState = false;
  #define _BUTTON_DELAY 5000
  static unsigned long _button_delay = millis();
  #define _THIS_BUTTON_MASK 0b00000001
  bool _thisButton = gblMailbox.networkButton;
  if(_lastButtonState != _thisButton)
  {
    _button_delay = millis();
    Serial.println("NewButton");
  }
  if(_button_delay <= millis())
  {
    _button_delay = millis()+_BUTTON_DELAY;
    WHAT_TxAddBroadcastByte(CMD_PHYS_DI_04, 1, _thisButton ? 100 : 0);   // DI ch1 per-channel (Dec 28, 2026)   // pre-buffer (Gary, Dec 23, 2026)
  }
  _lastButtonState = _thisButton;
}

// TOC Simulated inputs
void Loop_SimulatedInputs(void)
{
  // Same as the Nano example: steps 0% to 100% in 10% steps, one step
  // every 5 seconds, all three channels together, writing the same
  // analog_mV variables the real reader writes.
  static uint8_t _st_simPercent = 0;
  static unsigned long _st_simTimer = millis();
  uint16_t _sim_mV = (uint16_t)(((uint32_t)getSupplyMillivolts() * _st_simPercent + 50) / 100);
  analog_mV1 = _sim_mV;
  analog_mV2 = _sim_mV;
  analog_mV3 = _sim_mV;
  if(_st_simTimer <= millis())
  {
    _st_simTimer = millis() + 5000;
    _st_simPercent += 10;
    if(_st_simPercent > 100) _st_simPercent = 0;
  }
}

// TOC Send data
void Loop_SendData(void)
{
  // Joined-only gate, send-on-change with slow refresh. Inputs AND
  // outputs in a SINGLE transmit (Gary, Dec 22, 2026): three
  // CMD_PHYS_PWM_04 inputs + three RPLY_PHYS_PWM_04 output-state
  // blocks + three RPLY_PHYS_FET_LOW_04 percent-duty blocks (9
  // total; FET reply is percent duty, steady 0/100 digital), so
  // indicators/tiles verify the output actually moved.
  static unsigned long _transmit_delay = millis();
  static uint8_t _st_sent1 = 0xFF, _st_sent2 = 0xFF, _st_sent3 = 0xFF;
  static uint8_t _st_sentO1 = 0xFF, _st_sentO2 = 0xFF, _st_sentO3 = 0xFF;
  static unsigned long _st_lastSendAt = 0;

  if(_transmit_delay <= millis())
  {
    _transmit_delay = millis() + TRANSMIT_DELAY;
    if(mySourceAddress >= 0xFFFF)
    {
      return;  // Not joined yet - stay silent.
    }
    WHAT_Packet _WHAT_Tx_Packet;
    _WHAT_Tx_Packet.WHAT_DATA_MESSAGE;
    uint16_t _supply_mV = getSupplyMillivolts();
    uint8_t _pwm1 = (uint8_t)constrain(((uint32_t)analog_mV1 * 100 + _supply_mV / 2) / _supply_mV, 0, 100);
    uint8_t _pwm2 = (uint8_t)constrain(((uint32_t)analog_mV2 * 100 + _supply_mV / 2) / _supply_mV, 0, 100);
    uint8_t _pwm3 = (uint8_t)constrain(((uint32_t)analog_mV3 * 100 + _supply_mV / 2) / _supply_mV, 0, 100);
    bool _moved = (abs((int)_pwm1 - (int)_st_sent1) >= SEND_ON_CHANGE_PERCENT) || (abs((int)_pwm2 - (int)_st_sent2) >= SEND_ON_CHANGE_PERCENT) || (abs((int)_pwm3 - (int)_st_sent3) >= SEND_ON_CHANGE_PERCENT)
               || (PWM_OUT_1 != _st_sentO1) || (PWM_OUT_2 != _st_sentO2) || (PWM_OUT_3 != _st_sentO3);
    if (!_moved && ((millis() - _st_lastSendAt) < TRANSMIT_REFRESH)) return;
    _st_sent1 = _pwm1; _st_sent2 = _pwm2; _st_sent3 = _pwm3; _st_lastSendAt = millis();
    _st_sentO1 = PWM_OUT_1; _st_sentO2 = PWM_OUT_2; _st_sentO3 = PWM_OUT_3;
    uint8_t _sent1 = _pwm1, _sent2 = _pwm2, _sent3 = _pwm3;

    // Packet builder (Gary, Dec 23, 2026): inputs + output state in
    // a single transmit where possible; builder checks remaining
    // space, no hand-counted lengths.
    WHAT_TxAddBroadcastByte(CMD_PHYS_PWM_04, 1, _pwm1);
    WHAT_TxAddBroadcastByte(CMD_PHYS_PWM_04, 2, _pwm2);
    WHAT_TxAddBroadcastByte(CMD_PHYS_PWM_04, 3, _pwm3);
    WHAT_TxAddBroadcastByte(RPLY_PHYS_PWM_04, 1, PWM_OUT_1);
    WHAT_TxAddBroadcastByte(RPLY_PHYS_PWM_04, 2, PWM_OUT_2);
    WHAT_TxAddBroadcastByte(RPLY_PHYS_PWM_04, 3, PWM_OUT_3);
    // Physical FET actual (8x reply) carries percent duty, NOT
    // boolean (Gary, Dec 31, 2026: boolean 100 made tiles believe
    // actual=100 at 50% duty, so Analog+ reasserted 100 ~7 s later).
    // Rendered duty: PWM percent in analog mode, steady 0/100 in
    // digital mode - the same values Loop_PWMOutputs drives.
    WHAT_TxAddBroadcastByte(RPLY_PHYS_FET_LOW_04, 1, (analog_control == PWM_OUTPUTS) ? PWM_OUT_1 : (b_o_FET1 ? 100 : 0));
    WHAT_TxAddBroadcastByte(RPLY_PHYS_FET_LOW_04, 2, (analog_control == PWM_OUTPUTS) ? PWM_OUT_2 : (b_o_FET2 ? 100 : 0));
    WHAT_TxAddBroadcastByte(RPLY_PHYS_FET_LOW_04, 3, (analog_control == PWM_OUTPUTS) ? PWM_OUT_3 : (b_o_FET3 ? 100 : 0));

    if (_moved)
    { Serial.print(F("Sent PWM: ")); Serial.print(_sent1); Serial.print(F(", ")); Serial.print(_sent2); Serial.print(F(", ")); Serial.println(_sent3); }
  }
}

// *********************************************************************
// TOC Range light
// RANGE TEST (Gary, Dec 10, 2026): each CMD_VIRT_RGB_05 heard from the
// beacon paints the onboard pixel that color (RGB565 expanded). While
// colors keep changing every 500 ms the unit is in range; frozen or
// back to the network light means out of range. The override holds
// 1 s past the last color heard, then the network light resumes.
void Loop_RangeLight(void)
{
  static uint8_t _lastR = 0, _lastG = 0, _lastB = 0;
  static bool _showing = false;
  // RANGE LINK (Gary, Dec 10, 2026): the color override stands down
  // whenever the network button is held or the network is not in
  // NetAlive, so link/unlink ritual lamps show through.
  if ((millis() < _rangeUntil) && !gblMailbox.networkButton && (gblMailbox.networkState == WHAT_NET_ALIVE))
  {
    if (!_showing || _rangeR != _lastR || _rangeG != _lastG || _rangeB != _lastB)
    {
      rgbLedWrite(RGB_LED_PIN, _rangeR, _rangeG, _rangeB);
      _lastR = _rangeR; _lastG = _rangeG; _lastB = _rangeB;
      _showing = true;
    }
  }
  else if (_showing)
  {
    _showing = false;  // network light repaints on its next change; force by toggling color var
    gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
  }
}

// TOC Range beacon
// RANGE LINK (Gary, Dec 10, 2026; comment corrected Dec 12, 2026):
// broadcast CMD_VIRT_RGB_05 every 500 ms (Gary, Dec 18, 2026: slower light change) - information, never directed -
// so linked units indicate each other both ways. Receivers gate on
// their own explicit RGB entry.
void Loop_RangeBeacon(void)
{
  static unsigned long _st_next = 0;
  static uint8_t _st_color = 0;
  static const uint16_t _colors[4] = {0xF800, 0x07E0, 0x001F, 0xFFFF};
  if (millis() < _st_next) return;
  if (gblMailbox.networkButton || (gblMailbox.networkState != WHAT_NET_ALIVE)) return;  // ritual in progress - stay quiet
  // Address phase offset (Gary, Dec 17, 2026): identical 500 ms timers
  // phase-align units booted together; offset by address so color
  // broadcasts separate inside the period.
  _st_next = ((millis() / 500UL) + 1UL) * 500UL + ((mySourceAddress & 0x0F) * 27UL);
  if (_st_next <= millis()) _st_next += 500UL;

  // INFORMATION, NOT COMMAND (Gary, Dec 10, 2026): a color is
  // broadcast information, never destination-specific. Receivers use
  // it only if RGB 1 explicitly links that sender/color (explicit RGB entry gates paint in App_OnLinkMatch).
  WHAT_Packet _pkt;
  _pkt.pan_id = gblNetwork.panID;
  _pkt.destination = 0xFFFF;
  _pkt.sourceaddress = mySourceAddress;
  uint8_t _i = 0;
  _pkt.payload[_i++] = 6;
  _pkt.payload[_i++] = 5;
  _pkt.payload[_i++] = CMD_VIRT_RGB_05;   // Virtual RGB command A5 (Gary, Dec 28, 2026)
  _pkt.payload[_i++] = 0x01;   // Channel 1 (per-channel, Dec 28, 2026; was mask).
  _pkt.payload[_i++] = lowByte(_colors[_st_color]);   // RGB565 LE per family format.
  _pkt.payload[_i++] = highByte(_colors[_st_color]);
  WHAT_TransmitPacket(_pkt);
  _st_color = (_st_color + 1) & 0x03;
}
