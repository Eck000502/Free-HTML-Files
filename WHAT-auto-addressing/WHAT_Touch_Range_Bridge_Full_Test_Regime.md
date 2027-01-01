# WHAT Touch / Range / Bridge — Full Test Regime

**Purpose:** one complete, scoreable pass over the WHAT bench system — TouchMini
glass, Range IO units, serial Bridge + Configurator — covering join/replace/
abandon, tiles, defined settings, named commands, link table, outputs and
replies, virtual outputs, persistence, range/repeat, and security/adoption,
with the known regression traps scored explicitly.

**Baseline this regime was written against (repo state, Dec 31, 2026):**

| Part | Baseline stamp | Where you read the real one |
|---|---|---|
| TouchMini app | 26123111 | Serial boot line `WHAT_TouchMini v… ready` |
| DisplayMini app (if used) | 26123111 | Serial boot line |
| Range app (`WHAT_C6_Range`) | 26123102 | Serial boot / census identity |
| Bridge app (`WHAT_C6_SerialBridge`) | 26123103 | Serial boot line |
| Library `WHAT.h` (`WHAT_SOFTWARE_VERSION`) | 26123103 | Boot banner / census — **this is the base truth, not the app stamp** |
| Library `WHAT.cpp` (`WHAT_NETWORK_VERSION`) | 26123107 | Source / identity readback |
| `WHAT_Command.h` | 26123103 | Source |
| `WHAT_FullLink.h` | 26123101 | Source |
| Configurator page (`PAGE_BUILD`) | 26123110 | Page footer — **footer, not the repo file** |

Newer stamps are fine: record what you actually have in §1 and test behavior.
A stamp *older* than baseline, or Touch and Configurator from different
generations of a paired change, is a stop-and-fix before scoring anything else.

---

## 0. How to score this regime

- Every row is **Step → Expected**, with `☐P ☐F` checkboxes. Mark **P** only
  when *every* observable in Expected happened — indication, timing, glass,
  lamp, TAP traffic, and readback included. A settled ending does not erase a
  wrong middle.
- **A census or a formed address alone is never a ritual pass.** Join, replace,
  abandon, and adoption rows pass only when their lamps, presses, and
  post-state (links working, alerts cleared) are all witnessed.
- **Score any unexplained missed single packet as a Fail** and log it (§20),
  even if the next packet lands. At close range in a quiet room a heartbeat
  should not be missing at all. Do not wave a miss off as noise.
- When a row fails, stop advancing that thread, write the defect in §20 with
  unit / build / address / link map, and restate the chain you actually saw
  before trying a mechanism. A repeat test must name what changed or what
  variable it discriminates.
- Rows marked **(known-open)** describe behavior that is unbuilt or unruled.
  They are recorded for information and are **not** Fail criteria. Do not
  "fix" them during the run.

### Known-open items — explicit list (record only, never Fail)
- AdultChild / HouseGuest behavior: placeholder defines only; join still hardcodes PERMANENT. RV bridge come/go, latchkey-on-return, traveler rebroadcast by leaves unresolved.
- Bridge leaf-join failure: parked unresolved. Bridge must never found or button-allow; if it will not join as leaf, log parked item, do not chase.
- Paired tiles share one virtual channel: proposal only, not built. Current recipe binds each stepping tile stream.
- Destination-specific PWM% command: floated, not adopted; conflicts broadcast philosophy.
- Keep-address signed release and orphan-reparenting origination: unbuilt; subtree not migrated on re-address.
- Ability count 15+ on real device: no bench device declares it yet.
- Named-command expiry: none by design for now; latch until opposite.
- Ratio / precision percent: discussed, not built. Physical AI is float volts; percent is convenience.
- True steady-voltage analog **output**: no AO ability/output in current apps (see terminology below).
- Amber indication on configurator, COM9-style mostly-green linger, yellow lamp looking green: filed warts; log if seen.
- Dec 27 join anomaly: data point, not explained; capture offers/adoption if recurs.

### Terminology — analog is not PWM
- **Analog** means a steady voltage, nominally 0–5 V or 0–supply. Physical AI broadcasts float volts. Test analog by monitoring a steady voltage / device-created analog value in volts; do not call a duty cycle analog voltage.
- **PWM** means a switched waveform whose duty percent is the value. Percent tile modes are **PWM + / PWM −** and the tile percent stream is **Virtual PWM** in the configurator. Do not call percent controls analog controls.
- **Software implication:** no software change is needed to test existing PWM duty or monitor existing AI volts. A true steady 0–5 V analog output would need new hardware (DAC or filtered PWM + buffer) and software: a new AO ability/command family or an app-declared defined-setting/output, rendering, reply/output-state, configurator candidate labeling, and tile percent-to-volts mapping. Do not score absence of AO as a failure in this regime.

### Bench hardware limits and execution order
- If the tester does not have the ability to create the needed signals, that test should be skipped.
- **Start every unit from preemie.** No section assumes a pre-existing network, and the configurator is not used until §5.
- Execution order: §1 single Range preemie → §2 second Range, founding, timeouts, connection matrix → §3 abandon / Amber / Replace with the same two units, serial commands only → §4 Bridge join → §5 configurator verification and virtual controls commanding the first two units independently → complex testing (§5B/§5A onward: link table, Touch/display, PWM pair, naming, alerts, Range IO, FA/FB, named, Bridge/virtual/HELP, persistence, range/repeat, security, regressions, soak). Later section numbers/row IDs stay stable for defect references; this order governs.

- Destructive rows (abandon, replace, clear-lost, factory rename erase) say so.
  Do them in regime order; later sections assume the network §3–§4 leave behind.
- Keep the TAP / serial log for the whole run. Several rows are scored from
  traffic, not from glass.

**Run header — part 1, fill in before starting.** Every unit starts as a
preemie, so **no unit has a network address yet** — do not ask for one here.
Identify each unit by COM port, WHOAMI, and build stamps only; addresses are
recorded in part 2 after founding/join, from the census, never from memory.

| Field | Value |
|---|---|
| Date / operator | |
| Range #1: COM port / WHOAMI / app+library build | |
| Range #2: COM port / WHOAMI / app+library build | |
| Bridge: COM port / WHOAMI / app+library build | |
| Touch: COM port / WHOAMI / app+library build | |
| Configurator host + footer PAGE_BUILD (§5, when first opened) | |
| Log file name | |

**Run header — part 2, fill in after founding/join** (§2.4 for the Range
pair, §4.3 for the Bridge, §5.3 census to confirm, Touch when it joins
before §7). Leave blank until the unit is actually a member:

| Field | Value |
|---|---|
| Founder (which COM port) / founder address / PAN | |
| Range #1 address / parent | |
| Range #2 address / parent | |
| Bridge address / parent | |
| Touch address / parent | |

---

## Preflight — before testing (not scored)

- Arduino board selection on every unit: ESP32C6 Dev Module, **USB CDC Enabled**. Do not switch board selection to make a build fit.
- Flash from the pulled repo; compile baseline first, then the new build. Record each unit's COM port, WHOAMI, and app/library stamps from its boot banner in run header part 1. Library base stamp comes from banner/census, not the app stamp. Addresses do not exist yet — every unit is a preemie; they go in run header part 2 after founding/join (§2.4, §4.3, §5.3).
- Instruments: serial terminal/log capture for each COM port, stopwatch, scope or LED+resistor for FET duty. Second browser/phone is for §5 onward.
- Make **every** unit preemie before §1 (Range ×2, Bridge, Touch). WHOAMI may survive; network state, address, and link expectations do not. Power nothing except as each section directs.

## 1. Single preemie — one Range unit alone

*Flash one unit as Range. It is the only WHAT unit powered. No configurator.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 1.1 | Power the single Range preemie; capture serial from boot | Boot banner, app/library stamps, and preemie/searching state logged; no hang on native USB CDC, no reboot loop |
| ☐P ☐F | 1.2 | Observe and log the lamp pattern for at least 2 min; time the blink | Slow blue preemie/searching pattern; **never green** while preemie; pattern and period recorded in the run log |
| ☐P ☐F | 1.3 | Watch serial while it searches for at least 10 s | `Searching for Network <millis>` prints every ~2 s, in step with the slow-blue toggle (Dec 31, 2026 bench: 74 / 2074 / 4074 ms); no founder claim, no member address, no app/output traffic presented as network truth. Missing Searching lines = Fail — the blink alone does not prove the send was logged |
| ☐P ☐F | 1.4 | Press BOOT (network button) once on the lone preemie (the only unit powered); keep watching serial + lamp | Press is witnessed in serial/lamp behavior; a lone preemie does not invent a peer, join nothing, and does not wear green |
| ☐P ☐F | 1.5 | Send serial `h` | Help lists `a`=abandon, `x`=replace-ready (preemie), `h`=help; no state change from help |
| ☐P ☐F | 1.6 | Send serial `a` while already preemie | Refused/no-op with a clear serial message ("already a preemie" or equivalent); still slow blue searching |
| ☐P ☐F | 1.7 | Leave it powered and searching into §2 | Still preemie at the start of §2; log file and COM port for this unit recorded |
| ☐P ☐F | 1.8 | Power-cycle the lone preemie with **no serial connected**; watch the lamp only, then repeat once | Slow-blue preemie pattern (~2 s) returns each time. Dec 31, 2026 data point: one no-serial boot showed a few weird blue blinks, unreproduced on repeat boots (COM5 and COM8 both normal after reflash) and it settled to proper preemie blink — file any recurrence exactly as seen, with boot count, do not explain it away; a single unreproduced occurrence is a data point, not a pass or a fail by itself |

## 2. Second Range — founding, NetAlert/NetSeen, timeouts, connection matrix

*Flash a second unit as Range, also preemie. Still no Bridge, no Touch, no
configurator. The two Range units are the whole network for §2–§3.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 2.1 | Power the second Range preemie beside the first; watch both lamps and both serial logs | One unit flashes **fast blue** (forming network); the other continues **slow blue** (preemie). **Note which COM port the fast-blue/founder-forming unit is** in the run header |
| ☐P ☐F | 2.2 | Wait without pressing anything; watch the transition | After a moment the founder shows **blue/green (NetAlert)** and the preemie shows **blue/green (NetSeen)**; founder serial shows `network created PAN <hex> me 0 parent 0` at founding (Dec 31, 2026: also `security key rotated epoch <n>`; Searching lines stop on the founder); preemie serial keeps `Searching for Network` every ~2 s until it joins; serial on each side agrees with its lamp. No PAN line on the founder = Fail |
| ☐P ☐F | 2.3 | Press BOOT (network button) **once on the founder** (the NetAlert unit noted in 2.1 — **not** on the preemie) to allow the join | Founder/member press initiates offers; preemie joins; joiner serial shows `assigned <hex> parent <hex> PAN <hex>` with the PAN **matching the founder's `network created PAN` value** and parent = founder address; joined indication on both sides (green solid ~5 s), then healthy green member pattern (NetAlive) on both; neither unit is preemie any longer. Missing assigned/PAN line, or PAN mismatch = Fail |
| ☐P ☐F | 2.3A | **Variant — preemie press first:** return both units to preemie, repeat 2.1–2.2 (note the founder COM port again; it may change), then press BOOT **once on the preemie first** and do not press the founder | Dec 31, 2026 bench finding: pressing BOOT on the preemie had **no effect** (no join, lamps unchanged); pressing BOOT on the founder then joined immediately (preemie fast blue → green, both NetAlive, joiner `assigned … parent … PAN …` matching founder PAN). Score exactly that: preemie press alone does not allow the join, founder press does. If a future build joins on the preemie press alone, log both serial logs exactly as seen and flag the behavior change — do not silently score either behavior as the other. Continue from this joined state into 2.4; record the addresses from this run, not the 2.3 run |
| ☐P ☐F | 2.4 | Read both serial logs end to end for the join; record founder COM port, both addresses, parents, and PAN in run header part 2 | Founder address is the lowest/first address; second unit takes the next sane address; offer/allow/adoption chain is coherent; no unexplained missed single packet (§0). This is the first point in the run where any address exists to record |
| ☐P ☐F | 2.5 | Idle both units 2 min | Heartbeats/periodic traffic on cadence (~10 s) in serial/TAP if captured; lamps stay healthy green; no Amber/Silver, no output changes state on its own |
| ☐P ☐F | 2.6 | Allow-window timeout: make a unit preemie only if §3 order allows, otherwise defer — press member with no preemie searching and time the window | Press freshness lasts the full 60 s allow window; expiry cooldown breathes dim green to off, never a NetAlert-like pattern; network returns to healthy green |
| ☐P ☐F | 2.7 | Join anomaly watch | If either unit lands under an unexpected/vanished parent or at an unexpected address, **capture offers + adoption prints before touching anything**, file as data point, do not explain it away. Clean join: mark P, note "no anomaly" |

### Connection matrix — two units, every power/press combination

*Score each row from the stated start state. Restore both-members-healthy
between rows unless the row says otherwise.*

| P/F | ID | Start state → action | Expected |
|---|---|---|---|
| ☐P ☐F | 2.8 | Both members → depower child (non-founder) | Founder/parent shows **Amber** after the 25 s lost timeout (10 s heartbeat) — not before ~2 heartbeats, not never (§3 scores Amber in full) |
| ☐P ☐F | 2.9 | Amber showing → repower same child, no press | Child resumes its place; Amber clears; no re-join ritual, no new address |
| ☐P ☐F | 2.10 | Both members → depower founder/parent | Child shows **Silver** (parent lost) after 25 s; Silver outranks Amber/pairing if both apply |
| ☐P ☐F | 2.11 | Silver showing → repower founder, no press | Network heals; Silver clears; addresses unchanged; traffic resumes |
| ☐P ☐F | 2.12 | Both members → depower both → repower both together | Network reforms with the same addresses; no unit stuck preemie; no duplicate-address eviction from their own return |
| ☐P ☐F | 2.13 | Both members → depower both → repower child first, founder 30 s later | Child waits/searches or shows parent-lost truthfully, never green-as-preemie and never founds a rival network; heals when founder returns |
| ☐P ☐F | 2.14 | Both members → press BOOT on founder, then on child (separately) | Each press witnessed (serial/lamp); no state corruption, no address churn, healthy green returns after each |
| ☐P ☐F | 2.15 | Both members, in range → move/shield one unit until traffic stops, then restore | Loss indication (Amber/Silver per role) after timeout; recovery without ritual when back in range; every missed packet logged (§0) |

## 3. Abandon, Amber, Replace — same two units, serial commands only

*Two units are enough. No configurator exists yet in this regime, so abandon
and replace are driven by serial commands: `a` = abandon, `x` =
replace-ready (preemie only), `h` = help. Guided/configurator replace and
signed clear-lost-slot are scored later in §5A, after the configurator is
proven.*

***Replace orchestration — bench finding Dec 31, 2026:** depowering the child,
waiting for founder Amber, then repowering that same child does **not** set up
a replace test. The repowered unit is still a member: it says "I'm Back!" and
rejoins (founder back to NetAlive) faster than `x` can be pressed, so it can
never be armed as a replacement that way — that sequence is not conductable
as a replace test and must not be scored as one. A proper replace needs
either (a) a **third unit** as the replacement while the lost child stays
depowered, or (b) the two-unit path in 3.5: **abandon first** (`a`, confirm
founder Amber), then arm the abandoned preemie with `x`. The unit must be
powered to receive `x`, and it must be a preemie when it does.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 3.1 | Both members healthy → send serial `a` to the child | Abandon ritual plays (hold-release-press in serial); child leaves, returns to slow-blue preemie searching, never green; links on it return to non-configured |
| ☐P ☐F | 3.2 | Watch the founder after 3.1 | Founder shows **Amber** for the lost child after the 25 s timeout; Amber is the parent's truth, not a configurator invention |
| ☐P ☐F | 3.3 | Rejoin the abandoned child: press founder BOOT to allow | Child rejoins (§2.3 lamps); Amber clears; census-equivalent serial state is clean; old links do not silently resurrect |
| ☐P ☐F | 3.4 | Send serial `x` to a unit that is still a member | Refused with clear serial message (replace-ready is preemie-only; abandon first); membership unchanged |
| ☐P ☐F | 3.5 | Replace (two-unit path): abandon the child first (`a`), confirm Amber on founder, then — unit still powered, now preemie — send serial `x` to the abandoned unit. Do **not** substitute depower/repower of a member: it rejoins before `x` can arm it (see orchestration note above); with a third unit available, that unit may instead be armed while the lost child stays depowered | Unit becomes replace-ready: steady white, flagged replacement offers only; it does not join as an ordinary preemie and does not steal an unrelated slot |
| ☐P ☐F | 3.6 | Arm/allow replacement from the founder (BOOT press per ritual); watch both lamps + serial | Replacement completes into the lost slot; Amber clears; both units healthy green; replacement carries the slot's place without manual re-addressing |
| ☐P ☐F | 3.7 | Replace-ready discipline: with no lost slot, put a preemie in replace-ready (`x`) near the healthy pair | Members refuse it until a replacement is armed; it collects only flagged offers; ordinary preemie behavior does not bypass the flag. Restore it to ordinary preemie/member before §4 |
| ☐P ☐F | 3.8 | Abandon the founder itself (`a` on founder) with child still member; observe; then restore a healthy two-unit network | Child shows Silver/parent-lost truthfully; abandoned founder is slow-blue preemie; restoration path (rejoin/re-found per serial evidence) is logged exactly as seen — this row scores truthful indication, not a preferred mechanism |
| ☐P ☐F | 3.9 | End of base network testing: both Range units members, healthy green, addresses/COM ports recorded | Base network functionality verified with no Bridge/configurator involvement. Only now flash/join the Bridge (§4) |

## 4. Bridge — flash, join as leaf, light testing

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 4.1 | Flash the Bridge unit; make it preemie; power it beside the healthy two-Range network; press nothing | Bridge searches/waits as a window; it does **not** found a rival network, does not claim founder address, does not button-allow |
| ☐P ☐F | 4.2 | Press Bridge BOOT/status | Status print only; no network action, no allow, no founding |
| ☐P ☐F | 4.3 | Allow the Bridge to join from a member press (founder BOOT); record its address/parent in run header part 2 | Bridge joins **as leaf/window only**; both Range units stay healthy; Bridge lamp/serial agree it is a member leaf, never a parent. If leaf-join fails, log the known-open parked bridge leaf-join item and stop — do not chase it here |
| ☐P ☐F | 4.4 | Depower Bridge; exercise the two Range units (press, traffic) | Network is autonomous without the window; nothing about Range behavior depended on the Bridge |
| ☐P ☐F | 4.5 | Repower Bridge | Rejoins as leaf/window; no founding, no allow from the Bridge, no disruption to the Range pair |
| ☐P ☐F | 4.6 | Bridge terminal keys (server not holding port): `h`+Enter, then `x`+Enter, then `a`+Enter | Help lists `a+Enter=abandon h+Enter=help (no replace: bridge is a window)`; `x` does nothing (no replace-ready on the bridge — Dec 31, 2026 ruling); `a`+Enter abandons to preemie, whoami survives |
| ☐P ☐F | 4.7 | Bridge rejoin after abandon/power-cycle while members stay powered and NetAlert on the bridge previous temp: power bridge preemie, do not press yet, watch ~10 s | Members print `attempt rebind: stale temp ... -> live temp ...` after ~3 bridge searches (~4-6 s), re-alert the live temp, bridge goes NetSeen (blue/green) without waiting 60 s engagement + 30 s cooldown; then founder BOOT press joins bridge. Bridge temp does not re-roll in the founding tiebreak (window never founds) |

## 5. Configurator verification — virtual controls command the first two units

*Only now is the configurator used. Prove the instrument, then prove the two
Range units are independent under virtual control, before any complex
testing.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 5.1 | After any Configurator HTML change: close exe → run `build_exe.bat` in `WHAT_C6_SerialBridge/Configurator/` → run fresh `dist\\WHAT_Configurator.exe` → reload page | Footer shows the new PAGE_BUILD (baseline 26123110 or newer). Virtual Output broadcasts stop across the restart and the bridge reconnects — expected, not a fault |
| ☐P ☐F | 5.2 | Force the bridge port from the dist folder, e.g. `.\\WHAT_Configurator.exe --port COM7` (use the actual Bridge COM port) | Configurator connects to the intended Bridge unit, not whichever COM port enumerated first |
| ☐P ☐F | 5.3 | Census; confirm/correct run header part 2 addresses from it | Both Range units appear with address, WHOAMI, abilities, live RSSI matching §2–§3 records; the Bridge itself gets no device card (it never hears itself); addresses verified by census, not memory |
| ☐P ☐F | 5.4 | Open each Range device view; check Changes gate on fresh load | Abilities match Range (TMPTR 1, AI 3, DI 3, DO 3, LED, RGB 1, FET_LOW 3, FET_HI 0, TRIAC 0, PWM 0, DISP 0, or recorded actuals); Changes starts **OFF** on every load |
| ☐P ☐F | 5.5 | Changes OFF: click a Set/link edit | Changes buttons blink, stay OFF, nothing sent (full row §14.9) |
| ☐P ☐F | 5.6 | Create Virtual Button/Output A bound to Range #1 FET 1; create Virtual Button/Output B bound to Range #2 FET 1 (Changes ON for setup) | Each binding read back count-verified on its own unit; no entry appears on the other unit |
| ☐P ☐F | 5.7 | Drive A through 0/25/50/90/100%; watch both units (scope/LED + reply + Traffic) | Range #1 duty and FET reply follow A exactly; **Range #2 does not move** — independence proven in this direction |
| ☐P ☐F | 5.8 | Drive B through 0/25/50/90/100%; watch both units | Range #2 follows B exactly; **Range #1 holds** its last value — independence proven in the other direction; unchanged rebroadcasts have no vote |
| ☐P ☐F | 5.9 | Stop both virtual controls (Stop with Changes OFF); reload page | Stop works with Changes OFF; virtual definitions persist across reload; Changes returns OFF; phone/desktop agree if a phone is used |
| ☐P ☐F | 5.10 | HELP on Main, Virtual Outputs, Add Link | Help matches observed behavior, including PWM (not analog) percent-control terminology |
| ☐P ☐F | 5.11 | Baseline traffic sanity, 60 s idle, then 2 min hands-off | Heartbeats/refreshes ~10 s, no unexplained gaps or duplicate storms; lamps healthy green; no output changes state on its own |

*Complex testing starts here. Touch is flashed/joined next; §7 Touch tiles
and display (including §11 blank/rotate/service/boot) are tested before
§6 Range IO, and §8 PWM pair uses configurator virtual controls first, tile
stepping second.*

## 5B. Link table — the receiver gates

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 5B.1 | Changes ON; open a Range FET output; Add Link → Expand a device by WHOAMI | Candidates grouped by device name; Expand reveals only that device's streams; compatible-streams count shown; identical streams deduped into one row with Virtual Output aliases |
| ☐P ☐F | 5B.2 | Follow a heard stream; read the link table back | Entry written and read back exactly (endpoint-command + endpoint-index + source + command + channel); count-verified readback, not just a success toast |
| ☐P ☐F | 5B.3 | Follow Inverted on a second output from the same stream | Inverted output moves opposite the normal one from the same broadcast — receiver-side gating, sender unchanged |
| ☐P ☐F | 5B.4 | REMOVE a binding | That output stops responding; the sender keeps announcing; other outputs bound to the same stream are unaffected |
| ☐P ☐F | 5B.5 | Try to bind a device to its own stream | Same-device streams are hidden from Add Link (self-control is app-side); output-state streams remain bindable and are labeled "Output state" |
| ☐P ☐F | 5B.6 | Bind a declared-but-not-heard stream (bottom section of candidate list) | Bindable before first heard; after 25 s silence it shows in the declared section with Heard timeout honored; view returns to top after paint |
| ☐P ☐F | 5B.7 | Channel edges: bind channel 1 and a high channel (≤254) where the app allows entry | Channel 1–254 accepted; 0 / 255 rejected or unenterable; tile endpoint identity is AA/index, not stream position |
| ☐P ☐F | 5B.8 | Invalid entry attempt (incompatible ability / FB01 to a validator that should refuse) | Rejected **and logged** — no silent swallow; serial shows the rejected SET_LINK reason |
| ☐P ☐F | 5B.9 | Fill toward the 32-entry table limit on one device (or as far as bench allows) | Entries accumulate without corrupting earlier ones; readback count matches writes; overflow, if reached, refuses cleanly rather than wrapping |
| ☐P ☐F | 5B.10 | Power-cycle the bound device (§15 repeats this in matrix form) | Link table survives; output responds after reboot with no re-binding |
| ☐P ☐F | 5B.11 | Any-Source binding where offered | Tile/output follows the stream from any source and names itself "Any Source" on glass |
| ☐P ☐F | 5B.12 | Same output, multiple abilities (organic clause) | An output may declare/respond under multiple abilities; configurator does not guardrail implausible-but-legal misconfigurations — fan-out mistakes are self-evident, not blocked |

## 5A. Guided Replace and signed clear-lost-slot — configurator paths

*Serial abandon/replace were scored in §3 with two units. These rows need
the proven configurator (§5) and a spare/lost slot.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 5A.1 | Confirm configurator offers no directed abandon | No abandon control exists in the page; eviction requires physical/serial access or signed paths |
| ☐P ☐F | 5A.2 | Guided Replace via configurator for a lost slot | One-verified-step-at-a-time walkthrough; warns spare must not be the lost unit; press stays consent; replacement completes, census clean |
| ☐P ☐F | 5A.3 | Replacement privacy: arm replacement with slot-owning parent's press | Arming press skips the allow broadcast; NetAlert stops once replacement search is seen |
| ☐P ☐F | 5A.4 | Multiple lost slots: lose two children, offer one replacement | First/lowest slot wins — not operator-chosen (slot picker is future work) |
| ☐P ☐F | 5A.5 | Signed clear-lost-slot **with** parent press within 30 s (configurator Resolve) | Challenge/reply/signed clear completes; slot blanked; Amber clears; signed ABANDON_ADDRESS purge in traffic |
| ☐P ☐F | 5A.6 | Signed clear-lost-slot **without** parent press | Clear does **not** complete; Amber remains. The press tooth is real in both directions |
| ☐P ☐F | 5A.7 | After 5A.5, rejoin a fresh unit | Joins normally (§2.3) and can take links; no ghost of the cleared slot interferes |
| ☐P ☐F | 5A.8 | Touch service-page Make Preemie / Make Replacement (page scored §11.6) | Touch abandons/rejoins or reboots white and replaces the intended lost unit; clean census after |


## 7. Touch tiles and display — modes, glass, blank, rotate, service, boot (tested before Range IO)

*Touch joins before §7: flash it, make it preemie, allow it from a member
press, and record its address/parent in run header part 2 from the census —
it has no address to record before that join.*

*Canonical rig for §7–§10: Tile 1.1 and Tile 1.3 bound as an PWM pair to
Range FET 1 (§8 recipe), at least one digital tile, one tile bound to TMPTR or
AI, one unbound tile.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 7.1 | Page through tile pages (4 tiles/page, DISP count = pages) and Settings | Paging is responsive; Settings layout is Network \| Set Alerts over Blank Timeout \| Rotate Display; paging touches rarely land on a setting |
| ☐P ☐F | 7.2 | Digital toggle tile: press repeatedly | Broadcasts toggled 0/100; press = opposite of current actual state (button synced to the physical light), including after the output was changed by someone else (X-way) |
| ☐P ☐F | 7.3 | Unbound tile | Grey "Not Bound", value `--`; pressing sends nothing it shouldn't (unbound-unknown tiles are silent; unbound-but-known mirrors as AI only) |
| ☐P ☐F | 7.4 | Bound-but-unheard tile: bind, then silence the source | Grey + last value after **25 s** silence; press still sends. Named-command tiles excepted — they latch (§13) |
| ☐P ☐F | 7.5 | Source returns after grey | Tile re-lights with fresh value on next heard message; no rebind needed |
| ☐P ☐F | 7.6 | Tap + / hold − tile: quick tap, then press-and-hold | Tap adds Step %; hold subtracts once after ~700 ms; no runaway repeat while held |
| ☐P ☐F | 7.7 | Long name / long Line 2 (>9 chars) on a visible tile | Text scrolls; scrolling does **not** flicker the tile or page (§18.5); neighboring tiles do not repaint visibly |
| ☐P ☐F | 7.8 | Rapid paging / alert scroll / value updates | No full-screen black-flash repaint; only the changed tile/row redraws |
| ☐P ☐F | 7.9 | Aura output (DisplayMini) / network tile lamp (Touch) | Aura is an assignable output, not the network light; Touch has no configurator RGB/aura endpoint; steady green/red do not blink with serial data |
| ☐P ☐F | 7.10 | Rename the bound device (WHOAMI) from configurator | Tile name updates live on glass without reboot; directed ask/rename traffic is what carries it |
| ☐P ☐F | 7.11 | Rebind a tile to a different stream in configurator | Glass reflects the new binding within ~1 s, no reboot; value shows `--`/grey until heard; retained send value stays off the wire until sync (§18.3) |
| ☐P ☐F | 7.12 | Remove a tile's binding | Tile returns to grey Not Bound live; its old stream no longer moves it |

### 11. Blank, rotate, service page, boot page — part of display testing

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 11.1 | Cycle Blank Timeout: 30 s, 1, 3, 5, 10 min, Never | Each choice takes effect; default is 3 min; choice persists across power cycle |
| ☐P ☐F | 11.2 | Let screen blank; touch once; touch again | Wake-touch is ignored (does not press the tile under the finger); the next touch works |
| ☐P ☐F | 11.3 | Rotate Display toggle | Glass rotates 180°; touch coordinates follow the rotation (presses land on the tile shown); rotation persists across power cycle |
| ☐P ☐F | 11.4 | Boot page, healthy member | Powers to Page 1 |
| ☐P ☐F | 11.5 | Boot page while preemie / replacement / Amber / Silver | Powers to Setup page in each of those states |
| ☐P ☐F | 11.6 | Hold Network tile 5 s anytime | Service page opens, outside rotation: Make Preemie / Make Replacement / Normal Operation, no Full Link; press/hold lamp sequence flashing red/white/blue/green, release to fast green blink, second touch executes; untouched page times out harmlessly |
| ☐P ☐F | 11.7 | Service page: choose Normal Operation | Returns to normal pages; no network state changed |
| ☐P ☐F | 11.8 | Reset long-hold (network button) | Second window starts on release after the hold, never before the first ends; stuck button flashes indefinitely rather than executing. (Long-hold scoring was owed — this row is that scoring; log exact timings) |
| ☐P ☐F | 11.9 | Genuine Touch vs DisplayMini glass check | Touch build on JD9853/AXS5106L glass paints and touches; DisplayMini build on ST7789 non-touch paints; flash size was not used to identify touch vs non-touch |

## 8. PWM pair — virtual controls first, tile stepping second

**Primary PWM test source is configurator Virtual Controls (§5), not tile presses.** First drive FET/PWM duty 0/25/50/90/95/100 from a Virtual Output/Button, verify scope duty + FET reply percent + tile feedback, then score tile stepping as the second source. **Tile pair recipe (score setup itself):** Changes ON → Tile 1.1 Mode =
PWM +, Tile 1.3 Mode = PWM −, each Step % set and **Set** pressed →
on the Range output, Add Link → Expand Touch → Follow **Virtual PWM 1**
*and* **Virtual PWM 3** (one entry per stepping tile) → click each tile
under Outputs → Add Link → Expand Range → Follow its reply row (FET Low
Output 1, "Output state" badge). Bind the heard **Virtual PWM** row
(A1/channel), **not** the declared "Analog Input" row (0x71 — a stream tiles
never send; it binds fine and never moves).

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 8.1 | Build the pair exactly per recipe; read back all four entries | Output holds two entries (Virtual PWM 1, Virtual PWM 3); each tile holds its feedback entry to the FET reply; readback counts match |
| ☐P ☐F | 8.2 | From 0%: PWM + repeatedly (Step 10) to 100 | FET steps 10→20→…→100 on scope/LED and glass; every press lands; no missed single packet (§0) |
| ☐P ☐F | 8.3 | **Boolean-FET trap:** settle at 50%, press PWM + once | Goes to **60%**, not 100%. (Regression: FET reply treated as boolean made PWM + jump straight back to 100 after stepping down) |
| ☐P ☐F | 8.4 | From 100%: PWM − repeatedly to 0 | Steps down cleanly through 90/80/…; clamps at 0, never wraps or goes negative |
| ☐P ☐F | 8.5 | **Stale sibling vote trap:** settle at 90%, press PWM + once; then wait through two 10 s refreshes without touching | Reaches **100% and stays**. (Regression: sibling tile's previous-actual 90% rode in the all-tiles press packet after the new 100%, counted as a changed vote, overwrote it, and unchanged rebroadcasts never restored 100 — PWM + stopped at 90) |
| ☐P ☐F | 8.6 | Press-packet contents: capture TAP for one PWM + press | Press packet carries **only the pressed tile**; the 10 s refresh announces every known tile, by then all synced to the same actual |
| ☐P ☐F | 8.7 | Rapid presses: 5× PWM + quickly from 0 | Accumulates from the commanded value to 50%; stale feedback reporting the pre-command value does not revert the commanded value mid-burst |
| ☐P ☐F | 8.8 | Change Step % (e.g. 10 → 25) via defined setting, Set, step again | New step applies immediately; 25% increments; overshoot clamps at 100 |
| ☐P ☐F | 8.9 | Break the recipe on purpose: remove the Virtual PWM 3 entry from the output, press PWM − | Output does not move (receiver gating — the tile still announces); glass feedback still shows truth. Restore Virtual PWM 3 and confirm recovery. This is the operator-error shape, self-evident, no protection machinery |
| ☐P ☐F | 8.10 | Remove one tile's feedback binding; step with the other tile | The feedback-less tile's belief can clamp against reality (documented behavior); restoring feedback re-syncs it. Note: paired-tiles-share-one-channel and destination-specific PWM% are **(known-open)** — not scored |
| ☐P ☐F | 8.11 | X-way: change FET from configurator Virtual Output, then PWM + | Tile stepping starts from the actual value the reply reported, not from its last commanded value |
| ☐P ☐F | 8.12 | **Boot-0 trap:** settle FET at 60%, power-cycle Touch only, touch nothing for 30 s | FET **stays at 60%**. (Regression: boot sendValue 0 was announced before the reply was adopted and drove the output to 0% on power cycle). Unknown tiles stay silent until press or reply/named sync |
| ☐P ☐F | 8.13 | Same as 8.12 but rebind a tile instead of rebooting | Retained send value stays off the wire until feedback sync; output does not jump |

## 9. Tile naming, Line 2, Value format, Unit

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 9.1 | Tile Name empty (default) | Line 1 = bound WHOAMI, or "Not Bound"; address shown until WHOAMI is learned, then name replaces it |
| ☐P ☐F | 9.2 | Set Tile Name to a custom string, Set | Glass shows custom name immediately (redraw now, no reboot); configurator shows the stored value on re-open |
| ☐P ☐F | 9.3 | Clear Tile Name back to empty, Set | Returns to WHOAMI / Not Bound default |
| ☐P ☐F | 9.4 | **24-char trap:** set Tile Name to exactly 24 characters | Full 24 stored and displayed (scrolling if needed); configurator text box shows all 24 after set/reply — not truncated to 20 |
| ☐P ☐F | 9.5 | Attempt 25+ characters in Name / Line 2 / Unit / WHOAMI rename | Capped/refused at 24 with a clear message ("Names are capped at 24 characters" for WHOAMI); no silent mid-string corruption, no overflow into the next setting |
| ☐P ☐F | 9.6 | Line 2 empty (default) | Line 2 = `ch<channel>` for stream tiles; second named word for two-word named tiles; blank where channel is meaningless |
| ☐P ☐F | 9.7 | Set Line 2 custom text (incl. >9 chars, and 24 chars) | Overrides the default sub-label; scrolls like line 1 when long; no flicker (§18.5); clearing restores default |
| ☐P ☐F | 9.8 | Value format = Auto on percent / AI / TMPTR / RGB / DI tiles | Auto renders per ability: `60%`, volts, `72F`, `#XXXX`, ON/OFF respectively |
| ☐P ☐F | 9.9 | Value format = Percent, then Raw, then On/Off, on the same tile | Each format renders as labeled; Raw shows the underlying value; On/Off collapses nonzero to ON |
| ☐P ☐F | 9.10 | Value format = Hidden | Value not shown; name/line 2 still shown; tile still presses and broadcasts normally |
| ☐P ☐F | 9.11 | Unit suffix set (e.g. `rpm`, ` gal`) with Auto and Raw; then Percent and Hidden | Unit appended in Auto/Raw; behavior in Percent/Hidden recorded as-is (append or not) and consistent after power cycle |
| ☐P ☐F | 9.12 | WHOAMI rename to 24 chars; erase WHOAMI | 24-char name stored in device EEPROM, census/tiles show it whole; erase returns factory name; rename survives preemie reset and reflash |
| ☐P ☐F | 9.13 | Phone-width configurator: open Touch device view on a phone | Defined-setting rows (Mode/Step/Name/Line 2/Value/Unit, alert row) shrink/wrap; label keeps minimum width; Set stays visible and tappable |

## 10. Alerts

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 10.1 | Set Hi threshold on a tile (configurator Lo left / Hi right), drive value across it | Alert latches; display de-blanks and holds on; alert presentation overrides front/blank screen until touched |
| ☐P ☐F | 10.2 | Dismiss the alert while value still beyond threshold | Dismiss suppresses that excursion; no immediate re-alert while still active; web card/banner pale red when dismissed-but-active |
| ☐P ☐F | 10.3 | Bring value back inside, then cross again | Re-arms after inactive; re-crossing re-alerts. Hysteresis is time/latch based, not chatter on the threshold |
| ☐P ☐F | 10.4 | Hi and Lo on the same tile, cross each in turn | HIGH and LOW independent; each latches/dismisses/re-arms on its own |
| ☐P ☐F | 10.5 | Trigger alerts on 3+ tiles | Multi-alert list scrolls/highlights on glass as desired; dismiss acts on the highlighted alert; list capacity up to 15 |
| ☐P ☐F | 10.6 | Alert while screen blanked; NetAlive traffic only (no alert) while blanked | Alert wakes the screen; NetAlive never wakes a blanked screen |
| ☐P ☐F | 10.7 | Configurator alert view during active / dismissed / clear states | Red when active, pale red dismissed-but-active/clear; thresholds read back as set; alert levels are bridge-shared (visible on phone, not browser-local) |
| ☐P ☐F | 10.8 | Power-cycle Touch with thresholds set | Thresholds persist in NVS; alerting resumes without re-entry |

## 6. Range IO — monitor device outputs; no injected signal inputs required (tested after Touch/PWM)

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 6.1 | Monitor DI 1–3 broadcasts/output state as device-created values; only exercise a channel if a safe existing contact is already available — no injected-input rig required | DI broadcasts carry correct channel/value; bound output follows; release is seen as clearly as press |
| ☐P ☐F | 6.2 | Drive DO 1–3 from a bound stream | DO pins follow; DO reply/output-state broadcast reports actual state for X-way truth |
| ☐P ☐F | 6.3 | Monitor AI 1–3 steady-voltage broadcasts in float volts; if a channel is unconnected/floating record observation only. A steady known voltage, if already available from supply/reference, may be monitored — PWM duty must not be substituted and called analog | AI broadcasts float volts; percent byte is the convenience ratio; tile bound to physical AI shows volts (e.g. `2.50V`), and physical-AI replies (centivolts) never sync a tile's send value as percent |
| ☐P ☐F | 6.4 | Monitor TMPTR device-created temperature broadcast; warm/cool only if already practical | Temperature broadcasts in °F; tile shows e.g. `72F`; alert thresholds compare in the same units |
| ☐P ☐F | 6.5 | FET_LOW 1–3 at 0 / 25 / 50 / 95 / 100% via bound stream; scope or LED witness | Duty matches commanded percent at the pin (LEDC 400 Hz); 95% is 95%, not "on" |
| ☐P ☐F | 6.6 | **FET reply truth:** read FET reply/output-state at 50% and 95% in Traffic and on a bound tile | Reply carries the percent duty (50, 95) — **never booleanized to 100 for any nonzero** (§18.2) |
| ☐P ☐F | 6.7 | RGB 1: bind to a virtual RGB stream, send colors | Onboard WS2812 paints the commanded color; RGB linking is explicit (endpoint 75/1), not peer-derived; color change ~500 ms in ranging use |
| ☐P ☐F | 6.8 | Range out-of-box behavior: two Range units, FullLink pairing press ritual | Link/unlink/relink works; FET 1–3 follow peer PWM 1–3 and RGB 1 follows peer virtual RGB 1 per the pairing entries; simulated outputs step with nothing attached; unit stays "Ranging" |
| ☐P ☐F | 6.9 | Unpair (FullLink unlink) | Pairing entries removed; outputs stop following the peer; manual configurator links on the same outputs are untouched |
| ☐P ☐F | 6.10 | Boot state of outputs: power-cycle a Range with FET at 60% | Outputs come up safe/off at boot and then adopt truth from bound streams/replies; no spurious 0% or 100% command is *sent by* the rebooting unit to others (§18.3 is the Touch side of this) |
| ☐P ☐F | 6.11 | Directed PWM (legacy handler) if exercised via raw send | Directed CMD_PHYS_PWM applies to the addressed channel only; broadcast information paths remain receiver-gated — directed config is the separate class |
| ☐P ☐F | 6.12 | Ability dictionary order in census/identity | Counts read in dictionary order TMPTR…DISP; append-only — no renumbering surprises between builds |

## 12. FA/FB defined settings

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 12.1 | Open Touch device view; watch definitions arrive | Configurator asks the device (FA) before displaying — no cached fiction; Tile 1.1–2.4 Mode/Step/Name/Line 2/Value/Unit declared (48 settings: Mode/Step ids 1–16, Name 17–24, Value 25–32, Unit 33–40, Line 2 41–48); FA04 end marker seen; re-asks after 5 s silence until complete |
| ☐P ☐F | 12.2 | Kinds render generically: choice (Mode, Value), step (Step % 1–100), text (Name/Line 2/Unit) | Correct control per kind with device-supplied choices/labels; no app-specific configurator code needed; per-mode help line under Tile Mode follows the selected mode |
| ☐P ☐F | 12.3 | Set each kind; re-open device view | Values read back as stored on the device (FB get/reply), including current text; Set with Changes OFF sends nothing (§14.9) |
| ☐P ☐F | 12.4 | **FB01 broadcast:** bind a Range FET to a numeric Defined Setting (e.g. Tile 1.1 Step %), then change that setting | FET follows the new value at the moment of Set — FB01 value broadcast is bindable information, gated by the receiver's link table |
| ☐P ☐F | 12.5 | **No-refresh trap:** bind to a defined setting and wait, without changing it | Nothing moves until the setting is next set — FB01 broadcasts only at set time, no refresh on bind or boot. Score P when this is understood and the follow-on Set (12.4) works; do not file the stillness as a bug |
| ☐P ☐F | 12.6 | **Mode-as-percent trap:** bind FET to Tile Mode setting (id 1), set modes 0–3 | FET renders 0–3% duty — correct wire behavior, wrong test choice. Score with Step % instead (Step 10 = plain 10%) |
| ☐P ☐F | 12.7 | **Catalog-session trap:** fresh configurator page, go straight to Add Link on Range before opening Touch view | Defined Setting rows may be absent until the Touch device view has been opened in that page session; after opening it, rows appear. Record which behavior your build shows |
| ☐P ☐F | 12.8 | Text settings in Add Link | Name/Line 2/Unit do **not** broadcast FB01 and do not appear as bindable streams; numeric settings do |
| ☐P ☐F | 12.9 | Directed-config discipline: FA ask / FB set-get traffic in TAP | FA/FB set/get are directed configuration (default-deny, explicit handler); a device with no handler (Bridge) refuses — validator refuses all, no bindable endpoint, no defined settings |
| ☐P ☐F | 12.10 | Invalid setting value (out-of-range step, bad choice index) via raw send if attempted | Device clamps/defaults safely (step → valid range, mode → Digital) and does not corrupt neighboring settings; NA/error sentinels used where defined |
| ☐P ☐F | 12.11 | Text reply width: set Name/Line 2 to 24 chars, read back via FB | Full 24 chars return (FA03/FB05 widened 20→24); builder allows a single full block; no truncation at 20 anywhere in the chain |
| ☐P ☐F | 12.12 | Power-cycle Touch; re-open device view | All defined-setting values persist (NVS) and are re-declared truthfully |

## 13. Named commands

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 13.1 | Add Command on a Range output: Good Morning → Turn On; broadcast Good Morning (virtual output or tile) | Output turns on; action (Turn On) lives in the output's link entry — the named message carries value 1/100, no stored value byte |
| ☐P ☐F | 13.2 | Same output: Goodnight → Turn Off (inverted entry under the Turn Off label) | Output turns off on Goodnight; configurator labels stay Turn On/Turn Off over normal/inverted entries |
| ☐P ☐F | 13.3 | Percent action: named command set to e.g. 40% on a FET | FET goes to 40% on the named broadcast |
| ☐P ☐F | 13.4 | Latch: send Good Morning, then silence for >25 s (past grey timeout) | Named state latches with no expiry/grey decay; output holds until the opposite command |
| ☐P ☐F | 13.5 | Tile bound to two named words (e.g. Good Morning / Goodnight) | Line 1 = first word, Line 2 = second word (unless Line 2 text overrides, §9.7); press sends opposite of latched state; tile does not grey |
| ☐P ☐F | 13.6 | All named commands offered (IDs 0x00–0x08) | Every named command selectable where the app declares support; greyed Turn On/Off explained by Changes OFF, incomplete link readback, or undeclared support — not a dead control |
| ☐P ☐F | 13.7 | Bridge as named sender; Bridge as named receiver | Bridge broadcasts named commands via Virtual Output; bridge itself responds to none (no bindable outputs) |
| ☐P ☐F | 13.8 | FA/FB/FE are not named commands | Defined-setting and proprietary traffic never triggers named-command entries, and vice versa |

## 14. Bridge, Virtual Outputs/Buttons, Configurator, HELP

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 14.1 | Virtual Buttons: configure a button (command/value), bind a Range output to it, press on desktop | Output follows; button state/color identical on phone and desktop (bridge-owned, `what_config.json` beside exe) |
| ☐P ☐F | 14.2 | Press the same Virtual Button from a phone (QR) | Same effect; any phone toggles; 10 s + on-change broadcast keeps late joiners truthful |
| ☐P ☐F | 14.3 | Virtual Output rate mode: set command/value/rate, Start | Broadcasts at the set rate from the bridge address, relayed by devices with children; Traffic shows source = bridge |
| ☐P ☐F | 14.4 | Virtual Output step / playlist modes | Values step / play the list as configured; last playlist mode resumes and persists |
| ☐P ☐F | 14.5 | Stop a running Virtual Output | Stops immediately; **Stop always works, even with Changes OFF** |
| ☐P ☐F | 14.6 | Reload configurator page while a Virtual Output runs | Broadcast survives page reload; page re-acquires truthful state |
| ☐P ☐F | 14.7 | Turn Changes OFF while a Virtual Output runs; restart bridge host while one runs | Broadcasts stop on Changes OFF and on bridge-host restart (documented), and do not silently resume |
| ☐P ☐F | 14.8 | Press a configured Main-page Virtual Button with Changes OFF | Press works (user endpoint); but Start/Send/Step/Play in Settings require Changes ON |
| ☐P ☐F | 14.9 | **Changes OFF blink trap:** with Changes OFF, click Set on a defined setting (and one link edit) | Every Changes button blinks several times, text stays "Changes: OFF" throughout, message says Changes are OFF, and **nothing is sent** — TAP shows no set/link frame; the value on the device is unchanged |
| ☐P ☐F | 14.10 | Edit button names / Virtual Output parameters with Changes OFF | Allowed (documented exception); starting/sending them is not |
| ☐P ☐F | 14.11 | Census, alert Dismiss with Changes OFF | Both still work; editing/sending gates remain OFF |
| ☐P ☐F | 14.12 | HELP: open HELP on Main, Virtual Buttons, tile, Defined Settings, Outputs, Add Link, Add Command, device, Settings, Traffic views | Topic follows the active view/section; quick summary plus expandable deeper explanation; tile input/output and PWM-pair recipe present and accurate against §8 |
| ☐P ☐F | 14.13 | HELP accuracy spot-checks | Broadcast/receiver-gate explanation, FA/FB numeric-vs-text, grouped tile settings, Changes exceptions, and bridge-owned Virtual Outputs all match observed behavior in this run |
| ☐P ☐F | 14.14 | Bridge depowered entirely; exercise Touch↔Range links | Network is autonomous: links, tiles, named commands keep working with no bridge/configurator (window, never master) |
| ☐P ☐F | 14.15 | Bridge rejoins after depower | Rejoins as leaf/window; configurator census truthful again; no network disruption, no founding, no allow from the bridge |
| ☐P ☐F | 14.16 | Raw SEND / command builder (Changes ON): build a message from command list, send | Correct block on the wire (suffix = total block byte count); malformed SEND answered with a single ERR line, not silence or a hang |
| ☐P ☐F | 14.17 | 16 Virtual Buttons configured | All 16 usable; settings persist in `what_config.json`; separate bridge hosts (house/RV) keep separate files |

## 15. Persistence — power-cycle matrix

*Cycle one thing at a time; score every cell. "Survives" means truthful after
reboot with no re-entry, no re-link, no re-join ritual.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 15.1 | Power-cycle Touch | Address/parent, link table, tile Mode/Step/Name/Line 2/Value/Unit, alert thresholds, blank choice, rotation, WHOAMI all survive; boot-0 trap row 8.12 still passes |
| ☐P ☐F | 15.2 | Power-cycle a Range output unit | Address, links, WHOAMI survive; output adopts truth from bound streams; bound tiles re-light |
| ☐P ☐F | 15.3 | Power-cycle the founder | Network reforms/heals; children do not need re-join; Amber/Silver during outage, clear after; links work after |
| ☐P ☐F | 15.4 | Power-cycle Bridge + configurator host | Virtual Button definitions, alert levels, settings survive (`what_config.json`); running broadcasts do not resume (§14.7); Changes starts OFF |
| ☐P ☐F | 15.5 | Power-cycle **everything** simultaneously | Network reforms, addresses/links/settings intact, tiles truthful after first heard messages, no unit stuck preemie, no output driven to a wrong value by a booting peer |
| ☐P ☐F | 15.6 | Preemie reset a unit with a custom WHOAMI | WHOAMI survives preemie reset; links return to non-configured until re-bound (abandon semantics), name does not |
| ☐P ☐F | 15.7 | Reflash a unit with the same build | WHOAMI and stored identity survive reflash; census restores names (placeholder "WHAT device" only transiently from heard traffic) |

## 16. Range and repeat

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 16.1 | Relay: founder → middle unit (has live children) → far display/output, far unit out of direct founder range | Member broadcast repeats **verbatim** through the middle unit; far output follows; TAP/copy-count shows the relayed copy |
| ☐P ☐F | 16.2 | Dedupe: same broadcast heard twice within 2 s | Second copy not re-repeated (2 s dedupe ring); no repeat storm; identical resends distinguished by rolling counter where counters apply |
| ☐P ☐F | 16.3 | Child offers are direct-only: preemie in range of a repeater but not the offering parent | Offer is **not** relayed to the preemie (an offer heard means the parent is in direct range — hard rule) |
| ☐P ☐F | 16.4 | Leaf repeats nothing: broadcast audible only via a leaf | Leaf does not repeat; a unit beyond the leaf does not hear it through the leaf |
| ☐P ☐F | 16.5 | Directed traffic stays subtree-gated | Directed config to a unit in another branch is not forwarded sideways (sibling branch); it reaches its subtree destination |
| ☐P ☐F | 16.6 | Range walk (clean rig: founder + middle + display only; bridge leaf for initial binding only, no Virtual Output traffic while walking; display RGB bound once to founder's always-on RGB stream) | Record distance/steps to first missed color change and to loss; color change ~500 ms while in range; **every missed single packet logged** (§0). Reference: Dec 26 relay ~195 steps / ~146 m through COM9 — hold that build's standard; a large shortfall is a defect, a small variance is conditions |
| ☐P ☐F | 16.7 | Return walk / re-entry | Link recovers without ritual when back in range; Amber/Silver clear; no re-link needed |
| ☐P ☐F | 16.8 | Traveler rebroadcast by leaves | **(known-open)** — unresolved design question; record observed behavior only |

## 17. Security and adoption

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 17.1 | Key distribution inspection: capture a join in TAP | Founder-kept 32-bit key + epoch rotates every birth; distribution is wrapped parent→child, **never in the clear**; latchkey never appears in Adoption traffic |
| ☐P ☐F | 17.2 | Signed net-allow, happy path | Keyed members accept the signed allow; join completes (§2.3 lamps still scored) |
| ☐P ☐F | 17.3 | Signed allow fail-closed: unsigned/forged allow presented to a keyed member (raw send if bench-safe) | Refused. A preemie blocking new allows is preferred over a nefarious preemie joining |
| ☐P ☐F | 17.4 | Duplicate return: a second unit appears claiming an existing address | Network alerts; parent proof-challenges and abandons that address network-wide; legitimate unit recovers per Adoption; hijack flag set unconditionally |
| ☐P ☐F | 17.5 | Signed Adoption on eviction/re-address | Old→new migration carries links; adopted unit works at its new address without manual re-binding; a missed adoption is rejected on replay |
| ☐P ☐F | 17.6 | Signed abandon | Abandoned address purged network-wide; unit returns to preemie; no ghost entries keep responding |
| ☐P ☐F | 17.7 | Rolling counters: identical value resent | Distinguished by counter, not swallowed by dedupe; duplicate-return detection with identical values still fires |
| ☐P ☐F | 17.8 | Missed-key resync: unit that missed a key rotation rejoins its own children | Wrapped key re-given to **own children only**; (resync witnesses were owed — log exactly what you see) |
| ☐P ☐F | 17.9 | Configurator security surface | No abandon, no key display, no unsigned clear; CLEARLOST signing happens in firmware — the key never leaves firmware; PC page only parses TAP / sends SEND |
| ☐P ☐F | 17.10 | Keep-address / orphan-reparenting origination; AdultChild / HouseGuest behavior; ability 15+ on a real device | **(known-open)** — placeholder defines only (ADULT_CHILD 0x30, HOUSE_GUEST 0x20; join still hardcodes PERMANENT). Record, do not score as Fail, do not build during the run |
| ☐P ☐F | 17.11 | Honest limits noted in run log | Mix32 is a deterrent, not strong secrecy; re-addressed child's subtree is not migrated; a current-key clone cannot get a latchkey without touching the child. Logged so nobody over-claims the pass |

## 18. Regression traps — dedicated checklist

*Each trap gets its own row even where an earlier section covers it. These are
the bugs that already bit once; the regime exists so they cannot bite quietly
again.*

| P/F | ID | Trap | Expected |
|---|---|---|---|
| ☐P ☐F | 18.1 | **Stale sibling vote** (Dec 31): PWM pair at 90%, PWM + once, wait 20 s | 100% reached and held; press packet carried only the pressed tile; stale sibling resynced before refresh (§8.5/8.6) |
| ☐P ☐F | 18.2 | **Boolean FET reply** (Dec 30): pair at 50%, PWM + once | 60%, not 100%; FET_LOW/FET_HI/LED replies carry percent duty (§6.6/8.3) |
| ☐P ☐F | 18.3 | **Boot 0** (Dec 31): FET at 60%, power-cycle Touch, hands off 30 s | FET stays 60%; unknown sendValue never announced (§8.12) |
| ☐P ☐F | 18.4 | **Changes OFF blink** (Dec 31): Set clicked with Changes OFF | All Changes buttons blink, text stays OFF, nothing sent on TAP (§14.9) |
| ☐P ☐F | 18.5 | **Flicker** (Dec 31): long scrolling Name/Line 2, paging, alert scroll, value updates | No tile/page flicker, no black-flash repaint; only changed regions redraw (§7.7/7.8) |
| ☐P ☐F | 18.6 | **24-char** (Dec 31): Name, Line 2, Unit, WHOAMI at exactly 24; attempt 25 | 24 stored/shown/read-back whole everywhere incl. configurator box and FA03/FB05 reply; 25 capped with message (§9.4/9.5/12.11) |
| ☐P ☐F | 18.7 | FB01 no-refresh-on-bind (§12.5) and Mode-as-percent (§12.6) and catalog-session (§12.7) traps | Each recognized as documented behavior, not filed as a new bug; workarounds (Set to broadcast, score with Step, open device view first) verified |
| ☐P ☐F | 18.8 | Declared "Analog Input" (0x71) bind trap | Recognized: binds fine, never moves; correct bind is heard Virtual PWM A1/channel (§8 recipe) |
| ☐P ☐F | 18.9 | Exe-bundles-HTML trap | Configurator change not scored until exe rebuilt and footer PAGE_BUILD verified (§5.1); "pulled but nothing changed" is a delivery failure, not a code pass |
| ☐P ☐F | 18.10 | Census-as-pass trap | No ritual in this run was passed on census/address alone; lamps, presses, readbacks, and link exercise witnessed (§0) |
| ☐P ☐F | 18.11 | Known warts re-checked, not re-litigated | Yellow lamp may look green on WS2812s; COM9-style mostly-green linger during replace and Amber-not-on-configurator, if seen, are logged with unit/build — filed warts, scored only if behavior changed |
| ☐P ☐F | 18.12 | Missed single packet, anywhere in the run | Every miss logged with time/unit/traffic; zero unexplained misses is the pass bar (§0) |

## 19. Soak and negative tests

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 19.1 | 30-min soak: full bench, PWM pair exercised every few minutes, Virtual Output at modest rate | No hangs, no address churn, no lamp anomalies, no unexplained missed packets; tile values truthful throughout |
| ☐P ☐F | 19.2 | Simultaneous presses: two tiles / tile + Virtual Button at once | Both commands land; final state is one of the commanded values, never a corrupted blend; replies restore truth on glass |
| ☐P ☐F | 19.3 | Power flicker a Range (off <2 s, on) | Recovers to member state; no duplicate-address eviction triggered by its own return; links intact |
| ☐P ☐F | 19.4 | Close configurator, kill bridge host mid-soak | WHAT network continues autonomously (§14.14); nothing on glass or outputs changes because the window closed |
| ☐P ☐F | 19.5 | Phone + desktop configurator simultaneously | Shared state agrees (virtual buttons, alert levels); Changes gate is per-page-load as documented; no split-brain button colors |


## 19A. Edge cases — verify the edges, confirm the base

*Desk pass Dec 31, 2026. These rows sit at boundaries the happy path never
touches: exact timeouts, 0/100 clamps, duplicate presses, power cut
mid-ritual, and the founder/bridge/preemie corners. Score with a stopwatch
and both serial logs; "about right" is not a pass at an edge. Restore
both-members-healthy (or the section's stated rig) between rows.*

### Founder, preemie, and bridge corners

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | E.1 | **Bridge preemie alone:** every other unit off; power Bridge preemie alone 3 min; press its BOOT/status | Bridge never founds, never fast-blue-forms, never green, never button-allows; Searching/status only. A bridge alone founding is a Fail, not a convenience |
| ☐P ☐F | E.2 | Bridge preemie + one Range preemie, no member yet; press Bridge first, then Range | Bridge press allows nothing; network forms only by Range founding/member press (§2); Bridge then joins as leaf only |
| ☐P ☐F | E.3 | **Founder abandon with child member, then child press** (extends 3.8): abandon founder (`a`), wait past 25 s, press BOOT on the orphaned child | Child Silver truthful; child press does not silently crown it founder or invent a PAN; whatever restoration path occurs is logged exactly (known-open: orphan-reparenting origination unbuilt — record, do not Fail the unbuilt path, Fail only untruthful indication) |
| ☐P ☐F | E.4 | Founder abandon, then repower/rejoin the same founder unit as preemie beside its old child | No duplicate-address eviction of the legitimate child; PAN/address outcome logged; links either work or are truthfully non-configured, never half-alive |
| ☐P ☐F | E.5 | Two preemies powered at the exact same moment (same switch strip), repeat 3× | Exactly one founder each time; loser stays slow-blue preemie then NetSeen; never two PANs, never both green, never neither forming past the forming window |
| ☐P ☐F | E.6 | Third preemie introduced while founder+child healthy; press child (non-founder member) to allow | Any member press allows (founder press is not the only allow); third unit joins under a sane parent/address; existing pair undisturbed |
| ☐P ☐F | E.7 | Preemie searching while allow window expires unused, then founder press again | First window expires cleanly (cooldown, §2.6); second press re-offers; preemie joins on the second window with no stale-offer confusion |

### Depower orders and power during ritual

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | E.8 | Depower founder first, child 10 s later; repower child first, founder 60 s later | Child Silver then dark; on repower child never founds rival PAN while founder absent; heals same addresses when founder returns |
| ☐P ☐F | E.9 | Depower child first, founder 10 s later; repower founder first, child 60 s later | Founder Amber after 25 s, then alone-healthy; child rejoins its place on return, Amber clears, no new address |
| ☐P ☐F | E.10 | **Power cut mid-join:** founder press, cut preemie power during fast-blue joining; restore | No half-member ghost: founder Amber/lost or clean absence; restored unit either completes join or returns preemie searching truthfully; retry join succeeds |
| ☐P ☐F | E.11 | **Power cut mid-abandon:** send `a`, cut power during hold-release-press ritual; restore | Unit comes back either member or preemie, indication truthful either way, links match the state claimed; no unit green-but-unreachable |
| ☐P ☐F | E.12 | **Power cut mid-replace:** replacement white/searching, cut replacement power; restore; repeat cutting founder power instead | Lost slot not consumed by a dead replacement; Amber persists truthfully; retry completes into the slot; founder cut does not arm a second replacement |
| ☐P ☐F | E.13 | **Power cut mid-clear-lost:** signed clear started, cut parent power before press / after press (two runs) | Without completed press+signature the slot does not clear; with both, clear is atomic — slot blank or intact, never half-cleared with Amber lying |
| ☐P ☐F | E.14 | Brown-out flicker ×3 (off <1 s) on founder, then on child | No address churn, no duplicate-return eviction of self, no link loss; lamps recover healthy; every missed packet logged (§0) |
| ☐P ☐F | E.15 | Power-cycle Touch mid-alert (alert latched, screen held) | Thresholds persist; alert state after reboot is truthful (re-latches if still beyond threshold or shows clear); no stuck red screen with no alert behind it |

### Press timing and duplicate presses

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | E.16 | Duplicate founder press: BOOT twice within 1 s during allow window, preemie searching | One join, one address; second press does not double-allow a second phantom or restart the ritual into corruption |
| ☐P ☐F | E.17 | Duplicate tile press: double-tap digital tile as fast as glass allows | Two toggles = back to start state, or second tap cleanly ignored with glass truthful — never a stuck intermediate; reply restores truth |
| ☐P ☐F | E.18 | BOOT held down continuously 30 s on a member (stuck button) | No repeated allow spam, no abandon/replace execution from a stuck button; long-hold second window starts only on release (§11.8); release returns healthy |
| ☐P ☐F | E.19 | Press at window edges: founder press, wait 55 s, preemie powered — joins; repeat waiting 65 s | Inside 60 s allow window joins; outside does not join until a fresh press. Log both timings; boundary behavior is the score |
| ☐P ☐F | E.20 | Simultaneous BOOT presses on founder and preemie | Join completes once, clean address/PAN logs; preemie press neither blocks nor double-counts (cf. 2.3A: preemie press alone does nothing) |
| ☐P ☐F | E.21 | Tile press exactly as screen blanks; tile press during alert latch | Blank-wake touch ignored (§11.2) even at the boundary; alert-screen touch dismisses/highlights, does not press the tile beneath |

### Exact timeouts, stale, and grey

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | E.22 | Lost timeout exact: depower child, stopwatch from last heartbeat in log to Amber | Amber at 25 s lost timeout (10 s heartbeat): not at first missed heartbeat, not past ~35 s; record actual seconds |
| ☐P ☐F | E.23 | Silver timeout exact: depower founder, stopwatch to child Silver | Same 25 s discipline; Silver outranks Amber if child also lost; record actual |
| ☐P ☐F | E.24 | Grey timeout exact: silence a tile's source, stopwatch last heard → grey | Grey + last value at 25 s, not before; press still sends while grey; named tiles latch instead (§13.4) |
| ☐P ☐F | E.25 | Freshness edge: source rebroadcasts unchanged value every 10 s for 2 min | Tile never greys (unchanged matches refresh freshness) and output never re-votes; unchanged rebroadcast has no vote but does refresh |
| ☐P ☐F | E.26 | Stale feedback edge: step PWM +, immediately change FET from Virtual Output before reply settles | Tile adopts actual reply, next step bases on actual; commanded never fights actual past one refresh (§8.11 at the boundary) |
| ☐P ☐F | E.27 | Dedupe edge: same broadcast repeated inside 2 s vs after 2 s (TAP witness) | Inside 2 s: not re-repeated. After: treated as new only if counter/value says so; no storm either way (§16.2) |
| ☐P ☐F | E.28 | Blank timeout edge: set 30 s, stopwatch last touch → blank; alert fires at 29 s | Blanks at the set time; alert at the boundary wins and holds screen; NetAlive at the boundary does not wake |

### Boundary values 0 / 100 and numeric edges

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | E.29 | PWM + at 100% (Step 10), PWM − at 0% | Clamps at 100 / 0; no wrap to opposite end, no 110/−10 on glass, reply, or scope |
| ☐P ☐F | E.30 | Step overshoot both ends: 95% + Step 10; 5% − Step 10 | Lands exactly 100; lands exactly 0 |
| ☐P ☐F | E.31 | Step % boundaries: set Step 1, step; set Step 100, step from 0 and from 50 | Step 1 moves 1%; Step 100 goes 0→100 and 50→100 (clamp); Step 0 / 101 refused or clamped truthfully in configurator and device |
| ☐P ☐F | E.32 | Virtual Output values 0 and 100 held 60 s each; then 101 / −1 attempted if enterable | 0 = fully off, 100 = fully on, replies exact; out-of-range unenterable or clamped, never wraps duty |
| ☐P ☐F | E.33 | Alert thresholds at boundaries: Hi = 100, value 100; Lo = 0, value 0; Hi = Lo | Boundary crossing behavior logged exactly (alert at equal, or only beyond — whichever build does, consistently); Hi=Lo does not chatter or latch both ways forever |
| ☐P ☐F | E.34 | Channel boundaries: bind channel 1, channel 254 where enterable; attempt 0 and 255 | 1 and 254 accepted/read back; 0/255 rejected or unenterable (§5B.7 at the exact edge) |
| ☐P ☐F | E.35 | Text boundaries: Name/Line 2/Unit/WHOAMI at 23, 24, 25 chars; empty string Set | 23/24 whole; 25 capped with message; empty restores default; configurator box shows exactly what landed (§18.6) |
| ☐P ☐F | E.36 | Link table full: fill all 32 entries, attempt 33rd | 33rd refused cleanly and logged; existing 32 read back intact; removing one frees exactly one slot |
| ☐P ☐F | E.37 | Defined settings count edge: open Touch view, count declared settings | Exactly 48 declared (ids 1–48), FA04 end marker total matches; no 49th phantom, no missing Line 2 block |
| ☐P ☐F | E.38 | Named latch edge: Good Morning, silence 10 min, then Goodnight | Holds full 10 min (no expiry); opposite command releases; tile never greys (§13.4 long form) |

### Lost slot edges

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | E.39 | Lost slot + ordinary preemie (not replace-ready) joins during Amber | Ordinary join does not steal the lost slot's place/links unless that is the documented lowest-slot behavior — log address taken exactly; Amber state afterward truthful |
| ☐P ☐F | E.40 | Lost slot + replace-ready unit, but no arming press, wait 2 min | Replacement collects flagged offers only, does not complete unarmed; Amber persists; arming press then completes (§3.5/3.6) |
| ☐P ☐F | E.41 | Two lost slots, one replacement, then a second replacement | First/lowest slot filled first (§5A.4); second replacement fills remaining slot; no slot double-filled |
| ☐P ☐F | E.42 | Clear-lost press timing: parent press at ~29 s vs ~31 s after challenge | Inside 30 s completes; outside does not (§5A.5/5A.6 at the boundary); log both timings |
| ☐P ☐F | E.43 | Lost unit returns on its own while replacement is armed/searching | No duplicate-address chaos: one unit holds the slot, the other is truthfully preemie/adopted/evicted per Adoption; census clean at end, chain logged |

## 20. Sign-off, defects, created questions

**Section tally:**

| Section | P | F | Notes |
|---|---|---|---|
| 1 Single Range preemie | | | |
| 2 Second Range/founding/matrix | | | |
| 3 Abandon/Amber/Replace (serial) | | | |
| 4 Bridge join | | | |
| 5 Configurator/virtual independence | | | |
| 5A Guided replace/clear-lost | | | |
| 5B Link table | | | |
| 7 Touch tiles/display (incl. 11) | | | |
| 8 PWM pair/virtual controls | | | |
| 6 Range IO | | | |
| 9 Naming/Line 2/Value/Unit | | | |
| 10 Alerts | | | |
| 12 FA/FB defined settings | | | |
| 13 Named commands | | | |
| 14 Bridge/virtual/configurator/HELP | | | |
| 15 Persistence matrix | | | |
| 16 Range/repeat | | | |
| 17 Security/adoption | | | |
| 18 Regression traps | | | |
| 19 Soak/negative | | | |
| 19A Edge cases (E.1–E.43) | | | |

**Defect log** (one line each: ID, unit/build/address/link map, chain actually
seen, log excerpt reference):

| # | Row ID | Unit / build / address | What actually happened | Disposition |
|---|---|---|---|---|
| | | | | |

**No orphan maybes — questions this run created.** A run is not complete
until each is answered, filed where it survives, or openly flagged unresolved:

- Identification: could any unit/address/name in this run be something else
  than what census claimed? Panel position is not identity.
- Delivery: did every configurator change actually reach the exe/footer the
  operator ran?
- Closure: what depended on anything this run closed (lost slots, alerts,
  virtual outputs left running)?
- Measurement: which numbers (range, timings, duty) need a second-day
  verification before they are final?

| # | Created question | Answer / filed where / unresolved |
|---|---|---|
| | | |

**Verdict:** ☐ Pass — ship/hold this build &nbsp;&nbsp; ☐ Conditional — defects
logged, none blocking &nbsp;&nbsp; ☐ Fail — do not advance; defects above

Signed / date: ______________________
