# WHAT_C6 — RemoteControl on an ESP32-C6

The WHAT library's RemoteControl app (FullLink, link table, identity)
running on an ESP32-C6 Super Mini through the library's native-radio
driver (`library/WHAT/src/radio/WHAT_Radio_ESP32C6.cpp`). Same base,
same on-air frames as the Nano + MRF24J40 nodes — the radio is the C6's
own IEEE 802.15.4, driven raw through ESP-IDF's `esp_ieee802154`
driver behind the WHAT_Radio.h seam. First integration step (Dec 10,
2026): prove a C6 node can found/join a WHAT network and trade
messages with MRF nodes.

## Build

- Arduino IDE with the **esp32 package 3.3.x** (Espressif).
- The **WHAT library** must be in the Arduino libraries folder — copy
  `WHAT-auto-addressing/library/WHAT` from this repo into
  `Documents/Arduino/libraries/`.
- Board: **ESP32C6 Dev Module** (or "MakerGO ESP32 C6 SuperMini" if
  your board list has it).
- **USB CDC On Boot: Enabled** — without it, Serial goes to the UART0
  pins and the USB Serial Monitor stays empty.
- Serial Monitor: **115200** baud.

## Hardware (Super Mini, common layout — go by your board's silkscreen)

No wiring needed for first light:

- **Network button** = the board's BOOT button (GPIO9). Press it only
  after boot — holding BOOT while powering up enters download mode
  instead of running the sketch.
- **Network light** = the onboard WS2812 RGB LED (GPIO8), same colors
  as the Nano nodes (blue joining, green network, amber/silver alerts).
- **Inputs** are simulated as shipped (`SIMULATED_INPUTS`), stepping
  0–100% like the Nano example. Real inputs: GPIO0/1/2 (ADC1, max
  3.3 V — not 5 V tolerant), tmptr LM61 on GPIO3.
- **FET outputs** are bare GPIO18/19/20 at 400 Hz LEDC PWM. LEDs +
  resistors for the bench; the AHCT245 + TO-220 FET stage lives on
  the KiCad board design (`Hardware/WHAT_C6_Remote`).

## Bench order

1. Compile and flash one Super Mini; watch the boot squawk on Serial
   (`whoami: WHAT C6 Remote`, abilities, searching lamp blue).
2. With a Nano WHAT network up, press a member's network button and
   join the C6 like any preemie. Green lamp + census naming it
   "WHAT C6 Remote" is the pass.
3. Watch its simulated-input broadcasts land on the bridge page / a
   Nano node's outputs, and drive its outputs from a Nano node.
4. Power-cycle it: identity must restore from emulated EEPROM and
   rejoin as a member, squawking once on the air.

Bench-proven Dec 10, 2026: a Super Mini joined the Nano/MRF network
(address 0003, parent 0000), restored identity across a power cycle,
and answered census. Two bench-found fixes ride in 26121002:
`Serial.setTxTimeoutMs(0)` (native-USB prints otherwise stall the loop
when no monitor is reading — the node went census-deaf untethered) and
the runtime identity-panel handover (`WHAT_SetIdentityPanel`, because
sketch defines cannot reach the library .cpp).

Open items: a preemie-reset gesture for C6 nodes (BOOT-at-power is
download mode), ceramic-antenna range vs the MRF modules, and the
WROOM-1 KiCad board as the real 7-in/7-out hardware.
