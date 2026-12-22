#pragma once

#include <Arduino.h>

// =========================================================================================
// SHELFSENSE (30-PIN ESP32) - SHELF, RACK, LED ZONE & LIMIT SWITCH MAPPINGS
// =========================================================================================
// Physical Orientation:
//   - Shelf 1 = Left Side  | Shelf 2 = Right Side
//   - Rack 1  = Bottom     | Rack 2  = Top (above Rack 1)
//
// Cloud-Synced Config Architecture (mirrors 'student_names' & 'book_names'):
//   - Root Firestore collection : 'switches_connection' (Doc IDs: "SW1" .. "SW12")
//   - Local NVS ROM namespace   : "switches" (offline-first cache, protected by nvsMutex)
//   - Boot/Offline fallback     : DEFAULT_LIMIT_SWITCHES[] below is loaded if NVS is empty
//                                 and seeded to Firestore if 'switches_connection' is empty.
//
// 30-Pin ESP32 24-Switch Setup — Series / AND Logic (2 switches in series per book = 12 book slots):
//   - Terminals used   : C (COM) and NO (Normally Open) ONLY — DO NOT use NC!
//   - Wiring per slot  : GND -> SW_A(C) -> SW_A(NO) -> SW_B(C) -> SW_B(NO) -> slot GPIO
//                        BOTH switches pressed          -> LOW  (Book PLACED / PRESENT).
//                        0 or 1 switch pressed (open)   -> HIGH (EMPTY / NOT FULLY PLACED).
//                        (Note: series cannot distinguish 0 vs 1 pressed on a single digital pin.)
//   - Internal Pull-Up : GPIOs 13, 12, 14, 15, 16, 17, 32, 33 use pinMode(pin, INPUT_PULLUP).
//   - External Pull-Up : Input-only GPIOs 34, 35, 36, 39 have NO internal pull-up resistors
//                        and use pinMode(pin, INPUT). Each REQUIRES an external 10kΩ pull-up
//                        resistor from the GPIO pin to 3.3V!
//   - Boot Strapping   : GPIO 12 (MTDI) must NOT be pulled HIGH at boot — use internal
//                        INPUT_PULLUP only (NO external pull-up resistor on GPIO 12!).
//
// Slot Layout (12 book slots across 4 shelf/rack zones, 3 books per zone):
//   - Shelf 1 (Left),  Rack 1 (Bottom): SW1, SW2, SW3       (GPIOs 13, 12, 14)
//   - Shelf 1 (Left),  Rack 2 (Top)   : SW4, SW5, SW6       (GPIOs 15, 16, 17)
//   - Shelf 2 (Right), Rack 1 (Bottom): SW7, SW8, SW9       (GPIOs 32, 33, 34*)
//   - Shelf 2 (Right), Rack 2 (Top)   : SW10, SW11, SW12    (GPIOs 35*, 36*, 39*)
//     (* = input-only GPIO; external 10kΩ pull-up resistor to 3.3V required)
// =========================================================================================

// -----------------------------------------------------------------------------------------
// 1. LIMIT SWITCH GPIO PINS & ELECTRICAL CONFIG (12 Book Slots / 24 Series Switches)
// -----------------------------------------------------------------------------------------
// Internal INPUT_PULLUP GPIOs (8 slots)
#define LIMIT_SW_1_PIN        13      // SW1  -> S1 (Left),  R1 (Bottom), Slot 1 (INPUT_PULLUP)
#define LIMIT_SW_2_PIN        12      // SW2  -> S1 (Left),  R1 (Bottom), Slot 2 (INPUT_PULLUP; MTDI - NO ext pull-up!)
#define LIMIT_SW_3_PIN        14      // SW3  -> S1 (Left),  R1 (Bottom), Slot 3 (INPUT_PULLUP)
#define LIMIT_SW_4_PIN        15      // SW4  -> S1 (Left),  R2 (Top),    Slot 1 (INPUT_PULLUP; MTDO boot log pin)
#define LIMIT_SW_5_PIN        16      // SW5  -> S1 (Left),  R2 (Top),    Slot 2 (INPUT_PULLUP; RX2)
#define LIMIT_SW_6_PIN        17      // SW6  -> S1 (Left),  R2 (Top),    Slot 3 (INPUT_PULLUP; TX2)
#define LIMIT_SW_7_PIN        32      // SW7  -> S2 (Right), R1 (Bottom), Slot 1 (INPUT_PULLUP)
#define LIMIT_SW_8_PIN        33      // SW8  -> S2 (Right), R1 (Bottom), Slot 2 (INPUT_PULLUP)

// Input-only GPIOs (4 slots) — NO internal pull-up; use INPUT + external 10kΩ pull-up to 3.3V!
#define LIMIT_SW_9_PIN        34      // SW9  -> S2 (Right), R1 (Bottom), Slot 3 (INPUT + ext 10kΩ to 3.3V)
#define LIMIT_SW_10_PIN       35      // SW10 -> S2 (Right), R2 (Top),    Slot 1 (INPUT + ext 10kΩ to 3.3V)
#define LIMIT_SW_11_PIN       36      // SW11 -> S2 (Right), R2 (Top),    Slot 2 (INPUT + ext 10kΩ to 3.3V; VP)
#define LIMIT_SW_12_PIN       39      // SW12 -> S2 (Right), R2 (Top),    Slot 3 (INPUT + ext 10kΩ to 3.3V; VN)

#define LIMIT_SW_ACTIVE_STATE LOW     // Active-LOW (series): LOW = BOTH switches pressed (placed), HIGH = 0 or 1 pressed
#define LIMIT_SW_DEBOUNCE_MS  50      // 50ms mechanical contact debounce window
#define MAX_LIMIT_SWITCHES    16      // Maximum runtime switch slots synced from Firestore 'switches_connection'

// -----------------------------------------------------------------------------------------
// 2. WS2812B 60-LED STRIP ZONE MAPPING (15 LEDs per Shelf/Rack Zone)
// -----------------------------------------------------------------------------------------
struct ShelfZone {
  uint8_t shelf;        // Shelf number (1 = Left, 2 = Right)
  uint8_t rack;         // Rack number  (1 = Bottom, 2 = Top)
  uint16_t startLed;    // Inclusive start LED index (0..59)
  uint16_t endLed;      // Inclusive end LED index (0..59)
};

const ShelfZone shelfZones[] = {
  { 1, 1,  0, 14 }, // Zone 0: Shelf 1 (Left),  Rack 1 (Bottom) (LEDs  0-14)
  { 1, 2, 15, 29 }, // Zone 1: Shelf 1 (Left),  Rack 2 (Top)    (LEDs 15-29)
  { 2, 1, 30, 44 }, // Zone 2: Shelf 2 (Right), Rack 1 (Bottom) (LEDs 30-44)
  { 2, 2, 45, 59 }  // Zone 3: Shelf 2 (Right), Rack 2 (Top)    (LEDs 45-59)
};
const size_t NUM_SHELF_ZONES = sizeof(shelfZones) / sizeof(shelfZones[0]);

// Per-rack 15-LED cut-strip layout (centered: [margin 1] [Slot1: 3] [gap 2] [Slot2: 3] [gap 2] [Slot3: 3] [margin 1])
// Non-target LEDs on the active 15-LED rack display a smooth breathing faint-white distance gradient.
#define BOOK_SLOT_LED_COUNT   3   // 3 dedicated LEDs per book slot
#define BOOK_SLOT_START_1     1   // Slot 1: zoneStart + 1..3
#define BOOK_SLOT_START_2     6   // Slot 2: zoneStart + 6..8
#define BOOK_SLOT_START_3     11  // Slot 3: zoneStart + 11..13
#define GRADIENT_WHITE_MAX    18  // Faint white max raw 8-bit level adjacent to target book (0..255 driver scale)
#define GRADIENT_WHITE_MIN    3   // Faint white min raw 8-bit level at far end of rack
#define GRADIENT_CYCLE_MS     2400UL // Breathing gradient period (ms)

// -----------------------------------------------------------------------------------------
// 3. LIMIT SWITCH SLOT TABLE (Runtime table synced from Firestore 'switches_connection')
// -----------------------------------------------------------------------------------------
struct LimitSwitchSlot {
  char docId[16];               // Firestore Document ID (e.g. "SW1" .. "SW12")
  uint8_t id;                   // Book slot / switch group number (1..N)
  uint8_t pin;                  // 30-pin ESP32 GPIO
  bool hasInternalPullup;       // true = INPUT_PULLUP (13,12,14,15,16,17,32,33); false = INPUT + ext 10kΩ (34,35,36,39)
  uint8_t shelf;                // 1 = Left, 2 = Right
  uint8_t rack;                 // 1 = Bottom, 2 = Top
  uint8_t slot;                 // Slot index within that shelf+rack (1..3)
  char pinnedBookUID[32];       // Optional pinned Book UID from Firestore 'switches_connection'
  bool active;                  // true = enabled, false = disabled in Firestore
  char mappedBookUID[32];       // Runtime bound Book UID (empty if unassigned)
  char mappedBookTitle[128];    // Runtime bound Book title
  bool hasMappedBook;           // True when pointed to a book
  bool rawState;                // Last raw active reading
  bool present;                 // Debounced book presence (true = pressed/LOW, false = open/HIGH)
  unsigned long lastChangeMs;   // Last raw state transition timestamp
};

// Default seed configuration used when NVS "switches" or Firestore 'switches_connection' is empty
const LimitSwitchSlot DEFAULT_LIMIT_SWITCHES[] = {
  // Shelf 1 (Left), Rack 1 (Bottom) — 3 book slots (6 series switches)
  { "SW1",   1, LIMIT_SW_1_PIN,  true,  1, 1, 1, "", true, "", "", false, false, false, 0 }, // GPIO 13 (INPUT_PULLUP)
  { "SW2",   2, LIMIT_SW_2_PIN,  true,  1, 1, 2, "", true, "", "", false, false, false, 0 }, // GPIO 12 (INPUT_PULLUP; no ext pull-up!)
  { "SW3",   3, LIMIT_SW_3_PIN,  true,  1, 1, 3, "", true, "", "", false, false, false, 0 }, // GPIO 14 (INPUT_PULLUP)
  // Shelf 1 (Left), Rack 2 (Top) — 3 book slots (6 series switches)
  { "SW4",   4, LIMIT_SW_4_PIN,  true,  1, 2, 1, "", true, "", "", false, false, false, 0 }, // GPIO 15 (INPUT_PULLUP)
  { "SW5",   5, LIMIT_SW_5_PIN,  true,  1, 2, 2, "", true, "", "", false, false, false, 0 }, // GPIO 16 (INPUT_PULLUP)
  { "SW6",   6, LIMIT_SW_6_PIN,  true,  1, 2, 3, "", true, "", "", false, false, false, 0 }, // GPIO 17 (INPUT_PULLUP)
  // Shelf 2 (Right), Rack 1 (Bottom) — 3 book slots (6 series switches)
  { "SW7",   7, LIMIT_SW_7_PIN,  true,  2, 1, 1, "", true, "", "", false, false, false, 0 }, // GPIO 32 (INPUT_PULLUP)
  { "SW8",   8, LIMIT_SW_8_PIN,  true,  2, 1, 2, "", true, "", "", false, false, false, 0 }, // GPIO 33 (INPUT_PULLUP)
  { "SW9",   9, LIMIT_SW_9_PIN,  false, 2, 1, 3, "", true, "", "", false, false, false, 0 }, // GPIO 34 (INPUT + ext 10kΩ to 3.3V)
  // Shelf 2 (Right), Rack 2 (Top) — 3 book slots (6 series switches)
  { "SW10", 10, LIMIT_SW_10_PIN, false, 2, 2, 1, "", true, "", "", false, false, false, 0 }, // GPIO 35 (INPUT + ext 10kΩ to 3.3V)
  { "SW11", 11, LIMIT_SW_11_PIN, false, 2, 2, 2, "", true, "", "", false, false, false, 0 }, // GPIO 36 (INPUT + ext 10kΩ to 3.3V)
  { "SW12", 12, LIMIT_SW_12_PIN, false, 2, 2, 3, "", true, "", "", false, false, false, 0 }  // GPIO 39 (INPUT + ext 10kΩ to 3.3V)
};
const size_t NUM_DEFAULT_LIMIT_SWITCHES = sizeof(DEFAULT_LIMIT_SWITCHES) / sizeof(DEFAULT_LIMIT_SWITCHES[0]);

// Live runtime switch table (populated from NVS "switches" / Firestore 'switches_connection')
LimitSwitchSlot limitSwitches[MAX_LIMIT_SWITCHES];
volatile size_t activeLimitSwitchCount = 0;

// -----------------------------------------------------------------------------------------
// 4. EXPLICIT BOOK UID <-> LIMIT SWITCH PINNING (Optional Static Fallback Table)
// -----------------------------------------------------------------------------------------
// Firestore 'switches_connection' field 'bookUID' takes priority over this static table.
// Enter uppercase RFID Book UIDs here (e.g. "53EE90CD530001") as fallback static pinning,
// or leave "" to auto-map books from Firestore 'book_names' by 'slot'/'switch' or (shelf, rack).
struct BookSwitchPin {
  uint8_t switchId;     // Target Switch ID (1..12)
  const char* bookUID;  // Uppercase RFID UID without spaces, or "" for auto-assign
};

const BookSwitchPin BOOK_SWITCH_MAP[] = {
  {  1, "" }, // SW1  (GPIO 13 -> Shelf 1, Rack 1, Slot 1)
  {  2, "" }, // SW2  (GPIO 12 -> Shelf 1, Rack 1, Slot 2)
  {  3, "" }, // SW3  (GPIO 14 -> Shelf 1, Rack 1, Slot 3)
  {  4, "" }, // SW4  (GPIO 15 -> Shelf 1, Rack 2, Slot 1)
  {  5, "" }, // SW5  (GPIO 16 -> Shelf 1, Rack 2, Slot 2)
  {  6, "" }, // SW6  (GPIO 17 -> Shelf 1, Rack 2, Slot 3)
  {  7, "" }, // SW7  (GPIO 32 -> Shelf 2, Rack 1, Slot 1)
  {  8, "" }, // SW8  (GPIO 33 -> Shelf 2, Rack 1, Slot 2)
  {  9, "" }, // SW9  (GPIO 34 -> Shelf 2, Rack 1, Slot 3) [ext 10kΩ pull-up]
  { 10, "" }, // SW10 (GPIO 35 -> Shelf 2, Rack 2, Slot 1) [ext 10kΩ pull-up]
  { 11, "" }, // SW11 (GPIO 36 -> Shelf 2, Rack 2, Slot 2) [ext 10kΩ pull-up]
  { 12, "" }  // SW12 (GPIO 39 -> Shelf 2, Rack 2, Slot 3) [ext 10kΩ pull-up]
};
const size_t NUM_BOOK_SWITCH_PINS = sizeof(BOOK_SWITCH_MAP) / sizeof(BOOK_SWITCH_MAP[0]);
