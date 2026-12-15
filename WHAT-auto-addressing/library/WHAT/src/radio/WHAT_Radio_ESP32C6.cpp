#define WHAT_RADIO_ESP32C6_VERSION 26121501   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Initialize the C6 radio
// TOC C6 radio loop
// TOC Transmit Message from buffer
// TOC Recieve C6 buffer
// TOC Set the PAN ID to the C6 radio
// TOC Get the PAN ID from the C6 radio
// TOC Set the source Address for this application
// TOC Get the source Address from this application
// TOC Set promiscuous mode
// TOC Set the channel for this application
// TOC Set the PA LNA
// TOC Radio event callbacks
// ***************************

// ESP32-C6 RADIO DRIVER (Dec 10, 2026): the second driver behind the
// WHAT_Radio.h seam - the C6's native IEEE 802.15.4 radio, driven raw
// through ESP-IDF's esp_ieee802154 driver (the Arduino-ESP32 core has no
// raw 802.15.4 API of its own, only a Zigbee wrapper; the core is built
// on ESP-IDF, so a sketch/library calls the IDF C API directly - see
// WHAT_C6_Radio_Driver_Research_2026-12-02.md). The WHAT base above the
// seam does not change: same seam functions, same WHAT_Packet, same
// on-air frame the MRF24J40 driver sends and receives:
//
//   FCF(2, little-endian) SEQ(1) PAN(2) DEST(2) SRC(2) payload[N]
//   where payload[0] = N, the payload byte count including itself.
//
// The MRF24J40 puts that frame in its TX FIFO behind header-length and
// frame-length bytes and appends FCS on air; the C6 driver takes the
// frame behind ONE length byte (PSDU length including the 2 FCS bytes,
// which the hardware calculates and appends). Received frames arrive
// the same way: length byte, MAC header, payload, with the FCS replaced
// by RSSI/LQI (also delivered in frame_info, which is what we read).
//
// Model differences the shim absorbs:
//   - The MRF driver polls; the C6 driver calls back from ISR context.
//     The callbacks below only copy/flag - all queue bookkeeping happens
//     in Mrf24j_Loop(), on WHAT's poll rhythm, as the seam expects.
//   - The MRF queue advances when the trigger bit clears; here the sent
//     index advances in Mrf24j_Loop() after transmit_done. A CCA-busy
//     failure leaves the packet queued and it retries next pass - the
//     channel being busy is transient. A packet that fails 50 times is
//     dropped so one stuck frame cannot wedge the queue (the MRF path
//     is fire-and-forget; WHAT's own acknowledgement logic above the
//     seam is what makes delivery reliable, on either radio).
//   - Promiscuous receive, no hardware ACK: WHAT's natural posture, and
//     this driver's too - promiscuous mode disables auto-ACK, and WHAT
//     frames never set the AR bit in the first place.

#include "WHAT.h"   // The base header - WHAT_Packet, the gblQueues declaration, and WHAT_Radio.h's seam prototypes + gblRadio declaration.

#ifdef WHAT_RADIO_ESP32C6   // This driver compiles only when the C6 radio is selected - see WHAT_Radio.h (selection is by target architecture: a sketch's defines cannot reach a separately compiled library .cpp).

#include "esp_ieee802154.h"   // ESP-IDF raw 802.15.4 driver. API shape verified against the IDF v5.5 header (the Arduino-ESP32 3.3.x core's bundled IDF): callbacks are extern "C", ISR context, and esp_ieee802154_receive_handle_done() must be called for every received frame or its buffer is never freed.

WHAT_Radio gblRadio;   // The receive buffer, defined here - WHAT_Radio.h declares it extern. (The MRF driver defines its own copy the same way; only one driver compiles per build.)

// Driver state. The _tx flags are written by the ISR-context callbacks
// and read/cleared by Mrf24j_Loop() - volatile, single-byte, no locks.
static volatile bool _txBusy = false;      // A frame is in the radio.
static uint32_t _txStartedAt = 0;          // millis() the current frame entered the radio (watchdog below).
static volatile bool _txDone = false;      // transmit_done fired since last loop pass.
static volatile bool _txFailed = false;    // transmit_failed fired since last loop pass.
static bool _txWatchdogAdvanced = false;   // The watchdog already advanced past a frame whose callback never came; a late done/failed for it is consumed, not counted against the next packet.
static uint8_t _txFailCount = 0;           // Consecutive failures of the head packet.
static uint8_t _txFrame[1 + 9 + NUM_PAYLOAD_BYTES + 2];   // Length byte + 9-byte MAC header + payload + FCS space (hardware fills the FCS).
static uint8_t _channel = 12;              // WHAT's working channel (the MRF driver sets 12 in its reset walk; here begin() sets it).

void Tx_What_Que(void);   // Internal - the seam prototypes in WHAT_Radio.h cover the rest.

// TOC Initialize the C6 radio
// *************************************************************************
// *************************************************************************
// TOC Initialize the C6 radio
void Mrf24j_begin (uint16_t _myPANID, uint16_t _mySourceAddress)
{
  esp_ieee802154_enable();
  Mrf24j_set_channel(12);              // WHAT runs on channel 12, same as the MRF nodes.
  WHAT_set_pan(_myPANID);
  WHAT_set_SourceAddress(_mySourceAddress);
  Mrf24j_set_promiscuous(true);        // Hear everything on the channel; WHAT filters in software. Also disables auto-ACK, which WHAT does not want.
  esp_ieee802154_set_rx_when_idle(true);   // The receiver re-arms itself after every frame and every transmit - an always-listening node.
  esp_ieee802154_receive();
}
// TOC C6 radio loop
void Mrf24j_Loop(void)
{
    // Reception needs no polling here - the receive_done callback fills
    // gblRadio as frames land. The loop's one job is the transmit queue.
    Tx_What_Que();      // Transmit any pending messages
}

// *************************************************************************
// TOC Transmit Message from buffer
void Tx_What_Que(void)  // If more that one message is being send, this will send the next message once the previous message is gone.
{
  // The previous frame's outcome, reported by callback since last pass.
  if (_txWatchdogAdvanced && (_txDone || _txFailed))
  {
    // FIX (Dec 15, 2026): this callback belongs to the frame the
    // watchdog already advanced past. Consume it - counting it here
    // would advance past (or fail) the NEXT packet, which never had
    // its outcome reported. If the callback never comes at all, the
    // next frame's own outcome is the one consumed and the watchdog
    // advances that packet after 100 ms: a delay, never a duplicate.
    _txWatchdogAdvanced = false;
    _txDone = false;
    _txFailed = false;
  }
  else if (_txDone)
  {
    _txDone = false;
    _txFailCount = 0;
    gblQueues.txSentIndex++; if(gblQueues.txSentIndex >= TX_BUFFER_DEPTH) gblQueues.txSentIndex=0;
    #ifdef TX_MONITOR
    Serial.print(F("Tx "));Serial.println(gblQueues.txSentIndex);
    #endif
  }
  else if (_txFailed)
  {
    _txFailed = false;
    // CCA-busy (or a coexist/abort rejection): the packet stays at the
    // head of the queue and retries below. Only a packet that fails
    // over and over is dropped, so the queue cannot wedge on it.
    if (++_txFailCount >= 50)
    {
      _txFailCount = 0;
      gblQueues.txSentIndex++; if(gblQueues.txSentIndex >= TX_BUFFER_DEPTH) gblQueues.txSentIndex=0;
      #ifdef TX_MONITOR
      Serial.println(F("Tx dropped after 50 failures"));
      #endif
    }
  }

  // Transmit watchdog (Dec 10, 2026 bench catch): _txBusy is cleared only
  // by the done/failed callbacks. If one is ever missed, transmit wedges
  // forever while receive and the lamp keep working - the C6 sat green
  // NetAlive and radio-silent after an idle stretch. A frame's airtime is
  // a few ms; busy past 100 ms is a wedge, not a transmission.
  // FIX (Dec 15, 2026): the watchdog used to clear busy and let the
  // same head packet retransmit, up to 50 copies - a missed
  // transmit_done put dozens of identical frames on the air (the
  // Dec 15, 2026 proof flood: same challenge nonce over and over,
  // answered every time, clogging every unit's queues). The frame
  // almost certainly went out; only its callback was lost. Advance
  // past it now - sent-or-dropped, never repeated. WHAT's own
  // acknowledgement logic above the seam covers a frame that truly
  // never left. A late callback for the advanced frame is consumed
  // at the top of this function, not counted against the next packet.
  if (_txBusy && ((uint32_t)(millis() - _txStartedAt) > 100))
  {
    _txBusy = false;
    _txFailCount = 0;
    _txWatchdogAdvanced = true;
    gblQueues.txSentIndex++; if(gblQueues.txSentIndex >= TX_BUFFER_DEPTH) gblQueues.txSentIndex=0;
    #ifdef TX_MONITOR
    Serial.println(F("Tx watchdog: advanced past unreported frame"));
    #endif
    esp_ieee802154_receive();
  }
  if (_txBusy) return;   // One frame in the radio at a time, like the MRF trigger bit.
  if (gblQueues.txPendIndex == gblQueues.txSentIndex) return;   // Nothing waiting.

  // Build the on-air frame exactly as the MRF driver lays it in its TX
  // FIFO, behind the C6 driver's single length byte. The length counts
  // the whole PSDU including the 2 FCS bytes the hardware appends.
  WHAT_Packet &_pkt = gblQueues.tx[gblQueues.txSentIndex];
  uint8_t _payloadSize = _pkt.payload[0];   // User must supply payload length in the first byte of the array.
  if (_payloadSize > NUM_PAYLOAD_BYTES) _payloadSize = NUM_PAYLOAD_BYTES;
  _txFrame[0] = 9 + _payloadSize + 2;       // MAC header (9) + payload + FCS (2).
  _txFrame[1] = lowByte(_pkt.frame_control);
  _txFrame[2] = highByte(_pkt.frame_control);
  _txFrame[3] = _pkt.sequence_number;
  _txFrame[4] = lowByte(_pkt.pan_id);
  _txFrame[5] = highByte(_pkt.pan_id);
  _txFrame[6] = lowByte(_pkt.destination);
  _txFrame[7] = highByte(_pkt.destination);
  _txFrame[8] = lowByte(_pkt.sourceaddress);
  _txFrame[9] = highByte(_pkt.sourceaddress);
  for (uint8_t _i = 0; _i < _payloadSize; _i++)
    _txFrame[10 + _i] = _pkt.payload[_i];
  // The two FCS bytes after the payload are the hardware's to fill.

  if (esp_ieee802154_transmit(_txFrame, true) == ESP_OK)   // true = CCA before transmit (the MRF does CSMA-CA in hardware too).
  {
    _txBusy = true;
    _txStartedAt = millis();
  }
  // On ESP_FAIL (radio momentarily in a state that refuses) the packet
  // simply stays queued and retries next pass.
}

// *************************************************************************
// TOC Recieve C6 buffer
bool WHAT_Buffer_RX( WHAT_Packet & _ptr_requested_msg, uint8_t _this_index)
{
  // Identical contract to the MRF driver's: if the consumer's index is
  // behind the radio's write index, copy that packet out and return
  // true; otherwise leave the caller's packet alone and return false.
    if(gblRadio.rxIndex != _this_index) {
        _ptr_requested_msg = gblRadio.rxBuffer[_this_index];
        return true;
    }
    else
    {
        return false;
    }
}

// *************************************************************************
// TOC Set the PAN ID to the C6 radio
void WHAT_set_pan(uint16_t _panid)
{
  esp_ieee802154_set_panid(_panid);
}
// *************************************************************************
// TOC Get the PAN ID from the C6 radio
uint16_t Mrf24j_get_pan(void)
{
  return esp_ieee802154_get_panid();
}
// *************************************************************************
// TOC Set the source Address for this application
void WHAT_set_SourceAddress(uint16_t _mySourceAddress)
{
  esp_ieee802154_set_short_address(_mySourceAddress);
}
// *************************************************************************
// TOC Get the source Address from this application
uint16_t WHAT_get_SourceAddress(void)
{
  return esp_ieee802154_get_short_address();
}
// *************************************************************************
// TOC Set promiscuous mode
void Mrf24j_set_promiscuous(boolean _enabled)
{
  esp_ieee802154_set_promiscuous(_enabled);
}
// *************************************************************************
// TOC Set the channel for this application
void Mrf24j_set_channel(uint8_t _channelIn)
{
  _channel = _channelIn;
  esp_ieee802154_set_channel(_channel);
}
// *************************************************************************
// TOC Set the PA LNA
void Mrf24j_set_palna(bool _enabled)
{
  // No PA/LNA hardware on the C6 - the seam keeps the call so the base
  // never has to know which radio it is talking to. (Transmit power is
  // esp_ieee802154_set_txpower() if a future app wants it; WHAT does
  // not set power on the MRF today either.)
  (void)_enabled;
}

// *************************************************************************
// TOC Radio event callbacks
// ESP-IDF calls these from ISR context. Keep them short: copy, flag,
// hand the buffer back. No Serial, no queue bookkeeping - that is
// Mrf24j_Loop()'s job, on WHAT's poll rhythm.
extern "C" void IRAM_ATTR esp_ieee802154_receive_done(uint8_t *frame, esp_ieee802154_frame_info_t *frame_info)
{
  // Frame format: [Len][FCF lo][FCF hi][SEQ][PAN lo][PAN hi][DEST lo]
  // [DEST hi][SRC lo][SRC hi][payload...] - Len counts the PSDU
  // including the 2 FCS bytes, which are not delivered (RSSI/LQI ride
  // in frame_info instead). This is the same layout the MRF driver
  // reads out of its RX FIFO, one length byte earlier.
  if (frame != NULL)
  {
    uint8_t _psduLength = frame[0];
    // Smallest WHAT frame: 9 header + 1 payload-length byte + 2 FCS.
    if (_psduLength >= 9 + 1 + 2)
    {
      uint8_t _contentLength = _psduLength - 2;   // MAC header + payload, FCS excluded - the MRF driver's frame_length.
      uint8_t _payloadSize = frame[10];           // Payload byte 0 is the payload count, including itself.
      if ((_payloadSize >= 1) && (_payloadSize <= NUM_PAYLOAD_BYTES) && (_payloadSize <= _contentLength - 9))
      {
        WHAT_Packet &_pkt = gblRadio.rxBuffer[gblRadio.rxIndex];
        _pkt.frame_length = _contentLength;
        _pkt.frame_control = frame[1] + (frame[2] * 0x100);
        // frame[3] is the sequence number - the MRF driver never reads
        // it back either; WHAT_Packet.sequence_number stays default.
        _pkt.pan_id = frame[4] + (frame[5] * 0x100);
        _pkt.destination = frame[6] + (frame[7] * 0x100);
        _pkt.sourceaddress = frame[8] + (frame[9] * 0x100);
        for (uint8_t _i = 0; _i < _payloadSize; _i++)
          _pkt.payload[_i] = frame[10 + _i];
        _pkt.lqi = frame_info->lqi;
        _pkt.rssi = (uint8_t)(frame_info->rssi + 128);   // C6 RSSI is signed dBm; +128 puts it in the packet's uint8 with bigger = stronger. (The MRF's RSSI byte is its own scale - neither is a protocol input, both are diagnostics.)
        gblRadio.rxIndex++;
        if(gblRadio.rxIndex >= RX_BUFFER_DEPTH )
        {
            gblRadio.rxIndex = 0;
        }
      }
    }
    esp_ieee802154_receive_handle_done(frame);   // Required, or the RX buffer is never freed.
  }
}

extern "C" void IRAM_ATTR esp_ieee802154_transmit_done(const uint8_t *frame, const uint8_t *ack, esp_ieee802154_frame_info_t *ack_frame_info)
{
  (void)frame; (void)ack_frame_info;
  if (ack != NULL)
    esp_ieee802154_receive_handle_done(ack);   // WHAT never requests a MAC ACK, so ack should always be NULL - hand it back if one ever shows up.
  _txBusy = false;
  _txDone = true;
}

extern "C" void IRAM_ATTR esp_ieee802154_transmit_failed(const uint8_t *frame, esp_ieee802154_tx_error_t error)
{
  (void)frame; (void)error;
  _txBusy = false;
  _txFailed = true;
}

#endif // WHAT_RADIO_ESP32C6
