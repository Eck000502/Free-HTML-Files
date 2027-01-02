
#ifndef __WHAT_h
#define __WHAT_h
#define WHAT_SOFTWARE_VERSION 27010202   // Jan 2, 2027 second audit pass: source-named link APIs with legacy wrappers. Prior Jan 2, 2027 (Gary): source/follower vocabulary - Information has a source and followers. Configuration has a destination. Comments/API alias only; wire/storage unchanged. Prior Jan 1, 2027 (Gary): device traits unify bridge/traveler - WHAT_TRAIT_NEVER_PARENT / WHAT_TRAIT_NEVER_ALLOW (bridge window = both, WHAT_SetBridgeWindowMode kept as compat wrapper; AdultChild = never-parent); every parent/allow state entry gated incl. replacement press-to-engage; leaves retransmit BROADCAST verbatim (dedupe ring + address-mixed delay; join search/offer/birth exclusions and directed subtree gate unchanged); abandon hold-release-press sequencer moved into the library (WHAT_StartAbandonGesture/WHAT_AbandonGestureCheck, gblVirtualButtonDown library-owned). Prior Dec 31, 2026 (Gary bench, bridge COM7 preemie never NetSeen while COM5/COM8 NetAlert after 26123106): member engagement bound to a stale temp (bridge power-cycled/abandoned, fresh temp) now rebinds after 3 persistent same-temp searches in WHAT_NEW_CHILD_REQ and re-alerts, instead of waiting out 60 s engagement + 30 s cooldown with the alert gate ignoring the stale alert; bridge window never re-rolls temp in founding tiebreak. Prior same day: every preemie keeps tempID across search cycles until join/found/abandon/power loss, alert for a different temp does not quiet a preemie, mismatched search does not refresh member engagement. Prior same day: comment audit only - registry/children/counter F166, defined-settings builder caveats, relationship placeholders, TOC. Prior Dec 30, 2026 (Gary): tile name/value-format/unit defined settings - WHAT_MAX_SETTINGS 32->48. Prior Dec 29, 2026 (Gary): FA/FB defined-setting scheme slice 1 (app builder, FA definition replies paced, FB set/get/reply, FB01 broadcast value stream bindable via link entry, NA/error sentinels). Prior Dec 28, 2026 (Gary): 15+ abilities count validation; reset-ritual 10 s re-press window starts on release, not hold start (Gary, Dec 28, 2026). Active WHAT library. Attempt binding: live engagement holds heardTempID/heardReplaceIntent, alert never rolls back; every preemie keeps tempID across cycles; CHILD_MONITOR state-name pointer arch-safe; proof duplicate suppression; allow/offer ignore prints; confirm reject prints naming failed gate, duplicate-accept print + scratch refresh, validated JOIN_COMPLETE late-accept while searching same attempt; TX failure handling (retry only CCA-busy, error print, never advance past pend, sequence-byte callback identity), census duplicate suppression, press refusal print (Dec 15, 2026); cooldown breathing green, freshness = engagement live + deeper breathing to off; retransmit: repeat only if live children, hash-deduped, original source preserved; broadcast gate widened Dec 16, 2026 (any member broadcast repeats, no lineage gate - bridge census/Virtual Output cross hops), directed stays subtree-gated; child offers never repeat (Gary Dec 8 hard rule, restored Dec 17); slim 16-bit rolling counter block F166 appended to originated packets that fit, epoch-persisted, duplicate/stale freshness at receiver (Dec 17, 2026); allow-engage offers + CSMA backoff/repeat delay; security key epoch/wrapped distribution/signed allow/adoption/abandon/private re-address (Dec 17, 2026); signed-allow wiring fix - signing helper was on alert packet, allow itself now signed (Dec 18, 2026); blue/green linger fix - stale allow flag cleared on birth stand-down (incl. NEW_CHILD_REQ), newborn commit, and PRE_NET_ALIVE entry, so NET_ALIVE cannot re-engage a finished attempt (Dec 18, 2026); eviction-delay fix - hijack slot flag set unconditionally on alert, outside the !childUnproven guard (Dec 18, 2026); freshness delivery - unchanged link matches still call the match routine with the standing value so receiver timeouts refresh (Gary, Dec 22, 2026); REPLY output-state decoders (PWM/DIG/FET) registered for link-table gating (Dec 22, 2026); directed WHOAMI ask for apps - WHAT_AskWhoami + reply routine (Gary, Dec 23, 2026); packet builder + transmit length guard for ALL software (Gary, Dec 23, 2026 - hand-packed overflow caught on DisplayMini); signed clear of a lost child slot (challenge/nonce/proof under security key, F26A-F26C) + missed-key resync on demand (F26D), registry seats 36->44 (34 base + 4 clear/resync + 4 FullLink overflowed 36) (Gary, Dec 26, 2026); parent-press gate on signed clear (press within 30 s, status byte in F26B reply _0C) + registry seats 44->56, 42 used, 14 spare (Gary, Dec 26, 2026); reusable registry slot found by ID not index 11 - inserted clear handlers had shifted GET_CLEAR_CHALLENGE into the reusable slot and the join machine overwrote it, signed clear never dispatched (bench catch Dec 26, 2026); duplicate command values resolved (Gary, Dec 26, 2026); command/endpoint redesign - low nibble = ability, 7x physical cmd / 8x physical reply / Ax virtual cmd / Bx virtual reply, channel byte 1-254, per-channel no masks, generic family decoder, registry 56->96 for 44 family seats (Gary, Dec 28, 2026); endpoint-command ruling - link entry = entry#/endpoint-command/endpoint-index 1-254/source/stream-command/channel/flags, tile AA/index, FET_LOW3 76/3, RGB1/aura 75/1, space bits (tiles 0x41..) removed, CMD_PHYS_/RPLY_PHYS_/CMD_VIRT_/RPLY_VIRT_ names, SET/REPLY_LINK_ENTRY_0C, GET_LINK_ENTRY_04, EEPROM entry 8 bytes at 0x200 with old tables cleared stale (Gary, Dec 28, 2026); relationship categories - WHAT_ADULT_CHILD replaces WHAT_PART_TIME, WHAT_HOUSE_GUEST placeholder replaces WHAT_TEMPORARY, whole-byte values comment fix, defines/comments only, no behavior change (Gary, Dec 28, 2026).
#include <Arduino.h>   // (Library conversion, Dec 9, 2026: a sketch .ino gets Arduino.h prepended by the builder; a library .cpp does not, so the library's main header includes it explicitly.)

// ***************************
// TableOfContents:
// TOC Monitor switches
// TOC Identity panel
// TOC Identity state
// TOC Light colors
// TOC Network states
// TOC Mailbox
// TOC Joining state
// TOC Child record
// TOC Network
// TOC Heartbeat and lost timing
// TOC Packet
// TOC Queues
// TOC Message registry
// TOC Message type
// TOC App message registry
// TOC Monitor tap
// TOC Device traits (never parent / never allow)
// TOC Preemie reset request
// TOC Abandon gesture helper
// TOC Link configuration
// TOC Link table
// TOC Link match callback
// TOC Set identity panel
// TOC Abilities builder
// TOC Named support builder
// TOC Defined settings builder
// LIBRARY HOLDS THE TABLE, APP CONTROLS THE SIZE (Gary, Dec 12,
// 2026 evening - supersedes the morning app-owned-table reading):
// the app declares static storage and hands pointer+count to
// WHAT_SetLinkTable() before WHAT_begin(); the library owns the
// mechanism - EEPROM load/store with header checksum, SET/GET/REPLY,
// scan/decode, add/remove/has. The app owns the meaning through one
// match callback and a SET-validation callback. Information stays
// broadcast; a follower acts only on its own explicit entries.
// Vocabulary (Gary, Jan 2, 2027): Information has a source and
// followers. Configuration has a destination.
#define NUM_OUTPUTS 3   // Legacy physical-output bank size (limit to 8). WHAT role: these endpoints are followers when a link entry names a source.
#define NUM_INPUTS  3   // Legacy physical-input bank size (limit to 8). The pins are inputs; their broadcast values are sources followers may follow.
#define WHAT_MAX_ENDPOINT_INDEX 254
#define WHAT_MAX_FOLLOWER_ENDPOINTS WHAT_MAX_ENDPOINT_INDEX
#define WHAT_MAX_OUTPUT_ENDPOINTS WHAT_MAX_ENDPOINT_INDEX   // Legacy name, kept for compatibility.  // Max endpoint INDEX (Gary, Dec 28, 2026 endpoint-command ruling): index 1-254, 0 = none, 255 reserved. Identity is the pair (endpoint-command, endpoint-index) - see the Naming dictionary in WHAT_Command.h.
// Endpoint identity (Gary, Dec 28, 2026): the endpoint-COMMAND names
// the family, the endpoint-index names the one: tile =
// CMD_VIRT_DISP_04/index, FET_LOW 3 = CMD_PHYS_FET_LOW_04/3, RGB 1 /
// aura = CMD_PHYS_RGB_05/1. The 26122802 space bits (top2 space /
// low6 index, tiles 0x41..) are REMOVED - no overlap left to arbitrate,
// and the old 0xFF blank-vs-Expansion2-index-63 scorpion dies with them:
// blank is source 0xFFFF, and index 255 is simply reserved.
#define LINK_REPLY_SPACING_MS 40   // PACED REPLIES: one piece every 40 ms (link dump, identity replies, wireless squawk).
#define LINK_DUMP_JITTER_MS 150     // BROADCAST REPLY STAGGER: a unit delays (its address % 16) x this before answering a broadcast ask, so replies from many units do not collide.
#define LINK_ENTRY_FLAG_TOGGLE 0x01   // On a source change, drive the follower to its followed state (off <-> last adopted level); duplicates cannot double-flip.
#define LINK_ENTRY_FLAG_VALUE 0x02    // RETIRED Dec 28, 2026: named command seen = 100, INVERT flag = Turn Off; no stored value. Kept so old entries decode; new writers never set it.
#define LINK_ENTRY_FLAG_INVERT 0x04   // Follow mode: follow inverted, where dispatch supports it.
#define LINK_ENTRY_FLAG_FULLLINK 0x08 // Origin marker: written by the app FullLink routine.
// EEPROM layout: legacy table area at 0x74 (114 bytes, retired),
// whoami at 0xE6..0x100, rolling counter at 0x1F0, security key at
// 0x1F5 - all UNMOVED. The endpoint-command entry is 8 stored bytes,
// so 32 entries + header = 264 bytes: at the old 0x101 that would run
// over the counter/security blocks and past the old 512-byte ESP32
// emulation, so the table moved to 0x200 (0x200..0x307) and the ESP32
// emulation grew to 1024. Old-format tables (L2/L3, incl. the 26122802
// space-bit entries at 0x101) are NOT migrated - their endpoint byte
// cannot name an endpoint-command without guessing the app's meaning -
// they clear stale at first boot of this build and the configurator
// re-follows. Identity/whoami/counter/security are untouched by the move.
#define WHAT_EEPROM_LINK_LEGACY_LOCATION 0x74
#define WHAT_EEPROM_LINK_LOCATION 0x200
#define WHAT_EEPROM_LINK_RESERVED_BYTES 114
#define WHAT_LINK_ENTRY_STORED_BYTES 8   // endpointCommand, endpointIndex, source(2 LE), stream command(2 LE), channel, flags.
#define WHAT_LINK_HEADER_BYTES 8   // magic(2) version(1) storedCount(1) capacity(1) reserved(1) CRC16(2, written last)
#define WHAT_LINK_MAX_ENTRIES 32   // Cap for now (Gary, Dec 12, 2026) - raise deliberately.
#if defined(ARDUINO_ARCH_ESP32)
#define WHAT_EEPROM_SIZE_BYTES 1024   // Emulation size WHAT_begin() requests (grew 512 -> 1024 Dec 28, 2026 for the 8-byte entry table at 0x200).
#elif defined(E2END)
#define WHAT_EEPROM_SIZE_BYTES (E2END + 1)
#else
#define WHAT_EEPROM_SIZE_BYTES 1024
#endif
#ifndef APP_LINK_EEPROM_LOCATION
#define APP_LINK_EEPROM_LOCATION WHAT_EEPROM_LINK_LOCATION
#endif
#ifdef APP_LINK_ENTRIES
#if APP_LINK_ENTRIES > WHAT_LINK_MAX_ENTRIES
#error WHAT link table capped at 32 entries for now - raise deliberately, check Nano RAM/EEPROM first
#endif
#if (APP_LINK_EEPROM_LOCATION + WHAT_LINK_HEADER_BYTES + APP_LINK_ENTRIES * WHAT_LINK_ENTRY_STORED_BYTES) > WHAT_EEPROM_SIZE_BYTES
#error WHAT link table overflows EEPROM at this size/location
#endif
#if defined(__AVR__) && (APP_LINK_ENTRIES > 16)
#pragma message("WHAT link table >16 entries: 10B RAM + 8B EEPROM per entry; Nano stack headroom gets tight - check globals left for locals")
#endif
#endif

// TOC Link table
struct WHAT_LinkEntry
{
  // No default member initializers: they cost a RAM template copy of
  // the whole table. The library initializes every entry at load.
  uint8_t endpointCommand;  // Identity family of the follower endpoint (Gary, Dec 28, 2026): the CMD_ of its family - CMD_VIRT_DISP_04 tile, CMD_PHYS_FET_LOW_04, CMD_PHYS_RGB_05 aura. 0 = blank entry. Greater than 0xEF would be an escape this 1-byte field cannot store yet - invalid, never truncated.
  uint8_t endpointIndex;    // Which one of that family, 1-254 (0 = none, 255 reserved).
  uint16_t source;     // The source address this follower follows. 0xFFFF = blank entry. 0xFFFE = any source.
  uint16_t command;    // The source stream-command followed, EXACT match, no wildcard (e.g. CMD_PHYS_PWM_04, CMD_VIRT_RGB_05, RPLY_PHYS_RGB_05).
  uint8_t channel;     // Which of the source's channels this endpoint follows, 1-254.
  uint8_t flags;       // LINK_ENTRY_FLAG_*.
  uint8_t lastValue;   // RAM only: last 0-100 value heard (change detection), 0xFF = none yet.
};
// TOC Link match callback
// One callback for every table match: the decoder scans the ENTIRE
// table, last change wins, value is uint16_t (RGB565 color, 0-100
// percent, tmptr whole degrees all fit). Toggle entries deliver a
// followed state, never a bare flip.
// Match/validate receive the endpoint pair first (Dec 28, 2026):
// endpoint-command + endpoint-index, then source, stream-command,
// channel - the entry's own field order, so an app never has to
// re-derive identity from the stream it happened to hear.
typedef void (*WHAT_LinkMatchRoutine)(uint8_t _entry, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source,
                                      uint16_t _command, uint8_t _channel, uint16_t _value, uint8_t _flags);
typedef bool (*WHAT_LinkValidateRoutine)(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags);
// Hand over storage+size before WHAT_begin(). Count 0 (pointer may be
// NULL) is a deliberate empty table - a valid range-extender node.
// Never calling this is the forgot-to-hand-over case: boot print,
// no actuation, fail safe.
void WHAT_SetLinkTable(WHAT_LinkEntry *_entries, uint8_t _count);
void WHAT_SetLinkMatchRoutine(WHAT_LinkMatchRoutine _routine);
void WHAT_SetLinkValidateRoutine(WHAT_LinkValidateRoutine _routine);
uint8_t WHAT_LinkTableCount(void);
const WHAT_LinkEntry *WHAT_LinkEntryAt(uint8_t _entry);
bool WHAT_LinkHas(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel);
bool WHAT_LinkAdd(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags);
bool WHAT_LinkRemove(uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel);
bool WHAT_LinkFollowsSource(uint16_t _source);
bool WHAT_LinkPeerLinked(uint16_t _source);   // Legacy name wrapper.
bool WHAT_LinkHasBlankEntry(void);
uint8_t WHAT_LinkFirstBlankEntry(void);
bool WHAT_LinkClearSource(uint16_t _source);
bool WHAT_LinkClearPeer(uint16_t _source);   // Legacy name wrapper.
bool WHAT_LinkFillFromSource(uint16_t _source);
bool WHAT_LinkFillFromPeer(uint16_t _source);   // Legacy name wrapper.
void Tx_SET_LINK_ENTRY_0C(uint16_t _destination, uint8_t _entry, uint8_t _endpointCommand, uint8_t _endpointIndex, uint16_t _source, uint16_t _command, uint8_t _channel, uint8_t _flags);
void Tx_GET_LINK_ENTRY_04(uint16_t _destination, uint8_t _selector);

// TOC Link IO
// TOC Packet address map
// ***************************
// This revision requires library to set BBREG2 or it will not work. 

//#include "z_WHAT.h"  // Wireless zigbee communications.
//WHAT_begin(bool *_network_button, uint8_t *_network_light); // WHAT.ino -  Configures and autoaddresses Wireless Home Automation and Telemetry
//Loop_WHAT(void) // WHAT.ino -  Monitors and communicates for Wireless Home Automation and Telemetry
/* Define these in the main program: */
//#define WHAT_CHIP_SELECT 7   // Hardware chip select pin
//Mrf24j mrf(WHAT_CHIP_SELECT);
//WHAT_Packet WHAT_Tx_Packet;  // Make a temporary transmit packet
/* Define these in the main program: */

//#define WHAT_CHIP_SELECT ZIGBEE_CS   // Hardware chip select pin
#define EEPROM_WHAT_LOCATION 0x6 // redefine if this EEPROM address is used by other routines.
#ifndef USED_EEPROM_VALUE
#define USED_EEPROM_VALUE 0x80   // (Library conversion, Dec 9, 2026: the app defines this EEPROM token in its .ino, before including this header - but a sketch's defines cannot reach a separately compiled library .cpp, so the library carries the current apps' token (0x80) as the default. The app define still governs the app's own translation unit.)
#endif
//#define EEPROM_WHAT_SHOW_VALUES true // At the end of reading and writing, this prints all EEPROM values to the monitor.
#define AUTO_ADDRESSING true    // If this is commented out, auto-addressing is disabled.
// Serial monitor switches for the WHAT infrastructure prints - commented out in the
// WHAT_RemoteControl build (Gary's call, carried over from the Nov 24, 2026 quieting
// of this folder) so the application's own serial output is not buried. The
// WHAT_Remote folder's copies keep these ON for bench work. The adopted base's
// infrastructure prints are gated under these switches in this folder's copies.
// TOC Monitor switches
//#define RX_MONITOR true     // If this is uncommented, recieved messages will be displayed on the serial monitor.
//#define TX_MONITOR true     // If this is uncommented, recieved messages will be displayed on the serial monitor.
//#define RETRANSMIT true     // This will quickly allow/prevent retransmission of messages (based on criteria).
//#define CHILD_MONITOR true // State-name pointer fixed Dec 15, 2026 (pgm_read_word truncated on C6) - safe to enable for bench story   // Gives serial monitor text during linking process. ON in the shipped build (Nov 30, 2026, Gary): the bench logs must tell the story on their own - he should not have to remember to enable it. DIALED OFF (Dec 8, 2026, Gary): Silver needs the room - verification rides the bridge TAP log (the wire itself), and every unit squawks its whoami + abilities once at power-on.
//#define CHILD_VERBOSE true   // SIZE (Nov 29, 2026): the diagnostic half of the child narrative (boot identity table, EEPROM prints, PAN echoes, parent-chosen table). Split out so the story half fits the Nano with the other monitors on; works with or without CHILD_MONITOR. ON in the shipped build (Nov 30, 2026, Gary): the boot census and the parent-chosen line have cracked two bench mysteries - they ship on too. DIALED OFF (Dec 8, 2026, Gary): with CHILD_MONITOR - the boot squawk carries the identity the boot census used to print.
//#define PROOF_MONITOR true   // RETURN PROOF (Nov 29, 2026): serial narrative for the return-proof exchange only (challenge sent / answered / accepted / failed / rejected / resigning). The proof code prints when CHILD_MONITOR or PROOF_MONITOR is on, so a bench build can watch proofs with PROOF_MONITOR alone. (Nov 30, 2026: the integer-math build removed the float library, so the proof narrative now fits alongside CHILD_MONITOR and LINK_MONITOR too - 29,396 bytes measured; this switch is a focus choice, not a size necessity.)
//#define LINK_MONITOR 1   // PRODUCTION OFF (Gary, Dec 14, 2026): diagnostic link narrative; uncomment for bench story.   // LINK TABLE IN THE BASE (Nov 30, 2026): the link-table narrative (dispatch changes, SET/GET/REPLY, forget notices). Moved here from z_WHAT_FullLink.h with the table itself; on in this folder - comment out for a production build. DIALED OFF (rebuild step 2b, Dec 8, 2026): its narration prints cost ~956 bytes and identity needs the room - the link table itself is unaffected, and CHILD_MONITOR still tells the bench story.
//#define IDENTITY_MONITOR true  // Identity (Dec 1, 2026): GET_IDENTITY asks received and the abilities / whoami replies this node sends. Dial in for: census and naming work.
//#define LINK_VERBOSE 1   // The link-table dumps (staging arrivals, entry listings). Works with or without LINK_MONITOR.
//#define DX_ONLY true        // Gives more detailed information about raw recieved messages.
//#define MATCH_MONITOR true  // PROPOSED (Nov 25, 2026): per-message match confirmations (pan / destination / MID match and compare lines). Off at Gary's request for a cleaner serial log; the raw packet dump (DX_ONLY) and the join narrative (CHILD_MONITOR) stay on.

// TOC Identity panel
// IDENTITY PANEL (Dec 1, 2026, Gary's design): this folder's WHOAMI name and ability
// counts - the whole identity a configurator can ask for, in one visible place. Each
// app folder carries its OWN panel in its own z_WHAT.h: set the name and the counts
// to what THIS board actually is. Declare what the board has, not what the code could
// do - identity is self-declared, and a configurator trusts it exactly like the name.
// Counts above 15 saturate at 15 ("15 or more", Gary Dec 28, 2026)
// when the word is composed: 15 on the wire is the 15+ sentinel, and
// link validation then accepts endpoint indexes past 15 for the app
// to handle or reject (a count under 15 rejects past itself).
// (Library conversion, Dec 9, 2026, Gary's direction: the identity panel - the
// WHOAMI name and the WHAT_COUNT_* counts - moved to the app, because the counts
// describe that app's hardware. CORRECTION Dec 10, 2026, bench-found: a sketch's
// defines cannot reach the library's separately compiled .cpp, so a panel defined
// only in the .ino never reached WHAT_LoadWhoami - the C6 squawked the library
// default name instead of its own. The panel is therefore handed over at RUNTIME:
// the app calls WHAT_SetIdentityPanel(...) in setup(), before WHAT_begin(). The
// #ifndef defaults below remain the fallback for an app that never calls it.)
#ifndef WHAT_WHOAMI
#define WHAT_WHOAMI        "WHAT Generic IO"   // Factory name, max 24 characters. A configurator can rename this node in the field (SET_WHOAMI_03); the EEPROM name then wins at boot and this stays the factory default it falls back to.
#endif
#ifndef WHAT_COUNT_TMPTR
#define WHAT_COUNT_TMPTR    1
#endif
#ifndef WHAT_COUNT_AI
#define WHAT_COUNT_AI      3
#endif
#ifndef WHAT_COUNT_DI
#define WHAT_COUNT_DI      3
#endif
#ifndef WHAT_COUNT_DO
#define WHAT_COUNT_DO      3
#endif
#ifndef WHAT_COUNT_LED
#define WHAT_COUNT_LED     0
#endif
#ifndef WHAT_COUNT_RGB
#define WHAT_COUNT_RGB     1
#endif
#ifndef WHAT_COUNT_FET_LOW
#define WHAT_COUNT_FET_LOW 3
#endif
#ifndef WHAT_COUNT_FET_HI
#define WHAT_COUNT_FET_HI  0
#endif
#ifndef WHAT_COUNT_TRIAC
#define WHAT_COUNT_TRIAC   0
#endif
#ifndef WHAT_COUNT_PWM
#define WHAT_COUNT_PWM     0
#endif
#ifndef WHAT_COUNT_DISP
#define WHAT_COUNT_DISP    0
#endif
// The factory name as a flash string, composed from the panel (the base serves THIS,
// or the EEPROM name when one is set). The length check enforces the 24-character cap
// at compile time: a longer name simply does not build.
const char WHAT_WHOAMI_DEFAULT[] PROGMEM = WHAT_WHOAMI;
typedef char WHAT_WHOAMI_length_check[(sizeof(WHAT_WHOAMI_DEFAULT) <= 25) ? 1 : -1];
// The abilities word, composed at compile time from the counts above and the Ability
// dictionary positions (z_WHAT_Command.h). This node: 13 33 01 30 00 00 00 00.
#define WHAT_WHOAMI_MAGIC1 0x57   // 'W' - guards the EEPROM whoami block (at EEPROM_WHOAMI_LOCATION, z_WHAT.ino): EEPROM written before the block existed has no magic, and the node falls back to its factory name instead of a garbage one.
#define WHAT_WHOAMI_MAGIC2 0x31   // '1' - whoami block layout version 1.
#define WHAT_ABILITY_WORD  ( WHAT_ABILITY_NIBBLE(ABILITY_TMPTR, WHAT_COUNT_TMPTR) | WHAT_ABILITY_NIBBLE(ABILITY_AI, WHAT_COUNT_AI) | WHAT_ABILITY_NIBBLE(ABILITY_DI, WHAT_COUNT_DI) | WHAT_ABILITY_NIBBLE(ABILITY_DO, WHAT_COUNT_DO) | WHAT_ABILITY_NIBBLE(ABILITY_LED, WHAT_COUNT_LED) | WHAT_ABILITY_NIBBLE(ABILITY_RGB, WHAT_COUNT_RGB) | WHAT_ABILITY_NIBBLE(ABILITY_FET_LOW, WHAT_COUNT_FET_LOW) | WHAT_ABILITY_NIBBLE(ABILITY_FET_HI, WHAT_COUNT_FET_HI) | WHAT_ABILITY_NIBBLE(ABILITY_TRIAC, WHAT_COUNT_TRIAC) | WHAT_ABILITY_NIBBLE(ABILITY_PWM, WHAT_COUNT_PWM) | WHAT_ABILITY_NIBBLE(ABILITY_DISP, WHAT_COUNT_DISP) )


#ifdef ARDUINO_ARCH_AVR
#include <mrf24j_G.h> // *****************  trying to remove this from the final project. (Dec 10, 2026: AVR only - the ESP32-C6 build has no MRF24J40 and no mrf object; the radio seam in WHAT_Radio.h is what the base talks to.)
#endif
#include "WHAT_Command.h"


/*
 * Allows Zigbee communications.
 * Easy message reception can be handled through a registration process.
 *  RegisterZIGMessage (uint16_t PANID_Mask, uint16_t PANID_Value, uint16_t Dest_Mask, uint16_t Dest_Value, uint16_t Source_Mask, uint16_t Source_Value, void(*callback)(ZIG_Packet))
 *  the "callback" is the function that is called when the specified message arrives. 

 * I pulled the useful information from the mrf24jmodule library into this file.
 * Without needing the library, this file initializes the mrf24j module, and will establish "WHAT" communications
 * including:
 *    - Network creation
 *    - Joining to network (with auto-addressing)
 *    - child/parent protocols
 *    - MessageID registration, monitoring, reception and callback.

*/


// * EXAMPLE Button/Light Interface Routine.
// *  A version of this should be placed in your MAIN program.
// *  The networking architecture requires that the user physically accept
// *  the addition of new devices, which gives a semblance of security.
// *  
//void Loop_Network_Button_Light(void)    // checks the RAW button reserved for networking, and outputs the light state.
//{
//  /*  This does not make sense at first, however by operating the network button and light
//   *   through variables, the Zigbee is passed a pointer to the variables, and the actual 
//   *   state of the light and button can be either hardwired, on a touchscreen, or even 
//   *   completely remote through the Zigbee connection!  The variables are the virtual state
//   *   of the input and output no matter what form that I/O takes.
//
//   */
//  static uint8_t _LastNetworkLight = 255;   // initialize the value as invalid so it will get the initial color updated.
//  
//  //WHAT_NetworkButton = digitalRead(b_BUTTON_PIN);   // Read the state of the button designated for networking, and put it in the holding variable.
//  btn_NETWORK();
//
//  //digitalWrite(b_BUTTON_LIGHT_PIN,WHAT_NetworkLight); //make the physical light reflect the state of the network light value.
//
//   if(_st_lastNetworkStateColor != gblMailbox.networkStateColor )
//   {
//     _st_lastNetworkStateColor = gblMailbox.networkStateColor;
//     switch(gblMailbox.networkStateColor)
//     {
//       case WHAT_LIGHT_OFF:
//         digitalWrite(b_RED_RGB_PIN,HIGH);   //Light off.
//         digitalWrite(b_GREEN_RGB_PIN,HIGH); 
//         digitalWrite(b_BLUE_RGB_PIN,HIGH);
//         // Show_btn_NETWORK(/*Color of the button*/ILI9341_DARKGREY, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ "Network",/*line2 Text*/ "  OFF   ");
//         break;
      
//      case WHAT_LIGHT_RED:
//         digitalWrite(b_RED_RGB_PIN,LOW);    // Red light.
//         digitalWrite(b_GREEN_RGB_PIN,HIGH); 
//         digitalWrite(b_BLUE_RGB_PIN,HIGH);
// //        Show_btn_NETWORK(/*Color of the button*/ILI9341_RED, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ "Network",/*line2 Text*/ "FAILED");
//         break;
 
//     case WHAT_LIGHT_GREEN:
//         digitalWrite(b_RED_RGB_PIN,HIGH);  //Light Green
//         digitalWrite(b_GREEN_RGB_PIN,LOW); 
//         digitalWrite(b_BLUE_RGB_PIN,HIGH);
//         // Show_btn_NETWORK(/*Color of the button*/ILI9341_DARK_RED, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ "Network",/*line2 Text*/ "PENDING");
//         break;
 
//     case WHAT_LIGHT_BLUE:
//         digitalWrite(b_RED_RGB_PIN,HIGH);  //Light Blue
//         digitalWrite(b_GREEN_RGB_PIN,HIGH); 
//         digitalWrite(b_BLUE_RGB_PIN,LOW);
//         // Show_btn_NETWORK(/*Color of the button*/ILI9341_DARK_RED, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ "Network",/*line2 Text*/ "PENDING");
//         break;
         
//      default:
//         Serial.print("Invalid Light State : 0x");Serial.println(gblMailbox.networkStateColor,HEX);
//         gblMailbox.networkStateColor = WHAT_LIGHT_OFF;
//         break;   
//     }
//     Show_btn_NETWORK(/*Color of the button*/ILI9341_DARKGREEN, /*Color of the text*/ILI9341_BLACK, /*line1 Text*/ " Online ",/*line2 Text*/ String(gblNetwork.panID));
//         break;


#include <SPI.h>
#include "WHAT_Command.h" //All command data bytes used with WHAT
// (Library conversion, Dec 9, 2026: the z_mrf24j_Registers.h include that stood here is
// gone - nothing outside the radio driver reads the MRF register map, and that header
// now lives with the driver in src/radio/, which includes it itself.)

//  **********************   Network Button and lights   **********************  //
//#define NETWORK_LIGHT  A5
//#define NETWORK_BUTTON A4

// TOC Light colors
enum WHAT_LedColor{
  WHAT_LIGHT_OFF,
  WHAT_LIGHT_RED,
  WHAT_LIGHT_GREEN,
  WHAT_LIGHT_BLUE,
  WHAT_LIGHT_WHITE,   // PROPOSED (Nov 25, 2026): all three channels on. A preemie that powered on with its network button held shows steady WHITE while searching - "I am available to replace a missing unit."
  WHAT_LIGHT_YELLOW  // RETURN PROOF (Nov 29, 2026): red + green. The Amber alert (Gary, Nov 28, 2026): the parent of a lost child blinks YELLOW, changed from RED so a lost child reads as a warning rather than a failure. Appended at the END of this enum - existing values must never move.
};

// TOC Network states
enum WHAT_State{

  WHAT_STARTUP,
  WHAT_PRE_INVALID,
  CHECK_PREEMIE_RESET,
  WHAT_RESET_PREMIE_INITIATED,
  WHAT_RESET_PREMIE_PENDING,
  WHAT_RESET_PREMIE_AWAITING_ACTIVATION,

  WHAT_PREEMIE_RESTORED,
  WHAT_PRE_PREEMIE_NETWORK_SEARCH,  // Looking to see if a network is seen.
  WHAT_PREEMIE_NETWORK_SEARCH,    // Looking to see if a network is seen.
  WHAT_NETWORK_SEEN,      // An existing network is seen, but no actions have been taken to join it yet.
  WHAT_NETWORK_SEEN_WAIT, // Preemie sees an existing network, and is collecting offered child addresses while waiting for net button press.
  WHAT_NETWORK_CREATING,  // Solid BLUE light while creating the network.
  WHAT_NETWORK_CREATED,   // This device created the network and is the Master Parent Node 0000
  WHAT_PRE_NETWORK_ALLOW_PREEMIE_04,
  WHAT_NETWORK_JOINING,   // This device is joining the network.
  WHAT_PRE_NETWORK_ABORT,
  WHAT_NETWORK_ABORT,
  WHAT_PRE_CONFIRM_NEW_CHILD,
  WHAT_CONFIRM_NEW_CHILD,    
  WHAT_NEW_CHILD_CONFIRMED,


  /*When a device is a part of a network: */
  WHAT_PRE_NEW_CHILD_REQ,
  WHAT_NEW_CHILD_REQ,     // A device is asking to be a child of this device.
  WHAT_NEW_CHILD_ALLOWED, // A device is asking to be a child of this device.
  WHAT_PRE_NEW_CHILD_OFFER, // Sending an offered child address.
  WHAT_NEW_CHILD_OFFER,

   /*Forming Network values */
  WHAT_PRE_NEW_NETWORK_ACK,
 WHAT_NETWORK_NONE,      // Network has timed out.
  WHAT_PRE_NETWORK_ERROR,
  WHAT_NETWORK_ERROR,     // Network Connection Error
  WHAT_NETWORK_ERROR_WAIT,  // Holds the light blinking red for a few seconds.
  WHAT_PRE_NET_ALIVE,
  WHAT_NET_ALIVE,         // A device is connected to an active network.
  WHAT_LINKING,         // This is only used if z_WHAT_FullLink.h is included.

  // PROPOSED (Nov 25, 2026): appended at the END of the enum so every existing
  // state's number - which Gary reads in the serial logs - stays unchanged.
  WHAT_REPLACE_INTENT_CHECK,        // A preemie powered on with its button held: validating the hold before declaring replacement intent.
  WHAT_RESET_PREMIE_AWAITING_CONFIRM  // A leaver has sent ABANDON_CHILD_05 and is waiting (bounded retries) for the parent's REPLY_ABANDON_CONFIRM_03 before wiping itself.

};

// Group: WHAT_Mailbox (instance gblMailbox) - the app <-> WHAT core interface.
// Only the application layer and the WHAT core touch these, each in one direction.
// TOC Mailbox
struct WHAT_Mailbox
{
  bool networkButton = 0;                    // App writes, WHAT reads: state of the physical or virtual network button.
  WHAT_State networkState = WHAT_STARTUP;    // WHAT writes, app may display: current network status.
  WHAT_LedColor networkStateColor = WHAT_LIGHT_OFF; // WHAT writes, app renders: network light color (RGB pins, or a screen section).
  uint8_t networkStateBrightness = 255; // WHAT writes, app renders: lamp brightness 0..255 (255 = full). COOLDOWN BREATHING (Gary, Dec 16, 2026): join cooldown breathes dim green through this field; every other pattern holds 255. Apps scale their lamp level by it.
  bool childLost = false;                    // WHAT writes, app may display: PROPOSED (Nov 25, 2026) - at least one of this device's children has been silent past WHAT_CHILD_LOST_MS. The core blinks the network light YELLOW (the Amber alert, Gary Nov 28, 2026 - RED before Nov 29, 2026) while this is set; an app with a richer display may show more.
  uint16_t childLostAddress = 0xFFFF;        // WHAT writes, app may display: PROPOSED (Nov 25, 2026) - the indicated lost child (a trunk child outranks fill children, then the longest-lost). This is the address a replacement offer carries if a replacement preemie is accepted; the indication itself authorizes nothing (Gary's ruling, Nov 25, 2026 - there is no button-erase).
  bool parentLost = false;                    // WHAT writes, app may display: SILVER (Dec 3, 2026) - my parent has been silent past WHAT_PARENT_LOST_MS, or its address is heard again but unproven. The core blinks the network light WHITE (the Silver alert) while this is set, outranking Amber: a lost parent is the more detrimental loss (Gary, Dec 3, 2026), and the blinking unit points at where the problem is.
};
extern WHAT_Mailbox gblMailbox;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT.cpp.)

//  **********************   Network Button and lights   **********************  //
// Relationship types of children (given to parent in ACCEPT_PARENT_06):
// Relationship byte is stored by the parent, never validated or
// acted on today; only WHAT_PERMANENT is ever sent by join (the
// Jan 1, 2027 never-parent trait is local behavior, not yet declared
// on the wire).
// these values are WHOLE-BYTE categories - compare the whole byte, do
// not split it into nibbles. (An earlier comment claimed upper nibble =
// relationship, lower nibble = confirm/deny; that was wrong -
// WHAT_PERMANENT 0x41 and WHAT_LEASE 0x40 would collide in the upper
// nibble. Fixed Dec 28, 2026, before any value but PERMANENT ever rode
// the wire.) These are wire values, NOT commands - they lived in
// WHAT_Command.h where 0x30/0x40 collided with
// LOCAL_TIME01_05/WAKE_TIME_00_05; moved here Dec 26, 2026, values
// unchanged (WHAT_PERMANENT 0x41 is what has always ridden the wire).
#define WHAT_PERMANENT 0x41  // The intent is for this device to be a permanent member of this network.
#define WHAT_HOUSE_GUEST 0x20  // PLACEHOLDER ONLY (Gary, Dec 28, 2026) - not implemented, no device may declare it yet. Takes the retired WHAT_TEMPORARY seat. Vision: a car device with driveway-gate / garage-door buttons that comes and goes, may be gone for days and always return, may leave and return past a leaf that must pass its messages on, and sleeps in the driveway checking in occasionally. The semantics (sleep/check-in, passing messages past a leaf) are not designed yet - another device type may be needed for that.
#define WHAT_ADULT_CHILD 0x30  // Category defined Dec 28, 2026 (Gary), replacing the retired WHAT_PART_TIME seat. Jan 1, 2027: the never-parent half is implemented as a device trait (WHAT_TRAITS_ADULT_CHILD below - never founds, never offers, never arms replacement; its button may still allow, since allowing only wakes other members to offer). Still NOT built: join sends WHAT_PERMANENT, absence is not yet excused by the parent (Amber still fires), latchkey-on-return and security-key update on re-join are unbuilt. Full semantics when built: gets an address, can never be a parent, comes and goes without announcing, absence excused (no Amber), latchkey verified on return, security key updated if changed on re-join.
#define WHAT_LEASE     0x40  // PLACEHOLDER ONLY - not implemented or used anywhere; vision: device comes/goes and must renew a lease periodically.
// Queue depths (Dec 12, 2026 readback-under-traffic catch): depth 3 was
// Nano RAM thrift. Both rings overwrite silently when full and RX_WHAT
// drains one packet per loop, so a burst (link dump replies inside color
// traffic) could lap the consumer and vanish with no trace - the
// configurator readback failed under what Gary rightly called LIGHT
// traffic. The C6 has RAM to spare: 16 deep there, Nano keeps 3.
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ARDUINO_ESP32C6_DEV)
#define TX_BUFFER_DEPTH 16
#define RX_BUFFER_DEPTH 16
#else
#define TX_BUFFER_DEPTH 3 //This will have a dramatic effect on Dynamic memory, so try to keep it small.
#define RX_BUFFER_DEPTH 3 //This will have a dramatic effect on Dynamic memory, so try to keep it small.
#endif


#ifdef AUTO_ADDRESSING

#define ChildMaxIndex 15
#define WHAT_CLAIM_CHECK_MS 2000 // CLAIM CHECK (Nov 25, 2026 trunk; Nov 30, 2026 the guard): how long an offerer listens for a REPLY_ACKNOWLEDGE_03 after asking a candidate address to claim itself. Silence means the address is free to offer. SHORTENED 5000 -> 2000 (Nov 30, 2026, Gary): the preemie collects offers for only 5 s from the ALLOW, so a 5 s check landed the PROPOSE at/past the window's close and the join failed on the bench; a live holder answers a directed check within milliseconds (its registry sits parked on REQUEST_ACK), so 2 s keeps a wide margin and lands the offer ~2 s into the window.
#define _RQST_WAIT_TIME 60000 // (Library conversion, Dec 9, 2026: the new-child request wait. It lived as a #define inside WHAT_StateCheck in z_WHAT.ino, where sketch concatenation also made it visible to the FullLink ritual, which spends it on gblFullLink.linkTimer. It is declared here, with the base's other join timings, so both library files share the one value; WHAT.cpp keeps its historical mid-file define of the same value.)
#define WHAT_ATTEMPT_FRESH_MS 10000 // ATTEMPT BINDING (Dec 15, 2026): how long a heard search is protected from an alert rolling the binding back. Searches repeat every 2 s while the preemie is searching, so 10 s is five missed searches. The press itself no longer uses this clock (Gary, Dec 16, 2026: freshness = engagement live - the bound temp ID is trusted for the whole NetAlert window, because an alerted preemie stops searching and its stamp never refreshes).
#define WHAT_BIRTH_DEDUPE_MS 10000 // BIRTH ANNOUNCEMENT (Nov 30, 2026, Gary): a member with children re-transmits a birth once; copies of the same birth (the original plus other members' relays) arriving within this window do not trigger a second relay.
// Group: WHAT_Joining (instance gblJoining) - an offer in progress while a preemie joins.
// These only have meaning during joining; reset them together when a join ends or times out.
// TOC Joining state
struct WHAT_Joining
{
  uint16_t panID = 0xFF;          // PANID of the network being joined.
  uint16_t sourceAddress = 0xFF;  // Lowest new address offered.
  uint16_t parent = 0xFF;         // Parent offering that address.
  uint32_t latchkey = 0xFFFFFFFF; // Latchkey offered by the parent with the lowest offered address. (32-bit since STEP 1, Nov 24, 2026.)
  uint16_t tempID = 0xFFFF;       // STEP 1 (Nov 24, 2026): random per-attempt ID binding one join attempt - on a preemie, MY id, drawn once and kept across search cycles until join/found/abandon/power loss (Dec 31, 2026; re-rolling per cycle deadlocked against a member binding protected from the new temp), echoed back to me in the allow / offers / accept.
  uint16_t heardTempID = 0xFFFF;  // STEP 1 TIEBREAK (Nov 24, 2026): the temp ID of the preemie whose search (or alert) was last heard. Members echo THIS in their alert / allow / propose and check it against the accept; a searching preemie compares it against its own tempID to decide which of them founds a network.
  uint32_t heardTempIDAt = 0;     // ATTEMPT BINDING (Dec 15, 2026): millis() the bound search was heard (0 = no binding). Freshness = engagement live (Gary, Dec 16, 2026): while WHAT_NEW_CHILD_REQ is live the press trusts this binding however old the stamp; the stamp's remaining job is alert rollback protection inside WHAT_ATTEMPT_FRESH_MS. A live engagement's binding is not overwritten by a different temp ID, and an alert never rolls it back.
  uint16_t mismatchTempID = 0xFFFF; // STALE-BINDING REBIND (Dec 31, 2026, bridge COM7 never NetSeen): member-side candidate temp ID from searches that mismatch the live engagement binding. Three persistent searches carrying this same temp (same replacement flag, in any engagement state incl. offer) prove the bound attempt is dead - the preemie power-cycled or abandoned and drew a fresh temp - and the engagement rebinds to it, stands any dead offer down, re-alerts, and requires a fresh press. A single stray search never steals a binding; an alert never rolls it back.
  uint8_t mismatchCount = 0;        // Consecutive searches heard carrying mismatchTempID (search cadence ~2 s, so 3 = ~4 s of persistence).
  uint32_t mismatchAt = 0;          // millis() the current mismatch candidate was first heard; a candidate older than WHAT_ATTEMPT_FRESH_MS restarts the count.
  uint16_t cooldownTempID = 0xFFFF; // KEYED COOLDOWN (Dec 31, 2026, Gary bench: offer ignored temp D45D != mine 034B, bridge searching 44 s on PAN 125A while members 0000/0001 never alerted it): temp ID of the attempt whose failure armed the cooldown. Two preemies searched at once; members bound D45D, its offer/engagement ended, and the UNKEYED 30 s cooldown then ignored the bridge (034B) searches too. Temp IDs are kept across search cycles since Dec 31, so the Nov 27 reason for unkeyed (temp re-rolled every cycle, key never matched) no longer holds: cooldown now rests only the failed attempt, a different temp engages at once.
  uint32_t joinCooldownUntil = 0;        // JOIN COOLDOWN (Nov 27, 2026, Gary): millis() deadline of the post-attempt quiet window, 0 = none. Armed when a join engagement ends with no join; while it runs, WHAT_NET_ALIVE ignores preemie searches so the lamps rest between failed attempts; a heard allow clears it at once (a local press does not: the gate is only sampled when a search arrives, so the v2 press clause could never fire - removed the same day, Gary's call). KEYED since Dec 31, 2026 (see cooldownTempID above): only the failed attempt's temp ID rests; a different temp engages at once. (Nov 27, 2026 it was deliberately unkeyed because a preemie then drew a fresh temp ID on every return to searching, so a key could never match the next cycle; temp IDs are kept across cycles since Dec 31, 2026, so the keyed form is correct now.)
  uint32_t confirmNonce = 0;      // STEP 1 (Nov 24, 2026): preemie-side only - the nonce sent in ACCEPT_PARENT_06, against which the parent's NETWORK_JOIN_COMPLETE_03 proof is checked.
  uint16_t claimCandidate = 0xFFFF; // PROPOSED (Nov 25, 2026 as trunkCandidate): member-side - the address being claim-checked / offered in this join attempt (0xFFFF = none). (Nov 30, 2026: renamed when the guard extended the check from trunk candidates to every offered address.)
  uint16_t ackSourceAddress = 0xFFFF; // PROPOSED (Nov 25, 2026): source address of the most recent REPLY_ACKNOWLEDGE_03. (Founding ignores it; the claim check matches it against claimCandidate.)
  bool claimPending = false;   // PROPOSED (Nov 25, 2026 as trunkClaimPending): an ACK claim check is waiting out its silence window.
  bool claimPassed = false;    // PROPOSED (Nov 25, 2026 as trunkClaimPassed): the silence window expired with no reply - the address is free to offer.
  unsigned long claimDeadline = 0;    // PROPOSED (Nov 25, 2026 as trunkClaimDeadline): when the claim check's silence window ends (millis()-based, like the other timers).
  bool claimIsTrunk = false;        // THE GUARD (Nov 30, 2026): the candidate under claim check is a trunk rollover (a claimed trunk ends the offer - there is no next trunk) rather than a fill child (a claimed fill is skipped for the next candidate).
  uint8_t claimSlot = 0xFF;         // THE GUARD (Nov 30, 2026): the child-table slot the fill candidate under claim check was computed from - masked in claimSkipMask if the address turns out claimed.
  uint16_t claimSkipMask = 0;       // THE GUARD (Nov 30, 2026): bits of child-table slots already found claimed during THIS offer attempt; the fill scan skips them. Cleared when a new offer attempt begins.
  bool claimExhausted = false;      // THE GUARD (Nov 30, 2026): every fill candidate in this attempt was claimed - the offer state reads this and stands down.
  uint16_t birthChild = 0xFFFF;     // BIRTH ANNOUNCEMENT (Nov 30, 2026, Gary): the child address of a birth this member has yet to relay down its subtree (see WHAT_BirthRelayCheck).
  uint16_t birthSource = 0xFFFF;    // BIRTH ANNOUNCEMENT: the parent that announced the birth - a relay re-transmits under the ORIGINAL source, so the announcement stays the parent's own (and can still complete the newborn's commit if the original was missed).
  uint32_t birthProof = 0;          // BIRTH ANNOUNCEMENT: the birth's proof, carried verbatim into the relay.
  bool birthRelayPending = false;   // BIRTH ANNOUNCEMENT: a relay is owed on the next loop pass.
  uint16_t lastBirthChild = 0xFFFF; // BIRTH ANNOUNCEMENT: the child of the last birth this member actually relayed (dedupe, with lastBirthAt).
  unsigned long lastBirthAt = 0;    // BIRTH ANNOUNCEMENT: when that relay was sent (millis()).
  uint32_t successLampUntil = 0;    // SUCCESS INDICATION (Gary, Dec 10, 2026): millis() deadline for the solid-green success hold, latched at the join commit on both sides and enforced inside _Control_Net_Light so no state pattern can paint over it. The state-machine-only version never showed on the bench.
  bool replaceIntent = false;       // PROPOSED (Nov 25, 2026): PREEMIE side - this device powered on with its network button held, so its searches carry the replacement flag and its light shows WHITE. Cleared when it joins a network or founds one.
  bool heardReplaceIntent = false;
  uint32_t heardReplaceIntentAt = 0;  // millis() of last replacement search heard; pairing lamp expires if the replacement vanishes (bench catch Dec 14, 2026: COM5 stayed white/red with spare+COM8 both off).  // PROPOSED (Nov 25, 2026): MEMBER side - the searching preemie whose attempt is in flight declared replacement intent (latched by Rx_REQUEST_JOIN_NETWORK_03 from the search's flags byte).
  bool replaceOffer = false;        // PROPOSED (Nov 25, 2026): MEMBER side - the offer currently being made is a replacement offer for the lost child in replaceSlot, not an ordinary fill / trunk offer.
  uint8_t replaceSlot = 0xFF;       // PROPOSED (Nov 25, 2026): MEMBER side - the child-table slot whose lost record a replacement offer would supersede at commit.
  bool replaceOfferReceived = false; // PROPOSED (Nov 25, 2026): PREEMIE side - a replacement offer has been taken (it outranks ordinary offers, which are then ignored for this attempt).
};
extern WHAT_Joining gblJoining;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT.cpp.)
// NOTE (Nov 2026 rename pass): _WHAT_Child_Used is no longer a global - it is a local
// variable at its one call site in z_WHAT.ino (Gary's decision).

// TOC Child record
struct ChildType
{
  uint16_t ChildAddress = 0xFFFF;
  uint32_t LatchKeyValue = 0xFFFFFFFF;  // 32-bit since STEP 1 (Nov 24, 2026) - was a 16-bit value derived from millis().
  uint8_t  RelationshipType = 0;
};

// gblNetwork.children[0] is used by THIS device to hold its own information
#define mySourceAddress gblNetwork.children[0].ChildAddress   // This is saved in and loaded from EEPROM
#define myLatchKeyNumber gblNetwork.children[0].LatchKeyValue  // A secret number shared between parent and child nodes.

// Group: WHAT_Network (instance gblNetwork) - who I am, who my family is. Saved to EEPROM field-by-field.
// (The macros above point into gblNetwork.children[0] - this device holds its own info there.)
// TOC Network
struct WHAT_Network
{
  uint16_t panID = 0xFFFF;          // This is saved in and loaded from EEPROM
  uint16_t parentAddress = 0xFFFF;  // When I am adopted, I will record the parent's address
  ChildType children[ChildMaxIndex]; // each device can have up to 14 children. Index 0 is THIS device.
  uint32_t childLastHeard[ChildMaxIndex]; // PROPOSED (Nov 25, 2026): millis() of the last traffic heard from each child's subtree (slot 0 unused). RAM ONLY - never stored to EEPROM: a power cycle must not resurrect a stale "heard". WHAT_begin stamps restored children with the boot time, so each gets a full lost interval to reappear before it can be flagged.
  // RETURN PROOF (Nov 29, 2026): parent-side challenge state, one set per child slot (slot 0 unused). RAM ONLY, like childLastHeard - a power cycle starts every child unchallenged inside its boot grace, and a parent that rebooted has seen no loss, so it issues no challenge (Gary's trigger rule: return-from-lost only).
  uint32_t childProofNonce[ChildMaxIndex];   // The outstanding challenge nonce for this slot; 0 = no challenge outstanding.
  uint32_t childProofSentAt[ChildMaxIndex];  // millis() the outstanding challenge was sent - an unanswered challenge is re-sent with a fresh nonce after WHAT_PROOF_RETRY_MS.
  bool childUnproven[ChildMaxIndex];         // This child was lost and has been heard again, but has not yet proven it holds the slot's latchkey: it still counts as LOST (Amber) until a REPLY_PROOF_03 verifies.
  bool childWasLost[ChildMaxIndex];          // This slot has been observed lost since the child was last proven - arms the return challenge when its traffic resumes.
  // RETURN PROOF (Nov 29, 2026): child-side state for MY edge to my parent. RAM ONLY.
  uint32_t proofLastNonce = 0;      // The nonce of the last challenge I answered (0 = none). A REJECT_PROOF_03 counts only if it names this nonce and the exact proof I computed for it.
  uint32_t proofAnsweredAt = 0;     // millis() of my last answer - a rejection strike expires if no rejection follows within WHAT_PROOF_REJECT_WINDOW_MS.
  uint8_t proofRejectCount = 0;     // Consecutive rejections of my answers. At WHAT_PROOF_MAX_REJECTS my claim to my address is dead and I resign to preemie (Gary's hara-kiri, Nov 28, 2026).
  // SILVER (Dec 3, 2026): I watch my parent the way my parent watches me. RAM ONLY, like childLastHeard - a power cycle starts the watch fresh inside the boot grace WHAT_begin stamps.
  uint32_t parentLastHeardAt = 0;   // millis() of the last traffic heard from my parent's address.
  bool parentLost = false;          // My parent has been silent past WHAT_PARENT_LOST_MS (Silver raised). The lamp-facing copy is gblMailbox.parentLost (parentLost || parentUnproven), refreshed by WHATHouseKeeping.
  bool parentUnproven = false;      // My parent's address has been heard again after a loss, but the claimant has not yet proven it holds our latchkey: I am an orphan until a REPLY_PROOF_03 verifies.
  uint32_t parentProofNonce = 0;    // The outstanding challenge nonce to my parent; 0 = no challenge outstanding.
  uint32_t parentProofSentAt = 0;   // millis() the outstanding challenge was sent - an unanswered challenge is re-sent with a fresh nonce after WHAT_PROOF_RETRY_MS.
  bool hasChildren = false;         // quick check (during message forwarding) to see if this device has children.
                                    // This device does not need to forward any messages if it does not have children.
                                    // See WHAT.ino/RX_WHAT (after switch)
};
extern WHAT_Network gblNetwork;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT.cpp.)

// STEP 1 (Nov 24, 2026): the liveness heartbeat interval. Every member guarantees the
// network at least one transmission per interval (WHATHouseKeeping sends a
// NETWORK_HEARTBEAT_03 if the device has been transmit-quiet for the whole interval).
// The network-alive timeout below is DERIVED from this (Gary's rule: 2 x heartbeat) -
// one missed heartbeat is tolerated, two flip the alive light from green to blue.
// TOC Heartbeat and lost timing
#define WHAT_HEARTBEAT_INTERVAL_MS 10000

// PROPOSED (Nov 25, 2026): a child counts as LOST when no traffic from its
// subtree has been heard for this long. DERIVED from the heartbeat interval
// (Gary, Nov 24, 2026: 2 x heartbeat; Gary, Dec 9, 2026: plus a 5 s margin -
// 25 s at the 10 s heartbeat - so the unit must be TRULY lost before the
// watch fires: one missed heartbeat is survivable, two still trip). Every
// member transmits at least once per heartbeat interval, so two silent
// intervals mean the child is gone or out of range, never merely quiet. A
// lost child that is heard again is NOT simply back since the
// return proof build (Nov 29, 2026): it must first prove it holds the slot's
// latchkey (see childUnproven above). Its record and latchkey are never
// touched either way.
#define WHAT_CHILD_LOST_MS ((2 * WHAT_HEARTBEAT_INTERVAL_MS) + 5000)
// SILVER (Dec 3, 2026): a parent counts as LOST when no traffic from it has
// been heard for this long - the same derivation as WHAT_CHILD_LOST_MS
// (2 x heartbeat + 5 s margin, Gary, Dec 9, 2026: 25 s at the 10 s
// heartbeat - the unit must be TRULY lost before the watch fires; one
// missed heartbeat is survivable, two still trip), aimed upward. Past it
// the child raises Silver (flashing white) and, when the parent's address
// is heard again, demands the return proof before trusting it
// (child-challenges-parent, built with Silver).
#define WHAT_PARENT_LOST_MS ((2 * WHAT_HEARTBEAT_INTERVAL_MS) + 5000)

// RETURN PROOF (Nov 29, 2026): an unanswered challenge is re-sent (with a
// fresh nonce) after this long. The claimant's heartbeat guarantees traffic
// in the meantime, so a live claimant answers within one retry cycle.
#define WHAT_PROOF_RETRY_MS 5000
// RETURN PROOF (Nov 29, 2026): a rejection strike against my last answer
// expires after this long with no rejection. An unsatisfied parent
// re-challenges within WHAT_PROOF_RETRY_MS, so silence past this window
// means my answer was accepted.
#define WHAT_PROOF_REJECT_WINDOW_MS 12000
// RETURN PROOF (Nov 29, 2026): counted rejections of my answers before I
// conclude my claim to my address is dead and resign to preemie. ONE
// (Nov 30, 2026, Gary's ruling - the two-strike hardening is vetoed): a
// counted rejection is bound to a live challenge's nonce, so it cannot be
// sent accidentally, and a jokester who can forge one rejection can forge
// two just as easily. One is a trustworthy signal.
#define WHAT_PROOF_MAX_REJECTS 1

// The network-alive deadline stays a standalone global, NOT a member of gblNetwork:
// its value is millis()+20000 - a runtime value, not a compile-time constant. Putting it
// inside the struct would make the whole struct dynamically initialized, and the compiler
// then keeps a second template copy of the children array in RAM (+105 bytes on a Nano).
extern unsigned long gbl_t_NetworkAlive;  // Timeout - when messages on this PANID arrive, reset this. (Library conversion, Dec 9, 2026: the definition, with its millis() initializer, lives in WHAT.cpp.)
extern bool f_gbl_t_NetworkAlive;           // Flag that other network nodes have been seen using THIS PANID (definition in WHAT.cpp.)
extern unsigned long gbl_t_NextHeartbeat;  // STEP 1: deadline for this device's next guaranteed transmission - re-armed by WHAT_TransmitPacket on every send, watched by WHATHouseKeeping. Standalone for the same reason as gbl_t_NetworkAlive above. (Definition in WHAT.cpp.)

// (gblNetwork.panID, gblNetwork.parentAddress, gblNetwork.hasChildren and the network-alive timer/flag moved into
//  the WHAT_Network group defined just below the macros that follow - Nov 2026 rename pass.)
// NOTE: the global myMask that used to be declared here is commented out (Gary, Nov 2026):
// it appeared unused - the retransmit code in z_WHAT.ino declares its own local myMask.
//uint16_t myMask = 0x000F;     // this mask is re-calculated when a source address is obtained.  it can be used to remove children from an address comparison, making sure the message should be routed through this device.

#endif  // If Autoaddressing

#ifndef ArrayElementSize
  #define ArrayElementSize(x) (sizeof(x)/sizeof(x[0]))
#endif
//bool * _network_button = &WHAT_NetworkButton;     // This will mirror the button styate in the main program.
//WHAT_State * _network_state = &gblMailbox.networkState;    // This will mirror the network light words in the main program.
//WHAT_LedColor * _network_light_color = &gblMailbox.networkStateColor;  // This will mirror the Light color to the main program.

//void * _Loop_Network_Button_Light();
#define GLB_T_NETWORKALIVE_RESET (2 * WHAT_HEARTBEAT_INTERVAL_MS)  // Gary's rule (Nov 24, 2026): the alive timeout is twice the heartbeat interval, never a free-standing number.
// (gbl_t_NetworkAlive / f_gbl_t_NetworkAlive moved into gblNetwork - Nov 2026 rename pass.)

extern unsigned long gbl_t_flash;   // Network-light blink timing, shared by the light routines in WHAT.cpp. (Library conversion, Dec 9, 2026: definition in WHAT.cpp.)
//#define _NETWORK_PRESSED *WHAT_network_button = true;
//#define _NETWORK_RELEASED *WHAT_network_button = false;

//union
//{
//   // This union lets a value be converted for transmit and reception of floating point values (AS 4 bytes).
//   // This is a re-usable variable definition.
//   // you can put in either a floating point number (referred to as float2byte.myFloat = some floating point value)
//   // and then you can use the converted version as an array of bytes: (convertedbyte[?] = float2byte.mybyte[?])
//  float myFloat;
//  uint8_t myBytes[4];
//} float2byte;

// *****************************
#define MASK_RXIF 0b0001000
#define GLOBAL_PANID   0xFFFF    // Used with J1939 Callback registration to verify a matching PGN.
#define GLOBAL_DESTINATION 0xFFFF //
#define GLOBAL_MASK    0xFFFF

#define NUM_PAYLOAD_BYTES 32   // Number of bytes that will be sent in the message
// Frame types (ANDed with ZIG_ADR_FRAMECTRL)
#define MASK_FC_BEACON      0b0000000000000000           // ANDed with FRAMECONTROL to identify the recieved frame is just an acknowledgement
#define MASK_FC_DATA        0b0000000000000001            // ANDed with FRAMECONTROL to identify the recieved frame is just an acknowledgement
#define MASK_FC_ACKFRAME    0b0000000000000010            // ANDed with FRAMECONTROL to identify the recieved frame is just an acknowledgement
#define MASK_FC_MAC_CMD     0b0000000000000011            // ANDed with FRAMECONTROL to identify the recieved frame is just an acknowledgement
// All other frame type values are reserved.
#define MASK_FC_SECURITY    0b0000000000001000
#define MASK_FC_NO_SECURITY 0b0000000000000000   
#define MASK_FC_PENDING     0b0000000000010000   
#define MASK_FC_NOT_PENDING 0b0000000000000000   
#define MASK_FC_ACK_REQ     0b0000000000100000
#define MASK_FC_NO_ACK_REQ  0b0000000000000000
#define MASK_FC_INTRAPAN    0b0000000001000000
#define MASK_FC_DEST64BIT   0b0000110000000000
#define MASK_FC_DEST16BIT   0b0000100000000000
#define MASK_FC_NODEST      0b0000000000000000
#define MASK_FC_SRC64BIT    0b1100000000000000
#define MASK_FC_SRC16BIT    0b1000000000000000
#define MASK_FC_NOSRC       0b0000000000000000

#define MASK_FC_SOURCEMODE  0b0000011000000000

// Usage for this would be:  _WHAT_Tx_Packet.WHAT_MAC_MESSAGE;
#define WHAT_MAC_MESSAGE frame_control = (MASK_FC_MAC_CMD | MASK_FC_NO_SECURITY | MASK_FC_NOT_PENDING | MASK_FC_NO_ACK_REQ | MASK_FC_INTRAPAN | MASK_FC_DEST16BIT | MASK_FC_SRC16BIT)  // Default:DataFrame,NoSecurity,NoPendingData,NoAck,Intra-PAN,16BitDest, 16BitSource.
// Usage for this would be:  _WHAT_Tx_Packet.WHAT_DATA_MESSAGE;
#define WHAT_DATA_MESSAGE frame_control = (MASK_FC_DATA | MASK_FC_NO_SECURITY | MASK_FC_NOT_PENDING | MASK_FC_NO_ACK_REQ | MASK_FC_INTRAPAN | MASK_FC_DEST16BIT | MASK_FC_SRC16BIT)  // Default:DataFrame,NoSecurity,NoPendingData,NoAck,Intra-PAN,16BitDest, 16BitSource.
// Usage for this would be:  _WHAT_Tx_Packet.WHAT_BEACON_MESSAGE;
#define WHAT_BEACON_MESSAGE frame_control = (MASK_FC_BEACON | MASK_FC_NO_SECURITY | MASK_FC_NOT_PENDING | MASK_FC_NO_ACK_REQ | MASK_FC_INTRAPAN | MASK_FC_DEST16BIT | MASK_FC_SRC16BIT)  // Default:DataFrame,NoSecurity,NoPendingData,NoAck,Intra-PAN,16BitDest, 16BitSource.


// TOC Packet
struct WHAT_Packet
{
  uint8_t frame_length = 5; //FrameControl,Seq#,PANID,Dest,Source
  uint8_t header_length = 9;  // FrameControl,SequenceNum,PANID,Dest,Source,
  uint16_t frame_control = (MASK_FC_DATA | MASK_FC_NO_SECURITY | MASK_FC_NOT_PENDING | MASK_FC_NO_ACK_REQ | MASK_FC_INTRAPAN | MASK_FC_DEST16BIT | MASK_FC_SRC16BIT);  // Default:DataFrame,NoSecurity,NoPendingData,NoAck,Intra-PAN,16BitDest, 16BitSource.
              //   Bits:  15-14   13-12  11-10  9-7    6      5    4        3      2-0
              //        SourceMode RES DestMode RES IntraPAN Ack pending Security FrameType        Res   
//  uint16_t frame_control = 0b00100010001000001    ;  // Default:DataFrame,NoSecurity,NoPendingData,NoAck,Intra-PAN,16BitDest, 16BitSource.
//              //   Bits:  15-14   13-12  11-10  9-7    6      5    4        3      2-0
//              //        SourceMode RES DestMode RES IntraPAN Ack pending Security FrameType        Res   
//  uint16_t frame_control = 0x8861    ;  // Default:DataFrame,NoSecurity,NoPendingData,NoAck,Intra-PAN,16BitDest, 16BitSource.
//              //   Bits:  15-14   13-12  11-10  9-7    6      5    4        3      2-0
//              //        SourceMode RES DestMode RES IntraPAN Ack pending Security FrameType        Res   
  uint8_t sequence_number = 0;   
  uint16_t pan_id = 0xFFFF;
  uint16_t destination = 0xFFFF;
  uint16_t sourceaddress = 0xFFFF;
  uint8_t payload[NUM_PAYLOAD_BYTES]; 
  uint8_t lqi = 0;
  uint8_t rssi = 0;
};
//#define NumWHATTxMessages TX_BUFFER_DEPTH  // Make this muber bigger if a lot of different messages are being sent asynchronously.
// Group: WHAT_Queues (instance gblQueues) - packets waiting to send, and the packet in hand.
// TOC Queues
struct WHAT_Queues
{
  WHAT_Packet tx[TX_BUFFER_DEPTH];
  uint8_t txPendIndex = 0;
  uint8_t txSentIndex = 0;
  WHAT_Packet rxPacket;
};
extern WHAT_Queues gblQueues;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT.cpp.)
//WHAT_Packet WHAT_Tx_Packet;

//MID reception table
// Registry seats: the library registry carries MAC + beacon +
// directed/config + the broadcast data messages the link decoder
// understands. The app's directed registry (below) is separate and
// default-deny: no seat, no delivery.
#define WHAT_MAC_REGISTRY_ENTRIES 96   // Dec 31, 2026 count: 86 base registrations (incl. reusable slot, 9 named, 44 ability-family, 4 FA/FB) + 4 FullLink = 90 used, 6 spare. App directed registry is separate, app-sized via WHAT_SetAppRegistry; RegisterWHATMessage app registrations consume this same pool.
#define NUM_MAX_MESSAGE_REGISTRATIONS WHAT_MAC_REGISTRY_ENTRIES   // Old name, kept for compatibility.
// TOC Message type
// Type field up top (Dec 12, 2026, Gary's model): the library polls
// the hardware, buffers the message, then classifies it BEFORE any
// table search. MAC: the library acts (preemie, child, join,
// abandon, link ritual). BEACON: MAC subclass (heartbeat, network
// search) consumed by the library. DATA: broadcast information,
// decoded against the link table, follower-gated. DIRECTED:
// destination-specific config/commands, a separate class, never
// information - library service handled in the library, app
// commands only through an explicitly registered directed handler.
// Census exceptions: GET_IDENTITY/GET_LINK_ENTRY are directed-class
// even when broadcast-carried; family/named data is broadcast-only
// even though a directed copy classifies DIRECTED (and is dropped).
enum WHAT_MessageType { WHAT_MSG_DATA = 0, WHAT_MSG_MAC = 1, WHAT_MSG_BEACON = 2, WHAT_MSG_DIRECTED = 3 };
WHAT_MessageType WHAT_MessageTypeOf(uint16_t _messageID);
WHAT_MessageType WHAT_MessageTypeOf(uint16_t _messageID, uint16_t _destination);
// TOC Message registry
struct WHATCallback
{
  uint8_t type;   // WHAT_MessageType - first field, checked first.
  uint16_t MessageID;
  void (* callback)(WHAT_Packet, uint8_t); // Function to be called if this message arrives.
};
// Group: WHAT_Registry (instance gblRegistry) - the library registry: who to call when a message arrives.
struct WHAT_Registry
{
  WHATCallback message[WHAT_MAC_REGISTRY_ENTRIES];  // incoming messages will be compared to this list of messages.
  uint8_t index = 0;        // tracks the number of entries used in the message array.  "RegisterWHATMessage" increments this value.
  uint8_t reusableSlot = 0xFF; // One registry slot whose MessageID/callback is swapped as needed.
  uint8_t linkReplySlot = 0xFF; // Slot armed by Tx_GET_LINK_ENTRY_04 to catch REPLY_LINK_ENTRY_0C.
};
extern WHAT_Registry gblRegistry;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT.cpp.)
// TOC App message registry
// The app's DIRECTED registry (Dec 12, 2026): destination-specific
// app commands only, default deny. The app builds this table and
// hands it over with WHAT_SetAppRegistry() before WHAT_begin();
// registration is the gate. Broadcast information never comes here -
// it goes through the link-table decoder and the match callback.
struct WHAT_AppMessage
{
  uint8_t type;   // WHAT_MessageType - WHAT_MSG_DIRECTED for app entries.
  uint16_t MessageID;
  void (* callback)(WHAT_Packet, uint8_t);
};
void WHAT_SetAppRegistry(const WHAT_AppMessage *_registry, uint8_t _entries);
// App reset routine: kept for compatibility; the library now blanks
// its own link table on preemie reset and still calls this if set.
typedef void (*WHAT_AppResetRoutine)(void);
void WHAT_SetAppResetRoutine(WHAT_AppResetRoutine _routine);
// App forget routine: kept for compatibility; the library now clears
// its own entries on abandon/forget and still calls this if set.
typedef bool (*WHAT_AppForgetRoutine)(uint16_t _forgotten);
void WHAT_SetAppForgetRoutine(WHAT_AppForgetRoutine _routine);

// TOC Monitor tap
// MONITOR TAP (Dec 5, 2026 design, ported to this library Dec 12,
// 2026 for the C6 serial bridge): the library hook does NO filtering
// and NO policy. When enabled at runtime with WHAT_SetTapEnabled()
// (sketch defines cannot reach this library's .cpp, so the old
// compile-time WHAT_TAP switch became a runtime handover, same as
// the identity panel), every received frame is copied unfiltered
// into this ring and normal processing continues untouched. The APP
// drains the ring and applies its own PAN policy. If the app falls
// a full ring behind, the oldest untaken frame is overwritten - a
// tap consumer that cannot keep up loses the oldest frames, by
// design (the tap must never slow the network down). gblTapWrite is
// owned by the LIBRARY hook; gblTapRead is owned by the APP drain.
// Default OFF: an app that never enables it pays only the ring RAM.
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ARDUINO_ESP32C6_DEV)
#define WHAT_TAP_RING_DEPTH 32  // Frames deep (Dec 12, 2026: 8 lapped under dump+color bursts; C6 RAM is plentiful).
#else
#define WHAT_TAP_RING_DEPTH 8   // Frames deep. The Nano bridge ran 3.
#endif
struct WHAT_TapFrame
{
  uint16_t panID = 0xFFFF;                // The frame's destination PAN.
  uint16_t source = 0xFFFF;               // The frame's source address.
  uint16_t destination = 0xFFFF;          // The frame's destination address.
  uint8_t length = 0;                     // Valid bytes in payload[] - payload[0] itself is the first of them.
  uint8_t payload[NUM_PAYLOAD_BYTES];     // The raw payload, copied verbatim from the received packet.
  uint8_t rssi = 0;                       // The radio's RSSI for this frame.
  uint8_t lqi = 0;                        // The radio's LQI for this frame.
};
extern WHAT_TapFrame gblTapRing[WHAT_TAP_RING_DEPTH];
extern uint8_t gblTapWrite;   // LIBRARY-owned: the slot the hook fills next.
extern uint8_t gblTapRead;    // APP-owned: the slot the app drains next. Waiting frames while gblTapRead != gblTapWrite.
void WHAT_SetTapEnabled(bool _enabled);   // Call in setup(), before WHAT_begin().
// TOC Device traits (never parent / never allow)
// DEVICE TRAITS (Gary, Jan 1, 2027): one trait word replaces the
// scattered bridge-window gates, so the bridge and the traveler
// (AdultChild/HouseGuest) share one mechanism instead of two
// near-copies. Two independent bits:
//   NEVER_PARENT - never founds, never offers a child address
//     (ordinary or replacement, after its own press or another
//     member's allow), never takes part in the founding tiebreak.
//     A traveler: it gets an address and is nobody's parent.
//   NEVER_ALLOW - its button never broadcasts a net allow, it
//     never NetAlerts/engages on a search, and it never declares
//     replacement intent. Allowing is consent, and this device
//     gives none.
// A bridge window is BOTH bits (Gary, Dec 9 + Dec 12 + Dec 31,
// 2026: window, never master, never replacement, never founder).
// An AdultChild is NEVER_PARENT only: its press may still allow,
// because an allow only wakes OTHER members to offer - the
// traveler itself never offers. Default: no traits (ordinary
// member). Call in setup(), before WHAT_begin().
#define WHAT_TRAIT_NEVER_PARENT 0x01
#define WHAT_TRAIT_NEVER_ALLOW  0x02
#define WHAT_TRAITS_BRIDGE_WINDOW (WHAT_TRAIT_NEVER_PARENT | WHAT_TRAIT_NEVER_ALLOW)
#define WHAT_TRAITS_ADULT_CHILD   (WHAT_TRAIT_NEVER_PARENT)
void WHAT_SetDeviceTraits(uint8_t _traits);
uint8_t WHAT_DeviceTraits(void);
bool WHAT_NeverParent(void);
bool WHAT_NeverAllow(void);
// Compatibility wrapper (pre-Jan 1, 2027 API): true sets both
// bridge-window bits, false clears both. Prefer WHAT_SetDeviceTraits.
void WHAT_SetBridgeWindowMode(bool _enabled);   // Call in setup(), before WHAT_begin().
// TOC Preemie reset request
// Ask the library to enter the preemie-reset (abandon) ritual from
// running code - the C6 has no hold-at-power gesture (BOOT at power
// is download mode), so an app virtual button needs a door in.
// Returns false if already a preemie. On true, the ritual state
// machine expects the network button held, then released, then
// pressed again (the app may drive that from a virtual button);
// completion sends ABANDON with bounded retries, wipes identity
// and link entries, and whoami survives - exactly the physical
// gesture's path, no shortcut around it.
bool WHAT_RequestPreemieReset(void);
// TOC Abandon gesture helper
// ABANDON GESTURE (Gary, Jan 1, 2027): the hold-release-press
// auto-gesture every app used to copy (800 ms hold, 800 ms
// release, 800 ms press, release) now lives in the library, once.
// WHAT_StartAbandonGesture holds the virtual button BEFORE arming
// the reset ritual (the ritual samples the button first), then
// WHAT_AbandonGestureCheck - called every app loop pass, before
// the app ORs gblVirtualButtonDown into gblMailbox.networkButton -
// plays the rest. Returns false (button released) when already a
// preemie or a gesture is already playing. gblVirtualButtonDown
// is library-owned; apps read/OR it and may still drive it for a
// plain network press, but must not define it.
extern bool gblVirtualButtonDown;
bool WHAT_StartAbandonGesture(void);
void WHAT_AbandonGestureCheck(void);

// 888888888888888888 Prototypes 88888888888888888888888888
// Public:
//void Mrf24j_begin (uint16_t _myPANID = 0xFFFF, uint16_t _mySourceAddress = 0xFFFF);
//uint8_t RegisterWHATMessage (uint16_t _MessageID,void(*callback)(WHAT_Packet ,uint8_t));
//void Mrf24j_reset (void);
//uint16_t Mrf24j_get_pan(void);
//void Mrf24j_set_pan(uint16_t _panid);
//void Mrf24j_set_SourceAddress(uint16_t _mySourceAddress);
//void WHAT_TransmitPacket (WHAT_Packet _WHAT_Tx_Packet);
// Packet builder (Gary, Dec 23, 2026): apps never hand-pack payload
// bytes or hand-count lengths again. Begin a packet, add blocks;
// each add checks remaining space (reserving room for the rolling
// counter) and returns false when the block does not fit, so the
// app transmits and starts a fresh packet. WHAT_TransmitPacket
// also guards payload[0] against NUM_PAYLOAD_BYTES and refuses
// oversize packets loudly instead of sending garbage.
void WHAT_TxBegin(WHAT_Packet &_pkt, uint16_t _destination);
bool WHAT_TxAddBlock(WHAT_Packet &_pkt, uint16_t _mid, const uint8_t *_data, uint8_t _dataLen);
bool WHAT_TxAddByteBlock(WHAT_Packet &_pkt, uint16_t _mid, uint8_t _b0, uint8_t _b1);  // channel+value blocks
// App pre-buffers (Gary, Dec 23, 2026): one broadcast message and
// one directed message being assembled. Add crams the block in;
// overflow sends that buffer and starts fresh - no failures, no
// hand-counting. Directed destination change flushes first.
// Loop_WHAT drains every loop, directed first, app sends paced
// 10 ms apart (Gary's J1939 rule); library MAC traffic is unpaced
// and queues immediately, so it never waits behind app data.
void WHAT_TxAddBroadcast(uint16_t _mid, const uint8_t *_data, uint8_t _dataLen);
void WHAT_TxAddBroadcastByte(uint16_t _mid, uint8_t _b0, uint8_t _b1);
void WHAT_TxAddDirected(uint16_t _destination, uint16_t _mid, const uint8_t *_data, uint8_t _dataLen);
void WHAT_TxAddDirectedByte(uint16_t _destination, uint16_t _mid, uint8_t _b0, uint8_t _b1);
void WHAT_TxFlush(void);   // send both pre-buffers now (directed first)
//uint16_t Mrf24j_get_SourceAddress(void);  
//void Mrf24j_set_promiscuous(boolean _enabled);
//void Mrf24j_set_channel(uint8_t _channel);
//void Mrf24j_set_palna(bool _enabled);
//uint8_t Mrf24j_Read(uint16_t _address);
//void Mrf24j_Write(uint16_t _address,uint8_t _data);

// Private
//void RX_WHAT (void);
//void WHAT_Buffer_RX(void);
//void  WHAT_EEPROM(void);
//bool preemie_check_restore(void);
//uint8_t RegisterWHATMessage (uint16_t _MessageID, void(*callback)(WHAT_Packet , uint8_t));
//void Rx_REQUEST_JOIN_NETWORK_03 (WHAT_Packet _WHAT_Rx_Packet, uint8_t _index);

// 888888888888888888 Prototypes 88888888888888888888888888

// (Library conversion, Dec 9, 2026: the base functions the other translation
// units call - the app (.ino) and WHAT_FullLink.cpp - declared for real now
// that the base compiles as separate .cpp files instead of one concatenated
// sketch. The rest of the base's functions are prototyped inside WHAT.cpp.)
void WHAT_begin(void);
bool WHAT_RequestReplaceReady(void);  // Preemie only: declare replacement intent (C6 has no hold-at-power gesture).
void Loop_WHAT(void);
void WHAT_TransmitPacket (WHAT_Packet _WHAT_Tx_Packet);
uint8_t RegisterWHATMessage (uint16_t _MessageID, void(*callback)(WHAT_Packet , uint8_t));
uint8_t WHAT_TxStart(WHAT_Packet& _pkt, bool _dataFrame, uint16_t _destination, uint16_t _source, uint16_t _mid, uint8_t _totalLength);
// Link-table API is declared in the Link table section below.
void _Control_Net_Light(uint8_t LC1, uint16_t _Time1, uint8_t LC2, uint16_t _Time2);
void WHAT_MonHex(const __FlashStringHelper* _label, uint16_t _value);
void WHAT_MonDec(const __FlashStringHelper* _label, uint32_t _value);

#define ZIG_WAKE_TIMEOUT 1000
//double WAKE_Timer = millis(); // Global virtual Key Timer
//bool WAKE_ON = false;         // Actual state of the virtual Key that can be monitored by all simulations.

// TOC Link configuration
// SUPERSEDED Dec 12 experiment note (kept only to explain duplicate
// defines below): the link table is LIBRARY-held (top of file) -
// library owns storage mechanism, EEPROM, SET/GET/REPLY, scan/decode;
// app supplies storage+size, match meaning, and SET validation.
// The vocabulary below is duplicated from the top of file; values
// must stay identical until the duplicate block is removed in code.
#define NUM_OUTPUTS 3   // Legacy physical-output bank size (limit to 8). WHAT role: these endpoints are followers when a link entry names a source.
#define NUM_INPUTS  3   // Legacy physical-input bank size (limit to 8). The pins are inputs; their broadcast values are sources followers may follow.
#define WHAT_MAX_ENDPOINT_INDEX 254
#define WHAT_MAX_FOLLOWER_ENDPOINTS WHAT_MAX_ENDPOINT_INDEX
#define WHAT_MAX_OUTPUT_ENDPOINTS WHAT_MAX_ENDPOINT_INDEX   // Legacy name, kept for compatibility.  // Max endpoint INDEX (Gary, Dec 28, 2026 endpoint-command ruling): index 1-254, 0 = none, 255 reserved. Identity is the pair (endpoint-command, endpoint-index) - see the Naming dictionary in WHAT_Command.h.
// Endpoint identity (Gary, Dec 28, 2026): the endpoint-COMMAND names
// the family, the endpoint-index names the one: tile =
// CMD_VIRT_DISP_04/index, FET_LOW 3 = CMD_PHYS_FET_LOW_04/3, RGB 1 /
// aura = CMD_PHYS_RGB_05/1. The 26122802 space bits (top2 space /
// low6 index, tiles 0x41..) are REMOVED - no overlap left to arbitrate,
// and the old 0xFF blank-vs-Expansion2-index-63 scorpion dies with them:
// blank is source 0xFFFF, and index 255 is simply reserved.
#define LINK_REPLY_SPACING_MS 40   // PACED REPLIES: one piece every 40 ms (link dump, identity replies, wireless squawk).
#define LINK_DUMP_JITTER_MS 150     // BROADCAST REPLY STAGGER: a unit delays (its address % 16) x this before answering a broadcast ask, so replies from many units do not collide.
// Reserved EEPROM area at 0x74 (114 bytes): the retired legacy link
// table's home, kept reserved so the whoami block after it (0xE6)
// never moves. The active table lives at 0x200 (top of this file,
// Dec 28, 2026 - 8-byte endpoint-command entries outgrew 0x101).
// NOTE: do NOT redefine WHAT_EEPROM_LINK_LOCATION here. A second
// define to 0x74 once made APP_LINK_EEPROM_LOCATION expand to 0x74,
// so the 32-entry table overwrote the whoami block at 0xE6 and
// renames did not survive reboot (bench-found Dec 14, 2026).
#define WHAT_EEPROM_LINK_RESERVED_LOCATION 0x74
#define WHAT_EEPROM_LINK_RESERVED_BYTES 114

// TOC Link IO
// Group: WHAT_LinkIO (instance gblLinkIO) - the IO value mailbox:
// pins the app declares, physical input values, and followed
// values the app renders. (The decoder writes primary followed
// values here; the app
// match callback renders meaning, incl. app endpoints like RGB.)
struct WHAT_LinkIO
{
  uint8_t inputPin[NUM_INPUTS];     // Pin number
  uint8_t inputValue[NUM_INPUTS];   // Value read for the given pin.
  uint8_t outputPin[NUM_OUTPUTS];   // Pin number
  volatile uint8_t outputValue[NUM_OUTPUTS]; // Followed value rendered to the given pin (legacy field name). (volatile: read by the app's PWM timer ISR in the RemoteControl build.)
};
extern WHAT_LinkIO gblLinkIO;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT.cpp.)

// TOC Identity state
// Group: WHAT_Identity (instance gblIdentity) - the identity reply state.
// A received GET_IDENTITY_03 arms this; WHAT_IdentityReplyCheck() paces the
// replies out (abilities first, then whoami, LINK_REPLY_SPACING_MS apart) so
// a broadcast GET does not make every unit answer in the same instant - the
// link census idiom, shared numbers and all.
struct WHAT_Identity
{
  bool     replyActive = false;
  uint16_t replyTo = 0xFFFF;      // The asker, answered directed.
  uint8_t  replySelector = 0;     // Parts still owed: bit 1 abilities, bit 2 whoami.
  uint32_t replyNextAt = 0;
  char     whoami[25];            // The live name (24 chars + 0): the EEPROM name when one is set, else the factory name from the Identity panel. Loaded at boot by WHAT_LoadWhoami.
  // Runtime identity panel (Dec 10, 2026): filled by WHAT_SetIdentityPanel()
  // from the app's setup(), before WHAT_begin(). Until then the
  // compile-time defaults above stand.
  const char *factoryWhoami = NULL;   // The app's factory name - a pointer, not a copy (Nano RAM): pass a string literal or other storage that outlives the program. NULL = no panel handed over; the compile-time default name applies.
  uint8_t  panelCounts[11] = {WHAT_COUNT_TMPTR, WHAT_COUNT_AI, WHAT_COUNT_DI, WHAT_COUNT_DO,
                              WHAT_COUNT_LED, WHAT_COUNT_RGB, WHAT_COUNT_FET_LOW, WHAT_COUNT_FET_HI,
                              WHAT_COUNT_TRIAC, WHAT_COUNT_PWM, WHAT_COUNT_DISP};   // Counts in dictionary order (TMPTR..DISP) for the boot squawk; default-initialized so the squawk needs no fallback branch.
  uint64_t panelAbilityWord = WHAT_ABILITY_WORD;   // The counts composed into the abilities word, for REPLY_ABILITIES; default-initialized likewise.
  uint16_t namedCommandRespondMask = 0;   // Can-respond mask (Gary, Dec 11, 2026): bit N = app declares it responds to named command N (library registers all 9 decoders itself; mask gates decode). Zero = declare none; configurator hard-gates following by this mask. Only 0x00-0x08 exist; ALL_AWAY hours/days data byte is ignored on decode (value 100).
};
extern WHAT_Identity gblIdentity;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT.cpp.)

// TOC Set identity panel
// The app hands its identity panel to the base at runtime (Dec 10, 2026 -
// sketch defines cannot reach the library .cpp; see the panel note above).
// Call in setup(), BEFORE WHAT_begin(): the name (max 24 chars, truncated
// past that) and the ability counts in dictionary order - TMPTR, AI, DI,
// DO, LED, RGB, FET_LOW, FET_HI, TRIAC, PWM, DISP. Declare what the board
// has, not what the code could do.
void WHAT_SetIdentityPanel(const char *_whoami,
                           uint8_t _tmptr, uint8_t _ai, uint8_t _di, uint8_t _do,
                           uint8_t _led, uint8_t _rgb, uint8_t _fetLow, uint8_t _fetHi,
                           uint8_t _triac, uint8_t _pwm, uint8_t _disp);
void WHAT_SetNamedCommandSupport(uint16_t _respondMask);
// Directed WHOAMI ask (Gary, Dec 23, 2026): an app that shows other
// units (display tiles) asks a followed source unit its name instead of
// showing a bare address. Directed/config class, one unit at a
// time; the reply arrives through the registered routine with the
// source address and name (max 24 chars + 0). Asking is the app's
// pacing problem; interpretation (cache, display) is the app's.
typedef void (*WHAT_WhoamiRoutine)(uint16_t _source, const char *_name);
void WHAT_SetWhoamiRoutine(WHAT_WhoamiRoutine _routine);
void WHAT_AskWhoami(uint16_t _destination);
// Signed clear of a lost child slot (Gary, Dec 26, 2026): any member
// holding the security key asks the parent for a one-time nonce,
// signs it, and the parent blanks that one lost slot. The key never
// leaves the firmware - a configurator asks the bridge, the bridge
// proves. Returns false if this unit holds no key. Completion is
// observed by re-asking GET_LOST_CHILDREN, not by a reply.
bool WHAT_SecurityClearLostChild(uint16_t _parent, uint16_t _child);

// TOC Abilities builder
// APP ABILITIES BUILDER (Gary, Dec 11, 2026): the app builds its declared
// identity in one visible place, beside the registry routines that back it.
// Declare only abilities the app actually registers/handles. The builder
// hands counts + named-command can-respond mask to the base at runtime,
// because sketch defines cannot reach the library .cpp.
struct WHAT_AbilitiesBuilder
{
  const char *whoami = "WHAT Generic IO";
  uint8_t counts[11] = {0,0,0,0,0,0,0,0,0,0,0};   // Dictionary order TMPTR..DISP.
  uint16_t namedCommandRespondMask = 0;
  WHAT_AbilitiesBuilder &name(const char *_whoami) { whoami = _whoami; return *this; }
  WHAT_AbilitiesBuilder &ability(uint8_t _ability, uint8_t _count) { if (_ability < 11) counts[_ability] = _count; return *this; }
  WHAT_AbilitiesBuilder &respondsToNamed(uint16_t _mask) { namedCommandRespondMask = _mask; return *this; }
  // Named-command builder (Gary, Dec 28, 2026): declare by name, no mask
  // arithmetic in app code. No declaration = library ignores named
  // commands and configurator greys Turn On/Turn Off.
  WHAT_AbilitiesBuilder &goodMorning(void) { namedCommandRespondMask |= (1u << 0); return *this; }
  WHAT_AbilitiesBuilder &goodnight(void) { namedCommandRespondMask |= (1u << 1); return *this; }
  WHAT_AbilitiesBuilder &iArrivedHome(void) { namedCommandRespondMask |= (1u << 2); return *this; }
  WHAT_AbilitiesBuilder &iLeavingHome(void) { namedCommandRespondMask |= (1u << 3); return *this; }
  WHAT_AbilitiesBuilder &everyoneLeaving(void) { namedCommandRespondMask |= (1u << 4); return *this; }
  WHAT_AbilitiesBuilder &allAwayXHours(void) { namedCommandRespondMask |= (1u << 5); return *this; }
  WHAT_AbilitiesBuilder &allAwayXDays(void) { namedCommandRespondMask |= (1u << 6); return *this; }
  WHAT_AbilitiesBuilder &leaveForVacation(void) { namedCommandRespondMask |= (1u << 7); return *this; }
  WHAT_AbilitiesBuilder &arriveFromVacation(void) { namedCommandRespondMask |= (1u << 8); return *this; }
  WHAT_AbilitiesBuilder &allNamed(void) { namedCommandRespondMask |= 0x01FF; return *this; }
  void apply(void) {
    WHAT_SetIdentityPanel(whoami, counts[0], counts[1], counts[2], counts[3], counts[4], counts[5],
                          counts[6], counts[7], counts[8], counts[9], counts[10]);
    WHAT_SetNamedCommandSupport(namedCommandRespondMask);
  }
};

// TOC Named support builder
// Standalone form for apps that build identity elsewhere:
//   WHAT_NamedSupport().goodnight().goodMorning().apply();
// Same mask the abilities builder carries; apply() hands it to base.
struct WHAT_NamedSupport
{
  uint16_t mask = 0;
  WHAT_NamedSupport &goodMorning(void) { mask |= (1u << 0); return *this; }
  WHAT_NamedSupport &goodnight(void) { mask |= (1u << 1); return *this; }
  WHAT_NamedSupport &iArrivedHome(void) { mask |= (1u << 2); return *this; }
  WHAT_NamedSupport &iLeavingHome(void) { mask |= (1u << 3); return *this; }
  WHAT_NamedSupport &everyoneLeaving(void) { mask |= (1u << 4); return *this; }
  WHAT_NamedSupport &allAwayXHours(void) { mask |= (1u << 5); return *this; }
  WHAT_NamedSupport &allAwayXDays(void) { mask |= (1u << 6); return *this; }
  WHAT_NamedSupport &leaveForVacation(void) { mask |= (1u << 7); return *this; }
  WHAT_NamedSupport &arriveFromVacation(void) { mask |= (1u << 8); return *this; }
  WHAT_NamedSupport &allNamed(void) { mask |= 0x01FF; return *this; }
  void apply(void) { WHAT_SetNamedCommandSupport(mask); }
};


// TOC Defined settings builder
// FA/FB DEFINED SETTINGS (Gary, Dec 29, 2026): the app declares its
// own configurable settings; the library answers FA definition asks,
// accepts FB directed sets (default-deny: undeclared id = unknown),
// replies current values, and broadcasts numeric FB01 value changes
// as a followable source stream (link entry stream-command FB01, channel =
// id; text settings have no FB01 stream). Declare before use
// (setup() is the convention; order vs WHAT_begin() is not checked);
// name/choice pointers must outlive the program (string literals).
// Max 48 settings, ids 1-254 unique - the builder discards declare
// failures, so past 48 / duplicate ids are silently lost; count
// your settings. Initial step/choice values are not range-checked.
// The change routine fires on a configurator/peer directed set
// (numeric or text), never on the app's own WHAT_SetSettingValue
// (no feedback loop, and that call does not range/sentinel-check);
// the app persists values itself (library stores RAM current only).
#define WHAT_MAX_SETTINGS 48
typedef void (*WHAT_SettingRoutine)(uint8_t _id, int16_t _value, const char *_text);
void WHAT_SetSettingRoutine(WHAT_SettingRoutine _routine);
bool WHAT_DeclareSettingToggle(uint8_t _id, const char *_name, int16_t _initial);
bool WHAT_DeclareSettingStep(uint8_t _id, const char *_name, int16_t _min, int16_t _max, int16_t _step, int16_t _initial);
bool WHAT_DeclareSettingChoice(uint8_t _id, const char *_name, const char * const *_choices, uint8_t _choiceCount, int16_t _initial);
bool WHAT_DeclareSettingText(uint8_t _id, const char *_name, const char *_initial);
int16_t WHAT_SettingValue(uint8_t _id);        // WHAT_SETTING_VALUE_NA if undeclared/text.
const char *WHAT_SettingText(uint8_t _id);     // NULL if undeclared/not text.
bool WHAT_SetSettingValue(uint8_t _id, int16_t _value, bool _broadcast);
struct WHAT_SettingsBuilder
{
  WHAT_SettingRoutine routine = NULL;
  WHAT_SettingsBuilder &onChange(WHAT_SettingRoutine _r) { routine = _r; return *this; }
  WHAT_SettingsBuilder &toggle(uint8_t _id, const char *_name, int16_t _initial)
    { WHAT_DeclareSettingToggle(_id, _name, _initial); return *this; }
  WHAT_SettingsBuilder &step(uint8_t _id, const char *_name, int16_t _min, int16_t _max, int16_t _step, int16_t _initial)
    { WHAT_DeclareSettingStep(_id, _name, _min, _max, _step, _initial); return *this; }
  WHAT_SettingsBuilder &choice(uint8_t _id, const char *_name, const char * const *_choices, uint8_t _count, int16_t _initial)
    { WHAT_DeclareSettingChoice(_id, _name, _choices, _count, _initial); return *this; }
  WHAT_SettingsBuilder &text(uint8_t _id, const char *_name, const char *_initial)
    { WHAT_DeclareSettingText(_id, _name, _initial); return *this; }
  void apply(void) { WHAT_SetSettingRoutine(routine); }
};

// Link-table API: see Link table section above.

// TOC Packet address map
#define WHAT_ADR_RxSTART 0x300
#define WHAT_ADR_PACKETLENGTH WHAT_ADR_RxSTART
#define WHAT_ADR_HEADERLENGTH WHAT_ADR_RxSTART + 1
#define WHAT_ADR_FRAMECTRL  WHAT_ADR_RxSTART + 2
#define WHAT_ADR_FRAMECTRH  WHAT_ADR_RxSTART + 3
#define WHAT_ADR_PANIDL    WHAT_ADR_RxSTART + 4
#define WHAT_ADR_PANIDH    WHAT_ADR_RxSTART + 5
#define WHAT_ADR_DESTL     WHAT_ADR_RxSTART + 6
#define WHAT_ADR_DESTH     WHAT_ADR_RxSTART + 7
#define WHAT_ADR_SOURCEL   WHAT_ADR_RxSTART + 8
#define WHAT_ADR_SOURCEH   WHAT_ADR_RxSTART + 9
//#define WHAT_CMD_DATAL WHAT_ADR_RxSTART + 10
//#define WHAT_CMD_DATAH WHAT_ADR_RxSTART + 11
#define WHAT_ADR_PAYLOADSTART WHAT_ADR_RxSTART + 10
#define WHAT_ADR_PAYLOADLENGTH WHAT_ADR_PAYLOADSTART

#define COMMAND_NUM_BYTES _index
#define COMMAND_MID (_index + 1)
#define COMMAND_DB1 (_index + 2)
#define COMMAND_DB2 (_index + 3)
#define COMMAND_DB3 (_index + 4)
#define COMMAND_DB4 (_index + 5)
#define COMMAND_DB5 (_index + 6)
#define COMMAND_DB6 (_index + 7)
#define COMMAND_DB7 (_index + 8)

#include "WHAT_Radio.h"   // (Library conversion, Dec 9, 2026: the radio seam header stands where z_WHAT_mrf24j.h was included - it carries the WHAT_Radio buffer struct, the gblRadio declaration, and the radio driver's prototypes.)

#endif
