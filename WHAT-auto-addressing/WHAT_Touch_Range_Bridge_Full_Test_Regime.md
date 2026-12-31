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
| Bridge app (`WHAT_C6_SerialBridge`) | 26123101 | Serial boot line |
| Library `WHAT.h` (`WHAT_SOFTWARE_VERSION`) | 26123101 | Boot banner / census — **this is the base truth, not the app stamp** |
| Library `WHAT.cpp` (`WHAT_NETWORK_VERSION`) | 26123103 | Source / identity readback |
| `WHAT_Command.h` | 26123103 | Source |
| `WHAT_FullLink.h` | 26123101 | Source |
| Configurator page (`PAGE_BUILD`) | 26123109 | Page footer — **footer, not the repo file** |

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
- Ratio / precision percent for analog: discussed, not built. Physical AI is float volts; percent is convenience.
- True steady-voltage analog **output**: no AO ability/output in current apps (see terminology below).
- Amber indication on configurator, COM9-style mostly-green linger, yellow lamp looking green: filed warts; log if seen.
- Dec 27 join anomaly: data point, not explained; capture offers/adoption if recurs.

### Terminology — analog is not PWM (Gary, Dec 31)
- **Analog** means a steady voltage, nominally 0–5 V or 0–supply. Physical AI broadcasts float volts. Test analog by monitoring a steady voltage / device-created analog value in volts; do not call a duty cycle analog voltage.
- **PWM** means a switched waveform whose duty percent is the value. Tile Analog +/− modes and Virtual Analog percent are percent commands; when bound to FET/PWM they render PWM duty at the pin. Section 8 is therefore PWM testing.
- **Software implication:** no software change is needed to test existing PWM duty or monitor existing AI volts. A true steady 0–5 V analog output would need new hardware (DAC or filtered PWM + buffer) and software: a new AO ability/command family or an app-declared defined-setting/output, rendering, reply/output-state, configurator candidate labeling, and tile percent-to-volts mapping. Do not score absence of AO as a failure in this regime.

### Bench hardware limits and execution order
- Gary does not have enough hardware to create actual signal inputs for every DI/AI/TMPTR channel. Do not require injected inputs. Monitor device-created outputs, broadcasts, replies, glass, scope/LED, and configurator readback. Floating/unconnected inputs are observations, not passes.
- **Start every unit from preemie.** No section assumes a pre-existing network.
- Execution order: §1 setup/preemie → §2A configurator verification → §3 join (bridge preemie first) → §4 abandon/replace → §5 link table → §7 Touch tiles + §11 display → §8 PWM via virtual controls → §9 naming → §10 alerts → §6 Range IO → §12–§19. Section numbers/row IDs stay stable for defect references; order above governs.

- Destructive rows (abandon, replace, clear-lost, factory rename erase) say so.
  Do them in regime order; later sections assume the network §3–§4 leave behind.
- Keep the TAP / serial log for the whole run. Several rows are scored from
  traffic, not from glass.

**Run header — fill in before starting:**

| Field | Value |
|---|---|
| Date / operator | |
| Units on bench (COM port → role) | |
| Founder address / PAN | |
| Touch address | |
| Range addresses | |
| Bridge address / port | |
| Configurator host + footer PAGE_BUILD | |
| Log file name | |

---

## 1. Setup prerequisites, versions, census

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 1.1 | Confirm Arduino board selection on every unit before flashing | ESP32C6 Dev Module, **USB CDC Enabled**, esp32 package 3.3.x. Board selection was not switched to make a build fit |
| ☐P ☐F | 1.2 | Flash Touch, each Range, and Bridge from the pulled repo; compile baseline first, then the new build | Each compiles clean; no twin-folder doubt — the folder line in the IDE matches the repo path you pulled |
| ☐P ☐F | 1.3 | After any Configurator HTML change: close exe → run `build_exe.bat` in `WHAT_C6_SerialBridge/Configurator/` → run fresh `dist\WHAT_Configurator.exe` → reload page | Footer shows the new PAGE_BUILD (baseline 26123109 or newer). Virtual Output broadcasts stop across the restart and the bridge reconnects — that interruption is expected, not a fault |
| ☐P ☐F | 1.4 | Force the bridge port from the dist folder, e.g. `.\WHAT_Configurator.exe --port COM7` | Configurator connects to the intended bridge unit, not whichever COM port enumerated first |
| ☐P ☐F | 1.5 | Record every stamp from boot banners / census / footer into the run header | Library base stamp read from banner/census (not app stamp); Touch, Range, Bridge, Configurator stamps all ≥ baseline or the shortfall is logged as a defect before proceeding |
| ☐P ☐F | 1.6 | Power the full bench: founder Range, second Range, Touch, Bridge | Each unit boots without hanging on serial (native USB CDC, prints drop rather than stall); Touch glass paints; no unit sits in a reboot loop |
| ☐P ☐F | 1.7 | Open Configurator, run Census | Every powered member appears with address, WHOAMI, abilities, live RSSI; the bridge itself gets no device card (it never hears itself) |
| ☐P ☐F | 1.8 | Verify addresses by census, not from memory | Run header addresses match census exactly; any address that moved since last session is noted, and old link expectations are re-derived from readback, not assumed |
| ☐P ☐F | 1.9 | Open each device view once | Abilities match the app: Range = TMPTR 1, AI 3, DI 3, DO 3, LED, RGB 1, FET_LOW 3, FET_HI 0, TRIAC 0, PWM 0, DISP 0 (or recorded actuals); Touch = DISP tiles; Bridge = window, no bindable outputs, Add Command grey |
| ☐P ☐F | 1.10 | Check Changes gate on fresh page load | Changes starts **OFF** on every load; a Changes button is present on every card |
| ☐P ☐F | 1.11 | Confirm test instruments ready: scope or LED+resistor on a FET output, second browser/phone for Configurator, stopwatch | FET duty can be witnessed independently of glass/configurator claims |
| ☐P ☐F | 1.12 | Make **every** unit preemie before powering the regime (Touch, each Range, Bridge); record preemie lamp/serial for each | No unit is a member, founder, replacement-ready, or carrying a usable old address/link expectation; WHOAMI may survive, network state does not |
| ☐P ☐F | 1.13 | Power **Bridge preemie first, alone**, before any founder/member; press BOOT/status; wait several minutes | Bridge does **not** found a network, does not become founder, does not button-allow, and does not claim address 0000 as founder; it searches/waits as a window/leaf. Any founding is a Fail |
| ☐P ☐F | 1.14 | With Bridge still preemie, power one Range preemie and allow founding per §3; then join Bridge as leaf | Range founds; Bridge joins only as leaf/window after member allow; configurator census then works. If Bridge leaf-join fails, log known-open parked item and continue only if configurator path can be established without masking the failure |


## 2A. Configurator verification — very early, before tile/PWM scoring

*Do this as soon as Bridge is a leaf and census works, before §7/§8. The
configurator is the test instrument for virtual controls; prove the instrument
first.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 2A.1 | Verify exe/footer PAGE_BUILD, bridge port, census, device views, Changes starts OFF | Footer is the build under test; every member truthful; Bridge has no bindable outputs |
| ☐P ☐F | 2A.2 | Changes OFF: click a Set/link edit | Changes buttons blink, stay OFF, nothing sent (§14.9) |
| ☐P ☐F | 2A.3 | Changes ON: open Touch + Range views; read link tables and defined settings | Readback count-verified; grouped tile Mode/Step/Name/Line 2/Value/Unit; per-mode help follows selection |
| ☐P ☐F | 2A.4 | Create one Virtual Button and one Virtual Output (PWM percent), bind Range FET, press/start/stop from configurator | Scope/LED duty and FET reply follow virtual control; Stop works with Changes OFF; phone/desktop agree |
| ☐P ☐F | 2A.5 | HELP on Main, tile Mode, Defined Settings, Add Link, Virtual Outputs | Help matches observed behavior, especially analog-vs-PWM terminology and pair recipe |
| ☐P ☐F | 2A.6 | Reload page; restart exe/host if safe | Virtual definitions/settings persist; running broadcast behavior matches §14.6/14.7; Changes returns OFF |

## 2. Baseline traffic sanity

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 2.1 | Watch Traffic/TAP for 60 s idle | Heartbeats / periodic refreshes arrive on cadence (~10 s); no unexplained gaps; no duplicate storms |
| ☐P ☐F | 2.2 | Filter log to system/MAC only, then back to all | Filter hides data traffic as labeled; nothing is lost from the underlying TAP when filter is cleared |
| ☐P ☐F | 2.3 | Note each unit's network lamp at idle | Members: green healthy pattern. No preemie wears green. No Amber/Silver with everything powered and in range |
| ☐P ☐F | 2.4 | Press nothing; confirm no output changes state on its own for 2 min | FET/RGB/tile values hold; unchanged rebroadcasts have no vote (see §18.1) |

## 3. Join — founding, allow, preemie behavior

*Use a spare Range or the second Range made preemie for 3.2 onward. Restore a
working network before §5.*

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 3.1 | Power one preemie alone, no network in range | It founds or keeps searching per first-to-hear rule; blue searching pattern (2 s); never green while preemie; does no app traffic until member |
| ☐P ☐F | 3.2 | With network running, power a preemie; press network button on any member | Member press initiates offers; preemie blue 500 ms (sees network) → 100 ms (evaluating) → joins; member green/blue alternating while waiting for allow; green solid 5 s when joined both sides |
| ☐P ☐F | 3.3 | Repeat 3.2 with two members able to offer | Preemie chooses the **lowest address** (founder fills first); RSSI is diagnostic only and does not choose the parent — moving the preemie nearer a higher-address member does not change the choice |
| ☐P ☐F | 3.4 | Time the allow window: press member, wait, then power preemie late in the window | Press freshness lasts the full 60 s window; a join completing inside it is accepted without a second press |
| ☐P ☐F | 3.5 | Let an allow window expire with no preemie | Cooldown breathes dim green to off — never a NetAlert-like pattern; network returns to healthy green |
| ☐P ☐F | 3.6 | Missed-search case: power preemie where a member misses its search, then press that member | Allow-engage + CSMA backoff binds the temp ID from the heard allow and engages to offer; join completes without power-cycling either side |
| ☐P ☐F | 3.7 | Bridge discipline: make the bridge a preemie near the network; press its BOOT/status button | Bridge never founds and never button-allows; BOOT press prints status only, no network action. (Bridge leaf-join failure is parked unresolved — if it will not join as a leaf, log it as the known parked item, do not chase it here) |
| ☐P ☐F | 3.8 | After each join, census + exercise one pre-existing link | New unit present with sane address; old links still work; census alone was not taken as the pass — lamp sequence and link exercise were witnessed |
| ☐P ☐F | 3.9 | Join anomaly watch (Dec 27 data point) | If a unit lands under an unexpected/vanished parent or at an unexpected address (e.g. Touch at 0011 under a vanished 0001), **capture offers + adoption prints from the log before touching anything**, file as data point, do not explain it away. Clean joins: mark P and note "no anomaly" |

## 4. Abandon, replace, clear-lost-slot

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 4.1 | Abandon a leaf via serial `a` (configurator deliberately has **no** abandon function) | Unit leaves, returns to preemie searching (blue, never green); its tiles/links return to non-configured state; parent eventually shows Amber for the lost child |
| ☐P ☐F | 4.2 | Confirm configurator offers no directed abandon | No abandon control exists in the page; eviction requires physical/serial access or signed paths — a network-only visitor cannot evict units |
| ☐P ☐F | 4.3 | Depower a child; watch parent | After **25 s** lost timeout (10 s heartbeat) parent shows Amber (flashing yellow, child lost); not before ~2 heartbeats, not never |
| ☐P ☐F | 4.4 | Depower a parent; watch its child | After 25 s child shows Silver (flashing white, parent lost); Silver outranks Amber and the pairing pattern if both apply |
| ☐P ☐F | 4.5 | Repower the lost unit (same unit, no ritual) | It resumes its place; Amber/Silver clear; links work with **no re-linking**; persistence both ways |
| ☐P ☐F | 4.6 | Guided Replace via configurator: follow the one-verified-step-at-a-time walkthrough for a lost slot | Guide warns the spare must not be the lost unit itself, opens the spare's serial first, waits for parent red/white before BOOT; press stays consent at each step; replacement completes and census is clean |
| ☐P ☐F | 4.7 | Replace-ready preemie discipline: serial `x` on a spare (steady white) near a healthy network with no lost slot | Members refuse it until abandon/replacement arming; it collects only flagged replacement offers; an ordinary preemie does not steal a replacement slot — and if one apparently accepts a flagged offer as lowest heard, capture the log (§3.9) |
| ☐P ☐F | 4.8 | Replacement privacy: arm replacement with the slot-owning parent's press | The arming press skips the allow broadcast (replacement is private); NetAlert stops once a replacement search is seen |
| ☐P ☐F | 4.9 | Multiple lost slots: lose two children, offer one replacement | First/lowest slot wins — not operator-chosen (slot picker is future work; GET_LOST_CHILDREN feeds it later) |
| ☐P ☐F | 4.10 | Signed clear-lost-slot **with** parent press: configurator per-child Resolve, press parent within 30 s | Challenge/reply/signed clear completes; slot blanked; Amber clears; signed ABANDON_ADDRESS purge seen in traffic |
| ☐P ☐F | 4.11 | Signed clear-lost-slot **without** parent press: Resolve, do not press | Clear does **not** complete; Amber remains. The press tooth is real in both directions |
| ☐P ☐F | 4.12 | After 4.10, rejoin a fresh unit | It joins normally (§3.2) and can take links; no ghost of the cleared slot interferes |
| ☐P ☐F | 4.13 | Touch service-page Make Preemie (§11.6 covers the page; score the network effect here) | Touch abandons and rejoins cleanly; tiles return per link table after rejoin |
| ☐P ☐F | 4.14 | Touch service-page Make Replacement | Touch reboots white (replace-ready), replaces the intended lost unit, clean census after |

## 5. Link table — the receiver gates

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 5.1 | Changes ON; open a Range FET output; Add Link → Expand a device by WHOAMI | Candidates grouped by device name; Expand reveals only that device's streams; compatible-streams count shown; identical streams deduped into one row with Virtual Output aliases |
| ☐P ☐F | 5.2 | Follow a heard stream; read the link table back | Entry written and read back exactly (endpoint-command + endpoint-index + source + command + channel); count-verified readback, not just a success toast |
| ☐P ☐F | 5.3 | Follow Inverted on a second output from the same stream | Inverted output moves opposite the normal one from the same broadcast — receiver-side gating, sender unchanged |
| ☐P ☐F | 5.4 | REMOVE a binding | That output stops responding; the sender keeps announcing; other outputs bound to the same stream are unaffected |
| ☐P ☐F | 5.5 | Try to bind a device to its own stream | Same-device streams are hidden from Add Link (self-control is app-side); output-state streams remain bindable and are labeled "Output state" |
| ☐P ☐F | 5.6 | Bind a declared-but-not-heard stream (bottom section of candidate list) | Bindable before first heard; after 25 s silence it shows in the declared section with Heard timeout honored; view returns to top after paint |
| ☐P ☐F | 5.7 | Channel edges: bind channel 1 and a high channel (≤254) where the app allows entry | Channel 1–254 accepted; 0 / 255 rejected or unenterable; tile endpoint identity is AA/index, not stream position |
| ☐P ☐F | 5.8 | Invalid entry attempt (incompatible ability / FB01 to a validator that should refuse) | Rejected **and logged** — no silent swallow; serial shows the rejected SET_LINK reason |
| ☐P ☐F | 5.9 | Fill toward the 32-entry table limit on one device (or as far as bench allows) | Entries accumulate without corrupting earlier ones; readback count matches writes; overflow, if reached, refuses cleanly rather than wrapping |
| ☐P ☐F | 5.10 | Power-cycle the bound device (§15 repeats this in matrix form) | Link table survives; output responds after reboot with no re-binding |
| ☐P ☐F | 5.11 | Any-Source binding where offered | Tile/output follows the stream from any source and names itself "Any Source" on glass |
| ☐P ☐F | 5.12 | Same output, multiple abilities (organic clause) | An output may declare/respond under multiple abilities; configurator does not guardrail implausible-but-legal misconfigurations — fan-out mistakes are self-evident, not blocked |

## 7. Touch tiles and display — modes, glass, blank, rotate, service, boot (tested before Range IO)

*Canonical rig for §7–§10: Tile 1.1 and Tile 1.3 bound as an analog pair to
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

**Primary PWM test source is configurator Virtual Controls (§2A), not tile presses.** First drive FET/PWM duty 0/25/50/90/95/100 from a Virtual Output/Button, verify scope duty + FET reply percent + tile feedback, then score tile stepping as the second source. **Tile pair recipe (score setup itself):** Changes ON → Tile 1.1 Mode =
Analog +, Tile 1.3 Mode = Analog −, each Step % set and **Set** pressed →
on the Range output, Add Link → Expand Touch → Follow **Virtual Analog 1**
*and* **Virtual Analog 3** (one entry per stepping tile) → click each tile
under Outputs → Add Link → Expand Range → Follow its reply row (FET Low
Output 1, "Output state" badge). Bind the heard **Virtual Analog** row
(A1/channel), **not** the declared "Analog Input" row (0x71 — a stream tiles
never send; it binds fine and never moves).

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 8.1 | Build the pair exactly per recipe; read back all four entries | Output holds two entries (VA1, VA3); each tile holds its feedback entry to the FET reply; readback counts match |
| ☐P ☐F | 8.2 | From 0%: Analog + repeatedly (Step 10) to 100 | FET steps 10→20→…→100 on scope/LED and glass; every press lands; no missed single packet (§0) |
| ☐P ☐F | 8.3 | **Boolean-FET trap:** settle at 50%, press Analog + once | Goes to **60%**, not 100%. (Regression: FET reply treated as boolean made Analog + jump straight back to 100 after stepping down) |
| ☐P ☐F | 8.4 | From 100%: Analog − repeatedly to 0 | Steps down cleanly through 90/80/…; clamps at 0, never wraps or goes negative |
| ☐P ☐F | 8.5 | **Stale sibling vote trap:** settle at 90%, press Analog + once; then wait through two 10 s refreshes without touching | Reaches **100% and stays**. (Regression: sibling tile's previous-actual 90% rode in the all-tiles press packet after the new 100%, counted as a changed vote, overwrote it, and unchanged rebroadcasts never restored 100 — Analog + stopped at 90) |
| ☐P ☐F | 8.6 | Press-packet contents: capture TAP for one Analog + press | Press packet carries **only the pressed tile**; the 10 s refresh announces every known tile, by then all synced to the same actual |
| ☐P ☐F | 8.7 | Rapid presses: 5× Analog + quickly from 0 | Accumulates from the commanded value to 50%; stale feedback reporting the pre-command value does not revert the commanded value mid-burst |
| ☐P ☐F | 8.8 | Change Step % (e.g. 10 → 25) via defined setting, Set, step again | New step applies immediately; 25% increments; overshoot clamps at 100 |
| ☐P ☐F | 8.9 | Break the recipe on purpose: remove VA3 from the output, press Analog − | Output does not move (receiver gating — the tile still announces); glass feedback still shows truth. Restore VA3 and confirm recovery. This is the operator-error shape, self-evident, no protection machinery |
| ☐P ☐F | 8.10 | Remove one tile's feedback binding; step with the other tile | The feedback-less tile's belief can clamp against reality (documented behavior); restoring feedback re-syncs it. Note: paired-tiles-share-one-channel and destination-specific PWM% are **(known-open)** — not scored |
| ☐P ☐F | 8.11 | X-way: change FET from configurator Virtual Output, then Analog + | Tile stepping starts from the actual value the reply reported, not from its last commanded value |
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
| ☐P ☐F | 14.12 | HELP: open HELP on Main, Virtual Buttons, tile, Defined Settings, Outputs, Add Link, Add Command, device, Settings, Traffic views | Topic follows the active view/section; quick summary plus expandable deeper explanation; tile input/output and analog-pair recipe present and accurate against §8 |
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
| ☐P ☐F | 17.2 | Signed net-allow, happy path | Keyed members accept the signed allow; join completes (§3.2 lamps still scored) |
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
| ☐P ☐F | 18.1 | **Stale sibling vote** (Dec 31): analog pair at 90%, Analog + once, wait 20 s | 100% reached and held; press packet carried only the pressed tile; stale sibling resynced before refresh (§8.5/8.6) |
| ☐P ☐F | 18.2 | **Boolean FET reply** (Dec 30): pair at 50%, Analog + once | 60%, not 100%; FET_LOW/FET_HI/LED replies carry percent duty (§6.6/8.3) |
| ☐P ☐F | 18.3 | **Boot 0** (Dec 31): FET at 60%, power-cycle Touch, hands off 30 s | FET stays 60%; unknown sendValue never announced (§8.12) |
| ☐P ☐F | 18.4 | **Changes OFF blink** (Dec 31): Set clicked with Changes OFF | All Changes buttons blink, text stays OFF, nothing sent on TAP (§14.9) |
| ☐P ☐F | 18.5 | **Flicker** (Dec 31): long scrolling Name/Line 2, paging, alert scroll, value updates | No tile/page flicker, no black-flash repaint; only changed regions redraw (§7.7/7.8) |
| ☐P ☐F | 18.6 | **24-char** (Dec 31): Name, Line 2, Unit, WHOAMI at exactly 24; attempt 25 | 24 stored/shown/read-back whole everywhere incl. configurator box and FA03/FB05 reply; 25 capped with message (§9.4/9.5/12.11) |
| ☐P ☐F | 18.7 | FB01 no-refresh-on-bind (§12.5) and Mode-as-percent (§12.6) and catalog-session (§12.7) traps | Each recognized as documented behavior, not filed as a new bug; workarounds (Set to broadcast, score with Step, open device view first) verified |
| ☐P ☐F | 18.8 | Declared "Analog Input" (0x71) bind trap | Recognized: binds fine, never moves; correct bind is heard Virtual Analog A1/channel (§8 recipe) |
| ☐P ☐F | 18.9 | Exe-bundles-HTML trap | Configurator change not scored until exe rebuilt and footer PAGE_BUILD verified (§1.3); "pulled but nothing changed" is a delivery failure, not a code pass |
| ☐P ☐F | 18.10 | Census-as-pass trap | No ritual in this run was passed on census/address alone; lamps, presses, readbacks, and link exercise witnessed (§0) |
| ☐P ☐F | 18.11 | Known warts re-checked, not re-litigated | Yellow lamp may look green on WS2812s; COM9-style mostly-green linger during replace and Amber-not-on-configurator, if seen, are logged with unit/build — filed warts, scored only if behavior changed |
| ☐P ☐F | 18.12 | Missed single packet, anywhere in the run | Every miss logged with time/unit/traffic; zero unexplained misses is the pass bar (§0) |

## 19. Soak and negative tests

| P/F | ID | Step | Expected |
|---|---|---|---|
| ☐P ☐F | 19.1 | 30-min soak: full bench, analog pair exercised every few minutes, Virtual Output at modest rate | No hangs, no address churn, no lamp anomalies, no unexplained missed packets; tile values truthful throughout |
| ☐P ☐F | 19.2 | Simultaneous presses: two tiles / tile + Virtual Button at once | Both commands land; final state is one of the commanded values, never a corrupted blend; replies restore truth on glass |
| ☐P ☐F | 19.3 | Power flicker a Range (off <2 s, on) | Recovers to member state; no duplicate-address eviction triggered by its own return; links intact |
| ☐P ☐F | 19.4 | Close configurator, kill bridge host mid-soak | WHAT network continues autonomously (§14.14); nothing on glass or outputs changes because the window closed |
| ☐P ☐F | 19.5 | Phone + desktop configurator simultaneously | Shared state agrees (virtual buttons, alert levels); Changes gate is per-page-load as documented; no split-brain button colors |

## 20. Sign-off, defects, created questions

**Section tally:**

| Section | P | F | Notes |
|---|---|---|---|
| 1 Setup/versions/census | | | |
| 2 Baseline traffic | | | |
| 3 Join | | | |
| 4 Abandon/replace/clear-lost | | | |
| 5 Link table | | | |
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
