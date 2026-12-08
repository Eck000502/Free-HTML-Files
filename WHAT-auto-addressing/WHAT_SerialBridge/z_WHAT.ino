
#define WHAT_NETWORK_VERSION 26120701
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
// TOC Parent watch (Silver)
// TOC Control the network light
// TOC Initialize the MRF24J
// TOC Manual Restore PREEMIE state
// TOC Complete the PREEMIE reset
// TOC EEPROM initialization
// TOC PREEMIE EEPROM Values
// TOC EEPROM Storage
// TOC EEPROM retrieval
// TOC Link table begin
// TOC Link table messages
// TOC Link entry messages
// TOC Link interrogation
// TOC Link named commands
// TOC Identity handlers
// TOC Link entry helpers
// TOC Link dispatch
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
// TOC Alert sync
// TOC Recieve MRF24J buffer
// TOC Monitor tap
// TOC Recieve raw MRF24J messages
// TOC Indicate the network is alive
// TOC Per-child liveness (PROPOSED, Nov 25, 2026)
// TOC Liveness heartbeat (STEP 1, Nov 24, 2026)
// TOC Lost-child watch (PROPOSED, Nov 25, 2026)

// TOC Individual Recieve messages
      //TOC  WHAT_Buffer_RX returns TRUE if there is a new message in the recieve buffer.
// TOC Identify the message type and act accordingly
  // TOC Rx Beacon message
  // TOC Rx Data message
         //TOC THIS is where the recieved message activates the callback function.
  // TOC Rx Acknowledge message
  // TOC Rx MAC message (network creation/modification)
// TOC Handle the recieve payload

// TOC Individual Transmit messages
// TOC Claim check
// TOC Start claim check
// TOC Offer claim check (the guard)
// TOC Abandon this device's parent
// TOC Abandon received from a child
// TOC Join completion and commit-on-confirm
// TOC Birth announcement
// TOC Birth relay check
// TOC Join completion transmit
// TOC Proof: parent challenges a returning child
// TOC Proof: answer a challenge, self-resign on rejection
// TOC Check if the network is alive and give its status to the network status and light.
// TOC Handle Light color based on network status

// TOC Put new message into buffer
// TOC Transmit Message from buffer
// TOC Re-Transmit message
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
  //uint8_t u8_1  = 0xFF;   // SIZE (Dec 3, 2026): commented out, not deleted - u8_1 and u16_2..u16_4 are unreferenced in every WHAT folder on the bench machine (verified by search). The scratch pool is shared base/app space, so the fields stay visible here for any app that wants them; uncomment to restore. Saves 7 bytes of RAM.
  uint16_t u16_1  = 0xFFFF;
  //uint16_t u16_2  = 0xFFFF;
  //uint16_t u16_3  = 0xFFFF;
  //uint16_t u16_4  = 0xFFFF;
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
  bool f_RESET_TO_PREEMIE = false;          // Holding the network button at power on activates this. (was gblRxFlags.f_RESET_TO_PREEMIE)
  bool f_REQUEST_JOIN_NETWORK_03 = false;   // Preemie asking to join network
  bool f_NETWORK_ALERT_PREEMIE_03 = false;  // Notice from another device that a preemie is trying to join
  bool f_CHOOSE_NETWORK_05  = false;        // Notice to other networks that a network has accepted this preemie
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
  WHAT_EEPROM();  // restore any WHAT parameters from EEPROM (Source address/PANID, etc...)

  gblMailbox.networkState = WHAT_STARTUP;
  #ifdef BOOT_VERBOSE
  WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).

  WHAT_MonHexC(F("PAN "), gblNetwork.panID); WHAT_MonHexC(F(" me "), mySourceAddress); WHAT_MonHexC(F(" parent "), gblNetwork.parentAddress); WHAT_MonHexC(F(" key "), myLatchKeyNumber); WHAT_MonHex(F(" state "), gblMailbox.networkState);
    // (Nov 27, 2026: prints the entry table's active entries - the peer list is gone. Nov 30, 2026: the table is in the base now, so this census prints in every build.)
    Serial.print(F("entries:"));
    for(uint8_t _i=0; _i<WHAT_MAX_LINK_ENTRIES; _i++)
    {
      if(gblLink.entries[_i].source != 0xFFFF){ WHAT_MonDecC(F(" "), _i); WHAT_MonDecC(F(":out"), gblLink.entries[_i].output); WHAT_MonHexC(F("/"), gblLink.entries[_i].source); }
    }
  Serial.println();
  #endif
  mrf.init();
  Mrf24j_begin (gblNetwork.panID, mySourceAddress);
  // ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
// TOC  Register WHAT messages for reception
  #ifdef BOOT_VERBOSE
  Serial.println(F("WHAT Auto-addressing enabled"));
  #endif
  RegisterWHATMessage (REQUEST_JOIN_NETWORK_03, &Rx_REQUEST_JOIN_NETWORK_03); // This is an entry that will not change.
  RegisterWHATMessage (NETWORK_ALERT_PREEMIE_03, &Rx_NETWORK_ALERT_PREEMIE_03); // This is an entry that will not change.
  RegisterWHATMessage (PROPOSE_CHILD_NUMBER_05, &Rx_PROPOSE_CHILD_NUMBER_05); // This is an entry that will not change.
  RegisterWHATMessage (NETWORK_JOIN_COMPLETE_03, &Rx_NETWORK_JOIN_COMPLETE_03); // BIRTH ANNOUNCEMENT (Nov 30, 2026, Gary): registered permanently so EVERY member hears every birth - a member in an offer state stands down, and a member with children relays the birth down its subtree. (Before this it rode the reusable slot, armed only by a joining preemie in WHAT_PRE_CONFIRM_NEW_CHILD.)
  RegisterWHATMessage (ABANDON_CHILD_05, &Rx_ABANDON_CHILD_05); // This is an entry that will not change.
  RegisterWHATMessage (REPLY_ABANDON_CONFIRM_03, &Rx_REPLY_ABANDON_CONFIRM_03); // This is an entry that will not change. (PROPOSED, Nov 25, 2026)
  RegisterWHATMessage (REQUEST_PROOF_03, &Rx_REQUEST_PROOF_03); // This is an entry that will not change. (RETURN PROOF, Nov 29, 2026)
  RegisterWHATMessage (REPLY_PROOF_03, &Rx_REPLY_PROOF_03); // This is an entry that will not change. (RETURN PROOF, Nov 29, 2026)
  RegisterWHATMessage (REJECT_PROOF_03, &Rx_REJECT_PROOF_03); // This is an entry that will not change. (RETURN PROOF, Nov 29, 2026)
  RegisterWHATMessage (NETWORK_HEARTBEAT_03, &Rx_NETWORK_HEARTBEAT_03); // This is an entry that will not change. (STEP 1, Nov 24, 2026)
 
   // Trying to make these as re-usable messages.
  //RegisterWHATMessage (NETWORK_ALERT_PREEMIE_03, &Rx_NETWORK_ALERT_PREEMIE_03); // This is an entry that will not change.
  RegisterWHATMessage (NETWORK_ALLOW_PREEMIE_04, &Rx_NETWORK_ALLOW_PREEMIE_04); // This is an entry that will not change. (FIX, Nov 27, 2026: registered permanently - a MEMBER must hear another member's allow so it can offer a child too (Gary's design: any member offers when any member's button is pressed; the preemie chooses the lowest address). It used to be reachable only through the reusable slot a waiting preemie parks, so members never heard it and only the pressed unit could offer.)
  gblRegistry.reusableSlot = RegisterWHATMessage (0xFFFF, &holdingFunction); // This entry can be re-used during network adoption.
  WHAT_LinkTableBegin();  // LINK TABLE IN THE BASE (Nov 30, 2026): register the entry table's messages - every WHAT device carries the table by default since the split.
  RegisterWHATMessage (GET_IDENTITY_03, &Rx_GET_IDENTITY_03); // IDENTITY (Dec 1, 2026): every device can be asked what it is and what it is called - the configurator's census starts here.
  RegisterWHATMessage (SET_WHOAMI_03, &Rx_SET_WHOAMI_03); // IDENTITY (Dec 1, 2026): a configurator renames this node - directed only, EEPROM-backed, confirmed by a REPLY_WHOAMI_03.
  WHAT_LoadWhoami();  // IDENTITY (Dec 1, 2026): load the live name - the EEPROM name when its magic is good, else the factory name from the Identity panel.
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
  Mrf24j_Loop();  //Physical Layer 

   WHAT_StateCheck(); // This is only invoked when the device has created or connected to a network.
 
   WHATHouseKeeping();

  // put your main code here, to run repeatedly:
  Mrf24j_Loop();  //Physical Layer 
  RX_WHAT();
  Mrf24j_Loop();  //Physical Layer 

  WHAT_LinkDispatch();  // LINK TABLE IN THE BASE (Nov 30, 2026): match this pass's staged value packets against the entry table. (Before the split this ran from Loop_WHAT_LINK; the table is base infrastructure now, so its dispatch runs with the base loop. The app renders applied outputs after Loop_WHAT returns.)
  WHAT_LinkDumpCheck();  // Pace out REPLY packets for a pending GET.
  WHAT_IdentityReplyCheck();  // IDENTITY (Dec 1, 2026): pace out abilities / whoami replies for a pending GET_IDENTITY.
  WHAT_BirthRelayCheck();  // BIRTH ANNOUNCEMENT (Nov 30, 2026): re-transmit a heard birth down this device's subtree, once per birth.


}

// *************************************************************************
// TOC Monitor tap
// MONITOR TAP (Dec 5, 2026, Gary's revised design): dump the frame just
// pulled into gblQueues.rxPacket into the tap ring (gblTapRing, z_WHAT.h)
// and return - nothing else. NO filtering, NO policy in the base: the
// ring's existence is a condition of the WHAT_TAP switch (the ring and
// its indices are declared under the same #ifdef in z_WHAT.h), so this
// hook can never exist without somewhere to dump. Called from RX_WHAT
// before the base decides whether the message is for this unit, so a
// bridge app sees the whole network, not just its own mail. The APP
// drains the ring on its own cycle and applies the PAN filter itself.
// If the app falls a full ring behind, the oldest untaken frame is
// overwritten - the tap must never slow the network down.
#ifdef WHAT_TAP
void WHAT_TapDump(void)
{
  WHAT_TapFrame *_slot = &gblTapRing[gblTapWrite];
  _slot->panID = gblQueues.rxPacket.pan_id;
  _slot->source = gblQueues.rxPacket.sourceaddress;
  _slot->destination = gblQueues.rxPacket.destination;
  _slot->length = gblQueues.rxPacket.payload[0];
  if (_slot->length > NUM_PAYLOAD_BYTES) _slot->length = NUM_PAYLOAD_BYTES;
  for (uint8_t _i = 0; _i < _slot->length; _i++)
  {
    _slot->payload[_i] = gblQueues.rxPacket.payload[_i];
  }
  _slot->rssi = gblQueues.rxPacket.rssi;
  _slot->lqi = gblQueues.rxPacket.lqi;
  gblTapWrite++;
  if (gblTapWrite >= WHAT_TAP_RING_DEPTH) gblTapWrite = 0;
}
#endif

// *************************************************************************
// TOC Recieve raw MRF24J messages
void RX_WHAT (void)
{
  #define NumBufferMessages 8 
  static uint8_t _st_RxbufferIndex = 0;
  if (WHAT_Buffer_RX(gblQueues.rxPacket,_st_RxbufferIndex) )
  { //TOC  WHAT_Buffer_RX returns TRUE if there is a new message in the recieve buffer.
    #ifdef WHAT_TAP
    WHAT_TapDump();  // MONITOR TAP (Dec 5, 2026): dump the frame into the tap ring (gblTapRing) before the base decides whether it is for this unit.
    #endif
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
            Serial.print(F("No Destination Match: "));Serial.println(gblQueues.rxPacket.pan_id);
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
// TOC Re-Transmit message
//    #ifdef RETRANSMIT
    // Forward message (if necessary)
/*    Rev 200224
      revised view:  (copied to message reception area)
      1) If this device does not have any children, no need to forward ANY messages.
          - any recieved message would be from a different parentation line or this devices parent.
          - Later implimentation of "AmberAlert" when child loses parent will allow it to re-address, so all childrent should communicate direclty with parents.
          - targeted and global messages should come from parent, though direct messages will still be conveyed through lineage.
          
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
                                                      only forward if SOURCE is THIS device's child.(to parent)
              To summarize, only forward destination specific messages if they are FROM THIS devices child.          
           - if destination is global, ensure message SOURCE address includes this child's lineage... 
            for example, this address is 0123.  message arrives from SA 0223, do NOT forward. (sibling)
                         this address is 0123.  message arrives from SA 0243, do NOT forward. (cousin)
                         this address is 0123.  message arrives from SA 1243, do NOT forward. (nephew)
                         this address is 0123.  message arrives from SA 1224, do NOT forward. (great-nephew)
                         this address is 0123.  message arrives from SA 0023, DO forward (from parent, to children)
                         this address is 0123.  message arrives from SA 1323, DO forward (from children, to parent)
              To summarize, only forward global destination messages if they are from THIS devices child, or this device's parent.
          - Combining these, always forward messages with children's source address, destination address, OR 
                global destination from THIS DEVICE's parent.         
 */
     // REPEATER (Dec 7, 2026, Gary's rule - MEASUREMENT BUILD, scratch only):
     // repeat a received message when ALL of these hold:
     //   1) the PANID matches this network,
     //   2) this device is a parent (has children),
     //   3) the destination is not this device (broadcast FFFF included),
     //   4) HARD RULE: never repeat a child offer (PROPOSE_CHILD_NUMBER_05) -
     //      a preemie only ever hears offers from devices in direct contact,
     //   5) the message is not already in the transmit buffer - the buffer is
     //      a FIFO and sent packets are not wiped, so its slots are also the
     //      memory of the last transmissions; a match means this device has
     //      already sent (or is about to send) this exact message.
     if ((gblQueues.rxPacket.pan_id == gblNetwork.panID) && (gblQueues.rxPacket.destination != mySourceAddress) && gblNetwork.hasChildren)
     {
       bool _repeat = true;
       if ((gblQueues.rxPacket.payload[2] == highByte(PROPOSE_CHILD_NUMBER_05)) && (gblQueues.rxPacket.payload[3] == lowByte(PROPOSE_CHILD_NUMBER_05))) _repeat = false;
       if (_repeat)
       {
         for (uint8_t _t = 0; _t < TX_BUFFER_DEPTH; _t++)
         {
           if ((gblQueues.tx[_t].pan_id == gblQueues.rxPacket.pan_id)
             && (gblQueues.tx[_t].destination == gblQueues.rxPacket.destination)
             && (gblQueues.tx[_t].sourceaddress == gblQueues.rxPacket.sourceaddress)
             && (gblQueues.tx[_t].payload[0] == gblQueues.rxPacket.payload[0]))
           {
             bool _same = true;
             for (uint8_t _b = 1; (_b < gblQueues.rxPacket.payload[0]) && (_b < NUM_PAYLOAD_BYTES); _b++)
             {
               if (gblQueues.tx[_t].payload[_b] != gblQueues.rxPacket.payload[_b]) { _same = false; break; }
             }
             if (_same) { _repeat = false; break; }
           }
         }
       }
       if (_repeat)
       {
         WHAT_TransmitPacket(gblQueues.rxPacket); // Queue the received message verbatim.
       }
     }


    _st_RxbufferIndex++;
    // FIX: Enforce proper zero-indexed circular buffer bounds
    if(_st_RxbufferIndex >= RX_BUFFER_DEPTH ){ 
        _st_RxbufferIndex = 0; 
    }
  }// End if a message has arrived
}// End Function

// TOC Handle the recieve payload
void WHAT_PayloadHandler(void)
{// The PANID, SOURCE and DESTINATION have been verified that this routine
 //   is permitted to sift through the payload and act upon the MIDs
 //   this works on the global variable gblQueues.rxPacket that is buffered seperately.
 //   MIDs are compared to the registered list and when matches are found, callbacks are executed.
 
     uint8_t _length = gblQueues.rxPacket.payload[0];  // Total payload length.
    //Serial.print("Rx payload size:");Serial.println(_length);
    uint8_t _index = 1;
    while (_index < (_length - 1))
    { // Read the first command from the packet.
      uint8_t _NumBytes = gblQueues.rxPacket.payload[_index];  // each command starts with its total data length.
      //Serial.print("_NumBytes:");Serial.println(_NumBytes);
      //uint16_t _thisMessageID = (gblQueues.rxPacket.payload[_index + 1] *0x100) + gblQueues.rxPacket.payload[_index + 2]; // Message IDs uniquely identify message contents
      uint16_t _thisMessageID = gblQueues.rxPacket.payload[_index + 1]; // Message IDs uniquely identify message contents
      if (_thisMessageID > 0xEF) {
        _thisMessageID = _thisMessageID * 0x100 + gblQueues.rxPacket.payload[_index + 2];
      }
      for (uint8_t _i = 0; _i < gblRegistry.index; _i++)  // FIX (Dec 7, 2026): was <= - the scan read one slot PAST the last registration; that slot is zeroed (MID 0, NULL callback), so any packet parsing to MID 0 called address 0 and reset the unit. Found when a legacy 1-byte command (CMD_PWM01_04) wrapped in the modern 2-byte form parsed to MID 0 and reset every receiver.
      { // Search the registered messages and see if they want this messageID.
        if ( gblRegistry.message[_i]. MessageID ==  _thisMessageID)
        {
         #ifdef MATCH_MONITOR
          Serial.print(F("MID Match. Index:"));Serial.print(_i); Serial.print(F("MID:"));Serial.println(_thisMessageID, HEX);
          WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
          #endif  
         (* gblRegistry.message[_i].callback)(gblQueues.rxPacket, _index);
         //TOC THIS is where the recieved message activates the callback function.

        }
        #ifdef MATCH_MONITOR
        else
        {
          Serial.print(_thisMessageID,HEX);Serial.print(F("<>"));Serial.println(gblRegistry.message[_i]. MessageID,HEX);
        }
        #endif
      }// End search registered messages for a match.
      _index += (_NumBytes); // Move the index to the next message (if there is one)
      //Serial.print("_index:");Serial.println(_index);
    } // End While Index<length
}


// *************************************************************************
// *************************************************************************
void  WHATHouseKeeping(void)
{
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
    if (gblNetwork.childUnproven[_i] && ((gblNetwork.childProofNonce[_i] == 0 && gblNetwork.childProofSentAt[_i] == 0) || (uint32_t)(millis() - gblNetwork.childProofSentAt[_i]) >= (uint32_t)WHAT_PROOF_RETRY_MS) && (uint32_t)(millis() - gblNetwork.childProofLastTxAt) >= (uint32_t)WHAT_PROOF_RATE_LIMIT_MS)
    { // First challenge of an armed return (the trigger above zeroed both fields), or the last attempt has had its full retry interval - answered-and-failed attempts included, because the reply handler stamps SentAt when it settles one. BRAKE (Dec 7, 2026): a failed answer used to zero the nonce into an instant re-challenge, so an unmatchable record spun this exchange at full loop speed and flooded the network. (Re-)challenge with a fresh nonce:
      gblNetwork.childProofNonce[_i] = WHAT_Random32();
      if (gblNetwork.childProofNonce[_i] == 0) gblNetwork.childProofNonce[_i] = 1;  // 0 means "none outstanding".
      gblNetwork.childProofSentAt[_i] = millis();
      gblNetwork.childProofLastTxAt = millis();   // RATE LIMIT (Dec 8, 2026): the hard floor's stamp - transmit time only, nothing else writes it.
      WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
      uint8_t _pIndex = WHAT_TxStart(_WHAT_Tx_Packet, false, gblNetwork.children[_i].ChildAddress, mySourceAddress, REQUEST_PROOF_03, 8);   // Directed to the returning child.
      WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, gblNetwork.childProofNonce[_i]); _pIndex += 4;
      WHAT_TransmitPacket(_WHAT_Tx_Packet);
      #ifdef PROOF_MONITOR
      WHAT_MonHex(F("proof challenge "), gblNetwork.children[_i].ChildAddress);
      Serial.print(F("proof nonce sent ")); Serial.println(gblNetwork.childProofNonce[_i], HEX);   // DIAGNOSTIC (Dec 8, 2026): the exact nonce this challenge carries - compared against the answer print in Rx_REPLY_PROOF_03.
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
    if (gblNetwork.parentUnproven && ((gblNetwork.parentProofNonce == 0 && gblNetwork.parentProofSentAt == 0) || (uint32_t)(millis() - gblNetwork.parentProofSentAt) >= (uint32_t)WHAT_PROOF_RETRY_MS) && (uint32_t)(millis() - gblNetwork.parentProofLastTxAt) >= (uint32_t)WHAT_PROOF_RATE_LIMIT_MS)
    { // First challenge of an armed return, or the last attempt has had its full retry interval - the BRAKE of Dec 7, 2026 applies here too (the reply handler stamps parentProofSentAt when it settles a failed attempt). (Re-)challenge with a fresh nonce:
      gblNetwork.parentProofNonce = WHAT_Random32();
      if (gblNetwork.parentProofNonce == 0) gblNetwork.parentProofNonce = 1;  // 0 means "none outstanding".
      gblNetwork.parentProofSentAt = millis();
      gblNetwork.parentProofLastTxAt = millis();   // RATE LIMIT (Dec 8, 2026): the hard floor's stamp - transmit time only, nothing else writes it.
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
   return 0xFF;}  // HARDENED (Dec 7, 2026): the overflow path used to write past the array anyway; refuse the registration instead.
  uint8_t ret = gblRegistry.index; // this is the table entry index for THIS message.  This allows entries to be changed.
  gblRegistry.message[gblRegistry.index].MessageID = _MessageID;
  gblRegistry.message[gblRegistry.index].callback = callback;    // Function to be called if this message arrives.
  gblRegistry.index++;
  return ret;
}

// *************************************************************************
// TOC Put new message into buffer
void WHAT_TransmitPacket (WHAT_Packet _WHAT_Tx_Packet)
{
  // STEP 1 (Nov 24, 2026): every transmission re-arms the heartbeat deadline -
  // the heartbeat only fires if a full interval passes with NO transmission.
  // The per-device jitter (from the low nibble of the source address) keeps a
  // fleet of quiet devices from synchronizing their heartbeats into collisions.
  gbl_t_NextHeartbeat = millis() + WHAT_HEARTBEAT_INTERVAL_MS + ((_WHAT_Tx_Packet.sourceaddress & 0x0F) * 173) % 1000;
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
// the store routine writes 14 records (indices 1..14) of 9 bytes each
// (2 address + 4 latchkey + 1 relation + 2 security) = 126 bytes. If the child
// record layout ever changes size, this number must change with it.
#define EEPROM_LINK_LOCATION (_EEPROM_Child_LOCATION + 126)
// PER-OUTPUT LINK TABLE (Nov 27, 2026): the block at EEPROM_LINK_LOCATION
// now holds the link ENTRY table, not the old peer list: a 2-byte magic
// (WHAT_LINK_ENTRY_MAGIC1/2 in z_WHAT_FullLink.h) followed by
// WHAT_MAX_LINK_ENTRIES x 8 bytes (output, source, command, channel,
// flags, value) = 130 bytes total, spanning 0x90..0x111. NOTE for Step 2: the
// send-counter block once planned at 0xB0 now falls INSIDE this span -
// it must be placed after the WHOAMI block (EEPROM_WHOAMI_LOCATION + 27)
// when Step 2 is built.
#define EEPROM_WHOAMI_LOCATION (EEPROM_LINK_LOCATION + 130)
// IDENTITY (Dec 1, 2026): the whoami block, right after the link entry
// table: a 2-byte magic (WHAT_WHOAMI_MAGIC1/2, in z_WHAT.h) followed by
// 25 name bytes (24 chars + 0) = 27 bytes total, spanning
// EEPROM_WHOAMI_LOCATION..+26 (0x102..0x11C with the current layout).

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
    #ifdef BOOT_VERBOSE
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

    // Retrieve the link ENTRY table (Nov 27, 2026 - was the peer list).
    // The 2-byte magic guards the layout: EEPROM written by the old
    // peer-list build (or never written) has no magic, and the table
    // loads BLANK instead of as garbage entries. The first
    // _EEPROM_store_links() afterwards writes the new layout.
    if ((EEPROM.read(EEPROM_LINK_LOCATION) == WHAT_LINK_ENTRY_MAGIC1) && (EEPROM.read(EEPROM_LINK_LOCATION + 1) == WHAT_LINK_ENTRY_MAGIC2))
    {
      uint8_t _EEPROM_Link_Location = EEPROM_LINK_LOCATION + 2;
      for(uint8_t _i=0;_i<WHAT_MAX_LINK_ENTRIES;_i++)
      {
        gblLink.entries[_i].output = EEPROM.read(_EEPROM_Link_Location++);
        gblLink.entries[_i].source = EEPROM.read(_EEPROM_Link_Location++) + EEPROM.read(_EEPROM_Link_Location++) * 0x100;
        gblLink.entries[_i].command = EEPROM.read(_EEPROM_Link_Location++) + EEPROM.read(_EEPROM_Link_Location++) * 0x100;
        gblLink.entries[_i].channel = EEPROM.read(_EEPROM_Link_Location++);
        gblLink.entries[_i].flags = EEPROM.read(_EEPROM_Link_Location++);
        gblLink.entries[_i].value = EEPROM.read(_EEPROM_Link_Location++);
        gblLink.entries[_i].lastValue = 0xFF;  // RAM only: nothing heard yet this boot, so the first packet counts as a change.
      }
    }
    else
    {
      for(uint8_t _i=0;_i<WHAT_MAX_LINK_ENTRIES;_i++)
      {
        gblLink.entries[_i].output = 0xFF;
        gblLink.entries[_i].source = 0xFFFF;
        gblLink.entries[_i].command = 0;
        gblLink.entries[_i].channel = 0;
        gblLink.entries[_i].flags = 0;
        gblLink.entries[_i].value = 0;
        gblLink.entries[_i].lastValue = 0xFF;
      }
    }
    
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
      gblNetwork.children[_i].Security = EEPROM.read(_EEPROM_Child_Location++) + (EEPROM.read(_EEPROM_Child_Location++) * 0x100);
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
  #ifdef BOOT_VERBOSE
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

  _EEPROM_store_links();  // LINK TABLE IN THE BASE (Nov 30, 2026): the entry table is stored with everything else now - it is part of the base.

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
    EEPROM.write(_EEPROM_Child_Location++, lowByte(gblNetwork.children[_i].Security)); EEPROM.write(_EEPROM_Child_Location++, highByte(gblNetwork.children[_i].Security));
    //Serial.println(_EEPROM_Child_Location,HEX);
   }
   #ifdef BOOT_VERBOSE
   WHAT_MonHex(F("EEPROM end "), _EEPROM_Child_Location);
   #endif
}


void _EEPROM_store_links(void)
{ //Having this as a seperate file allows just the link list to be updated.
// LINK TABLE IN THE BASE (Nov 30, 2026): always compiled - the table is part of the base now.
// Store the link ENTRY table (Nov 27, 2026 - was the peer list; the
// function keeps its name so WHAT_StoreEEPROM and the link code are
// unchanged). Layout: magic (2) + WHAT_MAX_LINK_ENTRIES x 8 bytes.
  uint8_t _EEPROM_Link_Location = EEPROM_LINK_LOCATION;
  EEPROM.write(_EEPROM_Link_Location++, WHAT_LINK_ENTRY_MAGIC1); EEPROM.write(_EEPROM_Link_Location++, WHAT_LINK_ENTRY_MAGIC2);
  for(uint8_t _i=0;_i<WHAT_MAX_LINK_ENTRIES;_i++)
  {
  EEPROM.write(_EEPROM_Link_Location++, gblLink.entries[_i].output);
  EEPROM.write(_EEPROM_Link_Location++, lowByte(gblLink.entries[_i].source)); EEPROM.write(_EEPROM_Link_Location++, highByte(gblLink.entries[_i].source));
  EEPROM.write(_EEPROM_Link_Location++, lowByte(gblLink.entries[_i].command)); EEPROM.write(_EEPROM_Link_Location++, highByte(gblLink.entries[_i].command));
  EEPROM.write(_EEPROM_Link_Location++, gblLink.entries[_i].channel);
  EEPROM.write(_EEPROM_Link_Location++, gblLink.entries[_i].flags);
  EEPROM.write(_EEPROM_Link_Location++, gblLink.entries[_i].value);
  }
}

// *************************************************************************
// TOC Link table begin
// LINK TABLE IN THE BASE (Nov 30, 2026, Gary's split): the entry table's
// messages are registered here, called from WHAT_begin, so every WHAT
// device carries the table by default - with or without the pairing
// ritual in z_WHAT_FullLink. (The sections that follow moved here from
// z_WHAT_FullLink.ino in the same split.)
void WHAT_LinkTableBegin (void)
{
  gblLink.reusableSlot = RegisterWHATMessage (0xFFFF, &holdingFunction); // The link layer's reusable registry slot: parked on the holding function, armed to REPLY_LINK_ENTRY_03 by Tx_GET_LINK_ENTRY_03 when this device asks a question - the one window the device itself opens (Gary's rotation rule). Parking REPLY here is what makes a seat for FORGET_ADDRESS_03 below with no registry growth.
  RegisterWHATMessage (CMD_PWM01_04, &Rx_CMD_PWM01_04); // Value staging: a source's PWM values. (In an app that also registers these commands itself, this registration replaces the app's - the app receives value packets through the link dispatch and its directed path.)
  RegisterWHATMessage (CMD_DIG01_04, &Rx_CMD_DIG01_04); // Value staging: a source's digital mask/states.
  RegisterWHATMessage (SET_LINK_ENTRY_03, &Rx_SET_LINK_ENTRY_03); // PER-OUTPUT LINK TABLE (Nov 27, 2026): a directed message writes one entry of this device's table.
  RegisterWHATMessage (GET_LINK_ENTRY_03, &Rx_GET_LINK_ENTRY_03); // PER-OUTPUT LINK TABLE (Nov 27, 2026): interrogate entries - directed asks one unit, broadcast asks every unit with entries.
  RegisterWHATMessage (FORGET_ADDRESS_03, &Rx_FORGET_ADDRESS_03); // FORGET ON ABANDON (Nov 30, 2026): a parent's confirmed abandon is broadcast under this ID; holders clear the departed address's link entries.
  RegisterWHATMessage (GOODMORNING_02, &Rx_NamedCommand_02); // NAMED COMMANDS (Dec 7, 2026, Gary): entries flagged LINK_ENTRY_FLAG_VALUE answer a household command with their stored value. One handler reads the packet's own ID to tell the four apart.
  RegisterWHATMessage (GOODNIGHT_02, &Rx_NamedCommand_02);
  RegisterWHATMessage (I_ARRIVEDHOME_02, &Rx_NamedCommand_02);
  RegisterWHATMessage (I_LEAVINGHOME_02, &Rx_NamedCommand_02);
}

// *************************************************************************
// TOC Link table messages
void Rx_CMD_DIG01_04 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // Value staging (Nov 27, 2026). CMD_DIG01_04 format (z_WHAT_Command.h):
  // [length][MID][MASK][STATES] - the MASK says which channels this
  // message commands; the STATES byte carries their on/off bits. Stage
  // both bytes (and the source, captured with them); WHAT_LinkDispatch
  // extracts per-entry channel values, mask-gated. (The original draft
  // handler read a packed byte at _index + 4 from a format this command
  // never used, and was never registered; this one is.)
  gblJoining.sourceAddress = _WHAT_Rx_Packet.sourceaddress;
  gblLink.commandedSource = _WHAT_Rx_Packet.sourceaddress;
  gblLink.commandedDestination = _WHAT_Rx_Packet.destination;
  gblLink.commandedDigMask = _WHAT_Rx_Packet.payload[_index + 2];
  gblLink.commandedOutputs = _WHAT_Rx_Packet.payload[_index + 3];
  gblLinkRxFlags.f_CMD_DIG01_04 = true;
   #ifdef LINK_VERBOSE
   Serial.println(F("Rx Digital staged"));   // Arrival only (Nov 30, 2026): staging is not application - WHAT_LinkDispatch reports an applied change as "Rx Digital Command" under LINK_MONITOR. (Renamed Nov 30, 2026, so the arrival line and the applied line cannot be confused.)
   #endif
}

void Rx_CMD_PWM01_04 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // Value staging (Nov 27, 2026): a source's analog values arrive as
  // CMD_PWM01_04 blocks (the same blocks WHAT_RemoteControl sends) -
  // channel at _index + 2, value (0-100) at _index + 3. The payload
  // handler calls this once per block in the packet. Values stage into
  // gblLink.commandedPWM[] with the source captured alongside;
  // WHAT_LinkDispatch matches them against the entry table.
  gblJoining.sourceAddress = _WHAT_Rx_Packet.sourceaddress;
  gblLink.commandedSource = _WHAT_Rx_Packet.sourceaddress;
  gblLink.commandedDestination = _WHAT_Rx_Packet.destination;
  uint8_t _channel = _WHAT_Rx_Packet.payload[_index + 2];
  if ((_channel >= 1) && (_channel <= NUM_OUTPUTS))
  {
    gblLink.commandedPWM[_channel - 1] = _WHAT_Rx_Packet.payload[_index + 3];
  }
  gblLinkRxFlags.f_CMD_PWM01_04 = true;
   #ifdef LINK_VERBOSE
   Serial.println(F("Rx PWM staged"));   // Arrival only (Nov 30, 2026): whether it changed anything is reported by WHAT_LinkDispatch as "Rx PWM Command" under LINK_MONITOR. (Renamed Nov 30, 2026, so the arrival line and the applied line cannot be confused.)
   #endif
}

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

void Rx_FORGET_ADDRESS_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // FORGET ON ABANDON (Nov 30, 2026, Gary's ruling): a parent whose
  // child verifiably abandoned broadcasts this notice; clear every
  // link entry naming the departed address (WHAT_LinkClearPeer
  // persists if it cleared anything) and, since Dec 3, 2026 (Gary's
  // extension), every child record carrying it too. A notice naming MY OWN address
  // is ignored: I know whether I left, and a forged notice must not
  // strip a live member's table. Lost declarations never send this -
  // a lost child may return, and a replacement at its address keeps
  // the inherited entries.
  uint16_t _forgotten = _WHAT_Rx_Packet.payload[_index + 3] + _WHAT_Rx_Packet.payload[_index + 4] * 0x100;
  if (_forgotten == mySourceAddress) return;
  // CHILD TABLES TOO (Dec 3, 2026, Gary's ruling): the Nov 30 forget
  // cleared link entries only. A hearer can also carry the departed
  // address in its CHILD table - a stale record from an older topology,
  // or a duplicate standing next to the live one - and that record is
  // just as dead as a link entry. Blank every slot carrying the address
  // (duplicates are real, so the scan does not stop at the first), and
  // save once if anything changed.
  bool _childCleared = false;
  for (uint8_t _i = 0; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress == _forgotten)
    {
      gblNetwork.children[_i].ChildAddress = 0xFFFF;
      gblNetwork.children[_i].LatchKeyValue = 0xFFFFFFFF;
      gblNetwork.children[_i].RelationshipType = 0;
      gblNetwork.children[_i].Security = 0xFFFF;
      _childCleared = true;
    }
  }
  if (_childCleared)
  {
    WHAT_StoreEEPROM();
    #ifdef CHILD_MONITOR
      WHAT_MonHex(F("forgot child "), _forgotten);
    #endif
  }
  if (WHAT_LinkClearPeer(_forgotten))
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
  if (_entry >= WHAT_MAX_LINK_ENTRIES) return;
  uint8_t _output = _WHAT_Rx_Packet.payload[_index + 4];
  uint16_t _source = _WHAT_Rx_Packet.payload[_index + 5] + _WHAT_Rx_Packet.payload[_index + 6] * 0x100;
  uint16_t _command = _WHAT_Rx_Packet.payload[_index + 7] + _WHAT_Rx_Packet.payload[_index + 8] * 0x100;
  uint8_t _channel = _WHAT_Rx_Packet.payload[_index + 9];
  uint8_t _flags = _WHAT_Rx_Packet.payload[_index + 10];
  uint8_t _value = _WHAT_Rx_Packet.payload[_index + 11];
  WHAT_LinkEntry *_e = &gblLink.entries[_entry];
  if (_source == 0xFFFF)
  { // A set naming the blank source clears the entry.
    _e->output = 0xFF; _e->source = 0xFFFF; _e->command = 0; _e->channel = 0; _e->flags = 0; _e->value = 0; _e->lastValue = 0xFF;
  }
  else
  {
    if (_output >= NUM_OUTPUTS) return;  // This device has no such output - refuse rather than corrupt the table.
    _e->output = _output; _e->source = _source; _e->command = _command; _e->channel = _channel; _e->flags = _flags; _e->value = _value; _e->lastValue = 0xFF;  // lastValue reset: the next packet from the (new) source counts as a change.
  }
  _EEPROM_store_links();  // Persist the table (the function keeps its Nov 24 name; it stores the entry table now).
   #ifdef LINK_VERBOSE
   WHAT_MonDecC(F("entry "), _entry); WHAT_MonDecC(F(" out "), _e->output); WHAT_MonHexC(F(" src "), _e->source); WHAT_MonHexC(F(" cmd "), _e->command); WHAT_MonDecC(F(" ch "), _e->channel); WHAT_MonHexC(F(" flags "), _e->flags); WHAT_MonDec(F(" val "), _e->value);
   #endif
}

void Tx_SET_LINK_ENTRY_03 (uint16_t _destination, uint8_t _entry, uint8_t _output, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags, uint8_t _value)
{
  // The sending half of SET_LINK_ENTRY_03, for configurator apps (a
  // Teensy app arranging a smaller device's outputs, or a device
  // arranging its own table through the same path). Byte-counted
  // twice, per the claim-check lesson: 9 data bytes after a 2-byte
  // MID; block size 12 counts from the size byte; total payload 13
  // counts the total-length byte itself. (The value byte joined the
  // layout Dec 7, 2026, Gary's design.)
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  _WHAT_Tx_Packet.WHAT_DATA_MESSAGE;
  _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
  _WHAT_Tx_Packet.destination = _destination;   // Directed: exactly one device applies a set.
  _WHAT_Tx_Packet.sourceaddress = mySourceAddress;
  uint8_t _index = 0;
  _WHAT_Tx_Packet.payload[_index++] = 13; //Total payload length (including this byte)
  _WHAT_Tx_Packet.payload[_index++] = 12; //Block length (including this byte): 1 + 2 MID + 9 data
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
  _WHAT_Tx_Packet.payload[_index++] = _value;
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
// paced by WHAT_LinkDumpCheck(): each unit waits (its address % 16) x
// LINK_DUMP_JITTER_MS before starting, then sends one entry every
// LINK_REPLY_SPACING_MS - the heartbeat's transmit-when-quiet idiom.
#define LINK_REPLY_SPACING_MS 40
#define LINK_DUMP_JITTER_MS 150

void Rx_GET_LINK_ENTRY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (mySourceAddress >= 0xFFFF) return;  // A preemie has no list to give, and no name to give it under.
  uint8_t _selector = _WHAT_Rx_Packet.payload[_index + 3];
  bool _broadcast = (_WHAT_Rx_Packet.destination >= 0xFFFF);
  if (_broadcast)
  { // Broadcast asks only units WITH entries (Gary's rule). A single
    // entry ask stays silent if that entry is blank; an "all" ask
    // stays silent if the whole table is blank.
    if (_selector < WHAT_MAX_LINK_ENTRIES)
    {
      if (gblLink.entries[_selector].source == 0xFFFF) return;
    }
    else
    {
      bool _any = false;
      for (uint8_t _i = 0; _i < WHAT_MAX_LINK_ENTRIES; _i++)
      {
        if (gblLink.entries[_i].source != 0xFFFF) { _any = true; break; }
      }
      if (!_any) return;
    }
  }
  gblLink.dumpRequester = _WHAT_Rx_Packet.sourceaddress;
  gblLink.dumpSelector = _selector;
  gblLink.dumpNextEntry = (_selector < WHAT_MAX_LINK_ENTRIES) ? _selector : 0;
  gblLink.dumpEndPending = false;
  gblLink.dumpNextAt = millis() + (_broadcast ? (uint32_t)(mySourceAddress % 16) * LINK_DUMP_JITTER_MS : 0);
  gblLink.dumpActive = true;
   #ifdef LINK_MONITOR
   WHAT_MonHexC(F("GET entries from "), _WHAT_Rx_Packet.sourceaddress); WHAT_MonDec(F(" selector "), _selector);
   #endif
}

void WHAT_LinkDumpCheck(void)
{
  if (!gblLink.dumpActive) return;
  if ((int32_t)(millis() - gblLink.dumpNextAt) < 0) return;

  if (gblLink.dumpEndPending)
  {
    Tx_REPLY_LINK_ENTRY_03(gblLink.dumpRequester, 0xFF);  // End of this unit's list.
    gblLink.dumpActive = false;
    return;
  }

  if (gblLink.dumpSelector < WHAT_MAX_LINK_ENTRIES)
  { // A single entry was asked for (a directed ask gets it even if blank - the blank IS the answer).
    Tx_REPLY_LINK_ENTRY_03(gblLink.dumpRequester, gblLink.dumpSelector);
    gblLink.dumpEndPending = true;
    gblLink.dumpNextAt = millis() + LINK_REPLY_SPACING_MS;
    return;
  }

  while ((gblLink.dumpNextEntry < WHAT_MAX_LINK_ENTRIES) && (gblLink.entries[gblLink.dumpNextEntry].source == 0xFFFF))
    gblLink.dumpNextEntry++;
  if (gblLink.dumpNextEntry < WHAT_MAX_LINK_ENTRIES)
  {
    Tx_REPLY_LINK_ENTRY_03(gblLink.dumpRequester, gblLink.dumpNextEntry);
    gblLink.dumpNextEntry++;
  }
  else
  {
    gblLink.dumpEndPending = true;
  }
  gblLink.dumpNextAt = millis() + LINK_REPLY_SPACING_MS;
}

void Tx_REPLY_LINK_ENTRY_03 (uint16_t _destination, uint8_t _entry)
{
  // One entry, reported in SET's exact data layout so a configurator
  // parses both the same way. Entry 0xFF = end-of-list marker (all
  // fields blank). Byte count: 9 data bytes after a 2-byte MID; block
  // 12; total 13 - the same arithmetic as SET_LINK_ENTRY_03.
  uint8_t _output = 0xFF;
  uint16_t _source = 0xFFFF;
  uint16_t _command = 0xFFFF;
  uint8_t _channel = 0xFF;
  uint8_t _flags = 0xFF;
  uint8_t _value = 0xFF;
  if (_entry < WHAT_MAX_LINK_ENTRIES)
  {
    _output = gblLink.entries[_entry].output;
    _source = gblLink.entries[_entry].source;
    _command = gblLink.entries[_entry].command;
    _channel = gblLink.entries[_entry].channel;
    _flags = gblLink.entries[_entry].flags;
    _value = gblLink.entries[_entry].value;
  }
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, REPLY_LINK_ENTRY_03, 13);   // Directed back to the asker.
  _WHAT_Tx_Packet.payload[_index++] = _entry;
  _WHAT_Tx_Packet.payload[_index++] = _output;
  _WHAT_Tx_Packet.payload[_index++] = lowByte(_source);
  _WHAT_Tx_Packet.payload[_index++] = highByte(_source);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(_command);
  _WHAT_Tx_Packet.payload[_index++] = highByte(_command);
  _WHAT_Tx_Packet.payload[_index++] = _channel;
  _WHAT_Tx_Packet.payload[_index++] = _flags;
  _WHAT_Tx_Packet.payload[_index++] = _value;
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
  gblRegistry.message[gblLink.reusableSlot].MessageID = REPLY_LINK_ENTRY_03;
  gblRegistry.message[gblLink.reusableSlot].callback = &Rx_REPLY_LINK_ENTRY_03;
  gblLinkRxFlags.f_REPLY_LINK_ENTRY_03 = false;    // Clear the message flag so only new messages will be used.
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, GET_LINK_ENTRY_03, 5);
  _WHAT_Tx_Packet.payload[_index++] = _selector;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

void Rx_REPLY_LINK_ENTRY_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  // Stage the reply for the asking app; LINK_MONITOR prints it, which
  // is also how a bench census reads out on the asker's serial log.
  gblLink.replyFrom = _WHAT_Rx_Packet.sourceaddress;
  gblLink.replyEntry = _WHAT_Rx_Packet.payload[_index + 3];
  gblLink.replyOutput = _WHAT_Rx_Packet.payload[_index + 4];
  gblLink.replySource = _WHAT_Rx_Packet.payload[_index + 5] + _WHAT_Rx_Packet.payload[_index + 6] * 0x100;
  gblLink.replyCommand = _WHAT_Rx_Packet.payload[_index + 7] + _WHAT_Rx_Packet.payload[_index + 8] * 0x100;
  gblLink.replyChannel = _WHAT_Rx_Packet.payload[_index + 9];
  gblLink.replyFlags = _WHAT_Rx_Packet.payload[_index + 10];
  gblLinkRxFlags.f_REPLY_LINK_ENTRY_03 = true;
   #ifdef LINK_MONITOR
   if (gblLink.replyEntry >= 0xFF)
   {
     WHAT_MonHex(F("list end from "), gblLink.replyFrom);
   }
   else
   {
     WHAT_MonHexC(F("entry from "), gblLink.replyFrom); WHAT_MonDecC(F(" #"), gblLink.replyEntry); WHAT_MonDecC(F(" out "), gblLink.replyOutput); WHAT_MonHexC(F(" src "), gblLink.replySource); WHAT_MonHexC(F(" cmd "), gblLink.replyCommand); WHAT_MonDecC(F(" ch "), gblLink.replyChannel); WHAT_MonHex(F(" flags "), gblLink.replyFlags);
   }
   #endif
}

// *************************************************************************
// TOC Link named commands
// NAMED COMMANDS (Dec 7, 2026, Gary's design): the household commands
// GOODMORNING_02 / GOODNIGHT_02 / I_ARRIVEDHOME_02 / I_LEAVINGHOME_02
// carry no value of their own - they are basic on/offs. A link entry
// answers one by naming it in its command field with
// LINK_ENTRY_FLAG_VALUE set: the entry's VALUE field is what the output
// takes when the command arrives (0 = off, 100 = on, or a level
// between). The command may come from ANY source - a command entry's
// stored source is 0xFFFE ("any"), never a device - and every arrival
// acts: a command is an event, not a value, so there is no change-only
// vote here. Entries without the flag are untouched by this handler;
// the primary actions on these commands belong to the app - this is
// only the generic-I/O binding. One handler serves all four commands:
// it reads the packet's own message ID to tell them apart.
void Rx_NamedCommand_02 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  uint16_t _mid = _WHAT_Rx_Packet.payload[_index + 1] * 0x100 + _WHAT_Rx_Packet.payload[_index + 2];
  bool _applied = false;
  for (uint8_t _i = 0; _i < WHAT_MAX_LINK_ENTRIES; _i++)
  {
    WHAT_LinkEntry *_e = &gblLink.entries[_i];
    if ((_e->source == 0xFFFF) || (_e->command != _mid)) continue;
    if (!(_e->flags & LINK_ENTRY_FLAG_VALUE)) continue;
    if (_e->output >= NUM_OUTPUTS) continue;
    uint8_t _v = (_e->value > 100) ? 100 : _e->value;
    gblLinkIO.outputValue[_e->output] = _v;
    gblLink.lastAdoptedLevel[_e->output] = _v;
    _applied = true;
  }
  if (_applied) gblLinkRxFlags.f_LINK_OUTPUTS_APPLIED = true;
   #ifdef LINK_MONITOR
   if (_applied) WHAT_MonHex(F("Rx Named Command "), _mid);   // Change-only spirit (Nov 30, 2026): a command no entry answers stays silent.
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
    _WHAT_Tx_Packet.payload[_index++] = (WHAT_ABILITY_WORD >> (_i * 8)) & 0xFF;
  _WHAT_Tx_Packet.payload[_index++] = highByte(gblNetwork.parentAddress);
  _WHAT_Tx_Packet.payload[_index++] = lowByte(gblNetwork.parentAddress);
  for (uint8_t _i = 0; _i < 10; _i++)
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

void Tx_GET_IDENTITY_03 (uint16_t _destination, uint8_t _selector)
{
  // The asking half, for configurator apps: _destination is one unit, or
  // 0xFFFF to census every member; _selector is the parts mask (1
  // abilities, 2 whoami, 3 both). Byte count: 1 data byte after a 2-byte
  // MID; block 4; total 5 - the same arithmetic as Tx_GET_LINK_ENTRY_03.
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _index = WHAT_TxStart(_WHAT_Tx_Packet, true, _destination, mySourceAddress, GET_IDENTITY_03, 5);
  _WHAT_Tx_Packet.payload[_index++] = _selector;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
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
    strcpy_P(gblIdentity.whoami, WHAT_WHOAMI_DEFAULT);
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
    strcpy_P(gblIdentity.whoami, WHAT_WHOAMI_DEFAULT);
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

// *************************************************************************
// TOC Link entry helpers
// (Nov 30, 2026: the two table primitives the base itself needs - the
// first blank entry, for SET; and clear-a-peer, for FORGET and for the
// pairing ritual. The ritual's other two questions -
// WHAT_LinkPeerLinked and WHAT_LinkFillFromPeer - stayed in
// z_WHAT_FullLink.ino with the ritual.)
uint8_t WHAT_LinkFirstBlankEntry(void)
{
  for (uint8_t _i = 0; _i < WHAT_MAX_LINK_ENTRIES; _i++)
  {
    if (gblLink.entries[_i].source == 0xFFFF) return _i;
  }
  return 0xFF;
}

bool WHAT_LinkClearPeer(uint16_t _peer)
{
  // Blank every entry naming this peer (a peer can hold several -
  // one per output, plus any hand-set entries). Returns true if the
  // table changed; persists when it did.
  bool _changed = false;
  for (uint8_t _i = 0; _i < WHAT_MAX_LINK_ENTRIES; _i++)
  {
    if (gblLink.entries[_i].source == _peer)
    {
      gblLink.entries[_i].output = 0xFF;
      gblLink.entries[_i].source = 0xFFFF;
      gblLink.entries[_i].command = 0;
      gblLink.entries[_i].channel = 0;
      gblLink.entries[_i].flags = 0;
      gblLink.entries[_i].lastValue = 0xFF;
      _changed = true;
    }
  }
  if (_changed) _EEPROM_store_links();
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
void WHAT_LinkDispatch(void)
{
  if (gblLinkRxFlags.f_CMD_PWM01_04)
  {
    gblLinkRxFlags.f_CMD_PWM01_04 = false;
    if (gblLink.commandedDestination == mySourceAddress)
    {
      gblLinkRxFlags.f_LINK_LEGACY_PWM = true;  // Directed command: the app applies it directly.
    }
    else if (gblLink.commandedDestination == 0xFFFF)
    {
      bool _applied = false;
      for (uint8_t _i = 0; _i < WHAT_MAX_LINK_ENTRIES; _i++)
      {
        WHAT_LinkEntry *_e = &gblLink.entries[_i];
        if ((_e->source == 0xFFFF) || (_e->source != gblLink.commandedSource) || (_e->command != CMD_PWM01_04)) continue;
        if ((_e->channel < 1) || (_e->channel > NUM_OUTPUTS)) continue;
        uint8_t _v = gblLink.commandedPWM[_e->channel - 1];
        if (_v != _e->lastValue)
        {
          _e->lastValue = _v;
          if (_e->flags & LINK_ENTRY_FLAG_TOGGLE)
          {
            gblLinkIO.outputValue[_e->output] = (gblLinkIO.outputValue[_e->output] == 0) ? ((gblLink.lastAdoptedLevel[_e->output] <= 100) ? gblLink.lastAdoptedLevel[_e->output] : 100) : 0;
          }
          else
          {
            gblLinkIO.outputValue[_e->output] = _v;
            gblLink.lastAdoptedLevel[_e->output] = _v;
          }
          _applied = true;
        }
      }
      if (_applied) gblLinkRxFlags.f_LINK_OUTPUTS_APPLIED = true;
       #ifdef LINK_MONITOR
       if (_applied) Serial.println(F("Rx PWM Command"));   // Change-only (Nov 30, 2026, Gary): a broadcast that changed no output stays silent.
       #endif
      // A broadcast that matched nothing is simply not for this device.
    }
  }
  if (gblLinkRxFlags.f_CMD_DIG01_04)
  {
    gblLinkRxFlags.f_CMD_DIG01_04 = false;
    if (gblLink.commandedDestination == mySourceAddress)
    {
      gblLinkRxFlags.f_LINK_LEGACY_DIG = true;  // Directed command: the app applies it directly.
    }
    else if (gblLink.commandedDestination == 0xFFFF)
    {
      bool _applied = false;
      for (uint8_t _i = 0; _i < WHAT_MAX_LINK_ENTRIES; _i++)
      {
        WHAT_LinkEntry *_e = &gblLink.entries[_i];
        if ((_e->source == 0xFFFF) || (_e->source != gblLink.commandedSource) || (_e->command != CMD_DIG01_04)) continue;
        if ((_e->channel < 1) || (_e->channel > 8)) continue;
        if (!(gblLink.commandedDigMask & (1 << (_e->channel - 1)))) continue;  // This message does not command this channel - no change, no vote.
        uint8_t _v = (gblLink.commandedOutputs & (1 << (_e->channel - 1))) ? 100 : 0;
        if (_v != _e->lastValue)
        {
          _e->lastValue = _v;
          if (_e->flags & LINK_ENTRY_FLAG_TOGGLE)
          {
            gblLinkIO.outputValue[_e->output] = (gblLinkIO.outputValue[_e->output] == 0) ? ((gblLink.lastAdoptedLevel[_e->output] <= 100) ? gblLink.lastAdoptedLevel[_e->output] : 100) : 0;
          }
          else
          {
            gblLinkIO.outputValue[_e->output] = _v;
            gblLink.lastAdoptedLevel[_e->output] = _v;
          }
          _applied = true;
        }
      }
      if (_applied) gblLinkRxFlags.f_LINK_OUTPUTS_APPLIED = true;
       #ifdef LINK_MONITOR
       if (_applied) Serial.println(F("Rx Digital Command"));   // Change-only (Nov 30, 2026), as for PWM above.
       #endif
      // A broadcast that matched nothing is simply not for this device.
    }
  }
}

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
  mySecurity = 0xFFFF;
  // Reset all link entries (Nov 27, 2026 - was the peer address list).
  for(uint8_t _i=0;_i<WHAT_MAX_LINK_ENTRIES;_i++)
  {
    gblLink.entries[_i].output = 0xFF;
    gblLink.entries[_i].source = 0xFFFF;
    gblLink.entries[_i].command = 0;
    gblLink.entries[_i].channel = 0;
    gblLink.entries[_i].flags = 0;
    gblLink.entries[_i].value = 0;
    gblLink.entries[_i].lastValue = 0xFF;
  }
  // reset all child addresses:
  for(uint8_t _i=1;_i<15;_i++)
  { 
    gblNetwork.children[_i].ChildAddress = 0xFFFF;
    gblNetwork.children[_i].LatchKeyValue = 0xFFFFFFFF;
    gblNetwork.children[_i].RelationshipType = 0;
    gblNetwork.children[_i].Security = 0xFFFF;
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
// LAMP SCHEME (Dec 7, 2026, Gary): blue = joining, green = the network.
//   Preemie searching: blue flash every 2 s. Preemie sees a network:
//   blue flash every 500 ms. Evaluating (offered addresses, PANIDs, an
//   offer outstanding): blue toggle every 100 ms. Member waiting for a
//   press to allow a join: green/blue alternating - the preemie never
//   wears green, so the press target is unambiguous. Member healthy:
//   green flash every 2 s. Join complete: green solid 5 s, both sides.
//   Alerts stay outside the families: Silver white (parent lost),
//   Amber yellow (child lost), solid yellow replace-ready, yellow/red
//   replacement pairing. FullLink pairing patterns are Gary's, as-is.
void _Control_Net_Light(/*LightColor1*/ uint8_t LC1,/*Light Color 1 time*/ uint16_t _Time1,/*LightColor2 */ uint8_t LC2,/*Light Color 2 time*/ uint16_t _Time2 )
{
  // Consolidates all of the flash timers into one subroutine.
  //static double gbl_t_flash = millis();
  static uint8_t _st_last_LC1 = WHAT_LIGHT_OFF;
  static uint8_t _st_last_LC2 = WHAT_LIGHT_OFF;
  
  if((_st_last_LC1 != LC1) | (_st_last_LC2 != LC2))
  {
    gbl_t_flash = millis();    // If either color command changes, reset the timer.
    _st_last_LC1 = LC1;
    _st_last_LC2 = LC2;
  }

  if( gbl_t_flash <= millis() )
  {
    if(gblMailbox.networkStateColor != LC1 ){
    gblMailbox.networkStateColor = LC1;
    gbl_t_flash = millis() + _Time1;
    }
    else
    {
      gblMailbox.networkStateColor = LC2;
      gbl_t_flash = millis() + _Time2;
    }
  }
}

// ******************** Rx Messages
// non-reusable message.  different functions when a preemie.
// TOC Individual Recieve messages
void Rx_REQUEST_JOIN_NETWORK_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
   gblRxFlags.f_REQUEST_JOIN_NETWORK_03 = true;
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
   if ((mySourceAddress < 0xFFFF) || (gblMailbox.networkState == WHAT_PREEMIE_NETWORK_SEARCH))
   {
     gblJoining.heardTempID = ((_WHAT_Rx_Packet.payload[_index + 3] * 0x100) + _WHAT_Rx_Packet.payload[_index + 4]);
   }
   // PROPOSED (Nov 25, 2026): a member also latches the search's replacement
   // flag (the trailing flags byte, present when the block length is 6 or
   // more; older searches have no such byte and read as ordinary). Only the
   // member holding a lost record acts on it, and only with its own button.
   if (mySourceAddress < 0xFFFF)
   {
     gblJoining.heardSearchAt = millis();   // ALERT SYNC (Dec 7, 2026, Gary): stamp the search's arrival - the sync guard's proof that a preemie is really here.
     gblJoining.heardReplaceIntent = ((_WHAT_Rx_Packet.payload[_index] >= 6) && (_WHAT_Rx_Packet.payload[_index + 5] != 0));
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
        #ifdef JOIN_MONITOR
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
    #ifdef JOIN_MONITOR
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
    #ifdef JOIN_MONITOR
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
// latchkey we share. Only my parent may challenge me, and only while I am
// a member. The proof is WHAT_Mix32(my latchkey, the nonce, PANID | my
// address) - the same construction as the join completion - so the key
// itself never crosses the air.
// SILVER (Dec 3, 2026): the mirror direction is built - one of my CHILDREN
// may also challenge me (child-challenges-parent: a child whose parent was
// lost demands proof when my address is heard again). I answer from that
// child's slot latchkey, the key we share. Nobody else may challenge me.
void Rx_REQUEST_PROOF_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_WHAT_Rx_Packet.destination != mySourceAddress) return;   // Directed only.
  // RATE LIMIT (Dec 8, 2026, Gary's call): at most one answer per challenger per WHAT_PROOF_RATE_LIMIT_MS. Answers are idempotent and an unsatisfied challenger retries on its own brake, so a skipped answer costs nothing - and a challenge flood can no longer become an answer flood.
  if ((_WHAT_Rx_Packet.sourceaddress == gblNetwork.proofLastAnswerFor) && ((uint32_t)(millis() - gblNetwork.proofLastAnswerAt) < (uint32_t)WHAT_PROOF_RATE_LIMIT_MS)) return;
  if (gblMailbox.networkState != WHAT_NET_ALIVE) return;            // Only a member answers.
  uint32_t _nonce = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 3);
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
  gblNetwork.proofLastAnswerFor = _WHAT_Rx_Packet.sourceaddress;   // RATE LIMIT (Dec 8, 2026): stamp the answer for the floor at this handler's entry.
  gblNetwork.proofLastAnswerAt = millis();
  if (_fromParent)
  { // Only answers to my parent are recorded: proofLastNonce validates my parent's rejections, and a child's challenge must not overwrite the attempt my parent may still be judging.
    gblNetwork.proofLastNonce = _nonce;
    gblNetwork.proofAnsweredAt = millis();
  }
  #ifdef PROOF_MONITOR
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
void Rx_REPLY_PROOF_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  if (_WHAT_Rx_Packet.destination != mySourceAddress) return;   // Directed only.
  #ifdef PROOF_MONITOR
  { // DIAGNOSTIC (Dec 8, 2026): prove this handler runs, and show the nonce the answer carries next to the outstanding attempt it should bind to. The Dec 8 bench showed answers arriving with NO verdict print at all - every verdict path prints, so the exit must be a silent one; this print sits before all of them.
    uint32_t _dbgNonce = WHAT_PayloadGet32(_WHAT_Rx_Packet.payload, _index + 3);
    Serial.print(F("proof answer nonce ")); Serial.print(_dbgNonce, HEX);
    for (uint8_t _di = 1; _di < ChildMaxIndex; _di++)
    {
      if (gblNetwork.children[_di].ChildAddress == _WHAT_Rx_Packet.sourceaddress)
      {
        Serial.print(F(" slot ")); Serial.print(_di);
        Serial.print(F(" unproven ")); Serial.print(gblNetwork.childUnproven[_di] ? 1 : 0);
        Serial.print(F(" outstanding ")); Serial.print(gblNetwork.childProofNonce[_di], HEX);
      }
    }
    Serial.println();
  }
  #endif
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
    #ifdef PROOF_MONITOR
    if (_parentNonce != 0 && _parentNonce != gblNetwork.parentProofNonce) { Serial.print(F("proof outstanding ")); Serial.println(gblNetwork.parentProofNonce, HEX); }   // DIAGNOSTIC (Dec 8, 2026): the other half of the comparison the entry print starts - 0 means the attempt state is being wiped; a different live value means the answer lags the attempt.
    #endif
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
    gblNetwork.parentProofSentAt = millis();   // BRAKE (Dec 7, 2026): a settled attempt waits out the retry interval like an unanswered one.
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
      #ifdef PROOF_MONITOR
      WHAT_MonHex(F("proof accepted "), _WHAT_Rx_Packet.sourceaddress);
      #endif
      return;
    }
  }
  if (!_attemptSeen) return;   // Stale or foreign attempt - not ours to judge.
  // GHOST SETTLE (Dec 7, 2026): the answer IS bound to a live challenge (its
  // nonce is outstanding) but verified against no challenged slot. Try it
  // against EVERY record held for the address before rejecting: a stale
  // duplicate record - a ghost from an earlier membership, holding a latchkey
  // the child no longer has - challenges forever and can never be answered.
  // If the answer verifies against any record for the address, the child
  // holds a key this device itself issued for that address: the child is
  // genuine, and the challenged records that hold a different key are the
  // stale ones - they are blanked here rather than left to challenge again.
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress != _WHAT_Rx_Packet.sourceaddress) continue;
    if (_proof == WHAT_Mix32(gblNetwork.children[_i].LatchKeyValue, _nonce, (((uint32_t)gblNetwork.panID) << 16) | _WHAT_Rx_Packet.sourceaddress))
    { // Verified against this record: the child is back.
      uint32_t _provenKey = gblNetwork.children[_i].LatchKeyValue;
      for (uint8_t _j = 1; _j < ChildMaxIndex; _j++)
      {
        if (gblNetwork.children[_j].ChildAddress != _WHAT_Rx_Packet.sourceaddress) continue;
        if (gblNetwork.children[_j].LatchKeyValue == _provenKey) { gblNetwork.childUnproven[_j] = false; gblNetwork.childProofNonce[_j] = 0; }
        else if (gblNetwork.childUnproven[_j]) { gblNetwork.children[_j].ChildAddress = 0xFFFF; gblNetwork.children[_j].LatchKeyValue = 0xFFFFFFFF; gblNetwork.childUnproven[_j] = false; gblNetwork.childWasLost[_j] = false; gblNetwork.childProofNonce[_j] = 0; }
      }
      WHAT_StoreEEPROM();   // A ghost may have been blanked - persist the table.
      #ifdef PROOF_MONITOR
      WHAT_MonHex(F("proof accepted (ghost settled) "), _WHAT_Rx_Packet.sourceaddress);
      #endif
      return;
    }
  }
  // The attempt was outstanding but verified against no slot carrying the
  // address: reject THIS attempt (nonce + the exact proof that failed) and
  // clear the attempted nonces, so the next retry cycle re-challenges fresh.
  for (uint8_t _i = 1; _i < ChildMaxIndex; _i++)
  {
    if (gblNetwork.children[_i].ChildAddress == _WHAT_Rx_Packet.sourceaddress && gblNetwork.childProofNonce[_i] == _nonce) { gblNetwork.childProofNonce[_i] = 0; gblNetwork.childProofSentAt[_i] = millis(); }   // BRAKE (Dec 7, 2026): stamp the settle time, so the re-challenge waits WHAT_PROOF_RETRY_MS instead of firing on the next housekeeping pass.
  }
  WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
  uint8_t _pIndex = WHAT_TxStart(_WHAT_Tx_Packet, false, _WHAT_Rx_Packet.sourceaddress, mySourceAddress, REJECT_PROOF_03, 12);
  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, _nonce); _pIndex += 4;
  WHAT_PayloadPut32(_WHAT_Tx_Packet.payload, _pIndex, _proof); _pIndex += 4;
  WHAT_TransmitPacket(_WHAT_Tx_Packet);
  #ifdef PROOF_MONITOR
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
  #ifdef PROOF_MONITOR
  WHAT_MonDec(F("proof rejected "), gblNetwork.proofRejectCount);
  #endif
  if (gblNetwork.proofRejectCount >= WHAT_PROOF_MAX_REJECTS)
  {
    #ifdef PROOF_MONITOR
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
// PADDED HEX (Gary, Dec 3, 2026): the hex helpers pad to 4 digits.
// Everything they print is a 16-bit hex quantity - addresses, PANs,
// MIDs, flags - and WHAT addresses are 4-digit by nature; the bench
// read "parent lost 0" for the founder, a form the eye slides past.
// The tester app already padded its own prints; the base now matches.
static void WHAT_MonPad16(uint16_t _value)
{
  for (int8_t _shift = 12; _shift >= 0; _shift -= 4) { Serial.print((_value >> _shift) & 0xF, HEX); }
}
void WHAT_MonHex(const __FlashStringHelper* _label, uint16_t _value)
{
  Serial.print(_label); WHAT_MonPad16(_value); Serial.println();
}
void WHAT_MonHexC(const __FlashStringHelper* _label, uint16_t _value)
{
  Serial.print(_label); WHAT_MonPad16(_value);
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
  if (_s < 35) { Serial.println((const __FlashStringHelper*) pgm_read_word(&WHAT_STATE_NAMES[_s])); }
  else { Serial.println(); }
}


// TOC Adult operations
// TOC Evaluate WHAT network state
void WHAT_StateCheck(void)
{
  #define _RQST_WAIT_TIME 60000 //Wait 30 seconds to allow user to push network button.
  #define _RQST_ACK_DELAY 5000  // wait 5 second after requesting an ACK before using the PANID

  #define _WHAT_NEW_CHILD_TIME_DELAY 60000 // Only stay in new child mode for 30 seconds if not accepted earlier.
  #define WHAT_JOIN_COOLDOWN_MS 30000 // JOIN COOLDOWN (Nov 27, 2026, Gary): after a join engagement ends with no join, a member ignores preemie searches for this long (~15 searches at the ~2 s cadence; unkeyed - a preemie's temp ID rotates every search cycle) so the lamps rest between failed attempts. A heard allow (a press on another member) clears it instantly; a local press does not - it cannot be sampled at the gate, and that clause was removed the same day (Gary's call).

  bool default_case = true;    // Each routine will mark this as false so if NONE are executed, default will be true.
  static uint8_t _st_AbandonTries = 0;  // PROPOSED (Nov 25, 2026): how many times the leaver has sent its ABANDON_CHILD_05 in the reset ritual's confirmation wait.
 //Serial.println("memberloop");
  //static double gbl_t_flash = millis();
  //static WHAT_State _last_WHAT_network_State = WHAT_STARTUP;

  //TOC Evaluate WHAT network state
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
          gblScratch.timer2 = millis()+ 10000; // NETWORK button must be released and re-pressed before this time expires.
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
      { // Button held for at least the minimum hold time - replacement intent declared.
        gblJoining.replaceIntent = true;
        #ifdef CHILD_MONITOR
          Serial.println(F("button held - replace intent"));
        #endif
        gblMailbox.networkState = WHAT_PRE_PREEMIE_NETWORK_SEARCH;
      }
    // TOC Handle Light color based on network status
    // Steady YELLOW while the hold is being read. (LAMP COLORS, Dec 3, 2026, Gary: everything to do with replacing a child is yellow - solid yellow while a replacement searches, YELLOW/RED flash once it is pairing; ordinary joining keeps its green/blue; white belongs to Silver.)
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_YELLOW,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_YELLOW,/*Light Color 2 time*/ 50 );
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
      { // ensure max timer has not been exceeded while the button is being held.
       if(gblScratch.timer2 <= millis() )
        { // Button was never released.
          // The network button is not functioning properly.
          #ifdef CHILD_MONITOR
            Serial.println(F("button never released"));
            #endif
           gblMailbox.networkState = WHAT_PRE_NETWORK_ERROR;  //
        }
      }
      else
      { // the button was release before the timer expired.  Now it must be pressed again to restore the preemie.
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
    // Same fast green flash as the activation wait.
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 50 );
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
            gblJoining.tempID = (uint16_t)WHAT_Random32();  // STEP 1 (Nov 24, 2026): a fresh temp ID for this join attempt - it rides in every search broadcast and must be echoed by the allow, the offers, and the accept.
            gbl_t_flash = millis();
            gblMailbox.networkState = WHAT_PREEMIE_NETWORK_SEARCH;  // request joining any network that might be availble.

          #ifdef JOIN_MONITOR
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
              #ifdef JOIN_MONITOR
              WHAT_MonDec(F("searching "), millis());
              #endif
 
               // TOC Handle Light color based on network status
            // Preemie state Looking for available network.  One search is
            // transmitted per 2 s cycle; the lamp is driven below this block.
            // PROPOSED (Nov 25, 2026): a replacement-intent preemie shows steady
            // YELLOW instead of the toggle - "I am available to replace a
            // missing unit" - so the operator can tell the two searches apart
            // from across the room.
              if (gblJoining.replaceIntent)
              {
                gblMailbox.networkStateColor = WHAT_LIGHT_YELLOW;
              }
              gbl_t_flash = millis() + 2000;
           } // End If Flash timer expired

          // LAMP SCHEME (Dec 7, 2026, Gary): a searching preemie flashes
          // BLUE every 2 s - brief blue, long dark. Driven from the clock
          // each pass; gbl_t_flash belongs to the search transmissions,
          // and a replacement search holds its steady YELLOW from above.
          if (!gblJoining.replaceIntent)
          {
            gblMailbox.networkStateColor = ((millis() % 2000) < 200) ? WHAT_LIGHT_BLUE : WHAT_LIGHT_OFF;
          }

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
              if (gblJoining.heardTempID == gblJoining.tempID)
              {
                gblJoining.tempID = (uint16_t)WHAT_Random32();  // Re-roll my temp ID.
                _ThisDeviceFounds = false;
                #ifdef JOIN_MONITOR
                  Serial.println(F("temp ID match - re-rolled"));
                #endif
              }
              else if (gblJoining.heardTempID < gblJoining.tempID)
              {
                _ThisDeviceFounds = false;  // The other preemie holds the lower temp ID - it founds.
                #ifdef JOIN_MONITOR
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
                #ifdef JOIN_MONITOR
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
                  #ifdef JOIN_MONITOR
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
        #ifdef JOIN_MONITOR
        WHAT_MonDec(F("new PANID "), millis());
        #endif
        }
        if (gblScratch.timer1 <= millis())
        {
          //Use the current PANID and leave PREEMIE mode.
          //Serial.print(gblScratch.timer1); Serial.print(" <- Timer     millis-> "); Serial.println(millis());
          #ifdef JOIN_MONITOR
          WHAT_MonHex(F("network created PAN "), gblNetwork.panID);
          #endif
          //WHAT_Default_EEPROM_Values();
          mySourceAddress = 0;  // When forming a new network, start with the address 0x0000
          gblNetwork.parentAddress = 0;  // This is the only device that is its own parent.
          myLatchKeyNumber = WHAT_Random32();  // STEP 1 (Nov 24, 2026): was (uint16_t)millis() - a 16-bit value anyone could guess from uptime. This device will make its own latchkey number (which really can not be used, because no one will know it.
          //myChildIndex = 0;             // When forming a new network, this device will start with no children.
          mySecurity = myLatchKeyNumber; // use this device's latchkey number as the base security number.
          WHAT_set_SourceAddress(mySourceAddress);
          gblJoining.replaceIntent = false;  // PROPOSED (Nov 25, 2026): a founder is nobody's replacement - the intent ends here.

          //Serial.print("Pre-Store PANID:0x"); Serial.println(gblNetwork.panID);
          WHAT_StoreEEPROM();
          #ifdef JOIN_MONITOR
          Serial.println(F("EEPROM stored"));
          #endif

          //gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Control will transition to the program loop from here.
          gblScratch.timer1 = millis()+ 5000; // LAMP SCHEME (Dec 7, 2026, Gary): hold the solid green a full 5 s - the network stands.
          gblMailbox.networkState = WHAT_NETWORK_CREATED; //This device created a network.
        }

        // TOC Handle Light color based on network status
        // This node is creating a network and becoming node 0000.
        // Fast blue toggle is the indication - evaluating PANIDs
        // (Gary's lamp scheme, Dec 7, 2026: fast blue = evaluating).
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
              #ifdef JOIN_MONITOR
              Serial.println(F("preemie sees network"));
              #endif
              // This is the initial run through for this state.
              // Keep an eye out for offered child slots.
              gblJoining.panID = 0xFFFF; // These are collected in  Rx_PROPOSE_CHILD_NUMBER_07 to
              gblJoining.sourceAddress = 0xFFFF; // identify the lowest offered address seen.
              //gblJoining.latchkey = 0xFFFFFFFF; // SIZE (Dec 3, 2026): the field is commented out in z_WHAT.h (dead since STEP 1) - see the note there.
              gblJoining.replaceOfferReceived = false; // PROPOSED (Nov 25, 2026): a fresh collection round - no replacement offer taken yet.
              gblRegistry.message[gblRegistry.reusableSlot].MessageID = NETWORK_ALLOW_PREEMIE_04;  // these are prospective parents offering free addresses.
              gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_NETWORK_ALLOW_PREEMIE_04; // Message callback set here to collect the responses
             gblMailbox.networkStateColor = gblJoining.replaceIntent ? WHAT_LIGHT_YELLOW : WHAT_LIGHT_OFF;  // PROPOSED FIX (Nov 26, 2026): keep the replacement YELLOW unbroken through this entry pass too.
             #ifdef JOIN_MONITOR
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
              #ifdef JOIN_MONITOR
              WHAT_MonDec(F("button not pressed "), millis());
              #endif
            }
            if(gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04)
            {// This preemie has been accepted to a network.
              // Get a parent address from the new network.
              //Serial.println(F("Preemie gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04"));
              gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = false; // clear the message flag when it is used.
              #ifdef JOIN_MONITOR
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
            // PRIVATE REPLACEMENT (Dec 3, 2026): no allow is broadcast on
            // the replacement path, so a taken replacement offer steps
            // this preemie into the collect state by itself - the offer
            // was its allow (the PAN was adopted in
            // Rx_PROPOSE_CHILD_NUMBER_05).
            if (gblJoining.replaceIntent && gblJoining.replaceOfferReceived && (gblJoining.panID < 0xFFFF))
            {
              gblMailbox.networkState = WHAT_PRE_NETWORK_ALLOW_PREEMIE_04; // A replacement offer was taken.
            }

                // If an abort message is recieved, return to the beginning.
                if(gblRxFlags.f_NETWORK_JOIN_ABORT_03) 
                {
                  gblRxFlags.f_NETWORK_JOIN_ABORT_03 = false; // clear the message flag when it is used.
                  //gblMailbox.networkState = WHAT_PRE_REQUEST_JOIN_NETWORK_03; // If nothing offered a child slot, return to being a preemie.
                  gblMailbox.networkState = WHAT_PRE_NETWORK_ERROR; //Give the lamp color/text that indicates that the connection was aborted. (FIX, Nov 27, 2026: moved out of the #ifdef CHILD_MONITOR below - a state change must not depend on a monitor switch; same defect species as the FullLink REJECT fix. The print stays gated.)
                #ifdef JOIN_MONITOR
                  //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
                  Serial.println(F("join abort flag"));
                #endif
                }
                // TOC Handle Light color based on network status
                // This node is a preemie that sees an existing network,
                // waiting to be allowed in. LAMP SCHEME (Dec 7, 2026,
                // Gary): blue flash every 500 ms.
                // PROPOSED FIX (Nov 26, 2026): a replacement-intent preemie
                // spends this whole wait here, not in the search state - the
                // green/blue alternation repainted the lamp every pass and
                // the steady YELLOW set in the search state never survived
                // long enough to be seen (bench, Nov 26, 2026). Hold YELLOW
                // through the wait as well; the join states take the lamp
                // back over once an offer is actually accepted.

       if (gblJoining.replaceIntent)
       {
         // REPLACEMENT PAIRING (Nov 26, 2026, Gary): once a network is in
         // earshot, a replacement-intent preemie alternates YELLOW/RED - the
         // same pairing pattern the lost child's parent shows - instead of
         // the steady WHITE of its blind search.
         _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_YELLOW,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
       }
       else
       {
         _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_BLUE,/*Light Color 1 time*/ 150,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 350 );
       }

      }// break;
        
      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      // ++++++++++++  Preemie is waiting for a proposed ID    ++++++++++++
       if(gblMailbox.networkState == WHAT_PRE_NETWORK_ALLOW_PREEMIE_04 )//       case WHAT_PRE_NETWORK_ALLOW_PREEMIE_04:
       {
          default_case = false;  // Used to verify that one of the cases executed.
          gblScratch.timer1 = millis() + 5000;   // Wait this amount of time before accepting the lowest offered source address.
          gblMailbox.networkState = WHAT_NETWORK_JOINING;
          #ifdef JOIN_MONITOR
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
               #ifdef JOIN_MONITOR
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
                  #ifdef JOIN_MONITOR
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
              #ifdef JOIN_MONITOR
                //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
                WHAT_MonDec(F("no child offered "), millis());
              #endif
                }
              }
              //else {Serial.println(gblScratch.timer1 - millis());}
         if (gblJoining.replaceIntent)  // REPLACEMENT PAIRING (Nov 26, 2026, Gary): keep the YELLOW/RED pairing pattern through the join itself.
         {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_YELLOW,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
         }
         else
         {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_BLUE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 100 );
         }
  
      }// break;

      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      if(gblMailbox.networkState == WHAT_PRE_CONFIRM_NEW_CHILD )//       case WHAT_PRE_CONFIRM_NEW_CHILD:
      {
           default_case = false;  // Used to verify that one of the cases executed.
          // BIRTH ANNOUNCEMENT (Nov 30, 2026): NETWORK_JOIN_COMPLETE_03 is registered permanently (see WHAT_begin), so no reusable-slot arming is needed here - the permanent callback validates the proof and sets the same flag this state waits on.
          gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
           gblRxFlags.f_NETWORK_JOIN_COMPLETE_03 = false;    // Clear the message flag so only new messages will be used.
        gblScratch.timer1 = millis() + 1000;  // FIX (Nov 24, 2026): was '<=' (a comparison, result discarded) - the confirm window never got set, so 'Join timed out' fired almost immediately.
        gblMailbox.networkState = WHAT_CONFIRM_NEW_CHILD;  //blip of red indication network was not joined.

      }//   break;
      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  
      if(gblMailbox.networkState == WHAT_CONFIRM_NEW_CHILD )//      case WHAT_CONFIRM_NEW_CHILD:
      {
           default_case = false;  // Used to verify that one of the cases executed.
          if (gblScratch.timer1 <= millis()) //Wait a short time after permitted to join to get more proposed addresses.
          {
            gblMailbox.networkState = WHAT_PRE_NETWORK_ABORT;  //blip of red indication network was not joined.
            #ifdef JOIN_MONITOR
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
            #ifdef JOIN_MONITOR
            //Serial.print(F("Offered PANID:0x")); Serial.println(gblJoining.panID);
            WHAT_MonDec(F("join abort "), millis());
           #endif
          }
          if(gblRxFlags.f_NETWORK_JOIN_COMPLETE_03)
          {
            gblScratch.timer1 = millis() + 5000;     // LAMP SCHEME (Dec 7, 2026, Gary): hold the solid green 5 s - the join is complete.
            #ifdef JOIN_MONITOR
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
            gblJoining.replaceIntent = false;        // PROPOSED (Nov 25, 2026): the intent ends at the join - this device is a member now (an ordinary member, or the replacement for a lost child; either way the offer it took has been honored).
            gblJoining.replaceOfferReceived = false; // PROPOSED (Nov 25, 2026): likewise, the taken-offer marker has done its work.
            // PROPOSED trial (Nov 25, 2026): Gary asked for the assigned address
            // to be printed once the assignment is complete (here, post-commit).
            #ifdef JOIN_MONITOR
            WHAT_MonHexC(F("assigned "), mySourceAddress); WHAT_MonHexC(F(" parent "), gblNetwork.parentAddress); WHAT_MonHex(F(" PAN "), gblNetwork.panID);
            #endif
          // gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
          _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 50 );
          gblMailbox.networkState = WHAT_NEW_CHILD_CONFIRMED;  //blip of red indication network was not joined.
           
          }
      }//    break;
      // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++  

      if(gblMailbox.networkState == WHAT_NEW_CHILD_CONFIRMED )//      case WHAT_NEW_CHILD_CONFIRMED:
      {
           default_case = false;  // Used to verify that one of the cases executed.
         if (gblScratch.timer1 <= millis()) //Wait a short time after permitted to join to get more proposed addresses.
          {
           //gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_OFF,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 50 );
    
            gblMailbox.networkState = WHAT_STARTUP;  //blip of red indication network was not joined.
            //#ifdef JOIN_MONITOR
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
              #ifdef __WHAT_FULLLINK_h
                gblFullLinkRxFlags.f_REQUEST_FULL_LINK_03 = false; // Mark the reception flag as used so it is not duplicated.
              #endif
              gblMailbox.networkState = WHAT_NET_ALIVE;
 
              #ifdef JOIN_MONITOR
               WHAT_MonState();   // SIZE (Nov 29, 2026): state name from the shared table (was a per-site string).
               #endif
               #ifdef JOIN_MONITOR
               WHAT_MonDec(F("color "), gblMailbox.networkStateColor);
              #endif
      }//  break;
/**********************************************************************************/

       if(gblMailbox.networkState == WHAT_NET_ALIVE )//      case WHAT_NET_ALIVE:
       {
           default_case = false;  // Used to verify that one of the cases executed.
          // If no network activity is currently underway, monitor network button interactions.
            //#define Network_held gblScratch.timer2  //This will not be active while other CASEs are active.
            // TOC Alert sync
            // ALERT SYNC (Dec 7, 2026, Gary): when ANY member goes
            // blue/green it alerts, and every member enters blue/green
            // together - a press on any of them allows the join. The
            // alert alone is not proof: it only engages this member
            // while its own last heard search is fresh (a real preemie
            // searches every ~2 s), so once the preemie is gone the
            // alerts drain and cannot re-engage each other. The sync
            // also clears the join cooldown - a peer standing engaged
            // is proof the episode is live.
            if (gblRxFlags.f_NETWORK_ALERT_PREEMIE_03)
            {
                gblRxFlags.f_NETWORK_ALERT_PREEMIE_03 = false; // Mark the reception flag as used so it is not duplicated.
                if ((millis() - gblJoining.heardSearchAt) < 5000)
                {
                gblJoining.joinCooldownUntil = 0; // Engaging: the cooldown is over.
                gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ;
                #ifdef JOIN_MONITOR
                WHAT_MonState();
                #endif
                }
            }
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
                // engagement). The window is NOT keyed to the preemie's
                // temp ID either: a preemie draws a fresh temp ID on every
                // return to searching, so a keyed cooldown can never match
                // the next cycle (v1 was keyed; the Nov 27, 2026 bench
                // showed instant re-engagement). Any preemie searching
                // during the window waits it out.
                if ((gblJoining.joinCooldownUntil > millis()) && !gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04)
                {
                  #ifdef JOIN_MONITOR
                  Serial.println(F("join cooldown - ignoring"));
                  #endif
                }
                else
                {
                gblJoining.joinCooldownUntil = 0; // Engaging: the cooldown is over.
                gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ;
                #ifdef JOIN_MONITOR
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
       #ifdef __WHAT_FULLLINK_h
            if (gblMailbox.networkButton == HIGH)   // Holding the network button will attempt to "link" this device with another device
            {
                gblMailbox.networkState = WHAT_LINKING; // A holding routine for a linking sequence. Dont do anything else while linking.
                  // This is aslo the ONLY way to get into Linking: Must have a source address<0xFFFF, and must be in "Alive" and the Network button pressed.
            }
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
           else if (gblMailbox.childLost && gblJoining.heardReplaceIntent)     // REPLACEMENT PAIRING (Nov 26, 2026, Gary): this parent has a lost child AND a replacement is out there trying to connect - alternate YELLOW/RED, the pairing pattern, which outranks the plain lost-child blink below.
           {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_YELLOW,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
           }
           else if (gblMailbox.childLost)     // PROPOSED (Nov 25, 2026): a lost child outranks the alive blink - blink YELLOW (the Amber alert, Gary Nov 28, 2026; RED until Nov 29, 2026) on the parent that lost one, until the child returns and proves itself or a replacement takes its place. Indication only: no button act follows from it.
           {
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_YELLOW,/*Light Color 1 time*/ 500,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 500 );
           }
           else if(f_gbl_t_NetworkAlive )     // Other nodes seen within the alive timeout - blink GREEN
           {
            // While in the alive state, blink the light every few seconds.
           _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 1900 );  // LAMP SCHEME (Dec 7, 2026, Gary): green flash every 2 s - member, all well.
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
          WHAT_TransmitPacket(_WHAT_Tx_Packet);
        gblScratch.timer1 = millis() + _WHAT_NEW_CHILD_TIME_DELAY; // allow 30 seconds for a network button to be pressed.
       gblMailbox.networkState = WHAT_NEW_CHILD_REQ;  // In alll cases change to the new state.
        #ifdef JOIN_MONITOR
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

        if (gblJoining.heardReplaceIntent && (WHAT_IndicatedLostChild() != 0xFF))  // REPLACEMENT PAIRING (Nov 26, 2026, Gary): a replacement is trying to connect to THIS parent's lost child - YELLOW/RED instead of the ordinary blue/green join indication.
        {
        _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_YELLOW,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
        }
        else
        {
        _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 500,/*LightColor2 */ WHAT_LIGHT_BLUE,/*Light Color 2 time*/ 500 );  // LAMP SCHEME (Dec 7, 2026, Gary): green/blue alternating - press THIS unit to allow the join. The preemie never wears green, so there is no wrong unit to press.
        }
        //Serial.print(F("gblMailbox.networkState: WHAT_NEW_CHILD_REQ ")); Serial.println(gblMailbox.networkState);
        //gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
         // PRIVATE REPLACEMENT (Gary's ruling, Dec 3, 2026): when this press
         // is arming a replacement (declared intent heard + a lost child of
         // MINE to give), no allow is broadcast. The allow is an open
         // invitation - every member who hears it offers a child - and a
         // replacement has exactly two parties. The parent's button is the
         // consent, the commit gate enforces it, and the replacement
         // proposal itself carries the PAN and the temp-ID echo the
         // preemie used to get from the allow. The ordinary path is
         // unchanged: its button press still broadcasts.
         if ((gblMailbox.networkButton == HIGH) && !(gblJoining.heardReplaceIntent && (WHAT_IndicatedLostChild() != 0xFF))) // Button is active high.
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
          WHAT_TransmitPacket(_WHAT_Tx_Packet);

            #ifdef JOIN_MONITOR
            WHAT_MonDec(F("button "), gblMailbox.networkButton);
            #endif
         }
        
         // PROPOSED (Nov 25, 2026): the replacement path is checked first. A
         // preemie that declared replacement intent may take over THIS
         // device's indicated lost child's record - but only when THIS
         // device's own network button is the one pressed (a received allow
         // from another member can never give away my lost slot). PRIVATE
         // (Dec 3, 2026): this press broadcast no allow - see the gate
         // above; on this path the proposal is the preemie's allow.
         if (gblJoining.heardReplaceIntent && (gblMailbox.networkButton == HIGH) && (WHAT_IndicatedLostChild() != 0xFF))
         {
             gblJoining.replaceOffer = true;
             gblJoining.replaceSlot = WHAT_IndicatedLostChild();
             #ifdef JOIN_MONITOR
               WHAT_MonHex(F("replacement offered "), gblNetwork.children[gblJoining.replaceSlot].ChildAddress);
             #endif
             gblMailbox.networkState = WHAT_PRE_NEW_CHILD_OFFER; //
         }
         else if ((gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04) |  (gblMailbox.networkButton == HIGH))
         {
           // if THIS device or another device allowed a child to join, change to that state.
           gblJoining.replaceOffer = false;  // PROPOSED (Nov 25, 2026): an ordinary offer attempt - make sure no stale replacement arming survives into it.
           uint8_t _WHAT_Child_Used = isChildAvailable(); // Check and see if a Child location if available. (local since Nov 2026 - was a global)
             if(_WHAT_Child_Used < 0xFF)
             {
             gblMailbox.networkState = WHAT_PRE_NEW_CHILD_OFFER; // 
             }
             else
             {
              #ifdef JOIN_MONITOR
              Serial.println(F("no child to offer"));
              #endif
              gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ; // 
             }
         }
         if(gblRxFlags.f_REQUEST_JOIN_NETWORK_03)
         {
           #ifdef JOIN_MONITOR
           Serial.println(F("still requesting - reTx allow"));
           #endif
          gblMailbox.networkState = WHAT_PRE_NEW_CHILD_REQ;
         }
    // TOC    Network identified, waiting to be allowed
         if (gblScratch.timer1 <= millis()) //Timer set when a child request is seen.  there is 30seconds to connect.
         { // If the timer expires while in this state, return to normal operations.
           #ifdef JOIN_MONITOR
           Serial.println(F("allow expired"));
           #endif
           gblJoining.joinCooldownUntil = millis() + WHAT_JOIN_COOLDOWN_MS;   // JOIN COOLDOWN (Nov 27, 2026): this engagement ended with no join - arm the quiet window.
           gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Reset to the "normal" state when the timer expires.
         }
      }//break;

// ************************************************************************
      if(gblMailbox.networkState == WHAT_PRE_NEW_CHILD_OFFER )//    case WHAT_PRE_NEW_CHILD_OFFER:
      {
            default_case = false;  // Used to verify that one of the cases executed.
         // If this device is already a member of the network,
          //and this or some other device has indicated that it sees the new child, offer an address for the new child.
          gblRegistry.message[gblRegistry.reusableSlot].MessageID = ACCEPT_PARENT_06;   // This message comes once the network button is pressed.
          gblRegistry.message[gblRegistry.reusableSlot].callback = &Rx_ACCEPT_PARENT_06; // Message callback set here to collect the responses
          gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
 
          gblRxFlags.f_ACCEPT_PARENT_06 = false;   // Clear the message reception flag.
          #ifdef JOIN_MONITOR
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
        #ifdef JOIN_MONITOR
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
            #ifdef JOIN_MONITOR
              Serial.print(F("Trunk address already claimed: 0x")); Serial.println(gblJoining.claimCandidate,HEX);
            #endif
            gblMailbox.networkState = WHAT_PRE_NET_ALIVE;
          }
          else
          { // THE GUARD: a claimed fill address is SKIPPED, not fatal - mask
            // its slot and let the proposer hunt the next candidate (which
            // gets its own claim check). If none is left, the proposer sets
            // claimExhausted and the check above stands this state down.
            #ifdef JOIN_MONITOR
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
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_YELLOW,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_RED,/*Light Color 2 time*/ 100 );
      }
      else
      {
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_BLUE,/*Light Color 1 time*/ 100,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 100 );  // LAMP SCHEME (Dec 7, 2026, Gary): blue toggle 100 ms - the offer is out, the address is being decided (same pattern as the preemie evaluating it).
      }

      if (gblScratch.timer1 <= millis()) //Timer set when a network button was pressed.  there is 30seconds to connect.
        {
            #ifdef JOIN_MONITOR
            Serial.println(F("new child timeout"));
            #endif
            gblJoining.replaceOffer = false;        // PROPOSED (Nov 25, 2026): the attempt is over - disarm any replacement offer and forget the heard intent.
            gblJoining.heardReplaceIntent = false;  // PROPOSED (Nov 25, 2026): the next attempt latches its own.
            gblJoining.joinCooldownUntil = millis() + WHAT_JOIN_COOLDOWN_MS;   // JOIN COOLDOWN (Nov 27, 2026): the offer was not taken - arm the quiet window.
            gblMailbox.networkState = WHAT_PRE_NET_ALIVE; // Reset to the "normal" state when the timer expires.
        }
        if(gblRxFlags.f_ACCEPT_PARENT_06)
        {
          gblRxFlags.f_ACCEPT_PARENT_06 = false;    // clear the message flag when it is used.
          // whether the device accepted THIS device as a parent or not, indicate that this state is completed.
          #ifdef JOIN_MONITOR
          Serial.println(F("new child accepted"));
          #endif
            //Serial.println(F("Child accepted."));
            //Serial.println(F("PANID\tMyChild\tmyLatchkey\tmyRelationship"));
            //Serial.print(gblNetwork.panID);Serial.print(gblNetwork.children[_myChild_available_Index].ChildAddress);Serial.print(gblNetwork.children[_myChild_available_Index].LatchKeyValue);Serial.println(gblNetwork.children[_myChild_available_Index].RelationshipType);
             // Broadcast (the Birth Announcement): the unconfirmed child's address
             // is still FFFF, so the broadcast copy is the one it can receive.
             // (Built by Tx_JOIN_COMPLETE_03 since Nov 30, 2026; the child address
             // and the proof inputs are handed off by Rx_ACCEPT_PARENT_06 in the
             // scratch fields - the proof is WHAT_Mix32(latchkey, confirm nonce,
             // PANID | child address), never the latchkey itself.)
             Tx_JOIN_COMPLETE_03(0xFFFF, mySourceAddress, gblScratch.u16_1, WHAT_Mix32(gblScratch.u32_1, gblScratch.u32_2, (((uint32_t)gblNetwork.panID) << 16) | gblScratch.u16_1));
           #ifdef JOIN_MONITOR
           Serial.print(F("\nbirth announcement"));
           #endif
           gblScratch.timer1 = millis() + 5000;  // FIX (Nov 24, 2026): was '<=' (a comparison, result discarded) - the confirmed-state hold time never got set. LAMP SCHEME (Dec 7, 2026, Gary): the hold is 5 s.
          _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 50,/*LightColor2 */ WHAT_LIGHT_GREEN,/*Light Color 2 time*/ 50 );  // LAMP SCHEME: solid green for the hold - the join is complete.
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
         #ifdef LINK_MONITOR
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
  #ifdef BOOT_VERBOSE
  WHAT_MonDec(F("child slot "), _WHAT_Child_Empty);
  #endif
  return _WHAT_Child_Empty;
}

 // *****************
// TOC Individual Recieve messages
void Rx_NETWORK_ALERT_PREEMIE_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  //Serial.println(F("Rx_NETWORK_ALERT_PREEMIE_03"));
  gblRxFlags.f_NETWORK_ALERT_PREEMIE_03 = true;   // Notice from another device that a preemie is trying to join
  // STEP 1 (Nov 24, 2026): a member that missed the preemie's search itself
  // learns the attempt's temp ID from the alert, so its offer can still bind
  // to the attempt. (Members only - a preemie's own temp ID is its own and
  // must never be overwritten by an alert about somebody else.)
  if (mySourceAddress < 0xFFFF)
  {
    gblJoining.heardTempID = ((_WHAT_Rx_Packet.payload[_index + 3] * 0x100) + _WHAT_Rx_Packet.payload[_index + 4]);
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
  if (mySourceAddress >= 0xFFFF)
  { // Preemie: the allow must be for MY attempt, and it names my network.
    if (_allowTempID != gblJoining.tempID) { return; }
    gblJoining.panID = _WHAT_Rx_Packet.pan_id;  //Only accepting PANID from the PANID that sent the allowance indication.
  }
  else
  { // Member: the allow must belong to the search I heard. Which network
    // is not in question - it is mine - so gblJoining.panID stays untouched.
    if (_allowTempID != gblJoining.heardTempID) { return; }
  }
  gblRxFlags.f_NETWORK_ALLOW_PREEMIE_04 = true;       // While a new network is forming, requests existing network to claim its PANID
    #ifdef JOIN_MONITOR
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
  // length is 8 or more) marks a REPLACEMENT offer. A preemie that declared
  // replacement intent takes a replacement offer ahead of any ordinary offer,
  // however the addresses compare - it powered on with its button held for
  // exactly this - and once one is taken, ordinary offers no longer displace it.
  // REPLACEMENT IS EXCLUSIVE (Gary's ruling, Dec 3, 2026): the held-button
  // power-on is an instruction, not a preference - while replacement intent
  // stands, ordinary offers are not collected at all (the gate on the
  // ordinary branch below). The bench showed why: a replace-ready preemie
  // kept taking ordinary offers (0003, then 0012) while the replacement it
  // was asking for never landed, and each wrong join looked like success.
  // Now a failed replacement stays a WHITE, searching preemie - visible,
  // not silently wrong. Intent still ends at a join, at founding, or at a
  // plain power-on without the button.
  bool _isReplaceOffer = ((_WHAT_Rx_Packet.payload[_index] >= 8) && (_WHAT_Rx_Packet.payload[_index + 7] != 0));
  if (gblJoining.replaceIntent && _isReplaceOffer && _tempMatches && !gblJoining.replaceOfferReceived)
    { // Take the replacement offer.
      // PRIVATE REPLACEMENT (Dec 3, 2026): on this path no allow is
      // broadcast, so a preemie that has heard none has no PAN yet - the
      // proposal itself names the network. The binding is the same one the
      // allow offered: this device declared replacement intent, the offer
      // is flagged a replacement, and it echoes this attempt's temp ID -
      // only a device that heard this search can answer it so. If an
      // allow already named a PAN, the offer must still match it.
      if (gblJoining.panID == 0xFFFF) { gblJoining.panID = _WHAT_Rx_Packet.pan_id; }
      if( gblJoining.panID == _WHAT_Rx_Packet.pan_id)  //Only accepting PANID from the PANID that sent the allowance indication.
      {
        gblJoining.sourceAddress = _offeredAddress;
        gblJoining.parent = gblQueues.rxPacket.sourceaddress;
        gblJoining.replaceOfferReceived = true;
        #ifdef JOIN_MONITOR
          WHAT_MonHex(F("replacement taken "), _offeredAddress);
        #endif
      }
    }
  else if (!gblJoining.replaceOfferReceived && !gblJoining.replaceIntent)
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
      {
        #ifdef JOIN_MONITOR
          Serial.println(F("accept: temp ID mismatch - not added"));
        #endif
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
      bool _isReplaceCommit = (gblJoining.replaceOffer && (_WHAT_Rx_Packet.sourceaddress == gblJoining.sourceAddress)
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
        // JOIN HYGIENE (Dec 7, 2026): this commit is now the authoritative
        // record for the address - blank any OTHER slot still carrying it.
        // Ghost records from an earlier membership (the table is keyed by
        // address only and survives across networks) otherwise sit in the
        // table holding a latchkey the child no longer has: the return-proof
        // engine challenges the ghost, the child can never answer it, and a
        // plainly alive child counts as lost (Amber) behind a proof flood.
        // (Persisted by the WHAT_StoreEEPROM that follows the Birth
        // Announcement in WHAT_NEW_CHILD_OFFER.)
        for (uint8_t _j = 1; _j < ChildMaxIndex; _j++)
        {
          if (_j == _myChild_available_Index) continue;
          if (gblNetwork.children[_j].ChildAddress != _WHAT_Rx_Packet.sourceaddress) continue;
          gblNetwork.children[_j].ChildAddress = 0xFFFF;
          gblNetwork.children[_j].LatchKeyValue = 0xFFFFFFFF;
          gblNetwork.childUnproven[_j] = false;
          gblNetwork.childWasLost[_j] = false;
          gblNetwork.childProofNonce[_j] = 0;
        }
        if (_isReplaceCommit)
        { // PROPOSED (Nov 25, 2026): the lost record has been superseded - the address lives again under a fresh latchkey, and the replacement arming is spent.
          #ifdef JOIN_MONITOR
            WHAT_MonDec(F("replaced at slot "), _myChild_available_Index);
          #endif
          gblJoining.replaceOffer = false;
          gblJoining.heardReplaceIntent = false;
        }
        gblScratch.u16_1 = _WHAT_Rx_Packet.sourceaddress;  // Hand the accepted child's address to the WHAT_NEW_CHILD_OFFER state for the Birth Announcement.
        gblScratch.u32_1 = _Rx_Offered_Latchkey;           // Same hand-off for the latchkey (32-bit now, so a u32 scratch).
        gblScratch.u32_2 = _Rx_Confirm_Nonce;              // STEP 1: and the confirm nonce - the Birth Announcement's proof is computed over it.
        #ifdef JOIN_MONITOR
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
        Tx_JOIN_COMPLETE_03(gblNetwork.children[_myChild_available_Index].ChildAddress, mySourceAddress, _WHAT_Rx_Packet.sourceaddress, WHAT_Mix32(_Rx_Offered_Latchkey, _Rx_Confirm_Nonce, (((uint32_t)gblNetwork.panID) << 16) | _WHAT_Rx_Packet.sourceaddress));

          WHAT_StoreEEPROM();
      }
      else
      {
        #ifdef JOIN_MONITOR
        Serial.println(F("slot taken - not added"));
        #endif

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
      #ifdef JOIN_MONITOR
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
    if ((gblMailbox.networkState == WHAT_PRE_NEW_CHILD_REQ) || (gblMailbox.networkState == WHAT_PRE_NEW_CHILD_OFFER) || (gblMailbox.networkState == WHAT_NEW_CHILD_OFFER))
    {
      gblJoining.claimPending = false;      // A claim check in flight is moot - the engagement is over.
      gblJoining.claimPassed = false;
      gblJoining.replaceOffer = false;      // Mirror the offer-timeout cleanup: no stale arming survives the engagement.
      gblJoining.heardReplaceIntent = false;
      #ifdef JOIN_MONITOR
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

  if((_WHAT_Rx_Packet.sourceaddress == gblJoining.parent ) && (_Rx_ChildAddress == gblJoining.sourceAddress) && (_Rx_Proof == _Expected_Proof))
  {
   gblRxFlags.f_NETWORK_JOIN_COMPLETE_03 = true;   // Preeemie accepted a proposed parent 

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
  #ifdef JOIN_MONITOR
    WHAT_MonHex(F("birth relayed "), gblJoining.birthChild);
  #endif
}

// *****************
// TOC Individual Transmit messages
void Tx_PROPOSE_CHILD_NUMBER_05 (void)
{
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
      #ifdef JOIN_MONITOR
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
        #ifdef JOIN_MONITOR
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
      #ifdef JOIN_MONITOR
      WHAT_MonHex(F("trunk in my table "), _trunkCandidate);
      #endif
      return;
      }
      #ifndef WHAT_PERMANENT
        #ifdef JOIN_MONITOR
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

      #ifdef JOIN_MONITOR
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
            gblNetwork.children[_i].Security = 0xFFFF;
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
     WHAT_LinkClearPeer(_WHAT_Rx_Packet.sourceaddress);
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
void Rx_REQUEST_ACK_03 (void)
{
    gblRxFlags.f_REQUEST_ACK_03 = true;    // Clear the message flag so only new messages will be used.
      #ifdef JOIN_MONITOR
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
