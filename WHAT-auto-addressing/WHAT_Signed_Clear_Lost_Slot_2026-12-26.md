# Signed clear of a lost child slot + missed-key resync

Gary, Dec 26, 2026. Library base 26122601, WHAT library 2.0.24.

## Why

Gary's Nov 25, 2026 rule stands: no button-erase. A child record
leaves a parent's table by the child's verified abandon, or by a
replacement superseding it — so a power outage cannot free records.

Dec 26 exposed the gap: the DisplayRange unit abandoned while its
parent COM5 was off-air. The abandon retries expired unconfirmed,
the unit wiped anyway (leaving is never hostage to a dead parent),
and COM5 kept mourning slot 0002 — Amber with no honest way to
retire it short of a replacement.

## The third door, guarded by the security key

Clearing a lost slot is a signed admin act, not an erase:

1. Configurator device page shows each lost child with its own
   **Resolve** button (Changes-gated, confirm names parent + child).
   Two parents mourning: each page resolves only its own. One
   parent, two lost: you pick the slot, no number-order guessing.
2. The page asks the host to send `CLEARLOST <parent4> <child4>`
   down the serial line. The host forwards only that exact shape.
   The security key never reaches the PC or the page.
3. The bridge firmware (a network member holding the key) asks the
   parent for a one-time nonce: `GET_CLEAR_CHALLENGE_05` (0xF26A,
   directed, child address). The parent issues a challenge only if
   that slot exists **and is currently lost/unproven**, one
   outstanding at a time, 30 s expiry, bound to the requester:
   `REPLY_CLEAR_CHALLENGE_0C` (0xF26B, child + epoch + nonce32).
4. The bridge signs `(parent|child, nonce ^ 0x434C5252)` under the
   network security key and sends `CLEAR_LOST_CHILD_0B` (0xF26C,
   child + epoch + proof32), directed to the parent.
5. The parent re-checks everything at clear time: directed, live
   unexpired nonce, same requester, epoch current, proof valid,
   slot still lost. The nonce is spent on **any** attempt, pass or
   fail. Then it blanks the slot (address FFFF, latchkey FFFFFFFF,
   relationship 0), saves EEPROM, logs, and broadcasts the signed
   `ABANDON_ADDRESS_03` so link tables purge the address
   network-wide — the same purge eviction already used.
6. The page re-asks `GET_LOST_CHILDREN_03` after ~2 s; the slot
   gone from the list is the confirmation. There is no clear-reply
   message: observation over acknowledgment.

Fail closed throughout: a unit with no security key issues no
challenge and honors no clear. A spoofer without the key cannot
forge the proof; a recorded clear cannot replay (spent nonce); a
live child cannot be cleared out from under itself (slot must
still be lost at clear time).

Future F1 security devices (door/window/siren): clearing such a
slot from a browser alone may want one more tooth — a physical
press on the parent. Not built; the slot does not yet know it is
a security device. Filed as an open question.

## Missed-key resync

"If a new key is sent and someone misses it, what do we do?"
(Gary, Dec 26.) The epoch already rides every signed message, so
a stale unit *knows* it is stale the moment it sees a newer epoch:

- Signed allow, adoption, abandon-address, and clear handlers note
  a newer epoch and trigger a resync request (the message itself
  is still refused — fail closed for admin, resync for recovery).
- The clear-challenge reply carries the parent's epoch, so a stale
  requester resyncs and re-asks instead of signing blind; a stale
  parent is named in the log and not signed for.
- Resync is `GET_SECURITY_KEY_03` (0xF26D, directed to parent, no
  data). The parent re-gives the current key via the existing
  `SECURITY_KEY_GIVE_03`, wrapped under the child's latchkey —
  which never rotates, so there is always a private channel home.
  The parent answers only its own child slots; a stranger asking
  gets silence. Requests are rate-limited to one per 10 s.

## Limits, stated plainly

- 32-bit key, Mix32 proof: a deterrent and an authority-naming
  mechanism, not strong secrecy. Proportionate for lights and
  slots; sirens are the F1 conversation (bigger key, real MAC),
  and this design slots into it without changing shape.
- Any member holding the key can originate a clear. That is the
  authority model today — same as signed allow. Per-device admin
  rights do not exist yet.
- Registry seats grew 36 → 44: 34 base handlers + 4 new + 4
  FullLink = 42. The identity handlers added since Dec 17 had
  already overflowed 36 in FullLink apps; worth a boot-log check
  for the overflow print on units still on the old base.

## Update Dec 26, 2026 evening (Gary's rulings) - base 26122602 / 2.0.25

- **Parent-press gate:** signed clear also requires a physical network-button press on the parent within 30 s. Library stamps every press edge in Loop_WHAT; challenge reply is now REPLY_CLEAR_CHALLENGE_0C with a status byte (0 = press fresh, 1 = press needed). Requester re-asks every 3 s for ~36 s, so click-then-press works; parent re-checks press freshness at clear time. A key or stolen browser session alone cannot retire a slot.
- **Registry room:** WHAT_MAC_REGISTRY_ENTRIES 44 -> 56 (42 used, 14 spare). App directed registry is separate and app-sized via WHAT_SetAppRegistry - no library cap.
- **Configurator purge:** page decodes signed ABANDON_ADDRESS F16A, deletes the ghost node record and cached link rows/streams naming it; Resolve confirmation via F264 re-ask purges even if the broadcast was missed. Guard: a node heard alive after the abandon timestamp is never purged (address re-use).
- Network purge was already in: parent broadcasts signed ABANDON_ADDRESS after blanking; receivers purge link tables (WHAT_LinkClearPeer).
