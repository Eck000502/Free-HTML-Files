
#define WHAT_NETWORK_VERSION 27010203   // Jan 2, 2027 (Gary): "No Destination Match" MATCH_MONITOR print commented out, left in place (it printed pan_id, not destination); no other behavior change. Prior Jan 2, 2027 second audit pass: source-named link APIs with legacy wrappers. Prior Jan 2, 2027 (Gary): source/follower vocabulary in comments/narration; behavior/wire/storage unchanged. Prior Jan 1, 2027 (Gary): device traits (never-parent/never-allow) replace scattered _bridgeWindowMode gates, replacement press-to-engage gated, leaves retransmit broadcast (dedupe + address-mixed 0-16 ms delay; search/offer/birth exclusions, directed subtree gate unchanged), library abandon gesture helper. Prior Dec 31, 2026 (Gary bench, bridge COM7 preemie never NetSeen while COM5/COM8 NetAlert after the temp-deadlock fix): members bound to the bridge previous temp alerted the stale temp, the alert gate ignored it, and the engagement only expired after 60 s + 30 s cooldown - a persistent mismatched search (3x, same temp, same replacement flag, WHAT_NEW_CHILD_REQ only) now rebinds the engagement and re-alerts the live temp, and a bridge window no longer re-rolls its temp in the founding tiebreak it never takes part in. Prior same day (bridge COM7 would not join after abandon alone: allow/offer temp E93F != mine 23BA): ordinary preemie now keeps its temp ID across search cycles like replace-ready already did, an alert for a different temp no longer quiets a preemie, and a mismatched search no longer refreshes a member engagement timer - the three together were a deadlock (member bound to dead temp, every new search reset its 60 s timer, preemie re-rolled temp each SEEN_WAIT timeout, press allow echoed the dead temp forever). Prior same day: founding/join PANID/address/parent serial lines restored ungated (CHILD_MONITOR stays off). Prior same day: preemie Searching for Network serial line restored ungated (CHILD_MONITOR stays off). Prior same day: text replies widened 20->24 chars (FA03/FB05), builder allows a single full block without counter reserve. Prior same day: FA/FB identifier renames (FA02 _0E, text _VAR), wire IDs unchanged. Prior same day: comment audit only. Prior Dec 30: FA03 part-2 current text. Prior Dec 29: FA/FB defined settings. Prior Dec 28, 2026 (Gary): '15+' abilities count validation in _LinkEntryValid (see WHAT_Command.h Naming dictionary).
/*
   Allows WHAT communications.
   Easy message reception can be handled through a registration process.
    void RegisterWHATMessage(uint16_t _MessageID,void(*callback)(ZIG_Packet ,uint8_t))
      - Exact match (or global (0xFFFF)) is required for PANID and Destination Address.
      - Messgage length is captured, then _MessageID is compared to list
      - If _MessageID matches, the associated callback is executed.
      - an "Index" value is passed to the callback, allowing more than one MessageID per
        Zigbee packet to be used.
// ***************************
// TableOfContents:
// TOC Globals and definitions
// TOC WHAT_Mix32 and the random pool
// TOC Payload pack and unpack helpers
// TOC Tx packet start helper
// TOC Child slot search helpers
// TOC Monitor print helpers
// TOC Source in a child subtree
// TOC Indicated lost child
// TOC Control the network light
// TOC Manual Restore PREEMIE state
// TOC Complete the PREEMIE reset
// TOC EEPROM initialization
// TOC PREEMIE EEPROM Values
// TOC EEPROM Storage
// TOC EEPROM retrieval
// TOC Identity handlers
// TOC Census duplicate suppression
// TOC Press refusal print
// TOC Set identity panel
// TOC Boot squawk (whoami and abilities at power-on)
// TOC Wireless squawk (member power-up identity broadcast)
// TOC Message type
// TOC Link table
// TOC Link match callback
// TOC Ability family decoders
// TOC FA/FB defined settings
// TOC App message registry
// TOC Monitor tap
// TOC Device traits (never parent / never allow)
// TOC Preemie reset request
// TOC Abandon gesture helper
// TOC SETUP
// TOC  Register WHAT messages for reception
// TOC LOOP
// TOC Evaluate WHAT network state
// TOC PREEMIE operations
// TOC    Request Joining Network
// TOC    Creating a new network
// TOC    Avoiding network conflicts
// TOC    Network identified, waiting to be allowed
// TOC    Accepted to existing network
// TOC Adult operations
// TOC    Child requesting addition to network
// TOC    New child allowed to be added to network
// TOC    This Device attempting to link to another device
// TOC    Another device is attempting to link to this (or another) device
// TOC    Normal Adult operations
// TOC Join cooldown
// TOC Allow-engage offers
// TOC Repeat delay (CSMA)
// TOC Cooldown breathing green
// TOC Attempt binding (member side)
// TOC Proof duplicate suppression
// TOC Recieve raw MRF24J messages
// TOC Retransmit (broadcast repeats from leaves too)
// TOC Rolling counter (16-bit freshness)
// TOC Security key and Adoption Announcement
// TOC Signed clear of a lost child slot
// TOC Indicate the network is alive
// TOC Per-child liveness (PROPOSED, Nov 25, 2026)
// TOC Liveness heartbeat (STEP 1, Nov 24, 2026)
// TOC Lost-child watch (PROPOSED, Nov 25, 2026)
// TOC Parent watch (Silver)

// TOC Individual Recieve messages
// TOC Handle the recieve payload
      //TOC  WHAT_Buffer_RX returns TRUE if there is a new message in the recieve buffer.
// TOC Identify the message type and act accordingly
  // TOC Rx Beacon message
  // TOC Rx Data message
         //TOC THIS is where the recieved message activates the callback function.
  // TOC Rx Acknowledge message
  // TOC Rx MAC message (network creation/modification)

// TOC Individual Transmit messages
// TOC Claim check
// TOC Start claim check
// TOC Offer claim check (the guard)
// TOC Abandon this device's parent
// TOC Abandon received from a child
// TOC Join completion and commit-on-confirm
// TOC Birth announcement
// TOC Birth relay check
// TOC Confirm reject prints and late accept
// TOC Join completion transmit
// TOC Proof: parent challenges a returning child
// TOC Proof: answer a challenge, self-resign on rejection
// TOC Check if the network is alive and give its status to the network status and light.
// TOC Handle Light color based on network status

// TOC Put new message into buffer
// ***************************

  TODO:
    - Amber Alert - Child loses direct contact with parent.
    - Link/unlink one or more devices

  Incomplete verifications:
    - Re-transmit message scheme testing
    - Message sent flag and transmit buffer... Prevent message re-broadcast from interferring with transmissions from this device.
    - verify all addresses can be assigned. (oddity seen around re-assigning address 1 multiple times)
    - Verify child removal (on parent and child side)
    - Verify full depth of payload and abiilty to locate MIDs through full depth of payload.
    Rev 260906
      Changed most operating modes to a state machine (Switch/case)
      Changed light control to OFF/RED/GREEN/BLUE.
      Changed lights to have a function call for color and flashing with delaytimes

    Rev 200224
      revised view:  (copied to message reception area)
      1) If this device does not have any children, no need to forward ANY messages.
          - any recieved message would be from a different parentation line.
          - Later implimentation of "AmberAlert" when child loses parent will allow it to re-address.
          - targeted and global messages should come from parent, though direct messages will still be handled.
          
      2)  If this device DOES have children:
          - if message is destination specific, verify destination is in this devices lineage:
            for example, this address is 0123.  message arrives for DA 0223, do NOT forward. (sibling)
                         this address is 0123.  message arrives for DA 0243, do NOT forward. (cousin)
                         this address is 0123.  message arrives for DA 1243, do NOT forward. (nephew)
                         this address is 0123.  message arrives for DA 1224, do NOT forward. (great-nephew)
                         this address is 0123.  message arrives for DA 1123, ALWAYS forward. (to my child)
                         this address is 0123.  message arrives for DA 0023, CHECK source address.... 
                                                      only forward if source is THIS device's child.(to parent)
                         this address is 0123.  message arrives for DA 1323, CHECK source address.... 
                                                      only forward if source is THIS device's child.(to parent)
              To summarize, only forward destination specific messages if they are from THIS devices child.          
           - if destination is global, ensure message source address includes this child's lineage... 
            for example, this address is 0123.  message arrives from SA 0223, do NOT forward. (sibling)
                         this address is 0123.  message arrives from SA 0243, do NOT forward. (cousin)
                         this address is 0123.  message arrives from SA 1243, do NOT forward. (nephew)
                         this address is 0123.  message arrives from SA 1224, do NOT forward. (great-nephew)
                         this address is 0123.  message arrives from SA 0023, DO forward (from parent, to children)
                         this address is 0123.  message arrives from SA 1323, DO forward (from children, to parent)
              To summarize, only forward global destination messages if they are from THIS devices child, or this device's parent.
          - Combining these,  always forward messages with children's source address, destination address, OR global destination from parent.         
 
    Rev 200223
        EEPROM, auto-addressing (No child removal), Manual re-preemie 
      Sketch uses 10620 bytes (34%) of program storage space. Maximum is 30720 bytes.
      Global variables use 538 bytes (26%) of dynamic memory, leaving 1510 bytes for local variables. Maximum is 2048 bytes.

    Rev 200216
      Measured size.  
        No auto addressing/reporting: 
          Sketch uses 6218 bytes (20%) of program storage space. Maximum is 30720 bytes.
          Global variables use 413 bytes (20%) of dynamic memory, leaving 1635 bytes for local variables. Maximum is 2048 bytes.
        auto addressing only
          Sketch uses 12334 bytes (40%) of program storage space. Maximum is 30720 bytes.
          Global variables use 563 bytes (27%) of dynamic memory, leaving 1485 bytes for local variables. Maximum is 2048 bytes.
        Both Addressing and reporting
          Sketch uses 12556 bytes (60%) of program storage space. Maximum is 30720 bytes.
          Global variables use 565 bytes (27%) of dynamic memory, leaving 1483 bytes for local variables. Maximum is 2048 bytes.

    Rev 200213
      Implimenting EEPROM and preemie recovery.
       - once a device has been connected to a network, it can be restored to its preemie state
       - DURING POWER-UP  **HOLD** the network button.
       - When the Blue Light starts a fast blink, release the network button.
       - the blue light will start blinking slower.
       - Press the network button again momentarily, and preemie mode will be entered.
       - the device will start the slow-blink/join request.

    Rev 200210

    Rev 200209
      Previous revision was too complicated.
      This version takes 34% of program memory and 57% of dynamic memory (on Nano).
      THis version will use message reception flags to try to keep most actions in the 
      "switch"es.
      Also, this uses "MAC Commands" for all the network configuration messages.
        This just requires a different Frame Control setting, which I handle with 3 new macros:
            - WHAT_MAC_MESSAGE    for network creation and modification functions
            - WHAT_DATA_MESSAGE   for normal WHAT related data
            - WHAT_BEACON_MESSAGE for a yet-to-be-implimented Beacon.
      
    Rev 200203
      At power on, preemie sends message: REQUEST_JOIN_NETWORK_03
      Preemie has 2 possible paths:
        1) Preemie sees another REQUEST_JOIN_NETWORK_03 (another preemie), so it creates a network:
                - Send REQUEST_ACK_03 and wait for _5_ seconds.
                - if REPLY_ACKNOWLEDGE_03 recieved, change PANID and try again.
                - if timeout, use proposed PANID and source address 0000.
        2) Preemie sees a NETWORK_ALERT_PREEMIE_03 message:
                - increases BLUE blink rate and waits for NETWORK_ALLOW_PREEMIE_04 (created by a network member's network button activation.
        3) Preemie sees a NETWORK_ALLOW_PREEMIE_04 message (ONLY after seeing a NETWORK_ALERT_PREEMIE_03 message):
                - Along with NETWORK_ALLOW_PREEMIE_04 come PROPOSE_CHILD_NUMBER_07 messages.
                - Preemie keeps the lowest parent/child address offered and joins network after _5_ seconds.
                - sends ACCEPT_PARENT_06 message.
      Adult has a couple of network creation options.
        1) sees REQUEST_JOIN_NETWORK_03
              - sends NETWORK_ALERT_PREEMIE_03 and if it has a valid child slot available sends PROPOSE_CHILD_NUMBER_07
              - changes to WHAT_NEW_CHILD_REQ state.
        2) sees NETWORK_ALERT_PREEMIE_03
              - Monitors its network button.  If pressed, sends NETWORK_ALLOW_PREEMIE_04 and PROPOSE_CHILD_NUMBER_07
        3) sees NETWORK_ALLOW_PREEMIE_04 (with or without seeing REQUEST_JOIN_NETWORK_03)
              - sends PROPOSE_CHILD_NUMBER_07
     Adult in WHAT_NEW_CHILD_REQ state
        1) monitors its own network button,and (if pressed):
            - sends NETWORK_ALLOW_PREEMIE_04
            - Changes to WHAT_NEW_CHILD_OFFER state.
        2) monitors network messages for NETWORK_ALLOW_PREEMIE_04
            - changes to WHAT_NEW_CHILD_OFFER state.
        3) monitors network for CHOOSE_NETWORK_05
            - if chosen network number does not match this PANID, return to WHAT_PRE_NET_ALIVE state 
        
     Adult in WHAT_NEW_CHILD_OFFER
        1) Monitors network for ACCEPT_PARENT_06
           - If the accepted parent source matches this source:
              o Verify recieved child address is valid and available.
              o Add this child - Record latchkey value, and increment the child index.
              o return to WHAT_PRE_NET_ALIVE state
        2) monitors network for CHOOSE_NETWORK_05
            - if chosen network number does not match this PANID, return to WHAT_PRE_NET_ALIVE state 

    Other always monitored network messages:


    Rev 200202
      - preemie repeats REQUEST_JOIN_NETWORK_03 1/second until WHAT_PRE_NETWORK_ALLOW_PREEMIE_04 before recording proposed child addressses.
      - Once WHAT_PRE_NETWORK_ALLOW_PREEMIE_04 is seen, preemie changes to that PANID, and only accepts
      - When
            Rx_PROPOSE_CHILD_NUMBER_07 messages from the allowing PAN


    Rev 200201
 *    *** NOTE  ALL Multibyte MESSAGE IDs (MIDs) that are larger than 0xEF -MUST- be highbyte/Lowbyte order.
      This allows the recieving routine to evalueate the byte and if it sees it is F0 or larger, it will pull the next byte as its low byte.


*/
/*#include <WHAT.h>*/
#include <EEPROM.h>

#include "WHAT.h"
#include "WHAT_FullLink.h"   // (Library conversion, Dec 9, 2026: the base reads gblFullLink and calls WHAT_LinkCheck under #ifdef __WHAT_FULLLINK_h - the same arrangement the concatenated sketch had when the app included this header before the base.)

// (Library conversion, Dec 9, 2026: the radio object is defined by the app -
// see the "Define these in the main program" note in WHAT.h - and is declared
// here so WHAT_begin() can call mrf.init(). The mrf24j_G library stays, as-is.
// Dec 10, 2026: MRF builds only - the ESP32-C6 driver has no mrf object, its
// radio comes up inside Mrf24j_begin() behind the seam.)
#ifdef WHAT_RADIO_MRF24J
extern Mrf24j mrf;
#endif

// (Dec 10, 2026, ESP32-C6 port: the ESP32 EEPROM library emulates EEPROM in
// flash - writes land in a RAM buffer and only persist on commit(), and the
// buffer must be sized with begin() before first use. AVR EEPROM needs
// neither, so both calls compile away there and the Nano build is unchanged.)
#ifdef ARDUINO_ARCH_ESP32
static void WHAT_EEPROM_Commit(void) { EEPROM.commit(); }
#else
static void WHAT_EEPROM_Commit(void) {}
#endif

// (Library conversion, Dec 9, 2026: the base globals. Under sketch
// concatenation they were defined in z_WHAT.h; a library compiles as separate
// translation units, so WHAT.h declares them extern and each is defined
// exactly once, here - initializers carried over verbatim.)
WHAT_Mailbox gblMailbox;
WHAT_Joining gblJoining;
WHAT_Network gblNetwork;
unsigned long gbl_t_NetworkAlive = millis()+(2 * WHAT_HEARTBEAT_INTERVAL_MS);
bool f_gbl_t_NetworkAlive = true;
unsigned long gbl_t_NextHeartbeat = millis()+WHAT_HEARTBEAT_INTERVAL_MS;
unsigned long gbl_t_flash = millis();
WHAT_Queues gblQueues;
WHAT_Registry gblRegistry;
WHAT_LinkIO gblLinkIO;
// EXPERIMENT (Dec 12, 2026): gblLink / gblLinkRxFlags moved to the
// app with the table. What stays here is the seam: the app registry
// the data messages pop out to, and the app reset routine.
// TOC App message registry
static const WHAT_AppMessage *_appRegistry = NULL;
static uint8_t _appRegistryEntries = 0;
static WHAT_AppResetRoutine _appResetRoutine = NULL;
static WHAT_AppForgetRoutine _appForgetRoutine = NULL;
void WHAT_SetAppRegistry(const WHAT_AppMessage *_registry, uint8_t _entries)
{
  _appRegistry = _registry;
  _appRegistryEntries = _entries;
}
void WHAT_SetAppResetRoutine(WHAT_AppResetRoutine _routine)
{
  _appResetRoutine = _routine;
}
void WHAT_SetAppForgetRoutine(WHAT_AppForgetRoutine _routine)
{
  _appForgetRoutine = _routine;
}
// TOC Monitor tap
// Ring + hook for the monitor tap (see WHAT.h). The hook
// runs in RX_WHAT on every received frame, before any PAN or
// destination filtering, and copies the frame verbatim. No policy
// here: the app drains and decides.
WHAT_TapFrame gblTapRing[WHAT_TAP_RING_DEPTH];
uint8_t gblTapWrite = 0;
uint8_t gblTapRead = 0;
static bool _tapEnabled = false;
void WHAT_SetTapEnabled(bool _enabled)
{
  _tapEnabled = _enabled;
}
static void WHAT_TapDump(void)
{
  if (!_tapEnabled) return;
  WHAT_TapFrame *_frame = &gblTapRing[gblTapWrite];
  _frame->panID = gblQueues.rxPacket.pan_id;
  _frame->source = gblQueues.rxPacket.sourceaddress;
  _frame->destination = gblQueues.rxPacket.destination;
  uint8_t _length = gblQueues.rxPacket.payload[0];
  if (_length > NUM_PAYLOAD_BYTES) _length = NUM_PAYLOAD_BYTES;
  _frame->length = _length;
  for (uint8_t _i = 0; _i < _length; _i++)
    _frame->payload[_i] = gblQueues.rxPacket.payload[_i];
  _frame->rssi = gblQueues.rxPacket.rssi;
  _frame->lqi = gblQueues.rxPacket.lqi;
  gblTapWrite++;
  if (gblTapWrite >= WHAT_TAP_RING_DEPTH) gblTapWrite = 0;
}
// TOC Device traits (never parent / never allow)
// Trait gate (see WHAT.h): NEVER_PARENT blocks founding, offering
// (ordinary and replacement) and the founding tiebreak;
// NEVER_ALLOW blocks search engagement/NetAlert, button allow and
// replacement intent. Every state entry that can make this device
// a parent or an allower checks the trait here - there is no
// second copy of the rule to drift.
static uint8_t _deviceTraits = 0;
void WHAT_SetDeviceTraits(uint8_t _traits)
{
  _deviceTraits = _traits;
}
uint8_t WHAT_DeviceTraits(void)
{
  return _deviceTraits;
}
bool WHAT_NeverParent(void)
{
  return (_deviceTraits & WHAT_TRAIT_NEVER_PARENT) != 0;
}
bool WHAT_NeverAllow(void)
{
  return (_deviceTraits & WHAT_TRAIT_NEVER_ALLOW) != 0;
}
void WHAT_SetBridgeWindowMode(bool _enabled)
{
  if (_enabled) _deviceTraits |= WHAT_TRAITS_BRIDGE_WINDOW;
  else _deviceTraits &= (uint8_t)~WHAT_TRAITS_BRIDGE_WINDOW;
}
// TOC Preemie reset request
// Door into the existing reset ritual for apps without a
// hold-at-power button (C6 virtual button, Dec 12, 2026). Only
// arms the ritual: the state machine still requires hold, release,
// press on gblMailbox.networkButton, then runs the abandon
// handshake (bounded retries, wipe, whoami survives).
bool WHAT_RequestPreemieReset(void)
{
  if (mySourceAddress == 0xFFFF) return false;   // Already a preemie.
  gblMailbox.networkState = CHECK_PREEMIE_RESET;
  return true;
}
// TOC Abandon gesture helper
// One sequencer for every app (see WHAT.h): hold 800 ms, release
// 800 ms, press 800 ms, release - the physical ritual, played by
// timer into gblVirtualButtonDown. The button is held BEFORE
// arming: the reset ritual samples the button first.
bool gblVirtualButtonDown = false;
static uint8_t _st_AbandonGestureStep = 0;   // 0 idle; 1 holding; 2 released; 3 re-pressed.
static unsigned long _st_AbandonGestureAt = 0;
bool WHAT_StartAbandonGesture(void)
{
  if (_st_AbandonGestureStep != 0) return false;   // Already playing.
  gblVirtualButtonDown = true;   // Held BEFORE arming.
  if (!WHAT_RequestPreemieReset())
  {
    gblVirtualButtonDown = false;
    return false;   // Already a preemie, nothing to abandon.
  }
  _st_AbandonGestureStep = 1;
  _st_AbandonGestureAt = millis() + 800;
  return true;
}
void WHAT_AbandonGestureCheck(void)
{
  if ((_st_AbandonGestureStep != 0) && (millis() >= _st_AbandonGestureAt))
  {
    _st_AbandonGestureStep++;
    _st_AbandonGestureAt = millis() + 800;
    if (_st_AbandonGestureStep == 2) gblVirtualButtonDown = false;       // Release.
    else if (_st_AbandonGestureStep == 3) gblVirtualButtonDown = true;   // Press again.
    else { gblVirtualButtonDown = false; _st_AbandonGestureStep = 0; }   // Done.
  }
}
// TOC Message type
WHAT_MessageType WHAT_MessageTypeOf(uint16_t _messageID, uint16_t _destination)
{
  // Library polls hardware, buffers, classifies BEFORE table search
  // (Gary, Dec 12, 2026): MAC library acts; BEACON is its subclass;
  // DIRECTED/config is destination-specific, default deny; DATA is
  // broadcast information, follower-gated by explicit link entries.
  if ((_messageID == NETWORK_HEARTBEAT_03) || (_messageID == REQUEST_JOIN_NETWORK_03)) return WHAT_MSG_BEACON;
  if ((_messageID == SET_LINK_ENTRY_0C) || (_messageID == GET_LINK_ENTRY_04) ||
      (_messageID == REPLY_LINK_ENTRY_0C) || (_messageID == GET_IDENTITY_03) ||
      (_messageID == SET_WHOAMI_03)) return WHAT_MSG_DIRECTED;
  // FA/FB defined settings (Gary, Dec 29, 2026): definition asks and
  // FB set/get/reply are directed/config; FB01 BROADCAST is data (the
  // followable source stream), FB01 directed is a set.
  if ((_messageID & 0xFF00) == 0xFA00) return WHAT_MSG_DIRECTED;
  if ((_messageID & 0xFF00) == 0xFB00)
    return ((_messageID == SET_SETTING_VALUE_06) && (_destination == 0xFFFF))
             ? WHAT_MSG_DATA : WHAT_MSG_DIRECTED;
  if ((_messageID & 0xFF00) == 0xF000) return WHAT_MSG_MAC;   // Incl. FORGET purge.
  if (_destination != 0xFFFF) return WHAT_MSG_DIRECTED;
  return WHAT_MSG_DATA;
}
WHAT_MessageType WHAT_MessageTypeOf(uint16_t _messageID)
{
  return WHAT_MessageTypeOf(_messageID, 0xFFFF);
}
// TOC Link table
// LIBRARY HOLDS THE TABLE, APP CONTROLS SIZE (Gary, Dec 12, 2026
// evening). App hands static storage + count via WHAT_SetLinkTable()
// before WHAT_begin(); library owns EEPROM/header-CRC, SET/GET/REPLY,
// scan/decode, add/remove. App owns meaning: one match callback, one
// SET validation callback, explicit directed registry (default deny).
// Information has a source and followers; followers gate on explicit entries.
uint8_t WHAT_TxStart(WHAT_Packet& _pkt, bool _dataFrame, uint16_t _destination, uint16_t _source, uint16_t _mid, uint8_t _totalLength);
void WHAT_MonDec(const __FlashStringHelper* _label, uint32_t _value);
void WHAT_MonDecC(const __FlashStringHelper* _label, uint32_t _value);
static WHAT_LinkEntry* _linkEntries = NULL;
static uint8_t _linkCount = 0;
static bool _linkHandedOver = false;
static bool _linkScanning = false;
static WHAT_LinkMatchRoutine _linkMatchRoutine = NULL;
static WHAT_LinkValidateRoutine _linkValidateRoutine = NULL;
static uint8_t _linkLastAdopted[NUM_OUTPUTS];
static uint8_t _linkTargetState[NUM_OUTPUTS];
struct _LinkDeferred { uint8_t op; uint8_t endpointCommand; uint8_t endpointIndex; uint16_t source; uint16_t command; uint8_t channel; uint8_t flags; };
static _LinkDeferred _linkDeferred[4];
static uint8_t _linkDeferredCount = 0;
static uint16_t _linkDumpTo = 0xFFFF;
static uint8_t _linkDumpNext = 0;
static unsigned long _linkDumpAt = 0;
static bool _linkDumpActive = false;
static bool _linkDumpSingle = false;   // Selector named one entry: reply that entry, then the marker.
static bool _LinkEntryValid(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  // Endpoint-command ruling (Gary, Dec 28, 2026): identity is the pair
  // (endpoint-command, endpoint-index 1-254). Endpoint-command 0 = none;
  // greater than 0xEF is an escape (another command byte follows) that
  // this 1-byte field cannot store yet - invalid here, and Rx_SET logs
  // it rather than truncating it into a wrong identity. A stream-command
  // whose low byte is an escape with no page byte behind it (0x00F0..
  // 0x00FF) is likewise a truncated escape, never a real command; page
  // commands ride as e.g. 0xF261 (61 F2 on the wire). Channel 1-254.
  // The app validator then corrals which endpoint pairs it declares.
  if ((_endpointCommand == 0) || (_endpointCommand > 0xEF) ||
      (_endpointIndex < 1) || (_endpointIndex > 254) ||
      (_source == 0xFFFF) ||   // Command 0 is GOODMORNING_02, a real named command (Dec 28, 2026).
      (((_command & 0xFF) > 0xEF) && ((_command >> 8) == 0)) ||
      (_channel < 1) || (_channel > 254)) return false;
  // '15+' ABILITIES COUNT (Gary, Dec 28, 2026): the endpoint-command's
  // low nibble is the ability; this node's declared count for it
  // corrals the endpoint-index. Count under 15 is exact - an index
  // past it names a follower endpoint this node does not declare, rejected.
  // Count 15 (or a true count past 15, saturated on the wire) is the
  // 15+ sentinel: indexes past 15 are accepted here and the APP
  // validator/match handles or rejects them - the library does not
  // know the true count past 15. DISP count is 4-tile PAGES, so tile
  // indexes run 1..count*4. Only CMD identity pages (7x/Ax) are
  // corralled here; reply-page endpoint-commands stay the app
  // validator's call. The stream CHANNEL is the source node's index,
  // not this node's - its 15+ law lives in the configurator (declared
  // 1-15, entry box 16-254, heard 16+ appear), not here.
  if (((_endpointCommand & 0xF0) == 0x70) || ((_endpointCommand & 0xF0) == 0xA0))
  {
    uint8_t _ability = _endpointCommand & 0x0F;
    if (_ability <= ABILITY_DISP)
    {
      uint8_t _count = gblIdentity.panelCounts[_ability];
      if (_count < WHAT_ABILITY_COUNT_15PLUS)
      {
        uint16_t _limit = (_ability == ABILITY_DISP) ? (uint16_t)_count * 4 : _count;
        if (_endpointIndex > _limit) return false;
      }
    }
  }
  return (!_linkValidateRoutine) || _linkValidateRoutine(_endpointCommand, _endpointIndex, _source, _command, _channel, _flags);
}
static void _LinkBlank(WHAT_LinkEntry& _e) { _e.endpointCommand = 0; _e.endpointIndex = 0; _e.source = 0xFFFF; _e.command = 0; _e.channel = 0; _e.flags = 0; _e.lastValue = 0xFF; }
static uint16_t _LinkCrcByte(uint16_t _crc, uint8_t _b)
{
  _crc ^= (uint16_t)_b << 8;
  for (uint8_t _i = 0; _i < 8; _i++) _crc = (_crc & 0x8000) ? (uint16_t)((_crc << 1) ^ 0x1021) : (uint16_t)(_crc << 1);
  return _crc;
}
// Whole-table CRC16 over header fields (version/stored/capacity/0)
// then stored entry bytes in EEPROM order. Header sits at the
// BEGINNING; entries first + CRC last on store = commit point, so a
// torn write fails CRC at boot instead of loading half a table.
static uint16_t _LinkCrcStored(uint8_t _stored, uint8_t _capacity)
{
  uint16_t _crc = 0xFFFF;
  _crc = _LinkCrcByte(_crc, 4); _crc = _LinkCrcByte(_crc, _stored);   // Header version 4 = 8-byte endpoint-command entries (Dec 28, 2026).
  _crc = _LinkCrcByte(_crc, _capacity); _crc = _LinkCrcByte(_crc, 0);
  uint16_t _loc = APP_LINK_EEPROM_LOCATION + WHAT_LINK_HEADER_BYTES;
  for (uint16_t _i = 0; _i < (uint16_t)_stored * WHAT_LINK_ENTRY_STORED_BYTES; _i++) _crc = _LinkCrcByte(_crc, EEPROM.read(_loc++));
  return _crc;
}
static void __attribute__((noinline)) _LinkStoreEEPROM(void)
{
  if (!_linkHandedOver || (_linkCount == 0)) return;
  uint16_t _loc = APP_LINK_EEPROM_LOCATION + WHAT_LINK_HEADER_BYTES;
  for (uint8_t _i = 0; _i < _linkCount; _i++)
  {
    WHAT_LinkEntry& _e = _linkEntries[_i];
    EEPROM.write(_loc++, _e.endpointCommand); EEPROM.write(_loc++, _e.endpointIndex);
    EEPROM.write(_loc++, _e.source & 0xFF); EEPROM.write(_loc++, _e.source >> 8);
    EEPROM.write(_loc++, _e.command & 0xFF); EEPROM.write(_loc++, _e.command >> 8);
    EEPROM.write(_loc++, _e.channel); EEPROM.write(_loc++, _e.flags);
  }
  uint16_t _crc = _LinkCrcStored(_linkCount, _linkCount);
  _loc = APP_LINK_EEPROM_LOCATION;
  EEPROM.write(_loc++, 'L'); EEPROM.write(_loc++, '4'); EEPROM.write(_loc++, 4);
  EEPROM.write(_loc++, _linkCount); EEPROM.write(_loc++, _linkCount); EEPROM.write(_loc++, 0);
  EEPROM.write(_loc++, _crc & 0xFF); EEPROM.write(_loc++, _crc >> 8);   // CRC last = commit.
  WHAT_EEPROM_Commit();
}
static void _LinkReadEntries(uint16_t _loc, uint8_t _count)
{
  for (uint8_t _i = 0; _i < _count; _i++)
  {
    WHAT_LinkEntry& _e = _linkEntries[_i];
    _e.endpointCommand = EEPROM.read(_loc++); _e.endpointIndex = EEPROM.read(_loc++);
    _e.source = EEPROM.read(_loc++) | (EEPROM.read(_loc++) << 8);
    _e.command = EEPROM.read(_loc++) | (EEPROM.read(_loc++) << 8);
    _e.channel = EEPROM.read(_loc++); _e.flags = EEPROM.read(_loc++);
    _e.lastValue = 0xFF;
  }
}
static uint8_t _LinkUsedCount(void)
{
  uint8_t _used = 0;
  for (uint8_t _i = 0; _i < _linkCount; _i++) if (_linkEntries[_i].source != 0xFFFF) _used++;
  return _used;
}
// Stale rows: invalid vs declared follower endpoints (validation callback), not
// merely unregistered at a boot moment. Cleared + reported; caller persists.
static uint8_t __attribute__((noinline)) _LinkClearStaleRows(void)
{
  uint8_t _cleared = 0;
  for (uint8_t _i = 0; _i < _linkCount; _i++)
  {
    WHAT_LinkEntry& _e = _linkEntries[_i];
    if ((_e.source != 0xFFFF) && !_LinkEntryValid(_e.endpointCommand, _e.endpointIndex, _e.source, _e.command, _e.channel, _e.flags))
    { _LinkBlank(_e); _cleared++; }
  }
  if (_cleared) WHAT_MonDec(F("LinkTbl: cleared stale rows "), _cleared);
  return _cleared;
}
static void __attribute__((noinline)) _LinkLoadEEPROM(void)
{
  for (uint8_t _o = 0; _o < NUM_OUTPUTS; _o++) { _linkLastAdopted[_o] = 0xFF; _linkTargetState[_o] = 0; }
  if (!_linkHandedOver) { Serial.println(F("LinkTbl: NOT handed over - no link actuation")); return; }
  for (uint8_t _i = 0; _i < _linkCount; _i++) _LinkBlank(_linkEntries[_i]);
  if (_linkCount == 0) { Serial.println(F("LinkTbl: empty by app choice (range extender)")); return; }
  bool _persist = false;
  uint16_t _loc = APP_LINK_EEPROM_LOCATION;
  if ((EEPROM.read(_loc) == 'L') && (EEPROM.read(_loc + 1) == '4') && (EEPROM.read(_loc + 2) == 4))
  {
    uint8_t _stored = EEPROM.read(_loc + 3);
    uint8_t _capacity = EEPROM.read(_loc + 4);
    uint16_t _crc = EEPROM.read(_loc + 6) | (EEPROM.read(_loc + 7) << 8);
    if ((_stored > WHAT_LINK_MAX_ENTRIES) || (_crc != _LinkCrcStored(_stored, _capacity)))
    {
      Serial.println(F("LinkTbl: checksum FAIL - loaded blank"));
      _persist = true;
    }
    else
    {
      _LinkReadEntries(_loc + WHAT_LINK_HEADER_BYTES, min(_stored, _linkCount));
      if (_stored != _linkCount)
      {
        WHAT_MonDecC(F("LinkTbl: size changed stored="), _stored);
        WHAT_MonDecC(F(" app="), _linkCount);
        Serial.println((_stored > _linkCount) ? F(" truncated") : F(" grown"));
        _persist = true;
      }
    }
  }
  else if (((EEPROM.read(0x101) == 'L') && (EEPROM.read(0x102) == '3')) ||
           ((EEPROM.read(WHAT_EEPROM_LINK_LEGACY_LOCATION) == 'L') &&
            ((EEPROM.read(WHAT_EEPROM_LINK_LEGACY_LOCATION + 1) == '3') ||
             (EEPROM.read(WHAT_EEPROM_LINK_LEGACY_LOCATION + 1) == '2'))))
  {
    // Old-format table (L2/L3, incl. the 26122802 space-bit entries at
    // the old 0x101 home): CLEARED STALE, not migrated (Gary, Dec 28,
    // 2026 endpoint-command ruling). The old endpoint byte cannot name
    // an endpoint-command without guessing the app's meaning - 0x03 was
    // both primary follower 3 and RGB 1 - so the honest move is blank +
    // configurator re-follow. Identity/whoami/counter/security unmoved.
    Serial.println(F("LinkTbl: old-format table cleared stale (endpoint-command ruling) - re-follow"));
    _persist = true;
  }
  else { Serial.println(F("LinkTbl: no stored table - loaded blank")); _persist = true; }
  if (_LinkClearStaleRows()) _persist = true;
  if (_persist) _LinkStoreEEPROM();
  WHAT_MonDecC(F("LinkTbl: entries="), _linkCount);
  WHAT_MonDec(F(" used="), _LinkUsedCount());
}
static void _LinkResetTable(void)
{
  if (!_linkHandedOver) return;
  for (uint8_t _i = 0; _i < _linkCount; _i++) _LinkBlank(_linkEntries[_i]);
  _LinkStoreEEPROM();
}
void WHAT_SetLinkTable(WHAT_LinkEntry* _entries, uint8_t _count)
{
  _linkEntries = _entries;
  _linkCount = _entries ? min(_count, (uint8_t)WHAT_LINK_MAX_ENTRIES) : 0;
  _linkHandedOver = true;   // Deliberate 0 = range extender, not forgot.
}
void WHAT_SetLinkMatchRoutine(WHAT_LinkMatchRoutine _routine) { _linkMatchRoutine = _routine; }
void WHAT_SetLinkValidateRoutine(WHAT_LinkValidateRoutine _routine) { _linkValidateRoutine = _routine; }
uint8_t WHAT_LinkTableCount(void) { return _linkCount; }
const WHAT_LinkEntry* WHAT_LinkEntryAt(uint8_t _entry) { return (_entry < _linkCount) ? &_linkEntries[_entry] : NULL; }
bool WHAT_LinkHas(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel)
{
  for (uint8_t _i = 0; _i < _linkCount; _i++)
  {
    WHAT_LinkEntry& _e = _linkEntries[_i];
    if ((_e.endpointCommand == _endpointCommand) && (_e.endpointIndex == _endpointIndex) && (_e.source == _source) && (_e.command == _command) && (_e.channel == _channel)) return true;
  }
  return false;
}
uint8_t WHAT_LinkFirstBlankEntry(void)
{
  for (uint8_t _i = 0; _i < _linkCount; _i++) if (_linkEntries[_i].source == 0xFFFF) return _i;
  return 0xFF;
}
bool WHAT_LinkHasBlankEntry(void) { return WHAT_LinkFirstBlankEntry() != 0xFF; }
bool WHAT_LinkFollowsSource(uint16_t _source)
{
  for (uint8_t _i = 0; _i < _linkCount; _i++) if (_linkEntries[_i].source == _source) return true;
  return false;
}
static bool _LinkAddNow(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  if (WHAT_LinkHas(_endpointCommand, _endpointIndex, _source, _command, _channel)) return true;
  uint8_t _i = WHAT_LinkFirstBlankEntry();
  if (_i == 0xFF) return false;
  WHAT_LinkEntry& _e = _linkEntries[_i];
  _e.endpointCommand = _endpointCommand; _e.endpointIndex = _endpointIndex; _e.source = _source; _e.command = _command;
  _e.channel = _channel; _e.flags = _flags; _e.lastValue = 0xFF;
  return true;
}
static bool _LinkRemoveNow(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel)
{
  bool _removed = false;
  for (uint8_t _i = 0; _i < _linkCount; _i++)
  {
    WHAT_LinkEntry& _e = _linkEntries[_i];
    if ((_e.endpointCommand == _endpointCommand) && (_e.endpointIndex == _endpointIndex) && (_e.source == _source) && (_e.command == _command) && (_e.channel == _channel))
    { _LinkBlank(_e); _removed = true; }
  }
  return _removed;
}
static bool _LinkClearSourceNow(uint16_t _source)
{
  bool _removed = false;
  for (uint8_t _i = 0; _i < _linkCount; _i++)
    if (_linkEntries[_i].source == _source) { _LinkBlank(_linkEntries[_i]); _removed = true; }
  return _removed;
}
// Callback reentrancy: mutations during a scan queue until it ends.
static bool _LinkDefer(uint8_t _op, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  if (_linkDeferredCount >= 4) return false;
  _LinkDeferred& _d = _linkDeferred[_linkDeferredCount++];
  _d.op = _op; _d.endpointCommand = _endpointCommand; _d.endpointIndex = _endpointIndex; _d.source = _source; _d.command = _command; _d.channel = _channel; _d.flags = _flags;
  return true;
}
static bool _LinkMutate(uint8_t _op, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  if (_linkScanning) return _LinkDefer(_op, _endpointCommand, _endpointIndex, _source, _command, _channel, _flags);
  bool _ok = (_op == 1) ? _LinkAddNow(_endpointCommand, _endpointIndex, _source, _command, _channel, _flags)
           : (_op == 2) ? _LinkRemoveNow(_endpointCommand, _endpointIndex, _source, _command, _channel)
                        : _LinkClearSourceNow(_source);
  if (_ok) _LinkStoreEEPROM();
  return _ok;
}
bool WHAT_LinkAdd(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{ return _LinkMutate(1, _endpointCommand, _endpointIndex, _source, _command, _channel, _flags); }
bool WHAT_LinkRemove(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel)
{ return _LinkMutate(2, _endpointCommand, _endpointIndex, _source, _command, _channel, 0); }
bool WHAT_LinkClearSource(uint16_t _source)
{ return _LinkMutate(3, 0, 0, _source, 0, 0, 0); }
bool WHAT_LinkFillFromSource(uint16_t _source)
{
  bool _ok = true;
  for (uint8_t _o = 0; _o < NUM_OUTPUTS; _o++)
    _ok = WHAT_LinkAdd(CMD_PHYS_FET_LOW_04, _o + 1, _source, CMD_PHYS_PWM_04, _o + 1, LINK_ENTRY_FLAG_FULLLINK) && _ok;   // Primary bank = CMD_PHYS_FET_LOW_04 index 1..NUM_OUTPUTS (Gary, Dec 28, 2026 endpoint-command ruling).
  return _ok;
}
bool WHAT_LinkPeerLinked(uint16_t _source)   // Legacy name wrapper.
{ return WHAT_LinkFollowsSource(_source); }
bool WHAT_LinkClearPeer(uint16_t _source)   // Legacy name wrapper.
{ return WHAT_LinkClearSource(_source); }
bool WHAT_LinkFillFromPeer(uint16_t _source)   // Legacy name wrapper.
{ return WHAT_LinkFillFromSource(_source); }
// TOC Link match callback
// Scan ENTIRE table, last change wins. Value uint16_t (RGB565 color,
// percent, tmptr 1degC fine). Toggle flag delivers TARGET state.
extern uint16_t _st_AliasOld; extern uint16_t _st_AliasNew; extern uint32_t _st_AliasUntil;
static void __attribute__((noinline)) _LinkDecode(uint16_t _source, uint16_t _command, uint8_t _channel, uint16_t _value, bool _always)
{
  if ((_linkCount == 0) || (gblNetwork.panID == 0xFFFF)) return;   // Preemie: no app traffic.
  if ((_source == _st_AliasOld) && ((int32_t)(millis() - _st_AliasUntil) < 0)) _source = _st_AliasNew;  // Adoption alias-listen.
  _linkScanning = true;
  for (uint8_t _i = 0; _i < _linkCount; _i++)
  {
    WHAT_LinkEntry& _e = _linkEntries[_i];
    if ((_e.command != _command) || (_e.channel != _channel)) continue;   // EXACT command + channel match (Gary, Dec 28, 2026): no family/page wildcard - a 7x physical entry does not match the Ax virtual same-ability command, and 8x/Bx replies are distinct commands. Source below is exact or 0xFFFE-any.
    if ((_e.source != _source) && (_e.source != 0xFFFE)) continue;
    if (!_LinkEntryValid(_e.endpointCommand, _e.endpointIndex, _e.source, _e.command, _e.channel, _e.flags)) continue;
    uint8_t _byteValue = (_value > 100) ? 100 : (uint8_t)_value;
    // Primary bank (Gary, Dec 28, 2026 endpoint-command ruling): a
    // physical OUTPUT family endpoint - DO/LED/FET_LOW/FET_HI/TRIAC/PWM
    // command - at index 1..NUM_OUTPUTS. The library renders those into
    // gblLinkIO.outputValue[index-1] with toggle/target state; which of
    // those families this node actually declares is the app validator's
    // call, so only one family can occupy the bank on a given node.
    // Tiles (CMD_VIRT_DISP_04) and RGB (CMD_PHYS_RGB_05) are never
    // primary: the app match callback renders them.
    bool _primary = (_e.endpointIndex >= 1) && (_e.endpointIndex <= NUM_OUTPUTS) &&
                    ((_e.endpointCommand == CMD_PHYS_DO_04) || (_e.endpointCommand == CMD_PHYS_LED_04) ||
                     (_e.endpointCommand == CMD_PHYS_FET_LOW_04) || (_e.endpointCommand == CMD_PHYS_FET_HI_04) ||
                     (_e.endpointCommand == CMD_PHYS_TRIAC_04) || (_e.endpointCommand == CMD_PHYS_PWM_04)) &&
                    ((_command <= ARRIVE_FROM_VACATION_02) || (_command == SET_SETTING_VALUE_06) ||   // Named seen=100 / FB01 defined-setting value renders primary; INVERT below.
                     (WHAT_CMD_IS_FAMILY(_command) &&
                      (WHAT_CMD_ABILITY(_command) != ABILITY_RGB) &&
                      (WHAT_CMD_ABILITY(_command) != ABILITY_TMPTR) &&
                      (_command != CMD_PHYS_AI_07) && (_command != RPLY_PHYS_AI_07)));
    if (!_always && (_e.lastValue == _byteValue) && (WHAT_CMD_ABILITY(_command) != ABILITY_RGB))
    {
      // FRESHNESS (Gary, Dec 22, 2026): every message matching the
      // link table refreshes the follower's timeout, changed or not.
      // Deliver the standing value to the match routine WITHOUT
      // re-running toggle/followed-state mutation, so followers cannot
      // double-flip and displays can keep their grey timer honest.
      uint16_t _standing = _value;
      if (_primary) _standing = _linkTargetState[_e.endpointIndex - 1];
      else if (_e.flags & LINK_ENTRY_FLAG_INVERT) _standing = 100 - _byteValue;
      if (_linkMatchRoutine) _linkMatchRoutine(_i, _e.endpointCommand, _e.endpointIndex, _source, _command, _channel, _standing, _e.flags);
      continue;
    }
    _e.lastValue = _byteValue;
    uint16_t _deliver = _value;
    if (_primary)
    {
      if (_e.flags & LINK_ENTRY_FLAG_TOGGLE)
      {
        if (_linkLastAdopted[_e.endpointIndex - 1] == _byteValue) continue;
        _linkLastAdopted[_e.endpointIndex - 1] = _byteValue;
        _linkTargetState[_e.endpointIndex - 1] = _linkTargetState[_e.endpointIndex - 1] ? 0 : 100;
        _deliver = _linkTargetState[_e.endpointIndex - 1];
      }
      else
      {
        _linkLastAdopted[_e.endpointIndex - 1] = _byteValue;
        _deliver = (_e.flags & LINK_ENTRY_FLAG_INVERT) ? (100 - _byteValue) : _byteValue;
        _linkTargetState[_e.endpointIndex - 1] = (uint8_t)_deliver;
      }
      gblLinkIO.outputValue[_e.endpointIndex - 1] = (uint8_t)_deliver;
    }
    else if ((_e.flags & LINK_ENTRY_FLAG_INVERT) &&
             ((_command <= ARRIVE_FROM_VACATION_02) || (_command == SET_SETTING_VALUE_06) ||
              (WHAT_CMD_IS_FAMILY(_command) &&
               (WHAT_CMD_ABILITY(_command) != ABILITY_RGB) &&
               (WHAT_CMD_ABILITY(_command) != ABILITY_TMPTR) &&
               (_command != CMD_PHYS_AI_07) && (_command != RPLY_PHYS_AI_07))))
    {
      // Non-primary endpoints (tiles AA/index, Gary Dec 28, 2026):
      // INVERT applies before the callback too - a named Turn Off
      // entry delivers 0, not the seen=100 event value. RGB565,
      // tmptr and centivolts are never inverted.
      _deliver = 100 - _byteValue;
    }
    if (_linkMatchRoutine) _linkMatchRoutine(_i, _e.endpointCommand, _e.endpointIndex, _source, _command, _channel, _deliver, _e.flags);
  }
  _linkScanning = false;
  bool _persist = _LinkClearStaleRows() > 0;
  for (uint8_t _d = 0; _d < _linkDeferredCount; _d++)
  {
    _LinkDeferred& _q = _linkDeferred[_d];
    bool _changed = (_q.op == 1) ? _LinkAddNow(_q.endpointCommand, _q.endpointIndex, _q.source, _q.command, _q.channel, _q.flags)
                  : (_q.op == 2) ? _LinkRemoveNow(_q.endpointCommand, _q.endpointIndex, _q.source, _q.command, _q.channel)
                                 : _LinkClearSourceNow(_q.source);
    _persist = _changed || _persist;
  }
  _linkDeferredCount = 0;
  if (_persist) _LinkStoreEEPROM();
}
// TOC Ability family decoders
// ABILITY FAMILY DECODERS (Gary, Dec 28, 2026): one decoder shape for
// 7x/8x/Ax/Bx. Block [len][cmd][channel][value]. Broadcast information
// only; each follower gates on its link table. Value delivered uint16:
// percent/state, RGB565, tmptr degF (int8 sign-extended via uint16
// cast - apps cast back to int8), physical AI centivolts.
static void Rx_FamilyByte(WHAT_Packet _pkt, uint8_t _index)
{
  if (_pkt.destination != 0xFFFF) return;
  uint8_t _cmd = _pkt.payload[_index + 1];
  uint8_t _channel = _pkt.payload[_index + 2];
  if ((_channel == 0) || (_channel == 255)) return;   // Reserved/none.
  if (WHAT_CMD_ABILITY(_cmd) == ABILITY_RGB)
  {
    _LinkDecode(_pkt.sourceaddress, _cmd, _channel,
                _pkt.payload[_index + 3] | (_pkt.payload[_index + 4] << 8), true);
  }
  else if ((_cmd == CMD_PHYS_AI_07) || (_cmd == RPLY_PHYS_AI_07))
  {
    float _volts; memcpy(&_volts, &_pkt.payload[_index + 3], 4);
    int32_t _cv = (int32_t)(_volts * 100.0f);
    if (_cv < 0) _cv = 0; if (_cv > 65535) _cv = 65535;
    _LinkDecode(_pkt.sourceaddress, _cmd, _channel, (uint16_t)_cv, false);
  }
  else
  {
    _LinkDecode(_pkt.sourceaddress, _cmd, _channel, _pkt.payload[_index + 3], false);
  }
}
static void Rx_NamedCommand(WHAT_Packet _pkt, uint8_t _index)
{
  if (_pkt.destination != 0xFFFF) return;
  uint8_t _mid = _pkt.payload[_index + 1];   // One-byte MID at _index+1 (block length at _index).
  if ((_mid > ARRIVE_FROM_VACATION_02) || !(gblIdentity.namedCommandRespondMask & (1u << _mid))) return;   // No declaration = ignore (Gary, Dec 28, 2026).
  _LinkDecode(_pkt.sourceaddress, _mid, 1, 100, true);   // Event, always acts. Seen = 100; entry INVERT flag makes Turn Off (0) before callback.
}

// TOC FA/FB defined settings
// FA/FB DEFINED SETTINGS (Gary, Dec 29, 2026): see WHAT_Command.h for
// the wire and WHAT.h for the builder. Library owns the table (RAM
// current values), definition replies (paced), set validation, and
// the FB01 broadcast value stream; the app owns meaning + persistence
// through one change routine. Undeclared id = default-deny unknown.
struct _Setting {
  uint8_t id; uint8_t kind; uint8_t choiceCount;
  int16_t minValue; int16_t maxValue; int16_t step; int16_t value;
  const char *name; const char * const *choices; char text[25];
};
static _Setting _settings[WHAT_MAX_SETTINGS];
static uint8_t _settingCount = 0;
static WHAT_SettingRoutine _settingRoutine = NULL;
void WHAT_SetSettingRoutine(WHAT_SettingRoutine _routine) { _settingRoutine = _routine; }
static _Setting *_SettingFind(uint8_t _id)
{
  for (uint8_t _i = 0; _i < _settingCount; _i++)
    if (_settings[_i].id == _id) return &_settings[_i];
  return NULL;
}
static bool _SettingDeclare(uint8_t _id, uint8_t _kind, const char *_name,
                            int16_t _min, int16_t _max, int16_t _step,
                            const char * const *_choices, uint8_t _choiceCount,
                            int16_t _initial, const char *_text)
{
  if ((_id < 1) || (_id > 254) || !_name || (_settingCount >= WHAT_MAX_SETTINGS) ||
      _SettingFind(_id)) return false;
  _Setting &_s = _settings[_settingCount++];
  _s.id = _id; _s.kind = _kind; _s.choiceCount = _choiceCount;
  _s.minValue = _min; _s.maxValue = _max; _s.step = _step;
  _s.value = _initial; _s.name = _name; _s.choices = _choices;
  _s.text[0] = 0;
  if (_text) { strncpy(_s.text, _text, 24); _s.text[24] = 0; }
  return true;
}
bool WHAT_DeclareSettingToggle(uint8_t _id, const char *_name, int16_t _initial)
{ return _SettingDeclare(_id, WHAT_SETTING_KIND_TOGGLE, _name, 0, 1, 1, NULL, 0, _initial ? 1 : 0, NULL); }
bool WHAT_DeclareSettingStep(uint8_t _id, const char *_name, int16_t _min, int16_t _max, int16_t _step, int16_t _initial)
{ return _SettingDeclare(_id, WHAT_SETTING_KIND_STEP, _name, _min, _max, _step, NULL, 0, _initial, NULL); }
bool WHAT_DeclareSettingChoice(uint8_t _id, const char *_name, const char * const *_choices, uint8_t _choiceCount, int16_t _initial)
{ return _SettingDeclare(_id, WHAT_SETTING_KIND_CHOICE, _name, 0, (int16_t)_choiceCount - 1, 1, _choices, _choiceCount, _initial, NULL); }
bool WHAT_DeclareSettingText(uint8_t _id, const char *_name, const char *_initial)
{ return _SettingDeclare(_id, WHAT_SETTING_KIND_TEXT, _name, 0, 0, 0, NULL, 0, WHAT_SETTING_VALUE_NA, _initial); }
int16_t WHAT_SettingValue(uint8_t _id)
{ _Setting *_s = _SettingFind(_id); return _s ? _s->value : (int16_t)WHAT_SETTING_VALUE_NA; }
const char *WHAT_SettingText(uint8_t _id)
{ _Setting *_s = _SettingFind(_id); return (_s && (_s->kind == WHAT_SETTING_KIND_TEXT)) ? _s->text : NULL; }
static void _SettingBroadcast(_Setting &_s)
{
  uint8_t _data[3] = { _s.id, (uint8_t)(_s.value & 0xFF), (uint8_t)((_s.value >> 8) & 0xFF) };
  WHAT_TxAddBroadcast(SET_SETTING_VALUE_06, _data, 3);   // FB01 stream, channel = id.
}
bool WHAT_SetSettingValue(uint8_t _id, int16_t _value, bool _broadcast)
{
  _Setting *_s = _SettingFind(_id);
  if (!_s || (_s->kind == WHAT_SETTING_KIND_TEXT)) return false;
  _s->value = _value;
  if (_broadcast) _SettingBroadcast(*_s);
  return true;
}
static void _SettingReplyValue(uint16_t _to, uint8_t _id, int16_t _value, uint8_t _status)
{
  uint8_t _data[4] = { _id, (uint8_t)(_value & 0xFF), (uint8_t)((_value >> 8) & 0xFF), _status };
  WHAT_TxAddDirected(_to, REPLY_SETTING_VALUE_07, _data, 4);
  WHAT_TxFlush();
}
// Definition reply pacing: one block per LINK_REPLY_SPACING_MS, like
// identity/link replies, so asking never bursts the air.
static struct {
  bool active; uint16_t to; uint8_t onlyId; uint8_t index;
  uint8_t phase;   // 0 header, 1 name chunk0, 2 name chunk1, 3 choices, 4 current text (text kind)
  uint8_t choice; unsigned long nextAt;
} _settingReply = { false, 0xFFFF, 0, 0, 0, 0, 0 };
static void _SettingSendTextPart(uint16_t _to, uint8_t _id, uint8_t _part, const char *_text, uint8_t _offset)
{
  uint8_t _data[27]; _data[0] = _id; _data[1] = _part;
  uint8_t _n = 0;
  if (_text) while ((_n < 24) && _text[_offset + _n]) { _data[2 + _n] = (uint8_t)_text[_offset + _n]; _n++; }
  _data[2 + _n] = 0;
  WHAT_TxAddDirected(_to, REPLY_SETTING_DEF_TEXT_VAR, _data, (uint8_t)(3 + _n));
  WHAT_TxFlush();
}
static void WHAT_SettingReplyCheck(void)
{
  if (!_settingReply.active || ((int32_t)(millis() - _settingReply.nextAt) < 0)) return;
  _settingReply.nextAt = millis() + LINK_REPLY_SPACING_MS;
  while (_settingReply.index < _settingCount)
  {
    _Setting &_s = _settings[_settingReply.index];
    if ((_settingReply.onlyId != 0) && (_s.id != _settingReply.onlyId))
      { _settingReply.index++; continue; }
    if (_settingReply.phase == 0)
    {
      uint8_t _data[11] = { _s.id, _s.kind, _s.choiceCount,
        (uint8_t)(_s.minValue & 0xFF), (uint8_t)((_s.minValue >> 8) & 0xFF),
        (uint8_t)(_s.maxValue & 0xFF), (uint8_t)((_s.maxValue >> 8) & 0xFF),
        (uint8_t)(_s.step & 0xFF), (uint8_t)((_s.step >> 8) & 0xFF),
        (uint8_t)(_s.value & 0xFF), (uint8_t)((_s.value >> 8) & 0xFF) };
      WHAT_TxAddDirected(_settingReply.to, REPLY_SETTING_DEF_0E, _data, 11);
      WHAT_TxFlush();
      _settingReply.phase = 1; return;
    }
    if (_settingReply.phase == 1)
    { _SettingSendTextPart(_settingReply.to, _s.id, 0, _s.name, 0); _settingReply.phase = 2; return; }
    if (_settingReply.phase == 2)
    {
      _settingReply.phase = 3; _settingReply.choice = 0;
      if (_s.name && (strlen(_s.name) > 24))
        { _SettingSendTextPart(_settingReply.to, _s.id, 1, _s.name, 24); return; }
      continue;
    }
    if (_settingReply.phase == 3)
    {
      if (_settingReply.choice < _s.choiceCount)
      {
        uint8_t _c = _settingReply.choice++;
        _SettingSendTextPart(_settingReply.to, _s.id, (uint8_t)(16 + _c),
                             _s.choices ? _s.choices[_c] : "", 0);
        return;
      }
      _settingReply.phase = 4; continue;
    }
    if (_settingReply.phase == 4)
    {
      _settingReply.index++; _settingReply.phase = 0;
      if (_s.kind == WHAT_SETTING_KIND_TEXT)
        { _SettingSendTextPart(_settingReply.to, _s.id, 2, _s.text, 0); return; }
      continue;
    }
  }
  uint8_t _data[2] = { _settingCount, 0xFF };
  WHAT_TxAddDirected(_settingReply.to, REPLY_SETTING_DEFS_END_05, _data, 2);
  WHAT_TxFlush();
  _settingReply.active = false;
}
static void Rx_GET_SETTING_DEFS_04(WHAT_Packet _pkt, uint8_t _index)
{
  if ((_pkt.destination != mySourceAddress) || (gblNetwork.panID == 0xFFFF)) return;
  uint8_t _start = _pkt.payload[_index + 3];
  _settingReply.active = true; _settingReply.to = _pkt.sourceaddress;
  _settingReply.onlyId = (_start == 0xFF) ? 0xFF : _start;   // 0xFF: end/count only (index skips all).
  if (_start == 0xFF) _settingReply.index = _settingCount;
  else _settingReply.index = 0;
  _settingReply.phase = 0; _settingReply.choice = 0;
  _settingReply.nextAt = millis();
}
static void Rx_SET_SETTING_VALUE_06(WHAT_Packet _pkt, uint8_t _index)
{
  uint8_t _id = _pkt.payload[_index + 3];
  int16_t _value = (int16_t)(_pkt.payload[_index + 4] | (_pkt.payload[_index + 5] << 8));
  if (_pkt.destination == 0xFFFF)
  {   // Broadcast FB01 = source stream; followers gate on link tables.
    if ((_id >= 1) && (_id <= 254) &&
        (_value != (int16_t)WHAT_SETTING_VALUE_NA) && (_value != (int16_t)WHAT_SETTING_VALUE_ERROR))
      _LinkDecode(_pkt.sourceaddress, SET_SETTING_VALUE_06, _id, (uint16_t)_value, false);
    return;
  }
  if ((_pkt.destination != mySourceAddress) || (gblNetwork.panID == 0xFFFF)) return;
  _Setting *_s = _SettingFind(_id);
  if (!_s) { _SettingReplyValue(_pkt.sourceaddress, _id, WHAT_SETTING_VALUE_NA, WHAT_SETTING_STATUS_UNKNOWN); return; }
  if ((_value == (int16_t)WHAT_SETTING_VALUE_NA) || (_value == (int16_t)WHAT_SETTING_VALUE_ERROR) ||
      (_s->kind == WHAT_SETTING_KIND_TEXT))
    { _SettingReplyValue(_pkt.sourceaddress, _id, _s->value, WHAT_SETTING_STATUS_ERROR); return; }
  if (_s->kind == WHAT_SETTING_KIND_TOGGLE) _value = _value ? 1 : 0;
  else if (_s->kind == WHAT_SETTING_KIND_CHOICE)
  {
    if ((_value < 0) || (_value >= _s->choiceCount))
      { _SettingReplyValue(_pkt.sourceaddress, _id, _s->value, WHAT_SETTING_STATUS_ERROR); return; }
  }
  else   // step-value: range-checked, snapped to the step grid from min.
  {
    if ((_value < _s->minValue) || (_value > _s->maxValue))
      { _SettingReplyValue(_pkt.sourceaddress, _id, _s->value, WHAT_SETTING_STATUS_ERROR); return; }
    if (_s->step > 1)
      _value = _s->minValue + (int16_t)(((int32_t)_value - _s->minValue + _s->step / 2) / _s->step) * _s->step;
    if (_value > _s->maxValue) _value = _s->maxValue;
  }
  _s->value = _value;
  if (_settingRoutine) _settingRoutine(_id, _value, NULL);
  _SettingReplyValue(_pkt.sourceaddress, _id, _value, WHAT_SETTING_STATUS_OK);
  _SettingBroadcast(*_s);
}
static void Rx_GET_SETTING_VALUE_04(WHAT_Packet _pkt, uint8_t _index)
{
  if ((_pkt.destination != mySourceAddress) || (gblNetwork.panID == 0xFFFF)) return;
  uint8_t _id = _pkt.payload[_index + 3];
  if (_id == 0xFF)
  {
    for (uint8_t _i = 0; _i < _settingCount; _i++)
      _SettingReplyValue(_pkt.sourceaddress, _settings[_i].id, _settings[_i].value, WHAT_SETTING_STATUS_OK);
    return;
  }
  _Setting *_s = _SettingFind(_id);
  if (!_s) _SettingReplyValue(_pkt.sourceaddress, _id, WHAT_SETTING_VALUE_NA, WHAT_SETTING_STATUS_UNKNOWN);
  else _SettingReplyValue(_pkt.sourceaddress, _id, _s->value, WHAT_SETTING_STATUS_OK);
}
static void Rx_SET_SETTING_TEXT_VAR(WHAT_Packet _pkt, uint8_t _index)
{
  if ((_pkt.destination != mySourceAddress) || (gblNetwork.panID == 0xFFFF)) return;
  uint8_t _id = _pkt.payload[_index + 3];
  _Setting *_s = _SettingFind(_id);
  uint8_t _status = WHAT_SETTING_STATUS_OK;
  if (!_s) _status = WHAT_SETTING_STATUS_UNKNOWN;
  else if (_s->kind != WHAT_SETTING_KIND_TEXT) _status = WHAT_SETTING_STATUS_ERROR;
  else
  {
    uint8_t _n = 0;
    uint8_t _blockLen = _pkt.payload[_index];
    while ((_n < 24) && ((_index + 4 + _n) < (_index + _blockLen)) && _pkt.payload[_index + 4 + _n])
      { _s->text[_n] = (char)_pkt.payload[_index + 4 + _n]; _n++; }
    _s->text[_n] = 0;
    if (_settingRoutine) _settingRoutine(_id, WHAT_SETTING_VALUE_NA, _s->text);
  }
  uint8_t _data[27]; _data[0] = _id; _data[1] = _status;
  uint8_t _n = 0;
  if (_s && (_s->kind == WHAT_SETTING_KIND_TEXT))
    while ((_n < 24) && _s->text[_n]) { _data[2 + _n] = (uint8_t)_s->text[_n]; _n++; }
  _data[2 + _n] = 0;
  WHAT_TxAddDirected(_pkt.sourceaddress, REPLY_SETTING_TEXT_VAR, _data, (uint8_t)(3 + _n));
  WHAT_TxFlush();
}

static void Rx_FORGET_ADDRESS_03(WHAT_Packet _pkt, uint8_t _index)
{
  // Abandon purges network-wide. Loss/replacement never sends this.
  uint16_t _forgotten = _pkt.payload[_index + 3] | (_pkt.payload[_index + 4] << 8); // Two-byte MID: data starts _index+3.
  if (_forgotten != mySourceAddress) WHAT_LinkClearSource(_forgotten);
}
static void Rx_SET_LINK_ENTRY_0C(WHAT_Packet _pkt, uint8_t _index)
{
  // Wire (Gary, Dec 28, 2026): block [0C][F2][61] then data at
  // _index+3: entry#, endpoint-command, endpoint-index, source LE,
  // stream-command LE, channel, flags. _index points at the block
  // length byte, so the last data byte is _index+11.
  if ((_pkt.destination != mySourceAddress) || (gblNetwork.panID == 0xFFFF)) return;
  uint8_t _entry = _pkt.payload[_index + 3];
  if (_entry >= _linkCount) return;
  uint8_t _endpointCommand = _pkt.payload[_index + 4];
  uint8_t _endpointIndex = _pkt.payload[_index + 5];
  uint16_t _source = _pkt.payload[_index + 6] | (_pkt.payload[_index + 7] << 8);
  uint16_t _command = _pkt.payload[_index + 8] | (_pkt.payload[_index + 9] << 8);
  uint8_t _channel = _pkt.payload[_index + 10];
  uint8_t _flags = _pkt.payload[_index + 11];
  if (_source == 0xFFFF) { _LinkBlank(_linkEntries[_entry]); _LinkStoreEEPROM(); return; }
  if (_endpointCommand > 0xEF)
  { // Escape law: another command byte follows - this 1-byte field
    // cannot store it yet. Reject whole, log it, never truncate.
    Serial.print(F("LinkTbl: SET entry ")); Serial.print(_entry);
    Serial.print(F(" endpoint-command escape 0x")); Serial.print(_endpointCommand, HEX);
    Serial.println(F(" not storable yet - rejected"));
    return;
  }
  if (((_command & 0xFF) > 0xEF) && ((_command >> 8) == 0))
  {
    Serial.print(F("LinkTbl: SET entry ")); Serial.print(_entry);
    Serial.println(F(" stream-command truncated escape - rejected"));
    return;
  }
  if (!_LinkEntryValid(_endpointCommand, _endpointIndex, _source, _command, _channel, _flags))
  { // Never silent (Gary, Dec 29, 2026 FB01 bench catch): a rejected
    // SET looked like a configurator failure. Name the entry/stream.
    Serial.print(F("LinkTbl: SET entry ")); Serial.print(_entry);
    Serial.print(F(" ep ")); Serial.print(_endpointCommand, HEX);
    Serial.print(F("/")); Serial.print(_endpointIndex);
    Serial.print(F(" src ")); Serial.print(_source, HEX);
    Serial.print(F(" cmd ")); Serial.print(_command, HEX);
    Serial.print(F(" ch ")); Serial.print(_channel);
    Serial.println(F(" rejected by validation"));
    return;
  }
  WHAT_LinkEntry& _e = _linkEntries[_entry];
  _e.endpointCommand = _endpointCommand; _e.endpointIndex = _endpointIndex;
  _e.source = _source; _e.command = _command;
  _e.channel = _channel; _e.flags = _flags; _e.lastValue = 0xFF;
  _LinkStoreEEPROM();
}
static void Tx_REPLY_LINK_ENTRY_0C(uint16_t _destination, uint8_t _entry)
{
  WHAT_Packet _WHAT_Tx_Packet;
  // Total 13 = payload length byte + 12-byte block (suffix _0C).
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, REPLY_LINK_ENTRY_0C, 13);
  _WHAT_Tx_Packet.payload[_index + 0] = (_entry < _linkCount) ? _entry : 0xFF; // End marker is entry FF (Dec 14, 2026 bench catch: sending capacity 32 left page verifying forever).
  if (_entry < _linkCount)
  {
    WHAT_LinkEntry& _e = _linkEntries[_entry];
    _WHAT_Tx_Packet.payload[_index + 1] = _e.endpointCommand;
    _WHAT_Tx_Packet.payload[_index + 2] = _e.endpointIndex;
    _WHAT_Tx_Packet.payload[_index + 3] = _e.source & 0xFF;
    _WHAT_Tx_Packet.payload[_index + 4] = _e.source >> 8;
    _WHAT_Tx_Packet.payload[_index + 5] = _e.command & 0xFF;
    _WHAT_Tx_Packet.payload[_index + 6] = _e.command >> 8;
    _WHAT_Tx_Packet.payload[_index + 7] = _e.channel;
    _WHAT_Tx_Packet.payload[_index + 8] = _e.flags;
  }
  else
  {
    _WHAT_Tx_Packet.payload[_index + 1] = 0xFF;   // endpoint-command: none (escape-shaped, never a real entry)
    _WHAT_Tx_Packet.payload[_index + 2] = 0xFF;   // endpoint-index: reserved
    _WHAT_Tx_Packet.payload[_index + 3] = 0xFF; _WHAT_Tx_Packet.payload[_index + 4] = 0xFF;
    _WHAT_Tx_Packet.payload[_index + 5] = 0; _WHAT_Tx_Packet.payload[_index + 6] = 0;
    // End marker carries the counts (Dec 12, 2026): channel byte =
    // entries in use, flags byte = table capacity. A reader can now
    // KNOW a dump is complete (heard used-count entries + marker)
    // instead of needing two identical dumps to agree, and can repair
    // a short dump by asking for just the missing entry numbers.
    _WHAT_Tx_Packet.payload[_index + 7] = _LinkUsedCount();
    _WHAT_Tx_Packet.payload[_index + 8] = _linkCount;
  }
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}
static void Rx_GET_LINK_ENTRY_04(WHAT_Packet _pkt, uint8_t _index)
{ // Index convention (bench catch Dec 12, 2026): _index points at the
  // block-length byte; a two-byte MID occupies _index+1/+2, so link
  // service data starts at _index+3. The experiment rewrite read data
  // at _index+2 - the MID low byte (0x62) became the selector, replies
  // carried two uninitialized bytes, and readback never completed.
  // Tx side mirrors it: WHAT_TxStart returns 4 (first data byte).
  if (gblNetwork.panID == 0xFFFF) return;
  uint8_t _selector = _pkt.payload[_index + 3];
  if (_pkt.destination == 0xFFFF)
  {
    if ((_selector != 0xFF) || (_LinkUsedCount() == 0)) return;
  }
  else if (_pkt.destination != mySourceAddress) return;
  _linkDumpTo = _pkt.sourceaddress;
  _linkDumpNext = (_selector == 0xFF) ? 0 : _selector;
  _linkDumpSingle = (_selector != 0xFF);   // One entry asked = one entry + marker (repair asks), not selector-to-end.
  _linkDumpAt = millis() + (uint32_t)(mySourceAddress % 16) * LINK_DUMP_JITTER_MS;
  _linkDumpActive = true;
}
static void _LinkDumpCheck(void)
{
  if (!_linkDumpActive || ((long)(millis() - _linkDumpAt) < 0)) return;
  if (!_linkDumpSingle)
    while ((_linkDumpNext < _linkCount) && (_linkEntries[_linkDumpNext].source == 0xFFFF)) _linkDumpNext++;
  Tx_REPLY_LINK_ENTRY_0C(_linkDumpTo, _linkDumpNext);
  if (_linkDumpNext >= _linkCount) { _linkDumpActive = false; return; }
  _linkDumpNext = _linkDumpSingle ? _linkCount : _linkDumpNext + 1;   // Single ask: marker next.
  _linkDumpAt = millis() + LINK_REPLY_SPACING_MS;
}
void Tx_SET_LINK_ENTRY_0C(uint16_t _destination, uint8_t _entry, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags)
{
  WHAT_Packet _WHAT_Tx_Packet;
  // Total 13 = payload length byte + 12-byte block (suffix _0C).
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, SET_LINK_ENTRY_0C, 13);
  _WHAT_Tx_Packet.payload[_index + 0] = _entry;
  _WHAT_Tx_Packet.payload[_index + 1] = _endpointCommand;
  _WHAT_Tx_Packet.payload[_index + 2] = _endpointIndex;
  _WHAT_Tx_Packet.payload[_index + 3] = _source & 0xFF;
  _WHAT_Tx_Packet.payload[_index + 4] = _source >> 8;
  _WHAT_Tx_Packet.payload[_index + 5] = _command & 0xFF;
  _WHAT_Tx_Packet.payload[_index + 6] = _command >> 8;
  _WHAT_Tx_Packet.payload[_index + 7] = _channel;
  _WHAT_Tx_Packet.payload[_index + 8] = _flags;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}
static void Rx_REPLY_LINK_ENTRY_0C(WHAT_Packet _pkt, uint8_t _index)
{
  #ifdef LINK_MONITOR
  Serial.print(F("LinkReply entry ")); Serial.print(_pkt.payload[_index + 3]);
  Serial.print(F(" epCmd ")); Serial.print(_pkt.payload[_index + 4], HEX);
  Serial.print(F(" epIdx ")); Serial.print(_pkt.payload[_index + 5]);
  Serial.print(F(" src ")); Serial.println(_pkt.payload[_index + 6] | (_pkt.payload[_index + 7] << 8), HEX);
  #else
  (void)_pkt; (void)_index;
  #endif
}
void Tx_GET_LINK_ENTRY_04(uint16_t _destination, uint8_t _selector)
{
  WHAT_Packet _WHAT_Tx_Packet;
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, GET_LINK_ENTRY_04, 5);
  _WHAT_Tx_Packet.payload[_index + 0] = _selector;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

WHAT_Identity gblIdentity;

// (Library conversion, Dec 9, 2026: prototypes for this file's own functions.
// The Arduino sketch builder generated these automatically for .ino files; a
// .cpp must declare them itself. Each line below is the definition's own
// signature, verbatim.)
uint32_t WHAT_Mix32(uint32_t _key, uint32_t _a, uint32_t _b);
void WHAT_RandomStir(uint32_t _noise);
uint32_t WHAT_Random32(void);
void WHAT_PayloadPut32(uint8_t *_payload, uint8_t _index, uint32_t _value);
uint32_t WHAT_PayloadGet32(uint8_t *_payload, uint8_t _index);
bool WHAT_SourceInChildSubtree(uint16_t _source, uint16_t _child);
uint8_t WHAT_IndicatedLostChild(void);
void WHAT_begin(void);
void Loop_WHAT(void);
static uint32_t _st_LastButtonPressAt;  // Defined with the signed-clear state below; Loop_WHAT stamps it.
void WHAT_PreBufferDrain(void);
void RX_WHAT (void);
void WHAT_RepeatCheck(void);
void WHAT_RepeatDelayCheck(void);
void WHAT_CounterLoad(void);
void WHAT_SecurityLoad(void);
void WHAT_SecurityHouseKeeping(void);
void WHAT_SecurityOnBirth(uint16_t _child);
bool WHAT_SecurityAllowValid(WHAT_Packet &_pkt, uint8_t _index, uint16_t _temp);
void WHAT_SecurityAppendAllow(WHAT_Packet &_pkt, uint16_t _temp);
void Rx_SECURITY_KEY_GIVE_03(WHAT_Packet _pkt, uint8_t _index);
void Rx_ADOPTION_ANNOUNCE_03(WHAT_Packet _pkt, uint8_t _index);
void Rx_ABANDON_ADDRESS_03(WHAT_Packet _pkt, uint8_t _index);
void Rx_PRIVATE_READDRESS_03(WHAT_Packet _pkt, uint8_t _index);
void WHAT_SecurityEvictChild(uint8_t _slot);
void WHAT_PayloadHandler(void);
void  WHATHouseKeeping(void);
uint8_t RegisterWHATMessage (uint16_t _MessageID, void(*callback)(WHAT_Packet , uint8_t));
void WHAT_TransmitPacket (WHAT_Packet _WHAT_Tx_Packet);
void  WHAT_EEPROM(void);
void WHAT_StoreEEPROM(void);
void _EEPORM_store_children (void);
void Tx_FORGET_ADDRESS_03 (uint16_t _forgotten);
void Rx_GET_IDENTITY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void WHAT_IdentityReplyCheck(void);
void Tx_REPLY_ABILITIES_03 (uint16_t _destination);
void Tx_REPLY_WHOAMI_03 (uint16_t _destination);
void Tx_GET_IDENTITY_03 (uint16_t _destination, uint8_t _selector);
void Rx_REPLY_WHOAMI_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void WHAT_BootSquawk(void);

// (Experiment Dec 12, 2026: WHAT_LinkHas / WHAT_LinkAdd /
// WHAT_LinkRemove moved to the app as App_LinkHas / App_LinkAdd /
// App_LinkRemove, beside the table they write.)
void WHAT_SetNamedCommandSupport(uint16_t _respondMask)
{
  gblIdentity.namedCommandRespondMask = _respondMask;
}

void WHAT_LoadWhoami(void);
void WHAT_StoreWhoami(void);
void Rx_SET_WHOAMI_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Tx_SET_WHOAMI_03 (uint16_t _destination, const char *_name);
void WHAT_Default_EEPROM_Values(void);
void holdingFunction(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void _Control_Net_Light(/*LightColor1*/ uint8_t LC1,/*Light Color 1 time*/ uint16_t _Time1,/*LightColor2 */ uint8_t LC2,/*Light Color 2 time*/ uint16_t _Time2 );
void Rx_REQUEST_JOIN_NETWORK_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_NETWORK_HEARTBEAT_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Tx_REQUEST_ACK_03(void);
void Tx_CLAIM_CHECK(uint16_t _candidate);
void WHAT_StartClaimCheck(uint16_t _candidate, bool _isTrunk, uint8_t _slot);
void Rx_REPLY_ACKNOWLEDGE_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Tx_ABANDON_TO_PARENT(void);
void Rx_REPLY_ABANDON_CONFIRM_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_REQUEST_PROOF_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_REPLY_PROOF_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_REJECT_PROOF_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_Security_Breach_04(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_GET_LOST_CHILDREN_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_GET_CLEAR_CHALLENGE_05(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_REPLY_CLEAR_CHALLENGE_0C(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_CLEAR_LOST_CHILD_0B(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_GET_SECURITY_KEY_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void WHAT_CompletePreemieReset(void);
uint8_t WHAT_TxStart(WHAT_Packet& _pkt, bool _dataFrame, uint16_t _destination, uint16_t _source, uint16_t _mid, uint8_t _totalLength);
uint8_t WHAT_FindChild(uint16_t _address);
uint8_t WHAT_FirstBlankChild(void);
void WHAT_MonHex(const __FlashStringHelper* _label, uint16_t _value);
void WHAT_MonHexC(const __FlashStringHelper* _label, uint16_t _value);
void WHAT_MonDec(const __FlashStringHelper* _label, uint32_t _value);
void WHAT_MonDecC(const __FlashStringHelper* _label, uint32_t _value);
void WHAT_MonState(void);
void WHAT_StateCheck(void);
uint8_t  isChildAvailable(void);
void Rx_NETWORK_ALERT_PREEMIE_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_NETWORK_ALLOW_PREEMIE_04(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_PROPOSE_CHILD_NUMBER_05(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_ACCEPT_PARENT_06(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Tx_JOIN_COMPLETE_03(uint16_t _destination, uint16_t _source, uint16_t _child, uint32_t _proof);
void Rx_NETWORK_JOIN_COMPLETE_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void WHAT_BirthRelayCheck(void);
void Tx_PROPOSE_CHILD_NUMBER_05 (void);
void Rx_ABANDON_CHILD_05 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_REQUEST_ACK_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);   // Signature matched to the registry callback type Dec 10, 2026 (was void(void) - ESP32 gcc rejects the mismatch AVR gcc only warned about). The handler ignores both parameters, as it always has.
void Tx_REPLY_ACKNOWLEDGE_03 (void);
void Setup_WHAT_Show_Connection(void);

// *********************************************************************
// *********************************************************************
// *********************************************************************

// TOC Globals and definitions

// These are variables that can be (carefully) re-used within this program
// This is done to reduce the amount of dynamic memory used.
// Group: WHAT_Scratch (instance gblScratch) - reusable temporaries, shared to save dynamic memory.
// RULE: a scratch value must never be expected to survive a call to another function that uses scratch.
struct WHAT_Scratch
{
  unsigned long timer1 = millis();
  unsigned long timer2 = millis();
  uint8_t u8_1  = 0xFF;
  uint16_t u16_1  = 0xFFFF;
  uint16_t u16_2  = 0xFFFF;
  uint16_t u16_3  = 0xFFFF;
  uint16_t u16_4  = 0xFFFF;
  uint32_t u32_1  = 0xFFFFFFFF;  // STEP 1 (Nov 24, 2026): 32-bit hand-offs (an accepted child's latchkey / confirm nonce) for the Birth Announcement.
  uint32_t u32_2  = 0xFFFFFFFF;
};
WHAT_Scratch gblScratch;

// *************************************************************************
// STEP 1 (Nov 24, 2026) - Security primitives. One keyed mix is the ONLY
// cryptographic machinery in WHAT (see WHAT_Security_Architecture_2026-11-24.md):
// every proof in the join / abandon / (later) return and re-key flows is
// WHAT_Mix32(latchkey, context, context) - the latchkey itself is transmitted
// exactly once, inside the button-gated join, and never again.
// TOC WHAT_Mix32 and the random pool
uint32_t WHAT_Mix32(uint32_t _key, uint32_t _a, uint32_t _b)
{
  uint32_t _z = _a ^ _key;
  _z += _b + 0x9E3779B9UL;
  _z = (_z ^ (_z >> 16)) * 0x21F0AAADUL;
  _z = (_z ^ (_z >> 15)) * 0x735A2D97UL;
  _z = (_z ^ (_z >> 15)) + _key;
  return _z;
}

// Randomness pool. There is no hardware RNG on a Nano, so the pool is stirred
// with whatever noise the device lives in: micros() jitter at human- and
// radio-triggered moments, the RSSI/LQI of every packet heard (RX_WHAT stirs
// it), and an analog reading. History-dependent, so a value is never a
// function of uptime alone the way the old (uint16_t)millis() latchkey was.
static uint32_t _st_RandomPool = 0x2545F491UL;
void WHAT_RandomStir(uint32_t _noise)
{
  _st_RandomPool = WHAT_Mix32(_st_RandomPool, _noise, (uint32_t)micros());
}
uint32_t WHAT_Random32(void)
{
  _st_RandomPool = WHAT_Mix32(_st_RandomPool, (uint32_t)micros(), (uint32_t)analogRead(0));
  return _st_RandomPool;
}

// 32-bit payload field helpers (big-endian, matching the highByte-first style
// of the existing 16-bit fields). _index is the ABSOLUTE payload index of the
// field's first byte. In transmit builds that is the running _index counter;
// in receive callbacks (whose _index points at the MID-length byte) the first
// data field of a message is at _index + 3.
// TOC Payload pack and unpack helpers
void WHAT_PayloadPut32(uint8_t *_payload, uint8_t _index, uint32_t _value)
{
  _payload[_index]     = (uint8_t)((_value >> 24) & 0xFF);
  _payload[_index + 1] = (uint8_t)((_value >> 16) & 0xFF);
  _payload[_index + 2] = (uint8_t)((_value >> 8) & 0xFF);
  _payload[_index + 3] = (uint8_t)(_value & 0xFF);
}
uint32_t WHAT_PayloadGet32(uint8_t *_payload, uint8_t _index)
{
  return ((uint32_t)_payload[_index] << 24) | ((uint32_t)_payload[_index + 1] << 16) | ((uint32_t)_payload[_index + 2] << 8) | (uint32_t)_payload[_index + 3];
}

// PROPOSED (Nov 25, 2026): is _source inside _child's subtree, under the
// proposed trunk reading? Three cases: the child itself; a TRUNK child (path
// 000), whose subtree is its whole trunk; and a fill child, found by walking
// the source's digit-parents up (zero the deepest nonzero path digit, at most
// three steps). The walk stops at a trunk root - a seam parent is not
// derivable from digits (the table is the truth at a seam), so traffic from
// across a seam only credits the seam child itself, never the grandparent.
// That is enough for liveness: every device heartbeats when quiet, so each
// direct child's own transmissions keep its slot fresh on their own.
// TOC Source in a child subtree
bool WHAT_SourceInChildSubtree(uint16_t _source, uint16_t _child)
{
  if (_source == _child) return true;
  if ((_child & 0x0FFF) == 0)
  { // _child is a trunk root: every address in its trunk is below it.
    return ((_source & 0xF000) == (_child & 0xF000));
  }
  uint16_t _ancestor = _source;
  for (uint8_t _step = 0; _step < 3; _step++)
  {
    if ((_ancestor & 0x0FFF) == 0) break;  // Reached a trunk root: its parent is a seam, not derivable.
    if (_ancestor & 0x000F)      _ancestor &= 0xFFF0;  // Zero the ones path digit.
    else if (_ancestor & 0x00F0) _ancestor &= 0xFF0F;  // Zero the tens path digit.
    else                         _ancestor &= 0xF0FF;  // Zero the hundreds path digit.
    if (_ancestor == _child) return true;
  }
  return false;
}

// PROPOSED (Nov 25, 2026): the slot of the child the lost indication names -
// worst first: a lost TRUNK child outranks any fill child (a whole subtree is
// stranded behind it), then the longest-lost. 0xFF when no child is lost.
// The replacement offer acts on exactly this slot, and it is recomputed at
// the moment of the offer, so a child heard again in the meantime is never
// replaced by mistake.
// TOC Indicated lost child
uint8_t WHAT_IndicatedLostChild(void)
{
  uint8_t _worst = 0xFF;
  uint32_t _worstHeard = 0xFFFFFFFF;
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress == 0xFFFF) continue;
    // RETURN PROOF (Nov 29, 2026): a returned-but-unproven child still counts as lost - freshness alone no longer clears it; only a verified REPLY_PROOF_03 does (see the challenge engine in WHATHouseKeeping).
    if (!gblNetwork.childUnproven[_i] && (uint32_t)(millis() - gblNetwork.childLastHeard[_i]) <= (uint32_t)WHAT_CHILD_LOST_MS) continue;  // Heard recently enough - not lost.
    if ((gblNetwork.children[_i].ChildAddress & 0x0FFF) == 0) return _i;  // A lost trunk child outranks all fill children.
    if (gblNetwork.childLastHeard[_i] < _worstHeard)
    {
      _worstHeard = gblNetwork.childLastHeard[_i];
      _worst = _i;
    }
  }
  return _worst;
}

// (gblRegistry.reusableSlot moved into gblRegistry.reusableSlot, in z_WHAT.h - Nov 2026 rename pass.)
//uint8_t gblRegistry.reusableSlot = 0xFF; //This is registered once, then the callback can be changed
//When connecting to the network, several messages are only valid
//uint8_t gblLink.reusableSlot = 0xFF; //at certian times, so this can be changed to avoid each of them taking
//an entry in the recieved message table.  All of the 1-time, 1-at-a-time use messages
//can be assigned to this same message table entry.

// Group: WHAT_RxFlags (instance gblRxFlags) - "a message arrived" flags.
// Member names are the command names from z_WHAT_Command.h (the f_Rx_ prefix is dropped:
// the group name already says these are receive flags - Gary, Nov 2026).
struct WHAT_RxFlags
{
  bool f_REQUEST_JOIN_NETWORK_03 = false;   // Preemie asking to join network
  bool f_NETWORK_ALERT_PREEMIE_03 = false;  // Notice from another device that a preemie is trying to join
  bool f_NETWORK_ALLOW_PREEMIE_04 = false;  // Notice to this preemie that it may accept its parent.
  bool f_PROPOSE_CHILD_NUMBER_05 = false;   // Preemie asking the network for a child number
  bool f_ACCEPT_PARENT_06 = false;
  bool f_NETWORK_JOIN_COMPLETE_03 = false;  // Preeemie accepted a proposed parent 
  bool f_NETWORK_JOIN_ABORT_03 = false;     // User abort of the acceptance process.
  bool f_REQUEST_ACK_03 = false;            // Send out a request for any existing network with my proposed PANID to respond.
  bool f_REPLY_ACKNOWLEDGE_03 = false;      // While a new network is forming, requests existing network to claim its PANID
  bool f_REPLY_ABANDON_CONFIRM_03 = false;  // PROPOSED (Nov 25, 2026): my parent blanked AND saved my child record - my reset to preemie may proceed.
};
WHAT_RxFlags gblRxFlags;

// TOC SETUP
bool WHAT_RequestReplaceReady(void)
{
  // Replacement intent door for platforms where hold-button-at-power
  // cannot run (ESP32-C6: BOOT at power is download mode). Only a
  // preemie may declare it; a member must abandon first. The search
  // then carries replaceIntent and only flagged replacement offers
  // are collected, exactly as the physical gesture. A never-allow
  // device (bridge window) never declares replacement intent
  // (Gary, Dec 31, 2026: bridge is never a replacement).
  if (WHAT_NeverAllow()) return false;
  if (mySourceAddress < 0xFFFF) return false;
  gblJoining.replaceIntent = true;
  return true;
}
void WHAT_begin(void)
//void WHAT_begin(bool & gblMailbox.networkButton, WHAT_State & gblMailbox.networkState, WHAT_LedColor & gblMailbox.networkStateColor)
{
  // ****************   Setup for WHAT   ***************************/
  // Register common ZigBee recieved messages
  //void RegisterZIGMessage (uint16_t _MessageID,void(*callback)()); // Messages must match this PANID and destination address or be global.

  //WHAT_Tx_Packet.header_length = 9;
  //WHAT_Tx_Packet.frame_length = WHAT_Tx_Packet.header_length + 1; //FrameControl,Seq#,PANID,Dest,Source
  //WHAT_Tx_Packet.frame_control = 0b100010001000001    ;  // Default:DataFrame,NoSecurity,NoPendingData,NoAck,Intra-PAN,16BitDest, 16BitSource.
  //            //   Bits:  15-14   13-12  11-10  9-7    6      5    4        3      2-0
  //            //        SourceMode RES DestMode RES IntraPAN Ack pending Security FrameType        Res
  //WHAT_Tx_Packet.sequence_number = 0;
  //WHAT_Tx_Packet.pan_id = gblNetwork.panID;
  //WHAT_Tx_Packet.destination = 0xFFFF;
  //WHAT_Tx_Packet.sourceaddress = mySourceAddress;

  // setup the network button and lights.
  //pinMode(NETWORK_LIGHT,OUTPUT);
  //digitalWrite(NETWORK_LIGHT,LOW); // Lights are active HIGH
  //pinMode(NETWORK_BUTTON,INPUT_PULLUP);
  //Setup_Button_Light(); // This is IF the button/light is installed.
  //gblMailbox.networkState = gblMailbox.networkState;   // Main application is responsible for monitoring the network button and light (in case of LCD displays, etc...)
  //gblMailbox.networkButton = gblMailbox.networkButton; // Main application is responsible for monitoring the network button and light (in case of LCD displays, etc...)
  //gblMailbox.networkStateColor = gblMailbox.networkStateColor;
  //_Loop_WHAT_NetworkButton_Light = Loop_WHAT_NetworkButton_Light; // Function pointer for lamp updates.
  //pinMode(b_RED_RGB_PIN,OUTPUT);        // Main application is responsible for additional lights, if desired.
  //pinMode(b_GREEN_RGB_PIN,OUTPUT);
  //pinMode(b_BLUE_RGB_PIN,OUTPUT);
  //digitalWrite(b_RED_RGB_PIN,HIGH);  // Lights are active LOW
  //digitalWrite(b_GREEN_RGB_PIN,HIGH);
  //digitalWrite(b_BLUE_RGB_PIN,HIGH);
  #ifdef ARDUINO_ARCH_ESP32
  EEPROM.begin(1024);   // ESP32 EEPROM emulation must be sized before first use (grew 512 -> 1024 Dec 28, 2026: the 8-byte endpoint-command link table lives at 0x200..0x308; identity/whoami/counter/security blocks below 0x200 unmoved). AVR needs no begin.
  #endif
  WHAT_EEPROM();  // restore any WHAT parameters from EEPROM (Source address/PANID, etc...)
  WHAT_SecurityLoad();
  WHAT_CounterLoad();  // ROLLING COUNTER: reserve this boot's counter epoch before any transmit.

  gblMailbox.networkState = WHAT_STARTUP;
  #ifdef CHILD_VERBOSE
  WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).

  WHAT_MonHexC(F("PAN "), gblNetwork.panID); WHAT_MonHexC(F(" me "), mySourceAddress); WHAT_MonHexC(F(" parent "), gblNetwork.parentAddress); WHAT_MonHexC(F(" key "), myLatchKeyNumber); WHAT_MonHex(F(" state "), gblMailbox.networkState);
    // (Experiment Dec 12, 2026: the entry census moved with the table to the app.)
  Serial.println();
  #endif
  #ifdef WHAT_RADIO_MRF24J
  mrf.init();   // MRF builds only (Dec 10, 2026): the C6 radio needs no library object - Mrf24j_begin() below brings it up behind the seam.
  #endif
  Mrf24j_begin (gblNetwork.panID, mySourceAddress);
  // ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
// TOC  Register WHAT messages for reception
  #ifdef CHILD_MONITOR
  Serial.println(F("WHAT Auto-addressing enabled"));
  #endif
  // Registration table (flash): one loop instead of 86 call sites.
  // The reusable slot is the 0xFFFF holding entry, found BY ID below -
  // never by position. Dec 26, 2026 bench catch: it was hardcoded
  // index 11, and inserting GET_LOST/GET_CLEAR handlers shifted
  // GET_CLEAR_CHALLENGE_05 into index 11, so the join state machine
  // overwrote its registration and signed clear silently never
  // dispatched on the parent (F264 worked, F26A vanished).
  {
    struct _Reg { uint16_t id; void (*fn)(WHAT_Packet, uint8_t); };
    static const _Reg _regs[] PROGMEM = {
      {REQUEST_JOIN_NETWORK_03, &Rx_REQUEST_JOIN_NETWORK_03},
      {NETWORK_ALERT_PREEMIE_03, &Rx_NETWORK_ALERT_PREEMIE_03},
      {PROPOSE_CHILD_NUMBER_05, &Rx_PROPOSE_CHILD_NUMBER_05},
      {NETWORK_JOIN_COMPLETE_03, &Rx_NETWORK_JOIN_COMPLETE_03},
      {ABANDON_CHILD_05, &Rx_ABANDON_CHILD_05},
      {REPLY_ABANDON_CONFIRM_03, &Rx_REPLY_ABANDON_CONFIRM_03},
      {REQUEST_PROOF_03, &Rx_REQUEST_PROOF_03},
      {REPLY_PROOF_03, &Rx_REPLY_PROOF_03},
      {REJECT_PROOF_03, &Rx_REJECT_PROOF_03},
      {Security_Breach_04, &Rx_Security_Breach_04},
      {GET_LOST_CHILDREN_03, &Rx_GET_LOST_CHILDREN_03},
      {GET_CLEAR_CHALLENGE_05, &Rx_GET_CLEAR_CHALLENGE_05},
      {REPLY_CLEAR_CHALLENGE_0C, &Rx_REPLY_CLEAR_CHALLENGE_0C},
      {CLEAR_LOST_CHILD_0B, &Rx_CLEAR_LOST_CHILD_0B},
      {GET_SECURITY_KEY_03, &Rx_GET_SECURITY_KEY_03},
      {NETWORK_HEARTBEAT_03, &Rx_NETWORK_HEARTBEAT_03},
      {NETWORK_ALLOW_PREEMIE_04, &Rx_NETWORK_ALLOW_PREEMIE_04},
      {0xFFFF, &holdingFunction},
      {CMD_PHYS_TMPTR_04, &Rx_FamilyByte},
      {CMD_PHYS_AI_07, &Rx_FamilyByte},
      {CMD_PHYS_DI_04, &Rx_FamilyByte},
      {CMD_PHYS_DO_04, &Rx_FamilyByte},
      {CMD_PHYS_LED_04, &Rx_FamilyByte},
      {CMD_PHYS_RGB_05, &Rx_FamilyByte},
      {CMD_PHYS_FET_LOW_04, &Rx_FamilyByte},
      {CMD_PHYS_FET_HI_04, &Rx_FamilyByte},
      {CMD_PHYS_TRIAC_04, &Rx_FamilyByte},
      {CMD_PHYS_PWM_04, &Rx_FamilyByte},
      {CMD_PHYS_DISP_04, &Rx_FamilyByte},
      {RPLY_PHYS_TMPTR_04, &Rx_FamilyByte},
      {RPLY_PHYS_AI_07, &Rx_FamilyByte},
      {RPLY_PHYS_DI_04, &Rx_FamilyByte},
      {RPLY_PHYS_DO_04, &Rx_FamilyByte},
      {RPLY_PHYS_LED_04, &Rx_FamilyByte},
      {RPLY_PHYS_RGB_05, &Rx_FamilyByte},
      {RPLY_PHYS_FET_LOW_04, &Rx_FamilyByte},
      {RPLY_PHYS_FET_HI_04, &Rx_FamilyByte},
      {RPLY_PHYS_TRIAC_04, &Rx_FamilyByte},
      {RPLY_PHYS_PWM_04, &Rx_FamilyByte},
      {RPLY_PHYS_DISP_04, &Rx_FamilyByte},
      {CMD_VIRT_TMPTR_04, &Rx_FamilyByte},
      {CMD_VIRT_AI_04, &Rx_FamilyByte},
      {CMD_VIRT_DI_04, &Rx_FamilyByte},
      {CMD_VIRT_DO_04, &Rx_FamilyByte},
      {CMD_VIRT_LED_04, &Rx_FamilyByte},
      {CMD_VIRT_RGB_05, &Rx_FamilyByte},
      {CMD_VIRT_FET_LOW_04, &Rx_FamilyByte},
      {CMD_VIRT_FET_HI_04, &Rx_FamilyByte},
      {CMD_VIRT_TRIAC_04, &Rx_FamilyByte},
      {CMD_VIRT_PWM_04, &Rx_FamilyByte},
      {CMD_VIRT_DISP_04, &Rx_FamilyByte},
      {RPLY_VIRT_TMPTR_04, &Rx_FamilyByte},
      {RPLY_VIRT_AI_04, &Rx_FamilyByte},
      {RPLY_VIRT_DI_04, &Rx_FamilyByte},
      {RPLY_VIRT_DO_04, &Rx_FamilyByte},
      {RPLY_VIRT_LED_04, &Rx_FamilyByte},
      {RPLY_VIRT_RGB_05, &Rx_FamilyByte},
      {RPLY_VIRT_FET_LOW_04, &Rx_FamilyByte},
      {RPLY_VIRT_FET_HI_04, &Rx_FamilyByte},
      {RPLY_VIRT_TRIAC_04, &Rx_FamilyByte},
      {RPLY_VIRT_PWM_04, &Rx_FamilyByte},
      {RPLY_VIRT_DISP_04, &Rx_FamilyByte},
      {GOODMORNING_02, &Rx_NamedCommand},
      {GOODNIGHT_02, &Rx_NamedCommand},
      {I_ARRIVEDHOME_02, &Rx_NamedCommand},
      {I_LEAVINGHOME_02, &Rx_NamedCommand},
      {EVERYONELEAVING_02, &Rx_NamedCommand},
      {ALL_AWAY_X_HOURS_03, &Rx_NamedCommand},
      {ALL_AWAY_X_DAYS_03, &Rx_NamedCommand},
      {LEAVE_FOR_VACATION_02, &Rx_NamedCommand},
      {ARRIVE_FROM_VACATION_02, &Rx_NamedCommand},
      {SET_LINK_ENTRY_0C, &Rx_SET_LINK_ENTRY_0C},
      {GET_LINK_ENTRY_04, &Rx_GET_LINK_ENTRY_04},
      {REPLY_LINK_ENTRY_0C, &Rx_REPLY_LINK_ENTRY_0C},
      {FORGET_ADDRESS_03, &Rx_FORGET_ADDRESS_03},
      {SECURITY_KEY_GIVE_03, &Rx_SECURITY_KEY_GIVE_03},
      {ADOPTION_ANNOUNCE_03, &Rx_ADOPTION_ANNOUNCE_03},
      {ABANDON_ADDRESS_03, &Rx_ABANDON_ADDRESS_03},
      {PRIVATE_READDRESS_03, &Rx_PRIVATE_READDRESS_03},
      {GET_IDENTITY_03, &Rx_GET_IDENTITY_03},
      {SET_WHOAMI_03, &Rx_SET_WHOAMI_03},
      {REPLY_WHOAMI_03, &Rx_REPLY_WHOAMI_03},
      {GET_SETTING_DEFS_04, &Rx_GET_SETTING_DEFS_04},
      {SET_SETTING_VALUE_06, &Rx_SET_SETTING_VALUE_06},
      {GET_SETTING_VALUE_04, &Rx_GET_SETTING_VALUE_04},
      {SET_SETTING_TEXT_VAR, &Rx_SET_SETTING_TEXT_VAR},
    };
    for (uint8_t _i = 0; _i < sizeof(_regs) / sizeof(_regs[0]); _i++)
    {
      _Reg _r; memcpy_P(&_r, &_regs[_i], sizeof(_r));
      uint8_t _slot = RegisterWHATMessage(_r.id, _r.fn);
      if (_r.id == 0xFFFF) gblRegistry.reusableSlot = _slot;   // Holding entry = reusable slot, by ID not position (Dec 26, 2026).
    }
  }
  _LinkLoadEEPROM();   // Table report/migration/stale clearing, before squawk.
  WHAT_LoadWhoami();  // IDENTITY (Dec 1, 2026): load the live name - the EEPROM name when its magic is good, else the factory name from the Identity panel.
  WHAT_BootSquawk();  // BOOT SQUAWK (Dec 8, 2026, Gary): announce whoami + abilities once at power-on, dial or no dial.
  // TOC Wireless squawk (member power-up identity broadcast)
  // WIRELESS SQUAWK (Dec 8, 2026, Gary): a unit that wakes up AS A MEMBER
  // (identity restored from EEPROM) announces itself on the air once -
  // abilities + whoami broadcast, unasked - so a listener (the bridge
  // page) knows who it is without running a census. A preemie squawks on
  // serial only: it has no network to announce to. Power-up ONLY - not
  // when a lost parent returns, not when a new member joins. The other
  // time identity goes on the air is when it is asked (GET_IDENTITY_03),
  // through this same paced reply machinery.
  if ((gblNetwork.panID != 0xFFFF) && (mySourceAddress != 0xFFFF))
  {
    gblIdentity.replyTo = 0xFFFF;
    gblIdentity.replySelector = 3;
    gblIdentity.replyNextAt = millis() + 1000 + (uint32_t)(mySourceAddress % 16) * LINK_DUMP_JITTER_MS;
    gblIdentity.replyActive = true;
  }
      #ifdef RX_MONITOR
      WHAT_MonDec(F("reusable slot "), gblRegistry.reusableSlot);
      #endif
  gblMailbox.networkButton = LOW;
   gblMailbox.networkState = WHAT_STARTUP;
   gblMailbox.networkStateColor = WHAT_LIGHT_OFF;

  gblNetwork.parentLastHeardAt = millis();  // SILVER (Dec 3, 2026): a restored member gets a full parent-lost interval from boot to hear its parent before Silver can be raised - the same boot grace restored children get below.
  // Check to see if this device has any children.
  gblNetwork.hasChildren = false;
  for(uint8_t _i=0;_i<ChildMaxIndex;_i++)
  {
    if(gblNetwork.children[_i].ChildAddress<0xFFFF)
    {
      gblNetwork.hasChildren = true;
      gblNetwork.childLastHeard[_i] = millis();  // PROPOSED (Nov 25, 2026): a restored child gets a full lost interval from boot to reappear before it can be flagged lost.
      #ifdef RX_MONITOR
      WHAT_MonDec(F("has children "), _i);
      #endif
   } 
  }

}
// *********************************************************************
// *********************************************************************
// *********************************************************************
// TOC LOOP
void Loop_WHAT(void)
{
  // Parent-press gate clock (Gary, Dec 26, 2026): stamp every rising
  // edge of the network button, whatever state we are in, so the
  // signed-clear handler can ask "was a human at this unit lately?"
  {
    static bool _pressWasHigh = false;
    bool _pressHigh = (gblMailbox.networkButton == HIGH);
    if (_pressHigh && !_pressWasHigh) _st_LastButtonPressAt = millis();
    _pressWasHigh = _pressHigh;
  }
  WHAT_PreBufferDrain();   // app pre-buffers, paced (Gary, Dec 23, 2026)
  // Replacement pairing expires: a vanished replacement must not leave
  // the parent wearing white/red forever (Dec 14, 2026 bench catch).
  if (gblJoining.heardReplaceIntent && (millis() - gblJoining.heardReplaceIntentAt > 45000)) gblJoining.heardReplaceIntent = false;
  _LinkDumpCheck();
  Mrf24j_Loop();  //Physical Layer 

   WHAT_StateCheck(); // This is only invoked when the device has created or connected to a network.
 
   WHATHouseKeeping();

  // put your main code here, to run repeatedly:
  Mrf24j_Loop();  //Physical Layer
  // Bounded drain (Dec 12, 2026): up to 4 received packets per loop
  // pass, so a burst cannot lap the RX ring while the loop is busy
  // elsewhere; bounded so receive can never starve the state machine.
  for (uint8_t _rxDrain = 0; _rxDrain < 4; _rxDrain++) RX_WHAT();
  Mrf24j_Loop();  //Physical Layer

  // EXPERIMENT (Dec 12, 2026): link dispatch and the GET reply
  // pacing run in the app loop now (App_LinkDispatch /
  // App_LinkDumpCheck in RemoteControl), right after Loop_WHAT().
  WHAT_IdentityReplyCheck();  // IDENTITY (Dec 1, 2026): pace out abilities / whoami replies for a pending GET_IDENTITY.
  WHAT_SettingReplyCheck();  // FA/FB defined settings (Gary, Dec 29, 2026): pace definition replies.
  WHAT_RepeatDelayCheck();  // CSMA repeat delay (Dec 17, 2026): air due repeats.
  WHAT_BirthRelayCheck();  // BIRTH ANNOUNCEMENT (Nov 30, 2026): re-transmit a heard birth down this device's subtree, once per birth.
  // SUCCESS INDICATION (Gary, Dec 10, 2026): enforce the green hold at
  // the tail of the base loop, after every state pattern has had its
  // say this pass. The _Control_Net_Light latch alone did not show on
  // the bench - direct networkStateColor writes elsewhere bypass it.
  if (millis() < gblJoining.successLampUntil) gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;


}

// *************************************************************************
// TOC Recieve raw MRF24J messages
void RX_WHAT (void)
{
  #define NumBufferMessages 8 
  static uint8_t _st_RxbufferIndex = 0;
  if (WHAT_Buffer_RX(gblQueues.rxPacket,_st_RxbufferIndex) )
  { //TOC  WHAT_Buffer_RX returns TRUE if there is a new message in the recieve buffer.
    WHAT_TapDump();   // Monitor tap: copy every received frame, unfiltered, before any policy (no-op unless the app enabled it).
    #ifdef RX_MONITOR
    Serial.print(F("\nRx WHAT"));
    #endif

       #ifdef DX_ONLY
        Serial.print(F("\nGBL_rx_index: "));Serial.print(gblRadio.rxIndex);
        Serial.print(F("\t_RxbufferIndex: "));Serial.print(_st_RxbufferIndex);
        Serial.println(F("\nLength\tCONTROL\tRx pan_id\tdestination\tsource"));
        Serial.print(gblQueues.rxPacket.frame_length,DEC);Serial.print(F("\t  "));
        Serial.print(gblQueues.rxPacket.frame_control,HEX);Serial.print(F("\t  "));
        Serial.print(gblQueues.rxPacket.pan_id,HEX);Serial.print(F("\t\t\t  "));
        Serial.print(gblQueues.rxPacket.destination,HEX);Serial.print(F("\t  "));
        Serial.println(gblQueues.rxPacket.sourceaddress,HEX);
    // read the payload
        Serial.print(F("Adr:"));Serial.print(WHAT_ADR_PAYLOADSTART,HEX);Serial.print(F(":"));
        uint8_t _payloadSize = gblQueues.rxPacket.payload[0];
        Serial.print(F("\t_payloadSize:"));Serial.println(_payloadSize);
        for (uint8_t _i = 0; _i <= _payloadSize; _i++) 
        {
            //gblQueues.rxPacket.payload[_i] = Mrf24j_Read(WHAT_ADR_PAYLOADSTART + _i);
              Serial.print(F("0x"));Serial.print(gblQueues.rxPacket.payload[_i],HEX);Serial.print(F(", "));
        }
        Serial.print(F("FCS: "));Serial.print(gblQueues.rxPacket.payload[_payloadSize+2],HEX);Serial.print(gblQueues.rxPacket.payload[_payloadSize+1],HEX);;
        Serial.print(F("\tlqi: "));Serial.print(gblQueues.rxPacket.lqi,HEX);
        Serial.print(F("\trssi: "));Serial.println(gblQueues.rxPacket.rssi,HEX);
        Serial.print(F("\n"));

      #endif
// TOC Indicate the network is alive 
   if((gblQueues.rxPacket.pan_id == gblNetwork.panID) | (gblQueues.rxPacket.pan_id == GLOBAL_PANID))
    {
        gbl_t_NetworkAlive = millis() + GLB_T_NETWORKALIVE_RESET; // This allows an indication of any other devices on the network.
        f_gbl_t_NetworkAlive = true;      // Flag that other network nodes HAVE been seen (alive timer reset)
        WHAT_RandomStir(((uint32_t)gblQueues.rxPacket.rssi << 8) | gblQueues.rxPacket.lqi);  // STEP 1: radio noise stirs the randomness pool on every packet heard.
    }

// TOC Per-child liveness (PROPOSED, Nov 25, 2026)
// Any traffic on this PANID from inside a child's subtree marks that child
// heard. WHATHouseKeeping compares these stamps against WHAT_CHILD_LOST_MS
// to raise the lost-child indication. A preemie's source (0xFFFF) and this
// device's own address credit nobody.
   if((gblQueues.rxPacket.pan_id == gblNetwork.panID) && (gblQueues.rxPacket.sourceaddress != 0xFFFF) && (gblQueues.rxPacket.sourceaddress != mySourceAddress))
    {
      for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
      {
        if (gblNetwork.children[_i].ChildAddress == 0xFFFF) continue;
        if (WHAT_SourceInChildSubtree(gblQueues.rxPacket.sourceaddress, gblNetwork.children[_i].ChildAddress))
        {
          gblNetwork.childLastHeard[_i] = millis();
        }
      }
    }

// SILVER (Dec 3, 2026): per-parent liveness - the mirror of the per-child
// stamps above. Any traffic on this PANID from my parent's address marks
// my parent heard; the parent watch in WHATHouseKeeping compares the
// stamp against WHAT_PARENT_LOST_MS.
// ADDRESS-0 TRAP (bench catch, Dec 3, 2026): parentAddress 0 does NOT
// mean "no parent" - the founder's ADDRESS is 0, so a founder's child
// has parentAddress 0 and a very real parent. "I have no parent" is
// true only of the founder (my OWN address is 0 - my parent is myself)
// and of a preemie (parentAddress 0xFFFF). The guard below is on
// mySourceAddress for exactly that reason; the first version guarded
// on parentAddress != 0 and silently never stamped for a founder's
// children - the whole first generation of a network.
   if((gblQueues.rxPacket.pan_id == gblNetwork.panID) && (mySourceAddress != 0) && (gblNetwork.parentAddress != 0xFFFF) && (gblQueues.rxPacket.sourceaddress == gblNetwork.parentAddress))
    {
      gblNetwork.parentLastHeardAt = millis();
    }

    WHAT_RepeatCheck();  // RETRANSMIT (Dec 16, 2026): repeat for my subtree / toward my parent before local handling; directed-to-descendant packets never reach the payload handler, so the repeat decision lives here.
// TOC Identify the message type and act accordingly
    switch (gblQueues.rxPacket.frame_control & 0x07)
    {
// TOC Rx Beacon message
      case MASK_FC_BEACON: //this is a beacon frame.  These are not currently supported.
        #ifdef RX_MONITOR
        Serial.println(F("Beacon"));
        #endif
      break;

// TOC Rx Data message
      case MASK_FC_DATA: //this is a data frame.  Extract and use the data.
        #ifdef RX_MONITOR
        Serial.println(F("Data"));
        #endif
        //Serial.print("MRF_INTSTAT : ");Serial.println(_mrf_intstat);
        //gblQueues.rxPacket.packet_length = Mrf24j_Read(WHAT_ADR_PACKETLENGTH);
        //Serial.print("Address "); Serial.print(WHAT_ADR_RxSTART,HEX); Serial.print(" (length) : ");Serial.println(_length);
        #ifdef MATCH_MONITOR  // PROPOSED (Nov 25, 2026): match confirmations behind their own switch (Gary - cleaner serial log). The raw dump above already shows pan / destination / source.
        Serial.print(F("pan_id : 0x")); Serial.println(gblQueues.rxPacket.pan_id,HEX);
        Serial.print(F("gblNetwork.panID : 0x")); Serial.println(gblNetwork.panID,HEX);
        
        Serial.print(F("destination : 0x")); Serial.println(gblQueues.rxPacket.destination,HEX);
        Serial.print(F("sourceaddress :")); Serial.println(gblQueues.rxPacket.sourceaddress,HEX);
        #endif
        //_length= gblQueues.rxPacket.frame_length - _ZIGBEE_HEADER_LENGTH;
          //Serial.println ("A message Arrived. ");
          if ((gblQueues.rxPacket.pan_id == gblNetwork.panID) | (gblQueues.rxPacket.pan_id == GLOBAL_PANID))
          { // The recieved packet is using the PAN ID of this network or has a global PAN or is configuring a network
            #ifdef MATCH_MONITOR
                Serial.println(F("Data PAN ID Match"));
            #endif
            //Serial.print("Rx Destination: 0x");Serial.println(gblQueues.rxPacket.destination,HEX);
            //Serial.print("MySource: 0x");Serial.println(mySourceAddress,HEX);
            if ((gblQueues.rxPacket.destination == mySourceAddress) | (gblQueues.rxPacket.destination == GLOBAL_DESTINATION))  // FIXED in the RemoteControl copy Nov 24, 2026, carried into the main path at adoption (Nov 26, 2026): the second clause compared pan_id to GLOBAL_DESTINATION, so broadcast DATA packets (destination 0xFFFF on a real PAN) never reached the payload handler. The MAC-command case below always had it right.
            { // The recieved packet is targeting this device, or is general communications
              #ifdef MATCH_MONITOR
                      Serial.println(F("Destination Match"));
              #endif
              WHAT_PayloadHandler();
            } // End If this message is targeting this device

          } // End if this message is on this PAN
        break;
// TOC Rx Acknowledge message
      case MASK_FC_ACKFRAME:  // Default to ACKs, though they are not currently being handled.
        #ifdef RX_MONITOR
        Serial.println(F("Ack"));
        #endif
        break;
// TOC Rx MAC message (network creation/modification)
      case MASK_FC_MAC_CMD: // MAC command... Used in network creation.
        #ifdef RX_MONITOR
        Serial.println(F("MAC Command"));
        #endif
        #ifdef RX_MONITOR
          //Serial.println(F("PANID DESTINATION SOURCE gblNetwork.hasChildren"));
          //Serial.print(gblQueues.rxPacket.pan_id,HEX);Serial.print(" ");Serial.print(gblQueues.rxPacket.destination,HEX);Serial.print(" ");Serial.print(f,HEX);Serial.print(" ");Serial.println(gblNetwork.hasChildren);
        #endif
        if(mySourceAddress == 0xFFFF)
        {
              WHAT_PayloadHandler();
        }
        else
        {
          //Once this device is part of a network, establish more message acceptance critera
          if ((gblQueues.rxPacket.pan_id == gblNetwork.panID) | (gblQueues.rxPacket.pan_id == GLOBAL_PANID))
          { // The recieved packet is using the PAN ID of this network or has a global PAN or is configuring a network
            #ifdef MATCH_MONITOR
            Serial.print(F("match: gblQueues.rxPacket.pan_id:0X"));Serial.println(gblQueues.rxPacket.pan_id,HEX);
            #endif
            //Serial.print("Rx Destination: 0x");Serial.println(gblQueues.rxPacket.destination,HEX);
            //Serial.print("MySource: 0x");Serial.println(mySourceAddress,HEX);
            if ((gblQueues.rxPacket.destination == mySourceAddress) | (gblQueues.rxPacket.destination == GLOBAL_DESTINATION))
            { // The recieved packet is targeting this device, or is general communications
              #ifdef MATCH_MONITOR
              Serial.println(F("Destination Match"));
              #endif
              WHAT_PayloadHandler();
            } // End If this message is targeting this device
          }
          else
          {
            #ifdef MATCH_MONITOR
            // Commented out Jan 2, 2027 (Gary), left in place: label/value
            // mismatch - this printed pan_id, not the destination.
            // Serial.print(F("No Destination Match: "));Serial.println(gblQueues.rxPacket.pan_id);
            #endif
          }
        }
        break;

      default:
        #ifdef RX_MONITOR
        Serial.print(F("Reserved recieved message frame: 0x"));Serial.println(gblQueues.rxPacket.frame_control & 0x07);
        #endif
        break;
    }// End Switch

    _st_RxbufferIndex++;
    // FIX: Enforce proper zero-indexed circular buffer bounds
    if(_st_RxbufferIndex >= RX_BUFFER_DEPTH ){ 
        _st_RxbufferIndex = 0; 
    }
  }// End if a message has arrived
}// End Function


// TOC Retransmit (broadcast repeats from leaves too)
// RETRANSMIT (Gary, Dec 16, 2026; leaves admitted Jan 1, 2027):
// the chain bench showed a leaf parent could join a far preemie
// directly, but nothing crossed a hop - founder allow, link
// confirmation, census ask/reply and data all died at the first
// unit out of direct range. The only relay in the library was the
// birth announcement. Gary's Dec 15, 2026 rule was repeat ONLY if
// this device currently has children - a leaf repeated nothing.
// Jan 1, 2027 he widened it: a leaf retransmits BROADCAST too, so
// information crosses a leaf the way it crosses a parent (the
// HouseGuest returning past a leaf is the motivating case). The
// avalanche controls are unchanged and now carry the whole load:
// the 2 s hash dedupe ring below (a copy heard back is never
// repeated again inside the window) and the address-mixed repeat
// delay, so the many leaves hearing one frame do not re-air it in
// the same instant. DIRECTED traffic keeps the old rule exactly:
// subtree-gated, which a leaf (no children, empty subtree) never
// passes. The child scan below is LIVE (gblNetwork.hasChildren is
// set once at startup and goes stale; it is refreshed only so it
// stops lying to readers).
//
// What repeats: one verbatim re-air of the heard packet, original
// source, destination, PAN and payload preserved - information stays
// broadcast and each follower still gates on its own link table /
// directed registry; a repeat grants no authority the original did
// not carry. Classes: MAC (alert, allow, accept,
// proof challenge/reply/reject, abandon + confirm, forget, identity
// get/reply, set-whoami, claim-check ack, link request/accept/
// remove/reject, set/get/reply link entry, lost-children, security
// breach), heartbeat, and legacy broadcast data (color/PWM/analog/
// digital/lights/FET/triac/named commands). Three exclusions:
// REQUEST_JOIN_NETWORK_03 (a preemie search: the alert it triggers
// repeats instead, so the search itself never floods past the unit
// that heard it) and NETWORK_JOIN_COMPLETE_03 (the birth relay
// already carries it down subtrees with its own dedupe; a second
// generic repeat would double it), and PROPOSE_CHILD_NUMBER_05
// (child offers never repeat - Gary's Dec 8, 2026 hard rule,
// restored Dec 17: a preemie must hear its parent directly, so
// it can never choose a parent it cannot reach; allow/alert
// still repeat to wake the network, the nearby member offers).
//
// Direction gate (widened Dec 16, 2026, Gary's ruling after the
// bridge-sibling hole: the bridge is a sibling branch to a middle
// parent, so lineage-gated broadcasts from it - census asks, and
// the configurator's Virtual Source (then Virtual Output) - never crossed the hop, even
// after the founder repeated them, because a repeat preserves the
// original source; leaves admitted Jan 1, 2027): a BROADCAST
// repeats from any member, leaf or parent, if the dedupe ring has
// not seen it inside the window - no ancestor/subtree source gate,
// no children gate. Information is broadcast; every member is a
// range extender for the whole network's information, not just
// its lineage, and each follower still gates on its own link
// table. A DIRECTED packet keeps the stricter rule unchanged: it
// repeats only if its destination is inside my subtree (down) or
// its source is (up), so private config/proof traffic does not
// flood sideways into branches that cannot use it - and a leaf's
// subtree is empty, so a leaf repeats no directed traffic. Never
// if addressed to me, never my own traffic, never as a preemie,
// never off-PAN.
//
// Loop control: a hash ring (source+destination+PAN+payload) of
// packets this device has repeated inside WHAT_REPEAT_DEDUPE_MS.
// A repeat heard back from a child, or the same packet arriving by
// two paths, is not repeated again inside the window. Since
// Dec 17, 2026 originated packets carry a 16-bit rolling counter
// block (below), so an identical legitimate re-send hashes
// differently from a copy and repeats; only true copies (same
// counter) dedupe. Packets too full for the counter block
// (abilities/whoami at max length) keep the old limit.
#define WHAT_REPEAT_DEDUPE_MS 2000
#define WHAT_REPEAT_RING 24
static uint32_t _st_RepeatHash[WHAT_REPEAT_RING];
static uint32_t _st_RepeatAt[WHAT_REPEAT_RING];
static uint8_t _st_RepeatIndex = 0;
// TOC Repeat delay (CSMA)
// REPEAT DELAY (Gary, Dec 17, 2026; re-mixed Jan 1, 2027): every
// member hearing the same broadcast used to re-air in the same
// instant - a deterministic collision point at ~5% airtime.
// Repeats wait 0-16 ms from WHAT_Mix32(packet hash, repeater
// address): the hash is identical for everyone hearing one frame,
// so the ADDRESS must carry the separation, mixed - the old
// (hash + address*3) % 9 collapsed to three slots (0/3/6 ms) for
// every repeater, which leaf retransmit would have made a
// three-way pile-up. Information stays broadcast; only timing
// changes.
#define WHAT_REPEAT_DELAY_SLOTS 8
static WHAT_Packet _st_RepeatQueue[WHAT_REPEAT_DELAY_SLOTS];
static uint32_t _st_RepeatDue[WHAT_REPEAT_DELAY_SLOTS];
static bool _st_RepeatQueued[WHAT_REPEAT_DELAY_SLOTS];
void WHAT_RepeatDelayCheck(void)
{
  for (uint8_t _i = 0; _i < WHAT_REPEAT_DELAY_SLOTS; _i++)
    if (_st_RepeatQueued[_i] && ((int32_t)(millis() - _st_RepeatDue[_i]) >= 0))
    { _st_RepeatQueued[_i] = false; WHAT_TransmitPacket(_st_RepeatQueue[_i]); }
}
// Address lineage: a child's address is its parent's with the next
// path nibble filled (0000 -> 0001 -> 0011 -> 0111 -> 1111, then
// the trunk seam 1000). Zeroing the HIGHEST filled nibble walks
// 0111 -> 0011 -> 0001 -> 0000, so _ancestor is on _address's
// parent chain. The founder (0000) is ancestor to the whole
// network, trunk seams included. (WHAT_SourceInChildSubtree zeroes
// from the ones nibble up and misses depth past two - liveness
// still uses it; the repeat gate uses this walk instead.)
static bool WHAT_IsAncestor(uint16_t _ancestor, uint16_t _address)
{
  if (_ancestor == 0xFFFF || _address == 0xFFFF) return false;
  if (_ancestor == 0) return _address != 0;
  if ((_ancestor & 0x0FFF) == 0) return ((_address & 0xF000) == _ancestor) && (_address != _ancestor);  // Trunk root: its whole trunk is below it (the seam walk below cannot cross 0111 -> 1000).
  uint16_t _a = _address;
  for (uint8_t _step = 0; _step < 4; _step++)
  {
    if (_a & 0xF000) _a &= 0x0FFF;
    else if (_a & 0x0F00) _a &= 0xF0FF;
    else if (_a & 0x00F0) _a &= 0xFF0F;
    else if (_a & 0x000F) _a &= 0xFFF0;
    else break;
    if (_a == _ancestor) return true;
    if (_a == 0) break;
  }
  return false;
}
static bool WHAT_InMySubtree(uint16_t _address)
{
  if (_address == 0xFFFF) return false;
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    uint16_t _child = gblNetwork.children[_i].ChildAddress;
    if (_child == 0xFFFF) continue;
    if ((_address == _child) || WHAT_IsAncestor(_child, _address)) return true;
  }
  return false;
}
void WHAT_RepeatCheck(void)
{
  WHAT_Packet &_pkt = gblQueues.rxPacket;
  if (mySourceAddress == 0xFFFF) return;              // A preemie repeats nothing.
  if (_pkt.pan_id != gblNetwork.panID) return;        // Off-PAN (incl. preemie searches on FFFF).
  if (_pkt.sourceaddress == mySourceAddress) return;  // My own traffic, heard back.
  if (_pkt.destination == mySourceAddress) return;    // Addressed to me: handled, not forwarded.
  uint8_t _fc = _pkt.frame_control & 0x07;
  if ((_fc != MASK_FC_DATA) && (_fc != MASK_FC_MAC_CMD)) return;
  // Live child scan: refreshes hasChildren so it stops lying to
  // readers. It no longer gates broadcast repeats (leaves repeat
  // broadcast since Jan 1, 2027); directed repeats stay gated by
  // the subtree check below, which a leaf never passes.
  bool _hasChildren = false;
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
    if (gblNetwork.children[_i].ChildAddress != 0xFFFF) _hasChildren = true;
  gblNetwork.hasChildren = _hasChildren;
  // First MID decides the class; the packet repeats whole or not at all.
  uint8_t _len = _pkt.payload[0];
  if ((_len < 2) || (_len > NUM_PAYLOAD_BYTES)) return;
  uint16_t _mid = _pkt.payload[2];  // payload[1]=block length, payload[2]=first MID byte (legacy) / MID high byte (modern).
  if (_mid > 0xEF)
  {
    if (_len < 4) return;
    _mid = (_mid << 8) | _pkt.payload[3];
    if ((_mid == REQUEST_JOIN_NETWORK_03) || (_mid == NETWORK_JOIN_COMPLETE_03) || (_mid == PROPOSE_CHILD_NUMBER_05)) return;  // Offers never repeat (Gary Dec 8 hard rule): a preemie must hear its parent directly.
  }
  // Direction gate: broadcast = dedupe only (leaf or parent);
  // directed = subtree-gated, unchanged.
  bool _repeat;
  if (_pkt.destination == GLOBAL_DESTINATION)
    _repeat = true;
  else
    _repeat = WHAT_InMySubtree(_pkt.destination) || WHAT_InMySubtree(_pkt.sourceaddress);
  if (!_repeat) return;
  // Dedupe ring.
  uint32_t _h = WHAT_Mix32(0x52455054UL, ((uint32_t)_pkt.sourceaddress << 16) | _pkt.destination, _pkt.pan_id);
  for (uint8_t _i = 0; _i < _len; _i++) _h = WHAT_Mix32(_h, _pkt.payload[_i], _i);
  uint32_t _now = millis();
  for (uint8_t _i = 0; _i < WHAT_REPEAT_RING; _i++)
    if ((_st_RepeatHash[_i] == _h) && ((_now - _st_RepeatAt[_i]) < WHAT_REPEAT_DEDUPE_MS)) return;
  _st_RepeatHash[_st_RepeatIndex] = _h;
  _st_RepeatAt[_st_RepeatIndex] = _now;
  _st_RepeatIndex = (_st_RepeatIndex + 1) % WHAT_REPEAT_RING;
  uint8_t _delayMs = (uint8_t)((WHAT_Mix32(_h, mySourceAddress, 0x52455054UL) >> 8) % 17UL);  // 0-16 ms, address mixed into packet hash (Jan 1, 2027).
  for (uint8_t _i = 0; _i < WHAT_REPEAT_DELAY_SLOTS; _i++)
    if (!_st_RepeatQueued[_i])
    { _st_RepeatQueue[_i] = _pkt; _st_RepeatDue[_i] = _now + _delayMs; _st_RepeatQueued[_i] = true; return; }
  WHAT_TransmitPacket(_pkt);  // Delay queue full: verbatim now, original source preserved.
}

// TOC Rolling counter (16-bit freshness)
// ROLLING COUNTER (Gary, Dec 17, 2026 - priority 3, built with the
// offer-repeat exclusion): slim 16-bit counter, minimally invasive.
// Wire format: the ORIGINATOR appends one trailing block
//   [5][0xF1][0x66][counter lo][counter hi]
// (ROLLING_COUNTER_03) to its packet in WHAT_TransmitPacket, when
// the packet fits in NUM_PAYLOAD_BYTES with 5 bytes to spare.
// Repeaters re-air verbatim, so the counter is the originator's,
// never the repeater's. Packets too full to carry it (abilities at
// 28 bytes, a max-length whoami) go without - they are identity,
// not actuation, and census dedupe already covers them. Older
// builds ignore the unknown trailing block (payload loop advances
// by block length), so mixed networks degrade to no-freshness,
// never to breakage. Information stays broadcast; the counter
// grants no authority, it only names this sending of it.
//
// Persistence/boot/wrap: writing EEPROM per packet would wear it
// and stall on ESP32 commit, so boot reserves an EPOCH: the stored
// base is advanced by WHAT_COUNTER_EPOCH (1024) and written back
// once, and this boot counts up from the old base. A reboot can
// therefore never re-issue a counter a receiver already saw (the
// new boot starts above every counter the old boot could have
// used, provided it sent fewer than an epoch of packets; crossing
// the epoch boundary mid-boot reserves the next epoch the same
// way). Wrap is plain 16-bit: freshness compares signed difference,
// so 0 after 65535 is +1, fresh. First boot (no magic/checksum)
// seeds from the random pool and stores the next epoch.
// EEPROM block at 0x1F0: 'C','1', base lo, base hi, xor checksum.
// UNMOVED by the Dec 28, 2026 endpoint-command ruling: the link table
// (8-byte entries, 264 bytes with header) moved to 0x200 instead of
// running over this block, and the ESP32 emulation grew to 1024.
#define WHAT_COUNTER_EEPROM_LOCATION 0x1F0
#define WHAT_COUNTER_EPOCH 1024
#define WHAT_COUNTER_BLOCK_BYTES 5
static uint16_t _st_CounterNext = 0;      // Next counter to issue.
static uint16_t _st_CounterEpochEnd = 0;  // First counter NOT in the reserved epoch.
static bool _st_CounterLoaded = false;
static void WHAT_CounterStoreEpoch(uint16_t _nextBase)
{
  EEPROM.write(WHAT_COUNTER_EEPROM_LOCATION, 'C');
  EEPROM.write(WHAT_COUNTER_EEPROM_LOCATION + 1, '1');
  EEPROM.write(WHAT_COUNTER_EEPROM_LOCATION + 2, lowByte(_nextBase));
  EEPROM.write(WHAT_COUNTER_EEPROM_LOCATION + 3, highByte(_nextBase));
  EEPROM.write(WHAT_COUNTER_EEPROM_LOCATION + 4,
               (uint8_t)('C' ^ '1' ^ lowByte(_nextBase) ^ highByte(_nextBase)));
  WHAT_EEPROM_Commit();
}
void WHAT_CounterLoad(void)
{
  uint16_t _base;
  uint8_t _lo = EEPROM.read(WHAT_COUNTER_EEPROM_LOCATION + 2);
  uint8_t _hi = EEPROM.read(WHAT_COUNTER_EEPROM_LOCATION + 3);
  if ((EEPROM.read(WHAT_COUNTER_EEPROM_LOCATION) == 'C') &&
      (EEPROM.read(WHAT_COUNTER_EEPROM_LOCATION + 1) == '1') &&
      (EEPROM.read(WHAT_COUNTER_EEPROM_LOCATION + 4) == (uint8_t)('C' ^ '1' ^ _lo ^ _hi)))
    _base = _lo | (_hi << 8);
  else
    _base = (uint16_t)WHAT_Random32();  // First boot: random seed, stored below.
  _st_CounterNext = _base;
  _st_CounterEpochEnd = _base + WHAT_COUNTER_EPOCH;
  WHAT_CounterStoreEpoch(_st_CounterEpochEnd);  // Reserve: next boot starts above this epoch.
  _st_CounterLoaded = true;
}
static uint16_t WHAT_CounterIssue(void)
{
  if (!_st_CounterLoaded) WHAT_CounterLoad();  // Transmit before begin: still never re-issue.
  if (_st_CounterNext == _st_CounterEpochEnd)
  { // Epoch exhausted mid-boot: reserve the next one before issuing.
    _st_CounterEpochEnd = _st_CounterNext + WHAT_COUNTER_EPOCH;
    WHAT_CounterStoreEpoch(_st_CounterEpochEnd);
  }
  return _st_CounterNext++;
}
// Scan a payload's blocks for the counter block. Returns true and
// the counter when present; false when absent or malformed.
static bool WHAT_CounterOf(WHAT_Packet &_pkt, uint16_t &_counter)
{
  uint8_t _len = _pkt.payload[0];
  if ((_len < 2) || (_len > NUM_PAYLOAD_BYTES)) return false;
  uint8_t _index = 1;
  while (_index < _len)
  {
    uint8_t _block = _pkt.payload[_index];
    if ((_block < 2) || ((_index + _block) > _len)) return false;  // Malformed: no counter claim.
    if ((_block == WHAT_COUNTER_BLOCK_BYTES) && (_pkt.payload[_index + 1] == highByte(ROLLING_COUNTER_03)) &&
        (_pkt.payload[_index + 2] == lowByte(ROLLING_COUNTER_03)))
    {
      _counter = _pkt.payload[_index + 3] | (_pkt.payload[_index + 4] << 8);
      return true;
    }
    _index += _block;
  }
  return false;
}
// Append the counter block to a packet THIS device originates.
// Repeats (source is not me) and preemie traffic (source 0xFFFF)
// pass through untouched, as do packets with no room or already
// carrying a counter. Called before Tx-history hashing, so the
// fraud ring names this exact sending: an identical color value
// sent again hashes differently, and a duplicate wearing my
// address can no longer hide inside my own history by matching
// values (the Dec 14 identical-payload limitation).
static void WHAT_CounterStamp(WHAT_Packet &_pkt)
{
  if ((mySourceAddress == 0xFFFF) || (_pkt.sourceaddress != mySourceAddress)) return;
  uint8_t _len = _pkt.payload[0];
  if ((_len < 2) || ((_len + WHAT_COUNTER_BLOCK_BYTES) > NUM_PAYLOAD_BYTES)) return;
  uint16_t _existing;
  if (WHAT_CounterOf(_pkt, _existing)) return;  // Already stamped (or malformed): leave it.
  // Verify the block walk lands exactly on _len before appending,
  // so a hand-built packet with a wrong total is never extended.
  uint8_t _index = 1;
  while (_index < _len)
  {
    uint8_t _block = _pkt.payload[_index];
    if ((_block < 2) || ((_index + _block) > _len)) return;
    _index += _block;
  }
  if (_index != _len) return;
  uint16_t _counter = WHAT_CounterIssue();
  _pkt.payload[_len] = WHAT_COUNTER_BLOCK_BYTES;
  _pkt.payload[_len + 1] = highByte(ROLLING_COUNTER_03);
  _pkt.payload[_len + 2] = lowByte(ROLLING_COUNTER_03);
  _pkt.payload[_len + 3] = lowByte(_counter);
  _pkt.payload[_len + 4] = highByte(_counter);
  _pkt.payload[0] = _len + WHAT_COUNTER_BLOCK_BYTES;
}
// Receiver freshness. Per-source last counter seen (16 sources,
// oldest evicted). Exact duplicate (same source, same counter as
// last processed) is a copy - direct + repeated path, or a replay -
// and is not processed twice, for every class. Older-than-last
// (signed difference < 0) is stale/replayed and is suppressed only
// where last-write-wins makes that safe and useful: legacy
// broadcast data/named commands, directed config, identity ask,
// and link ritual. Nonce/temp/proof-bound MAC (join, proof,
// abandon) is never stale-suppressed: its own binding is the
// freshness, and a duplicate-address fight must not let one
// claimant's high counter silence the other's proof reply.
// No counter block (old build, full packet, preemie) = processed
// as before. Liveness stamps and repeat already happened in
// RX_WHAT; this gate sits in the payload handler, after fraud
// detection, so a hijack alert still fires on a replayed copy.
#define WHAT_COUNTER_SOURCES 16
static uint16_t _st_CounterSource[WHAT_COUNTER_SOURCES] = {0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF};
static uint16_t _st_CounterLast[WHAT_COUNTER_SOURCES];
static uint32_t _st_CounterSeenAt[WHAT_COUNTER_SOURCES];
static bool WHAT_CounterFresh(WHAT_Packet &_pkt)
{
  uint16_t _counter;
  if (!WHAT_CounterOf(_pkt, _counter)) return true;
  if ((_pkt.sourceaddress == 0xFFFF) || (_pkt.sourceaddress == mySourceAddress)) return true;
  uint8_t _slot = 0xFF;
  uint8_t _oldest = 0;
  for (uint8_t _i = 0; _i < WHAT_COUNTER_SOURCES; _i++)
  {
    if (_st_CounterSource[_i] == _pkt.sourceaddress) { _slot = _i; break; }
    if (_st_CounterSeenAt[_i] < _st_CounterSeenAt[_oldest]) _oldest = _i;
  }
  if (_slot == 0xFF)
  { // First counter heard from this source: accept and remember.
    _slot = _oldest;
    _st_CounterSource[_slot] = _pkt.sourceaddress;
    _st_CounterLast[_slot] = _counter;
    _st_CounterSeenAt[_slot] = millis();
    return true;
  }
  int16_t _diff = (int16_t)(_counter - _st_CounterLast[_slot]);
  if (_diff == 0) return false;  // Copy/replay of the last processed sending.
  if (_diff < 0)
  {
    uint16_t _mid = _pkt.payload[2];
    if (_mid > 0xEF) _mid = (_mid << 8) | _pkt.payload[3];
    bool _staleSuppress = (_mid < 0xF000) ||  // Legacy data + named commands.
      (_mid == SET_LINK_ENTRY_0C) || (_mid == GET_LINK_ENTRY_04) ||
      (_mid == SET_WHOAMI_03) || (_mid == GET_IDENTITY_03) ||
      (_mid == GET_LOST_CHILDREN_03) || (_mid == REQUEST_FULL_LINK_03) ||
      (_mid == ACCEPT_FULL_LINK_03) || (_mid == REMOVE_FULL_LINK_03) ||
      (_mid == REJECT_FULL_LINK_03);
    if (_staleSuppress) return false;
    return true;  // Nonce-bound MAC: let its own binding judge; do not move last backwards.
  }
  _st_CounterLast[_slot] = _counter;
  _st_CounterSeenAt[_slot] = millis();
  return true;
}


// TOC Security key and Adoption Announcement
// SECURITY KEY + ADOPTION (Gary, Dec 17, 2026 - priority 4):
// Founder-kept 32-bit network key + 16-bit epoch, rotated on every
// birth heard/parented by founder, distributed parent->child wrapped
// under each latchkey (never clear), forwarded down the tree.
// Signed allow / abandon-address / adoption verify epoch+proof and
// fail closed when this unit holds a key. Private re-address wraps
// new address + fresh latchkey under the valid child's old latchkey;
// Adoption Announcement carries old->new/new parent/epoch/proof only,
// never a latchkey. Keep-address adoption is not originated here:
// that needs old-parent signed release (unbuilt, see report).
// EEPROM 0x1F5: 'S','1', epoch lo/hi, key 4B, xor - past counter
// block 0x1F0..0x1F4, unmoved Dec 28, 2026. Mix32 is the only crypto (32-bit
// key/proof: deterrent + authority naming, not strong secrecy).
#define WHAT_SECURITY_EEPROM_LOCATION 0x1F5
static uint32_t _st_SecurityKey = 0;
static uint16_t _st_SecurityEpoch = 0;
static bool _st_SecurityHave = false;
static uint32_t _st_SecurityDistributeAt = 0;
static uint16_t _st_SecurityLastBirth = 0xFFFF;
static uint32_t _st_SecurityLastBirthAt = 0;
uint16_t _st_AliasOld = 0xFFFF; uint16_t _st_AliasNew = 0xFFFF; uint32_t _st_AliasUntil = 0;
static bool _st_HijackSlot[ChildMaxIndex];
static void WHAT_SecurityStore(void){
 uint8_t x='S'^'1'^lowByte(_st_SecurityEpoch)^highByte(_st_SecurityEpoch);
 EEPROM.write(WHAT_SECURITY_EEPROM_LOCATION,'S'); EEPROM.write(WHAT_SECURITY_EEPROM_LOCATION+1,'1');
 EEPROM.write(WHAT_SECURITY_EEPROM_LOCATION+2,lowByte(_st_SecurityEpoch)); EEPROM.write(WHAT_SECURITY_EEPROM_LOCATION+3,highByte(_st_SecurityEpoch));
 for(uint8_t i=0;i<4;i++){uint8_t b=(_st_SecurityKey>>(8*i))&0xFF; x^=b; EEPROM.write(WHAT_SECURITY_EEPROM_LOCATION+4+i,b);}
 EEPROM.write(WHAT_SECURITY_EEPROM_LOCATION+8,x); WHAT_EEPROM_Commit();
}
void WHAT_SecurityLoad(void){
 uint8_t x='S'^'1'; uint16_t ep=0; uint32_t k=0;
 for(uint8_t i=0;i<6;i++){uint8_t b=EEPROM.read(WHAT_SECURITY_EEPROM_LOCATION+2+i); x^=b; if(i<2)ep|=((uint16_t)b<<(8*i)); else k|=((uint32_t)b<<(8*(i-2)));}
 if((EEPROM.read(WHAT_SECURITY_EEPROM_LOCATION)=='S')&&(EEPROM.read(WHAT_SECURITY_EEPROM_LOCATION+1)=='1')&&(EEPROM.read(WHAT_SECURITY_EEPROM_LOCATION+8)==x)&&(k!=0)){
  _st_SecurityKey=k; _st_SecurityEpoch=ep; _st_SecurityHave=true;
 }
 if((mySourceAddress==0)&&!_st_SecurityHave){_st_SecurityKey=WHAT_Random32(); if(!_st_SecurityKey)_st_SecurityKey=1; _st_SecurityEpoch=1; _st_SecurityHave=true; WHAT_SecurityStore();}
 if(_st_SecurityHave) _st_SecurityDistributeAt=millis()+2000;
}
static uint32_t WHAT_SecuritySign(uint32_t a,uint32_t b){return WHAT_Mix32(_st_SecurityKey,a,b^(((uint32_t)gblNetwork.panID<<16)|_st_SecurityEpoch));}
static void WHAT_SecurityGiveTo(uint16_t child,uint32_t latch){
 if(!_st_SecurityHave||child==0xFFFF)return;
 uint32_t wrapped=_st_SecurityKey^WHAT_Mix32(latch,((uint32_t)_st_SecurityEpoch<<16)|child,gblNetwork.panID);
 WHAT_Packet tx; uint8_t p=WHAT_TxStart(tx,false,child,mySourceAddress,SECURITY_KEY_GIVE_03,14);
 tx.payload[p++]=highByte(_st_SecurityEpoch); tx.payload[p++]=lowByte(_st_SecurityEpoch);
 WHAT_PayloadPut32(tx.payload,p,wrapped); p+=4;
 WHAT_PayloadPut32(tx.payload,p,WHAT_Mix32(latch,wrapped,((uint32_t)_st_SecurityEpoch<<16)|child)); p+=4;
 WHAT_TransmitPacket(tx);
}
static void WHAT_SecurityDistribute(void){
 if(!_st_SecurityHave)return;
 for(uint8_t i=1;i<ChildMaxIndex;i++) if(gblNetwork.children[i].ChildAddress!=0xFFFF)
  WHAT_SecurityGiveTo(gblNetwork.children[i].ChildAddress,gblNetwork.children[i].LatchKeyValue);
}
void WHAT_ClearHouseKeeping(void);   // Signed-clear retry clock, below.
void WHAT_SecurityHouseKeeping(void){
 if(_st_SecurityDistributeAt&&((int32_t)(millis()-_st_SecurityDistributeAt)>=0)){_st_SecurityDistributeAt=0; WHAT_SecurityDistribute();}
 WHAT_ClearHouseKeeping();
}
void WHAT_SecurityOnBirth(uint16_t child){
 if(mySourceAddress!=0)return;
 if((child==_st_SecurityLastBirth)&&((millis()-_st_SecurityLastBirthAt)<10000))return;
 _st_SecurityLastBirth=child; _st_SecurityLastBirthAt=millis();
 _st_SecurityKey=WHAT_Random32(); if(!_st_SecurityKey)_st_SecurityKey=1;
 _st_SecurityEpoch++; if(!_st_SecurityEpoch)_st_SecurityEpoch=1;
 _st_SecurityHave=true; WHAT_SecurityStore();
 _st_SecurityDistributeAt=millis()+1500;
 Serial.print(F("security key rotated epoch ")); Serial.println(_st_SecurityEpoch);
}
void Rx_SECURITY_KEY_GIVE_03(WHAT_Packet _pkt,uint8_t _index){
 if((_pkt.destination!=mySourceAddress)||(_pkt.sourceaddress!=gblNetwork.parentAddress))return;
 uint16_t ep=(_pkt.payload[_index+3]<<8)|_pkt.payload[_index+4];
 uint32_t wrapped=WHAT_PayloadGet32(_pkt.payload,_index+5);
 uint32_t proof=WHAT_PayloadGet32(_pkt.payload,_index+9);
 if(proof!=WHAT_Mix32(myLatchKeyNumber,wrapped,((uint32_t)ep<<16)|mySourceAddress))return;
 if(_st_SecurityHave&&((int16_t)(ep-_st_SecurityEpoch)<0))return;
 uint32_t k=wrapped^WHAT_Mix32(myLatchKeyNumber,((uint32_t)ep<<16)|mySourceAddress,gblNetwork.panID);
 if(!k)return;
 bool changed=!_st_SecurityHave||(ep!=_st_SecurityEpoch)||(k!=_st_SecurityKey);
 _st_SecurityKey=k; _st_SecurityEpoch=ep; _st_SecurityHave=true; WHAT_SecurityStore();
 if(changed){Serial.print(F("security key epoch ")); Serial.println(ep); _st_SecurityDistributeAt=millis()+300;}
}
// Missed-key resync (Gary, Dec 26, 2026): a signed message carrying a
// NEWER epoch than mine means I missed a rotation. I do not accept it
// (fail closed stands) - I ask my parent to re-give the current key
// wrapped under my latchkey, which never rotates, so there is always
// a private channel home. Rate-limited; founder has no parent to ask.
static uint32_t _st_SecurityResyncAskedAt = 0;
static void WHAT_SecurityRequestResync(void){
 if(mySourceAddress==0||mySourceAddress>=0xFFFF||gblNetwork.parentAddress==0xFFFF)return;
 if(_st_SecurityResyncAskedAt&&(millis()-_st_SecurityResyncAskedAt)<10000)return;
 _st_SecurityResyncAskedAt=millis();
 WHAT_Packet tx; WHAT_TxStart(tx,false,gblNetwork.parentAddress,mySourceAddress,GET_SECURITY_KEY_03,4);
 WHAT_TransmitPacket(tx);
 Serial.println(F("security epoch stale - resync asked of parent"));
}
static void WHAT_SecurityNoteEpoch(uint16_t ep){
 if(_st_SecurityHave&&((int16_t)(ep-_st_SecurityEpoch)>0))WHAT_SecurityRequestResync();
}
void Rx_GET_SECURITY_KEY_03(WHAT_Packet _pkt,uint8_t _index){
 (void)_index;
 if(_pkt.destination!=mySourceAddress||!_st_SecurityHave)return;
 // Only my own child slots: the latchkey is the credential. A stranger
 // asking gets silence, never a wrapped key it cannot unwrap anyway.
 for(uint8_t i=1;i<ChildMaxIndex;i++)
  if(gblNetwork.children[i].ChildAddress==_pkt.sourceaddress){
   WHAT_SecurityGiveTo(_pkt.sourceaddress,gblNetwork.children[i].LatchKeyValue);
   Serial.print(F("security key re-given to ")); Serial.println(_pkt.sourceaddress,HEX);
   return;
  }
}
bool WHAT_SecurityAllowValid(WHAT_Packet &_pkt,uint8_t _index,uint16_t _temp){
 if(mySourceAddress>=0xFFFF)return true;
 if(!_st_SecurityHave)return true;
 uint8_t block=_pkt.payload[_index];
 if(block<16){Serial.println(F("allow rejected: unsigned")); return false;}
 uint16_t ep=(_pkt.payload[_index+6]<<8)|_pkt.payload[_index+7];
 WHAT_SecurityNoteEpoch(ep);
 uint32_t nonce=WHAT_PayloadGet32(_pkt.payload,_index+8);
 uint32_t proof=WHAT_PayloadGet32(_pkt.payload,_index+12);
 bool ok=(ep==_st_SecurityEpoch)&&(proof==WHAT_SecuritySign(((uint32_t)_temp<<16)|_pkt.sourceaddress,nonce^0x414C4C57UL));
 if(!ok)Serial.println(F("allow rejected: bad security proof/epoch"));
 return ok;
}
void WHAT_SecurityAppendAllow(WHAT_Packet &_pkt,uint16_t _temp){
 if(!_st_SecurityHave)return;
 uint8_t p=_pkt.payload[0]; uint32_t nonce=WHAT_Random32();
 _pkt.payload[p++]=highByte(_st_SecurityEpoch); _pkt.payload[p++]=lowByte(_st_SecurityEpoch);
 WHAT_PayloadPut32(_pkt.payload,p,nonce); p+=4;
 WHAT_PayloadPut32(_pkt.payload,p,WHAT_SecuritySign(((uint32_t)_temp<<16)|mySourceAddress,nonce^0x414C4C57UL)); p+=4;
 _pkt.payload[0]=p; _pkt.payload[1]=p-1;
}
static bool WHAT_SecuritySignedValid(uint16_t ep,uint32_t proof,uint32_t a,uint32_t b){
 return _st_SecurityHave&&(ep==_st_SecurityEpoch)&&(proof==WHAT_SecuritySign(a,b));
}
void Rx_ADOPTION_ANNOUNCE_03(WHAT_Packet _pkt,uint8_t _index){
 uint16_t oldA=(_pkt.payload[_index+3]<<8)|_pkt.payload[_index+4];
 uint16_t newA=(_pkt.payload[_index+5]<<8)|_pkt.payload[_index+6];
 uint16_t parent=(_pkt.payload[_index+7]<<8)|_pkt.payload[_index+8];
 uint16_t ep=(_pkt.payload[_index+9]<<8)|_pkt.payload[_index+10];
 uint32_t proof=WHAT_PayloadGet32(_pkt.payload,_index+11);
 WHAT_SecurityNoteEpoch(ep);
 if(!WHAT_SecuritySignedValid(ep,proof,((uint32_t)oldA<<16)|newA,((uint32_t)parent<<16)|0xAD09))return;
 _st_AliasOld=oldA; _st_AliasNew=newA; _st_AliasUntil=millis()+60000;
 bool changed=false;
 for(uint8_t i=0;i<_linkCount;i++) if(_linkEntries[i].source==oldA){_linkEntries[i].source=newA; _linkEntries[i].lastValue=0xFF; changed=true;}
 if(changed)_LinkStoreEEPROM();
 Serial.print(F("adoption ")); Serial.print(oldA,HEX); Serial.print(F(" -> ")); Serial.println(newA,HEX);
 if(mySourceAddress==0)WHAT_SecurityOnBirth(newA);
}
void Rx_ABANDON_ADDRESS_03(WHAT_Packet _pkt,uint8_t _index){
 uint16_t oldA=(_pkt.payload[_index+3]<<8)|_pkt.payload[_index+4];
 uint16_t ep=(_pkt.payload[_index+5]<<8)|_pkt.payload[_index+6];
 uint32_t proof=WHAT_PayloadGet32(_pkt.payload,_index+7);
 WHAT_SecurityNoteEpoch(ep);
 if(!WHAT_SecuritySignedValid(ep,proof,oldA,0xABAD0001UL))return;
 if(oldA!=mySourceAddress)WHAT_LinkClearSource(oldA);
 Serial.print(F("signed abandon-address ")); Serial.println(oldA,HEX);
}
void Rx_PRIVATE_READDRESS_03(WHAT_Packet _pkt,uint8_t _index){
 if((_pkt.destination!=mySourceAddress)||(_pkt.sourceaddress!=gblNetwork.parentAddress))return;
 uint32_t nonce=WHAT_PayloadGet32(_pkt.payload,_index+3);
 uint32_t wrapped=WHAT_PayloadGet32(_pkt.payload,_index+7);
 uint32_t proof=WHAT_PayloadGet32(_pkt.payload,_index+11);
 if(proof!=WHAT_Mix32(myLatchKeyNumber,wrapped,nonce^0x52454144UL))return;
 uint32_t plain=wrapped^WHAT_Mix32(myLatchKeyNumber,nonce,mySourceAddress);
 uint16_t newA=(uint16_t)(plain>>16); uint16_t latchHi=(uint16_t)plain;
 uint32_t newLatch=((uint32_t)latchHi<<16)|(uint16_t)WHAT_Mix32(myLatchKeyNumber,nonce^0x4C415443UL,newA);
 if((newA==0xFFFF)||(newA==mySourceAddress))return;
 _st_AliasOld=mySourceAddress; _st_AliasNew=newA; _st_AliasUntil=millis()+60000;
 mySourceAddress=newA; myLatchKeyNumber=newLatch; WHAT_StoreEEPROM();
 Serial.print(F("private re-address -> ")); Serial.println(newA,HEX);
}

// TOC Signed clear of a lost child slot
// SIGNED CLEAR (Gary, Dec 26, 2026): his Nov 25 rule stands - no
// button-erase, a child record leaves by verified abandon or by a
// replacement superseding it. This is the third, guarded door for
// the slot whose abandon was never heard (parent off-air): a member
// holding the security key asks the parent for a one-time nonce
// (GET_CLEAR_CHALLENGE_05), signs (parent|child, nonce) under the
// key, and the parent blanks exactly that slot if it is still lost
// (CLEAR_LOST_CHILD_0B). A spoofer without the key cannot forge the
// proof; a recorded clear cannot replay, the nonce is spent on any
// attempt. The key never leaves firmware: the configurator asks the
// bridge over serial, the bridge signs. Fail closed with no key.
// Parent-press gate (Gary, Dec 26, 2026): the clear also needs a
// physical network-button press on the PARENT within 30 s - a key
// alone (or a stolen browser session) cannot retire a slot; a
// person standing at the parent can. The challenge reply carries
// the press state so the requester waits instead of signing blind.
// After blanking, the parent broadcasts the signed ABANDON_ADDRESS
// so link tables purge the address network-wide, same as eviction.
// _st_LastButtonPressAt defined above Loop_WHAT (millis() of last press edge, 0 = never).
static bool WHAT_PressFresh(void){ return _st_LastButtonPressAt && ((uint32_t)(millis()-_st_LastButtonPressAt) <= 30000); }
static uint32_t _st_ClearNonce = 0;        // Parent side: outstanding challenge, 0 = none.
static uint16_t _st_ClearChild = 0xFFFF;   // Parent side: slot the nonce was issued for.
static uint16_t _st_ClearRequester = 0xFFFF;
static uint32_t _st_ClearExpiresAt = 0;
static uint16_t _st_ClearAskParent = 0xFFFF;  // Requester side: clear in flight.
static uint16_t _st_ClearAskChild = 0xFFFF;
static uint8_t  _st_ClearTries = 0;
static uint32_t _st_ClearRetryAt = 0;
static uint8_t WHAT_ClearLostSlot(uint16_t _child){
 for(uint8_t i=1;i<ChildMaxIndex;i++){
  if(gblNetwork.children[i].ChildAddress!=_child)continue;
  bool lost=gblNetwork.childUnproven[i]||((millis()-gblNetwork.childLastHeard[i])>(uint32_t)WHAT_CHILD_LOST_MS);
  return lost?i:0xFF;
 }
 return 0xFF;
}
void Rx_GET_CLEAR_CHALLENGE_05(WHAT_Packet _pkt,uint8_t _index){
 Serial.print(F("clear challenge heard from ")); Serial.print(_pkt.sourceaddress,HEX);
 Serial.print(F(" dst ")); Serial.print(_pkt.destination,HEX);
 Serial.print(F(" key ")); Serial.println(_st_SecurityHave?F("yes"):F("NO"));
 if(_pkt.destination!=mySourceAddress||!_st_SecurityHave)return;   // Fail closed: no key, no challenge.
 uint16_t child=(_pkt.payload[_index+3]<<8)|_pkt.payload[_index+4];
 if(WHAT_ClearLostSlot(child)==0xFF){
  Serial.print(F("clear challenge refused, slot not lost: ")); Serial.println(child,HEX);
  return;
 }
 _st_ClearNonce=WHAT_Random32(); if(!_st_ClearNonce)_st_ClearNonce=1;
 _st_ClearChild=child; _st_ClearRequester=_pkt.sourceaddress;
 _st_ClearExpiresAt=millis()+30000;
 WHAT_Packet tx; uint8_t p=WHAT_TxStart(tx,false,_pkt.sourceaddress,mySourceAddress,REPLY_CLEAR_CHALLENGE_0C,13);
 tx.payload[p++]=highByte(child); tx.payload[p++]=lowByte(child);
 tx.payload[p++]=highByte(_st_SecurityEpoch); tx.payload[p++]=lowByte(_st_SecurityEpoch);
 WHAT_PayloadPut32(tx.payload,p,_st_ClearNonce); p+=4;
 tx.payload[p++]=WHAT_PressFresh()?0:1;   // 0 = press fresh, sign now. 1 = press needed on me.
 if(!WHAT_PressFresh()){Serial.print(F("clear challenge: press needed on this parent for lost ")); Serial.println(child,HEX);}
 WHAT_TransmitPacket(tx);
}
void Rx_CLEAR_LOST_CHILD_0B(WHAT_Packet _pkt,uint8_t _index){
 if(_pkt.destination!=mySourceAddress||!_st_SecurityHave)return;
 uint16_t child=(_pkt.payload[_index+3]<<8)|_pkt.payload[_index+4];
 uint16_t ep=(_pkt.payload[_index+5]<<8)|_pkt.payload[_index+6];
 uint32_t proof=WHAT_PayloadGet32(_pkt.payload,_index+7);
 WHAT_SecurityNoteEpoch(ep);   // Newer epoch than mine: I am stale, resync - and still refuse.
 bool nonceOk=_st_ClearNonce&&(child==_st_ClearChild)&&(_pkt.sourceaddress==_st_ClearRequester)
   &&((int32_t)(millis()-_st_ClearExpiresAt)<0);
 uint32_t nonce=_st_ClearNonce;
 _st_ClearNonce=0; _st_ClearChild=0xFFFF; _st_ClearRequester=0xFFFF;   // Spent on any attempt.
 if(!nonceOk){Serial.println(F("clear refused: no live challenge")); return;}
 if(ep!=_st_SecurityEpoch){Serial.println(F("clear refused: epoch mismatch")); return;}
 if(proof!=WHAT_SecuritySign(((uint32_t)mySourceAddress<<16)|child,nonce^0x434C5252UL)){
  Serial.print(F("clear refused: bad proof for ")); Serial.println(child,HEX); return;
 }
 if(!WHAT_PressFresh()){Serial.println(F("clear refused: no parent press within 30 s")); return;}
 uint8_t slot=WHAT_ClearLostSlot(child);
 if(slot==0xFF){Serial.println(F("clear refused: slot no longer lost")); return;}
 gblNetwork.children[slot].ChildAddress=0xFFFF;
 gblNetwork.children[slot].LatchKeyValue=0xFFFFFFFF;
 gblNetwork.children[slot].RelationshipType=0;
 gblNetwork.childUnproven[slot]=false; gblNetwork.childWasLost[slot]=false;
 gblNetwork.childProofNonce[slot]=0; _st_HijackSlot[slot]=false;
 WHAT_StoreEEPROM();
 Serial.print(F("lost slot cleared by signed request: ")); Serial.println(child,HEX);
 WHAT_Packet ab; uint8_t p=WHAT_TxStart(ab,false,0xFFFF,mySourceAddress,ABANDON_ADDRESS_03,12);
 ab.payload[p++]=highByte(child); ab.payload[p++]=lowByte(child);
 ab.payload[p++]=highByte(_st_SecurityEpoch); ab.payload[p++]=lowByte(_st_SecurityEpoch);
 WHAT_PayloadPut32(ab.payload,p,WHAT_SecuritySign(child,0xABAD0001UL)); p+=4;
 WHAT_TransmitPacket(ab);
}
static void WHAT_ClearSendChallenge(void){
 WHAT_Packet tx; uint8_t p=WHAT_TxStart(tx,false,_st_ClearAskParent,mySourceAddress,GET_CLEAR_CHALLENGE_05,6);
 tx.payload[p++]=highByte(_st_ClearAskChild); tx.payload[p++]=lowByte(_st_ClearAskChild);
 WHAT_TransmitPacket(tx);
 Serial.print(F("clear challenge F26A queued to ")); Serial.print(_st_ClearAskParent,HEX);
 Serial.print(F(" try ")); Serial.println(_st_ClearTries+1);
 _st_ClearTries++; _st_ClearRetryAt=millis()+3000;
}
bool WHAT_SecurityClearLostChild(uint16_t _parent,uint16_t _child){
 if(!_st_SecurityHave){Serial.println(F("clear not sent: no security key")); return false;}
 _st_ClearAskParent=_parent; _st_ClearAskChild=_child; _st_ClearTries=0;
 WHAT_ClearSendChallenge();
 Serial.print(F("clear challenge asked of ")); Serial.print(_parent,HEX);
 Serial.print(F(" for lost ")); Serial.println(_child,HEX);
 return true;
}
void Rx_REPLY_CLEAR_CHALLENGE_0C(WHAT_Packet _pkt,uint8_t _index){
 if(_pkt.destination!=mySourceAddress||_st_ClearAskParent==0xFFFF)return;
 if(_pkt.sourceaddress!=_st_ClearAskParent)return;
 uint16_t child=(_pkt.payload[_index+3]<<8)|_pkt.payload[_index+4];
 if(child!=_st_ClearAskChild)return;
 uint16_t ep=(_pkt.payload[_index+5]<<8)|_pkt.payload[_index+6];
 uint32_t nonce=WHAT_PayloadGet32(_pkt.payload,_index+7);
 uint8_t status=_pkt.payload[_index+11];
 if(status==1){
  // Parent-press gate: a human must press the parent's network
  // button. Keep re-asking on the retry clock (up to ~36 s) so
  // click-then-press works; nonce is re-issued each ask.
  Serial.print(F("clear: press the network button on parent ")); Serial.print(_st_ClearAskParent,HEX);
  Serial.println(F(" now (30 s gate)"));
  _st_ClearRetryAt=millis()+3000;
  return;
 }
 if((int16_t)(ep-_st_SecurityEpoch)>0){
  // I missed a rotation: resync from my parent, then re-ask. The
  // retry clock carries the second try; signing stale would fail.
  Serial.println(F("clear: my epoch is stale - resync before signing"));
  WHAT_SecurityRequestResync();
  _st_ClearRetryAt=millis()+2000;
  return;
 }
 if(ep!=_st_SecurityEpoch){   // Parent is stale; its own clear handler will note my epoch and resync.
  Serial.println(F("clear: parent epoch is stale - not signing"));
  _st_ClearAskParent=0xFFFF; _st_ClearAskChild=0xFFFF;
  return;
 }
 WHAT_Packet tx; uint8_t p=WHAT_TxStart(tx,false,_st_ClearAskParent,mySourceAddress,CLEAR_LOST_CHILD_0B,12);
 tx.payload[p++]=highByte(child); tx.payload[p++]=lowByte(child);
 tx.payload[p++]=highByte(_st_SecurityEpoch); tx.payload[p++]=lowByte(_st_SecurityEpoch);
 WHAT_PayloadPut32(tx.payload,p,WHAT_SecuritySign(((uint32_t)_st_ClearAskParent<<16)|child,nonce^0x434C5252UL)); p+=4;
 WHAT_TransmitPacket(tx);
 Serial.print(F("signed clear sent for lost ")); Serial.println(child,HEX);
 _st_ClearAskParent=0xFFFF; _st_ClearAskChild=0xFFFF;
}
void WHAT_ClearHouseKeeping(void){
 if(_st_ClearAskParent==0xFFFF)return;
 if((int32_t)(millis()-_st_ClearRetryAt)<0)return;
 if(_st_ClearTries>=12){
  Serial.println(F("clear gave up: no reply / no parent press in window"));
  _st_ClearAskParent=0xFFFF; _st_ClearAskChild=0xFFFF;
  return;
 }
 WHAT_ClearSendChallenge();
}
static void WHAT_SecurityBroadcastAdoption(uint16_t oldA,uint16_t newA){
 WHAT_Packet tx; uint8_t p=WHAT_TxStart(tx,false,0xFFFF,mySourceAddress,ADOPTION_ANNOUNCE_03,16);
 tx.payload[p++]=highByte(oldA);tx.payload[p++]=lowByte(oldA);tx.payload[p++]=highByte(newA);tx.payload[p++]=lowByte(newA);
 tx.payload[p++]=highByte(mySourceAddress);tx.payload[p++]=lowByte(mySourceAddress);
 tx.payload[p++]=highByte(_st_SecurityEpoch);tx.payload[p++]=lowByte(_st_SecurityEpoch);
 WHAT_PayloadPut32(tx.payload,p,WHAT_SecuritySign(((uint32_t)oldA<<16)|newA,((uint32_t)mySourceAddress<<16)|0xAD09));p+=4;
 WHAT_TransmitPacket(tx);
 WHAT_Packet ab; p=WHAT_TxStart(ab,false,0xFFFF,mySourceAddress,ABANDON_ADDRESS_03,12);
 ab.payload[p++]=highByte(oldA);ab.payload[p++]=lowByte(oldA);
 ab.payload[p++]=highByte(_st_SecurityEpoch);ab.payload[p++]=lowByte(_st_SecurityEpoch);
 WHAT_PayloadPut32(ab.payload,p,WHAT_SecuritySign(oldA,0xABAD0001UL));p+=4;
 WHAT_TransmitPacket(ab);
}
void WHAT_SecurityEvictChild(uint8_t slot){
 if(!_st_SecurityHave||slot<1||slot>=ChildMaxIndex)return;
 uint16_t oldA=gblNetwork.children[slot].ChildAddress; uint32_t oldLatch=gblNetwork.children[slot].LatchKeyValue;
 uint8_t blank=0xFF; for(uint8_t i=1;i<ChildMaxIndex;i++)if(gblNetwork.children[i].ChildAddress==0xFFFF){blank=i;break;}
 if(blank==0xFF){WHAT_SecurityBroadcastAdoption(oldA,oldA);return;}
 uint8_t depth=0; uint16_t path=mySourceAddress&0x0FFF;
 if(path&0x0F00)depth=3; else if(path&0x00F0)depth=2; else if(path&0x000F)depth=1;
 uint16_t newA=(mySourceAddress&0xF000)|path|((uint16_t)blank<<(depth*4));
 uint32_t nonce=WHAT_Random32();
 uint16_t latchHi=(uint16_t)(WHAT_Random32()>>16);
 uint32_t newLatch=((uint32_t)latchHi<<16)|(uint16_t)WHAT_Mix32(oldLatch,nonce^0x4C415443UL,newA);
 uint32_t plain=((uint32_t)newA<<16)|latchHi;
 uint32_t wrapped=plain^WHAT_Mix32(oldLatch,nonce,oldA);
 WHAT_Packet tx; uint8_t p=WHAT_TxStart(tx,false,oldA,mySourceAddress,PRIVATE_READDRESS_03,16);
 WHAT_PayloadPut32(tx.payload,p,nonce);p+=4; WHAT_PayloadPut32(tx.payload,p,wrapped);p+=4;
 WHAT_PayloadPut32(tx.payload,p,WHAT_Mix32(oldLatch,wrapped,nonce^0x52454144UL));p+=4;
 WHAT_TransmitPacket(tx);
 gblNetwork.children[blank]=gblNetwork.children[slot];
 gblNetwork.children[blank].ChildAddress=newA; gblNetwork.children[blank].LatchKeyValue=newLatch;
 gblNetwork.childLastHeard[blank]=millis(); gblNetwork.childUnproven[blank]=false; gblNetwork.childWasLost[blank]=false;
 gblNetwork.children[slot].ChildAddress=0xFFFF; gblNetwork.children[slot].LatchKeyValue=0xFFFFFFFF;
 _st_HijackSlot[slot]=false; WHAT_StoreEEPROM();
 WHAT_SecurityBroadcastAdoption(oldA,newA);
 if(mySourceAddress==0)WHAT_SecurityOnBirth(newA);
 else _st_SecurityDistributeAt=millis()+1500;
 Serial.print(F("evict/re-address "));Serial.print(oldA,HEX);Serial.print(F(" -> "));Serial.println(newA,HEX);
}

// FRAUD DETECTION slice 1 (Gary, Dec 14, 2026): a device that sees a
// message it did not send, wearing its own source address, alerts the
// network. Tx-history ring of payload hashes; forwarded packets enter
// history through WHAT_TransmitPacket too, so a repeater never
// false-fires on its own repeats.
static uint32_t _st_TxHistory[16];
static uint8_t _st_TxHistoryIndex = 0;
static uint32_t _st_LastHijackAlert = 0;
static uint32_t WHAT_PacketHash(WHAT_Packet &_pkt)
{
  uint32_t _h = WHAT_Mix32(0x57484154UL, _pkt.destination, _pkt.payload[0]);
  uint8_t _len = _pkt.payload[0];
  if (_len > 48) _len = 48;
  for (uint8_t _i = 1; _i < _len; _i++) _h = WHAT_Mix32(_h, _pkt.payload[_i], _i);
  return _h;
}
// TOC Handle the recieve payload
void WHAT_PayloadHandler(void)
{// The PANID, SOURCE and DESTINATION have been verified that this routine
 //   is permitted to sift through the payload and act upon the MIDs
 //   this works on the global variable gblQueues.rxPacket that is buffered seperately.
 //   MIDs are compared to the registered list and when matches are found, callbacks are executed.
 
     uint8_t _length = gblQueues.rxPacket.payload[0];  // Total payload length.
    // Fraud detection: own-address traffic I did not send.
    if ((mySourceAddress < 0xFFFF) && (gblQueues.rxPacket.sourceaddress == mySourceAddress))
    {
      uint32_t _h = WHAT_PacketHash(gblQueues.rxPacket);
      bool _mine = false;
      for (uint8_t _i = 0; _i < 16; _i++) if (_st_TxHistory[_i] == _h) _mine = true;
      if (!_mine && (millis() - _st_LastHijackAlert > 30000))
      {
        _st_LastHijackAlert = millis();
        Serial.println(F("SECURITY BREACH: message from my address that I did not send (hijack/duplicate)"));
        WHAT_Packet _alert;
        _alert.pan_id = gblNetwork.panID;
        _alert.destination = 0xFFFF;
        _alert.sourceaddress = mySourceAddress;
        uint8_t _ai = 0;
        _alert.payload[_ai++] = 5;
        _alert.payload[_ai++] = 4;
        _alert.payload[_ai++] = highByte(Security_Breach_04);
        _alert.payload[_ai++] = lowByte(Security_Breach_04);
        _alert.payload[_ai++] = SB_HIJACK;
        WHAT_TransmitPacket(_alert);
      }
    }
    if (!WHAT_CounterFresh(gblQueues.rxPacket)) return;  // ROLLING COUNTER: copy/stale replay - liveness and repeat already counted it.
    //Serial.print("Rx payload size:");Serial.println(_length);
    uint8_t _index = 1;
    while (_index < (_length - 1))
    { // Read the first command from the packet.
      uint8_t _NumBytes = gblQueues.rxPacket.payload[_index];  // each command starts with its total data length.
      if (_NumBytes < 2) { Serial.println(F("Rx: zero/short block length - packet dropped")); break; }   // A 0 length would spin this loop forever; skip the packet whole.
      //Serial.print("_NumBytes:");Serial.println(_NumBytes);
      //uint16_t _thisMessageID = (gblQueues.rxPacket.payload[_index + 1] *0x100) + gblQueues.rxPacket.payload[_index + 2]; // Message IDs uniquely identify message contents
      uint16_t _thisMessageID = gblQueues.rxPacket.payload[_index + 1]; // Message IDs uniquely identify message contents
      // ESCAPE LAW (Gary, Dec 28, 2026): a command byte greater than
      // 0xEF means another command byte follows - F0/F1/F2/F3/FA/FB/FE
      // page commands dispatch here as 2-byte MIDs. A further escaped
      // byte has no registry seat yet and its block is skipped whole
      // by the block-length advance below, never misread as data.
      if (_thisMessageID > 0xEF) {
        _thisMessageID = _thisMessageID * 0x100 + gblQueues.rxPacket.payload[_index + 2];
      }
      // Library registry first (MAC/beacon/data decode/directed
      // service; handlers self-gate member/destination/broadcast).
      // No library seat + addressed to me + member = app directed
      // registry, explicit registration only (default deny).
      {
        bool _handled = false;
        for (uint8_t _i = 0; _i < gblRegistry.index; _i++)
          if (gblRegistry.message[_i].MessageID == _thisMessageID)
          { (*gblRegistry.message[_i].callback)(gblQueues.rxPacket, _index); _handled = true; }
        if (!_handled && (gblNetwork.panID != 0xFFFF) &&
            (gblQueues.rxPacket.destination == mySourceAddress) && (_appRegistry != NULL))
          for (uint8_t _i = 0; _i < _appRegistryEntries; _i++)
            if ((_appRegistry[_i].type == WHAT_MSG_DIRECTED) && (_appRegistry[_i].MessageID == _thisMessageID) && (_appRegistry[_i].callback != NULL))
              (*_appRegistry[_i].callback)(gblQueues.rxPacket, _index);
      }
      _index += (_NumBytes); // Move the index to the next message (if there is one)
      //Serial.print("_index:");Serial.println(_index);
    } // End While Index<length
}


// *************************************************************************
// *************************************************************************
void  WHATHouseKeeping(void)
{
  WHAT_SecurityHouseKeeping();
  if(mySourceAddress < 0xFFFF)
  {
   // This device has been assigned a souce address, so is part of a network.
   // Items here can be done as routine maintainence
  // TOC Check if the network is alive and give its status to the network status and light.
     if( gbl_t_NetworkAlive <= millis())   // This is reset in     // TOC Recieve MRF24J buffer
     {
       gbl_t_NetworkAlive = millis() + GLB_T_NETWORKALIVE_RESET; // go aheand and reset the counter here so this check is done less often.
       f_gbl_t_NetworkAlive = false;      // Flag that no other network nodes have been seen
      }
  // TOC Liveness heartbeat (STEP 1, Nov 24, 2026)
  // If this device has transmitted nothing for a full heartbeat interval, say
  // so - one tiny broadcast. This guarantees every member is heard from at
  // least once per interval, so another device's silence always means it is
  // gone or out of range, never merely quiet. WHAT_TransmitPacket re-arms the
  // deadline, including for this heartbeat itself.
     if( gbl_t_NextHeartbeat <= millis())
     {
        WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
        _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
        _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
        _WHAT_Tx_Packet.destination = 0xFFFF;   // Send this to all devices.
        _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source address of this device.
        uint8_t _index = 0;
        _WHAT_Tx_Packet.payload[_index++] = 4; //Total payload length (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = 3; //MID length (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = highByte(NETWORK_HEARTBEAT_03);
        _WHAT_Tx_Packet.payload[_index++] = lowByte(NETWORK_HEARTBEAT_03);
        WHAT_TransmitPacket(_WHAT_Tx_Packet);
     }
  // TOC Lost-child watch (PROPOSED, Nov 25, 2026)
  // Keep the mailbox's lost indication current: the indicated child (worst
  // first - see WHAT_IndicatedLostChild) and whether any child is lost at
  // all. The WHAT_NET_ALIVE state blinks the light YELLOW while a child is
  // lost - the Amber alert (Gary, Nov 28, 2026; RED before Nov 29, 2026) -
  // indication only; no button act follows from it (Gary's ruling,
  // Nov 25, 2026). A child heard again no longer clears its own flag here:
  // since the return proof build (Nov 29, 2026) it must first prove it
  // holds the slot's latchkey - the challenge engine runs just below. Its
  // record was never erased either way.
     {
       static uint16_t _st_lastLostAddress = 0xFFFF;  // For a one-time serial note when the indicated child changes.
       uint8_t _lostSlot = WHAT_IndicatedLostChild();
       gblMailbox.childLost = (_lostSlot != 0xFF);
       gblMailbox.childLostAddress = gblMailbox.childLost ? gblNetwork.children[_lostSlot].ChildAddress : 0xFFFF;
       if (gblMailbox.childLostAddress != _st_lastLostAddress)
       {
         _st_lastLostAddress = gblMailbox.childLostAddress;
         #ifdef CHILD_MONITOR
         if (gblMailbox.childLost)
         {
           WHAT_MonHex(F("child lost "), gblMailbox.childLostAddress);
         }
         #endif
       }
     }

  // TOC Proof: parent challenges a returning child
  // RETURN PROOF (Nov 29, 2026): when a child that was lost is heard again,
  // it is not simply back (the pre-proof behavior): the parent challenges it
  // to prove it holds the slot's latchkey, and the child counts as lost
  // (Amber) until the proof verifies. This is what stops a replaced original
  // from silently resuming its old address - its latchkey no longer matches
  // the slot, so its proofs fail, while the replacement's verify. Detection
  // here is only the trigger; the proof is the verdict. The trigger is
  // return-from-lost only (Gary's rule): a parent that rebooted has seen no
  // loss - its restored children sit inside their boot grace, unchallenged.
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress == 0xFFFF) continue;
    bool _fresh = ((uint32_t)(millis() - gblNetwork.childLastHeard[_i]) <= (uint32_t)WHAT_CHILD_LOST_MS);
    if (!_fresh)
    {
      gblNetwork.childWasLost[_i] = true;   // Observed lost: arm the return challenge.
      continue;
    }
    if (gblNetwork.childWasLost[_i] && !gblNetwork.childUnproven[_i])
    { // Heard again after a loss: challenge before counting it as back.
      gblNetwork.childWasLost[_i] = false;
      gblNetwork.childUnproven[_i] = true;
      gblNetwork.childProofNonce[_i] = 0;   // Force a fresh challenge below.
      gblNetwork.childProofSentAt[_i] = 0;
    }
    if (gblNetwork.childUnproven[_i] && (gblNetwork.childProofNonce[_i] == 0 || (uint32_t)(millis() - gblNetwork.childProofSentAt[_i]) >= (uint32_t)WHAT_PROOF_RETRY_MS))
    { // No challenge outstanding, or the last one went unanswered: (re-)challenge with a fresh nonce.
      gblNetwork.childProofNonce[_i] = WHAT_Random32();
      if (gblNetwork.childProofNonce[_i] == 0) gblNetwork.childProofNonce[_i] = 1;  // 0 means "none outstanding".
      gblNetwork.childProofSentAt[_i] = millis();
      WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
      uint8_t _pIndex = WHAT_TxStart(_WHAT_Tx_Packet, false, gblNetwork.children[_i].ChildAddress, mySourceAddress, REQUEST_PROOF_03, 8);   // Directed to the returning child.
      WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, gblNetwork.childProofNonce[_i]); _pIndex += 4;
      WHAT_TransmitPacket(_WHAT_Tx_Packet);
      #if defined(CHILD_MONITOR) || defined(PROOF_MONITOR)
      WHAT_MonHex(F("proof challenge "), gblNetwork.children[_i].ChildAddress);
      #endif
    }
  }
  // RETURN PROOF (Nov 29, 2026): child side - a rejection strike against my
  // last answer expires if the parent stays silent past the reject window
  // (an unsatisfied parent re-challenges within WHAT_PROOF_RETRY_MS, so
  // silence past the window means my answer was accepted).
  if (gblNetwork.proofRejectCount > 0 && (uint32_t)(millis() - gblNetwork.proofAnsweredAt) >= (uint32_t)WHAT_PROOF_REJECT_WINDOW_MS)
  {
    gblNetwork.proofRejectCount = 0;
  }

  // TOC Parent watch (Silver)
  // SILVER (Dec 3, 2026, Gary): the mirror of the lost-child watch above - a
  // member watches its PARENT the way a parent watches its children. Silence
  // from the parent past WHAT_PARENT_LOST_MS raises Silver (the mailbox flag
  // the NET_ALIVE state blinks WHITE, outranking Amber - Gary's priority,
  // Dec 3, 2026: losing a parent is more detrimental than losing a child,
  // and the blinking unit points at where the trouble is). A parent heard
  // again is NOT simply back: the claimant must prove it holds the latchkey
  // we share (child-challenges-parent - the return proof aimed upward), and
  // until the proof verifies this device is an ORPHAN: it keeps its address,
  // its children and its local work, and trusts no claimant at the parent's
  // address. Detection here is only the trigger; the proof is the verdict -
  // the same split as the child watch. The founder has no parent to lose
  // (its OWN address is 0 - see the ADDRESS-0 TRAP note at the parent
  // stamp in RX_WHAT: a member whose parent IS the founder has parent
  // address 0 and DOES have a parent to lose), and a preemie (0xFFFF)
  // has no parent yet.
  if ((mySourceAddress != 0) && (gblNetwork.parentAddress != 0xFFFF))
  {
    bool _parentFresh = ((uint32_t)(millis() - gblNetwork.parentLastHeardAt) <= (uint32_t)WHAT_PARENT_LOST_MS);
    if (!_parentFresh && !gblNetwork.parentLost)
    {
      gblNetwork.parentLost = true;   // Observed lost: Silver raises, and the return challenge is armed.
      #ifdef PROOF_MONITOR
      WHAT_MonHex(F("parent lost "), gblNetwork.parentAddress);
      #endif
    }
    if (gblNetwork.parentLost && _parentFresh && !gblNetwork.parentUnproven)
    { // Heard again after a loss: challenge before counting it as back.
      gblNetwork.parentUnproven = true;
      gblNetwork.parentProofNonce = 0;   // Force a fresh challenge below.
      gblNetwork.parentProofSentAt = 0;
    }
    if (gblNetwork.parentUnproven && ((gblNetwork.parentProofNonce == 0 && gblNetwork.parentProofSentAt == 0) || (uint32_t)(millis() - gblNetwork.parentProofSentAt) >= (uint32_t)WHAT_PROOF_RETRY_MS))
    { // First challenge of an armed return, or the last attempt has had its full retry interval. (Re-)challenge with a fresh nonce:
      gblNetwork.parentProofNonce = WHAT_Random32();
      if (gblNetwork.parentProofNonce == 0) gblNetwork.parentProofNonce = 1;  // 0 means "none outstanding".
      gblNetwork.parentProofSentAt = millis();
      WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
      uint8_t _pIndex = WHAT_TxStart(_WHAT_Tx_Packet, false, gblNetwork.parentAddress, mySourceAddress, REQUEST_PROOF_03, 8);   // Directed to the claimant at my parent's address.
      WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, gblNetwork.parentProofNonce); _pIndex += 4;
      WHAT_TransmitPacket(_WHAT_Tx_Packet);
      #ifdef PROOF_MONITOR
      WHAT_MonHex(F("parent challenge "), gblNetwork.parentAddress);
      #endif
    }
    gblMailbox.parentLost = (gblNetwork.parentLost || gblNetwork.parentUnproven);
  }
  else
  {
    gblMailbox.parentLost = false;
  }
  }
}

// *************************************************************************
// *************************************************************************
// TOC  Register WHAT messages for reception
uint8_t RegisterWHATMessage (uint16_t _MessageID, void(*callback)(WHAT_Packet , uint8_t))
{
  if(gblRegistry.index>=NUM_MAX_MESSAGE_REGISTRATIONS)
  {Serial.println(F("Message Reception buffer Overflow.  Some messages may not be recieved."));
   return 0xFF;}  // HARDENED (Dec 7, 2026; carried into the RCFL rebuild Dec 8, 2026 as step 1): the overflow path used to write past the array anyway; refuse the registration instead.
  uint8_t ret = gblRegistry.index; // this is the table entry index for THIS message.  This allows entries to be changed.
  gblRegistry.message[gblRegistry.index].type = WHAT_MessageTypeOf(_MessageID);
  gblRegistry.message[gblRegistry.index].MessageID = _MessageID;
  gblRegistry.message[gblRegistry.index].callback = callback;    // Function to be called if this message arrives.
  gblRegistry.index++;
  return ret;
}

// *************************************************************************
// TOC Put new message into buffer
// Packet builder (Gary, Dec 23, 2026): see WHAT.h. Legacy MIDs
// (<0xF0) are one byte; modern MIDs are two. Block = [len][MID][data].
void WHAT_TxBegin(WHAT_Packet &_pkt, uint16_t _destination)
{
  _pkt.pan_id = gblNetwork.panID;
  _pkt.destination = _destination;
  _pkt.sourceaddress = mySourceAddress;
  _pkt.payload[0] = 1;   // length byte counts itself
}
bool WHAT_TxAddBlock(WHAT_Packet &_pkt, uint16_t _mid, const uint8_t *_data, uint8_t _dataLen)
{
  uint8_t _midBytes = (_mid > 0xEF) ? 2 : 1;
  uint8_t _blockLen = 1 + _midBytes + _dataLen;
  uint8_t _used = _pkt.payload[0];
  // Reserve the rolling-counter block so freshness rides - except
  // a single block that fills the packet alone (24-char text reply
  // block is 30 bytes; 1 + 30 + 5 counter > 32): it goes out
  // counterless rather than truncated/refused (Gary, Dec 31, 2026).
  // WHAT_CounterStamp already skips packets with no room.
  if (_used < 1 || ((uint16_t)_used + _blockLen + WHAT_COUNTER_BLOCK_BYTES > NUM_PAYLOAD_BYTES &&
                    !((_used == 1) && ((uint16_t)_used + _blockLen <= NUM_PAYLOAD_BYTES))))
    return false;
  uint8_t _i = _used;
  _pkt.payload[_i++] = _blockLen;
  if (_midBytes == 2) _pkt.payload[_i++] = highByte(_mid);
  _pkt.payload[_i++] = lowByte(_mid);
  for (uint8_t _d = 0; _d < _dataLen; _d++) _pkt.payload[_i++] = _data[_d];
  _pkt.payload[0] = _i;
  return true;
}
bool WHAT_TxAddByteBlock(WHAT_Packet &_pkt, uint16_t _mid, uint8_t _b0, uint8_t _b1)
{
  uint8_t _data[2] = { _b0, _b1 };
  return WHAT_TxAddBlock(_pkt, _mid, _data, 2);
}

// App pre-buffers (Gary, Dec 23, 2026): see WHAT.h.
static WHAT_Packet _preBroadcast;
static WHAT_Packet _preDirected;
static bool _preBroadcastOpen = false;
static bool _preDirectedOpen = false;
static unsigned long _lastAppSendMs = 0;
#define WHAT_APP_PACING_MS 10UL   // Gary's J1939 rule, Dec 23, 2026
static void WHAT_PreSend(WHAT_Packet &_pkt, bool &_open)
{
  if (!_open || _pkt.payload[0] <= 1) { _open = false; return; }
  WHAT_TransmitPacket(_pkt);
  _lastAppSendMs = millis();
  _open = false;
}
void WHAT_TxFlush(void)
{
  WHAT_PreSend(_preDirected, _preDirectedOpen);    // directed first
  WHAT_PreSend(_preBroadcast, _preBroadcastOpen);
}
static void WHAT_PreAdd(WHAT_Packet &_pkt, bool &_open, uint16_t _destination,
                        uint16_t _mid, const uint8_t *_data, uint8_t _dataLen)
{
  if (!_open) { WHAT_TxBegin(_pkt, _destination); _open = true; }
  if (!WHAT_TxAddBlock(_pkt, _mid, _data, _dataLen))
  {
    WHAT_PreSend(_pkt, _open);                     // cram where it fits: next message
    WHAT_TxBegin(_pkt, _destination); _open = true;
    WHAT_TxAddBlock(_pkt, _mid, _data, _dataLen);  // single oversize block: guard refuses at TX
  }
}
void WHAT_TxAddBroadcast(uint16_t _mid, const uint8_t *_data, uint8_t _dataLen)
{
  WHAT_PreAdd(_preBroadcast, _preBroadcastOpen, 0xFFFF, _mid, _data, _dataLen);
}
void WHAT_TxAddBroadcastByte(uint16_t _mid, uint8_t _b0, uint8_t _b1)
{
  uint8_t _data[2] = { _b0, _b1 };
  WHAT_TxAddBroadcast(_mid, _data, 2);
}
void WHAT_TxAddDirected(uint16_t _destination, uint16_t _mid, const uint8_t *_data, uint8_t _dataLen)
{
  if (_preDirectedOpen && _preDirected.destination != _destination)
    WHAT_PreSend(_preDirected, _preDirectedOpen);  // destination change flushes
  WHAT_PreAdd(_preDirected, _preDirectedOpen, _destination, _mid, _data, _dataLen);
}
void WHAT_TxAddDirectedByte(uint16_t _destination, uint16_t _mid, uint8_t _b0, uint8_t _b1)
{
  uint8_t _data[2] = { _b0, _b1 };
  WHAT_TxAddDirected(_destination, _mid, _data, 2);
}
// Loop drain: paced 10 ms, directed first. MAC sends bypass this
// entirely (immediate queue), so rituals never wait behind app data.
void WHAT_PreBufferDrain(void)
{
  if (!_preDirectedOpen && !_preBroadcastOpen) return;
  if (millis() - _lastAppSendMs < WHAT_APP_PACING_MS) return;
  if (_preDirectedOpen) WHAT_PreSend(_preDirected, _preDirectedOpen);
  else WHAT_PreSend(_preBroadcast, _preBroadcastOpen);
}

void WHAT_TransmitPacket (WHAT_Packet _WHAT_Tx_Packet)
{
  // Length guard (Gary, Dec 23, 2026): a hand-packed packet whose
  // length byte exceeds the payload limit is refused loudly, never
  // sent as garbage. The builder above makes this unreachable for
  // apps that use it; this net catches the rest.
  if (_WHAT_Tx_Packet.payload[0] > NUM_PAYLOAD_BYTES)
  {
    Serial.print(F("TX REFUSED: payload length "));
    Serial.print(_WHAT_Tx_Packet.payload[0]);
    Serial.print(F(" > "));
    Serial.println(NUM_PAYLOAD_BYTES);
    return;
  }
  // STEP 1 (Nov 24, 2026): every transmission re-arms the heartbeat deadline -
  // the heartbeat only fires if a full interval passes with NO transmission.
  // The per-device jitter (from the low nibble of the source address) keeps a
  // fleet of quiet devices from synchronizing their heartbeats into collisions.
  gbl_t_NextHeartbeat = millis() + WHAT_HEARTBEAT_INTERVAL_MS + ((_WHAT_Tx_Packet.sourceaddress & 0x0F) * 173) % 1000;
  WHAT_CounterStamp(_WHAT_Tx_Packet);  // ROLLING COUNTER: stamp originated packets before hashing/queueing; repeats pass through verbatim.
  if (_WHAT_Tx_Packet.sourceaddress == mySourceAddress)
  {
    _st_TxHistory[_st_TxHistoryIndex] = WHAT_PacketHash(_WHAT_Tx_Packet);
    _st_TxHistoryIndex = (_st_TxHistoryIndex + 1) & 0x0F;
  }
  // the transmit packet is placed in the buffer to be transmitted.
      gblQueues.tx[gblQueues.txPendIndex] = _WHAT_Tx_Packet;
      gblQueues.txPendIndex++; 
      if(gblQueues.txPendIndex >= TX_BUFFER_DEPTH) 
      {
        gblQueues.txPendIndex=0;
      }
      //Serial.println(gblQueues.txPendIndex);
      //Tx_What_Que(); // go ahead and try to send it now.

  //Mrf24j_Write(MRF24J_TXNCON, MRF24J_TXNTRIG);  // Transmit the packet
  //Serial.println(Mrf24j_Read(MRF24J_TXSTAT),BIN);
}
// *************************************************************************
// TOC EEPROM initialization
#define EEPROM_USED_FLAG_LOCATION EEPROM_WHAT_LOCATION
// I moved this to the main page so it is easier to edit.  //#define USED_EEPROM_VALUE 0x7A    // This value is stored in EEPROM_USED_FLAG_LOCATION to show this is not a fresh installation. 
#define EEPROM_myPANIDL_LOCATION  EEPROM_USED_FLAG_LOCATION + 1
#define EEPROM_myPANIDH_LOCATION  EEPROM_myPANIDL_LOCATION + 1
#define EEPROM_mySourceAddressL_LOCATION  EEPROM_myPANIDH_LOCATION + 1
#define EEPROM_mySourceAddressH_LOCATION  EEPROM_mySourceAddressL_LOCATION + 1
#define EEPROM_myParentAddressL_LOCATION  EEPROM_mySourceAddressH_LOCATION + 1
#define EEPROM_myParentAddressH_LOCATION  EEPROM_myParentAddressL_LOCATION + 1
#define EEPROM_myLatchKeyNumberL_LOCATION  EEPROM_myParentAddressH_LOCATION + 1
#define EEPROM_myLatchKeyNumberH_LOCATION  EEPROM_myLatchKeyNumberL_LOCATION + 1
#define EEPROM_myLatchKeyNumberXL_LOCATION  EEPROM_myLatchKeyNumberH_LOCATION + 1
#define EEPROM_myLatchKeyNumberXH_LOCATION  EEPROM_myLatchKeyNumberXL_LOCATION + 1
#define EEPROM_preemie_State_LOCATION EEPROM_myLatchKeyNumberXH_LOCATION + 1
#define _EEPROM_Child_LOCATION (EEPROM_preemie_State_LOCATION + 1)
// STEP 1 fix (Nov 24, 2026): this used to be _EEPROM_Child_LOCATION + 1 - an
// address INSIDE the child records, harmless only because the FullLink code
// that uses it is compiled out. The link table belongs AFTER the child table:
// the store routine writes 14 records (indices 1..14) of 7 bytes each
// (2 address + 4 latchkey + 1 relation) = 98 bytes (REBUILD step 2a, Dec 8, 2026: Security field removed from the child record). If the child
// record layout ever changes size, this number must change with it.
#define EEPROM_LINK_LOCATION (_EEPROM_Child_LOCATION + 98)   // == WHAT_EEPROM_LINK_LOCATION (0x74) in WHAT.h - the app link table block, reserved in the library map (experiment Dec 12, 2026).
// LINK TABLE EEPROM MAP: the block at EEPROM_LINK_LOCATION (0x74) is
// the RETIRED legacy table area, kept reserved so the whoami block
// after it never moves. The active endpoint-command table (header +
// 32 x 8-byte entries) lives at 0x200 (WHAT_EEPROM_LINK_LOCATION in
// WHAT.h, Dec 28, 2026); old-format tables clear stale at boot. NOTE: the
// send-counter block once planned at 0xB0 now falls INSIDE this span -
// it must be placed after the WHOAMI block (EEPROM_WHOAMI_LOCATION + 27).
// IDENTITY (Dec 1, 2026; rebuild step 2b, Dec 8, 2026): the WHOAMI block sits
// right after the link table: 2 magic bytes ('W','1') + 25 name bytes (24 + 0) =
// 27 bytes, EEPROM_WHOAMI_LOCATION..+26 (0xE6..0x100 with the current layout).
#define EEPROM_WHOAMI_LOCATION (EEPROM_LINK_LOCATION + 114)

void  WHAT_EEPROM(void)
{
  uint8_t _temp = EEPROM.read(EEPROM_USED_FLAG_LOCATION);
    //for(uint8_t _i=EEPROM_USED_FLAG_LOCATION;_i<255;_i++)
    //{ // recover index 0 to the end, even though index 0 actually is used for this device.
    //  Serial.print(EEPROM.read(_i++),HEX);Serial.print("\t");
    //}
    //Serial.print("\n");

  if (_temp == USED_EEPROM_VALUE)
  {
// TOC EEPROM retrieval
    #ifdef CHILD_VERBOSE
    Serial.println(F("EEPROM restore"));
    #endif
    // Values have already been saved and updated in EEPROM.
    // Retrieve the EEPROM values to be used instead of default values
    gblNetwork.panID = EEPROM.read(EEPROM_myPANIDL_LOCATION) + (EEPROM.read(EEPROM_myPANIDH_LOCATION) * 0x100);
    //Serial.print(F("EE read gblNetwork.panID:0x"));Serial.println(gblNetwork.panID,HEX);
    mySourceAddress = EEPROM.read(EEPROM_mySourceAddressL_LOCATION) + (EEPROM.read(EEPROM_mySourceAddressH_LOCATION) * 0x100);
    //Serial.print(F("EE read mySourceAddress:0x"));Serial.println(mySourceAddress,HEX);
    gblNetwork.parentAddress = EEPROM.read(EEPROM_myParentAddressL_LOCATION) + (EEPROM.read(EEPROM_myParentAddressH_LOCATION) * 0x100);
    //Serial.print(F("EE read gblNetwork.parentAddress:0x"));Serial.println(gblNetwork.parentAddress,HEX);
    myLatchKeyNumber = (uint32_t)EEPROM.read(EEPROM_myLatchKeyNumberL_LOCATION) + ((uint32_t)EEPROM.read(EEPROM_myLatchKeyNumberH_LOCATION) * 0x100UL) + ((uint32_t)EEPROM.read(EEPROM_myLatchKeyNumberXL_LOCATION) * 0x10000UL) + ((uint32_t)EEPROM.read(EEPROM_myLatchKeyNumberXH_LOCATION) * 0x1000000UL);  // 32-bit since STEP 1 (Nov 24, 2026)
    //Serial.print(F("EE read myLatchKeyNumber:0x"));Serial.println(myLatchKeyNumber,HEX);
      /* EEPROM.get( eeAddress, f ) for TEENSY!!!! */ 
      /* but this is listed in another example   value = EEPROM.read(address);  */
  
    gblMailbox.networkState = (WHAT_State)EEPROM.read(EEPROM_preemie_State_LOCATION);
    //uint8_t temp = EEPROM.read(EEPROM_preemie_State_LOCATION);
    //gblMailbox.networkState = (en_preemie_states)(temp);

    // (Experiment Dec 12, 2026: the link entry table loads in the
    // app - App_LinkLoadEEPROM() after WHAT_begin().)
    //Serial.print(F("EE read gblMailbox.networkState:0x"));Serial.println(gblMailbox.networkState);
    // reload all child addresses:
    uint8_t _EEPROM_Child_Location = _EEPROM_Child_LOCATION;
    for(uint8_t _i=1;_i<ChildMaxIndex;_i++)
    { // recover index 0 to the end, even though index 0 actually is used for this device.
      gblNetwork.children[_i].ChildAddress = EEPROM.read(_EEPROM_Child_Location++) + (EEPROM.read(_EEPROM_Child_Location++) * 0x100);
      { // 32-bit latchkey since STEP 1 (Nov 24, 2026) - read byte-by-byte in a loop (the running EEPROM index must only advance once per statement; the multi-read expressions used elsewhere in this function are unsequenced for more than two reads).
        uint32_t _v = 0;
        for(uint8_t _b=0;_b<4;_b++){ _v |= ((uint32_t)EEPROM.read(_EEPROM_Child_Location++) << (8 * _b)); }
        gblNetwork.children[_i].LatchKeyValue = _v;
      }
      gblNetwork.children[_i].RelationshipType = EEPROM.read(_EEPROM_Child_Location++);
      //Serial.println(_EEPROM_Child_Location);
    }
  }
  else
  {
    WHAT_Default_EEPROM_Values(); // Reset PANID, and all EEPROM stored addresses to 0xFFFF
    WHAT_StoreEEPROM();
  }
}

// TOC EEPROM Storage
void WHAT_StoreEEPROM(void)
{
  #ifdef CHILD_VERBOSE
  WHAT_MonHex(F("EEPROM save at "), EEPROM_myPANIDL_LOCATION);
  #endif
  //Serial.print("gblNetwork.panID:");Serial.print(gblNetwork.panID,HEX);
  EEPROM.write(EEPROM_myPANIDL_LOCATION, lowByte(gblNetwork.panID)); EEPROM.write(EEPROM_myPANIDH_LOCATION, highByte(gblNetwork.panID));
  //Serial.print("\t EEmyPANID:");Serial.print((EEPROM.read(EEPROM_myPANIDH_LOCATION)*0x100 + EEPROM.read(EEPROM_myPANIDL_LOCATION)),HEX);
  EEPROM.write(EEPROM_mySourceAddressL_LOCATION, lowByte(mySourceAddress)); EEPROM.write(EEPROM_mySourceAddressH_LOCATION, highByte(mySourceAddress));
  //Serial.print("mySourceAddress:");Serial.println(EEPROM.read(EEPROM_mySourceAddressL_LOCATION) + (EEPROM.read(EEPROM_mySourceAddressL_LOCATION) * 0x100),HEX);
  EEPROM.write(EEPROM_myParentAddressL_LOCATION, lowByte(gblNetwork.parentAddress)); EEPROM.write(EEPROM_myParentAddressH_LOCATION, highByte(gblNetwork.parentAddress));
  //Serial.print("gblNetwork.parentAddress:");Serial.println(EEPROM.read(EEPROM_myParentAddressL_LOCATION) + (EEPROM.read(EEPROM_myParentAddressL_LOCATION) * 0x100),HEX);
  EEPROM.write(EEPROM_myLatchKeyNumberL_LOCATION, (uint8_t)(myLatchKeyNumber & 0xFF)); EEPROM.write(EEPROM_myLatchKeyNumberH_LOCATION, (uint8_t)((myLatchKeyNumber >> 8) & 0xFF)); EEPROM.write(EEPROM_myLatchKeyNumberXL_LOCATION, (uint8_t)((myLatchKeyNumber >> 16) & 0xFF)); EEPROM.write(EEPROM_myLatchKeyNumberXH_LOCATION, (uint8_t)((myLatchKeyNumber >> 24) & 0xFF));  // 32-bit since STEP 1 (Nov 24, 2026)
  //Serial.print("myLatchKeyNumber:");Serial.println(EEPROM.read(EEPROM_myLatchKeyNumberL_LOCATION) + (EEPROM.read(EEPROM_myLatchKeyNumberL_LOCATION) * 0x100),HEX);
//  EEPROM.write(EEPROM_myChildIndex_LOCATION, myChildIndex);
  EEPROM.write(EEPROM_preemie_State_LOCATION, gblMailbox.networkState);
  //Serial.print("gblMailbox.networkState:");Serial.println(EEPROM.read(EEPROM_preemie_State_LOCATION),HEX);
  EEPROM.write(EEPROM_USED_FLAG_LOCATION, USED_EEPROM_VALUE);
  //Serial.print("Used:");Serial.println(EEPROM.read(EEPROM_USED_FLAG_LOCATION),HEX);

  // (Experiment Dec 12, 2026: the app persists its own table on
  // change - App_LinkStoreEEPROM() - so identity stores no longer
  // rewrite the link block.)

  _EEPORM_store_children();
}
void _EEPORM_store_children (void)
{ //Having this as a seperate file allows just the children list to be updated.
  // reset all child addresses:
  uint8_t _EEPROM_Child_Location = _EEPROM_Child_LOCATION;
  //Serial.print(F("_EEPROM_Child_Location. Adr: 0x"));Serial.println(_EEPROM_Child_Location,HEX);
  for(uint8_t _i=1;_i<ChildMaxIndex;_i++)
  { // Store index 1 to the end (index 0 is this device - its identity is stored in the fields above). STEP 1 fix (Nov 24, 2026): the bound was 16, which stored a 15th record from children[15] - one PAST the end of the 15-entry array (indices 0..14); the retrieve loop never read that record back (it also stops at ChildMaxIndex), so aligning the bound changes nothing that was ever restored - it only stops reading memory past the array.
    EEPROM.write(_EEPROM_Child_Location++, lowByte(gblNetwork.children[_i].ChildAddress)); EEPROM.write(_EEPROM_Child_Location++, highByte(gblNetwork.children[_i].ChildAddress));
    EEPROM.write(_EEPROM_Child_Location++, (uint8_t)(gblNetwork.children[_i].LatchKeyValue & 0xFF)); EEPROM.write(_EEPROM_Child_Location++, (uint8_t)((gblNetwork.children[_i].LatchKeyValue >> 8) & 0xFF)); EEPROM.write(_EEPROM_Child_Location++, (uint8_t)((gblNetwork.children[_i].LatchKeyValue >> 16) & 0xFF)); EEPROM.write(_EEPROM_Child_Location++, (uint8_t)((gblNetwork.children[_i].LatchKeyValue >> 24) & 0xFF));  // 32-bit since STEP 1 (Nov 24, 2026)
    EEPROM.write(_EEPROM_Child_Location++, gblNetwork.children[_i].RelationshipType); 
    //Serial.println(_EEPROM_Child_Location,HEX);
   }
   #ifdef CHILD_VERBOSE
   WHAT_MonHex(F("EEPROM end "), _EEPROM_Child_Location);
   #endif
  WHAT_EEPROM_Commit();   // ESP32: persist the emulated EEPROM buffer. AVR: compiles away.
}


// (Experiment Dec 12, 2026: _EEPROM_store_links, WHAT_LinkTableBegin,
// the value staging handlers, Rx_FORGET_ADDRESS_03, and the
// SET/GET/REPLY link-entry service moved to the app - App_Link* in
// the RemoteControl example. Tx_FORGET_ADDRESS_03 stays: the forget
// notice is a MAC-side announcement the library sends on a confirmed
// abandon; what receivers do with it is their app table's business.)
void Tx_FORGET_ADDRESS_03 (uint16_t _forgotten)
{
  // FORGET ON ABANDON (Nov 30, 2026): broadcast the departure of an
  // address whose abandon this device just confirmed (sent from
  // Rx_ABANDON_CHILD_05, after the slot was blanked and saved and the
  // leaver confirmed). Byte count: 2 data bytes after a 2-byte MID.
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, 0xFFFF, mySourceAddress, FORGET_ADDRESS_03, 6);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(_forgotten);
  _WHAT_Tx_Packet.payload[_index++] = highByte(_forgotten);
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
  #ifdef LINK_MONITOR
    WHAT_MonHex(F("forget sent "), _forgotten);
  #endif
}


// *************************************************************************
// TOC Identity handlers
// IDENTITY HANDLERS (Dec 1, 2026, Gary's design): the answering half of
// GET_IDENTITY_03. A directed GET asks one node; a broadcast GET censuses
// the network - every member answers, paced exactly like the link census
// ((address % 16) x LINK_DUMP_JITTER_MS before the first reply, parts
// LINK_REPLY_SPACING_MS apart) so the answers do not collide. A preemie
// never answers: it has no parent and no place in the census yet. The
// asking half (Tx_GET_IDENTITY_03) is here for configurator apps; the
// replies are received and interpreted THERE, not on the nodes -
// discovery lives in the base, interpretation on the configurator.
void Rx_GET_IDENTITY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (mySourceAddress >= 0xFFFF) return;  // A preemie has no identity to give.
  uint8_t _selector = _WHAT_Rx_Packet.payload[_index + 3] & 0x03;  // Known parts only, for now.
  if (_selector == 0) return;  // Nothing asked, nothing owed.
  bool _broadcast = (_WHAT_Rx_Packet.destination >= 0xFFFF);
// TOC Census duplicate suppression
  // CENSUS DUPLICATE SUPPRESSION (Dec 15, 2026): mirror the proof
  // suppression - a repeat BROADCAST ask from the same asker with the
  // same selector inside 2 s refreshes the stamp and does not re-arm
  // a fresh reply pair, so a repeated request cannot amplify into
  // dozens of replies. Directed asks are exempt: the configurator
  // asking one unit twice on purpose still gets two answers. The ask
  // stays broadcast information; each follower decides.
  if (_broadcast)
  {
    static uint16_t _lastAsker = 0xFFFF;
    static uint8_t _lastSelector = 0;
    static uint32_t _lastAskAt = 0;
    if ((_WHAT_Rx_Packet.sourceaddress == _lastAsker) && (_selector == _lastSelector)
        && (_lastAskAt != 0) && ((uint32_t)(millis() - _lastAskAt) < 2000))
    {
      _lastAskAt = millis();
      return;
    }
    _lastAsker = _WHAT_Rx_Packet.sourceaddress;
    _lastSelector = _selector;
    _lastAskAt = millis();
  }
  gblIdentity.replyTo = _WHAT_Rx_Packet.sourceaddress;
  gblIdentity.replySelector = _selector;
  gblIdentity.replyNextAt = millis() + (_broadcast ? (uint32_t)(mySourceAddress % 16) * LINK_DUMP_JITTER_MS : 0);
  gblIdentity.replyActive = true;
   #ifdef IDENTITY_MONITOR
   WHAT_MonHexC(F("GET identity from "), _WHAT_Rx_Packet.sourceaddress); WHAT_MonDec(F(" selector "), _selector);
   #endif
}

void WHAT_IdentityReplyCheck(void)
{
  if (!gblIdentity.replyActive) return;
  if ((int32_t)(millis() - gblIdentity.replyNextAt) < 0) return;

  if (gblIdentity.replySelector & 1)
  { // Abilities first.
    Tx_REPLY_ABILITIES_03(gblIdentity.replyTo);
    gblIdentity.replySelector &= ~1;
  }
  else if (gblIdentity.replySelector & 2)
  { // Then whoami.
    Tx_REPLY_WHOAMI_03(gblIdentity.replyTo);
    gblIdentity.replySelector &= ~2;
  }
  if (gblIdentity.replySelector == 0) { gblIdentity.replyActive = false; return; }
  gblIdentity.replyNextAt = millis() + LINK_REPLY_SPACING_MS;
}

void Tx_REPLY_ABILITIES_03 (uint16_t _destination)
{
  // The abilities reply, 24 data bytes: this device's software version as
  // 4 BCD bytes (the bytes read as the date), the abilities word composed
  // from the Identity panel (most significant byte first, so a hex dump
  // reads in dictionary order), the parent address (high byte first),
  // then spare bytes, zero until a future field earns one. Byte count:
  // 24 data bytes after a 2-byte MID; block 26; total 28.
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, REPLY_ABILITIES_03, 28);   // Directed back to the asker.
  uint32_t _version = WHAT_SOFTWARE_VERSION;
  for (int8_t _i = 3; _i >= 0; _i--)
  {
    uint8_t _pair = _version % 100;
    _WHAT_Tx_Packet.payload[_index + _i] = ((_pair / 10) << 4) | (_pair % 10);
    _version /= 100;
  }
  _index += 4;
  for (int8_t _i = 7; _i >= 0; _i--)
    _WHAT_Tx_Packet.payload[_index++] = (gblIdentity.panelAbilityWord >> (_i * 8)) & 0xFF;   // Runtime panel when the app handed one over (Dec 10, 2026), else the compile-time defaults.
  _WHAT_Tx_Packet.payload[_index++] = highByte(gblNetwork.parentAddress);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(gblNetwork.parentAddress);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(gblIdentity.namedCommandRespondMask);   // Can-respond mask (Dec 11, 2026), low byte first.
  _WHAT_Tx_Packet.payload[_index++] = highByte(gblIdentity.namedCommandRespondMask);
  for (uint8_t _i = 0; _i < 8; _i++)
    _WHAT_Tx_Packet.payload[_index++] = 0;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
   #ifdef IDENTITY_MONITOR
   WHAT_MonHex(F("REPLY abilities to "), _destination);
   #endif
}

void Tx_REPLY_WHOAMI_03 (uint16_t _destination)
{
  // The whoami reply: the node's live name (gblIdentity.whoami - the
  // EEPROM name when one is set, else the factory name) as bytes ending
  // in a 0 byte. Byte count: name + 1 data bytes after a 2-byte MID;
  // total 4 + name + 1. The 24-character cap (panel guard on the factory
  // name, length check on SET_WHOAMI_03) means this always fits one packet.
  uint8_t _len = strlen(gblIdentity.whoami);
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, REPLY_WHOAMI_03, 4 + _len + 1);   // Directed back to the asker.
  for (uint8_t _i = 0; _i < _len; _i++)
    _WHAT_Tx_Packet.payload[_index++] = gblIdentity.whoami[_i];
  _WHAT_Tx_Packet.payload[_index++] = 0;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
   #ifdef IDENTITY_MONITOR
   WHAT_MonHex(F("REPLY whoami to "), _destination);
   #endif
}

// Directed WHOAMI ask, app-facing (Gary, Dec 23, 2026).
static WHAT_WhoamiRoutine _whoamiRoutine = NULL;
void WHAT_SetWhoamiRoutine(WHAT_WhoamiRoutine _routine) { _whoamiRoutine = _routine; }
void WHAT_AskWhoami(uint16_t _destination)
{
  if (_destination >= 0xFFFF) return;   // Directed only; census is the configurator's.
  Tx_GET_IDENTITY_03(_destination, 2);  // whoami part only
}
void Rx_REPLY_WHOAMI_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_whoamiRoutine == NULL) return;
  char _name[25];
  uint8_t _n = 0;
  for (uint8_t _i = _index + 3; _i < NUM_PAYLOAD_BYTES && _n < 24; _i++)
  {
    char _c = (char)_WHAT_Rx_Packet.payload[_i];
    if (_c == 0) break;
    _name[_n++] = _c;
  }
  _name[_n] = 0;
  if (_n) _whoamiRoutine(_WHAT_Rx_Packet.sourceaddress, _name);
}

void Tx_GET_IDENTITY_03 (uint16_t _destination, uint8_t _selector)
{
  // The asking half, for configurator apps: _destination is one unit, or
  // 0xFFFF to census every member; _selector is the parts mask (1
  // abilities, 2 whoami, 3 both). Byte count: 1 data byte after a 2-byte
  // MID; block 4; total 5 - the same arithmetic as Tx_GET_LINK_ENTRY_04.
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, GET_IDENTITY_03, 5);
  _WHAT_Tx_Packet.payload[_index++] = _selector;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

// TOC Boot squawk (whoami and abilities at power-on)
// BOOT SQUAWK (Dec 8, 2026, Gary): once at power-on every unit announces
// who it is and what it has on serial, dial or no dial - the narration
// switches are off in the shipped build, and a bench log (or the bridge
// page) should still open knowing which unit it is hearing. The live
// whoami first (EEPROM name or factory), then the software version and
// the abilities panel counts in dictionary order.
void WHAT_BootSquawk(void)
{
  Serial.print(F("whoami: "));
  Serial.println(gblIdentity.whoami);
  Serial.print(F("abilities: v"));
  Serial.print(WHAT_SOFTWARE_VERSION);
  // Counts from the runtime panel when set (Dec 10, 2026), else defaults.
  Serial.print(F(" TMPTR ")); Serial.print(gblIdentity.panelCounts[ABILITY_TMPTR]);
  Serial.print(F(" AI ")); Serial.print(gblIdentity.panelCounts[ABILITY_AI]);
  Serial.print(F(" DI ")); Serial.print(gblIdentity.panelCounts[ABILITY_DI]);
  Serial.print(F(" DO ")); Serial.print(gblIdentity.panelCounts[ABILITY_DO]);
  Serial.print(F(" LED ")); Serial.print(gblIdentity.panelCounts[ABILITY_LED]);
  Serial.print(F(" RGB ")); Serial.print(gblIdentity.panelCounts[ABILITY_RGB]);
  Serial.print(F(" FET_LOW ")); Serial.print(gblIdentity.panelCounts[ABILITY_FET_LOW]);
  Serial.print(F(" FET_HI ")); Serial.print(gblIdentity.panelCounts[ABILITY_FET_HI]);
  Serial.print(F(" TRIAC ")); Serial.print(gblIdentity.panelCounts[ABILITY_TRIAC]);
  Serial.print(F(" PWM ")); Serial.print(gblIdentity.panelCounts[ABILITY_PWM]);
  Serial.print(F(" DISP ")); Serial.print(gblIdentity.panelCounts[ABILITY_DISP]);
  Serial.println();
}

// TOC Set identity panel
// Runtime identity-panel handover (Dec 10, 2026, bench-found): the C6 app
// defined WHAT_WHOAMI "WHAT C6 Remote" in its sketch, yet squawked the
// library default "WHAT Generic IO" - a sketch's defines cannot reach this
// separately compiled .cpp, the same trap that moved radio selection to
// target architecture. So the app calls this in setup(), before
// WHAT_begin(), and the panel lives in gblIdentity where the identity
// handlers read it. Counts saturate at 15 in the composed word, exactly
// as the compile-time WHAT_ABILITY_WORD composes them.
void WHAT_SetIdentityPanel(const char *_whoami,
                           uint8_t _tmptr, uint8_t _ai, uint8_t _di, uint8_t _do,
                           uint8_t _led, uint8_t _rgb, uint8_t _fetLow, uint8_t _fetHi,
                           uint8_t _triac, uint8_t _pwm, uint8_t _disp)
{
  gblIdentity.factoryWhoami = _whoami;   // Pointer, not a copy - the app passes a literal.
  const uint8_t _counts[11] = {_tmptr, _ai, _di, _do, _led, _rgb,
                               _fetLow, _fetHi, _triac, _pwm, _disp};   // Dictionary order = array order.
  gblIdentity.panelAbilityWord = 0;
  for (uint8_t _p = 0; _p < 11; _p++)
  {
    gblIdentity.panelCounts[_p] = _counts[_p];
    gblIdentity.panelAbilityWord |= WHAT_ABILITY_NIBBLE(_p, _counts[_p]);
  }
}

void WHAT_LoadWhoami(void)
{
  // Boot (Dec 1, 2026): the EEPROM name wins when its magic is good, else
  // the factory name from the Identity panel. A preemie reset never
  // touches the block (Gary's ruling, Dec 1, 2026): the label belongs to
  // the room, not the network. Only an EEPROM layout change (the used
  // value) wipes it, along with everything else.
  if ((EEPROM.read(EEPROM_WHOAMI_LOCATION) == WHAT_WHOAMI_MAGIC1) && (EEPROM.read(EEPROM_WHOAMI_LOCATION + 1) == WHAT_WHOAMI_MAGIC2))
  {
    for (uint8_t _i = 0; _i < 25; _i++)
      gblIdentity.whoami[_i] = EEPROM.read(EEPROM_WHOAMI_LOCATION + 2 + _i);
    gblIdentity.whoami[24] = 0;  // Never trust the block to be terminated.
  }
  else
  {
    if (gblIdentity.factoryWhoami != NULL) { strncpy(gblIdentity.whoami, gblIdentity.factoryWhoami, 24); gblIdentity.whoami[24] = 0; }   // Runtime panel name (Dec 10, 2026).
    else strcpy_P(gblIdentity.whoami, WHAT_WHOAMI_DEFAULT);
  }
   #ifdef BOOT_VERBOSE
   Serial.print(F("WHOAMI: ")); Serial.println(gblIdentity.whoami);
   #endif
}

void WHAT_StoreWhoami(void)
{
  // Persist the live name behind its magic (27 bytes: 2 magic + 25 name).
  EEPROM.write(EEPROM_WHOAMI_LOCATION, WHAT_WHOAMI_MAGIC1);
  EEPROM.write(EEPROM_WHOAMI_LOCATION + 1, WHAT_WHOAMI_MAGIC2);
  for (uint8_t _i = 0; _i < 25; _i++)
    EEPROM.write(EEPROM_WHOAMI_LOCATION + 2 + _i, gblIdentity.whoami[_i]);
  WHAT_EEPROM_Commit();   // ESP32: persist the emulated EEPROM buffer. AVR: compiles away.
}

void Rx_SET_WHOAMI_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_WHAT_Rx_Packet.destination != mySourceAddress) return;  // Directed only - a broadcast rename is never honoured.
  // The name is the bytes from the data start to the first 0. No 0 within
  // 25 bytes means the name runs past the 24-character cap (or the packet
  // is malformed): refuse it whole rather than truncate somebody's label.
  uint8_t _len = 0;
  while ((_len < 25) && (_WHAT_Rx_Packet.payload[_index + 3 + _len] != 0)) _len++;
  if (_len > 24) return;
  if (_len == 0)
  { // An empty name erases the EEPROM override - back to the factory name.
    EEPROM.write(EEPROM_WHOAMI_LOCATION, 0xFF);
    EEPROM.write(EEPROM_WHOAMI_LOCATION + 1, 0xFF);
    WHAT_EEPROM_Commit();   // ESP32: persist the emulated EEPROM buffer. AVR: compiles away.
    if (gblIdentity.factoryWhoami != NULL) { strncpy(gblIdentity.whoami, gblIdentity.factoryWhoami, 24); gblIdentity.whoami[24] = 0; }   // Runtime panel name (Dec 10, 2026).
    else strcpy_P(gblIdentity.whoami, WHAT_WHOAMI_DEFAULT);
  }
  else
  {
    for (uint8_t _i = 0; _i < _len; _i++)
      gblIdentity.whoami[_i] = _WHAT_Rx_Packet.payload[_index + 3 + _i];
    gblIdentity.whoami[_len] = 0;
    WHAT_StoreWhoami();
  }
   #ifdef IDENTITY_MONITOR
   WHAT_MonHex(F("SET whoami from "), _WHAT_Rx_Packet.sourceaddress);
   #endif
  Tx_REPLY_WHOAMI_03(_WHAT_Rx_Packet.sourceaddress);  // Confirm with the name now in force.
}

void Tx_SET_WHOAMI_03 (uint16_t _destination, const char *_name)
{
  // The renaming half, for configurator apps: DIRECTED at one unit (the
  // receiver refuses a broadcast rename). An empty name erases the unit's
  // EEPROM name - back to its factory name. Names over 24 characters are
  // refused here too; the receiver would refuse them anyway. Byte count:
  // name + 1 data bytes after a 2-byte MID; total 4 + name + 1.
  uint8_t _len = strlen(_name);
  if (_len > 24) return;
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, SET_WHOAMI_03, 4 + _len + 1);
  for (uint8_t _i = 0; _i < _len; _i++)
    _WHAT_Tx_Packet.payload[_index++] = _name[_i];
  _WHAT_Tx_Packet.payload[_index++] = 0;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}


// (Experiment Dec 12, 2026: WHAT_LinkFirstBlankEntry,
// WHAT_LinkClearPeer, and WHAT_LinkDispatch moved to the app as
// App_LinkFirstBlankEntry / App_LinkClearSource / App_LinkDispatch.)
//void WHAT_SHOW_ALL_USED_EEPROM (void)
//{
//  #ifdef EEPROM_WHAT_SHOW_VALUES
//  Serial.print ("All EEPROM starting at Adr:0x");Serial.println(EEPROM_WHAT_LOCATION,HEX);
//  for(uint8_t _i = EEPROM_WHAT_LOCATION;_i<255;_i++)
//  {
//    Serial.print ("Adr: 0x");Serial.print (_i,HEX);Serial.print (" = ");Serial.println(EEPROM.read(_i),HEX);
//  }
//  #endif
//}

// TOC PREEMIE EEPROM Values
void WHAT_Default_EEPROM_Values(void)
{
  WHAT_set_pan(0xFFFF);
  WHAT_set_SourceAddress(0xFFFF);
  mySourceAddress = 0xFFFF;
  gblNetwork.parentAddress = 0xFFFF;
  myLatchKeyNumber = 0xFFFFFFFF;
  gblNetwork.panID = 0xFFFF;
//  myChildIndex = 0;    // each child will be indexed into the "gblNetwork.children" array.
  _LinkResetTable();   // Library blanks its table; whoami survives.
  if (_appResetRoutine != NULL) _appResetRoutine();
  // reset all child addresses:
  for(uint8_t _i=1;_i<15;_i++)
  { 
    gblNetwork.children[_i].ChildAddress = 0xFFFF;
    gblNetwork.children[_i].LatchKeyValue = 0xFFFFFFFF;
    gblNetwork.children[_i].RelationshipType = 0;
  }
}

// ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
// ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
// ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
#ifdef AUTO_ADDRESSING
// %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
// *  Network creation: - This is all built into WHAT.ino, and enabled by #define AUTO_ADDRESSING

// gblRegistry.reusableSlot 
void holdingFunction(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // The re-usable call has to reserve a function.
  // Different functions will be called based on what is loaded into this message registration
  //f_WHAT_Reusable_Message1 = true;   // Indicate that the message has been recieved.
}

/*
  All new devices are programmed with PANID FFFF and source address FFFF (considered a preemie)
    When a device recognizes it is a preemie (PANID and SA are FFFF), it will periodically send a "REQUEST_JOIN_NETWORK_02" message.

    Rev 200203
      At power on, preemie sends message: REQUEST_JOIN_NETWORK_03
      Preemie has 2 possible paths:
        1) Preemie sees another REQUEST_JOIN_NETWORK_03 (another preemie), so it creates a network:
                - Use millis() lower 16 bits to create a unique PANID.
                - Send REQUEST_ACK_03 and wait for _5_ seconds. (to ensure PANID is not already in use)
                - if REPLY_ACKNOWLEDGE_03 recieved, change PANID and try again.
                - if timeout, use proposed PANID and source address 0000.
        2) Preemie sees a NETWORK_ALERT_PREEMIE_03 message:
                - increases BLUE blink rate and waits for NETWORK_ALLOW_PREEMIE_04 (created by a network member's network button activation.
        3) Preemie sees a NETWORK_ALLOW_PREEMIE_04 message (ONLY after seeing a NETWORK_ALERT_PREEMIE_03 message):
                - Along with NETWORK_ALLOW_PREEMIE_04 come PROPOSE_CHILD_NUMBER_07 messages.
                - Preemie keeps the lowest parent/child address offered and joins network after _5_ seconds.
                - sends ACCEPT_PARENT_06 message.
      Adult has a couple of network creation options.
        1) sees REQUEST_JOIN_NETWORK_03
              - if it has a valid child slot available sends NETWORK_ALERT_PREEMIE_03 and PROPOSE_CHILD_NUMBER_07  
              - changes to WHAT_NEW_CHILD_REQ state.
        2) sees NETWORK_ALERT_PREEMIE_03
              - Monitors its network button.  If pressed, sends NETWORK_ALLOW_PREEMIE_04 and PROPOSE_CHILD_NUMBER_07
        3) sees NETWORK_ALLOW_PREEMIE_04 (with or without seeing REQUEST_JOIN_NETWORK_03)
              - sends PROPOSE_CHILD_NUMBER_07
     Adult in WHAT_NEW_CHILD_REQ state
        1) monitors its own network button,and (if pressed):
            - sends NETWORK_ALLOW_PREEMIE_04
            - Changes to WHAT_NEW_CHILD_OFFER state.
        2) monitors network messages for NETWORK_ALLOW_PREEMIE_04
            - changes to WHAT_NEW_CHILD_OFFER state.
        3) monitors network for CHOOSE_NETWORK_05
            - if chosen network number does not match this PANID, return to WHAT_PRE_NET_ALIVE state 
        
     Adult in WHAT_NEW_CHILD_OFFER
        1) Monitors network for ACCEPT_PARENT_06
           - If the accepted parent source matches THIS source:
              o Verify recieved child address is valid and available.
              o Add this child - Record latchkey value, and increment the child index.
              o return to WHAT_PRE_NET_ALIVE state
        2) monitors network for CHOOSE_NETWORK_05
            - if chosen network number does not match this PANID, return to WHAT_PRE_NET_ALIVE state 

    Other always monitored network messages:

*/
/*
// Rx Message flags
bool gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = false;    // Preemie asking to join network
bool gblRxFlags.f_NETWORK_ALERT_PREEMIE_03 = false;   // Notice from another device that a preemie is trying to join
bool gblRxFlags.f_CHOOSE_NETWORK_05  = false;         // Notice to other networks that a network has accepted this preemie
bool gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false;   // Notice to this preemie that it may accept its parent.
bool f_Rx_PROPOSE_CHILD_NUMBER_07 = false;    // Preemie asking the network for a child number
bool gblRxFlags.f_NETWORK_JOIN_COMPLETE_03 = false;   // Preeemie accepted a proposed parent 
bool gblRxFlags.f_NETWORK_JOIN_ABORT_03 = false;      // User abort of the acceptance process.
bool gblRxFlags.f_REPLY_ACKNOWLEDGE_03 = false;       // While a new network is forming, requests existing network to claim its PANID
*/

// TOC Control the network light
void _Control_Net_Light(/*LightColor1*/ uint8_t LC1,/*Light Color 1 time*/ uint16_t _Time1,/*Light Color 2 */ uint8_t LC2,/*Light Color 2 time*/ uint16_t _Time2 )
{
  // SUCCESS INDICATION (Gary, Dec 10, 2026): while the success hold is
  // latched, the lamp is solid green no matter what pattern the state
  // machine asks for - the operator must see they did it right. When it
  // expires, the requested pattern resumes (NetAlive, in practice).
  if (millis() < gblJoining.successLampUntil)
  {
    gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
    gblMailbox.networkStateBrightness = 255;
    return;
  }
  gblMailbox.networkStateBrightness = 255; // Only cooldown breathing dims the lamp.
  // Consolidates all of the flash timers into one subroutine.
  //static double gbl_t_flash = millis();
  static uint8_t _st_last_LC1 = WHAT_LIGHT_OFF;
  static uint8_t _st_last_LC2 = WHAT_LIGHT_OFF;
  static uint16_t _st_last_Time1 = 0;
  static uint16_t _st_last_Time2 = 0;

  // Pattern change = colors OR times (Dec 10, 2026, Gary's bench catch):
  // NetAlive (green/off, 100/5000) and link-hold (green/off, 200/200)
  // share colors, so a colors-only check carried the alive blink's long
  // off-phase into the hold - the lamp sat dark for seconds after the
  // button went down instead of flashing from the moment of the hold,
  // the way it does on the Nano. A new pattern starts NOW.
  if((_st_last_LC1 != LC1) | (_st_last_LC2 != LC2) | (_st_last_Time1 != _Time1) | (_st_last_Time2 != _Time2))
  {
    gbl_t_flash = millis();    // If the pattern command changes, reset the timer.
    _st_last_LC1 = LC1;
    _st_last_LC2 = LC2;
    _st_last_Time1 = _Time1;
    _st_last_Time2 = _Time2;
  }

  if( gbl_t_flash <= millis() )
  {
    if(gblMailbox.networkStateColor != LC1 ){
    gblMailbox.networkStateColor = (WHAT_LedColor)LC1;   // Cast added Dec 10, 2026: ESP32 gcc makes this conversion an error where AVR gcc only warned. Same value, same behavior.
    gbl_t_flash = millis() + _Time1;
    }
    else
    {
      gblMailbox.networkStateColor = (WHAT_LedColor)LC2;
      gbl_t_flash = millis() + _Time2;
    }
  }
}

// ******************** Rx Messages
// non-reusable message.  different functions when a preemie.
// TOC Individual Recieve messages
// TOC Attempt binding (member side)
// ATTEMPT BINDING (Dec 15, 2026, guided Replace run two): heardTempID /
// heardReplaceIntent are the member's binding to ONE join attempt. They
// used to be overwritten by every search or alert heard, from anyone,
// whenever - so a stale queued alert could roll the binding back to a
// dead attempt and the press offered a lost slot to a temp ID the
// replacement no longer held (offer echoed 9E71, replacement had moved
// to ACF8, no ACCEPT was ever possible). Now: while an engagement is
// live, a search carrying a DIFFERENT temp ID does not overwrite the
// binding; an alert never rolls the binding back over a fresh search.
// FRESHNESS = ENGAGEMENT LIVE (Gary, Dec 16, 2026): the press path
// trusts the bound temp ID for the whole NetAlert engagement, not
// just WHAT_ATTEMPT_FRESH_MS after the last search - an alerted
// preemie stops searching and sits quiet, so its stamp never
// refreshes and a 10 s gate refused presses the lamp still promised.
// A search carrying
// the bound temp ID refreshes the stamp, as before.
void Rx_REQUEST_JOIN_NETWORK_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
   gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = true;
   uint16_t _searchTempID = ((_WHAT_Rx_Packet.payload[_index + 3] * 0x100) + _WHAT_Rx_Packet.payload[_index + 4]);
   bool _searchReplace = ((_WHAT_Rx_Packet.payload[_index] >= 6) && (_WHAT_Rx_Packet.payload[_index + 5] != 0));
   bool _engagementLive = (gblMailbox.networkState == WHAT_PRE_NEW_CHILD_REQ)
                       || (gblMailbox.networkState == WHAT_NEW_CHILD_REQ)
                       || (gblMailbox.networkState == WHAT_NEW_CHILD_ALLOWED)
                       || (gblMailbox.networkState == WHAT_PRE_NEW_CHILD_OFFER)
                       || (gblMailbox.networkState == WHAT_NEW_CHILD_OFFER);
   bool _boundToOther = _engagementLive && (_searchTempID != gblJoining.heardTempID);
   // STALE-BINDING REBIND (Dec 31, 2026, Gary bench: bridge COM7 powered
   // up preemie, COM5/COM8 went NetAlert, bridge never went NetSeen).
   // The members were bound to the bridge previous temp ID: their alert
   // echoed the stale temp, the preemie alert gate (26123106) correctly
   // ignored it, and the mismatched searches no longer refreshed the
   // engagement - but expiry still took the full 60 s engagement plus
   // 30 s cooldown, all of it wearing NetAlert on the members and plain
   // preemie blue on the bridge. A search is live proof, unlike a queued
   // alert: three persistent searches carrying the SAME new temp ID
   // (same replacement flag as the bound attempt, in any engagement
   // state - waiting for the press or already offering) prove
   // the bound attempt is dead (that preemie power-cycled or abandoned
   // and drew a fresh temp), so the engagement rebinds to the live
   // attempt. The rebind re-enters PRE_NEW_CHILD_REQ and alerts the
   // live temp, which is what puts the preemie into NetSeen, and a
   // fresh press is required. One stray search never steals a
   // binding, and a replacement search never steals an ordinary
   // engagement (or the reverse): replacement stays private.
   if ((mySourceAddress < 0xFFFF) && _boundToOther
       && (_searchReplace == gblJoining.heardReplaceIntent))
   {
     if ((_searchTempID != gblJoining.mismatchTempID)
         || ((uint32_t)(millis() - gblJoining.mismatchAt) > (uint32_t)WHAT_ATTEMPT_FRESH_MS))
     {
       gblJoining.mismatchTempID = _searchTempID;
       gblJoining.mismatchCount = 1;
       gblJoining.mismatchAt = millis();
     }
     else if (gblJoining.mismatchCount < 3)
     {
       gblJoining.mismatchCount++;
     }
     if ((gblJoining.mismatchCount >= 3)
         && ((uint32_t)(millis() - gblJoining.mismatchAt) >= 3000))
     {
       Serial.print(F("attempt rebind: stale temp ")); Serial.print(gblJoining.heardTempID, HEX);
       Serial.print(F(" -> live temp ")); Serial.println(_searchTempID, HEX);
       gblJoining.heardTempID = _searchTempID;
       gblJoining.heardTempIDAt = millis();
       gblJoining.mismatchTempID = 0xFFFF;
       gblJoining.mismatchCount = 0;
       gblJoining.mismatchAt = 0;
       _boundToOther = false;
       // Dec 31, 2026 (bridge COM7, PAN 141F): the bound attempt was
       // already past the press - allow sent, offers out to temp 9F99
       // (0011/0002) - while the bridge searched on under a live temp
       // and never NetSeen. Rebind was gated to WHAT_NEW_CHILD_REQ
       // only, so an offer-state engagement stranded the live preemie
       // for the full 60 s offer window. Rebind now applies in every
       // engagement state: stand the dead offer down, re-alert the
       // live temp, and require a fresh press - the signed allow was
       // bound to the dead temp and consent does not carry over.
       gblJoining.replaceOffer = false;
       gblJoining.claimPending = false;
       gblJoining.claimPassed = false;
       gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false;
       gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ;
     }
   }
   else
   {
     // Matched search, no live engagement, mid-offer, or a replacement
     // flag that differs from the bound attempt: no rebind candidate
     // accumulates here.
     gblJoining.mismatchTempID = 0xFFFF;
     gblJoining.mismatchCount = 0;
     gblJoining.mismatchAt = 0;
   }
   // STEP 1 (Nov 24, 2026): cache the searching preemie's temp ID as the
   // HEARD temp ID, so this device's alert / propose / allow can bind
   // themselves to THIS join attempt, and so a searching preemie can run
   // the founding tiebreak against it. (My OWN temp ID lives in
   // gblJoining.tempID and is never overwritten by a reception.) Cached only
   // where the founder/member role makes sense: by a network member, or by
   // a preemie still in its own search state (which may be about to found a
   // network with this preemie). A preemie already waiting on an allow for
   // its own attempt must not have the heard ID overwritten by a third
   // device's search.
   if (((mySourceAddress < 0xFFFF) && !_boundToOther) || (gblMailbox.networkState == WHAT_PREEMIE_NETWORK_SEARCH))
   {
     gblJoining.heardTempID = _searchTempID;
     if (mySourceAddress < 0xFFFF) gblJoining.heardTempIDAt = millis();
   }
   // PROPOSED (Nov 25, 2026): a member also latches the search's replacement
   // flag (the trailing flags byte, present when the block length is 6 or
   // more; older searches have no such byte and read as ordinary). Only the
   // member holding a lost record acts on it, and only with its own button.
   if ((mySourceAddress < 0xFFFF) && !_boundToOther)
   {
     gblJoining.heardReplaceIntent = _searchReplace;
     if (gblJoining.heardReplaceIntent) gblJoining.heardReplaceIntentAt = millis();
   }
      #ifdef DX_ONLY
        Serial.println(F("gblRxFlags.f_REQUEST_JOIN_NETWORK_03"));
        WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
      #endif

}

// TOC Individual Recieve messages
void Rx_NETWORK_HEARTBEAT_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // STEP 1 (Nov 24, 2026): nothing to do. A heartbeat's whole job is to be
  // heard - RX_WHAT has already reset the network-alive timer on this
  // same-PANID reception before dispatch. This callback exists so the
  // message is registered and handled gracefully. (Later steps hook
  // supervision of security-class devices onto this same reception.)
}

// TOC Individual Recieve messages 
void Tx_REQUEST_ACK_03(void)
{        
    //gblNetwork.panID = (uint16_t) millis();  // Make up a new PANID based on the timer.  This will be a pretty random value.
    WHAT_Packet _WHAT_Tx_Packet;
    // Now send the ACK request: to ANY device with this PANID, from an
    // unclaimed source. (Its hand-rolled length bytes were 3/2 in the
    // original code, cutting the MID in half on the air - fixed Nov 25,
    // 2026. WHAT_TxStart writes total / total-1, the same fix, kept in
    // one place.)
    WHAT_TxStart(_WHAT_Tx_Packet, false, 0xFFFF, 0xFFFF, REQUEST_ACK_03, 4);
    //Serial.print(F("Tx_REQUEST_ACK_03: ")); Serial.print(_WHAT_Tx_Packet.payload[0],HEX);Serial.print(_WHAT_Tx_Packet.payload[1],HEX);Serial.print(_WHAT_Tx_Packet.payload[2],HEX);Serial.print(_WHAT_Tx_Packet.payload[3],HEX);
      WHAT_TransmitPacket(_WHAT_Tx_Packet);
        #ifdef CHILD_MONITOR
        WHAT_MonHex(F("ack request PAN "), gblNetwork.panID);
        //Serial.print(F("Undefined Preemie state : ")); Serial.println(gblMailbox.networkState,HEX);
      #endif
}

// TOC Individual Transmit messages
// PROPOSED (Nov 25, 2026): the claim check. The same REQUEST_ACK_03
// message founding uses, but addressed to ONE candidate address on THIS
// network: the MAC receive filter passes directed traffic only to its
// destination, so only a device actually holding that address can hear the
// request, and its REPLY_ACKNOWLEDGE_03 then means "claimed". Silence means
// the address is free. (Nov 30, 2026: renamed from Tx_TRUNK_CLAIM_CHECK -
// the guard now claim-checks every offered address, not only trunks.)
// TOC Claim check
void Tx_CLAIM_CHECK(uint16_t _candidate)
{
    WHAT_Packet _WHAT_Tx_Packet;
    WHAT_TxStart(_WHAT_Tx_Packet, false, _candidate, mySourceAddress, REQUEST_ACK_03, 4);   // Ask the candidate address itself. (Its copied length bytes were the 3/2 bug - fixed Nov 25, 2026.)
    WHAT_TransmitPacket(_WHAT_Tx_Packet);
    #ifdef CHILD_MONITOR
    WHAT_MonHex(F("claim check "), _candidate);
    #endif
}

// TOC Start claim check
// CLAIM CHECK START (Nov 30, 2026): the shared arming for one claim check -
// record the candidate, clear the answer flag, set the silence deadline,
// ask the address (Tx_CLAIM_CHECK), and aim the reusable registry slot at
// the reply. Called from both candidate paths in Tx_PROPOSE_CHILD_NUMBER_05
// (trunk and fill), so the arming exists in exactly one place.
void WHAT_StartClaimCheck(uint16_t _candidate, bool _isTrunk, uint8_t _slot)
{
  gblJoining.claimCandidate = _candidate;
  gblJoining.claimIsTrunk = _isTrunk;
  gblJoining.claimSlot = _slot;
  gblJoining.ackSourceAddress = 0xFFFF;
  gblRxFlags.f_REPLY_ACKNOWLEDGE_03 = false;
  gblJoining.claimDeadline = millis() + WHAT_CLAIM_CHECK_MS;
  gblJoining.claimPending = true;
  gblJoining.claimPassed = false;
  Tx_CLAIM_CHECK(_candidate);
  gblRegistry.message[gblRegistry.reusableSlot].MessageID = REPLY_ACKNOWLEDGE_03;
  gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_REPLY_ACKNOWLEDGE_03;
}

// TOC Individual Recieve messages 
// gblRegistry.reusableSlot 
void Rx_REPLY_ACKNOWLEDGE_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
// Rx Message flags
  gblRxFlags.f_REPLY_ACKNOWLEDGE_03 = true;       // While a new network is forming, requests existing network to claim its PANID
  gblJoining.ackSourceAddress = _WHAT_Rx_Packet.sourceaddress;  // PROPOSED (Nov 25, 2026): who answered. The claim check matches this against claimCandidate; founding ignores the field.
    #ifdef CHILD_MONITOR
    WHAT_MonDec(F("ack from PAN "), _WHAT_Rx_Packet.pan_id);
    //Serial.print(F("Undefined Preemie state : ")); Serial.println(gblMailbox.networkState,HEX);
    #endif
}

// *****************
// TOC Individual Transmit messages
// PROPOSED (Nov 25, 2026): the leaver's side of the abandon handshake, built
// once and called from the reset ritual (and its retries). The proof is
// STEP 1's: WHAT_Mix32(my latchkey, my address, parent address) - the
// latchkey itself never crosses the air.
// TOC Abandon this device's parent
void Tx_ABANDON_TO_PARENT(void)
{
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, false, gblNetwork.parentAddress, mySourceAddress, ABANDON_CHILD_05, 8);
  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _index, WHAT_Mix32(myLatchKeyNumber, mySourceAddress, gblNetwork.parentAddress)); _index += 4;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

// *****************
// TOC Individual Recieve messages
// PROPOSED (Nov 25, 2026): my parent has blanked AND saved my child record.
// The reset ritual in WHAT_StateCheck is waiting on this flag.
void Rx_REPLY_ABANDON_CONFIRM_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  gblRxFlags.f_REPLY_ABANDON_CONFIRM_03 = true;
}

// *****************
// TOC Individual Recieve messages
// TOC Proof: answer a challenge, self-resign on rejection
// RETURN PROOF (Nov 29, 2026): my parent challenges me to prove I hold the
// latchkey we share. The proof is WHAT_Mix32(my latchkey, the nonce,
// PANID | my address) - the same construction as the join completion - so
// the key itself never crosses the air.
// SILVER (Dec 3, 2026): the mirror direction is built - one of my CHILDREN
// may also challenge me (child-challenges-parent: a child whose parent was
// lost demands proof when my address is heard again). I answer from that
// child's slot latchkey, the key we share. Nobody else may challenge me.
// (Dec 8, 2026, Gary: an earlier state gate here answered only in
// WHAT_NET_ALIVE, so a member busy in a join engagement silently dropped
// its parent's challenges and was re-challenged until the engagement
// drained. Removed - the source checks below are the gate.)
// TOC Proof duplicate suppression
void Rx_REQUEST_PROOF_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_WHAT_Rx_Packet.destination != mySourceAddress) return;   // Directed only.
  uint32_t _nonce = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 3);
  // PROOF DUPLICATE SUPPRESSION (Dec 15, 2026): the same challenge
  // (same source, same nonce) answered inside the retry window is a
  // duplicate copy on the air, not a new challenge - the proof
  // engines always re-challenge with a FRESH nonce after
  // WHAT_PROOF_RETRY_MS. Answering every copy fed the Dec 15, 2026
  // proof flood (same nonce dozens of times). The stamp refreshes on
  // each suppressed copy, so a train of duplicates stays suppressed
  // until it stops; a fresh nonce is never suppressed.
  static uint16_t _proofDupSource = 0xFFFF;
  static uint32_t _proofDupNonce = 0;
  static uint32_t _proofDupAt = 0;
  if ((_WHAT_Rx_Packet.sourceaddress == _proofDupSource) && (_nonce == _proofDupNonce)
      && ((uint32_t)(millis() - _proofDupAt) < (uint32_t)WHAT_PROOF_RETRY_MS))
  {
    _proofDupAt = millis();
    return;
  }
  uint32_t _key;
  bool _fromParent = (_WHAT_Rx_Packet.sourceaddress == gblNetwork.parentAddress);
  if (_fromParent)
  {
    _key = myLatchKeyNumber;   // The key I share with my parent.
  }
  else
  { // A child's challenge: answer from that child's slot - the key I share with it. A source that is neither my parent nor my child may not challenge me at all.
    uint8_t _slot = 0xFF;
    for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
    {
      if (gblNetwork.children[_i].ChildAddress == _WHAT_Rx_Packet.sourceaddress) { _slot = _i; break; }
    }
    if (_slot == 0xFF) return;
    _key = gblNetwork.children[_slot].LatchKeyValue;
  }
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _pIndex = WHAT_TxStart(_WHAT_Tx_Packet, false, _WHAT_Rx_Packet.sourceaddress, mySourceAddress, REPLY_PROOF_03, 12);   // Back to the challenger.
  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, _nonce); _pIndex += 4;
  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, WHAT_Mix32(_key, _nonce, (((uint32_t)gblNetwork.panID) << 16) | mySourceAddress)); _pIndex += 4;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
  _proofDupSource = _WHAT_Rx_Packet.sourceaddress;   // PROOF DUPLICATE SUPPRESSION (Dec 15, 2026): remember what was answered.
  _proofDupNonce = _nonce;
  _proofDupAt = millis();
  if (_fromParent)
  { // Only answers to my parent are recorded: proofLastNonce validates my parent's rejections, and a child's challenge must not overwrite the attempt my parent may still be judging.
    gblNetwork.proofLastNonce = _nonce;
    gblNetwork.proofAnsweredAt = millis();
  }
  #if defined(CHILD_MONITOR) || defined(PROOF_MONITOR)
  if (_fromParent) { Serial.println(F("proof answered")); }
  else { WHAT_MonHex(F("proof answered for child "), _WHAT_Rx_Packet.sourceaddress); }
  #endif
}

// *****************
// TOC Individual Recieve messages
// TOC Proof: parent challenges a returning child
// RETURN PROOF (Nov 29, 2026): a returning child answers my challenge. The
// answer counts only against a nonce currently outstanding for its slot,
// and the proof must equal WHAT_Mix32(the slot's latchkey, the nonce,
// PANID | the child's address). Duplicate records for one address are real
// (see Rx_ABANDON_CHILD_05), so EVERY slot carrying the address is tried:
// the answer settles the first slot it verifies against. A verified child
// is simply back - its record was never touched. If an outstanding attempt
// verifies against no slot, the attempt is rejected by name
// (REJECT_PROOF_03) and the slot stays unproven - still counted lost.
// FRAUD slice 2 (Gary, Dec 14, 2026): a hijack alert from one of my
// children means that address is duplicated. Arm the existing proof
// challenge engine for that slot: the valid child proves the current
// latchkey and clears; the duplicate/original fails, is rejected by
// name, and an honest unit resigns to preemie on its own. A nefarious
// unit that ignores rejection is slices 3-4 (signed abandon-address,
// private re-address under latchkey, security key).
void Rx_Security_Breach_04(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_WHAT_Rx_Packet.payload[_index + 3] != SB_HIJACK) return;
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress != _WHAT_Rx_Packet.sourceaddress) continue;
    // Eviction flag unconditional (Dec 18, 2026): if the slot was already
    // unproven (return-from-lost) when the alert landed, valid proof used
    // to merely clear unproven and eviction waited a full 30 s alert cycle.
    _st_HijackSlot[_i] = true;
    if (!gblNetwork.childUnproven[_i])
    {
      gblNetwork.childUnproven[_i] = true;
      gblNetwork.childProofNonce[_i] = 0;
      gblNetwork.childProofSentAt[_i] = 0;
      Serial.println(F("SECURITY BREACH: hijack alert from my child - proof challenge armed"));
    }
  }
}
// LOST-CHILD QUERY (Gary, Dec 14, 2026): ask a unit which child
// addresses it is looking for - the Amber has a name. Directed only.
void Rx_GET_LOST_CHILDREN_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  (void)_index;
  if (_WHAT_Rx_Packet.destination != mySourceAddress) return;
  WHAT_Packet _tx;
  uint8_t _p = WHAT_TxStart(_tx, false, _WHAT_Rx_Packet.sourceaddress, mySourceAddress, REPLY_LOST_CHILDREN_03, 4 + 4 * 10);
  uint8_t _countAt = _p; _tx.payload[_p++] = 0;
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress == 0xFFFF) continue;
    uint32_t _silent = millis() - gblNetwork.childLastHeard[_i];
    if (_silent <= (uint32_t)WHAT_CHILD_LOST_MS && !gblNetwork.childUnproven[_i]) continue;
    _tx.payload[_p++] = highByte(gblNetwork.children[_i].ChildAddress);
    _tx.payload[_p++] = lowByte(gblNetwork.children[_i].ChildAddress);
    uint16_t _secs = (uint16_t)min(_silent / 1000, (uint32_t)65535);
    _tx.payload[_p++] = highByte(_secs);
    _tx.payload[_p++] = lowByte(_secs);
    _tx.payload[_countAt]++;
    if (_tx.payload[_countAt] >= 10) break;
  }
  _tx.payload[0] = _p; _tx.payload[1] = _p - 1;
  WHAT_TransmitPacket(_tx);
}
void Rx_REPLY_PROOF_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_WHAT_Rx_Packet.destination != mySourceAddress) return;   // Directed only.
  // SILVER (Dec 3, 2026): an answer from my PARENT's address settles MY
  // challenge of it (child-challenges-parent) - it is never a child's
  // answer, so it is judged here, before the child-slot scan below. The
  // answer counts only against my outstanding nonce, and the proof must
  // equal WHAT_Mix32(the latchkey I share with my parent, the nonce,
  // PANID | my parent's address). Verified: my parent is itself again and
  // Silver clears. Wrong: the attempt is rejected by name and I stay an
  // orphan - the retry cycle in WHATHouseKeeping re-challenges fresh.
  if (_WHAT_Rx_Packet.sourceaddress == gblNetwork.parentAddress)
  {
    uint32_t _parentNonce = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 3);
    uint32_t _parentProof = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 7);
    if (_parentNonce == 0 || _parentNonce != gblNetwork.parentProofNonce) return;   // Not my outstanding attempt - not mine to judge.
    if (_parentProof == WHAT_Mix32(myLatchKeyNumber, _parentNonce, (((uint32_t)gblNetwork.panID) << 16) | gblNetwork.parentAddress))
    { // Verified against my parent: it is back, and it is itself.
      gblNetwork.parentLost = false;
      gblNetwork.parentUnproven = false;
      gblNetwork.parentProofNonce = 0;
      #ifdef PROOF_MONITOR
      WHAT_MonHex(F("parent proof accepted "), _WHAT_Rx_Packet.sourceaddress);
      #endif
      return;
    }
    gblNetwork.parentProofNonce = 0;   // This attempt is settled - the retry cycle re-challenges fresh.
    WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
    uint8_t _pIndex = WHAT_TxStart(_WHAT_Tx_Packet, false, _WHAT_Rx_Packet.sourceaddress, mySourceAddress, REJECT_PROOF_03, 12);
    WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, _parentNonce); _pIndex += 4;
    WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, _parentProof); _pIndex += 4;
    WHAT_TransmitPacket(_WHAT_Tx_Packet);
    #ifdef PROOF_MONITOR
    WHAT_MonHex(F("parent proof FAILED "), _WHAT_Rx_Packet.sourceaddress);
    #endif
    return;
  }
  uint32_t _nonce = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 3);
  uint32_t _proof = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 7);
  if (_nonce == 0) return;
  bool _attemptSeen = false;   // At least one slot holds this nonce outstanding.
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress != _WHAT_Rx_Packet.sourceaddress) continue;
    if (!gblNetwork.childUnproven[_i]) continue;              // Not under challenge - nothing to settle.
    if (_nonce != gblNetwork.childProofNonce[_i]) continue;   // Not this slot's outstanding attempt.
    _attemptSeen = true;
    if (_proof == WHAT_Mix32(gblNetwork.children[_i].LatchKeyValue, _nonce, (((uint32_t)gblNetwork.panID) << 16) | _WHAT_Rx_Packet.sourceaddress))
    { // Verified against this slot: the child is back.
      gblNetwork.childUnproven[_i] = false;
      gblNetwork.childProofNonce[_i] = 0;
      #if defined(CHILD_MONITOR) || defined(PROOF_MONITOR)
      WHAT_MonHex(F("proof accepted "), _WHAT_Rx_Packet.sourceaddress);
      #endif
      if (_st_HijackSlot[_i]) WHAT_SecurityEvictChild(_i);
      return;
    }
  }
  if (!_attemptSeen) return;   // Stale or foreign attempt - not ours to judge.
  // The attempt was outstanding but verified against no slot carrying the
  // address: reject THIS attempt (nonce + the exact proof that failed) and
  // clear the attempted nonces, so the next retry cycle re-challenges fresh.
  // Dec 14, 2026 bench: do NOT clear the nonce on reject - with a
  // duplicate present, the invalid answer can arrive first and the
  // valid answer to the SAME nonce right behind it. Clearing made
  // the valid answer stale and looped challenge/reject (Amber the
  // whole time). Keep the nonce; the valid answer clears the slot,
  // or the retry timer re-challenges fresh.
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _pIndex = WHAT_TxStart(_WHAT_Tx_Packet, false, _WHAT_Rx_Packet.sourceaddress, mySourceAddress, REJECT_PROOF_03, 12);
  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, _nonce); _pIndex += 4;
  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, _proof); _pIndex += 4;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
  #if defined(CHILD_MONITOR) || defined(PROOF_MONITOR)
  WHAT_MonHex(F("proof FAILED "), _WHAT_Rx_Packet.sourceaddress);
  #endif
}

// *****************
// TOC Individual Recieve messages
// TOC Proof: answer a challenge, self-resign on rejection
// RETURN PROOF (Nov 29, 2026): my parent rejected my proof. The rejection
// counts only if it names the nonce of my last answer AND the exact proof
// I computed for it - a rejection of some other attempt, or one forged
// without hearing my answer, is ignored. WHAT_PROOF_MAX_REJECTS counted
// rejections in a row mean my claim to my address is dead - the classic
// case is that I was replaced while I was away, and the slot now holds
// the replacement's latchkey. I then resign on my own: wipe my identity
// and return to preemie, no human reset needed (Gary's hara-kiri,
// Nov 28, 2026). A device whose answers DO verify never climbs the count:
// its parent accepts silently instead of rejecting.
void Rx_REJECT_PROOF_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_WHAT_Rx_Packet.destination != mySourceAddress) return;   // Directed only.
  if (_WHAT_Rx_Packet.sourceaddress != gblNetwork.parentAddress)
  { // SILVER (Dec 3, 2026): a rejection from one of my CHILDREN - it challenged me (child-challenges-parent) and my proof did not verify against the key it holds, so our keys disagree. Nothing on this side can repair that: the child stays an orphan until adoption. Narration only.
    #ifdef PROOF_MONITOR
    for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
    {
      if (gblNetwork.children[_i].ChildAddress == _WHAT_Rx_Packet.sourceaddress) { WHAT_MonHex(F("child distrusts me "), _WHAT_Rx_Packet.sourceaddress); break; }
    }
    #endif
    return;  // Only my parent may reject me.
  }
  uint32_t _nonce = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 3);
  uint32_t _failedProof = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 7);
  if (_nonce == 0 || _nonce != gblNetwork.proofLastNonce) return;   // Not my latest attempt.
  if (_failedProof != WHAT_Mix32(myLatchKeyNumber, _nonce, (((uint32_t)gblNetwork.panID) << 16) | mySourceAddress)) return;  // Not the proof I sent.
  gblNetwork.proofRejectCount++;
  gblNetwork.proofLastNonce = 0;   // This attempt is settled - a duplicate reject must not count twice.
  #if defined(CHILD_MONITOR) || defined(PROOF_MONITOR)
  WHAT_MonDec(F("proof rejected "), gblNetwork.proofRejectCount);
  #endif
  if (gblNetwork.proofRejectCount >= WHAT_PROOF_MAX_REJECTS)
  {
    #if defined(CHILD_MONITOR) || defined(PROOF_MONITOR)
    Serial.println(F("claim dead - resigning"));
    #endif
    gblNetwork.proofRejectCount = 0;
    WHAT_CompletePreemieReset();
  }
}

// PROPOSED (Nov 25, 2026): the tail of the reset-to-preemie ritual, shared by
// both exits of the abandon handshake (confirmed, and retries exhausted) so
// the wipe itself can never drift between them.
// TOC Complete the PREEMIE reset
void WHAT_CompletePreemieReset(void)
{
  gblJoining.tempID = 0xFFFF;  // Dec 31, 2026: abandon ends the attempt identity - next search draws a fresh temp ID (kept across cycles until then, see WHAT_PRE_PREEMIE_NETWORK_SEARCH).
  WHAT_Default_EEPROM_Values();
  WHAT_StoreEEPROM();

  #ifdef CHILD_MONITOR
  Serial.println(F("preemie restored"));
  #endif
  gblMailbox.networkState = WHAT_PREEMIE_RESTORED;  //
  #ifdef CHILD_MONITOR
   WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
  #endif
  gblScratch.timer2 = millis()+ 1000; // Give happy indication for a second once restored.
  _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 50 );
}

// &&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&
// &&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&
// &&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&
// &&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&


// TOC Tx packet start helper
// SIZE (Nov 29, 2026): every transmit routine used to hand-roll the same
// packet preamble - frame type, PAN, destination, source, the two length
// bytes and the message ID. WHAT_TxStart writes it once; the caller adds
// its data words at the returned index and calls WHAT_TransmitPacket.
// The length bytes are total / total-1 everywhere (the Nov 25, 2026 claim
// check bug was a hand-rolled copy that got them wrong).
uint8_t WHAT_TxStart(WHAT_Packet& _pkt, bool _dataFrame, uint16_t _destination, uint16_t _source, uint16_t _mid, uint8_t _totalLength)
{
  if (_dataFrame) { _pkt.WHAT_DATA_MESSAGE; } else { _pkt.WHAT_MAC_MESSAGE; }
  _pkt.pan_id = gblNetwork.panID;
  _pkt.destination = _destination;
  _pkt.sourceaddress = _source;
  _pkt.payload[0] = _totalLength;        // Total payload length (including this byte)
  _pkt.payload[1] = _totalLength - 1;    // Block length (including this byte)
  _pkt.payload[2] = highByte(_mid);
  _pkt.payload[3] = lowByte(_mid);
  return 4;
}

// TOC Child slot search helpers
// SIZE (Nov 29, 2026): the child table used to be scanned by hand at many
// sites, each slightly different. These two are the shared forms. Slot 0
// is this device itself and can never match either search (its address is
// its own - never a child's, never 0xFFFF), so both start at slot 1.
uint8_t WHAT_FindChild(uint16_t _address)
{
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress == _address) return _i;
  }
  return 0xFF;
}
uint8_t WHAT_FirstBlankChild(void)
{
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress == 0xFFFF) return _i;
  }
  return 0xFF;
}

// TOC Monitor print helpers
// SIZE (Nov 29, 2026): the monitor narrative used to spend 3-5 Serial
// calls per line. These print a whole line in one call: a label, one
// value, and (for the non-C forms) the newline. The C forms leave the
// line open so a following helper can continue it. Called only from
// monitor-guarded code; with every monitor off they are never called
// and the linker strips them.
void WHAT_MonHex(const __FlashStringHelper* _label, uint16_t _value)
{
  Serial.print(_label); Serial.println(_value, HEX);
}
void WHAT_MonHexC(const __FlashStringHelper* _label, uint16_t _value)
{
  Serial.print(_label); Serial.print(_value, HEX);
}
void WHAT_MonDec(const __FlashStringHelper* _label, uint32_t _value)
{
  Serial.print(_label); Serial.println(_value);
}
void WHAT_MonDecC(const __FlashStringHelper* _label, uint32_t _value)
{
  Serial.print(_label); Serial.print(_value);
}

// State names for WHAT_MonState, in WHAT_State order (z_WHAT.h). Short
// forms, in Gary's vocabulary where he has one (NetAlive, PreemieSeen,
// ChildOffer). The state NUMBER prints too - Gary reads it in the logs,
// and the enum's numbers must never move.
static const char _stName00[] PROGMEM = "Startup";
static const char _stName01[] PROGMEM = "PreInvalid";
static const char _stName02[] PROGMEM = "CheckReset";
static const char _stName03[] PROGMEM = "ResetInitiated";
static const char _stName04[] PROGMEM = "ResetPending";
static const char _stName05[] PROGMEM = "ResetAwaiting";
static const char _stName06[] PROGMEM = "PreemieRestored";
static const char _stName07[] PROGMEM = "PreSearch";
static const char _stName08[] PROGMEM = "Searching";
static const char _stName09[] PROGMEM = "NetworkSeen";
static const char _stName10[] PROGMEM = "SeenWait";
static const char _stName11[] PROGMEM = "Creating";
static const char _stName12[] PROGMEM = "Created";
static const char _stName13[] PROGMEM = "PreAllow";
static const char _stName14[] PROGMEM = "Joining";
static const char _stName15[] PROGMEM = "PreAbort";
static const char _stName16[] PROGMEM = "Abort";
static const char _stName17[] PROGMEM = "PreConfirm";
static const char _stName18[] PROGMEM = "ConfirmChild";
static const char _stName19[] PROGMEM = "ChildConfirmed";
static const char _stName20[] PROGMEM = "PreemieSeen";
static const char _stName21[] PROGMEM = "ChildOffer";
static const char _stName22[] PROGMEM = "ChildAllowed";
static const char _stName23[] PROGMEM = "PreOffer";
static const char _stName24[] PROGMEM = "Offering";
static const char _stName25[] PROGMEM = "PreAck";
static const char _stName26[] PROGMEM = "NoNetwork";
static const char _stName27[] PROGMEM = "PreError";
static const char _stName28[] PROGMEM = "NetworkError";
static const char _stName29[] PROGMEM = "ErrorWait";
static const char _stName30[] PROGMEM = "PreNetAlive";
static const char _stName31[] PROGMEM = "NetAlive";
static const char _stName32[] PROGMEM = "Linking";
static const char _stName33[] PROGMEM = "ReplaceIntent";
static const char _stName34[] PROGMEM = "AwaitConfirm";
static const char* const WHAT_STATE_NAMES[] PROGMEM = {
  _stName00, _stName01, _stName02, _stName03, _stName04, _stName05, _stName06,
  _stName07, _stName08, _stName09, _stName10, _stName11, _stName12, _stName13,
  _stName14, _stName15, _stName16, _stName17, _stName18, _stName19, _stName20,
  _stName21, _stName22, _stName23, _stName24, _stName25, _stName26, _stName27,
  _stName28, _stName29, _stName30, _stName31, _stName32, _stName33, _stName34
};
void WHAT_MonState(void)
{
  uint8_t _s = (uint8_t) gblMailbox.networkState;
  Serial.print(_s); Serial.print(F(" "));
  // FIX (Dec 15, 2026): pgm_read_word reads 16 bits - right on AVR, where
  // pointers are 16-bit, but on ESP32-C6 it truncated the state-name
  // pointer to its low half and the first CHILD_MONITOR print faulted
  // (load access fault, MTVAL a truncated address, bench Dec 15, 2026).
  // ESP32 flash is memory-mapped, so the table reads directly there.
  if (_s < 35)
  {
    #if defined(__AVR__)
    Serial.println((const __FlashStringHelper*) pgm_read_word(&WHAT_STATE_NAMES[_s]));
    #else
    Serial.println((const __FlashStringHelper*) WHAT_STATE_NAMES[_s]);
    #endif
  }
  else { Serial.println(); }
}


// TOC Adult operations
// TOC Evaluate WHAT network state
void WHAT_StateCheck(void)
{
  #define _RQST_WAIT_TIME 60000 //Wait 30 seconds to allow user to push network button.
  #define _RQST_ACK_DELAY 5000  // wait 5 second after requesting an ACK before using the PANID

  #define _WHAT_NEW_CHILD_TIME_DELAY 60000 // Only stay in new child mode for 30 seconds if not accepted earlier.
  #define WHAT_JOIN_COOLDOWN_MS 30000 // JOIN COOLDOWN (Nov 27, 2026, Gary): after a join engagement ends with no join, a member ignores preemie searches for this long (~15 searches at the ~2 s cadence; keyed to the failed attempt's temp ID since Dec 31, 2026 - a different temp engages at once) so the lamps rest between failed attempts. A heard allow (a press on another member) clears it instantly; a local press does not - it cannot be sampled at the gate, and that clause was removed the same day (Gary's call).

  bool default_case = true;    // Each routine will mark this as false so if NONE are executed, default will be true.
  static uint8_t _st_AbandonTries = 0;  // PROPOSED (Nov 25, 2026): how many times the leaver has sent its ABANDON_CHILD_05 in the reset ritual's confirmation wait.
 //Serial.println("memberloop");
  //static double gbl_t_flash = millis();
  //static WHAT_State _last_WHAT_network_State = WHAT_STARTUP;

  // TOC Evaluate WHAT network state
//  switch (gblMailbox.networkState)
//  {
    /**********************************************************************************/
    /**********************************************************************************/
    /**********************************************************************************/
    // Check if this is a preemie or adult
    // Startup is the power on default
      if(gblMailbox.networkState == WHAT_STARTUP )//      case WHAT_STARTUP:
      {
          default_case = false;  // Used to verify that one of the cases executed.
          if( (mySourceAddress < 0xFFFF) | (gblNetwork.parentAddress< 0xFFFF))
          {
            // This device has already been connected to a network and assigned an address.
            // see if the operator is trying to reset it at power up.
            gblMailbox.networkState = CHECK_PREEMIE_RESET;
          //Serial.print(F("gblMailbox.networkState -> CHECK_PREEMIE_RESET")); Serial.println(gblMailbox.networkState);
          }
          else
          {
            // This device has never been connected to a network.
            // Handle it as a preemie.
            // PROPOSED (Nov 25, 2026): unless its network button is being held
            // at power on - the same boot check a member gets (which for a
            // member offers the reset ritual), read on a preemie as "I am
            // available to replace a missing unit." Until now the held button
            // did nothing at all for a preemie.
            if (gblMailbox.networkButton == HIGH) // Button is active high
            {
              gblScratch.timer1 = millis() + 100;  // The button must still be held when this expires (the member check's hold time).
              gblMailbox.networkState = WHAT_REPLACE_INTENT_CHECK;
            }
            else
            {
              gblMailbox.networkState = WHAT_PRE_PREEMIE_NETWORK_SEARCH;
            }
          //Serial.print(F("gblMailbox.networkState -> WHAT_PRE_PREEMIE_NETWORK_SEARCH")); Serial.println(gblMailbox.networkState);
          }
      }//break;

   // ************************************************************************
    // ************************************************************************
    // ************************************************************************
    /*     Check to see if PREEMIE should be restored. */
     // ************************************************************************
    // This should be the predominant state.  Once a network is joined or created,
    // This device will just watch for a few MAC messages.

 // TOC Manual Restore PREEMIE state
    if(gblMailbox.networkState == CHECK_PREEMIE_RESET )//    case CHECK_PREEMIE_RESET:
    {
          default_case = false;  // Used to verify that one of the cases executed.
        #ifdef CHILD_MONITOR
         Serial.println(F("check preemie reset"));
        #endif
        if (gblMailbox.networkButton == HIGH) // Button is active high
        {
          gblScratch.timer1 = millis() + 100;  // NETWORK button must be held for at least this long.
          // Gary Dec 28, 2026: the 10 s re-press window (timer2) does
          // NOT start here. The second window never starts before the
          // first (the hold) ends - timer2 is armed on release, in
          // WHAT_RESET_PREMIE_PENDING below.
          gblMailbox.networkState = WHAT_RESET_PREMIE_INITIATED;  // Have the network light reflect the potential PREEMIE reset status.
          #ifdef CHILD_MONITOR
            WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
          #endif

        }
        else // Button is not pressed.
        {
          #ifdef CHILD_MONITOR
          Serial.println(F("preemie reset not initiated"));
          #endif

          if( (mySourceAddress < 0xFFFF) | (gblNetwork.parentAddress< 0xFFFF))
          { // Device is NOT a preemie
          gblMailbox.networkState = WHAT_PRE_NET_ALIVE;  //
          //Serial.print(F("gblMailbox.networkStateColor:")); Serial.println(gblMailbox.networkStateColor,DEC);
          //Serial.print(F("gblMailbox.networkState:")); Serial.println(gblMailbox.networkState,DEC);
          }
          else
          { // device is a preemie.  try to find a network.
            gblMailbox.networkState = WHAT_PRE_PREEMIE_NETWORK_SEARCH;  //
          }

        }
      // TOC Handle Light color based on network status
      // No lights during this check.  if the button is pressed at power on, validate user request to re-preemie.
    }//break;

   // ************************************************************************
    // PROPOSED (Nov 25, 2026): a preemie validating a held button at power on.
    // Released early, it was an ordinary start; still held at the deadline, it
    // declares replacement intent and searches with a steady WHITE light
    // instead of the usual cycling.
    if(gblMailbox.networkState == WHAT_REPLACE_INTENT_CHECK )
    {
          default_case = false;  // Used to verify that one of the cases executed.
      if (gblMailbox.networkButton == LOW) // Button released before the hold time - an ordinary preemie start.
      {
        gblMailbox.networkState = WHAT_PRE_PREEMIE_NETWORK_SEARCH;
      }
      else if (gblScratch.timer1 <= millis())
      { // Button held for at least the minimum hold time - replacement
        // intent declared, unless never-allow (bridge window is never
        // a replacement, Gary Dec 31, 2026): then an ordinary search.
        if (!WHAT_NeverAllow()) gblJoining.replaceIntent = true;
        #ifdef CHILD_MONITOR
          Serial.println(F("button held - replace intent"));
        #endif
        gblMailbox.networkState = WHAT_PRE_PREEMIE_NETWORK_SEARCH;
      }
    // TOC Handle Light color based on network status
    // Steady WHITE while the hold is being read.
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_WHITE,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_WHITE,/*Light Color 2 time*/ 50 );
    }//  break;

    if(gblMailbox.networkState == WHAT_RESET_PREMIE_INITIATED )//    case WHAT_RESET_PREMIE_INITIATED:   // Button was held at
    {
          default_case = false;  // Used to verify that one of the cases executed.
      if (gblMailbox.networkButton == HIGH) // Button is active high
      {
        if(gblScratch.timer1 <= millis() )
        { // Button was held for at least the minimum hold time.
          // Transition for waiting for it to be released.
          //gblScratch.timer2 <= millis() + 2000;
         gblMailbox.networkState = WHAT_RESET_PREMIE_PENDING;
         #ifdef CHILD_MONITOR
         WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
         #endif

        }
      }
      else
      {
           gblMailbox.networkState = WHAT_PRE_NET_ALIVE;  //
      }
    // TOC Handle Light color based on network status
    // Network button held at power on - cycle while waiting for the button to be held long enough.
    // No light during this initial press time.
      //gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_OFF,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 50 );

      }//  break;
    
    if(gblMailbox.networkState == WHAT_RESET_PREMIE_PENDING )//     case WHAT_RESET_PREMIE_PENDING:
    {
          default_case = false;  // Used to verify that one of the cases executed.
      // Minimum press time established... the button must now be RELEASED before continuing.
      if (gblMailbox.networkButton == HIGH) // Button is active high
      { // Still holding: no expiry runs during the hold (Gary,
        // Dec 28, 2026 - the second window starts when this one ends).
      }
      else
      { // Released: NOW the 10 s re-press window starts. It must be
        // pressed again within it to restore the preemie.
           gblScratch.timer2 = millis() + 10000;
           gblMailbox.networkState = WHAT_RESET_PREMIE_AWAITING_ACTIVATION;
        #ifdef CHILD_MONITOR
         WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
        #endif
      }
    // TOC Handle Light color based on network status
    // Network button held at power on - cycle colors while waiting for the button to be released.
      if( gbl_t_flash <= millis() ){
        switch( gblMailbox.networkStateColor)
        {
          case WHAT_LIGHT_BLUE:
            gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
          break; 
          case WHAT_LIGHT_GREEN:
            gblMailbox.networkStateColor = WHAT_LIGHT_RED;
          break; 
          case WHAT_LIGHT_RED:
            gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
          break; 
          default:
            gblMailbox.networkStateColor = WHAT_LIGHT_BLUE;
          break; 
        }
        gbl_t_flash = millis() + 200;
      }
    }//  break;
    
    if(gblMailbox.networkState == WHAT_RESET_PREMIE_AWAITING_ACTIVATION )//    case WHAT_RESET_PREMIE_AWAITING_ACTIVATION:
    {
          default_case = false;  // Used to verify that one of the cases executed.
      // The button is working - it was pressed and released.  When pressed again, reset to preemie.
      if (gblMailbox.networkButton == HIGH) // Button is active high
      { //The button was pressed again.  Reset to PREEMIE mode.
        #ifdef CHILD_MONITOR
        Serial.println(F("reset criteria complete"));
        #endif
        // preemie creation criteria met.   restore to preemie state, and continue with program initialization
        // PROPOSED (Nov 25, 2026): the abandon is now a handshake, not a
        // fire-and-forget. Send ABANDON_CHILD_05 (proof of the latchkey, never
        // the latchkey itself), then WAIT in WHAT_RESET_PREMIE_AWAITING_CONFIRM
        // for the parent's REPLY_ABANDON_CONFIRM_03 - which the parent sends
        // only after blanking the slot AND saving it to EEPROM - before
        // wiping this device. Bounded retries, then the wipe happens anyway:
        // leaving is a local act and is never hostage to the parent.
        Tx_ABANDON_TO_PARENT();
        gblRxFlags.f_REPLY_ABANDON_CONFIRM_03 = false;   // Clear the message flag so only a fresh confirmation counts.
        _st_AbandonTries = 1;
        gblScratch.timer1 = millis() + 2000; // Time to wait for the confirmation before re-sending.
        gblMailbox.networkState = WHAT_RESET_PREMIE_AWAITING_CONFIRM;  //
        #ifdef CHILD_MONITOR
         WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
        #endif

      }// End if the button was pressed.
      else
      { // If the button is never pressed again, have the restore time out.
      if(gblScratch.timer2 <= millis() )
        { // Button was never released.
          // The network button is not functioning properly.
          #ifdef CHILD_MONITOR
          Serial.println(F("button not re-pressed"));
          #endif
           gblMailbox.networkState = WHAT_PRE_NETWORK_ERROR;  //
        }
      }
    // TOC Handle Light color based on network status
    // Preemie reset started. Pressing again activates.  fast flash green until activated.
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 50 );
    }//  break;

   // ************************************************************************
    // PROPOSED (Nov 25, 2026): the leaver waits for its abandon to be
    // confirmed. The parent confirms only after the slot is blanked AND saved,
    // so a confirmed leaver knows its old address is genuinely free - for a
    // replacement, or for a trunk re-offer - before it wipes itself.
    if(gblMailbox.networkState == WHAT_RESET_PREMIE_AWAITING_CONFIRM )
    {
          default_case = false;  // Used to verify that one of the cases executed.
      if (gblRxFlags.f_REPLY_ABANDON_CONFIRM_03)
      { // The parent has released the slot, durably. Wipe and restore preemie state.
        gblRxFlags.f_REPLY_ABANDON_CONFIRM_03 = false; // clear the message flag when it is used.
        #ifdef CHILD_MONITOR
          Serial.println(F("abandon confirmed"));
        #endif
        WHAT_CompletePreemieReset();
      }
      else if (gblScratch.timer1 <= millis())
      { // No confirmation yet. Re-send a bounded number of times, then reset anyway.
        if (_st_AbandonTries < 3)
        {
          Tx_ABANDON_TO_PARENT();
          _st_AbandonTries++;
          gblScratch.timer1 = millis() + 2000;
          #ifdef CHILD_MONITOR
            Serial.println(F("abandon re-sent"));
          #endif
        }
        else
        {
          #ifdef CHILD_MONITOR
            Serial.println(F("abandon unconfirmed - resetting"));
          #endif
          WHAT_CompletePreemieReset();
        }
      }
    // TOC Handle Light color based on network status
    // Solid green (Dec 8, 2026, Gary): the second press has been TAKEN - the lamp changes the moment the press registers, so the operator can see the press landed. The armed wait above keeps the fast flash; this state holds solid until the wipe completes.
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 1000,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 1000 );
    }//  break;

    if(gblMailbox.networkState == WHAT_PREEMIE_RESTORED )//     case WHAT_PREEMIE_RESTORED:
    {
          default_case = false;  // Used to verify that one of the cases executed.
      if(gblScratch.timer2 <= millis() )
        { // Preemie restoration is complete, and indication was given to user.
           gblMailbox.networkState = WHAT_PRE_PREEMIE_NETWORK_SEARCH;  //
        }
    // TOC Handle Light color based on network status
    // Preemie state is restored. Hold the light green as an indication.
        //gblMailbox.networkStateColor = WHAT_LIGHT_GREEN; 
        _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 50 );
      }//  break;

/**********************************************************************************/
/**********************************************************************************/
/**********************************************************************************/
// TOC PREEMIE operations 
      // ++++++++++++   New preemie has not seen a network yet     ++++++++++++
    if(gblMailbox.networkState == WHAT_PRE_PREEMIE_NETWORK_SEARCH )//       case WHAT_PRE_PREEMIE_NETWORK_SEARCH:
    {
          default_case = false;  // Used to verify that one of the cases executed.
          //The preemie trying to join the network. Use the reusable message to watch for another network.
          // gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
          _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_OFF,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 50 );

           gblRxFlags.f_NETWORK_ALERT_PREEMIE_03 = false;   // Clear the message reception flag.
            gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = false;    // Clear the message reception flag.
            // ATTEMPT IDENTITY (Dec 15, 2026 replace-ready; extended to
            // EVERY preemie Dec 31, 2026, bridge COM7 bench): a preemie
            // keeps its temp ID across search cycles (SEEN_WAIT timeout
            // included) until it joins, founds, is abandoned, or loses
            // power - the members' engagement binding must stay valid
            // across the operator's press timing. Re-rolling every cycle
            // let a lagging binding offer to a dead attempt (guided
            // Replace run two), and for an ordinary preemie it deadlocked
            // outright: members bound to temp E93F, bridge timed out and
            // re-rolled to 23BA, every mismatched search reset the member
            // engagement timer while the binding was protected from the
            // new temp, so the press allow echoed E93F forever.
            if (gblJoining.tempID == 0xFFFF)
              gblJoining.tempID = (uint16_t)WHAT_Random32();  // STEP 1 (Nov 24, 2026): a fresh temp ID for this join attempt - it rides in every search broadcast and must be echoed by the allow, the offers, and the accept.
            gbl_t_flash = millis();
            gblMailbox.networkState = WHAT_PREEMIE_NETWORK_SEARCH;  // request joining any network that might be availble.

          #ifdef CHILD_MONITOR
          WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
          #endif
    }//    break;      

    if(gblMailbox.networkState == WHAT_PREEMIE_NETWORK_SEARCH )//       case WHAT_PREEMIE_NETWORK_SEARCH:
    {
          default_case = false;  // Used to verify that one of the cases executed.
        // TOC PREEMIE operations 
                // New device.  request joining any network that might be availble.
                // This is a "preemie" - this device is hoping to join a network, and repeatedly sends a request to join.
          if( gbl_t_flash <= millis() ) // If flash timer expired...
          {
    // TOC    Request Joining Network 
              // Tx.PANID and Tx.SOURCEADDRESS are defaulted to 0xFFFF
              WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
              _WHAT_Tx_Packet.WHAT_MAC_MESSAGE; 
              //WHAT_set_pan(gblNetwork.panID);
              //WHAT_set_SourceAddress(mySourceAddress);
              _WHAT_Tx_Packet.pan_id = 0xFFFF;
              _WHAT_Tx_Packet.destination = 0xFFFF;
              _WHAT_Tx_Packet.sourceaddress = 0xFFFF;
              uint8_t _index = 0;
              _WHAT_Tx_Packet.payload[_index++] = 7; //Total payload length (including this byte) - PROPOSED (Nov 25, 2026): was 6 before the flags byte was appended.
              _WHAT_Tx_Packet.payload[_index++] = 6; //MID length (including this byte) - PROPOSED (Nov 25, 2026): was 5.
              _WHAT_Tx_Packet.payload[_index++] = highByte(REQUEST_JOIN_NETWORK_03);
              _WHAT_Tx_Packet.payload[_index++] = lowByte(REQUEST_JOIN_NETWORK_03);
              _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.tempID);  // STEP 1 (Nov 24, 2026): this attempt's temp ID.
              _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.tempID);
              _WHAT_Tx_Packet.payload[_index++] = gblJoining.replaceIntent ? 1 : 0;  // PROPOSED (Nov 25, 2026): flags byte - 0x01 = this preemie offers itself as a replacement for a lost child (button held at power on). Appended at the end, so older builds reading the temp ID at its fixed offset are unaffected.
              WHAT_TransmitPacket(_WHAT_Tx_Packet);
              // RESTORED UNGATED (Dec 31, 2026, Gary): a lone preemie
              // must say so on serial every search broadcast - during
              // the full test regime silence reads as not sending.
              // CHILD_MONITOR as a whole stays dialed off (Dec 8);
              // this one line is the preemie's proof of life.
              Serial.print(F("Searching for Network ")); Serial.print(millis());
              Serial.print(F(" temp ")); Serial.println(gblJoining.tempID, HEX);  // Dec 31, 2026 (bridge COM7 searching past its own alert/allow/offer): the temp ID rides in the proof-of-life line, so a searching log can be matched against the alert/offer temp echo without guessing which attempt the members bound.
 
               // TOC Handle Light color based on network status
            // Preemie state Looking for available network.  Toggle blue on/off while waiting.
            // Toggle occurs at the same time as a new message is transmitted (once per second)
            // PROPOSED (Nov 25, 2026): a replacement-intent preemie shows steady
            // WHITE instead of the toggle - "I am available to replace a
            // missing unit" - so the operator can tell the two searches apart
            // from across the room.
              if (gblJoining.replaceIntent)
              {
                gblMailbox.networkStateColor = WHAT_LIGHT_WHITE;
              }
              else if(gblMailbox.networkStateColor != WHAT_LIGHT_BLUE )
              {
                gblMailbox.networkStateColor = WHAT_LIGHT_BLUE;
              }
              else
              {
                gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
              }
              gbl_t_flash = millis() + 2000;
           } // End If Flash timer expired

        // ooo One way out is to form a network ooo
        // TOC    Creating a new network 
            if(gblRxFlags.f_REQUEST_JOIN_NETWORK_03)
            { // Another preemie is looking for a network, and this device has not yet joined a network.
              gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = false; // clear the message flag when it is used.
              // STEP 1 TIEBREAK (Nov 24, 2026): if both preemies are still searching when they
              // hear each other, each is 'first to receive' from its own chair, and both would
              // found - seen on the bench Nov 24, 2026, when two fresh uploads founded PANIDs
              // 1F81 and 006B in the same second. The temp ID breaks the symmetry: the LOWER
              // temp ID founds, the other keeps searching and joins the winner's network the
              // normal way. Equal temp IDs (identical devices booted alike can draw the same
              // first random value) re-roll and sit the round out; the next exchange compares
              // fresh values, with the random pools by then stirred apart by radio noise.
              bool _ThisDeviceFounds = true;
              if (WHAT_NeverParent())
              {
                _ThisDeviceFounds = false;  // Never-parent trait (bridge window, AdultChild): never found - keep searching, join an existing network when allowed.
                #ifdef CHILD_MONITOR
                  Serial.println(F("never-parent - not founding"));
                #endif
              }
              // NEVER-PARENT LEAF GATE (Dec 31, 2026, COM7 never NetSeen): the
              // founding tiebreak below is for a preemie that may found.
              // A never-parent never founds, so it must never re-roll
              // its temp ID on an equal heard temp (its own search heard
              // back, or a coincidental match) - re-rolling stranded the
              // members bound to its previous temp, their alert echoed
              // the stale temp, and the alert gate ignored it.
              if (!WHAT_NeverParent() && (gblJoining.heardTempID == gblJoining.tempID))
              {
                gblJoining.tempID = (uint16_t)WHAT_Random32();  // Re-roll my temp ID.
                _ThisDeviceFounds = false;
                #ifdef CHILD_MONITOR
                  Serial.println(F("temp ID match - re-rolled"));
                #endif
              }
              else if (!WHAT_NeverParent() && (gblJoining.heardTempID < gblJoining.tempID))
              {
                _ThisDeviceFounds = false;  // The other preemie holds the lower temp ID - it founds.
                #ifdef CHILD_MONITOR
                  Serial.println(F("other preemie lower - it founds"));
                #endif
              }
              if (_ThisDeviceFounds)
              {
              // Form a new network.
              gblNetwork.panID = (uint16_t) millis();  // Make up a new PANID based on the timer.  This will be a pretty random value.
              WHAT_set_pan(gblNetwork.panID);
          
              //prepare to recieve an ACK request from the chosen PANID. If other devices respond, then this address is already used.
              //re-configure the reusable message to receive an ACK from an existing network.
              gblRegistry.message[gblRegistry.reusableSlot].MessageID = REPLY_ACKNOWLEDGE_03;
              gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_REPLY_ACKNOWLEDGE_03; // Message callback set here to collect the responses
             gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
              gblRxFlags.f_REPLY_ACKNOWLEDGE_03 = false;    // Clear the message flag so only new messages will be used.
              // TOC    Avoiding network conflicts 
                // Now send the ACK request
                // If anything replies, then this network already exists, and a new PANID will be chosen.
                Tx_REQUEST_ACK_03();    // Request an ACK to see if any other device is using this PANID.
                      
                  // Start a delay timer.  If it expires with no ACK reply, this PANID is acceptable.
                gblScratch.timer1 = millis() + _RQST_ACK_DELAY;
                #ifdef CHILD_VERBOSE
                WHAT_MonHex(F("creating PAN "), gblNetwork.panID);
                #endif
                gblMailbox.networkState = WHAT_NETWORK_CREATING;  //Creating network, and delaying to see if this PANID is already used.
              } // End if this device won the founding tiebreak.
            }
                // ooo another way out is to be allowed into an existing network ooo
        // TOC    Network identified, waiting to be allowed 
                 if(gblRxFlags.f_NETWORK_ALERT_PREEMIE_03)
                {
                  gblRxFlags.f_NETWORK_ALERT_PREEMIE_03 = false; // clear the message flag when it is used.
                  gblMailbox.networkState = WHAT_NETWORK_SEEN;
                  #ifdef CHILD_MONITOR
                    Serial.print(F("network seen"));
                  #endif
               }
      }//  break;

     // ++++++++++++   Preemie is forming a network      ++++++++++++
     if(gblMailbox.networkState == WHAT_NETWORK_CREATING )//     case WHAT_NETWORK_CREATING:
     {
          default_case = false;  // Used to verify that one of the cases executed.
        // TOC    Creating a new network 
      // This device created a network, and sent an ACK request to verify its PANID is not used.
      // wait here for a period of time, and if no reply arrives, then make the network.
      // A reusable message is monitored for this reception. It was registered in "WHAT_PREEMIE_NETWORK_SEARCH".
      //gblRegistry.message[gblRegistry.reusableSlot].MessageID = REPLY_ACKNOWLEDGE_03;
      //gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_REPLY_ACKNOWLEDGE_03; // Message callback set here to collect the responses
      if( gblRxFlags.f_REPLY_ACKNOWLEDGE_03)
        {// Ack seen.  try a different address.
          // As a preemie converting to a network creator, this device will send a
          // request for ACK to see if the PANID it chose is already used.
          // So, this message should NOT be recieved, (because to get to this point,
          //  2 preemies are within range of each other, and they have not been accepted into another
          //  network, and the new PANID is randomly chosen, so it will probably not match.
          // But if it DOES happen, just try a different PANID.
          gblRxFlags.f_REPLY_ACKNOWLEDGE_03 = false; // clear the message flag when it is used.
          gblNetwork.panID = (uint16_t) millis();  // Make up a -new- PANID based on the timer.  This will be a pretty random value.
          WHAT_set_pan(gblNetwork.panID);
          Tx_REQUEST_ACK_03();    // Request an ACK to see if any other device is using this PANID.
      
          // Start a delay timer.  If it expires with no ACK reply, this PANID is acceptable.
          gblScratch.timer1 = millis() + _RQST_ACK_DELAY;
        #ifdef CHILD_MONITOR
        WHAT_MonDec(F("new PANID "), millis());
        #endif
        }
        if (gblScratch.timer1 <= millis())
        {
          //Use the current PANID and leave PREEMIE mode.
          //Serial.print(gblScratch.timer1); Serial.print(" <- Timer     millis-> "); Serial.println(millis());
          //WHAT_Default_EEPROM_Values();
          mySourceAddress = 0;  // When forming a new network, start with the address 0x0000
          gblNetwork.parentAddress = 0;  // This is the only device that is its own parent.
          myLatchKeyNumber = WHAT_Random32();  // STEP 1 (Nov 24, 2026): was (uint16_t)millis() - a 16-bit value anyone could guess from uptime. This device will make its own latchkey number (which really can not be used, because no one will know it.
          //myChildIndex = 0;             // When forming a new network, this device will start with no children.
          WHAT_set_SourceAddress(mySourceAddress);
          gblJoining.replaceIntent = false;  // PROPOSED (Nov 25, 2026): a founder is nobody's replacement - the intent ends here.

          //Serial.print("Pre-Store PANID:0x"); Serial.println(gblNetwork.panID);
          WHAT_StoreEEPROM();
          // Gary Dec 31, 2026: founding identity always on serial (was
          // CHILD_MONITOR-gated) - PANID/address/parent are the test record.
          WHAT_MonHexC(F("network created PAN "), gblNetwork.panID); WHAT_MonHexC(F(" me "), mySourceAddress); WHAT_MonHex(F(" parent "), gblNetwork.parentAddress);
          #ifdef CHILD_MONITOR
          Serial.println(F("EEPROM stored"));
          #endif

          //gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Control will transition to the program loop from here.
          gblScratch.timer1 = millis()+ 1000; // This will hold the indication of successful creation.
          gblMailbox.networkState = WHAT_NETWORK_CREATED; //This device created a network.
        }

        // TOC Handle Light color based on network status
        // This node is creating a network and becoming node 0000.
        // Fast blue blink is the indication.
       _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_BLUE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 100 );

       }//  break;

      // ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      // ++++++++++++  Network was created by this device  ++++++++++++
     if(gblMailbox.networkState == WHAT_NETWORK_CREATED )//      case  WHAT_NETWORK_CREATED:
     {
           default_case = false;  // Used to verify that one of the cases executed.
          //gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
          _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 1000,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 1000 );

          if( gblScratch.timer1 <= millis() )  //THis is set in "WHAT_NETWORK_CREATING"
          {

            _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_OFF,/*Light Color 1 time*/ 10,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 10 );
           gblMailbox.networkState = WHAT_PRE_NET_ALIVE;  // After creation has been indicated, go to live operations.
          }
      }//  break;

      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      // ++++++++++++   Preemie is joining a network      ++++++++++++
      if(gblMailbox.networkState == WHAT_NETWORK_SEEN )//      case WHAT_NETWORK_SEEN:
      {
          default_case = false;  // Used to verify that one of the cases executed.
        // TOC    Network identified, waiting to be allowed 
              gblScratch.timer1 = millis() + 60000; // During this time, collects offered child addresses and waits for network button press.
              #ifdef CHILD_MONITOR
              Serial.println(F("preemie sees network"));
              #endif
              // This is the initial run through for this state.
              // Keep an eye out for offered child slots.
              gblJoining.panID = 0xFFFF; // These are collected in  Rx_PROPOSE_CHILD_NUMBER_07 to
              gblJoining.sourceAddress = 0xFFFF; // identify the lowest offered address seen.
              gblJoining.latchkey = 0xFFFFFFFF;
              gblJoining.replaceOfferReceived = false; // PROPOSED (Nov 25, 2026): a fresh collection round - no replacement offer taken yet.
              gblRegistry.message[gblRegistry.reusableSlot].MessageID = NETWORK_ALLOW_PREEMIE_04;  // these are prospective parents offering free addresses.
              gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_NETWORK_ALLOW_PREEMIE_04; // Message callback set here to collect the responses
             gblMailbox.networkStateColor = gblJoining.replaceIntent ? WHAT_LIGHT_WHITE : WHAT_LIGHT_OFF;  // PROPOSED FIX (Nov 26, 2026): keep the replacement WHITE unbroken through this entry pass too.
             #ifdef CHILD_VERBOSE
             WHAT_MonDec(F("reusable slot "), gblRegistry.reusableSlot);
                //Serial.print(F("Response Timeout : ")); Serial.println(millis());
              #endif
               gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false;   // Clear the message reception flag.

              gblMailbox.networkState = WHAT_NETWORK_SEEN_WAIT;
   
      }//   break;

       if(gblMailbox.networkState == WHAT_NETWORK_SEEN_WAIT )//     case WHAT_NETWORK_SEEN_WAIT:
       {
          default_case = false;  // Used to verify that one of the cases executed.
            if (gblScratch.timer1 <= millis())
            {
              // When the LONG timeout occurs, revert to the request state.
              gblMailbox.networkState = WHAT_PRE_PREEMIE_NETWORK_SEARCH;
              #ifdef CHILD_MONITOR
              WHAT_MonDec(F("button not pressed "), millis());
              #endif
            }
            if(gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04)
            {// This preemie has been accepted to a network.
              // Get a parent address from the new network.
              //Serial.println(F("Preemie gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04"));
              gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false; // clear the message flag when it is used.
              #ifdef CHILD_VERBOSE
              WHAT_MonHex(F("offered PAN "), gblJoining.panID);
                //Serial.print(F("Response Timeout : ")); Serial.println(millis());
              #endif
               if (gblJoining.panID < 0xFFFF) // Only do this if a PANID was offered.
                {
                  // Other network members on this network seeing the NETWORK_ALLOW_PREEMIE_04 will send a proposed child address.
                  // note that the allowing node will send a proposed child number in the same messages as the allow message.
                  //  because of that, the _offered values must be reset prior to being allowed. (usually done in Network seen)
                  gblMailbox.networkState = WHAT_PRE_NETWORK_ALLOW_PREEMIE_04; // A valid PAN ID was offered.
                 }
            }

                // If an abort message is recieved, return to the beginning.
                if(gblRxFlags.f_NETWORK_JOIN_ABORT_03) 
                {
                  gblRxFlags.f_NETWORK_JOIN_ABORT_03 = false; // clear the message flag when it is used.
                  //gblMailbox.networkState = WHAT_PRE_REQUEST_JOIN_NETWORK_03; // If nothing offered a child slot, return to being a preemie.
                  gblMailbox.networkState = WHAT_PRE_NETWORK_ERROR; //Give the lamp color/text that indicates that the connection was aborted. (FIX, Nov 27, 2026: moved out of the #ifdef CHILD_MONITOR below - a state change must not depend on a monitor switch; same defect species as the FullLink REJECT fix. The print stays gated.)
                #ifdef CHILD_MONITOR
                  //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
                  Serial.println(F("join abort flag"));
                #endif
                }
                // TOC Handle Light color based on network status
                // This node is joining an existing network.
                // blue/green alternation is the indication.
                // PROPOSED FIX (Nov 26, 2026): a replacement-intent preemie
                // spends this whole wait here, not in the search state - the
                // green/blue alternation repainted the lamp every pass and
                // the steady WHITE set in the search state never survived
                // long enough to be seen (bench, Nov 26, 2026). Hold WHITE
                // through the wait as well; the join states take the lamp
                // back over once an offer is actually accepted.

       if (gblJoining.replaceIntent)
       {
         // REPLACEMENT PAIRING (Nov 26, 2026, Gary): once a network is in
         // earshot, a replacement-intent preemie alternates WHITE/RED - the
         // same pairing pattern the lost child's parent shows - instead of
         // the steady WHITE of its blind search.
         _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_WHITE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_WHITE,/*Light Color 2 time*/ 100 );
       }
       else
       {
         _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_BLUE,/*Light Color 2 time*/ 100 );
       }

      }// break;
        
      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      // ++++++++++++  Preemie is waiting for a proposed ID    ++++++++++++
       if(gblMailbox.networkState == WHAT_PRE_NETWORK_ALLOW_PREEMIE_04 )//       case WHAT_PRE_NETWORK_ALLOW_PREEMIE_04:
       {
          default_case = false;  // Used to verify that one of the cases executed.
          gblScratch.timer1 = millis() + 5000;   // Wait this amount of time before accepting the lowest offered source address.
          gblMailbox.networkState = WHAT_NETWORK_JOINING;
          #ifdef CHILD_MONITOR
          WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
          #endif
       }//break;

      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
        if(gblMailbox.networkState == WHAT_NETWORK_JOINING )//     case WHAT_NETWORK_JOINING:
        {
           default_case = false;  // Used to verify that one of the cases executed.
        // TOC    Accepted to existing network 
            // A button on the network has permitted this preemie to join.
            // This preemie waits to allow several proposals, then responds with acceptance of the lowest proposed address.
            // the re-usable timer set in "WHAT_PRE_NETWORK_ALLOW_PREEMIE_04" will serve as a delay while the child proposal addresses are collected.
              if (gblScratch.timer1 <= millis()) //Wait a short time after permitted to join to get more proposed addresses.
              {
                //Serial.println(F("Allow Preemie Timer Expired"));
                //Serial.print(F("Offered PANID,PARENT,CHILD:"));Serial.print(gblJoining.panID,HEX);Serial.print(",");Serial.print(gblJoining.parent,HEX);Serial.print(",");Serial.println(gblJoining.sourceAddress,HEX);
               #ifdef CHILD_VERBOSE
               WHAT_MonHex(F("joining PAN "), gblJoining.panID);
                //Serial.print(F("Response Timeout : ")); Serial.println(millis());
              #endif
               if(gblJoining.sourceAddress < 0xFFFF)
                {  
                  // FIX (Nov 24, 2026): the identity is NOT committed here anymore. The offered
                  // PANID/address/parent stay tentative in gblJoining until the parent confirms
                  // with NETWORK_JOIN_COMPLETE_03 (see WHAT_CONFIRM_NEW_CHILD). If confirmation
                  // never comes, this device is still a preemie (identity FFFF, EEPROM untouched)
                  // and the abort path returns it to preemie search on its own.
                  gblRxFlags.f_NETWORK_JOIN_COMPLETE_03 = false;  // FIX (Dec 15, 2026): clear the confirm flag BEFORE the accept goes out, not in WHAT_PRE_CONFIRM_NEW_CHILD. The parent answers immediately, and its JOIN_COMPLETE can land before the next state pass - clearing the flag in PRE_CONFIRM wiped that genuine confirmation, the 1 s window timed out, and the replacement went back to searching while the parent had already committed it (guided Replace bench, Dec 15, 2026: correct JOIN_COMPLETE proof on the air, no proof reply ever, temp ID re-rolling). Rx_NETWORK_JOIN_COMPLETE_03 validates parent, address and proof over THIS attempt's latchkey/nonce, so a flag set after this point can only be this attempt's confirmation.
                  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
                  _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
                  _WHAT_Tx_Packet.pan_id = gblJoining.panID;
                  _WHAT_Tx_Packet.sourceaddress = gblJoining.sourceAddress;
                  myLatchKeyNumber = WHAT_Random32();  // STEP 1 (Nov 24, 2026): was (uint16_t)millis(). Create a random 32-bit latch-key number (tentative until confirmed)
                  gblJoining.confirmNonce = WHAT_Random32();  // STEP 1: the parent must echo a proof over this nonce in NETWORK_JOIN_COMPLETE_03 - proof it stored the latchkey, without re-sending it.
                  //myChildIndex = 0;   // Just in case for some reason this was not already 0 (like if this device was removed from another network).
                  // Now send a message to confirm which parent was chosen.
                  //ACCEPT_PARENT_06
                  _WHAT_Tx_Packet.pan_id = gblJoining.panID;
                  _WHAT_Tx_Packet.sourceaddress = gblJoining.sourceAddress;
                  _WHAT_Tx_Packet.destination = gblJoining.parent;   // Direct this message at the parent that accepted it.
                  // ACCEPT_PARENT_06         0xF005 // 1 byte length, 2 byte command, 2 byte parent, 4 byte latchkey, 1 byte relation type, 4 byte confirm nonce, 2 byte temp ID // preemie accepts offer from parent, and proposes latch key value (STEP 1, Nov 24, 2026: randomly generated, 32-bit - was derived from its timer at 16 bits)
                  uint8_t _index = 0;
                  _WHAT_Tx_Packet.payload[_index++] = 17; //Total payload length (including this byte)
                  _WHAT_Tx_Packet.payload[_index++] = 16; //MID length (including this byte)
                  _WHAT_Tx_Packet.payload[_index++] = highByte(ACCEPT_PARENT_06);   // 1 byte length, 2 byte command, 2 byte child address, 2 byte latchkey // Any device that has open child slots replies to request (REQUEST_JOIN_NETWORK_02).
                  _WHAT_Tx_Packet.payload[_index++] = lowByte(ACCEPT_PARENT_06);  //in order to support multibyte MIDs, put the high byte first.
                  _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.parent); // FIX (Nov 24, 2026): the parent field the documented format calls for was never sent - the parent read the latchkey as the parent address and rejected the join.
                  _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.parent);
                  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _index, myLatchKeyNumber); _index += 4;  // STEP 1 (Nov 24, 2026): the 32-bit latchkey. This is its ONE transmission - inside this button-gated join.
                  _WHAT_Tx_Packet.payload[_index++] = WHAT_PERMANENT;           // All devices are permanent at this point.
                  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _index, gblJoining.confirmNonce); _index += 4;  // STEP 1: confirm nonce - the parent's JOIN_COMPLETE proof is computed over this.
                  _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.tempID);  // STEP 1: temp ID echo - the parent verifies it matches the search it heard.
                  _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.tempID);
                      WHAT_TransmitPacket(_WHAT_Tx_Packet);

                  // FIX (Nov 24, 2026): no WHAT_StoreEEPROM() here - the identity is only
                  // committed (globals + EEPROM) when the join is confirmed.
                  #ifdef CHILD_VERBOSE
                  Serial.println(F("parent chosen"));
                  WHAT_MonHexC(F("PAN "), gblJoining.panID); WHAT_MonHexC(F(" child "), gblJoining.sourceAddress); WHAT_MonHexC(F(" key "), myLatchKeyNumber); WHAT_MonHex(F(" parent "), gblJoining.parent);
                  #endif
                  //gblMailbox.networkButton = LOW;   // indicate that the button is used so it will not roll into the next function.
                  gblMailbox.networkState = WHAT_PRE_CONFIRM_NEW_CHILD;  // Network light to indicate someone else's network was sucessfully joined.

                }
                else
                { // No child address was offered. re-start the preemie process.
                  //Serial.println(F("No Source Address Offered"));
                    gblMailbox.networkState = WHAT_STARTUP;  //blip of red indication network was not joined.
              #ifdef CHILD_MONITOR
                //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
                WHAT_MonDec(F("no child offered "), millis());
              #endif
                }
              }
              //else {Serial.println(gblScratch.timer1 - millis());}
         if (gblJoining.replaceIntent)  // REPLACEMENT PAIRING (Nov 26, 2026, Gary): keep the WHITE/RED pairing pattern through the join itself.
         {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_WHITE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
         }
         else
         {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_BLUE,/*Light Color 1 time*/ 10,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 200 );
         }
  
      }// break;

      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      if(gblMailbox.networkState == WHAT_PRE_CONFIRM_NEW_CHILD )//       case WHAT_PRE_CONFIRM_NEW_CHILD:
      {
           default_case = false;  // Used to verify that one of the cases executed.
          // BIRTH ANNOUNCEMENT (Nov 30, 2026): NETWORK_JOIN_COMPLETE_03 is registered permanently (see WHAT_begin), so no reusable-slot arming is needed here - the permanent callback validates the proof and sets the same flag this state waits on.
          gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
           // FIX (Dec 15, 2026): do NOT clear f_NETWORK_JOIN_COMPLETE_03 here - it was cleared before the ACCEPT was sent, and the parent's confirmation may already have arrived and set it. Clearing it here was the guided-Replace commit race.
        gblScratch.timer1 = millis() + 1000;  // FIX (Nov 24, 2026): was '<=' (a comparison, result discarded) - the confirm window never got set, so 'Join timed out' fired almost immediately.
        gblMailbox.networkState = WHAT_CONFIRM_NEW_CHILD;  //blip of red indication network was not joined.

      }//   break;
      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      if(gblMailbox.networkState == WHAT_CONFIRM_NEW_CHILD )//      case WHAT_CONFIRM_NEW_CHILD:
      {
           default_case = false;  // Used to verify that one of the cases executed.
          if (!gblRxFlags.f_NETWORK_JOIN_COMPLETE_03 && (gblScratch.timer1 <= millis())) //Wait a short time after permitted to join to get more proposed addresses. FIX (Dec 15, 2026): a confirmation already in hand wins over the timeout - it arrived inside the window even if this pass runs after it.
          {
            gblMailbox.networkState = WHAT_PRE_NETWORK_ABORT;  //blip of red indication network was not joined.
            #ifdef CHILD_MONITOR
            //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
            WHAT_MonDec(F("join timeout "), millis());
            #endif
          }
        // If an abort message is recieved, return to the beginning.
          if(gblRxFlags.f_NETWORK_JOIN_ABORT_03) 
          {
            gblRxFlags.f_NETWORK_JOIN_ABORT_03 = false; // clear the message flag when it is used.
            //gblMailbox.networkState = WHAT_PRE_REQUEST_JOIN_NETWORK_03; // If nothing offered a child slot, return to being a preemie.
            gblMailbox.networkState = WHAT_PRE_NETWORK_ABORT;  //blip of red indication network was not joined.
            #ifdef CHILD_MONITOR
            //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
            WHAT_MonDec(F("join abort "), millis());
           #endif
          }
          if(gblRxFlags.f_NETWORK_JOIN_COMPLETE_03)
          {
            gblScratch.timer1 = millis() + 1000;     // Just hold the light red for 1 second to indicate the network join aborted.
            #ifdef CHILD_MONITOR
            WHAT_MonDec(F("join confirmed "), millis());
            #endif
            // FIX (Nov 24, 2026): commit the tentative identity only now that the parent
            // has confirmed this device was added. Before this moment the device was
            // still a preemie in its globals and in EEPROM.
            gblNetwork.panID = gblJoining.panID;
            WHAT_set_pan(gblNetwork.panID);
            mySourceAddress = gblJoining.sourceAddress;
            WHAT_set_SourceAddress(mySourceAddress);
            gblNetwork.parentAddress = gblJoining.parent;
            gblNetwork.parentLastHeardAt = millis();  // SILVER (Dec 3, 2026): the parent watch starts at the commit - a fresh member gets a full lost interval to hear its parent, and any Silver state from a former membership is cleared.
            gblNetwork.parentLost = false;
            gblNetwork.parentUnproven = false;
            gblNetwork.parentProofNonce = 0;
            WHAT_StoreEEPROM();
            gblJoining.successLampUntil = millis() + 1000;  // SUCCESS INDICATION (Gary, Dec 10, 2026): solid green 1 s on the joining child.
            gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false; // BLUE/GREEN LINGER FIX (Dec 18, 2026): my own allow is spent at commit - left latched, NET_ALIVE allow-engaged the newborn into offering 0012 and sitting blue/green 60 s.
            gblJoining.replaceIntent = false;        // PROPOSED (Nov 25, 2026): the intent ends at the join - this device is a member now (an ordinary member, or the replacement for a lost child; either way the offer it took has been honored).
            gblJoining.replaceOfferReceived = false; // PROPOSED (Nov 25, 2026): likewise, the taken-offer marker has done its work.
            // PROPOSED trial (Nov 25, 2026): Gary asked for the assigned address
            // to be printed once the assignment is complete (here, post-commit).
            // Gary Dec 31, 2026: join identity always on serial (was
            // CHILD_MONITOR-gated) - assigned/parent/PAN are the test record.
            WHAT_MonHexC(F("assigned "), mySourceAddress); WHAT_MonHexC(F(" parent "), gblNetwork.parentAddress); WHAT_MonHex(F(" PAN "), gblNetwork.panID);
          // gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
          _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 50 );
          gblMailbox.networkState = WHAT_NEW_CHILD_CONFIRMED;  //blip of red indication network was not joined.
           
          }
      }//    break;
      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  

      if(gblMailbox.networkState == WHAT_NEW_CHILD_CONFIRMED )//      case WHAT_NEW_CHILD_CONFIRMED:
      {
           default_case = false;  // Used to verify that one of the cases executed.
         // SUCCESS INDICATION (Gary, Dec 10, 2026): the lamps must tell the
         // operator they did it right. Solid green for the hold (1 s),
         // reasserted every pass - the replacement bench run left both
         // units flashing red/white after a successful commit because
         // nothing overwrote the pairing pattern in this state. Applies
         // to both sides: the joining child and the accepting parent
         // share this state. Then STARTUP, and NetAlive takes over.
         _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 50 );
         if (gblScratch.timer1 <= millis()) //Wait a short time after permitted to join to get more proposed addresses.
          {
           //gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_OFF,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 50 );
    
            gblMailbox.networkState = WHAT_STARTUP;  //blip of red indication network was not joined.
            //#ifdef CHILD_MONITOR
            //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
            //#endif
          }
      }//  break;

      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      if(gblMailbox.networkState == WHAT_PRE_NETWORK_ABORT )//       case WHAT_PRE_NETWORK_ABORT:
      {
           default_case = false;  // Used to verify that one of the cases executed.
           gblScratch.timer1 = millis() + 1000;     // Just hold the light red for 1 second to indicate the network join aborted.
          // gblMailbox.networkStateColor = WHAT_LIGHT_RED;    
            _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_RED,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 50 );
           gblMailbox.networkState = WHAT_NETWORK_ABORT;  //blip of red indication network was not joined.

       }// break;

      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      if(gblMailbox.networkState == WHAT_NETWORK_ABORT )//      case WHAT_NETWORK_ABORT:
      {
           default_case = false;  // Used to verify that one of the cases executed.
        if (gblScratch.timer1 <= millis()) //Wait a short time after permitted to join to get more proposed addresses.
          {
            //gblMailbox.networkStateColor = WHAT_LIGHT_OFF;   
            _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_OFF,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 50 );

            gblMailbox.networkState = WHAT_STARTUP;
          }
      }//  break;

/**********************************************************************************/
/**********************************************************************************/
/**********************************************************************************/
// TOC    Normal Adult operations 
      if(gblMailbox.networkState == WHAT_PRE_NET_ALIVE )//       case WHAT_PRE_NET_ALIVE:
      {
           default_case = false;  // Used to verify that one of the cases executed.
              // Use the reusable message to respond to ACK requests.
              gblRegistry.message[gblRegistry.reusableSlot].MessageID = REQUEST_ACK_03;     // destination requested to reply with ACK.
              gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_REQUEST_ACK_03; // Message callback set here to collect the responses
              gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
               gblRxFlags.f_REQUEST_ACK_03 = false;          // Clear the message flag so only new messages will be used.
              gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = false; // Clear the message flag so only new messages will be used.
              gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false; // BLUE/GREEN LINGER FIX (Dec 18, 2026): entering NetAlive fresh - an allow latched by the finished attempt (newborn heard its own allow as a preemie; presser heard its repeat) must not allow-engage NET_ALIVE into a phantom offer.
              #ifdef __WHAT_FULLLINK_h
                gblFullLinkRxFlags.f_REQUEST_FULL_LINK_03 = false; // Mark the reception flag as used so it is not duplicated.
              #endif
              gblMailbox.networkState = WHAT_NET_ALIVE;
 
              #ifdef CHILD_MONITOR
               WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
               #endif
               #ifdef CHILD_VERBOSE
               WHAT_MonDec(F("color "), gblMailbox.networkStateColor);
              #endif
      }//  break;
/**********************************************************************************/

       if(gblMailbox.networkState == WHAT_NET_ALIVE )//      case WHAT_NET_ALIVE:
       {
           default_case = false;  // Used to verify that one of the cases executed.
          // If no network activity is currently underway, monitor network button interactions.
            //#define Network_held gblScratch.timer2  //This will not be active while other CASEs are active.
            if (gblRxFlags.f_REQUEST_JOIN_NETWORK_03)   // A preemie is attempting to join the network.
            {
                gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = false; // Mark the reception flag as used so it is not duplicated.
// TOC Join cooldown
                // JOIN COOLDOWN (Nov 27, 2026, Gary): if a join engagement
                // recently ended with no join, stay in NET_ALIVE and let the
                // lamps rest. The one early exit is an allow heard from
                // another member (a human pressed there): the allow flag is
                // latched by the receiver, so this member engages at once.
                // A LOCAL button press deliberately does NOT clear the
                // window: this gate is only sampled when a search arrives,
                // so a press between searches could never be seen here -
                // v2 carried a press clause that could not fire, removed
                // the same day at Gary's word (the window is only 30 s,
                // and the press's real job is the allow inside an
                // engagement). The window IS keyed to the failed
                // attempt's temp ID (Dec 31, 2026): temp IDs are kept
                // across search cycles now, so the key matches the
                // resting attempt and only it - a different preemie
                // searching during the window engages at once. (Nov
                // 27, 2026 it was unkeyed, because temp IDs then
                // re-rolled every cycle and a key could never match.)
                // REPLACEMENT BYPASSES COOLDOWN (Gary, Dec 10, 2026): a
                // replacement preemie asking for THIS parent's lost child
                // is not lamp noise to rest from - the pairing lamp is
                // already promising the operator a press will work, so
                // the engagement must be live when they press. The bench
                // failure: engagement timed out, cooldown ignored the
                // searches, press did nothing, second press minutes
                // later worked. Ordinary preemies still wait out the
                // window exactly as Nov 27 ruled.
                // REPLACEMENT INDICATION (Gary, Dec 14, 2026): once a
                // replacement is seen, NetAlert stops - members without
                // the lost slot do not engage at all (replacement is
                // private to the slot-owning parent), and a never-allow
                // device (bridge window) never NetAlerts for any
                // preemie. A never-parent traveler MAY engage/alert:
                // alerting wakes other members, it does not parent.
                if (WHAT_NeverAllow()
                    || (gblJoining.heardReplaceIntent && !gblMailbox.childLost)
                    || ((gblJoining.joinCooldownUntil > millis()) && (gblJoining.heardTempID == gblJoining.cooldownTempID) && !gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04
                    && !(gblMailbox.childLost && gblJoining.heardReplaceIntent)))
                {
                  #ifdef CHILD_MONITOR
                  Serial.println(F("join cooldown - ignoring"));
                  #endif
                }
                else
                {
                gblJoining.joinCooldownUntil = 0; // Engaging: the cooldown is over.
                gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ;
                #ifdef CHILD_MONITOR
                WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
                #endif
                }
            }
       // PROPOSED (Nov 25, 2026): note what is NOT here - there is no
       // button-erase of a lost child's record (Gary's ruling, Nov 25, 2026,
       // reversing the indication-gated erase sketched earlier the same day).
       // The RED blink is information only. Pressing this device's network
       // button while a child is lost does nothing at all; the lost record
       // leaves the table only by the child's own verified ABANDON, or by a
       // replacement preemie (button held at ITS power on) being accepted
       // with THIS device's button while it asks - the replacement path in
       // WHAT_NEW_CHILD_REQ. A record therefore can never be freed by a
       // button press during a power outage, which is the point.
// TOC Allow-engage offers
            // ALLOW-ENGAGE (Gary, Dec 17, 2026): any press initiates
            // offers from ALL members, preemie keeps lowest (founder
            // fills first). A member that missed the search (collision)
            // used to sit in NET_ALIVE while alert/allow repeated past
            // it, so only the presser offered - bench: COM10 took
            // COM9's 0021 instead of founder 0002. A heard allow now
            // engages NET_ALIVE directly into the offer state; the
            // allow flag stays set so WHAT_NEW_CHILD_REQ acts on it
            // this same pass. A never-parent never allow-engages
            // (engaging here means offering a child address - bridge
            // window and AdultChild alike); replacement stays
            // private to the slot owner (heardReplaceIntent blocks);
            // cooldown yields to a human press elsewhere, exactly as
            // the search gate already ruled.
            if (gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 && !WHAT_NeverParent()
                && !gblJoining.heardReplaceIntent)
            {
                gblJoining.joinCooldownUntil = 0;
                gblScratch.timer1 = millis() + _WHAT_NEW_CHILD_TIME_DELAY;
                gblMailbox.networkState = WHAT_NEW_CHILD_REQ;
                #ifdef CHILD_MONITOR
                WHAT_MonState();
                #endif
            }
            // PRESS-TO-ENGAGE REPLACEMENT (Gary, Dec 10, 2026): while the
            // pairing lamp shows (lost child + replacement intent heard),
            // a press on THIS parent engages the replacement at once -
            // it must not fall through to FullLink linking, which is
            // what the bench press did (peers blinked green, nothing
            // else happened). The held button is then sampled in
            // WHAT_NEW_CHILD_REQ as the arming press.
// TOC Press refusal print
            // PRESS REFUSAL PRINT (Dec 15, 2026): a press in NET_ALIVE
            // that cannot engage a replacement used to be silent, and
            // three different gates looked identical from outside.
            // Name the gate on the press edge, rate-limited: whether a
            // child is lost here, whether replacement intent was
            // heard, and how old the attempt binding is.
            {
              static bool _pressWasHigh = false;
              static uint32_t _pressPrintAt = 0;
              bool _pressHigh = (gblMailbox.networkButton == HIGH);
              if (_pressHigh && !_pressWasHigh
                  && !(gblMailbox.childLost && gblJoining.heardReplaceIntent
                       && !WHAT_NeverParent() && !WHAT_NeverAllow())
                  && ((uint32_t)(millis() - _pressPrintAt) >= 5000))
              {
                _pressPrintAt = millis();
                Serial.print(F("press in NET_ALIVE, no replacement engagement: childLost "));
                Serial.print(gblMailbox.childLost ? 1 : 0);
                Serial.print(F(" replaceIntent "));
                Serial.print(gblJoining.heardReplaceIntent ? 1 : 0);
                Serial.print(F(" bindingAgeMs "));
                if (gblJoining.heardTempIDAt == 0) Serial.println(F("none"));
                else Serial.println((uint32_t)(millis() - gblJoining.heardTempIDAt));
              }
              _pressWasHigh = _pressHigh;
            }
            // Trait gate (Jan 1, 2027 - this entry was ungated): a
            // never-parent has no lost slot to give away and a
            // never-allow device gives no consent, so neither
            // press-engages a replacement. (Bridge window is both.)
            if ((gblMailbox.networkButton == HIGH) && gblMailbox.childLost && gblJoining.heardReplaceIntent
                && !WHAT_NeverParent() && !WHAT_NeverAllow())
            {
                gblJoining.joinCooldownUntil = 0;
                gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ;
            }
       #ifdef __WHAT_FULLLINK_h
            // TOC    This Device attempting to link to another device
            else if (gblMailbox.networkButton == HIGH)   // Holding the network button will attempt to "link" this device with another device
            {
                gblMailbox.networkState = WHAT_LINKING; // A holding routine for a linking sequence. Dont do anything else while linking.
                  // This is aslo the ONLY way to get into Linking: Must have a source address<0xFFFF, and must be in "Alive" and the Network button pressed.
            }
            // TOC    Another device is attempting to link to this (or another) device
            if(gblFullLinkRxFlags.f_REQUEST_FULL_LINK_03)
            {
                gblMailbox.networkState = WHAT_LINKING; // A holding routine for a linking sequence. Dont do anything else while linking.
            }
            if(gblFullLinkRxFlags.f_REMOVE_FULL_LINK_03)
            {
                gblMailbox.networkState = WHAT_LINKING; // A holding routine for a linking sequence. Dont do anything else while linking.
            }
       #endif
            if (gblRxFlags.f_REQUEST_ACK_03)      // A preemie is trying to form a network using THIS network's PANID
            {
                gblRxFlags.f_REQUEST_ACK_03 = false; // Mark the reception flag as used so it is not duplicated.
                Tx_REPLY_ACKNOWLEDGE_03(); 
                  // If a device is asking for verification that this network is alive, this is a reply to that request.
            }
            // *****************

           if (gblMailbox.parentLost)     // SILVER (Dec 3, 2026, Gary's priority): a lost (or unproven) parent outranks everything else on this lamp - blink WHITE on/off (the Silver alert) while this device is an orphan. It outranks even the replacement-pairing pattern below: that pattern serves MY lost child, and my lost parent is the bigger trouble - the white blink marks the unit whose neighbourhood holds the problem.
           {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_WHITE,/*Light Color 1 time*/ 500,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 500 );
           }
           else if (gblMailbox.childLost && gblJoining.heardReplaceIntent)     // REPLACEMENT PAIRING (Nov 26, 2026, Gary): this parent has a lost child AND a replacement is out there trying to connect - alternate WHITE/RED, the pairing pattern, which outranks the plain lost-child blink below.
           {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_WHITE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
           }
           else if (gblMailbox.childLost)     // PROPOSED (Nov 25, 2026): a lost child outranks the alive blink - blink YELLOW (the Amber alert, Gary Nov 28, 2026; RED until Nov 29, 2026) on the parent that lost one, until the child returns and proves itself or a replacement takes its place. Indication only: no button act follows from it.
           {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_YELLOW,/*Light Color 1 time*/ 500,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 500 );
           }
           else if (gblJoining.joinCooldownUntil > millis())     // COOLDOWN BREATHING (Gary, Dec 16, 2026): join cooldown used to wear a blue/green blink organics read as NetAlert, yet a press then fails silently. Now slow breathing dim green - alive, waiting, not ready to change. Triangle 3 s, brightness 0..160, all the way off for a moment at the trough (Gary, Dec 16, 2026: deeper), never blue.
           {
           // TOC Cooldown breathing green
           uint16_t _breathPhase = (uint16_t)(millis() % 3000);
           uint16_t _breathTri = (_breathPhase < 1500) ? _breathPhase : (3000 - _breathPhase);
           gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
           gblMailbox.networkStateBrightness = (uint8_t)((_breathTri * 160) / 1500);
           }
           else if(f_gbl_t_NetworkAlive )     // Other nodes seen within the alive timeout - blink GREEN
           {
            // While in the alive state, blink the light every few seconds.
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 5000 );
           }
           else
           {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_BLUE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 5000 );
           }
  
      }//break;
              

// ************************************************************************
// ************************************************************************
// ************************************************************************
// ************************************************************************
// TOC    Child requesting addition to network 
       if(gblMailbox.networkState == WHAT_PRE_NEW_CHILD_REQ )//    case WHAT_PRE_NEW_CHILD_REQ:
       {
           default_case = false;  // Used to verify that one of the cases executed.
          gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = false;
            WHAT_Packet _WHAT_Tx_Packet;    // Create a temporary transmit packet.
            _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
            _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
            _WHAT_Tx_Packet.destination = 0xFFFF;   // Send this to all devices.
            _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source address of this device.
            uint8_t _index = 0;
            _WHAT_Tx_Packet.payload[_index++] = 6; //Total payload length (including this byte)
            _WHAT_Tx_Packet.payload[_index++] = 5; //MID length (including this byte)
            _WHAT_Tx_Packet.payload[_index++] = highByte(NETWORK_ALERT_PREEMIE_03);
            _WHAT_Tx_Packet.payload[_index++] = lowByte(NETWORK_ALERT_PREEMIE_03);
            _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.heardTempID);  // STEP 1 (Nov 24, 2026): the temp ID from the preemie's search, so members who missed the search can still bind their offers to this attempt.
            _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.heardTempID);
            WHAT_SecurityAppendAllow(_WHAT_Tx_Packet, gblJoining.heardTempID);
          WHAT_TransmitPacket(_WHAT_Tx_Packet);
        gblScratch.timer1 = millis() + _WHAT_NEW_CHILD_TIME_DELAY; // allow 30 seconds for a network button to be pressed.
       gblMailbox.networkState = WHAT_NEW_CHILD_REQ;  // In alll cases change to the new state.
        #ifdef CHILD_MONITOR
        WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
        #endif
       }//break;

// ************************************************************************
      if(gblMailbox.networkState == WHAT_NEW_CHILD_REQ )//   case WHAT_NEW_CHILD_REQ:
      {
           default_case = false;  // Used to verify that one of the cases executed.
        // A preemie is trying to join this network.
        // If the network button on this device is pressed, notify the network and child that
        // the operator is allowing it to join.  Also propose a child address (if Available).

        if (gblJoining.heardReplaceIntent && (WHAT_IndicatedLostChild() != 0xFF))  // REPLACEMENT PAIRING (Nov 26, 2026, Gary): a replacement is trying to connect to THIS parent's lost child - WHITE/RED instead of the ordinary blue/green join indication.
        {
        _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_WHITE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
        }
        else
        {
        _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_BLUE,/*Light Color 1 time*/ 500,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 100 );
        }
        //Serial.print(F("gblMailbox.networkState: WHAT_NEW_CHILD_REQ ")); Serial.println(gblMailbox.networkState);
        //gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
        // FRESHNESS = ENGAGEMENT LIVE (Gary, Dec 16, 2026): this state
        // IS the live engagement, so the bound temp ID is the attempt
        // for the whole NetAlert window (60 s), however long ago the
        // search was heard. The Dec 15 gate also demanded a search
        // within WHAT_ATTEMPT_FRESH_MS, but an alerted preemie stops
        // searching and sits quiet in SEEN_WAIT, so the stamp never
        // refreshed and presses after ~10 s were refused stale while
        // the lamp still promised a press window. The stale-binding
        // failure that gate guarded against - a binding rolled back
        // to a dead attempt - is prevented by the engagement binding
        // itself: a different temp ID cannot overwrite it, and an
        // alert never rolls it back. Allowing a temp ID nobody holds
        // anymore is harmless: no ACCEPT comes, the offer times out.
        // Security unchanged: allow still needs a physical press and
        // echoes the bound temp ID. An allow heard from another
        // member is not gated here either: its temp echo already
        // matched ours in the receiver.
        bool _attemptFresh = (gblJoining.heardTempIDAt != 0);
        static bool _stalePressPrinted = false;
        if (gblMailbox.networkButton == LOW) _stalePressPrinted = false;
        if ((gblMailbox.networkButton == HIGH) && !WHAT_NeverAllow() && !_attemptFresh && !_stalePressPrinted)
        {
          _stalePressPrinted = true;
          Serial.print(F("press ignored: no attempt binding, heard temp "));
          Serial.println(gblJoining.heardTempID, HEX);
        }
         if ((gblMailbox.networkButton == HIGH) && !WHAT_NeverAllow() && _attemptFresh) // Button is active high. Never-allow trait: this device never button-allows (a never-parent traveler may: its allow wakes other members to offer).
         {
             WHAT_Packet _WHAT_Tx_Packet;    // Create a temporary transmit packet.
            _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
            _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
            _WHAT_Tx_Packet.destination = 0xFFFF;   // Send this to all devices.
            _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source address of this device.
            uint8_t _index = 0;
            _WHAT_Tx_Packet.payload[_index++] = 7; //Total payload length (including this byte) - STEP 1 (Nov 24, 2026): was 4, which never counted the confirm byte that was already being written.
            _WHAT_Tx_Packet.payload[_index++] = 6; //MID length (including this byte)
            _WHAT_Tx_Packet.payload[_index++] = highByte(NETWORK_ALLOW_PREEMIE_04);
            _WHAT_Tx_Packet.payload[_index++] = lowByte(NETWORK_ALLOW_PREEMIE_04);
            _WHAT_Tx_Packet.payload[_index++] = 1;  // This is a value for confirming allowance.
            _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.heardTempID);  // STEP 1 (Nov 24, 2026): temp ID echo - the preemie verifies this allow is for ITS attempt.
            _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.heardTempID);
            // SIGNED ALLOW FIX (Dec 18, 2026 bench): the signing helper
            // was wired to the ALERT packet only, so every press sent an
            // unsigned allow and keyed members rejected it (preemie still
            // joined: it holds no key yet). Sign the ALLOW itself -
            // epoch+nonce+proof bound to temp ID + presser address.
            WHAT_SecurityAppendAllow(_WHAT_Tx_Packet, gblJoining.heardTempID);
          WHAT_TransmitPacket(_WHAT_Tx_Packet);

            #ifdef CHILD_MONITOR
            WHAT_MonDec(F("button "), gblMailbox.networkButton);
            #endif
         }
        
         // PROPOSED (Nov 25, 2026): the replacement path is checked first. A
         // preemie that declared replacement intent may take over THIS
         // device's indicated lost child's record - but only when THIS
         // device's own network button is the one pressed (a received allow
         // from another member can never give away my lost slot), and the
         // button press above has already broadcast the allow the preemie
         // needs in order to accept at all.
         if (gblJoining.heardReplaceIntent && (gblMailbox.networkButton == HIGH) && !WHAT_NeverParent() && !WHAT_NeverAllow() && _attemptFresh && (WHAT_IndicatedLostChild() != 0xFF))
         {
             gblJoining.replaceOffer = true;
             gblJoining.replaceSlot = WHAT_IndicatedLostChild();
             #ifdef CHILD_MONITOR
               WHAT_MonHex(F("replacement offered "), gblNetwork.children[gblJoining.replaceSlot].ChildAddress);
             #endif
             gblMailbox.networkState = WHAT_PRE_NEW_CHILD_OFFER; //
         }
         else if (!WHAT_NeverParent() && ((gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04) |  ((gblMailbox.networkButton == HIGH) && !WHAT_NeverAllow() && _attemptFresh)))
         {
           // If THIS device or another device allowed a child to join,
           // change to that state - unless never-parent: offering a
           // child address after another member's allow is parenting,
           // and a never-parent (bridge, AdultChild) never offers.
           // It stays engaged (alerting) until the window expires.
           gblJoining.replaceOffer = false;  // PROPOSED (Nov 25, 2026): an ordinary offer attempt - make sure no stale replacement arming survives into it.
           uint8_t _WHAT_Child_Used = isChildAvailable(); // Check and see if a Child location if available. (local since Nov 2026 - was a global)
             if(_WHAT_Child_Used < 0xFF)
             {
             gblMailbox.networkState = WHAT_PRE_NEW_CHILD_OFFER; // 
             }
             else
             {
              #ifdef CHILD_MONITOR
              Serial.println(F("no child to offer"));
              #endif
              gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ; // 
             }
         }
         if(gblRxFlags.f_REQUEST_JOIN_NETWORK_03)
         {
          gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = false;
          // Dec 31, 2026 (bridge COM7 deadlock): only a search for the
          // BOUND attempt refreshes this engagement. Rx_REQUEST_JOIN_
          // NETWORK_03 refreshes heardTempIDAt only when the search temp
          // matches the binding (a different temp cannot overwrite a live
          // engagement), so a fresh stamp is the matched-search proof.
          // A mismatched search used to re-enter PRE_NEW_CHILD_REQ and
          // reset the 60 s timer forever, pinning the member to a dead
          // temp while the preemie searched on under a new one. Now the
          // engagement expires, cooldown runs, and the next search binds
          // fresh. (With the preemie keeping its temp across cycles this
          // is belt-and-suspenders for mixed firmware.)
          if ((gblJoining.heardTempIDAt != 0)
              && ((uint32_t)(millis() - gblJoining.heardTempIDAt) <= (uint32_t)WHAT_ATTEMPT_FRESH_MS))
          {
           #ifdef CHILD_MONITOR
           Serial.println(F("still requesting - reTx allow"));
           #endif
           gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ;
          }
         }
    // TOC    Network identified, waiting to be allowed
         if (gblScratch.timer1 <= millis()) //Timer set when a child request is seen.  there is 30seconds to connect.
         { // If the timer expires while in this state, return to normal operations.
           #ifdef CHILD_MONITOR
           Serial.println(F("allow expired"));
           #endif
           gblJoining.cooldownTempID = gblJoining.heardTempID; gblJoining.joinCooldownUntil = millis() + WHAT_JOIN_COOLDOWN_MS;   // JOIN COOLDOWN (Nov 27, 2026; keyed Dec 31, 2026): this engagement ended with no join - arm the quiet window for THIS attempt temp only.
           gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Reset to the "normal" state when the timer expires.
         }
      }//break;

// ************************************************************************
      if(gblMailbox.networkState == WHAT_PRE_NEW_CHILD_OFFER )//    case WHAT_PRE_NEW_CHILD_OFFER:
      {
            default_case = false;  // Used to verify that one of the cases executed.
          // Trait backstop (Jan 1, 2027): however this state was
          // reached, a never-parent does not offer. Stand down.
          if (WHAT_NeverParent())
          {
            gblJoining.replaceOffer = false;
            gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false;
            gblMailbox.networkState = WHAT_PRE_NET_ALIVE;
          }
          else
          {
         // If this device is already a member of the network,
          //and this or some other device has indicated that it sees the new child, offer an address for the new child.
          gblRegistry.message[gblRegistry.reusableSlot].MessageID = ACCEPT_PARENT_06;   // This message comes once the network button is pressed.
          gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_ACCEPT_PARENT_06; // Message callback set here to collect the responses
          gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
 
          gblRxFlags.f_ACCEPT_PARENT_06 = false;   // Clear the message reception flag.
          #ifdef CHILD_MONITOR
          Serial.println(F("Offering child"));
          #endif
          // Inform the network that this device has a child spot open while a preemie is trying to join.
          gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false; // clear the message flag when it is used.
          gblScratch.timer1 = millis() + _WHAT_NEW_CHILD_TIME_DELAY;  //This state will only remain active a short time.
          // PROPOSED (Nov 25, 2026): a new offer attempt re-runs any claim check from scratch.
          gblJoining.claimCandidate = 0xFFFF;
          gblJoining.claimPending = false;
          gblJoining.claimPassed = false;
          gblJoining.claimIsTrunk = false;   // THE GUARD (Nov 30, 2026): no candidate is under check yet, and none has been found claimed this attempt.
          gblJoining.claimSkipMask = 0;
          gblJoining.claimExhausted = false;
          // Send out a proposal for a child
          Tx_PROPOSE_CHILD_NUMBER_05();
          // There are seperate state machines for preemies and members, each handle the NETWORK_ALLOW_PREEMIE_04 state, but in different state machines.
          gblMailbox.networkState = WHAT_NEW_CHILD_OFFER; // Wait to see if child accepts offer.
          } // End never-parent backstop else.
      }//break;

 // ************************************************************************ 
      if(gblMailbox.networkState == WHAT_NEW_CHILD_OFFER )//     case WHAT_NEW_CHILD_OFFER:
      {
           default_case = false;  // Used to verify that one of the cases executed.
// TOC    New child allowed to be added to network 
      // The network has approved for the new child to be added and THIS device has an available child slot.
      // A proposed child address was sent.  The child will now decide which parent it wants.
      
      // PROPOSED (Nov 25, 2026): an offer waits on its ACK claim check first.
      // THE GUARD (Nov 30, 2026): every offered address is claim-checked -
      // trunk candidates since Nov 25, 2026, fill candidates from today.
      if (gblJoining.claimExhausted)
      { // Every fill candidate this attempt was already claimed (on the air,
        // or standing in my own table): there is nothing safe to offer.
        gblJoining.claimExhausted = false;
        #ifdef CHILD_MONITOR
          Serial.println(F("no child to offer"));
        #endif
        gblMailbox.networkState = WHAT_PRE_NET_ALIVE;
      }
      if (gblJoining.claimPending)
      {
        if (gblRxFlags.f_REPLY_ACKNOWLEDGE_03 && (gblJoining.ackSourceAddress == gblJoining.claimCandidate))
        { // The address itself answered - it is already claimed.
          gblJoining.claimPending = false;
          gblRxFlags.f_REPLY_ACKNOWLEDGE_03 = false;
          if (gblJoining.claimIsTrunk)
          { // A claimed trunk ends the offer - there is no next trunk to try.
            #ifdef CHILD_MONITOR
              Serial.print(F("Trunk address already claimed: 0x")); Serial.println(gblJoining.claimCandidate,HEX);
            #endif
            gblMailbox.networkState = WHAT_PRE_NET_ALIVE;
          }
          else
          { // THE GUARD: a claimed fill address is SKIPPED, not fatal - mask
            // its slot and let the proposer hunt the next candidate (which
            // gets its own claim check). If none is left, the proposer sets
            // claimExhausted and the check above stands this state down.
            #ifdef CHILD_MONITOR
              WHAT_MonHex(F("claimed - skipping "), gblJoining.claimCandidate);
            #endif
            gblJoining.claimSkipMask |= ((uint16_t)1 << gblJoining.claimSlot);
            Tx_PROPOSE_CHILD_NUMBER_05();
          }
        }
        else if (millis() >= gblJoining.claimDeadline)
        { // Silence for the full window: the address is free. Offer it now.
          gblJoining.claimPending = false;
          gblJoining.claimPassed = true;
          Tx_PROPOSE_CHILD_NUMBER_05();
          gblScratch.timer1 = millis() + _WHAT_NEW_CHILD_TIME_DELAY;  // Fresh window for the preemie to accept the offer.
        }
      }

      if (gblJoining.heardReplaceIntent && (WHAT_IndicatedLostChild() != 0xFF))  // REPLACEMENT PAIRING (Nov 26, 2026, Gary): the pairing pattern holds while the replacement's offer is outstanding.
      {
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_WHITE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
      }
      else
      {
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 500,/*LightColor2 */ WHAT_LIGHT_BLUE,/*Light Color 2 time*/ 100 );
      }

      if (gblScratch.timer1 <= millis()) //Timer set when a network button was pressed.  there is 30seconds to connect.
        {
            #ifdef CHILD_MONITOR
            Serial.println(F("new child timeout"));
            #endif
            gblJoining.replaceOffer = false;        // PROPOSED (Nov 25, 2026): the attempt is over - disarm any replacement offer and forget the heard intent.
            gblJoining.heardReplaceIntent = false;  // PROPOSED (Nov 25, 2026): the next attempt latches its own.
            gblJoining.cooldownTempID = gblJoining.heardTempID; gblJoining.joinCooldownUntil = millis() + WHAT_JOIN_COOLDOWN_MS;   // JOIN COOLDOWN (Nov 27, 2026; keyed Dec 31, 2026): the offer was not taken - arm the quiet window for THIS attempt temp only.
            gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Reset to the "normal" state when the timer expires.
        }
        if(gblRxFlags.f_ACCEPT_PARENT_06)
        {
          gblRxFlags.f_ACCEPT_PARENT_06 = false;    // clear the message flag when it is used.
          // whether the device accepted THIS device as a parent or not, indicate that this state is completed.
          #ifdef CHILD_MONITOR
          Serial.println(F("new child accepted"));
          #endif
            //Serial.println(F("Child accepted."));
            //Serial.println(F("PANID\tMyChild\tmyLatchkey\tmyRelationship"));
            //Serial.print(gblNetwork.panID);Serial.print(gblNetwork.children[_myChild_available_Index].ChildAddress);Serial.print(gblNetwork.children[_myChild_available_Index].LatchKeyValue);Serial.println(gblNetwork.children[_myChild_available_Index].RelationshipType);
             // Broadcast (the Birth Announcement): the unconfirmed child's address
             // is still FFFF, so the broadcast copy is the one it can receive.
             // (Built by Tx_JOIN_COMPLETE_03 since Nov 30, 2026; the child address
             // and the proof values are handed off by Rx_ACCEPT_PARENT_06 in the
             // scratch fields - the proof is WHAT_Mix32(latchkey, confirm nonce,
             // PANID | child address), never the latchkey itself.)
             Tx_JOIN_COMPLETE_03(0xFFFF, mySourceAddress, gblScratch.u16_1, WHAT_Mix32(gblScratch.u32_1, gblScratch.u32_2, (((uint32_t)gblNetwork.panID) << 16) | gblScratch.u16_1));
           #ifdef CHILD_MONITOR
           Serial.print(F("\nbirth announcement"));
           #endif
           gblScratch.timer1 = millis() + 1000;  // SUCCESS INDICATION (Gary, Dec 10, 2026): 1 s solid green on the parent too, matching the child's hold. (FIX history Nov 24, 2026: was '<=' comparison, result discarded.)
          gblMailbox.networkState = WHAT_NEW_CHILD_CONFIRMED; // return to normal light operation.
        }
     
      }//break;

// ************************************************************************
      if(gblMailbox.networkState == WHAT_PRE_NETWORK_ERROR )//     case WHAT_PRE_NETWORK_ERROR:
      {
            default_case = false;  // Used to verify that one of the cases executed.
       // Something unexpected happened.  Flash the red light for a bit, then return to preemie check.
          #ifdef CHILD_MONITOR
          Serial.println(F("network error"));
          #endif
          gblScratch.timer1 = millis() + 5000; // Keep it green for several seconds.
          gblMailbox.networkState = WHAT_NETWORK_ERROR;  //blip of red indication network was not joined.
          //gblMailbox.networkStateColor = WHAT_LIGHT_RED;    
          _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_RED,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 50 );

      }// break;
// ************************************************************************
      if(gblMailbox.networkState == WHAT_NETWORK_ERROR )//     case WHAT_NETWORK_ERROR:
      {
           default_case = false;  // Used to verify that one of the cases executed.
        // Something unexpected happened.  Flash the red light for a bit, then return to preemie check.
              if (gblScratch.timer1 <= millis()) //Timer set when a network button was pressed.  there is 30seconds to connect.
              {
                  #ifdef CHILD_MONITOR
                  Serial.println(F("returning to startup"));
                  #endif
                gblMailbox.networkState = WHAT_STARTUP;  //After the red light expires, return to the startup state.
              }
        }//break;
// ************************************************************************
        if(gblMailbox.networkState == WHAT_LINKING )//     case WHAT_LINKING:
        {
           default_case = false;  // Used to verify that one of the cases executed.
          #ifdef __WHAT_FULLLINK_h
            WHAT_LinkCheck();
            if(gblFullLink.state == WHAT_NO_LINK)
            {
              gblMailbox.networkState = WHAT_NET_ALIVE;
            }
          #endif
          #ifndef __WHAT_FULLLINK_h
            gblMailbox.networkState = WHAT_STARTUP;
          #endif
        }//break;

     if(default_case == true)
     {
       //Serial.print(F("Unhandled PREEMIE state:"));Serial.println(gblMailbox.networkState);
       // If in an invalid state, revert to being a preemie.
         #ifdef CHILD_MONITOR
         //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
         WHAT_MonState();   // SIZE (Nov 29, 2026): an unknown state prints its number alone (no name in the table).
       #endif
       //gblMailbox.networkState = WHAT_PRE_REQUEST_JOIN_NETWORK_03; // If nothing offered a child slot, return to being a preemie.
       gblMailbox.networkState = WHAT_PRE_NETWORK_ERROR;  //blip of red indication network was not joined.
      }// break;

 //  }// End Switch
      
  // //Look for other messages of interest:
  // if(gblRxFlags.f_REQUEST_JOIN_NETWORK_03)
  // {
  //   gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = false; // clear the message flag when it is used.
  //   // Send Network Alert.
  //   WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  //   _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
  //   // In all cases, if a child address is being proposed, also inform the network that a preemie wants to join.
  //   // In addition to proposing a child, tell the entire network that a child is trying to join:
  //   _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
  //   _WHAT_Tx_Packet.destination = 0xFFFF;   // Send this to all devices.
  //   _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source ddress of this device.
  //   uint8_t _index = 0;
  //   _WHAT_Tx_Packet.payload[_index++] = 5; //Total payload length (including this byte)
  //   _WHAT_Tx_Packet.payload[_index++] = 4; //MID length (including this byte)
  //   _WHAT_Tx_Packet.payload[_index++] = highByte(NETWORK_ALERT_PREEMIE_03);
  //   _WHAT_Tx_Packet.payload[_index++] = lowByte(NETWORK_ALERT_PREEMIE_03);
  //    WHAT_TransmitPacket(_WHAT_Tx_Packet);
     
   
  //  }// end if my proposed address is valid.

  //  if(gblRxFlags.f_NETWORK_ALERT_PREEMIE_03)
  //  {
  //     gblRxFlags.f_NETWORK_ALERT_PREEMIE_03 = false; // clear the message flag when it is used.
  //     // The network has given an alert that a preemie is trying to join the network.
  //     // During that time, if this device address is <0x0100 it will monitor its network button
  //     // and send an acceptance signal if it is pressed.
  //     //Serial.println(F("Rx_NETWORK_ALERT_PREEMIE_03"));
  //     //WHAT_NETWORK_SEEN = true;
  //     gblScratch.timer1 = millis() + _RQST_WAIT_TIME; // Once a network is seen, slow the rate of requests.
  //     //gblMailbox.networkState = WHAT_NEW_CHILD_REQ;
  //     gblMailbox.networkState = WHAT_NETWORK_CREATING;
  //  }
  // if(gblRxFlags.f_CHOOSE_NETWORK_05)
  // {// When a preemie chooses a network, if it is not THIS network, revert to finished state.
  //     //Serial.println(F("Rx_CHOOSE_NETWORK_05"));
  //   gblRxFlags.f_CHOOSE_NETWORK_05 = false; // clear the message flag when it is used.
  //   if (gblJoining.panID != gblNetwork.panID) //Only respond if mature and if the given PANID does not match this one.
  //     {
  //         gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Return to normal if a different PANID is used.
  //                gblScratch.timer2 = millis()+ NETWORK_HELD_DELAY; // Reset the network held timer
  //     }
  // }
  //  if(gblRxFlags.f_NETWORK_JOIN_COMPLETE_03)
  //  {
  //     //Serial.println(F("Rx_NETWORK_JOIN_COMPLETE_03"));
  //    gblRxFlags.f_NETWORK_JOIN_COMPLETE_03 = false; // clear the message flag when it is used.
  //    gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Return to normal if the connection is aborted.
  //    gblScratch.timer2 = millis()+ NETWORK_HELD_DELAY; // Reset the network held timer
  //    //gblMailbox.networkState = WHAT_NETWORK_CREATED;
  //    //Setup_WHAT_Show_Connection();
  //  }
  //   // If an abort message is recieved, return to the beginning.
  //   if(gblRxFlags.f_NETWORK_JOIN_ABORT_03) 
  //   {
  //       //Serial.println(F("Rx_NETWORK_JOIN_ABORT_03"));
  //     gblRxFlags.f_NETWORK_JOIN_ABORT_03 = false; // clear the message flag when it is used.
  //     gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Return to normal if the connection is aborted.
  //    gblScratch.timer2 = millis()+ NETWORK_HELD_DELAY; // Reset the network held timer
  //     gblMailbox.networkState = WHAT_NETWORK_NONE;
  //   }
} // State Machine

 
uint8_t  isChildAvailable(void)
{    
    // Child is being requested: the slot is the requester's existing record
    // if it already has one, else the first blank slot, else 0xFF (none).
    // (SIZE, Nov 29, 2026: was a hand-rolled whole-table scan; the shared
    // helpers scan from slot 1 - slot 0 is this device itself and could
    // never match either test, so the results are identical.)
    uint8_t _WHAT_Child_Empty = WHAT_FindChild(gblJoining.sourceAddress); // This is already a child of this parent.
    if(_WHAT_Child_Empty == 0xFF){ _WHAT_Child_Empty = WHAT_FirstBlankChild();} // if not already linked, use the blank spot.
    // Now "_WHAT_Child_Used" = either the location of previous link, an empty spot, or 0xFF if neither found,
  #ifdef CHILD_VERBOSE
  WHAT_MonDec(F("child slot "), _WHAT_Child_Empty);
  #endif
  return _WHAT_Child_Empty;
}

 // *****************
// TOC Individual Recieve messages
void Rx_NETWORK_ALERT_PREEMIE_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  //Serial.println(F("Rx_NETWORK_ALERT_PREEMIE_03"));
  // Dec 31, 2026 (bridge COM7 deadlock): an alert quiets a preemie into
  // SEEN_WAIT, so it must be MY attempt's alert. A stale/other-attempt
  // alert used to stop the search for 60 s, the allow then echoed the
  // dead temp and was ignored, and the cycle repeated under a re-rolled
  // temp the members were bound away from. Members keep the old path:
  // the alert teaches/protects their binding below.
  if (mySourceAddress >= 0xFFFF)
  {
    uint16_t _myAlertTempID = ((_WHAT_Rx_Packet.payload[_index + 3] * 0x100) + _WHAT_Rx_Packet.payload[_index + 4]);
    if (_myAlertTempID != gblJoining.tempID)
    {
      static uint32_t _alertIgnorePrintAt = 0;
      if ((_alertIgnorePrintAt == 0) || ((uint32_t)(millis() - _alertIgnorePrintAt) >= 5000))
      {
        _alertIgnorePrintAt = millis() | 1;
        Serial.print(F("alert ignored: temp ")); Serial.print(_myAlertTempID, HEX);
        Serial.print(F(" != mine ")); Serial.println(gblJoining.tempID, HEX);
      }
      return;
    }
  }
  gblRxFlags.f_NETWORK_ALERT_PREEMIE_03 = true;   // Notice from another device that a preemie is trying to join
  // STEP 1 (Nov 24, 2026): a member that missed the preemie's search itself
  // learns the attempt's temp ID from the alert, so its offer can still bind
  // to the attempt. (Members only - a preemie's own temp ID is its own and
  // must never be overwritten by an alert about somebody else.)
  if (mySourceAddress < 0xFFFF)
  {
    uint16_t _alertTempID = ((_WHAT_Rx_Packet.payload[_index + 3] * 0x100) + _WHAT_Rx_Packet.payload[_index + 4]);
    // ATTEMPT BINDING (Dec 15, 2026): an alert is secondhand news and
    // can arrive stale from a queue. It may teach the binding only
    // when there is no fresh search binding to protect - never roll
    // heardTempID back over a search heard inside the freshness
    // window, and never during a live engagement bound to a
    // different attempt. Same-temp alerts change nothing (and do not
    // refresh the stamp: only the preemie's own search proves the
    // attempt is still alive).
    bool _engagementLive = (gblMailbox.networkState == WHAT_PRE_NEW_CHILD_REQ)
                        || (gblMailbox.networkState == WHAT_NEW_CHILD_REQ)
                        || (gblMailbox.networkState == WHAT_NEW_CHILD_ALLOWED)
                        || (gblMailbox.networkState == WHAT_PRE_NEW_CHILD_OFFER)
                        || (gblMailbox.networkState == WHAT_NEW_CHILD_OFFER);
    bool _freshBinding = (gblJoining.heardTempIDAt != 0)
                      && ((uint32_t)(millis() - gblJoining.heardTempIDAt) <= (uint32_t)WHAT_ATTEMPT_FRESH_MS);
    if ((_alertTempID != gblJoining.heardTempID) && !_freshBinding && !_engagementLive)
    {
      gblJoining.heardTempID = _alertTempID;
      gblJoining.heardTempIDAt = millis();
    }
  }
}

// TOC Individual Recieve messages 
// gblRegistry.reusableSlot 
void Rx_NETWORK_ALLOW_PREEMIE_04(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
// Rx Message flags
  // STEP 1 (Nov 24, 2026): the allow must echo the temp ID of the join
  // attempt it belongs to (the confirm byte is at _index + 3, the temp ID
  // at _index + 4 / + 5). An allow for a different attempt - another
  // preemie's join, or a spoof - is ignored.
  // FIX (Nov 27, 2026, Gary's design): the echo is checked against the
  // attempt THIS device takes part in, by role. A preemie checks its OWN
  // temp ID (gblJoining.tempID). A member checks the temp ID of the search
  // it HEARD (gblJoining.heardTempID) - members hear allows now (the
  // message is registered permanently in WHAT_begin), so any member with
  // an open slot offers when any member's button is pressed, and the
  // preemie chooses among the offers. Before this fix, only the pressed
  // unit could ever offer: the message was never registered on a member,
  // and this check compared against the member's own stale temp ID.
  uint16_t _allowTempID = ((_WHAT_Rx_Packet.payload[_index + 4] * 0x100) + _WHAT_Rx_Packet.payload[_index + 5]);
  if (!WHAT_SecurityAllowValid(_WHAT_Rx_Packet, _index, _allowTempID)) { gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false; return; }
  if (mySourceAddress >= 0xFFFF)
  { // Preemie: the allow must be for MY attempt, and it names my network.
    if (_allowTempID != gblJoining.tempID)
    { // TARGETED PRINT (Dec 15, 2026): name the ignore - this line is
      // the difference between a dead attempt and a lost frame.
      static uint32_t _allowIgnorePrintAt = 0;
      if ((_allowIgnorePrintAt == 0) || ((uint32_t)(millis() - _allowIgnorePrintAt) >= 5000))
      {
        _allowIgnorePrintAt = millis() | 1;
        Serial.print(F("allow ignored: temp ")); Serial.print(_allowTempID, HEX);
        Serial.print(F(" != mine ")); Serial.println(gblJoining.tempID, HEX);
      }
      return;
    }
    gblJoining.panID = _WHAT_Rx_Packet.pan_id;  //Only accepting PANID from the PANID that sent the allowance indication.
  }
  else
  { // Member: the allow must belong to the search I heard. Which network
    // is not in question - it is mine - so gblJoining.panID stays untouched.
    if (_allowTempID != gblJoining.heardTempID)
    {
      // ALLOW-ENGAGE BIND (Gary, Dec 17, 2026): missed the search?
      // The allow echoes the attempt temp ID - bind it here so this
      // member can offer too (lowest wins). Only from NET_ALIVE (a
      // live engagement bound to another attempt is never stolen),
      // never a never-parent (it will not offer), never over a
      // latched replacement intent (replacement is private to the
      // slot owner).
      if ((gblMailbox.networkState == WHAT_NET_ALIVE) && !WHAT_NeverParent()
          && !gblJoining.heardReplaceIntent)
      {
        gblJoining.heardTempID = _allowTempID;
        gblJoining.heardTempIDAt = millis();
      }
      else
      { // TARGETED PRINT (Dec 15, 2026): as above, member side.
      static uint32_t _allowIgnorePrintAt = 0;
      if ((_allowIgnorePrintAt == 0) || ((uint32_t)(millis() - _allowIgnorePrintAt) >= 5000))
      {
        _allowIgnorePrintAt = millis() | 1;
        Serial.print(F("allow ignored: temp ")); Serial.print(_allowTempID, HEX);
        Serial.print(F(" != heard ")); Serial.println(gblJoining.heardTempID, HEX);
        }
        return;
      }
    }
  }
  gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = true;       // While a new network is forming, requests existing network to claim its PANID
    #ifdef CHILD_MONITOR
    WHAT_MonDec(F("acceptance from "), _WHAT_Rx_Packet.sourceaddress);
    //Serial.print(F("Undefined Preemie state : ")); Serial.println(gblMailbox.networkState,HEX);
    #endif
}

// *****************
// TOC Individual Recieve messages
// gblRegistry.reusableSlot
void Rx_PROPOSE_CHILD_NUMBER_05(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{ //This device received a proposed child address.
  // If this device has been accepted to a network, keep the lowest numbered proposal.
  gblRxFlags.f_PROPOSE_CHILD_NUMBER_05 = true;    // Preemie asking the network for a child number
  //Serial.println(F("Rx_PROPOSE_CHILD_NUMBER_05"));
  // STEP 1 (Nov 24, 2026): an offer counts only if it echoes this preemie's
  // temp ID (at _index + 5 / + 6, after the proposed address) - offers meant
  // for a different preemie's attempt must not be collected here.
  uint16_t _offeredAddress = ((_WHAT_Rx_Packet.payload[_index + 3] * 0x100) + _WHAT_Rx_Packet.payload[_index + 4]);
  bool _tempMatches = (((_WHAT_Rx_Packet.payload[_index + 5] * 0x100) + (_WHAT_Rx_Packet.payload[_index + 6])) == gblJoining.tempID);
  // PROPOSED (Nov 25, 2026): the trailing flags byte (present when the block
  // length is 8 or more) marks a REPLACEMENT offer.
  // REPLACEMENT IS PRIVATE (Gary, Dec 3, 2026; library caught up Dec 10,
  // 2026 after the bench showed the gap): a preemie that declared
  // replacement intent collects ONLY flagged replacement offers. The old
  // code merely preferred them, so an ordinary offer from another member
  // (the C6's 0013, while the slot-owner's flagged offer was still in its
  // claim-check window) stole the replacement preemie into a fresh slot
  // and the lost record stayed lost. Ordinary offers are ignored outright
  // below; no flagged offer means no join this attempt.
  bool _isReplaceOffer = ((_WHAT_Rx_Packet.payload[_index] >= 8) && (_WHAT_Rx_Packet.payload[_index + 7] != 0));
  // TARGETED PRINTS (Dec 15, 2026): an ignored offer says why, rate
  // limited so duplicate copies cannot flood the log. Preemie side
  // only - a member's tempID is stale scratch, not an attempt.
  static uint32_t _offerIgnorePrintAt = 0;
  bool _offerPrintDue = (mySourceAddress >= 0xFFFF)
                     && ((_offerIgnorePrintAt == 0) || ((uint32_t)(millis() - _offerIgnorePrintAt) >= 5000));
  if (gblJoining.replaceIntent && !_isReplaceOffer)
  {
    if (_offerPrintDue) { _offerIgnorePrintAt = millis() | 1; Serial.println(F("offer ignored: unflagged (replace-ready)")); }
    return;
  }
  if ((mySourceAddress >= 0xFFFF) && !_tempMatches)
  {
    if (_offerPrintDue)
    {
      _offerIgnorePrintAt = millis() | 1;
      Serial.print(F("offer ignored: temp "));
      Serial.print(((_WHAT_Rx_Packet.payload[_index + 5] * 0x100) + (_WHAT_Rx_Packet.payload[_index + 6])), HEX);
      Serial.print(F(" != mine ")); Serial.println(gblJoining.tempID, HEX);
    }
    return;
  }
  if ((mySourceAddress >= 0xFFFF) && (gblJoining.panID != _WHAT_Rx_Packet.pan_id))
  {
    if (_offerPrintDue) { _offerIgnorePrintAt = millis() | 1; Serial.println(F("offer ignored: PAN mismatch")); }
    return;
  }
  if (gblJoining.replaceIntent && _isReplaceOffer && _tempMatches && !gblJoining.replaceOfferReceived)
    { // Take the replacement offer.
      if( gblJoining.panID == _WHAT_Rx_Packet.pan_id)  //Only accepting PANID from the PANID that sent the allowance indication.
      {
        gblJoining.sourceAddress = _offeredAddress;
        gblJoining.parent = gblQueues.rxPacket.sourceaddress;
        gblJoining.replaceOfferReceived = true;
        #ifdef CHILD_MONITOR
          WHAT_MonHex(F("replacement taken "), _offeredAddress);
        #endif
      }
    }
  else if (!gblJoining.replaceOfferReceived)
    {
    if (((_offeredAddress) < gblJoining.sourceAddress)
     && (_tempMatches))
    { // Keep the lowest offered child address.
      if( gblJoining.panID == _WHAT_Rx_Packet.pan_id)  //Only accepting PANID from the PANID that sent the allowance indication.
      {
        //gblJoining.panID = _WHAT_Rx_Packet.pan_id;  //Only accepting PANID from the PANID that sent the allowance indication.
        gblJoining.sourceAddress = _offeredAddress;
        //gblJoining.latchkey = ((_WHAT_Rx_Packet.payload[_index + 5] * 0x100) + _WHAT_Rx_Packet.payload[_index + 6]);
        gblJoining.parent = gblQueues.rxPacket.sourceaddress;
        //Serial.print(F("New offered ID: 0x")); Serial.println(gblJoining.sourceAddress);
      }
    }
    }
}

// *****************
// TOC Individual Recieve messages
void Rx_ACCEPT_PARENT_06(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)// 1 byte length, 2 byte command, 2 byte parent, 4 byte latchkey, 1 byte relation type, 4 byte confirm nonce, 2 byte temp ID // preemie accepts offer from parent, and proposes latch key value (STEP 1, Nov 24, 2026: randomly generated, 32-bit - was derived from its timer at 16 bits)
{
    uint16_t _Rx_ParentAddress = ((_WHAT_Rx_Packet.payload[_index + 3] * 0x100) + _WHAT_Rx_Packet.payload[_index + 4]);
    uint32_t _Rx_Offered_Latchkey = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 5);  // STEP 1: 32-bit latchkey at +5..+8.
    uint32_t _Rx_Confirm_Nonce = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 10);    // STEP 1: confirm nonce at +10..+13 (relation byte is at +9).
    uint16_t _Rx_TempID = ((_WHAT_Rx_Packet.payload[_index + 14] * 0x100) + _WHAT_Rx_Packet.payload[_index + 15]);  // STEP 1: temp ID at +14/+15.
    if (_Rx_ParentAddress == mySourceAddress) 
    { // Child selected THIS device as a parent.
      // STEP 1 (Nov 24, 2026): the accept must belong to the join attempt this
      // device heard - a mismatched temp ID means a different preemie's
      // attempt (or a spoof), and this accept is not acted on.
      if (_Rx_TempID != gblJoining.heardTempID)
      { // TARGETED PRINT (Dec 15, 2026): unconditional but rate-limited -
        // a temp mismatch at the parent is a dead attempt, name it.
        static uint32_t _acceptMismatchPrintAt = 0;
        if ((uint32_t)(millis() - _acceptMismatchPrintAt) >= 5000)
        {
          _acceptMismatchPrintAt = millis();
          Serial.print(F("accept ignored: temp ")); Serial.print(_Rx_TempID, HEX);
          Serial.print(F(" != heard ")); Serial.println(gblJoining.heardTempID, HEX);
        }
        return;
      }
      gblRxFlags.f_ACCEPT_PARENT_06 = true;   // Indicate that this message was recieved.
        // Verify the child address matches an open child slot:
      //The algorithn is a little confusing.  Offered child addresses use the address of this device with the child index as the next higher nibble.
      // This requires pulling out the address of THIS device (Parent), and rotating the recieved address so only the index remains.
      // This can be done with rotation.
      //    So "If mySourceAddress == 0x0000, then myChildIndex must not move (meaning the proposed address is 0x000C) (where C is the child index)
      //       "If mySourceAddress >0x0000, then myChildIndex must move right 1 nibble (rotate right 4 times)(meaning the proposed address is 0x00Cp) (where C is the child index, and p is the parent address)
      //       "If mySourceAddress >0x000F, then myChildIndex must move left 2 nibbles (rotate right 8 times)(meaning the proposed address is 0x0C0p) (where C is the child index, and p is the parent address)
      //       "If mySourceAddress >0x00FF, then myChildIndex must move left 3 nibbles (rotate right 12 times)(meaning the proposed address is 0xC00p) (where C is the child index, and p is the parent address)
      // At the end of this process, rotate the recieved source address to the least significant nibble location.
      // PROPOSED (Nov 25, 2026): the slot index lives in the PATH digits only
      // (the original extraction rotated the full address, trunk digit and
      // all). A trunk child - path 000 of the next trunk, accepting the very
      // address this device offered - carries no index in its address at all,
      // so it takes the first open slot instead.
      uint8_t _myChild_available_Index = 0xFF;
      // PROPOSED (Nov 25, 2026): a replacement accept commits into the lost
      // child's own slot - the one slot whose occupation is the point. The
      // accepted address must be the very address offered as a replacement,
      // and the slot must still hold that lost record.
      // Dec 10, 2026 bench catch: this gate once also required the accept
      // address to equal gblJoining.sourceAddress - shared scratch that
      // other traffic overwrites between offer and accept (diagnostic
      // print read offered=3 against accept=2, slot=2). The slot record
      // itself is the authority: armed offer + accept naming the lost
      // child's own address in its own slot. Same shared-scratch class
      // as the FullLink peer-address bug fixed earlier today.
      bool _isReplaceCommit = (gblJoining.replaceOffer
        && (gblJoining.replaceSlot >= 1) && (gblJoining.replaceSlot < ChildMaxIndex)
        && (gblNetwork.children[gblJoining.replaceSlot].ChildAddress == _WHAT_Rx_Packet.sourceaddress));
      if (_isReplaceCommit)
      { // Replacement child of THIS device, taking the lost child's slot.
        _myChild_available_Index = gblJoining.replaceSlot;
      }
      else if (((_WHAT_Rx_Packet.sourceaddress & 0x0FFF) == 0) && (_WHAT_Rx_Packet.sourceaddress == ((mySourceAddress & 0xF000) + 0x1000)) && (_WHAT_Rx_Packet.sourceaddress == gblJoining.sourceAddress))
      { // Trunk child of THIS device.
        _myChild_available_Index = WHAT_FirstBlankChild();   // SIZE (Nov 29, 2026): shared scan (was a hand-rolled loop here). 0xFF = no blank slot; the commit gate below rejects it, as it rejected the old unchanged 0 (slot 0 is never blank).
      }
      else
      { // Fill child: rotate the filled path digit down to the units place.
        uint16_t _myPath = mySourceAddress & 0x0FFF;
        _myChild_available_Index = (uint8_t)(((_WHAT_Rx_Packet.sourceaddress & 0x0FFF) >> (((_myPath > 0x0) * 4) + ((_myPath > 0x0F) * 4))) & 0x0F);
      }

      //and make sure that index does not already have a child in it, then fill it with this child....
      // (PROPOSED, Nov 25, 2026: the replacement slot is the one exception -
      // it is occupied by the lost record this commit supersedes.)
      if((_myChild_available_Index < ChildMaxIndex) && ((gblNetwork.children[_myChild_available_Index].ChildAddress == 0xFFFF) || _isReplaceCommit))
      {
        gblNetwork.children[_myChild_available_Index].ChildAddress = _WHAT_Rx_Packet.sourceaddress;
        gblNetwork.children[_myChild_available_Index].LatchKeyValue = _Rx_Offered_Latchkey;  // STEP 1 (Nov 24, 2026): the 32-bit latchkey, parsed at +5..+8 above. (FIX history, Nov 24, 2026: the 16-bit value was once read at +4/+5, one field early.)
        gblNetwork.children[_myChild_available_Index].RelationshipType = _WHAT_Rx_Packet.payload[_index+9];  // STEP 1: the relation byte follows the 4-byte latchkey (+9). (Was +7 with the 2-byte latchkey.)
        gblNetwork.childLastHeard[_myChild_available_Index] = millis();  // PROPOSED (Nov 25, 2026): the new (or replacement) child starts its liveness clock at the commit - it has a full lost interval to be heard from.
        // FIX (Dec 15, 2026): the join itself is the proof - clear any return-proof arming on this slot. Hearing the ACCEPT from the lost child's address armed childWasLost/childUnproven, so the parent proof-challenged the newborn at once, while it still held preemie identity 0xFFFF and had to drop a challenge addressed to its new address (guided Replace bench, Dec 15, 2026: REQUEST_PROOF to 0001, no reply possible, slot held Amber/unproven). Return proof is for a lost child heard again, not for a child this parent just admitted by button press.
        gblNetwork.childWasLost[_myChild_available_Index] = false;
        gblNetwork.childUnproven[_myChild_available_Index] = false;
        gblNetwork.childProofNonce[_myChild_available_Index] = 0;
        if (_isReplaceCommit)
        { // PROPOSED (Nov 25, 2026): the lost record has been superseded - the address lives again under a fresh latchkey, and the replacement arming is spent.
          #ifdef CHILD_MONITOR
            WHAT_MonDec(F("replaced at slot "), _myChild_available_Index);
          #endif
          gblJoining.replaceOffer = false;
          gblJoining.heardReplaceIntent = false;
        }
        gblScratch.u16_1 = _WHAT_Rx_Packet.sourceaddress;  // Hand the accepted child's address to the WHAT_NEW_CHILD_OFFER state for the Birth Announcement.
        gblScratch.u32_1 = _Rx_Offered_Latchkey;           // Same hand-off for the latchkey (32-bit now, so a u32 scratch).
        gblScratch.u32_2 = _Rx_Confirm_Nonce;              // STEP 1: and the confirm nonce - the Birth Announcement's proof is computed over it.
        #ifdef CHILD_MONITOR
        WHAT_MonDec(F("child accepted idx "), _myChild_available_Index);
        WHAT_MonHexC(F("PAN "), gblNetwork.panID); WHAT_MonHexC(F(" child "), gblNetwork.children[_myChild_available_Index].ChildAddress); WHAT_MonHexC(F(" key "), gblNetwork.children[_myChild_available_Index].LatchKeyValue); WHAT_MonHex(F(" rel "), gblNetwork.children[_myChild_available_Index].RelationshipType);
        #endif

      // Indicate that the parent accepts the child also! The directed copy of
      // NETWORK_JOIN_COMPLETE_03, sent to the child (the broadcast Birth
      // Announcement follows in WHAT_NEW_CHILD_OFFER). Built by
      // Tx_JOIN_COMPLETE_03 since Nov 30, 2026 (it was hand-rolled here -
      // see that builder for the phantom-byte history). STEP 1 (Nov 24,
      // 2026): the proof is WHAT_Mix32(latchkey, the child's confirm nonce,
      // PANID | child address) - only a parent that actually received and
      // stored the latchkey can produce it, and the latchkey itself never
      // crosses the air a second time.
        gblJoining.successLampUntil = millis() + 1000;  // SUCCESS INDICATION (Gary, Dec 10, 2026): solid green 1 s on the accepting parent.
        Tx_JOIN_COMPLETE_03(gblNetwork.children[_myChild_available_Index].ChildAddress, mySourceAddress, _WHAT_Rx_Packet.sourceaddress, WHAT_Mix32(_Rx_Offered_Latchkey, _Rx_Confirm_Nonce, (((uint32_t)gblNetwork.panID) << 16) | _WHAT_Rx_Packet.sourceaddress));
          WHAT_StoreEEPROM();
          WHAT_SecurityOnBirth(_WHAT_Rx_Packet.sourceaddress);
      }
      else if ((_myChild_available_Index < ChildMaxIndex)
        && (gblNetwork.children[_myChild_available_Index].ChildAddress == _WHAT_Rx_Packet.sourceaddress)
        && (gblNetwork.children[_myChild_available_Index].LatchKeyValue == _Rx_Offered_Latchkey))
      { // FIX (Dec 15, 2026): a repeated copy of an ACCEPT this parent already committed (the guided-Replace log showed the identical ACCEPT twice). The slot is occupied BY this child, under THIS latchkey - that is not a conflict. Re-send the directed JOIN_COMPLETE so a newborn that missed the first copy can still commit, instead of broadcasting ABANDON at it. A different latchkey at the same address still falls through to the abandon below.
        // TARGETED PRINT (Dec 15, 2026): name the duplicate - repeated
        // ACCEPT copies were unexplained in the Replace log.
        static uint32_t _dupAcceptPrintAt = 0;
        if ((uint32_t)(millis() - _dupAcceptPrintAt) >= 5000)
        {
          _dupAcceptPrintAt = millis();
          Serial.print(F("duplicate accept from ")); Serial.println(_WHAT_Rx_Packet.sourceaddress, HEX);
        }
        // Refresh the birth hand-off scratch from THIS copy before arming
        // the offer state, so a re-engagement birth cannot emit a proof
        // computed over stale scratch (Dec 15, 2026).
        gblScratch.u16_1 = _WHAT_Rx_Packet.sourceaddress;
        gblScratch.u32_1 = _Rx_Offered_Latchkey;
        gblScratch.u32_2 = _Rx_Confirm_Nonce;
        gblRxFlags.f_ACCEPT_PARENT_06 = true;
        Tx_JOIN_COMPLETE_03(_WHAT_Rx_Packet.sourceaddress, mySourceAddress, _WHAT_Rx_Packet.sourceaddress, WHAT_Mix32(_Rx_Offered_Latchkey, _Rx_Confirm_Nonce, (((uint32_t)gblNetwork.panID) << 16) | _WHAT_Rx_Packet.sourceaddress));
      }
      else
      {

        WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
        _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
        _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
        _WHAT_Tx_Packet.destination = 0xFFFF;   // Send this to all devices.
        _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source ddress of this device.
        uint8_t _index = 0;
        _WHAT_Tx_Packet.payload[_index++] = 8; //Total payload length (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = 7; //MID length (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = highByte(ABANDON_CHILD_05);
        _WHAT_Tx_Packet.payload[_index++] = lowByte(ABANDON_CHILD_05);
        // STEP 1 (Nov 24, 2026): send back a PROOF of the latchkey as message confirmation, never the latchkey itself - same abandon-proof context the child's own abandon uses: WHAT_Mix32(latchkey, child address, parent address). (FIX history, Nov 24, 2026: this once read bytes 8/9 of the received packet, past its end.)
        WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _index, WHAT_Mix32(_Rx_Offered_Latchkey, _WHAT_Rx_Packet.sourceaddress, mySourceAddress)); _index += 4;
            WHAT_TransmitPacket(_WHAT_Tx_Packet);
      }
    }
    else
    {
      // Child did NOT select this device as its parent.
      #ifdef CHILD_MONITOR
        WHAT_MonDec(F("accept not mine - parent "), _Rx_ParentAddress);
        WHAT_MonDec(F("key "), _Rx_Offered_Latchkey);
        Serial.println(F("not added"));
      #endif
    }
}

// TOC Join completion transmit
// JOIN COMPLETION TRANSMIT (Nov 30, 2026): the three constructions of
// NETWORK_JOIN_COMPLETE_03 - the directed copy to the newborn (in
// Rx_ACCEPT_PARENT_06), the broadcast Birth Announcement (in
// WHAT_NEW_CHILD_OFFER), and a member's relay of a heard birth (in
// WHAT_BirthRelayCheck) - share this one builder, so the packet's
// length bytes and payload layout live in exactly one place. (The
// directed copy was hand-rolled until today - the last hand-written
// length bytes in the join path, and the site of the Nov 25, 2026
// phantom-byte fix. The Add-to-Tx direction Gary endorsed Nov 29,
// 2026: a builder that owns the length bytes cannot grow a phantom
// byte at one site only.)
void Tx_JOIN_COMPLETE_03(uint16_t _destination, uint16_t _source, uint16_t _child, uint32_t _proof)
{
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, false, _destination, _source, NETWORK_JOIN_COMPLETE_03, 10);
  _WHAT_Tx_Packet.payload[_index++] = highByte(_child);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(_child);
  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _index, _proof); _index += 4;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

// *****************
// TOC Individual Recieve messages
// TOC Join completion and commit-on-confirm
void Rx_NETWORK_JOIN_COMPLETE_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  //The parent confirmed the acceptance of the child.  Store the pertinent information.
  //Serial.println(F("Rx_Network    Join Complete"));
// Rx Message flags
  // verify this message was from the proposed parent, is addressed to this
  // device's tentative address, and carries a valid proof.
  // NETWORK_JOIN_COMPLETE_03 payload layout: length, MID length, command, 2 byte child address, 4 byte proof.
  uint16_t _Rx_ChildAddress = ((_WHAT_Rx_Packet.payload[_index + 3] * 0x100) + _WHAT_Rx_Packet.payload[_index + 4]);
  uint32_t _Rx_Proof = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 5);  // STEP 1: proof at +5..+8.
  // TOC Birth announcement
  // BIRTH ANNOUNCEMENT (Nov 30, 2026, Gary's rule): this message is a
  // network-wide event, not only the newborn's commit trigger - it is
  // registered permanently, so every member hears every birth. A member
  // (address set, and not the announcer - a relay of my own birth coming
  // back to me carries my own source and is skipped) does two things
  // with a birth: (1) if it is sitting in a join offer state, it stands
  // down to NetAlive at once - the searching preemie has been born
  // somewhere, so its own engagement is over (NO cooldown: the
  // engagement ended in a join, just not through this member); (2) if
  // it has children of its own, it owes the birth one re-transmission
  // down its subtree, staged here and sent by WHAT_BirthRelayCheck, so
  // members beyond the announcer's range hear it too. The newborn
  // itself still holds address 0xFFFF at this moment, so it skips both
  // duties and only runs the commit validation below.
  if ((mySourceAddress < 0xFFFF) && (_WHAT_Rx_Packet.sourceaddress != mySourceAddress))
  {
    WHAT_SecurityOnBirth(_Rx_ChildAddress);
    if ((gblMailbox.networkState == WHAT_PRE_NEW_CHILD_REQ) || (gblMailbox.networkState == WHAT_NEW_CHILD_REQ) || (gblMailbox.networkState == WHAT_NEW_CHILD_ALLOWED) || (gblMailbox.networkState == WHAT_PRE_NEW_CHILD_OFFER) || (gblMailbox.networkState == WHAT_NEW_CHILD_OFFER))
    {
      // BLUE/GREEN LINGER FIX (Dec 18, 2026 bench): the allow flag
      // latched by a repeated allow during the engagement was never
      // cleared here, so NET_ALIVE allow-engage re-fired on the stale
      // flag after stand-down - presser offered again and sat
      // blue/green a full 60 s. The attempt is born; its allow is spent.
      gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false;
      gblJoining.claimPending = false;      // A claim check in flight is moot - the engagement is over.
      gblJoining.claimPassed = false;
      gblJoining.replaceOffer = false;      // Mirror the offer-timeout cleanup: no stale arming survives the engagement.
      gblJoining.heardReplaceIntent = false;
      #ifdef CHILD_MONITOR
        WHAT_MonHex(F("birth - standing down "), _Rx_ChildAddress);
      #endif
      gblMailbox.networkState = WHAT_PRE_NET_ALIVE;
    }
    bool _haveChild = false;
    for (uint8_t _ci = 1; _ci < ChildMaxIndex; _ci++) { if (gblNetwork.children[_ci].ChildAddress < 0xFFFF) { _haveChild = true; break; } }
    if (_haveChild && !((_Rx_ChildAddress == gblJoining.lastBirthChild) && ((millis() - gblJoining.lastBirthAt) < WHAT_BIRTH_DEDUPE_MS)))
    {
      gblJoining.birthChild = _Rx_ChildAddress;
      gblJoining.birthSource = _WHAT_Rx_Packet.sourceaddress;
      gblJoining.birthProof = _Rx_Proof;
      gblJoining.birthRelayPending = true;
    }
  }
  // STEP 1 (Nov 24, 2026): the parent proves it holds the latchkey by mixing
  // it with the confirm nonce this device sent in its ACCEPT - the latchkey
  // itself is never re-transmitted, so this check replaces the old
  // latchkey-equality check. Parent and address are still tentative in
  // gblJoining here - the identity is committed only after this check passes.
  uint32_t _Expected_Proof = WHAT_Mix32(myLatchKeyNumber, gblJoining.confirmNonce, (((uint32_t)gblJoining.panID) << 16) | gblJoining.sourceAddress);

  // TOC Confirm reject prints and late accept
  if((_WHAT_Rx_Packet.sourceaddress == gblJoining.parent ) && (_Rx_ChildAddress == gblJoining.sourceAddress) && (_Rx_Proof == _Expected_Proof))
  {
   gblRxFlags.f_NETWORK_JOIN_COMPLETE_03 = true;   // Preeemie accepted a proposed parent
   // LATE ACCEPT (Dec 15, 2026, Gary): a validated JOIN_COMPLETE is
   // bound to this attempt by the proof over this attempt's latchkey
   // and nonce - the receiver gates, and the 1 s confirm window is
   // not a security boundary. If the window already expired and this
   // device fell back to searching with the same attempt fields, the
   // confirmation still commits: re-enter CONFIRM and let its commit
   // block run. Window expiry stops being fatal. A copy replayed
   // against a NEW attempt fails the proof gate above (fresh nonce),
   // so this cannot resurrect a superseded attempt.
   if ((mySourceAddress >= 0xFFFF)
       && (gblMailbox.networkState != WHAT_CONFIRM_NEW_CHILD)
       && (gblMailbox.networkState != WHAT_PRE_CONFIRM_NEW_CHILD)
       && (gblMailbox.networkState != WHAT_NEW_CHILD_CONFIRMED))
   {
     Serial.println(F("join complete late-accepted"));
     gblScratch.timer1 = millis() + 1000;
     gblMailbox.networkState = WHAT_CONFIRM_NEW_CHILD;
   }
  }
  else if ((mySourceAddress >= 0xFFFF) && (gblJoining.sourceAddress < 0xFFFF)
           && ((_Rx_ChildAddress == gblJoining.sourceAddress) || (_WHAT_Rx_Packet.sourceaddress == gblJoining.parent)))
  { // TARGETED PRINT (Dec 15, 2026): this copy was plausibly meant for
    // my attempt (child or parent matches) but a gate failed - name
    // which, received vs expected. Never the latchkey; the proof is a
    // hash and safe to show. Rate-limited; other units' births (neither
    // field mine) stay silent.
    static uint32_t _confirmRejectPrintAt = 0;
    if ((uint32_t)(millis() - _confirmRejectPrintAt) >= 5000)
    {
      _confirmRejectPrintAt = millis();
      if (_WHAT_Rx_Packet.sourceaddress != gblJoining.parent)
      {
        Serial.print(F("join complete rejected: parent ")); Serial.print(_WHAT_Rx_Packet.sourceaddress, HEX);
        Serial.print(F(" != expected ")); Serial.println(gblJoining.parent, HEX);
      }
      else if (_Rx_ChildAddress != gblJoining.sourceAddress)
      {
        Serial.print(F("join complete rejected: child ")); Serial.print(_Rx_ChildAddress, HEX);
        Serial.print(F(" != expected ")); Serial.println(gblJoining.sourceAddress, HEX);
      }
      else
      {
        Serial.print(F("join complete rejected: proof ")); Serial.print(_Rx_Proof, HEX);
        Serial.print(F(" != expected ")); Serial.println(_Expected_Proof, HEX);
      }
    }
  }

}

// TOC Birth relay check
// BIRTH ANNOUNCEMENT (Nov 30, 2026, Gary): the send half of the relay -
// the receive hook in Rx_NETWORK_JOIN_COMPLETE_03 only stages the birth
// (callbacks in this codebase set up work; the loop performs it). The
// re-transmission is faithful: broadcast, the ORIGINAL parent's source
// address, the child address and proof verbatim - the same construction
// as the announcer's own broadcast copy in WHAT_NEW_CHILD_OFFER. A
// member that missed the original hears the birth; a newborn that
// missed its own announcement can still validate the relayed copy and
// commit from it.
void WHAT_BirthRelayCheck(void)
{
  if (!gblJoining.birthRelayPending) return;
  gblJoining.birthRelayPending = false;
  Tx_JOIN_COMPLETE_03(0xFFFF, gblJoining.birthSource, gblJoining.birthChild, gblJoining.birthProof);
  gblJoining.lastBirthChild = gblJoining.birthChild;
  gblJoining.lastBirthAt = millis();
  #ifdef CHILD_MONITOR
    WHAT_MonHex(F("birth relayed "), gblJoining.birthChild);
  #endif
}

// *****************
// TOC Individual Transmit messages
void Tx_PROPOSE_CHILD_NUMBER_05 (void)
{
  // Trait backstop (Jan 1, 2027): the one place an offer is built.
  // A never-parent builds none, whatever state asked.
  if (WHAT_NeverParent()) return;
  // PROPOSED (Nov 25, 2026): a replacement offer short-circuits all the
  // address math below. The address is not computed - it is the lost child's
  // own address, read back out of the record it will supersede - and it needs
  // no empty slot, because its slot is the lost record itself. The offer
  // carries the replacement flag so the preemie can take it ahead of any
  // ordinary offer. If the lost record has vanished since the offer was
  // armed (freed by the child's own abandon in the meantime), the arming is dropped and the ordinary
  // path below runs instead.
  if (gblJoining.replaceOffer)
  {
    if ((gblJoining.replaceSlot >= 1) && (gblJoining.replaceSlot < ChildMaxIndex)
        && (gblNetwork.children[gblJoining.replaceSlot].ChildAddress != 0xFFFF))
    {
      gblJoining.sourceAddress = gblNetwork.children[gblJoining.replaceSlot].ChildAddress;
      WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
      uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, false, 0xFFFF, mySourceAddress, PROPOSE_CHILD_NUMBER_05, 9);   // Send this to all devices.
      _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.sourceAddress);
      _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.sourceAddress);
      _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.heardTempID);  // STEP 1 (Nov 24, 2026): temp ID echo - binds this offer to the preemie whose search was heard.
      _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.heardTempID);
      _WHAT_Tx_Packet.payload[_index++] = 1;  // PROPOSED (Nov 25, 2026): flags byte - 0x01 = replacement offer.
      WHAT_TransmitPacket(_WHAT_Tx_Packet);

      gblRegistry.message[gblRegistry.reusableSlot].MessageID = ACCEPT_PARENT_06;  // these are prospective parents offering free addresses.
      gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_ACCEPT_PARENT_06; // Message callback set here to collect the responses
      gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
      gblRxFlags.f_ACCEPT_PARENT_06 = false;   // Clear the message reception flag.
      #ifdef CHILD_MONITOR
        WHAT_MonHex(F("propose replacement "), gblJoining.sourceAddress);
      #endif
      return;
    }
    gblJoining.replaceOffer = false;  // The lost record is gone - fall through to an ordinary offer.
  }
  // further MID will not be sent if this device does not have any available child slots.
  uint8_t _myChild_available_Index = 0;
  uint8_t _i = 1;
  while((_i < 16) & (_myChild_available_Index ==0))
  {
    // Check each index. If the source address is available (0xFFFF), capture that index, and stop the loop.
    // THE GUARD (Nov 30, 2026): a slot masked in claimSkipMask was already found claimed during this attempt - skip it too.
    if( gblNetwork.children[_i].ChildAddress < 0xFFFF) {_i++;}
    else if (gblJoining.claimSkipMask & ((uint16_t)1 << _i)) {_i++;}
    else{_myChild_available_Index = _i;}
    //Serial.print("Address/_i");Serial.print(gblNetwork.children[_i].ChildAddress);Serial.println(_i);
  }
  
  if (_myChild_available_Index == 0)
  {
    // THE GUARD (Nov 30, 2026): no unmasked blank slot - either the table is
    // full, or every remaining candidate was found claimed this attempt.
    // Either way there is nothing to offer; the offer state reads this and
    // stands down instead of waiting out its timer.
    gblJoining.claimExhausted = true;
  }

  if ((_myChild_available_Index >0) & (_myChild_available_Index < 16)) //if the index is 16, then no slots available.  Address 0 is indistinguishable from parent, and is not allowed.
  {
    // Child slot is available.

    // Create a proposed child address.  This will be the lowest available address.
    //The child address will be in the next higher nibble of the parent's address.
    //Each generation (above the master) will use the next higher nibble, and the open child index.
    //Also note that only 4 generations will fit in a 2 byte number.

    //The algorithn is a little confusing, but if mySourceAddress < 0xF, then the child index must be rotated 1 nibble to the left.
    // This could be done with rotation, but multiplying by 0x0010 serves the same purpose.
    //    So "If mySourceAddress == 0x0000, then myChildIndex must not move (making the proposed address 0x000C) (where C is the child index)
    //       "If mySourceAddress >0x0000, then myChildIndex must move left 1 nibble (rotate left 4 times)(making the proposed address 0x00C0) (where C is the child index)
    //       "If mySourceAddress >0x000F, then myChildIndex must move left 2 nibbles (rotate left 8 times)(making the proposed address 0x0C00) (where C is the child index)
    //       "If mySourceAddress >0x00FF, then myChildIndex must move left 3 nibbles (rotate left 12 times)(making the proposed address 0xC000) (where C is the child index)
    //        At the end of this process, mySourceAddress is logic ORed with myChildIndex becoming the _proposed_child_address.
    //        ** device addresses above 0x3FFF are not allowed.  If this index results in a larger number, it will not offer an address.
    // PROPOSED (Nov 25, 2026): the fill works on the three PATH digits (the low
    // 12 bits) only - the top digit is the TRUNK number, never a fill position.
    // (This replaces the original computation, which filled all four digits;
    // the validity cap below also changes, from < 0x4FFF to < 0xFFFF.)
    uint16_t _myPath = mySourceAddress & 0x0FFF;
    bool _pathFull = ((_myPath & 0x000F) != 0) && ((_myPath & 0x00F0) != 0) && ((_myPath & 0x0F00) != 0);
    if (_pathFull)
    {
      // No fill position left: the only child this device can offer is the next
      // trunk root - (trunk + 1) with a zeroed path - and only under the trunk
      // rules: a next trunk must exist, this device must be listed permanent
      // (WHAT_PERMANENT in z_WHAT.h), and the trunk address must pass an ACK
      // claim check (REQUEST_ACK_03 to the candidate; a reply means taken).
      uint16_t _trunkCandidate = (mySourceAddress & 0xF000) + 0x1000;
      if ((mySourceAddress & 0xF000) == 0xF000)
      {
        #ifdef CHILD_MONITOR
          Serial.println(F("path full - no offer"));
        #endif
        return;
      }
      // PROPOSED (Nov 25, 2026) - Reading B table check (Gary's ruling): under
      // the trunk reading, an address standing in my own child table is SPENT,
      // however the air looks. The step-4 trial re-run exposed the defect this
      // fixes: 0x0111's table still held its 0x1000 child (no ABANDON had
      // released it), the claim check asked the AIR - where the only holder
      // was the searching preemie itself - heard silence, and re-minted
      // 0x1000 into a second slot. My own records are the first and cheapest
      // evidence, so they are consulted before permanence and before the air:
      // table-spent means no offer and no claim check. A verified ABANDON
      // frees the record outright and a replacement supersedes it - those
      // are the only two ways an address is ever released - and only then
      // can the address be offered again.
      if (WHAT_FindChild(_trunkCandidate) != 0xFF)   // SIZE (Nov 29, 2026): shared scan (was a hand-rolled loop here).
      {
      #ifdef CHILD_MONITOR
      WHAT_MonHex(F("trunk in my table "), _trunkCandidate);
      #endif
      return;
      }
      #ifndef WHAT_PERMANENT
        #ifdef CHILD_MONITOR
          Serial.println(F("not permanent - no trunk"));
        #endif
        return;
      #endif
      if (gblJoining.claimPassed && (gblJoining.claimCandidate == _trunkCandidate))
      {
        gblJoining.sourceAddress = _trunkCandidate;  // Claim check passed - offer the trunk address (transmit block below).
      }
      else if (gblJoining.claimPending)
      {
        return;  // Claim check still running - the WHAT_NEW_CHILD_OFFER state resolves it.
      }
      else
      {
        // Start the claim check: ask the candidate address for an ACK and wait
        // out the silence window (the same 5 s founding uses, _RQST_ACK_DELAY).
        // (A claimed trunk ends the offer - there is no next trunk to skip to.)
        WHAT_StartClaimCheck(_trunkCandidate, true, 0xFF);
        return;
      }
    }
    else
    {
      // Fill child: the slot index goes into the lowest zero PATH digit.
      gblJoining.sourceAddress = (_myChild_available_Index) << ( ((_myPath > 0x0) * 4) + ((_myPath > 0x0F) * 4) );
      //Serial.print("Calc child address "); Serial.println(_proposed_child_address,HEX);
      gblJoining.sourceAddress |= mySourceAddress; // This incorporates the parent address (and its trunk digit) into the child's address.
      // TOC Offer claim check (the guard)
      // THE GUARD (Nov 30, 2026, Gary's cover from Nov 28, 2026, smallest
      // first): before this address is offered, ask the address itself to
      // claim itself - the same claim check the trunk path uses. My child
      // table cannot see every holder: a child whose parent was replaced -
      // or whose parent left and rejoined, as unit3 did on the bench today
      // - holds its address while the new parent's table stands blank, and
      // offering that address would mint a duplicate. A holder sitting in
      // NetAlive answers a directed REQUEST_ACK (its registry slot parks
      // on that message); silence for WHAT_CLAIM_CHECK_MS frees the
      // address. A claimed fill address is SKIPPED by the offer state (its
      // slot is masked in claimSkipMask), never offered.
      if (gblJoining.claimPassed && (gblJoining.claimCandidate == gblJoining.sourceAddress))
      {
        // Claim check passed - fall through and offer it (transmit block below).
      }
      else if (gblJoining.claimPending)
      {
        return;  // A claim check is still running - the WHAT_NEW_CHILD_OFFER state resolves it.
      }
      else
      {
        // Start the claim check: ask the candidate address for an ACK and
        // wait out the silence window (WHAT_CLAIM_CHECK_MS).
        WHAT_StartClaimCheck(gblJoining.sourceAddress, false, _myChild_available_Index);
        return;
      }
    }
    // *******  NOTE:  This gblJoining.sourceAddress is checked when recieving ACCEPT_PARENT_06 *********** // 
    //Serial.print("mySource"); Serial.println(mySourceAddress,HEX);
    //Serial.print("_proposed_child_address:0x"); Serial.println(_proposed_child_address,HEX);

    if (gblJoining.sourceAddress < 0xFFFF)
    {
  // A valid child address is available. (PROPOSED, Nov 25, 2026: the cap was
  // < 0x4FFF under the old depth rule; any legal proposed address - fill or
  // trunk - is below the broadcast address.)
      WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
      uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, false, 0xFFFF, mySourceAddress, PROPOSE_CHILD_NUMBER_05, 9);   // Send this to all devices. (Total was 8 before the flags byte was appended, Nov 25, 2026.)
      _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.sourceAddress);//in order to support multibyte MIDs, put the high byte first.
      _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.sourceAddress);
      _WHAT_Tx_Packet.payload[_index++] = highByte(gblJoining.heardTempID);  // STEP 1 (Nov 24, 2026): temp ID echo - binds this offer to the preemie whose search was heard.
      _WHAT_Tx_Packet.payload[_index++] = lowByte(gblJoining.heardTempID);
      _WHAT_Tx_Packet.payload[_index++] = 0;  // PROPOSED (Nov 25, 2026): flags byte - 0x00 = ordinary offer (the replacement build above sends 0x01). Appended at the end, so older builds reading the address and temp ID at their fixed offsets are unaffected.
      WHAT_TransmitPacket(_WHAT_Tx_Packet);

      gblRegistry.message[gblRegistry.reusableSlot].MessageID = ACCEPT_PARENT_06;  // these are prospective parents offering free addresses.
      gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_ACCEPT_PARENT_06; // Message callback set here to collect the responses
      gblMailbox.networkStateColor = WHAT_LIGHT_OFF;

      gblRxFlags.f_ACCEPT_PARENT_06 = false;   // Clear the message reception flag.

      #ifdef CHILD_MONITOR
        WHAT_MonHex(F("propose child "), gblJoining.sourceAddress);
      #endif

    }//End if my address proposal will be vaild.
  }// End If I have an available child slot

}

// *****************
// TOC Individual Recieve messages
// TOC Abandon received from a child
void Rx_ABANDON_CHILD_05 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{  // One of this device's children is leaving it.
   // Clear the child information from the index.
   // Moving all the other children would also require giving them new addresses, which 
   // is unnecessary, so this slot will remain open.  New devices can re-use this address.
   // FIX (Nov 26, 2026): scan EVERY slot carrying the leaver's address.
   // Duplicate records for one address are real - a device replaced before
   // its old record was released leaves two.  The old code stopped at the
   // FIRST match and tested the proof against that slot only, so a stale
   // record standing in front of the live one made a genuine abandon read
   // as a security breach (seen on the bench Nov 26, 2026: the ghost in
   // slot 1 shadowed the live record in slot 2).  Now the scan releases
   // the slot whose latchkey verifies, and it is a breach only when NO
   // slot with that address verifies.  The loop bound is corrected too:
   // <= ran one slot past the end of the table.
   uint8_t _i=0;
   bool _addressSeen = false;   // At least one slot carries this address.
   bool _released = false;      // One of them verified and was released.
   while (_i<ChildMaxIndex)
   {
      if(_WHAT_Rx_Packet.sourceaddress == gblNetwork.children[_i].ChildAddress)
      { // a slot carries the leaver's address.  Before blanking, make sure it really was this child by checking the proof.
        _addressSeen = true;
        // STEP 1 (Nov 24, 2026): the message carries WHAT_Mix32(latchkey, child address, parent address) at +3..+6 - the latchkey itself is no longer transmitted, so the stored latchkey is never compared against anything that crossed the air.
        if(WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 3) == WHAT_Mix32(gblNetwork.children[_i].LatchKeyValue, _WHAT_Rx_Packet.sourceaddress, mySourceAddress))
        { // This is the child.  Remove it from the index.
            gblNetwork.children[_i].ChildAddress = 0xFFFF;
            gblNetwork.children[_i].LatchKeyValue = 0xFFFFFFFF;
            gblNetwork.children[_i].RelationshipType = 0;
            // PROPOSED (Nov 25, 2026): two completions this handler always
            // owed. (1) SAVE the release - the blanking used to be RAM-only,
            // so a power cycle resurrected the released child from EEPROM and
            // its address stayed spent forever. (2) CONFIRM it - the leaver
            // is waiting (bounded retries) to hear that its release is
            // durable before it wipes itself.
            WHAT_StoreEEPROM();
            {
              WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
              WHAT_TxStart(_WHAT_Tx_Packet, false, _WHAT_Rx_Packet.sourceaddress, mySourceAddress, REPLY_ABANDON_CONFIRM_03, 4);   // Send this to the leaving child.
              WHAT_TransmitPacket(_WHAT_Tx_Packet);
            }
            #ifdef CHILD_MONITOR
              Serial.println(F("child released"));
            #endif
            _released = true;
            _i = ChildMaxIndex;   // Released - stop scanning (the increment below carries the index past the loop bound).
        }//End Child removed
        // A failed proof on THIS slot is not a breach yet: a duplicate
        // record further down the table may still verify, so keep scanning.
      }// End if child match found.
    _i++; //Check the next entry.
   }// End while looking for child entry.
   if(_released)
   { // FORGET ON ABANDON (Nov 30, 2026, Gary's ruling): the release is
     // durable and the leaver confirmed - now drop the leaver's link
     // authority everywhere. Mine first: this device is a holder like
     // any other (a parent can hold entries naming its own child -
     // unit0's ghost entries naming 1000 were exactly that), and my
     // own broadcast below cannot reach my own table. Then tell the
     // whole network. (Abandon only: a lost declaration never sends
     // this - see FORGET_ADDRESS_03 in z_WHAT_Command.h.)
     WHAT_LinkClearSource(_WHAT_Rx_Packet.sourceaddress);
     if (_appForgetRoutine != NULL) _appForgetRoutine(_WHAT_Rx_Packet.sourceaddress);
     Tx_FORGET_ADDRESS_03(_WHAT_Rx_Packet.sourceaddress);
   }
   if(_addressSeen && !_released)
   {// Security breach... the proof value matched no record of this address.  Note the security breach (not yet implimented)
          WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
          _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
          _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
          _WHAT_Tx_Packet.destination = 0xFFFF;   // Send this to all devices.
          _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source ddress of this device.
          uint8_t _index = 0;
          _WHAT_Tx_Packet.payload[_index++] = 5; //Total payload length (including this byte)
          _WHAT_Tx_Packet.payload[_index++] = 4; //MID length (including this byte)
          _WHAT_Tx_Packet.payload[_index++] = highByte(Security_Breach_04);
          _WHAT_Tx_Packet.payload[_index++] = lowByte(Security_Breach_04);
          _WHAT_Tx_Packet.payload[_index++] = SB_BUMP;  //(bump)   A parent sees a request to abandon child, but the proof value is incorrect.
          WHAT_TransmitPacket(_WHAT_Tx_Packet);
   }// End security breach
}

// *****************
// TOC Individual Transmit messages
void Rx_REQUEST_ACK_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
    (void)_WHAT_Rx_Packet; (void)_index;   // Parameters unused - see the prototype note.
    gblRxFlags.f_REQUEST_ACK_03 = true;    // Clear the message flag so only new messages will be used.
      #ifdef CHILD_MONITOR
        Serial.println(F("rx ack request"));
      #endif

}
// *****************
// TOC Individual Transmit messages
void Tx_REPLY_ACKNOWLEDGE_03 (void)
{   
    WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
    WHAT_TxStart(_WHAT_Tx_Packet, false, 0xFFFF, mySourceAddress, REPLY_ACKNOWLEDGE_03, 4);   // Send this to all devices.
        WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

void Setup_WHAT_Show_Connection(void)
{
  // This is just an indication that the connection is complete.
  //Serial.print("Connected.   PANID:0x");Serial.println(gblNetwork.panID,HEX);
  //Serial.print("           Address:0x");Serial.println(mySourceAddress,HEX);
  //Serial.print("            Parent:0x");Serial.println(gblNetwork.parentAddress,HEX);
  //Serial.print("          LatchKey:0x");Serial.println(myLatchKeyNumber,HEX);
  

}

#endif  // If auto-addressing is defined.
