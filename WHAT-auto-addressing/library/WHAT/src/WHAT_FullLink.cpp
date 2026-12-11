#define WHAT_FULLLINK_INO_VERSION 26121101   // Revision: YYMMDD## - bump ## on any change to this file.

#include "WHAT.h"   // (Library conversion, Dec 9, 2026: the base the ritual stands on - its link table, globals and functions moved into the library with it.)
#include "WHAT_FullLink.h"   // -This routine- as part of the WHAT system.

// (Library conversion, Dec 9, 2026: the ritual's globals. Under sketch
// concatenation they were defined in z_WHAT_FullLink.h; the header now
// declares them extern and each is defined exactly once, here.)
WHAT_FullLink gblFullLink;
WHAT_FullLinkRxFlags gblFullLinkRxFlags;
bool WHAT_LinkFillFromPeer(uint16_t _peer);   // Legacy fallback, defined below.
static WHAT_LinkAppRoutine _appLinkEstablished = NULL;
static WHAT_LinkAppRoutine _appLinkRemoved = NULL;
void WHAT_SetLinkAppRoutines(WHAT_LinkAppRoutine _established, WHAT_LinkAppRoutine _removed)
{
  _appLinkEstablished = _established;
  _appLinkRemoved = _removed;
}
static bool _AppLinkEstablished(uint16_t _peer)
{
  if (_appLinkEstablished) return _appLinkEstablished(_peer);
  return WHAT_LinkFillFromPeer(_peer);   // Legacy fallback for apps not yet migrated to an app link routine.
}
static bool _AppLinkRemoved(uint16_t _peer)
{
  if (_appLinkRemoved) return _appLinkRemoved(_peer);
  return WHAT_LinkClearPeer(_peer);      // Legacy fallback: clear every entry naming the peer.
}

// (Library conversion, Dec 9, 2026: prototypes for this file's own functions
// that WHAT_FullLink.h does not already declare - the sketch builder used
// to generate these automatically for .ino files.)
void  Rx_REQUEST_FULL_LINK_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Tx_REQUEST_FULL_LINK(void);
void  Rx_ACCEPT_FULL_LINK_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Rx_REJECT_FULL_LINK_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
void Tx_REJECT_FULL_LINK_03 (void);
void Rx_REMOVE_FULL_LINK_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);
bool WHAT_LinkPeerLinked(uint16_t _peer);
bool WHAT_LinkFillFromPeer(uint16_t _peer);
void  WHAT_HardwareSetup(void);
void WHAT_HardwareCheck(void);

// ***************************
// TableOfContents:
// TOC Global Variables
// TOC Begin
// TOC Loop
// TOC Individual Recieve messages
// TOC Individual Transmit messages
// TOC Link entry helpers
// TOC Link operations
// TOC    This Device attempting to link to another device
// TOC    Another device is attempting to link to this (or another) device
// TOC Hardware setup and check
//
// SPLIT (Nov 30, 2026, Gary's design): this file is now ONLY the button
// pairing ritual (WHAT_LinkCheck) and its hardware helper. The
// per-output link TABLE - entries, staging handlers, dispatch, and the
// SET/GET/REPLY configuration messages - moved into the base
// (z_WHAT.ino / z_WHAT.h), where every WHAT device carries it by
// default; see z_WHAT_FullLink.h for the reasoning. The ritual's table
// writes still work as they did from Nov 27, 2026: where it stored one
// peer address in links[], it FILLS one entry per output naming the
// peer (WHAT_LinkFillFromPeer), and where it blanked a peer's slot it
// clears ALL of the peer's entries (WHAT_LinkClearPeer, in z_WHAT.ino).



// *************************************************************************
// *************************************************************************
// TOC Begin
void WHAT_LINK_begin (void)
{
  // SPLIT (Nov 30, 2026): only the PAIRING messages are registered here
  // now, permanently, as since Nov 26, 2026 (permanent entries removed
  // the whole class of slot-sharing problems the draft had). The link
  // TABLE's messages - value staging, SET/GET/REPLY, FORGET - are
  // registered by WHAT_LinkTableBegin() in z_WHAT.ino, because the
  // table itself lives in the base. The Rx flags in gblFullLinkRxFlags
  // carry the events to the link state machine.
  RegisterWHATMessage (REQUEST_FULL_LINK_03, &Rx_REQUEST_FULL_LINK_03); // This is an entry that will not change.
  RegisterWHATMessage (ACCEPT_FULL_LINK_03, &Rx_ACCEPT_FULL_LINK_03); // This is an entry that will not change.
  RegisterWHATMessage (REJECT_FULL_LINK_03, &Rx_REJECT_FULL_LINK_03); // This is an entry that will not change.
  RegisterWHATMessage (REMOVE_FULL_LINK_03, &Rx_REMOVE_FULL_LINK_03); // This is an entry that will not change.
  WHAT_HardwareSetup();

}
// TOC Loop
void Loop_WHAT_LINK (void)
{
  // FULL LINK IMPLEMENTATION (Nov 26, 2026): this used to call
  // WHAT_StateCheck() - the NETWORK state machine, which Loop_WHAT()
  // already runs every pass; running it twice per loop could double-fire
  // one-shot transitions. The link machine is WHAT_LinkCheck(), and it
  // must run every pass regardless of the network state, because the
  // button-hold that INITIATES a link is watched for in its NO_LINK case
  // while the network sits in NET_ALIVE. (The network machine's
  // WHAT_LINKING case also calls WHAT_LinkCheck() while a link sequence
  // holds the network - the transitions are timer/button guarded, so the
  // extra evaluation is harmless.)
  // SUCCESS INDICATION (Gary, Dec 10, 2026): while the join success
  // hold is latched, the link machine does not paint the lamp - solid
  // green stands. (This loop runs after Loop_WHAT in the app, so its
  // direct color writes would otherwise win the pass.)
  if (millis() < gblJoining.successLampUntil)
  {
    gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
    WHAT_HardwareCheck();
    return;
  }
  WHAT_LinkCheck();  // Assess the link state
  // SPLIT (Nov 30, 2026): WHAT_LinkDispatch() and WHAT_LinkDumpCheck()
  // moved to the base - they run at the tail of Loop_WHAT() in
  // z_WHAT.ino now, because the entry table they serve is base
  // infrastructure, present with or without this file.
  WHAT_HardwareCheck();


}

// *****************
// TOC Individual Recieve messages
void  Rx_REQUEST_FULL_LINK_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  gblJoining.sourceAddress = _WHAT_Rx_Packet.sourceaddress;
  gblFullLink.peerAddress = _WHAT_Rx_Packet.sourceaddress; // Capture the peer NOW (Dec 10, 2026) - see peerAddress in the header.
  gblFullLinkRxFlags.f_REQUEST_FULL_LINK_03 = true;
   #ifdef LINK_MONITOR
  Serial.println(F("Rx Rqst Link"));
   #endif
}
// *****************
// TOC Individual Transmit messages
void Tx_REQUEST_FULL_LINK(void)
{
   #ifdef LINK_MONITOR
  Serial.println(F("Tx REQUEST_FULL_LINK"));
   #endif
    WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
    WHAT_TxStart(_WHAT_Tx_Packet, false, 0xFFFF, mySourceAddress, REQUEST_FULL_LINK_03, 4);   // Send this to all devices.
        WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

// *****************
// TOC Individual Recieve messages
void  Rx_ACCEPT_FULL_LINK_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{
  gblJoining.sourceAddress = _WHAT_Rx_Packet.sourceaddress;
  gblFullLink.peerAddress = _WHAT_Rx_Packet.sourceaddress; // Capture the peer NOW (Dec 10, 2026) - see peerAddress in the header.
  gblFullLinkRxFlags.f_ACCEPT_FULL_LINK_03 = true;
   #ifdef LINK_MONITOR
  Serial.println(F("Rx Accept Link"));
   #endif
}

void Rx_REJECT_FULL_LINK_03(WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{  // This would be recieved if some other device started creating a link, but then timed out.
   gblJoining.sourceAddress = _WHAT_Rx_Packet.sourceaddress;
  gblFullLink.peerAddress = _WHAT_Rx_Packet.sourceaddress; // Capture the peer NOW (Dec 10, 2026) - see peerAddress in the header.
   gblLink.commandedOutputs = _WHAT_Rx_Packet.payload[_index + 4];
   gblFullLinkRxFlags.f_REJECT_FULL_LINK_03 = true;
   #ifdef LINK_MONITOR
     Serial.println(F("Rx REJECT Link"));
   #endif

}

// *****************
// TOC Individual Transmit messages
void Tx_REJECT_FULL_LINK_03 (void)
{
   #ifdef LINK_MONITOR
  Serial.println(F("Tx REJECT_FULL_LINK"));
   #endif
    WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
    WHAT_TxStart(_WHAT_Tx_Packet, false, 0xFFFF, mySourceAddress, REJECT_FULL_LINK_03, 4);   // Send this to all devices.
        WHAT_TransmitPacket(_WHAT_Tx_Packet);
}

// *****************
// TOC Individual Recieve messages
void Rx_REMOVE_FULL_LINK_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index)
{ // An already linked device indicated it wanted to be un-linked.
  // (Nov 27, 2026: the state machine clears ALL of the sender's table
  // entries - a peer can hold several now, not one slot.)
  gblJoining.sourceAddress = _WHAT_Rx_Packet.sourceaddress;
  gblFullLink.peerAddress = _WHAT_Rx_Packet.sourceaddress; // Capture the peer NOW (Dec 10, 2026) - see peerAddress in the header.

  gblFullLinkRxFlags.f_REMOVE_FULL_LINK_03 = true;
   #ifdef LINK_MONITOR
   Serial.println(F("Rx REMOVE_FULL_LINK"));
   #endif
}


// TOC Link entry helpers
// *****************
// TOC Link entry helpers (Nov 27, 2026). These replace isLinkAvailable()
// and the links[] array: the pairing machine's questions are now "is
// there a blank entry", "does any entry name this peer", "fill entries
// from this peer", "clear this peer's entries".
// SPLIT (Nov 30, 2026): WHAT_LinkFirstBlankEntry and WHAT_LinkClearPeer
// moved to z_WHAT.ino with the table; the two helpers below stayed with
// the pairing ritual.
bool WHAT_LinkPeerLinked(uint16_t _peer)
{
  if (_peer == 0xFFFF) return false;
  for (uint8_t _i = 0; _i < WHAT_MAX_LINK_ENTRIES; _i++)
  {
    if (gblLink.entries[_i].source == _peer) return true;
  }
  return false;
}

bool WHAT_LinkFillFromPeer(uint16_t _peer)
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
    for (uint8_t _i = 0; _i < WHAT_MAX_LINK_ENTRIES; _i++)
    {
      if ((gblLink.entries[_i].output == _o) && (gblLink.entries[_i].source == _peer) && (gblLink.entries[_i].command == CMD_PWM01_04) && (gblLink.entries[_i].channel == _o + 1)) { _slot = _i; break; }
    }
    if (_slot == 0xFF) _slot = WHAT_LinkFirstBlankEntry();
    if (_slot == 0xFF) break;  // Table full - the remaining outputs stay unlinked.
    gblLink.entries[_slot].output = _o;
    gblLink.entries[_slot].source = _peer;
    gblLink.entries[_slot].command = CMD_PWM01_04;
    gblLink.entries[_slot].channel = _o + 1;
    gblLink.entries[_slot].flags = 0;
    gblLink.entries[_slot].lastValue = 0xFF;
    _written++;
  }
  if (_written > 0) _EEPROM_store_links();
  return (_written > 0);
}


// TOC Link operations
// FIX (Nov 27, 2026): every deadline in this state machine runs on
// gblFullLink.linkTimer, the link layer's own timer - never on
// gblScratch.timer1. The bench failure this fixes had this machine's
// idle button-watch overwrite the network machine's child-offer
// deadline (see the linkTimer field in z_WHAT_FullLink.h), which
// dropped a joining child's ACCEPT on the floor.
void WHAT_LinkCheck(void)
{

  //TOC Evaluate WHAT LINK state
  switch (gblFullLink.state)
  {
    /**********************************************************************************/
    /**********************************************************************************/
    /**********************************************************************************/

    case  WHAT_NO_LINK:
      if( (gblMailbox.networkButton == HIGH) & (mySourceAddress < 0xFFFF) )
       { // If the button is held and this is NOT a preemie, start the linking process.
          // (Nov 27, 2026: the gate is now "a blank ENTRY exists" - the
          // table, not a peer slot, is what a new link consumes.)
          if(WHAT_LinkFirstBlankEntry() != 0xFF)
          { //only move to the next phase if a link entry is available.
            gblFullLink.linkTimer = millis() + _WHAT_NEW_LINK_HELD_TIME_DELAY; // Network button must be held for a while before acting on the link.
           gblFullLink.state = WHAT_PRE_LINKING_INITIATED;  // This device is initiating a link
          }
          else
          {
            #ifdef LINK_MONITOR
            Serial.println(F("no link entries"));
            #endif
          }
       }
      if (gblFullLinkRxFlags.f_REQUEST_FULL_LINK_03)     // If another device wants to link to this device, the link will be initiated.
      {
        if(WHAT_LinkFirstBlankEntry() != 0xFF)
        {
          gblFullLinkRxFlags.f_REQUEST_FULL_LINK_03 = false; // Mark the reception flag as used so it is not duplicated.
          // Peer answer window = the initiator's request window (Dec 10,
          // 2026 bench catch): this timer was the 5 s button-HOLD delay,
          // so a peer stopped listening 5 s after the request while the
          // initiator waited 60 s - Gary watched unit1 blink green, walked
          // his press over, and the window had already closed (lamp out,
          // press ignored, entries untouched). Both sides now share
          // _WHAT_NEW_Link_TIME_DELAY.
          gblFullLink.linkTimer = millis() + _WHAT_NEW_Link_TIME_DELAY;
          gblFullLink.state = WHAT_PRE_LINK_REQUESTED;
          #ifdef LINK_MONITOR
           WHAT_MonDec(F("networkState "), gblMailbox.networkState);
          #endif
        }
        else
        {
          #ifdef LINK_MONITOR
           Serial.println(F("no link entries"));
          #endif
        }
      }
      if(gblFullLinkRxFlags.f_REMOVE_FULL_LINK_03)
      {
        gblFullLinkRxFlags.f_REMOVE_FULL_LINK_03 = false;   // Make sure previously set flag is cleared.
        // FULL LINK IMPLEMENTATION (Nov 26, 2026): a REMOVE from a linked
        // device is complete on receipt - the button press that authorizes
        // it already happened on the REMOVING device. The draft parked
        // this in WHAT_REMOVE_LINK, which waits for a second press here
        // and would have sent a REMOVE back. (WHAT_REMOVE_LINK still
        // serves the locally armed case - a linked device asking again,
        // where THIS device's press is the act.) Nov 27, 2026: clearing
        // now blanks ALL of the sender's entries (WHAT_LinkClearPeer
        // persists when it changed anything).
        if(_AppLinkRemoved(gblFullLink.peerAddress))
        {
          #ifdef LINK_MONITOR
            WHAT_MonHex(F("link removed by "), gblFullLink.peerAddress);
          #endif
        }
      }

   break;

// ************************************************************************
// ************************************************************************
// ************************************************************************
// ************************************************************************
    case  WHAT_PRE_LINKING_INITIATED:
          if (gblMailbox.networkButton == HIGH)
          { // Button is still held.
            _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 200,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 200 );

            if(gblFullLink.linkTimer <= millis())
            { // Network button was held long enough.
              // FULL LINK IMPLEMENTATION (Nov 26, 2026): the ACCEPT / REJECT
              // handlers are registered permanently in WHAT_LINK_begin() -
              // the dynamic re-pointing that used to happen here is gone.
              gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
              gblFullLinkRxFlags.f_REQUEST_FULL_LINK_03 = false;  // Make sure previously set flag is cleared.
              gblFullLinkRxFlags.f_ACCEPT_FULL_LINK_03 = false;  // Make sure previously set flag is cleared.
              gblFullLinkRxFlags.f_REJECT_FULL_LINK_03 = false;  // Make sure previously set flag is cleared.
              gblFullLink.cancelArmed = false; // The initiating hold must release before a press can cancel.
              Tx_REQUEST_FULL_LINK();  // Request linking across the network.
              #ifdef LINK_MONITOR
                  Serial.println(F("Tx Rqst Link"));
              #endif
              gblFullLink.linkTimer = millis() + _WHAT_NEW_Link_TIME_DELAY;
              gblFullLink.state = WHAT_LINKING_INITIATED;

            }
          }
           else
          { // If the button is released before the required amount of time, do not initiate the state.
            gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
            gblFullLink.state = WHAT_NO_LINK;
          }
        break;

 // ************************************************************************
// TOC    This Device attempting to link to another device
    case WHAT_LINKING_INITIATED:
        // This device requested a link.  wait for another device to accept the link.
        // Blink GREEN while waiting.
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 500,/*LightColor2 */ WHAT_LIGHT_BLUE,/*Light Color 2 time*/ 100 );

      // Initiator cancel (Gary, Dec 10, 2026): pressing the initiating
      // button again stops the sequence. Armed only after the initiating
      // hold is released, so the hold itself cannot cancel. The REJECT
      // broadcast releases every peer waiting on this request.
      if (gblMailbox.networkButton == LOW) gblFullLink.cancelArmed = true;
      else if (gblFullLink.cancelArmed)
      {
        gblFullLink.cancelArmed = false;
        Tx_REJECT_FULL_LINK_03();
        gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
        gblFullLink.state = WHAT_NO_LINK;
        break;
      }

      if(gblFullLinkRxFlags.f_REMOVE_FULL_LINK_03)
      { // The peer answered a RE-ASK by removing the link: its press in
        // WHAT_REMOVE_LINK sends REMOVE instead of ACCEPT. Complete the
        // removal HERE (Nov 27, 2026) - the flag was previously consumed
        // only in WHAT_NO_LINK, so the initiator cleared its entries
        // only after the 60 s accept timeout had run out, with a
        // spurious REJECT broadcast on the way.
        gblFullLinkRxFlags.f_REMOVE_FULL_LINK_03 = false;
        _AppLinkRemoved(gblFullLink.peerAddress);  // (Persists inside, if anything was cleared.)
        #ifdef LINK_MONITOR
          Serial.println(F("link removed while waiting"));
        #endif
        gblMailbox.networkStateColor = WHAT_LIGHT_RED;
        gblFullLink.linkTimer = millis() + WHAT_LINK_RESULT_MS; // Result color holds 5 s (Gary, Dec 10, 2026).
        gblFullLink.state = WHAT_LINK_COMPLETED;
      }

      if(gblFullLink.linkTimer < millis())
        {
          #ifdef LINK_MONITOR
          Serial.println(F("Link to me -timeout-"));
          Serial.println(F("Tx_REJECT_FULL_LINK_03"));
        #endif
          Tx_REJECT_FULL_LINK_03();   // Let other devices know the link was rejected.
           gblFullLink.linkTimer = millis() + WHAT_LINK_RESULT_MS; // Result color holds 5 s (Gary, Dec 10, 2026).
           gblMailbox.networkStateColor = WHAT_LIGHT_RED;
           gblFullLink.state = WHAT_LINK_COMPLETED; // no response.  indicate that the link was not accepted.
        }
      if(gblFullLinkRxFlags.f_ACCEPT_FULL_LINK_03)
      { // Link accepted.
        gblFullLinkRxFlags.f_ACCEPT_FULL_LINK_03 = false;     // Make sure previously set flag is cleared.
        // (Nov 27, 2026: the slot logic became entry logic - if any entry
        // already names the acceptor, this re-ask REMOVES the link, as
        // before; otherwise the fill writes one entry per output.)
        if(WHAT_LinkPeerLinked(gblFullLink.peerAddress))
        { // If the same address tries to link again, it should be removed from the link:
          _AppLinkRemoved(gblFullLink.peerAddress);  // (Persists inside.)
          WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
          _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
          _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
          _WHAT_Tx_Packet.destination = gblFullLink.peerAddress;   // Send this to the previously linked device.
          _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source address of this device.
          uint8_t _index = 0;
          _WHAT_Tx_Packet.payload[_index++] = 4; //Total payload length (including this byte)
          _WHAT_Tx_Packet.payload[_index++] = 3; //MID length (including this byte)
          _WHAT_Tx_Packet.payload[_index++] = highByte(REMOVE_FULL_LINK_03);
          _WHAT_Tx_Packet.payload[_index++] = lowByte(REMOVE_FULL_LINK_03);
          WHAT_TransmitPacket(_WHAT_Tx_Packet);
          #ifdef LINK_MONITOR
            Serial.println(F("Link to me -Removed-"));
          #endif
          gblMailbox.networkStateColor = WHAT_LIGHT_RED;
          gblFullLink.linkTimer = millis() + WHAT_LINK_RESULT_MS; // Result color holds 5 s (Gary, Dec 10, 2026).
          gblFullLink.state = WHAT_LINK_COMPLETED; // no response.  act like it never happened.
        }
        else if(_AppLinkEstablished(gblFullLink.peerAddress))
        { // Entries written (and persisted inside the fill).
          #ifdef LINK_MONITOR
            Serial.println(F("Link to me -Accepted-"));
          #endif
          gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
          gblFullLink.linkTimer = millis() + WHAT_LINK_RESULT_MS; // Result color holds 5 s (Gary, Dec 10, 2026).
          gblFullLink.state = WHAT_LINK_COMPLETED; // no response.  act like it never happened.
        }
        else
        { // for some reason, there are no longer availble link entries on this device.
            gblMailbox.networkStateColor = WHAT_LIGHT_RED;
            #ifdef LINK_MONITOR
              Serial.println(F("no entries suddenly"));
            #endif
            gblFullLink.linkTimer = millis() + WHAT_LINK_RESULT_MS; // Result color holds 5 s (Gary, Dec 10, 2026).
            gblFullLink.state = WHAT_LINK_COMPLETED; // no response.  act like it never happened.

        }
      }
    break;


// ************************************************************************
    case WHAT_PRE_LINK_REQUESTED:
        //another device is requesting a link.  If the button on this is pressed, this will join.
        // Before giving the chance, make sure this device is not already connected.
        // ALso, if this device is already linked to this device, pressing the button will remove the link.

        // (Nov 27, 2026: "already linked to this requester" = any entry names it.)
        if(WHAT_LinkPeerLinked(gblFullLink.peerAddress))
        {
          gblFullLink.linkTimer = millis() + WHAT_LINK_RESULT_MS;
          gblFullLink.state = WHAT_REMOVE_LINK; //Prepare to remove link
        }
        else
        {
          gblFullLink.state = WHAT_LINK_REQUESTED; // Prepare to accept link

        }

      break;

// ************************************************************************
    case WHAT_LINK_REQUESTED:
// TOC    Another device is attempting to link to this (or another) device
        // If the button on this device is pressed, make a link.

      if( (gblMailbox.networkButton == HIGH) & (mySourceAddress <0xFFFF) )
      {
        // WHAT_PRE_LINK_REQUESTED already verified that this device is not already linked to this source address.
        _AppLinkEstablished(gblFullLink.peerAddress); // Write one entry per output naming the requester (persists inside the fill).
        // Tx link Confirmation
        WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
        _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
        _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
        _WHAT_Tx_Packet.destination = gblFullLink.peerAddress;   // Send this to the requesting device.
        _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source address of this device.
        uint8_t _index = 0;
        _WHAT_Tx_Packet.payload[_index++] = 4; //Total payload length (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = 3; //MID length (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = highByte(ACCEPT_FULL_LINK_03);
        _WHAT_Tx_Packet.payload[_index++] = lowByte(ACCEPT_FULL_LINK_03);
        WHAT_TransmitPacket(_WHAT_Tx_Packet);
      #ifdef LINK_MONITOR
           WHAT_MonHex(F("link accepted to "), gblFullLink.peerAddress);
      #endif
        gblMailbox.networkStateColor = WHAT_LIGHT_GREEN;
        gblFullLink.linkTimer = millis() + WHAT_LINK_RESULT_MS; // Result color holds 5 s (Gary, Dec 10, 2026).
        gblFullLink.state = WHAT_LINK_COMPLETED; // no response.  act like it never happened.

      }
      if(gblFullLinkRxFlags.f_REJECT_FULL_LINK_03)
      {
        gblFullLinkRxFlags.f_REJECT_FULL_LINK_03 = false; // Make sure previously set flag is cleared.
      #ifdef LINK_MONITOR
        Serial.println(F("Link to me -Rx reject-"));
      #endif
        gblFullLink.state =  WHAT_NO_LINK; // Reset to the "normal" state. (Nov 27, 2026: this line sat inside the LINK_MONITOR ifdef since the draft - with the monitor off, a REJECT never reset the state and only the timer below saved it.)
      }

      if(gblFullLink.linkTimer <= millis())
      {
      #ifdef LINK_MONITOR
       Serial.println(F("Link to me -timeout-"));
      #endif
        gblFullLink.state =  WHAT_NO_LINK; // Reset to the "normal" state when the timer expires. (Dec 10, 2026: this reset sat inside the LINK_MONITOR ifdef, so with the monitor off the state never timed out.)
      }

     break;

    case WHAT_REMOVE_LINK:
      // Already linked to the initiator (Gary, Dec 10, 2026): flash GREEN
      // while its request is outstanding, so every unit linked to the
      // initiator identifies itself during the request. Pressing this
      // button unlinks (below); timeout or the initiator's cancel ends it.
      _Control_Net_Light(/*LightColor1*/ WHAT_LIGHT_GREEN,/*Light Color 1 time*/ 200,/*LightColor2 */ WHAT_LIGHT_OFF,/*Light Color 2 time*/ 200 );
      if( (gblMailbox.networkButton == HIGH) & (mySourceAddress <0xFFFF) )
      {
        _AppLinkRemoved(gblFullLink.peerAddress); // Blank every entry naming this peer (persists inside).
        gblMailbox.networkStateColor = WHAT_LIGHT_RED;
        gblFullLink.linkTimer = millis() + WHAT_LINK_RESULT_MS; // Result color holds 5 s (Gary, Dec 10, 2026).
        gblFullLink.state = WHAT_LINK_COMPLETED; // no response.  act like it never happened.
        #ifdef LINK_MONITOR
        WHAT_MonHex(F("unlink "), gblFullLink.peerAddress);
        #endif
        WHAT_Packet _WHAT_Tx_Packet;  // Make a temporary transmit packet
        _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
        // In all cases, if a link is being removed, also inform the other device that it should be removed from the link table.
        _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
        _WHAT_Tx_Packet.destination = gblFullLink.peerAddress;   // Send this to the previously linked device.
        _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source address of this device.
        uint8_t _index = 0;
        _WHAT_Tx_Packet.payload[_index++] = 4; //Total payload length (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = 3; //MID length (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = highByte(REMOVE_FULL_LINK_03);
        _WHAT_Tx_Packet.payload[_index++] = lowByte(REMOVE_FULL_LINK_03);
          WHAT_TransmitPacket(_WHAT_Tx_Packet);
      }
      if (gblFullLinkRxFlags.f_REJECT_FULL_LINK_03)
      { // The initiator cancelled (or timed out): stop identifying, keep the link.
        gblFullLinkRxFlags.f_REJECT_FULL_LINK_03 = false;
        gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
        gblFullLink.state = WHAT_NO_LINK;
      }
      if(gblFullLink.linkTimer <= millis())
      {
        #ifdef LINK_MONITOR
        Serial.println(F("REMOVE link -timeout-"));
        #endif  // LINK_MONITOR
        gblFullLink.state =  WHAT_NO_LINK; // Reset to the "normal" state when the timer expires.
      }
    break;

    case  WHAT_LINK_COMPLETED:
        if (gblFullLink.linkTimer <= millis())  // FULL LINK IMPLEMENTATION (Nov 26, 2026): was timer2 - but every path INTO this state sets timer1, so the hold ran on a stale timer2 and could end instantly or hang. timer1 is the one that was set.
        {  // The result color has been shown long enough.
          gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
        #ifdef LINK_MONITOR
            Serial.println(F("WHAT_LINKING_FAIL"));
          #endif
        gblFullLink.state = WHAT_NO_LINK;
        }
    break;


    default:
        // If in an invalid state, revert to no link.
        #ifdef LINK_MONITOR
        WHAT_MonDec(F("undefined link state "), gblFullLink.state);
        #endif
        gblFullLink.state = WHAT_NO_LINK;  //
      break;

  }
}

// TOC Hardware setup and check
void  WHAT_HardwareSetup(void)
{
  // FULL LINK IMPLEMENTATION (Nov 26, 2026): both loops ran one past the
  // end (<= instead of <), pinMode-ing a garbage pin number read from
  // beyond the arrays. NUM_INPUTS / NUM_OUTPUTS are counts, not last indexes.
  for (uint8_t _i = 0; _i < NUM_INPUTS; _i++)
  {
      pinMode(gblLinkIO.inputPin[_i],INPUT);
  }
  for (uint8_t _i = 0; _i < NUM_OUTPUTS; _i++)
  {
      pinMode(gblLinkIO.outputPin[_i],OUTPUT);
  }
}

void WHAT_HardwareCheck(void)
{
#ifdef WHAT_LINK_APP_SENDS_VALUES
  // WHAT_LINK_APP_SENDS_VALUES (Nov 27, 2026): this folder's app
  // (WHAT_RemoteControl) already broadcasts its inputs as CMD_PWM01_04
  // blocks from its own Loop_SendData, on its own scale (percent of
  // measured supply). The link layer originates nothing here, and
  // received values are matched in WHAT_LinkDispatch() - so in this
  // folder there is nothing for the hardware check to do.
#else
  // Host apps that do NOT broadcast their own inputs (WHAT_Remote):
  // read the inputs as percents of full scale and broadcast them as
  // CMD_PWM01_04 blocks when any of them moves beyond the deadband.
  // (The Remote Board's inputs arrive through divider networks into
  // analog pins, and A6 has no digital input at all on the Nano -
  // analogRead serves all three.) Received values are matched in
  // WHAT_LinkDispatch(); this function only transmits.
  uint8_t _this_InputPercent[NUM_INPUTS];   // This pass's input values, 0-100.
  static uint8_t _st_lastSentPercent[NUM_INPUTS] = {0xFF, 0xFF, 0xFF};   // Last TRANSMITTED values - 0xFF forces a first send so a freshly linked peer syncs.
  static unsigned long _st_transmission_delay = millis();       // Limit I/O updates using this timer.

  for (uint8_t _i = 0; _i < NUM_INPUTS; _i++)
  {
      _this_InputPercent[_i] = (uint8_t)(((uint32_t)analogRead(gblLinkIO.inputPin[_i]) * 100 + 511) / 1023);
  }

  // -IF- any input moved beyond the deadband, transmit the new values.
  // The deadband (2 points) keeps ADC jitter from flooding the network
  // with near-identical packets; the rate cap is the link's own
  // _WHAT_LINK_INPUT_UPDATE_RATE.
  bool _changed = false;
  for (uint8_t _i = 0; _i < NUM_INPUTS; _i++)
  {
      uint8_t _diff = (_this_InputPercent[_i] > _st_lastSentPercent[_i]) ? (_this_InputPercent[_i] - _st_lastSentPercent[_i]) : (_st_lastSentPercent[_i] - _this_InputPercent[_i]);
      if (_diff >= 2) _changed = true;
  }
  if(_changed & (_st_transmission_delay <= millis()))
  { // an input status has changed.  send the new values.
       WHAT_Packet _WHAT_Tx_Packet;    // Create a temporary transmit packet.
      _WHAT_Tx_Packet.pan_id = gblNetwork.panID;
      _WHAT_Tx_Packet.destination = 0xFFFF;   // Send this to all devices.
      _WHAT_Tx_Packet.sourceaddress = mySourceAddress;  // Use the source address of this device.
      uint8_t _index = 0;
      _WHAT_Tx_Packet.payload[_index++] = 1 + (4 * NUM_INPUTS); //Total payload length (including this byte): the length byte plus one 4-byte block per input.
      for (uint8_t _i = 0; _i < NUM_INPUTS; _i++)
      {
        _WHAT_Tx_Packet.payload[_index++] = 4; // Length of this channel's block (including this byte)
        _WHAT_Tx_Packet.payload[_index++] = CMD_PWM01_04;  //MID (single byte)
        _WHAT_Tx_Packet.payload[_index++] = _i + 1;   // Channel number (1-based, as WHAT_RemoteControl sends)
        _WHAT_Tx_Packet.payload[_index++] = _this_InputPercent[_i];  // Data value, 0-100
        _st_lastSentPercent[_i] = _this_InputPercent[_i];
      }
    WHAT_TransmitPacket(_WHAT_Tx_Packet);
    _st_transmission_delay = millis() + _WHAT_LINK_INPUT_UPDATE_RATE;

     #ifdef LINK_MONITOR
     Serial.println(F("linked update sent"));
     #endif

  }
#endif
}
