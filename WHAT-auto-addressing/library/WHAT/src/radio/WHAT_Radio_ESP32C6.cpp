#define WHAT_RADIO_ESP32C6_VERSION 26123101   // Dec 31, 2026: comment audit only (CSMA backoff wording, no general ACK above seam).

// ***************************
// TableOfContents:
// TOC Initialize the C6 radio
// TOC C6 radio loop
// TOC Transmit Message from buffer
// TOC TX failure handling
// TOC CSMA backoff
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
//     channel being busy is transient; any other failure is
//     sent-or-dropped, never repeated (Dec 15, 2026). A packet that
//     fails CCA-busy 50 times is dropped so one stuck frame cannot
//     wedge the queue (the MRF path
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
static volatile uint8_t _txDoneSeq = 0;    // Sequence byte of the frame transmit_done reported (TX FAILURE HANDLING, Dec 15, 2026: frame identity, so a late callback cannot clear busy / advance the queue for a different frame).
static volatile uint8_t _txFailedSeq = 0;  // Sequence byte of the frame transmit_failed reported.
static volatile uint8_t _txFailedError = 0; // esp_ieee802154_tx_error_t transmit_failed reported - captured, never discarded (Dec 15, 2026).
static uint8_t _txSeqNext = 0;             // Next 802.15.4 sequence byte; incremented per frame handed to the radio (was always 0).
static uint8_t _txAwaitingSeq = 0;         // Sequence byte of the frame whose outcome the queue is waiting on.
static bool _txAwaiting = false;           // A frame was handed to the radio and its outcome has not been consumed yet.
static uint8_t _txFailCount = 0;           // Consecutive CCA-busy failures of the head packet.
static uint32_t _txBackoffUntil = 0;       // CSMA backoff: do not retry head packet before this millis (Dec 17, 2026).
static uint32_t _txBackoffSeed = 0;        // LCG state for backoff jitter, stirred by address/micros/seq.
static uint32_t _txPrintAt = 0;            // Rate limit for the unconditional TX failure prints.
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
  _txBackoffSeed ^= ((uint32_t)_mySourceAddress * 2654435761UL) + (uint32_t)micros();  // Address-seeded backoff jitter (Dec 17, 2026).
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
  // TOC TX failure handling
  // TX FAILURE HANDLING (Dec 15, 2026 census flood hunt): two repeat
  // paths remained after the watchdog fix - (1) transmit_failed retry
  // ignored the error code, so a frame that radiated and then reported
  // failure retransmitted up to 50 copies; (2) bare done/failed bools
  // had no frame identity, so a late callback could clear busy for the
  // frame now in the radio and advance txSentIndex past txPendIndex,
  // airing stale ring slots until the index lapped back. Now: retry
  // only CCA-busy (frame provably never sent), any other failure is
  // sent-or-dropped; completions must name the awaiting frame's
  // sequence byte; and no advance ever passes txPendIndex.
  if (_txDone || _txFailed)
  {
    bool _failed = _txFailed;
    uint8_t _seq = _failed ? _txFailedSeq : _txDoneSeq;
    uint8_t _error = _txFailedError;
    _txDone = false;
    _txFailed = false;
    if (!_txAwaiting || (_seq != _txAwaitingSeq))
    {
      // Spurious/late callback (e.g. for a frame the watchdog already
      // advanced past): consume it, advance nothing, touch no busy flag
      // belonging to a frame now in the radio.
      if ((uint32_t)(millis() - _txPrintAt) >= 5000)
      {
        _txPrintAt = millis();
        Serial.print(F("Tx spurious callback seq ")); Serial.print(_seq);
        Serial.print(F(" ignored (awaiting ")); Serial.print(_txAwaiting ? _txAwaitingSeq : -1); Serial.println(F(")"));
      }
    }
    else
    {
      _txAwaiting = false;
      _txBusy = false;
      if (!_failed)
      {
        _txFailCount = 0;
        _txBackoffUntil = 0;
        if (gblQueues.txSentIndex != gblQueues.txPendIndex)
        { gblQueues.txSentIndex++; if(gblQueues.txSentIndex >= TX_BUFFER_DEPTH) gblQueues.txSentIndex=0; }
        #ifdef TX_MONITOR
        Serial.print(F("Tx "));Serial.println(gblQueues.txSentIndex);
        #endif
      }
      else if (_error == ESP_IEEE802154_TX_ERR_CCA_BUSY)
      {
        // TOC CSMA backoff
        // CSMA BACKOFF (Gary, Dec 17, 2026): CCA was on but retry was
        // next loop pass, synchronized - units that deferred together
        // retried together. Now random/address delay, window growing
        // with consecutive busy results (1,2,4,...32 ms cap), the
        // unslotted CSMA-CA shape the raw driver leaves to us.
        _txBackoffSeed = (_txBackoffSeed * 1664525UL) + 1013904223UL
                       + (uint32_t)micros() + ((uint32_t)_seq << 8);
        uint8_t _windowMs = (uint8_t)(1UL << ((_txFailCount < 5) ? _txFailCount : 5));
        _txBackoffUntil = millis() + 1 + ((_txBackoffSeed >> 16) % _windowMs);
        // Channel busy: the frame never radiated, so it stays at the
        // head and retries below. Only a packet that fails over and
        // over is dropped, so the queue cannot wedge on it.
        if (++_txFailCount >= 50)
        {
          if ((uint32_t)(millis() - _txPrintAt) >= 5000)
          {
            _txPrintAt = millis();
            Serial.println(F("Tx dropped after 50 CCA-busy failures"));
          }
          _txFailCount = 0;
          if (gblQueues.txSentIndex != gblQueues.txPendIndex)
          { gblQueues.txSentIndex++; if(gblQueues.txSentIndex >= TX_BUFFER_DEPTH) gblQueues.txSentIndex=0; }
        }
      }
      else
      {
        // Any other failure may have radiated before reporting - never
        // repeat it. Sent-or-dropped, same philosophy as the watchdog;
        // WHAT's acknowledgement logic above the seam covers a frame
        // that truly never left.
        if ((uint32_t)(millis() - _txPrintAt) >= 5000)
        {
          _txPrintAt = millis();
          Serial.print(F("Tx failed error ")); Serial.print(_error);
          Serial.print(F(" seq ")); Serial.print(_seq);
          Serial.print(F(" after ")); Serial.print(_txFailCount);
          Serial.println(F(" CCA retries - advanced, not repeated"));
        }
        _txFailCount = 0;
        if (gblQueues.txSentIndex != gblQueues.txPendIndex)
        { gblQueues.txSentIndex++; if(gblQueues.txSentIndex >= TX_BUFFER_DEPTH) gblQueues.txSentIndex=0; }
      }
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
  // never left. A late callback for the advanced frame carries its
  // sequence byte and is consumed as spurious above, not counted
  // against the next packet; the advance never passes txPendIndex.
  if (_txBusy && ((uint32_t)(millis() - _txStartedAt) > 100))
  {
    _txBusy = false;
    _txAwaiting = false;
    _txFailCount = 0;
    if (gblQueues.txSentIndex != gblQueues.txPendIndex)
    { gblQueues.txSentIndex++; if(gblQueues.txSentIndex >= TX_BUFFER_DEPTH) gblQueues.txSentIndex=0; }
    if ((uint32_t)(millis() - _txPrintAt) >= 5000)
    {
      _txPrintAt = millis();
      Serial.println(F("Tx watchdog: advanced past unreported frame"));
    }
    esp_ieee802154_receive();
  }
  if (_txBusy) return;   // One frame in the radio at a time, like the MRF trigger bit.
  if ((int32_t)(millis() - _txBackoffUntil) < 0) return;   // CSMA backoff window (Dec 17, 2026).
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
  _txFrame[3] = _txSeqNext;   // Sequence byte increments per transmit attempt - the callbacks name the frame they complete (Dec 15, 2026).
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
    _txAwaiting = true;
    _txAwaitingSeq = _txSeqNext;
    _txSeqNext++;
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
  (void)ack_frame_info;
  if (ack != NULL)
    esp_ieee802154_receive_handle_done(ack);   // WHAT never requests a MAC ACK, so ack should always be NULL - hand it back if one ever shows up.
  // Name the completed frame; Mrf24j_Loop() decides whether it is the
  // awaiting one. Busy is cleared there, not here, so a late callback
  // cannot clear busy for a different frame now in the radio.
  _txDoneSeq = (frame != NULL) ? frame[3] : 0;
  _txDone = true;
}

extern "C" void IRAM_ATTR esp_ieee802154_transmit_failed(const uint8_t *frame, esp_ieee802154_tx_error_t error)
{
  _txFailedSeq = (frame != NULL) ? frame[3] : 0;
  _txFailedError = (uint8_t)error;   // Captured, never discarded: CCA-busy retries, anything else is sent-or-dropped (Dec 15, 2026).
  _txFailed = true;
}

#endif // WHAT_RADIO_ESP32C6
