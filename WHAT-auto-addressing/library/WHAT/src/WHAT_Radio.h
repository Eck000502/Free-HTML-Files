#ifndef __WHAT_RADIO_h
#define __WHAT_RADIO_h
#define WHAT_RADIO_VERSION 26120901   // Revision: YYMMDD## - bump ## on any change to this file.

// ***************************
// TableOfContents:
// TOC Radio selection
// TOC Radio receive buffer
// TOC Radio seam prototypes
// ***************************

// WHAT RADIO SEAM (Dec 9, 2026, library conversion): this header is the seam
// between the WHAT base and a radio driver, written down for the first time.
// The base (WHAT.h / WHAT.cpp) talks to the radio ONLY through the functions
// prototyped below; a driver provides them, and nothing above this line
// changes when the radio does. Today the one driver is the MRF24J40
// (src/radio/WHAT_Radio_MRF24J.cpp); an ESP32-C6 native 802.15.4 driver is
// the planned second. The seam was re-verified against the base on Dec 9,
// 2026 (WHAT_Radio_Seam_Reverification_And_Library_Layout_2026-12-09.md):
// WHAT_Buffer_RX is the base's receive hand-off, and the two getters
// (Mrf24j_get_pan / WHAT_get_SourceAddress) have no callers today - a new
// driver needs the setters on day one and may treat the getters as
// provide-if-cheap. This header is included from WHAT.h, after WHAT_Packet
// is defined.

// TOC Radio selection
// The sketch picks its radio with one define before including WHAT.h -
// the same pattern as WHAT_TAP:
//   #define WHAT_RADIO_MRF24J        // or, later, WHAT_RADIO_ESP32C6
// The selected driver file in src/radio/ compiles; the others compile to
// nothing. Only one driver exists today, so it is also the default: a
// sketch that names no radio gets the MRF24J40.
#ifndef WHAT_RADIO_MRF24J
#define WHAT_RADIO_MRF24J
#endif

// TOC Radio receive buffer
// Group: WHAT_Radio (instance gblRadio) - the radio receive buffer
// (physical layer seam). The driver fills rxBuffer[] as frames arrive and
// advances rxIndex; the base pulls packets out with WHAT_Buffer_RX and
// keeps its own consumer index. (This struct lived in z_WHAT_mrf24j.h
// under sketch concatenation; it sits in the seam header now because the
// base reads the buffer too - a debug print in WHAT.cpp - so its shape is
// part of the seam. The driver defines gblRadio, once, in its own .cpp.)
struct WHAT_Radio
{
  WHAT_Packet rxBuffer[RX_BUFFER_DEPTH];
  uint8_t rxIndex = 0;
};
extern WHAT_Radio gblRadio;

// TOC Radio seam prototypes
// What a radio driver must provide. (Signatures verified against
// z_WHAT_mrf24J.ino, base 26120807.)
void Mrf24j_begin (uint16_t _myPANID, uint16_t _mySourceAddress);
void Mrf24j_Loop(void);
bool WHAT_Buffer_RX( WHAT_Packet & _ptr_requested_msg, uint8_t _this_index);
void WHAT_set_pan(uint16_t _panid);
uint16_t Mrf24j_get_pan(void);
void WHAT_set_SourceAddress(uint16_t _mySourceAddress);
uint16_t WHAT_get_SourceAddress(void);
void Mrf24j_set_channel(uint8_t _channel);
void Mrf24j_set_promiscuous(boolean _enabled);
void Mrf24j_set_palna(bool _enabled);

#endif
