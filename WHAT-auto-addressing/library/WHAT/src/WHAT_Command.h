#ifndef __WHAT_COMMANDS_h_
#define __WHAT_COMMANDS_h_
#define WHAT_COMMAND_VERSION 27010201   // Jan 2, 2027 (Gary): source/follower vocabulary in naming dictionary; wire IDs unchanged. Prior Dec 31, 2026 (Gary): text replies 24 chars. Prior same day: FA/FB suffixes honest - fixed FA02 _03->_0E (14-byte block), variable text FA03/FB04/FB05 _03->_VAR; wire IDs unchanged. Prior same day: comment audit - FA/FB wire truth (caps, pacing, directed/broadcast, suffix exceptions), stale F0/F1 narratives labelled historical, counter F166, identity/children/address corrections; comments only. Prior Dec 30, 2026 (Gary): FA03 renamed REPLY_SETTING_DEF_TEXT_03 (was duplicate REPLY_SETTING_TEXT_03 with FB05, FB05 silently won); definition reply now carries current text value as part 2. Prior Dec 29, 2026 (Gary): FA/FB defined-setting scheme slice 1 - app declares settings (toggle/step/choice/text), configurator renders generic controls, FB01 value stream bindable; SET_TILE_MODE F276 retired, tile mode/step migrated to defined settings. Prior Dec 29, 2026 (Gary): SET_TILE_MODE_06 F276 analog tiles. Prior Dec 28, 2026 (Gary): '15+' abilities count - a count nibble of 15 means 15 OR MORE; library validation accepts endpoint indexes beyond 15 when the declared count is 15+ (app handles/rejects), rejects beyond a count under 15; configurator labels 15+, enumerates 1-15, heard 16+ appear, channel entry box binds 16-254 directly. Prior: Dec 28, 2026 (Gary): endpoint-command ruling - a link entry names its endpoint by endpoint-COMMAND + endpoint-index 1-254 (tile = CMD_VIRT_DISP_04/index, FET_LOW 3 = CMD_PHYS_FET_LOW_04/3, RGB 1/aura = CMD_PHYS_RGB_05/1); the 26122802 endpoint space bits (tiles 0x41..) are REMOVED. Command names clarify to CMD_PHYS_/RPLY_PHYS_/CMD_VIRT_/RPLY_VIRT_ + ability; suffix = total block bytes. SET/REPLY_LINK_ENTRY gain the endpoint-command byte (_0C); GET_LINK_ENTRY suffix honest (_04). Relationship-constants comment updated to WHAT_ADULT_CHILD / WHAT_HOUSE_GUEST names (Gary, Dec 28, 2026; comment only).

// TOC Naming dictionary
// NAMING DICTIONARY (Gary, Dec 28, 2026 - read this first;
// vocabulary Jan 2, 2027):
//   Information has a source and followers. Configuration has
//   a destination. A broadcast stream is a SOURCE; an endpoint
//   whose link entry names that source is a FOLLOWER. Reserve
//   "destination" for directed configuration and the literal
//   frame-destination field. Physical pin names (AI/DI/DO, FET
//   output) still name hardware. CMD/RPLY wire names unchanged.
//   CMD_PHYS_<ability>_<nn>   7x  physical command   (a source value:
//                                   a physical input event, or a value a
//                                   physical follower may follow)
//   RPLY_PHYS_<ability>_<nn>  8x  physical reply     (ACTUAL state,
//                                   itself a source followers may follow)
//   CMD_VIRT_<ability>_<nn>   Ax  virtual command    (a virtual source's
//                                   value, e.g. a tile press / color pick)
//   RPLY_VIRT_<ability>_<nn>  Bx  virtual reply      (a virtual follower's
//                                   standing actual state, also a source)
//   <ability> = low nibble: 0 TMPTR, 1 AI, 2 DI, 3 DO, 4 LED, 5 RGB,
//   6 FET_LOW, 7 FET_HI, 8 TRIAC, 9 PWM, A DISP (see Ability dictionary).
//   <nn> = TOTAL block bytes for ability families and newer F-page
//   commands: [length][command][data...] counted whole (length byte
//   and command byte(s) included), in hex. A 2-byte command counts
//   both bytes. Example: CMD_PHYS_RGB_05 is the 5-byte block
//   [05][75][channel][colorLo][colorHi]. Variable-length blocks
//   carry _VAR instead of a length (FA03/FB04/FB05 text, Dec 31,
//   2026). HONEST EXCEPTION: some older F-page identifiers still
//   carry a legacy suffix that is NOT the block length, and a few
//   decimal-looking suffixes predate the hex law; the wire layout
//   in each section comment is authoritative for those.
//   Channel byte (ability families): 1-254; 0 and 255 reserved/none.
// ABILITIES COUNT '15+' (Gary, Dec 28, 2026): each ability count is
//   ONE nibble in the abilities word. 0-14 is the exact count; 15
//   means 15 OR MORE (counts saturate at 15, never wrap). A device
//   declaring 8 FET_LOW rejects a link entry naming FET_LOW 9; a
//   device declaring 15+ accepts FET_LOW 25 into its link table and
//   the APP handles or rejects it - the library does not know the
//   true count past 15, and does not pretend to. Same law for stream
//   channels in the configurator: declared candidates enumerate
//   1-15, a channel entry box binds 16-254 directly, and heard
//   channels past 15 appear as heard rows. DISP count is 4-tile
//   PAGES, so tile endpoint indexes run 1..count*4 under 15+.
// ENDPOINT-COMMAND LINK ENTRIES (Gary, Dec 28, 2026):
//   A link entry is: entry#, endpoint-command, endpoint-index (1-254),
//   source address (2 bytes, little-endian), stream-command (2 bytes,
//   little-endian - 85 00 is RPLY_PHYS_RGB_05, 61 F2 is F261), channel
//   (1-254), flags. The endpoint-command names the IDENTITY family of
//   the thing being bound - the CMD_ of its family, never a reply:
//   a display tile is CMD_VIRT_DISP_04 (AA) + tile index, FET_LOW 3 is
//   CMD_PHYS_FET_LOW_04 (76) + 3, RGB 1 / the aura is CMD_PHYS_RGB_05
//   (75) + 1. There are no endpoint space bits and no 0x41-style tile
//   bytes any more (26122802, removed same day): identity is the pair
//   (endpoint-command, endpoint-index), so FET_LOW 3 and RGB 3 and
//   tile 3 are three different endpoints with no overlap to arbitrate.
//   The stream-command matches EXACTLY - no family/page wildcard: an
//   entry watching 75 does not hear A5, and one watching 85 hears
//   neither. Information has a source and followers; each follower's
//   own entry decides. Configuration has a destination.
// ESCAPE LAW (Gary, Dec 28, 2026): a command byte greater than 0xEF
//   means another command byte follows. That is how the F0/F1/F2/F3/
//   FA/FB/FE pages already work on the wire ([len][F2][61][data...] is
//   command F261), and it is the only expansion path: a future command
//   needing more room escapes the same way, byte by byte. In a link
//   entry the endpoint-command field is ONE byte today, so an escaped
//   (greater than 0xEF) endpoint-command cannot be stored yet and is
//   rejected with a log line, never truncated into a wrong identity.
//   The stream-command field is two bytes and already carries escaped
//   page commands in little-endian form (61 F2).

// ***************************
// TableOfContents:
// TOC Naming dictionary
// TOC One-byte commands
// TOC Ability family commands
// TOC Page F0 network commands
// TOC Join requests from a preemie
// TOC Join responses from the network
// TOC Return proof commands
// TOC Identity commands

// TOC Ability dictionary
// TOC Network and communications requests
// TOC Replies
// TOC Full link commands
// TOC Page F1 security commands
// TOC FA/FB defined settings
// ***************************

// TOC FA/FB defined settings
// FA/FB DEFINED SETTINGS (Gary, Dec 29, 2026): an app declares its own
// configurable settings; the configurator asks, renders generic
// controls, and sets values - no library/configurator change per app
// feature (the anti-Proprietary-B: the definition travels with the
// device, CANopen-dictionary style at WHAT size). FA = definition
// page, FB = defined commands in use. FE stays proprietary.
// Kinds: 0 toggle (0/1; a set coerces any nonzero to 1), 1 step-value
// (int16 min/max/step; a set snaps to the step grid when step > 1,
// then clamps to min/max, so a clamped value can land off-grid),
// 2 choice-list (value = choice index), 3 text. Caps (Gary, Dec 31,
// 2026): text storage, FB04 acceptance, and FA03/FB05 replies are
// all 24 chars - a 24-char reply block is 30 bytes and rides alone
// without the rolling counter (builder exception in WHAT.cpp).
// Setting names should be 24 chars or fewer; declare does not check,
// and the wire carries at most 48 (two 24-char chunks). Choice labels
// truncate to 24 chars with no continuation; keep choice count well
// under 240 (part byte is 16+i). One text part per packet - a 32-byte
// payload with the 5-byte rolling counter reserved cannot carry a
// name plus choices in one block.
// NA/ERROR sentinels (J1939 style): value 0x7FFF = not available,
// 0x7FFE = error. A DIRECTED wire set carrying a sentinel is
// rejected, never stored; a broadcast FB01 sentinel is ignored.
// (App-local WHAT_SetSettingValue does not range/sentinel-check -
// the app owns what it stores/broadcasts.) Status byte: 0 ok,
// 1 not available (defined, not currently emitted - a text setting
// read by FB02 returns value NA with status ok), 2 error/rejected,
// 3 unknown setting id.
// Wire (block = [len][FA/FB][nn][data...]; fixed-length suffix =
// total block bytes in hex, _VAR = variable-length text block):
//  FA01 GET_SETTING_DEFS_04 directed (4-byte block), data: startId
//       (0 = all, 1-254 = that one, 0xFF = count/end only). Ask on
//       device-page open; configurator re-asks after 5 s of silence
//       until the end marker. One definition reply in flight per
//       node - a new ask replaces it. Unknown id: only FA04 returns.
//       Definition replies: first block immediate, later blocks
//       paced 40 ms apart. FA02/03/04/FB03/FB05 have no library
//       receive handler; they are for configurator/app (tap) use.
//  FA02 REPLY_SETTING_DEF_0E fixed 14-byte block (_0E = 14),
//       data: id, kind, choiceCount, min int16 LE, max int16 LE,
//       step int16 LE, value int16 LE. By kind: toggle 0/1/1,
//       choice 0/(count-1)/1, text 0/0/0 with value NA. Header
//       only; name/choice text follows in FA03 parts, in order:
//       name part 0, name part 1 only if name > 24 chars, choice
//       parts 16+i, then part 2 current text (text kind only).
//  FA03 REPLY_SETTING_DEF_TEXT_VAR variable 6-30 byte block,
//       data: id, part, text (max 24 chars) + 0.
//       part 0/1 = name chunks 0/1 (24 chars each);
//       part 2 = current text value (text kind only, Dec 30, 2026);
//       part 16+i = choice label i.
//  FA04 REPLY_SETTING_DEFS_END_05 data: totalCount, nextId
//       (0xFF = done; always sends all requested, nextId 0xFF).
//  FB01 SET_SETTING_VALUE_06 data: id (= channel), value int16 LE.
//       DIRECTED = set this setting; the node answers FB03 and
//       rebroadcasts FB01 immediately. BROADCAST = numeric value
//       stream: followable in a link entry as stream-command FB01,
//       channel = setting id; each follower gates on its link table.
//       Text settings have no FB01 stream. Delivered values clamp
//       to 0-100 at primary endpoints; negative values can arrive
//       large at non-primary endpoints - bind percent-like values.
//  FB02 GET_SETTING_VALUE_04 directed, data: id (0xFF = all).
//       Replies are immediate; id 0xFF sends one FB03 per setting,
//       unpaced. FB03 REPLY_SETTING_VALUE_07: id, value LE, status.
//  FB04 SET_SETTING_TEXT_VAR variable directed (5-29 byte block),
//       data: id, text (accepted to 24 chars) + 0;
//       answers FB05 immediately. FB05 REPLY_SETTING_TEXT_VAR
//       variable 6-30 bytes: id, status, text (max 24) + 0.
#define GET_SETTING_DEFS_04       0xFA01
#define REPLY_SETTING_DEF_0E      0xFA02
#define REPLY_SETTING_DEF_TEXT_VAR 0xFA03
#define REPLY_SETTING_DEFS_END_05 0xFA04
#define SET_SETTING_VALUE_06      0xFB01
#define GET_SETTING_VALUE_04      0xFB02
#define REPLY_SETTING_VALUE_07    0xFB03
#define SET_SETTING_TEXT_VAR       0xFB04
#define REPLY_SETTING_TEXT_VAR     0xFB05
#define WHAT_SETTING_KIND_TOGGLE 0
#define WHAT_SETTING_KIND_STEP   1
#define WHAT_SETTING_KIND_CHOICE 2
#define WHAT_SETTING_KIND_TEXT   3
#define WHAT_SETTING_VALUE_NA    0x7FFF  // Not available (J1939 style).
#define WHAT_SETTING_VALUE_ERROR 0x7FFE  // Error (J1939 style).
#define WHAT_SETTING_STATUS_OK      0
#define WHAT_SETTING_STATUS_NA      1
#define WHAT_SETTING_STATUS_ERROR   2
#define WHAT_SETTING_STATUS_UNKNOWN 3


//#include "z_WHAT_Command.h"

/* W.H.A.T.
 *  - Holds the common command list.
 *  - Not all commands are supported in every hardware set.
 *  - for compatability, commands should be chosen from this list.
*/

// WHAT message definitions

// General Purpose information: //
#define GOODMORNING_02          0x00 // 1 byte length, 1 byte command
#define GOODNIGHT_02            0x01 // 1 byte length, 1 byte command
#define I_ARRIVEDHOME_02        0x02 // 1 byte length, 1 byte command
#define I_LEAVINGHOME_02        0x03 // 1 byte length, 1 byte command
#define EVERYONELEAVING_02      0x04 // 1 byte length, 1 byte command
#define ALL_AWAY_X_HOURS_03     0x05 // 1 byte length, 1 byte command, 1 byte Number of hours
#define ALL_AWAY_X_DAYS_03      0x06 // 1 byte length, 1 byte command, 1 byte Number of days
#define LEAVE_FOR_VACATION_02   0x07 // 1 byte length, 1 byte command
#define ARRIVE_FROM_VACATION_02 0x08 // 1 byte length, 1 byte command
#define TYPICAL_SCHEDULE_03     0x09 // 1 byte length, 1 byte command, 1 byte TypicalScheduleNumber 
#define ALTERNATE_SCHEDULE_03   0x0A // 1 byte length, 1 byte command, 1 byte AlternateScheduleNumber

// 0x3? reserved for more general purpose commands.
#define LOCAL_TIME01_05         0x30    // 1 byte length, 1 byte command,Local time for this location H,M,S
#define LOCAL_TIME02_05         0x31    // 1 byte length, 1 byte command,Secondary Local time for this location H,M,S
#define LOCAL_TIME_NTPv4_06     0x35       //1 byte length, 1 byte command,4 byte NTPV4 format TIMESTAMP (excludes fractional seconds)  //Seconds since Jan 1,1900
#define LOCAL_TIME01_NTPv4_ERA_08   0x36 // 1 byte length, 1 byte command,8 byte NTPV4 format TIMESTAMP (Upper 32 bits is ERA)(excludes fractional seconds) //Seconds since Jan 1,1900

#define UNIV_TIME_NTPv4_06      0x38        //1 byte length, 1 byte command,4 byte NTPV4 format TIMESTAMP (excludes fractional seconds)  //Seconds since Jan 1,1900
#define UNIV_TIME01_NTPv4_ERA_08   0x39  // 1 byte length, 1 byte command,8 byte NTPV4 format TIMESTAMP (Upper 32 bits is ERA)(excludes fractional seconds) //Seconds since Jan 1,1900

#define LOCAL_DATE_NTPv4         0x3D
#define LOCAL_DATE_NTPv4_ERA_10  0x3E  // 1 byte length, 1 byte command,8 bytes This is an invalid 64 bit format. Upper 32bit is Era, lower is seconds since January 1,1900

#define WAKE_TIME_00_05         0x40    // 1 byte length, 1 byte command,NEXT alarm, H,M,S     // 1 byte command, 3 byte of data (thus 5 total bytes)
#define WAKE_TIME_01_05         0x41    // 1 byte length, 1 byte command,Second alarm, H,M,S   // 1 byte command, 3 byte of data (thus 5 total bytes)
#define WAKE_WEEK_01_06         0x45    // 1 byte length, 1 byte command,BULK Alarm times for monday-sunday H,M,S,(SMUWRFA)  (mask for Sunday,Monday...)     // 1 byte command, 4 byte of data (thus 6 total bytes)
#define WAKE_WEEK_02_06         0x46    // 1 byte length, 1 byte command,BULK Alarm times for monday-sunday H,M,S,(SMUWRFA)  (mask for Sunday,Monday...)     // 1 byte command, 4 byte of data (thus 6 total bytes)
#define WAKE_WEEK_03_06         0x47    // 1 byte length, 1 byte command,BULK Alarm times for monday-sunday H,M,S,(SMUWRFA)  (mask for Sunday,Monday...)     // 1 byte command, 4 byte of data (thus 6 total bytes)
#define WAKE_DATE_13            0x4A    // 1 byte length, 1 byte command, Alarm time H,M,S + 8-byte date = 13 decimal total (legacy decimal suffix, not hex _0D)

// TOC One-byte commands
// TOC Ability family commands
// ABILITY FAMILY COMMANDS (Gary, Dec 27-28, 2026 redesign):
// Command low nibble = ability (see Ability dictionary). Pages:
// 7x physical commands (source values are commands: a switch/dimmer/level
// change is an event asking the system to act), 8x physical replies
// (actual states are replies: a FET turned on reports a source stream),
// Ax virtual commands, Bx virtual replies. Cx/Dx/Ex free; named
// commands mostly <0x60; F0/F1/F2/F3/FA/FB/FE pages unchanged.
// Block: [length][command][channel][value...]. Channel = index
// 1-254 (0 and 255 reserved/none). One command per family - no
// ANALOG01/02/03, no bulk masks; packet builder crams per-channel
// blocks into one transmit. Suffix = total block bytes, always.
// Virtual AI value is percent uint8 (CMD_VIRT_AI_04/RPLY_VIRT_AI_04);
// physical AI is float volts. Creator transmits A5 (virtual RGB
// command); a tile bound to A5 broadcasts B5 (virtual state); a
// physical RGB bound to A5 broadcasts 85 (physical state); a tile
// may bind to 85 from any source to reflect actual state. Endpoint
// identity rides the CMD_ of the family (Naming dictionary above):
// tile = AA/index, FET_LOW 3 = 76/3, RGB 1 = 75/1.
// Expansion is the escape law (Naming dictionary): a command byte
// greater than 0xEF means another command byte follows; ability
// 0xFF is RESERVED for a next ability page - not implemented; a
// 0xFF first byte parses as an escaped 2-byte command and is skipped.
// Abilities 11-15 reserved in each page (7B-7F, 8B-8F, AB-AF, BB-BF).
// LEGACY retired Dec 28, 2026 (superseded, IDs reused by families):
// TEMPERATURE01_DEG_C/F_03, CMD/REPLY_ANALOG01-03_06, CMD/REPLY_DIG01-03_04,
// CMD/REPLY_LIGHTS01-03_04, CMD_COLOR00-02_05, REPLY_COLOR01-02_05,
// CMD_COLOR0n_08, CMD/REPLY_FET01-03_04, CMD/REPLY_TRIAC01-03_04,
// CMD_PWM01_04, CMD_PWM02/03_05, REPLY_PWM01-03_04.
// 7x physical commands:
#define CMD_PHYS_TMPTR_04 0x70  // [len][cmd][channel 1-254][int8 degF]
#define CMD_PHYS_AI_07 0x71  // [len][cmd][channel 1-254][float32 volts LE]
#define CMD_PHYS_DI_04 0x72  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_PHYS_DO_04 0x73  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_PHYS_LED_04 0x74  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_PHYS_RGB_05 0x75  // [len][cmd][channel 1-254][uint16 RGB565 LE]
#define CMD_PHYS_FET_LOW_04 0x76  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_PHYS_FET_HI_04 0x77  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_PHYS_TRIAC_04 0x78  // [len][cmd][channel 1-254][uint8 percent]
#define CMD_PHYS_PWM_04 0x79  // [len][cmd][channel 1-254][uint8 percent]
#define CMD_PHYS_DISP_04 0x7A  // [len][cmd][channel 1-254][uint8 percent/state]
// 8x physical replies (actual state):
#define RPLY_PHYS_TMPTR_04 0x80  // [len][cmd][channel 1-254][int8 degF]
#define RPLY_PHYS_AI_07 0x81  // [len][cmd][channel 1-254][float32 volts LE]
#define RPLY_PHYS_DI_04 0x82  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_PHYS_DO_04 0x83  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_PHYS_LED_04 0x84  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_PHYS_RGB_05 0x85  // [len][cmd][channel 1-254][uint16 RGB565 LE]
#define RPLY_PHYS_FET_LOW_04 0x86  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_PHYS_FET_HI_04 0x87  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_PHYS_TRIAC_04 0x88  // [len][cmd][channel 1-254][uint8 percent]
#define RPLY_PHYS_PWM_04 0x89  // [len][cmd][channel 1-254][uint8 percent]
#define RPLY_PHYS_DISP_04 0x8A  // [len][cmd][channel 1-254][uint8 percent/state]
// Ax virtual commands:
#define CMD_VIRT_TMPTR_04 0xA0  // [len][cmd][channel 1-254][int8 degF]
#define CMD_VIRT_AI_04 0xA1  // [len][cmd][channel 1-254][uint8 percent (virtual)]
#define CMD_VIRT_DI_04 0xA2  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_VIRT_DO_04 0xA3  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_VIRT_LED_04 0xA4  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_VIRT_RGB_05 0xA5  // [len][cmd][channel 1-254][uint16 RGB565 LE]
#define CMD_VIRT_FET_LOW_04 0xA6  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_VIRT_FET_HI_04 0xA7  // [len][cmd][channel 1-254][uint8 state/percent]
#define CMD_VIRT_TRIAC_04 0xA8  // [len][cmd][channel 1-254][uint8 percent]
#define CMD_VIRT_PWM_04 0xA9  // [len][cmd][channel 1-254][uint8 percent]
#define CMD_VIRT_DISP_04 0xAA  // [len][cmd][channel 1-254][uint8 percent/state]
// Bx virtual replies (virtual state):
#define RPLY_VIRT_TMPTR_04 0xB0  // [len][cmd][channel 1-254][int8 degF]
#define RPLY_VIRT_AI_04 0xB1  // [len][cmd][channel 1-254][uint8 percent (virtual)]
#define RPLY_VIRT_DI_04 0xB2  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_VIRT_DO_04 0xB3  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_VIRT_LED_04 0xB4  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_VIRT_RGB_05 0xB5  // [len][cmd][channel 1-254][uint16 RGB565 LE]
#define RPLY_VIRT_FET_LOW_04 0xB6  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_VIRT_FET_HI_04 0xB7  // [len][cmd][channel 1-254][uint8 state/percent]
#define RPLY_VIRT_TRIAC_04 0xB8  // [len][cmd][channel 1-254][uint8 percent]
#define RPLY_VIRT_PWM_04 0xB9  // [len][cmd][channel 1-254][uint8 percent]
#define RPLY_VIRT_DISP_04 0xBA  // [len][cmd][channel 1-254][uint8 percent/state]
#define CMD_PWM_04 CMD_PHYS_PWM_04   // LEGACY alias (Dec 28, 2026): WHAT_FullLink.cpp still names the old spelling; delete this alias when that file is renamed to CMD_PHYS_PWM_04. No other old family names are kept - every other user was renamed in 26122803.
#define WHAT_ABILITY_ESCAPE 0xFF  // Ability byte FF = next ability page follows (Gary, Dec 28, 2026).
#define WHAT_CMD_ABILITY(_cmd) ((_cmd) & 0x0F)  // Low nibble of a 7x/8x/Ax/Bx family command.
#define WHAT_CMD_IS_FAMILY(_cmd) (((_cmd) >= 0x70) && ((_cmd) <= 0xBF) && (((_cmd) & 0x0F) <= 10))

#define NETWORK_CREATIONPAGE 0xF000		// Network creation commands.	
#define COMMAND_PAGEF1 0xF100   		// Security commands - Page 1.  Page 1 command is next byte, thus #bytes,0xF1,Command,data
#define COMMAND_PAGEF2 0xF200   		// Configuration/management commands - Page 2 (Gary, Dec 25, 2026).  Page 2 command is next byte, thus #bytes,0xF2,Command,data
#define COMMAND_PAGEF3 0xF300  		// Reserved future subject - Page 3 (Gary, Dec 25, 2026).  Page 3 command is next byte, thus #bytes,0xF3,Command,data
#define DEFINITION_PAGEFA 0xFA00  	// Support for new commands can be defined using this command page.
#define DEFINED_COMMAND_PAGE 0xFB00	// Commands defined in FA are used in this page.
#define UNDEFINED_PAGEFE 0xFE00  // Any users can send any proprietary commands they like on this page.  other devices will not necessarily accept these commands.

// TOC Page F0 network commands
// *************************************page F0 commands ***************************************
// ************************************ Network Creation ***************************************
/* HISTORICAL (pre-Step-1) narrative - timings, message names and
* offer contents below do NOT describe the current join machine;
* the define comments and WHAT.cpp are authoritative. Kept for
* design history only (labelled Dec 31, 2026).
*	Network creation:	- This is all built into WHAT.ino, and enabled by #define AUTO_ADDRESSING
*	All new devices are programmed with PANID FFFF and source address FFFF (considered a preemie)
*   When a device recognizes it is a preemie (PANID and SA are FFFF), it will periodically send a "REQUEST_JOIN_NETWORK_02" message.
*
*	Addressing is done in the following manner: (Hierarchy expands to more significant digits)
*			Device that forms network is assigned address "0x0000"
*			First child becomes address "0x0001", 2nd child "0x0002" etc...
*			A child of the first child device becomes "0x0011", 2nd child of the first device is "0x0021" etc...
*			A (grand)child of the SECOND child is address "0x0012", 2nd child OF THE 2nd child is "0x0022"
*				A great-grand child - for example, a child of the 3rd (grand)child of the 2nd child would be address "0x0132"
*			Device 0x0000 is the only device that does not have a parent.
*			Address is trunk nibble + path nibbles; there is no 0x3FFF ceiling in current code (offers run below 0xFFFF).
*			Address used as source address will be the address responded to as a destination address.
*
*	Preemie device sends a REQUEST_JOIN_NETWORK_03 message Every 5 seconds 
*			If network NOT seen, blink network light and send request at 1Hz
*			If PROPOSE_CHILD_NUMBER_06 seen, blink at 10Hz and request rate slows to every 10 seconds.
*			If NETWORK_ALLOW_PREEMIE message is seen (after at least 1 second wait) make network light solid on.
*       - the preemie selects the lowest address offered on this PANID
*       - If the PANID does not match the PANID from the NETWORK_ALLOW_PREEMIE message, revert the state to REQUEST_JOIN_NETWORK_03
*     When ACCEPT_PARENT_08 is seen, the preemie turns off its network light, and becomes a mature device.
*     the new parent sends NETWORK_JOIN_COMPLETE_03
*     New child now uses its new address and latchkey to ask parent for the security key.

*	If a mature device ((non-preemie) one that has already joined a network or created a network) receives 
* a "REQUEST_JOIN_NETWORK_03" (from a preemie):
*			- Sends a NETWORK_ALERT_PREEMIE message so other devices know a preemie is joining (so they can blink their network light)
*						- This has an advantage of identifying addresses that can see the preemie
*			- Begins blinking its network light
*			- Determines if it has a child address available (ChildMask <0x0F) (each device can have up to 14 children; slot 0 is itself)
*			- Sends a PROPOSE_CHILD_NUMBER_06 message which includes:
*					Proposed child address
*					Proposed Latchkey value
*					Proposed relationship value
*	Devices with addresses less than 0x1100 (so no grand-children or great-grand children)when NETWORK_ALERT_PREEMIE message is seen:
*			- Blink their network light
*			- Monitor their network button for the next 30 seconds
*			- If their button is PRESSD AND RELEASEd, send a NETWORK_ALLOW_PREEMIE message.
*			- If their button is HELD (longer than 1 second) - send a NETWORK_JOIN_ABORT message.
*			- Security measures are monitored to verify no hi-jack,join-on,add-on, or lost child conditions have been breeched.
*				- Breeched security sends a NETWORK_JOIN_ABORT message.
*				- All devices will revert to non-network joining mode upon receipt of that message.
* 	Upon receiving a NETWORK_ALLOW_PREEMIE_04 message:
*			- The preemie device waits for 1 full second, while recording PROPOSE_CHILD_NUMBER_06 messages from the network.
*			- Received PROPOSE_CHILD_NUMBER_06 will be recorded.
*			- Additional received PROPOSE_CHILD_NUMBER_06 will over-write stored value **IF** the source address of the sender is LOWER than previous messages.
*	After 1 second, the preemie sends ACCEPT_PARENT_08 message:
*			- uses the PANID of the network
*			- Uses the chosen source address from those proposed.
*			- Sends  CONFIRM_NEW_CHILD_03 message.	
*				- network devices other than the specified parent have the same reaction as NETWORK_JOIN_ABORT
*
*  PREEMIES that do NOT get a response to REQUEST_JOIN_NETWORK_02, or see NETWORK_ALERT_PREEMIE, 
*			Repeat message every 10 seconds.
*
*  PREEMIES that RECIEVE a REQUEST_JOIN_NETWORK_02,
*			Stop broadcasting the message
*			Create its own network, becoming address 0x0000
*			send a ACCEPT_PARENT_08 message.
*				if not accepted within 30 seconds, reverts to preemie, and sends NETWORK_JOIN_ABORT_03.
*
*  NEW_PARENT will send NETWORK_JOIN_COMPLETE_03.
*     - All devices will leave NETWORK_ALERT_PREEMIE and/or NETWORK_ALLOW_PREEMIE_04 mode, and return to normal operation.
*
*/

// TOC Join requests from a preemie
//New device joining network (preemie) (corresponding responses from network in the 0xF01? section)
#define REQUEST_JOIN_NETWORK_03  0xF001 // 1 byte length, 2 byte command, 2 byte preemie temp ID, 1 byte flags   // preemie requests joining network listed in PANID (invalid for PAN 0xFFFF). STEP 1 (Nov 24, 2026): the temp ID is a random per-attempt ID that binds this join attempt - offers, the allow, and the accept must echo it, so a second preemie (or a jokester) cannot claim-jump the allow window. PROPOSED (Nov 25, 2026): a trailing flags byte was appended (older builds simply do not read it) - flag 0x01 means the preemie powered on with its network button held and is offering itself as a REPLACEMENT for a lost child; only the parent holding that lost record may answer it with a replacement offer, and only with its own network button.
#define CHOOSE_NETWORK_05        0xF003 // RESERVED/unimplemented: no sender or handler in current library. // 1 byte length, 2 byte command, 2 byte PANID - PANID of 0xFFFF must be used in transmission.  Other networks should send NETWORK_JOIN_ABORT_03 to stop trying to join this device.
               // Preemie assigns itself the PANID of this network for further connection activities.
#define ACCEPT_PARENT_06         0xF005 // 1 byte length, 2 byte command, 2 byte parent, 4 byte latchkey, 1 byte relation type, 4 byte confirm nonce, 2 byte preemie temp ID // preemie accepts offer from parent, and proposes latch key value. STEP 1 (Nov 24, 2026): latchkey is now 32 bits and randomly generated (was 16 bits from millis()); the nonce lets the parent prove it holds the latchkey in NETWORK_JOIN_COMPLETE_03 without ever re-sending it; the temp ID must match the one in this preemie's REQUEST_JOIN_NETWORK_03.
#define REQUEST_SECURITY_KEY_03  0xF007 // RESERVED/unimplemented: no sender/handler; key is parent-pushed wrapped (SECURITY_KEY_GIVE) plus GET_SECURITY_KEY_03 resync.

// TOC Join responses from the network
//New device is joining network (mature response)  (see requests from child in the 0x0? section)
#define NETWORK_ALERT_PREEMIE_03	  0xF011	  // 1 byte length, 2 byte command, 2 byte preemie temp ID  // A preemie is trying to gain access to the network. STEP 1 (Nov 24, 2026): carries the temp ID from the preemie's search, so members who missed the search itself can still bind their offers to this join attempt.
#define NETWORK_ALLOW_PREEMIE_04	  0xF013	  // 1 byte length, 2 byte command, 1 byte confirm/deny, 2 byte preemie temp ID. Any network button can be pressed to allow the addition of a preemie.  this message provides that indication. STEP 1 (Nov 24, 2026): the temp ID echo lets the preemie verify this allow is for ITS join attempt.
#define PROPOSE_CHILD_NUMBER_05     0xF015    // 1 byte length, 2 byte command, 2 byte proposed child address, 2 byte preemie temp ID, 1 byte flags // Any device that has open child slots replies to request (REQUEST_JOIN_NETWORK_02). STEP 1 (Nov 24, 2026): the temp ID echo binds the offer to one specific preemie. PROPOSED (Nov 25, 2026): a trailing flags byte was appended (older builds simply do not read it) - flag 0x01 means this offer is a REPLACEMENT offer: the proposed address is the offerer's own lost child's address, and a preemie that declared replacement intent takes it ahead of any ordinary offer.

#define NETWORK_JOIN_COMPLETE_03    0xF020   // 1 byte length, 2 byte command, 2 byte child address, 4 byte proof  // Sent by new parent (Birth Announcement). STEP 1 (Nov 24, 2026): the proof is WHAT_Mix32(latchkey, confirm nonce, PANID|child address) - the parent proves it received and stored the latchkey WITHOUT re-transmitting it (the old format echoed the latchkey itself).
#define NETWORK_JOIN_ABORT_03		    0xF022	 // 1 byte length, 2 byte command  //the button was HELD on some device on the network being joined.
#define NETWORK_HEARTBEAT_03        0xF024   // 1 byte length, 2 byte command  // STEP 1 (Nov 24, 2026): liveness heartbeat. A member that has transmitted nothing for WHAT_HEARTBEAT_INTERVAL_MS broadcasts this, so silence on the network always means absence, never just quiet. No reply, no action on receipt - the generic same-PANID reception already resets the alive timer.
#define ABANDON_CHILD_05            0xF026   // 1 byte length, 2 byte command, 4 byte proof. (destination is parent address, source is child) STEP 1 (Nov 24, 2026): the proof is WHAT_Mix32(latchkey, child address, parent address) - the latchkey itself is no longer transmitted (the old format sent it in the clear).
#define REPLY_ABANDON_CONFIRM_03    0xF028   // 1 byte length, 2 byte command. (destination is the leaving child, source is the parent) PROPOSED (Nov 25, 2026): the parent's answer to ABANDON_CHILD_05, sent only after the child's slot has been blanked AND saved to EEPROM - so a device resetting to preemie knows its release is durable before it wipes itself. The leaver re-sends its abandon a bounded number of times waiting for this, then resets anyway: leaving is a local act and is never hostage to the parent. No proof field - a forged confirm can only make the leaver wipe itself slightly early, which it was about to do regardless.

// TOC Return proof commands
#define REQUEST_PROOF_03            0xF02A   // 1 byte length, 2 byte command, 4 byte nonce. (destination is the claimant, source is the challenger) RETURN PROOF (Nov 29, 2026): a device holding a latchkey for the claimant's address asks the claimant to prove it holds the same key - sent when a lost child is heard again (return-from-lost), before the parent counts it as back. The nonce is fresh per challenge (WHAT_Random32), so an old answer can never be replayed against a new challenge.
#define REPLY_PROOF_03              0xF02C   // 1 byte length, 2 byte command, 4 byte nonce echo, 4 byte proof. (destination is the challenger, source is the claimant) The proof is WHAT_Mix32(latchkey, nonce, PANID|claimant address) - the same construction as NETWORK_JOIN_COMPLETE_03, so the latchkey itself never crosses the air.
#define REJECT_PROOF_03             0xF02E   // 1 byte length, 2 byte command, 4 byte nonce, 4 byte failed proof. (destination is the claimant, source is the challenger) RETURN PROOF (Nov 29, 2026): the challenger's answer when a REPLY_PROOF_03 does not verify. It names the failed attempt - the nonce and the exact proof value that failed - so the claimant can tell a genuine rejection of ITS answer from noise. A claimant whose own answer is rejected concludes its claim to its address is dead and resigns itself to preemie (see Rx_REJECT_PROOF_03 in z_WHAT.ino). The count is WHAT_PROOF_MAX_REJECTS (z_WHAT.h) - 1 since Nov 30, 2026 (Gary's ruling: a counted rejection is bound to a live challenge's nonce, so it cannot be sent accidentally; one is a trustworthy signal).
#define FORGET_ADDRESS_03           0xF032   // 1 byte length, 2 byte command, 2 byte forgotten address. (destination is broadcast, source is the parent that confirmed the abandon) FORGET ON ABANDON (Nov 30, 2026, Gary's ruling): when a parent confirms a verified ABANDON_CHILD_05 it broadcasts this notice, and every device clears its link-table entries naming the departed address - link entries leave by the device's own verified act, exactly as child records do. ABANDON ONLY: a lost declaration never triggers it (a lost child may return, and a replacement at a lost address keeps its inherited entries). No proof field: a forged notice can only erase link entries, which a configurator or the pairing ritual can rewrite - it grants no authority.

#define PARENT_GIVE_SECURITY_KEY_17 0xF030  // RETIRED/unused, superseded by SECURITY_KEY_GIVE_03 (F168 wrapped give). Legacy decimal suffix.

// TOC Identity commands
// IDENTITY / WHOAMI (Dec 1, 2026, Gary's design): a configurator (Teensy/PC) can census the
// network in human terms - what a node IS (abilities), what it is CALLED (whoami), what code
// it runs, and who its parent is. Source addresses are not human-compliant; this is the fix.
// The GET carries one selector byte, a parts mask (the GET_LINK_ENTRY_04 selector precedent):
// 1 = the abilities reply, 2 = the whoami reply, 3 = both. Directed asks one node;
// broadcast asks everyone (members only), replies paced from the loop with an address-keyed
// stagger, like the link census. The abilities reply's data area is 24 bytes: version (4, BCD -
// the bytes read as the date, e.g. 0x26 0x11 0x30 0x04), abilities word (8, see the Ability
// dictionary below), parent address (2, high byte first), named-command mask (2 LE), then 8 spare zero bytes. The whoami reply carries the node's name as bytes ending in a 0
// byte (names are capped at 24 characters, so name + 0 always fits one packet).
#define GET_IDENTITY_03             0xF234   // 1 byte length, 2 byte command, 1 byte selector (parts mask: 1 abilities, 2 whoami, 3 both)
#define REPLY_ABILITIES_03          0xF236   // 1 byte length, 2 byte command, 24 bytes of abilities data (4 version BCD, 8 abilities word, 2 parent high/low, 2 named-mask LE, 8 spare zero)
#define REPLY_WHOAMI_03             0xF238   // 1 byte length, 2 byte command, name bytes + a terminating 0 byte (max 24 chars + 0)
#define SET_WHOAMI_03               0xF23A   // 1 byte length, 2 byte command, name bytes + a terminating 0 byte. DIRECTED ONLY, never broadcast. Renames the receiving node: it stores the name in EEPROM (magic-guarded) and answers with REPLY_WHOAMI_03. An empty name (just the 0) erases the EEPROM name - back to the factory name in the app identity panel/builder.

// Alerts (Gary, Dec 25, 2026): display tile thresholds + state.
// The alert tile byte is UNCHANGED by the Dec 28, 2026 endpoint ruling:
// still the 0-based tile number (endpoint-index - 1 for a CMD_VIRT_DISP tile).
// SET_ALERT directed: tile, hi int16 LE, lo int16 LE (-1 = none).
// ALERT_STATE broadcast: tile, dir (0 HIGH,1 LOW), state
// (0 clear,1 active latched,2 inactive latched,3 dismissed-active),
// value int16 LE. DISMISS_ALERT directed: tile, dir.
#define SET_ALERT_08                0xF270
#define ALERT_STATE_08              0xF272
#define DISMISS_ALERT_05            0xF274
// SET_TILE_MODE F276 RETIRED Dec 29, 2026 (Gary): tile mode/step are
// display-app behavior, not library vocabulary - they migrated to
// FA/FB defined settings below. No handler remains; old configurators
// sending F276 are ignored. Do not reuse F276 casually.

// TOC Ability dictionary
// The shared vocabulary of what a node can have, in the command families' own order.
// Each ability owns ONE nibble position in the 8-byte abilities word; the nibble's VALUE
// is the count of that ability on the node (0 = none, 15 = 15 or more - counts saturate,
// they never wrap into a neighbour's nibble). A hex dump of the word reads as the counts
// in this order, no decoder needed (Gary's "Binary Coded Hex"). Positions are APPEND-ONLY:
// never reuse a position, never renumber - a configurator reads old and new nodes with the
// same dictionary. Positions 11-15 are reserved for abilities not yet invented.
// A node's own counts are declared at runtime by its identity panel / abilities builder.
#define ABILITY_TMPTR      0   // Temperature sensors (family: CMD_PHYS_TMPTR_04)
#define ABILITY_AI        1   // Analog inputs (family: CMD_PHYS_AI_07)
#define ABILITY_DI        2   // Digital inputs (family: CMD_PHYS_DI_04)
#define ABILITY_DO        3   // Digital outputs (family: CMD_PHYS_DO_04)
#define ABILITY_LED       4   // Plain lights / LEDs (family: CMD_PHYS_LED_04)
#define ABILITY_RGB       5   // Colour lights (family: CMD_PHYS_RGB_05)
#define ABILITY_FET_LOW   6   // Low-side FET outputs (family: CMD_PHYS_FET_LOW_04)
#define ABILITY_FET_HI    7   // High-side FET outputs (family: CMD_PHYS_FET_HI_04)
#define ABILITY_TRIAC     8   // Triac outputs (family: CMD_PHYS_TRIAC_04)
#define ABILITY_PWM       9   // Dedicated PWM channels (family: CMD_PHYS_PWM_04). PWM that rides FET pins is counted at the FETs, not here.
#define ABILITY_DISP     10   // A display (family: CMD_PHYS_DISP_04 / CMD_VIRT_DISP_04 virtual tiles).
// Positions 11-15: reserved, unassigned.
// One nibble of the abilities word: the count, saturated at 15, shifted to its position
// (position 0 is the most significant nibble, so the word prints in dictionary order).
#define WHAT_ABILITY_NIBBLE(_pos, _count)  ((uint64_t)(((_count) > 15 ? 15 : (_count)) & 0xF) << ((15 - (_pos)) * 4))
#define WHAT_ABILITY_COUNT_15PLUS 15   // Count nibble 15 = 15 or more (Gary, Dec 28, 2026; Naming dictionary).

// TOC Network and communications requests
// Network/communications information. RESERVED/unimplemented except
// REQUEST_ACK/REPLY_ACKNOWLEDGE: no library handlers for the info/
// support/turbo requests below; legacy suffixes are not block lengths.
#define REQUEST_ACK_03              0xF240    // 1 byte length, 2 byte command // destination requested to reply with ACK.
#define REQUEST_DATA01_0x           0xF241    // 1 byte length, 2 byte command, 1dataCmd, data, 1dataCmd, data, ...
#define REQUEST_DATA02_0x           0xF242    // 1 byte length, 2 byte command, 1dataCmd, data, 1dataCmd, data, ...
#define REQUEST_DATA03_0x           0xF243    // 1 byte length, 2 byte command, 1dataCmd, data, 1dataCmd, data, ...
#define REQUEST_DATA04_0x           0xF244    // 1 byte length, 2 byte command, 1dataCmd, data, 1dataCmd, data, ...

// ** info is text of : function, #inputs, #outputs, description, options, Display screen data
#define REQUEST_YOUR_INFO_SIZE_02   0xF248  // 1 byte length, 2 byte command // asks destination how many bytes of information destination is able to send.
#define REQUEST_YOUR_INFO_02        0xF249  // 1 byte length, 2 byte command // Databyte is number of bytes of information for the destination to send. 
#define REQUEST_SUPPORT_THIS_02     0xF24A  // 1 byte length, 2 byte command, 1 databyte containing command that support is being requested for. 
          // For instance...  REQUEST_SUPPORT_THIS_02 o_TRIAC01_02 .....   "does destination support triac output control?"
#define REQUEST_SUPPORTED_COMMANDS_02 0xF24C  // 1 byte length, 2 byte command //reciever replys with REPLY_SUPPORTED_COMMANDS01_xx...
#define SWITCH_TO_STANDARD_COMM_02  0xF24E     // 1 byte length, 2 byte command //receiver would reply REPLY_STANDARD_COMM_03 (unimplemented)
#define SWITCH_TO_TURBO_COMM_02     0xF24F     // 1 byte length, 2 byte command //receiver would reply REPLY_SWITCH_TO_TURBO_COMM_03 (unimplemented)

// TOC Replies
#define REPLY_ACKNOWLEDGE_03        0xF250    // 1 byte length, 2 byte command// Sent in response to REQUEST_ACK.  No data bytes.
#define REPLY_TO_REQUEST_DATA01_xx  0xF251    // 1 Databyte is the command number of the request (for single-byte commands)
#define REPLY_TO_REQUEST_DATA02_xx  0xF252    // 2 Databytes is the command number of the request (for multi-byte commands)
#define REPLY_TO_REQUEST_DATA03_xx  0xF253    // 3 Databytes is the command number of the request (for multi-byte commands)
#define REPLY_TO_REQUEST_DATA04_xx  0xF254    // 4 Databytes is the command number of the request (for multi-byte commands)

// ** info is text of : function, #inputs, #outputs, description, options, Display screen data
#define REPLY_YOUR_INFO_SIZE_03     0xF258       // 1 byte length, 2 byte command, destination informs how many bytes of information destination is able to send.
#define REPLY_YOUR_INFO_0x          0xF259       // 1 byte length, 2 byte command, number of bytes of information the destination as requested to send. 
#define REPLY_SUPPORT_THIS_03       0xF25A       // 1 byte length, 2 byte command, 00 = NOT supported, 01 = Supported 
#define REPLY_SUPPORTED_COMMANDS01_xx 0xF25B  // A list of supported 1-byte commands.1st byte is number of commands supported. next 29 bytes are list of commands
#define REPLY_SUPPORTED_COMMANDS02_xx 0xF25C  // NEXT list of supported 1-byte commands. (only valid if more than 29 commands supported.)
#define REPLY_SUPPORTED_COMMANDS03_xx 0xF25D  // LAST list of supported 1-byte commands. 
#define REPLY_STANDARD_COMM_03        0xF25E  // 1 byte length, 2 byte command
#define REPLY_SWITCH_TO_TURBO_COMM_03 0xF25F  // 1 byte length, 2 byte command

// TOC Full link commands
#define REQUEST_FULL_LINK_03        0xF260    // 1 byte length, 2 byte command. FullLink: each side writes follower entries naming the other side's sources.
#define SET_LINK_ENTRY_0C           0xF261    // Link table (Nov 27, 2026; endpoint-command Dec 28, 2026): directed - write ONE entry of the receiving device's link table. Block [0C][F2][61][entry#][endpoint-command][endpoint-index 1-254][sourceLo][sourceHi][streamCmdLo][streamCmdHi][channel 1-254][flags] = 12 bytes. A source of 0xFFFF clears the entry. An endpoint-command greater than 0xEF is an escape this 1-byte field cannot store yet: rejected with a log, never truncated.
#define GET_LINK_ENTRY_04           0xF262    // Link table: interrogate link entries. Directed: that unit answers. Broadcast: every unit WITH entries answers (staggered). Block [04][F2][62][entry# or 0xFF for all] = 4 bytes (suffix made honest Dec 28, 2026; it was _03 while carrying 4).
#define REPLY_LINK_ENTRY_0C         0xF263    // Link table: directed answer to a GET, one packet per entry, same 12-byte layout as SET_LINK_ENTRY_0C; entry# 0xFF = end of that unit's list (endpoint-command byte 0xFF, endpoint-index 0xFF, source 0xFFFF, stream-command 0, channel = entries in use, flags = table capacity).
#define ACCEPT_FULL_LINK_03         0xF267    // 1 byte length, 2 byte command. Connected device's accepting response.
#define REMOVE_FULL_LINK_03         0xF26E    // 1 byte length, 2 byte command. Formerly linked device was unlinked.
#define REJECT_FULL_LINK_03         0xF26F    // 1 byte length, 2 byte command. Connected device's refusing response.

// Lost-child query + signed clear (Gary, Dec 14/26, 2026): F2 management.
// Resolve renumbered F266-F269 -> F26A-F26D Dec 26: F267 collided with
// ACCEPT_FULL_LINK_03 above. Suffix = total block bytes.
#define GET_LOST_CHILDREN_03 0xF264  // provisional Dec 14, 2026 (Gary): directed query - which child addresses is this unit looking for?
#define REPLY_LOST_CHILDREN_03 0xF265 // variable reply (legacy suffix): count, then per lost child address hi,lo + seconds-since-heard hi,lo; capped at 10 children
#define GET_CLEAR_CHALLENGE_05 0xF26A // Dec 26, 2026 (Gary): directed to parent, data = lost child address hi,lo. Asks for a one-time nonce to sign a clear of that lost slot.
#define REPLY_CLEAR_CHALLENGE_0C 0xF26B // reply: child address hi,lo + security epoch hi,lo + nonce32 + status (0 = parent press fresh, sign now; 1 = press needed on parent). Epoch lets a stale requester resync instead of signing blind.
#define CLEAR_LOST_CHILD_0B 0xF26C // directed to parent: child address hi,lo + epoch hi,lo + proof32 under the network security key over (parent|child, nonce). Parent blanks the slot only if still lost AND its network button was pressed within 30 s (Gary, Dec 26, 2026).
#define GET_SECURITY_KEY_03 0xF26D // directed to parent, no data: I missed a key rotation - re-give me the current key wrapped under my latchkey. Parent answers only its own child slots.

// TOC Page F1 security commands
// *************************************page F1 commands ***************************************
// Page 1 commands are used entirely for security.
// HISTORICAL design below (rotating 7-key SECURITY_INFO, breach
// codes, security controller) is NOT implemented. Current system:
// founder key + epoch, wrapped SECURITY_KEY_GIVE, signed allow/
// adoption/abandon/private re-address; only SB_HIJACK/SB_BUMP are
// sent and only HIJACK is handled. Labelled Dec 31, 2026.
// All devices must comply with the following security procedures: (These are built into the WHAT.ino file.)
//		1) if a SecurityInformation command (0xF110) is seen, all devices replace their security key with the new security key.
//		2) 00 - (hijack) if a message that this device did not send has the same PANID and SourceADDRESS, this device must send a level 1 security breach message.
//		3) 10 - (join-on) A parent sees a source address for a child that it has not adopted.
//		4) 20 - (add-on) A parent sees a source address higher than its highest adopted child's address.
//		5) 50 - (lostChild)A parent tries to communicate with a child that should be present but does not get a response

// Temporary or foster devices must comply with the following security procedures: (These are **NOT** built into the WHAT.ino file.)
//		1) 30 - (kidnap) A temporary or foster device returns without following the proper return protocol.
// 		2) 40 - (mugging)A temporary or foster device returns to the network but has the wrong latchkey.

//  Main forms of integrity breaches are:
//    - Accident (neighbor is installing a system that conflicts with this system)
//    - Vandalism (Someone trying to initiate nuisance actions - blare alarm, start vehicle, open/close garage...)
//    - Security disabling (Attempt to disable security by initiating lock-down)
//    - Security defeating (attempting to make false alarms so user will turn it off or not trust it.)
// 
//  Several integrity breach indications are possible:
//    - (hijack) A device sees a message it did not initiate using its own source address.
//    - (join-on) A parent sees a source address for a child that it has not adopted.
//    - (add-on) A source address higher than the highest adopted child is seen.
//    - (kidnap) A temporary or foster device returns without following the proper return protocol.
//    - (mugging)A temporary or foster device returns to the network but has the wrong latchkey.
//    - (lostKid)A parent tries to communicate with a child that should be present but does not get a response
// The device that identifies the breach should send the "INTEGRITYBREACH" message (a Page 1 message).
// The designated security *controller*(s) will begin a security procedure once it is connected to the network.
//	A security *controller* is a device capable of sounding an alarm.  Example are:
//		- Siren controller
//		- Text/e-mail/call initiation devices.
//	The lowest address security *controller* will begin sending a rotating key message once every 5 seconds.
//		: #bytes, SecurityInformation command (0xF110), 14 bytes of keys
//		Each security key is 2 bytes.  Key rotation uses the same 7 (initially random) keys for message iterations.
//		The current key will be placed in a random location in the list, immediately followed by the new key. 
//				** if the current key is the last byte, the new key would be the first byte.


#define ROLLING_COUNTER_03 0xF166 // provisional Dec 17, 2026: trailing block [5][F1][66] (5-byte block, legacy _03 suffix)[counter lo][counter hi] appended by originator in WHAT_TransmitPacket when it fits; repeaters preserve it verbatim. Not a command - freshness/dedupe/fraud identity only, no handler.
#define SECURITY_KEY_GIVE_03 0xF168 // provisional Dec 17, 2026: directed parent->child, epoch + network key wrapped under latchkey + proof. Never clear.
#define ADOPTION_ANNOUNCE_03 0xF169 // provisional: broadcast old->new, new parent, epoch, security-key proof. Latchkey never in announcement.
#define ABANDON_ADDRESS_03 0xF16A // provisional: broadcast signed abandon of squatted address, epoch + proof; receivers purge links.
#define PRIVATE_READDRESS_03 0xF16B // provisional: directed parent->valid child, nonce + wrapped new address/latchkey + proof under old latchkey.
#define SECURITY_INFO_xx	0xF110		// 1 byte length, 2 byte command, 14 bytes of rotating keys (moved off 0xF100 Dec 26, 2026 - that value is the COMMAND_PAGEF1 marker)
#define Security_Breach_04 	0xF101		// 1 byte length, 2 byte command, 1 byte Breach type:
#define   SB_HIJACK 1   // provisional values Dec 14, 2026 - Gary dictionary call    //(hijack) A device sees a message it did not initiate using its own source address.
#define   SB_JOIN_ON 2   // provisional values Dec 14, 2026 - Gary dictionary call   //(join-on) A parent sees a source address for a child that it has not adopted.
#define   SB_ADD_ON 3   // provisional values Dec 14, 2026 - Gary dictionary call    //(add-on) A parent sees a source address higher than its highest adopted child's address.
#define   SB_KIDNAP 4   // provisional values Dec 14, 2026 - Gary dictionary call    //(kidnap) A temporary or foster device returns without following the proper return protocol.
#define   SB_MUGGING 5   // provisional values Dec 14, 2026 - Gary dictionary call   //(mugging)A temporary or foster device returns to the network but has the wrong latchkey.
#define   SB_BUMP 6   // provisional values Dec 14, 2026 - Gary dictionary call      //(bump)   A parent sees a request to abandon child, but the latchkey value is incorrect.
#define   SB_LOSTCHILD 7   // provisional values Dec 14, 2026 - Gary dictionary call    //(lostChild)A parent tries to communicate with a child that should be present but does not get a response

#define SECURITY_IN01_03    0xF1E1     // RESERVED future security I/O: 1 length + 2 command + 1 data = 4-byte block (legacy _03 suffix)
#define SECURITY_IN02_03    0xF1E2     // RESERVED future security I/O: 1 length + 2 command + 1 data = 4-byte block (legacy _03 suffix)
#define SECURITY_IN03_03    0xF1E3     // RESERVED future security I/O: 1 length + 2 command + 1 data = 4-byte block (legacy _03 suffix)
#define SECURITY_OUT01_03   0xF1E6     // RESERVED future security I/O: 1 length + 2 command + 1 data = 4-byte block (legacy _03 suffix)
#define SECURITY_OUT02_03   0xF1E7     // RESERVED future security I/O: 1 length + 2 command + 1 data = 4-byte block (legacy _03 suffix)
#define SECURITY_OUT03_03   0xF1E8     // RESERVED future security I/O: 1 length + 2 command + 1 data = 4-byte block (legacy _03 suffix)


// ************************************************************************
// ************************************************************************
// ************************************************************************
// Relationship-type constants (WHAT_PERMANENT/WHAT_HOUSE_GUEST/WHAT_ADULT_CHILD/WHAT_LEASE) live in WHAT.h - they are whole-byte wire values in ACCEPT_PARENT_06, not commands, and collided with LOCAL_TIME01_05 0x30 / WAKE_TIME_00_05 0x40 here (moved Dec 26, 2026, values unchanged; AdultChild/HouseGuest names Dec 28, 2026).


#endif
