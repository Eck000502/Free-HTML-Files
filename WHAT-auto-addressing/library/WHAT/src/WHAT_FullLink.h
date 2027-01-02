#ifndef __WHAT_FULLLINK_h
#define __WHAT_FULLLINK_h
#define WHAT_FULLLINK_VERSION 27010202   // Jan 2, 2027 second audit pass: source-named link APIs with legacy wrappers. Prior Jan 2, 2027 (Gary): source/follower vocabulary; behavior unchanged. Prior Dec 31, 2026: comment audit only. Prior: experiment copy, header renamed for distinct library identity; ritual unchanged.

// ***************************
// TableOfContents:
// TOC Link configuration
// TOC Link state
// TOC Global Variables
// TOC Link receive flags
// TOC Prototypes
// TOC App link routines
// TOC App link queries
// ***************************

/*
#include "WHAT_FullLink.h"   // -This routine- as part of the WHAT system.
  // If this device will allow "full links... "
#ifdef __WHAT_FULLLINK_h
  WHAT_LINK_begin();  // Setup the specific IO in this file.
#endif
#ifdef __WHAT_FULLLINK_h
  Loop_WHAT_LINK();
#endif

 Define these in the main program:
  #define WHAT_CHIP_SELECT 7   // Hardware chip select pin
   WHAT_Packet WHAT_Tx_Packet;  // Make a temporary transmit packet
 Define these in the main program:
#include "WHAT.h"  // Wireless zigbee communications.

*/

/*
SPLIT (Nov 30, 2026, Gary's design): this file is now ONLY the pairing
ritual. The per-follower LINK TABLE itself - the entries, the EEPROM block,
the dispatch, and the over-the-air SET/GET/REPLY that configure a table -
moved into the base (WHAT.h / z_WHAT.ino), where every WHAT device has
them by default. Gary's reasoning: the cheapest mesh-chain node (a
garage-door class unit: one button, one relay) has no I/O to run a
pairing dance, but a capable device (a Teensy app, a computer) must
still be able to configure its table - and its follower endpoints must still answer
to buttons anywhere on the network. So the table is infrastructure;
THIS file is the self-service way for two equipped devices to fill each
other's tables with nothing but their network buttons. Include it in a
sketch folder only when the device should be able to pair that way -
in Arduino, a file's presence in the folder IS the include switch.

The pairing story, for two small devices with no display (WHAT_Remote
hardware: 3 physical inputs, 3 physical outputs): HOLD the network button on one, press
the network button on the second, and instantly:
  OUTPUT 1 of Device 2 follows source channel 1 of Device 1
  OUTPUT 2 of Device 2 follows source channel 2 of Device 1
  OUTPUT 3 of Device 2 follows source channel 3 of Device 1
    AND
  OUTPUT 1 of Device 1 follows source channel 1 of Device 2
  OUTPUT 2 of Device 1 follows source channel 2 of Device 2
  OUTPUT 3 of Device 1 follows source channel 3 of Device 2
Each side broadcasts its sources; each output follows by its own
entry - nothing is addressed to it.
The ritual is a SHORTCUT that fills the general table in the base: one
entry per follower endpoint, all naming the same source peer, channels straight across.
Consumers can buy 2 boards with NO central controller and be usable at
once; as devices are added, control can be re-arranged or expanded
through the table itself.

*/

// TOC Link configuration
// WHAT_LINK_APP_SENDS_VALUES (Nov 27, 2026): defined in THIS folder
// because the WHAT_RemoteControl app already broadcasts its physical inputs as sources,
// CMD_PWM_04 blocks on its own schedule - the link layer must not
// ALSO originate value broadcasts from WHAT_HardwareCheck (the two
// would send the same channels on different scales and fight). A host
// app that does NOT broadcast its own input sources (WHAT_Remote) leaves this
// undefined, and WHAT_HardwareCheck originates the broadcasts there.
#define WHAT_LINK_APP_SENDS_VALUES

#define _WHAT_NEW_LINK_HELD_TIME_DELAY  5000  // Time the network button must be held while in NetAlive before initiating a link
#define _WHAT_NEW_Link_TIME_DELAY 60000 // Only stay in new child mode for 60 seconds if not accepted earlier.
#define WHAT_LINK_RESULT_MS 5000 // Result-color hold (Gary, Dec 10, 2026): green for a join, red for a removal/reject - 5 seconds, not the shared 60 s join wait.
#define _WHAT_SOURCE_UPDATE_RATE 50
#define _WHAT_LINK_INPUT_UPDATE_RATE _WHAT_SOURCE_UPDATE_RATE   // Legacy name alias.   // minimum milliseconds between message

// TOC Link state
enum WHAT_LINK_State{
  WHAT_NO_LINK,
  WHAT_PRE_LINKING_INITIATED,
  WHAT_LINKING_INITIATED,
  WHAT_PRE_LINKING_WAITING,
  WHAT_PRE_LINK_REQUESTED,    // Another device might want to link with this device.
  WHAT_LINK_REQUESTED,    // Another device might want to link with this device.
  WHAT_REMOVE_LINK,        // the device this is already linked to is requesting a link again.  If the button is pressed, remove the link.
  WHAT_LINK_COMPLETED
};

// Group: WHAT_FullLink (instance gblFullLink) - the pairing ritual's own
// state (SPLIT, Nov 30, 2026: the entry table and its working state are
// gblLink, in WHAT.h; only the ritual's state lives here now).
struct WHAT_FullLink
{
  WHAT_LINK_State state = WHAT_NO_LINK;
  uint16_t peerAddress = 0xFFFF; // Captured at REQUEST/ACCEPT/REMOVE receipt (Dec 10, 2026): the ritual's peer. NOT gblJoining.sourceAddress - shared scratch every packet overwrites, which let an unlink clear/send to the wrong address when other traffic landed between request and press.
  bool cancelArmed = false; // Initiator cancel (Gary, Dec 10, 2026): set once the button is seen released in WHAT_LINKING_INITIATED, so the initiating hold itself cannot cancel; a fresh press then stops the sequence.
  uint32_t linkTimer = 0;   // The link machine's PRIVATE deadline timer (FIX, Nov 27, 2026). Every link state deadline lives here - NOT in gblScratch.timer1, which the network machine owns: a member's short button press (the join allow) used to arm the link layer's 5 s hold watch on that shared scratch and silently collapse the network machine's 60 s child-offer window to ~5 s, so a joining child's ACCEPT arrived after the parent had stopped listening for it (third-unit bench failure, Nov 27, 2026).
};
extern WHAT_FullLink gblFullLink;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT_FullLink.cpp.)

// ***************************
// TOC Global Variables
// (The pairing ritual keeps no other globals: the table is gblLink and
// the IO values are gblLinkIO, both in WHAT.h since the split.)

// TOC Link receive flags
// Group: WHAT_FullLinkRxFlags (instance gblFullLinkRxFlags) - the pairing
// ritual's "a message arrived" flags. (The table's flags are
// gblLinkRxFlags, in WHAT.h.)
// Member names are the command names from z_WHAT_Command.h, same rule as gblRxFlags.
struct WHAT_FullLinkRxFlags
{
  bool f_REQUEST_FULL_LINK_03 = false;
  bool f_ACCEPT_FULL_LINK_03 = false;
  bool f_REJECT_FULL_LINK_03 = false;
  bool f_REMOVE_FULL_LINK_03 = false;
};
extern WHAT_FullLinkRxFlags gblFullLinkRxFlags;   // (Library conversion, Dec 9, 2026: declared extern - defined once in WHAT_FullLink.cpp.)

// TOC Prototypes
// (Library conversion, Dec 9, 2026: the pairing ritual's entry points -
// WHAT_LINK_begin / Loop_WHAT_LINK are called by the app, and WHAT_LinkCheck
// is also called from the base (WHAT.cpp) while a link sequence holds the
// network state.)
void WHAT_LINK_begin (void);
void Loop_WHAT_LINK (void);
void WHAT_LinkCheck(void);

// TOC App link routines
// LIBRARY RITUAL / APP DETAILS (Gary, Dec 11, 2026): the library owns the
// linking mechanism - joined gate, button hold, lamps, request/accept/
// reject/remove, cancel and timeout. Once a link is confirmed, the APP
// routine decides which explicit follower entries to write for that source peer (followers,
// commands, channels, invert/value flags) through WHAT_LinkAdd. On unlink,
// the app routine removes the pattern it created. Return true when the
// app wrote/removed its pattern; false lets the library show failure.
typedef bool (*WHAT_LinkAppRoutine)(uint16_t _source);
void WHAT_SetLinkAppRoutines(WHAT_LinkAppRoutine _established, WHAT_LinkAppRoutine _removed);

// TOC App link queries
// EXPERIMENT (Dec 12, 2026): the ritual's two table questions -
// "does any entry name this source" (unlink vs link) and "is a blank
// entry available" (may a link start) - are answered by the app,
// which owns the table. No queries registered = no link can start
// and no source counts as followed; the ritual never invents entries.
typedef bool (*WHAT_LinkAppQuery)(uint16_t _source);
typedef bool (*WHAT_LinkAppBlankQuery)(void);
void WHAT_SetLinkAppQueries(WHAT_LinkAppQuery _followsSource, WHAT_LinkAppBlankQuery _hasBlankEntry);



#endif
