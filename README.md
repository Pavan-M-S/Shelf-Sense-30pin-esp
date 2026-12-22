# ShelfSense — 30-Pin ESP32 Edition

Adaptation of the **ShelfSense** RFID-powered smart library guidance kiosk for a **standard 30-pin ESP32 DevKit** (`esp32dev` / DOIT DevKit V1). All core functionality from the original `ShelfSense` project is preserved intact: MFRC522 RFID authentication, 16x2 I2C LCD guidance, WS2812B 60-LED shelf-zone lighting, debounced book-presence limit switches, USB Serial CLI diagnostics, WPA2 Captive Portal (`ShelfSense-Setup`), Local LAN Web Dashboard (`:8080`), offline-first NVS caching, and background Google Cloud Firestore sync on Core 0.

---

## What Changed from 38-Pin `ShelfSense`

| Item | Original `ShelfSense` (38-pin) | `Shelf Sense 30pin esp` (30-pin) |
| --- | --- | --- |
| Target board | `esp32dev` | `esp32dev` *(compatible with `esp32doit-devkit-v1`)* |
| WS2812B 60-LED Strip `DIN` | `GPIO 13` | **`GPIO 2` (`D2`)** *(frees `GPIO 13` for Switch 1)* |
| Limit switches | 4 slots (`32, 33, 14, 16`), 2 in series per slot (8 switches) | **12 book slots / 24 lever switches** (`2` wired in **series / AND** per slot) |
| Limit switch GPIOs | `{32, 33, 14, 16}` | **`{13, 12, 14, 15, 16, 17, 32, 33, 34, 35, 36, 39}`** |
| Pull-up modes | All 4 `INPUT_PULLUP` | **8x `INPUT_PULLUP`** (`13, 12, 14, 15, 16, 17, 32, 33`) + **4x `INPUT`** (`34, 35, 36, 39`, external `10kΩ` pull-up to `3.3V` required) |
| MFRC522 RFID (SPI) | `RST=4, SS=5, SCK=18, MISO=19, MOSI=23` | Unchanged |
| 16x2 I2C LCD | `SDA=21, SCL=22` | Unchanged |
| Buzzer / Red LED / Green LED | `27 / 26 / 25` | Unchanged |
| `switches_connection` | Hardcoded only in `shelf_mapping.h` | **Cloud-synced root Firestore collection** (`SW1..SW12`) + NVS `"switches"` cache + auto-seed |
| Auto-sync schedule | Every 20s: Students + Books | **Alternate 20s cycles** (`1st: S+B+SW`, `2nd: S+B only`, `3rd: S+B+SW`, ...) |
| Dashboard `/api/status` | 4 switch objects, `4096 B` JSON reserve | Runtime switch objects (`docId`, `pullup`, `active`) + `switchesCount`, `8192 B` reserve |
| `refreshBookSwitchMappings()` | Stack buffers (`char[N][...]`) | Heap-allocated `std::vector<MappedSlot>` (safer on Core 0/1 stacks) |

> **Why `GPIO 2` for `LED_STRIP_PIN`?** A standard 30-pin ESP32 exposes 25 GPIOs total. After reserving Serial (`GPIO 1, 3`), SPI RFID (`4, 5, 18, 19, 23`), I2C LCD (`21, 22`), Buzzer/LEDs (`25, 26, 27`), and all 12 limit switch pins (`12, 13, 14, 15, 16, 17, 32, 33, 34, 35, 36, 39`), **`GPIO 2` (`D2`)** is the only remaining broken-out output-capable GPIO. No unsafe flash pins (`GPIO 6–11`) or `GPIO 0` (`BOOT`) are used.

---

## Complete 30-Pin ESP32 Pinout

### 1. Core Peripherals

| Peripheral | Pin / Signal | ESP32 GPIO | Notes |
| --- | --- | --- | --- |
| **RC522 RFID (VSPI)** | `VCC` | `3.3V` | **3.3V ONLY** — 5V will damage the RC522 |
| | `GND` | `GND` | Common ground |
| | `RST` | `GPIO 4` | `RST_PIN` |
| | `SDA / SS` | `GPIO 5` | `SS_PIN` |
| | `SCK` | `GPIO 18` | Hardware VSPI SCK |
| | `MISO` | `GPIO 19` | Hardware VSPI MISO |
| | `MOSI` | `GPIO 23` | Hardware VSPI MOSI |
| | `IRQ` | Not connected | Unused |
| **16x2 I2C LCD** | `VCC` | `5V / VIN` | Required for backlight & contrast |
| | `GND` | `GND` | Common ground |
| | `SDA` | `GPIO 21` | Hardware I2C SDA |
| | `SCL` | `GPIO 22` | Hardware I2C SCL (`0x27` / `0x3F`) |
| **Active Buzzer** | `+` / `-` | `GPIO 27` / `GND` | `BUZZER_PIN` |
| **Red LED** | Anode (`+`) | `GPIO 26` | `RED_LED_PIN` (use `220Ω` series resistor to GND) |
| **Green LED** | Anode (`+`) | `GPIO 25` | `GREEN_LED_PIN` (use `220Ω` series resistor to GND) |
| **WS2812B Strip (60 LEDs)** | `DIN` | **`GPIO 2` (`D2`)** | `LED_STRIP_PIN` (moved from `GPIO 13`; add `330–470Ω` resistor on `DIN`) |
| | `5V` / `GND` | External `5V` / Common `GND` | Brightness capped at `60/255` |
| **USB Serial** | `TX0` / `RX0` | `GPIO 1` / `GPIO 3` | Reserved for `115200` baud Serial Monitor & flashing |

### 2. Book Presence Limit Switches (24 Lever Micro Switches → 12 Book Slots)

Two lever micro limit switches are wired **in series (AND logic) per book slot** across 4 shelf/rack zones (3 books per zone):

| Switch Group | ESP32 GPIO | `pinMode()` | Shelf / Rack / Slot | WS2812B Zone | Hardware Notes |
| --- | --- | --- | --- | --- | --- |
| Switch 1 | `GPIO 13` | `INPUT_PULLUP` | Shelf 1 (Left), Rack 1 (Bottom), Slot 1 | Zone 0 (`0–14`) | 2 in series (internal pull-up) |
| Switch 2 | `GPIO 12` | `INPUT_PULLUP` | Shelf 1 (Left), Rack 1 (Bottom), Slot 2 | Zone 0 (`0–14`) | **MTDI strapping pin: NO external pull-up!** |
| Switch 3 | `GPIO 14` | `INPUT_PULLUP` | Shelf 1 (Left), Rack 1 (Bottom), Slot 3 | Zone 0 (`0–14`) | 2 in series (internal pull-up) |
| Switch 4 | `GPIO 15` | `INPUT_PULLUP` | Shelf 1 (Left), Rack 2 (Top), Slot 1 | Zone 1 (`15–29`) | MTDO boot-log strapping pin |
| Switch 5 | `GPIO 16` | `INPUT_PULLUP` | Shelf 1 (Left), Rack 2 (Top), Slot 2 | Zone 1 (`15–29`) | RX2 (UART2 unused) |
| Switch 6 | `GPIO 17` | `INPUT_PULLUP` | Shelf 1 (Left), Rack 2 (Top), Slot 3 | Zone 1 (`15–29`) | TX2 (UART2 unused) |
| Switch 7 | `GPIO 32` | `INPUT_PULLUP` | Shelf 2 (Right), Rack 1 (Bottom), Slot 1 | Zone 2 (`30–44`) | 2 in series (internal pull-up) |
| Switch 8 | `GPIO 33` | `INPUT_PULLUP` | Shelf 2 (Right), Rack 1 (Bottom), Slot 2 | Zone 2 (`30–44`) | 2 in series (internal pull-up) |
| Switch 9 | `GPIO 34` | **`INPUT`** | Shelf 2 (Right), Rack 1 (Bottom), Slot 3 | Zone 2 (`30–44`) | **External `10kΩ` pull-up to `3.3V` required** |
| Switch 10 | `GPIO 35` | **`INPUT`** | Shelf 2 (Right), Rack 2 (Top), Slot 1 | Zone 3 (`45–59`) | **External `10kΩ` pull-up to `3.3V` required** |
| Switch 11 | `GPIO 36` (`VP`) | **`INPUT`** | Shelf 2 (Right), Rack 2 (Top), Slot 2 | Zone 3 (`45–59`) | **External `10kΩ` pull-up to `3.3V` required** |
| Switch 12 | `GPIO 39` (`VN`) | **`INPUT`** | Shelf 2 (Right), Rack 2 (Top), Slot 3 | Zone 3 (`45–59`) | **External `10kΩ` pull-up to `3.3V` required** |

---

## Limit Switch Series Wiring (`C` + `NO` Only — AND Logic)

> **CRITICAL:** Use only the **`C` (COM)** and **`NO` (Normally Open)** terminals on every lever micro limit switch. **Do NOT use `NC` (Normally Closed).**

```text
  Internal Pull-Up Slots (GPIOs 13, 12, 14, 15, 16, 17, 32, 33):
    GND ──[ Switch A: C ]──[ NO ]──[ Switch B: C ]──[ NO ]── ESP32 GPIO

  Input-Only Slots (GPIOs 34, 35, 36, 39) — external 10kΩ pull-up REQUIRED:
    3.3V ──[ 10kΩ ]──┬── ESP32 GPIO
                     └──[ Switch B: NO ]──[ C ]──[ Switch A: NO ]──[ C ]── GND
```

- **Active-LOW AND logic (`LIMIT_SW_ACTIVE_STATE = LOW`, `50 ms` debounce):**

| Switches Pressed | GPIO Level | Detected State |
| --- | --- | --- |
| **0 pressed** (book removed) | `HIGH` (`3.3V`) | `EMPTY / OPEN` |
| **1 pressed** (tilted / half-placed) | `HIGH` (`3.3V`) | `EMPTY / OPEN` *(does not falsely trigger present)* |
| **2 pressed** (both seated flat) | **`LOW` (`0V`)** | **`BOOK PRESENT`** |

> **Note:** Series wiring guarantees **both** switches must be pressed before counting a book as returned. Because `0` and `1` pressed both read `HIGH` on a single digital pin, it cannot separately display a `"Place Book Properly"` warning when only one lever is pressed.

### Important ESP32 Boot / Strapping Notes

- **`GPIO 12` (Switch 2 — MTDI):** Selects flash voltage at reset. Internal `INPUT_PULLUP` is safe because it is enabled in software *after* boot. **Do NOT add an external pull-up resistor to `GPIO 12`**, or the ESP32 will select 1.8V flash and fail to boot.
- **`GPIO 2` (WS2812B `DIN` — D2):** Shares the onboard blue LED and must not be strongly pulled `HIGH` during firmware download mode. A WS2812B `DIN` pin is high-impedance CMOS and normally works cleanly; if flashing ever fails, temporarily disconnect `D2`.
- **`GPIO 34, 35, 36, 39` (Switches 9–12):** Input-only pins with **no** internal pull-up or pull-down hardware. Leaving any of them without an external `10kΩ` resistor to `3.3V` will cause floating, erratic readings.
- **`GPIO 6–11` and `GPIO 0`:** Not used anywhere in this project.

---

## Configuration & Secrets

1. **`include/secrets.h`** (gitignored — never committed):
   - Copy `include/secrets.example.h` to `include/secrets.h` and fill in your Wi-Fi fallback and Firebase credentials (`WIFI_SSID`, `WIFI_PASSWORD`, `PORTAL_AP_NAME`, `PORTAL_AP_PASSWORD`, `FIREBASE_PROJECT_ID`, `FIREBASE_API_KEY`, `FIREBASE_USER_EMAIL`, `FIREBASE_USER_PASSWORD`).
2. **`include/shelf_mapping.h`**:
   - Configure explicit Book UID ↔ Switch Slot pinning (`1..12`) in `BOOK_SWITCH_MAP[]`, or leave `""` to auto-map books from Firestore `book_names` by optional `slot`/`switch` field or matching `(shelf, rack)`.
   - Adjust `shelfZones[]` LED index ranges if your strip layout differs.

---

## Build, Flash & Monitor

Using PlatformIO CLI:

```bash
cd "Shelf Sense 30pin esp"

# Compile firmware
pio run

# Upload to 30-pin ESP32
pio run -t upload

# Open Serial Monitor (115200 baud with exception decoder)
pio device monitor
```

> If your board requires explicitly specifying the DOIT DevKit V1 profile, you can switch `board = esp32dev` to `board = esp32doit-devkit-v1` in `platformio.ini` (keeping `board_build.partitions = huge_app.csv` and all `lib_deps` unchanged).

---

## Key Features Preserved

- **Dual-Core FreeRTOS Architecture:** Core 1 (Priority 3) drives RFID polling, LCD guidance, buzzer/LEDs, WS2812B strip, 12 debounced limit switches, LAN web dashboard, and Serial CLI. Core 0 (Priority 1, `12 KB` stack) runs background Firestore sync (`student_names`, `book_names`, `library_logs/records/{anonymous,successful,unsuccessful}`, `commands-log`) and 15s offline ROM log flushing.
- **Offline-First NVS Storage:** Caches students (`students`), books (`books`), switches (`switches`), up to 20 offline transaction logs (`off_logs`), and provisioned Wi-Fi (`wifi_cred`).
- **Cloud-Synced `switches_connection` Collection (Root Firestore Collection):**
  - Each switch uses a unique Document ID (`SW1`..`SW12`), seeded automatically from `DEFAULT_LIMIT_SWITCHES[]` in `include/shelf_mapping.h` if Firestore is empty.
  - **Document fields:** `id` (int), `pin` (int), `pullup` (`"INPUT_PULLUP"` or `"INPUT"`), `shelf` (int), `rack` (int), `slot` (int), `bookUID` (optional pinned Book UID string), `active` (bool), `wiring` (`"SERIES_AND_C_NO"`).
  - **GPIO Safety Validator (`isSafeEsp32SwitchPin`):** Rejects unsafe/conflicting pins (`0`, `1`, `3`, `6–11`, SPI/I2C/LED/buzzer/strip pins, unexposed pads) and enforces `INPUT` (external `10kΩ` pull-up required) on input-only GPIOs `34, 35, 36, 39` even if Firestore specifies `"INPUT_PULLUP"`.
  - **Auto-Sync Cadence (every 20s when idle):**
    - **Boot sync:** `student_names` + `book_names` + `switches_connection` (all 3).
    - **Cycle 1 (odd: 1st, 3rd, 5th…):** Students + Books + Switches (all 3).
    - **Cycle 2 (even: 2nd, 4th, 6th…):** Students + Books only.
  - **Audit Trail (`commands-log`):** `stateBefore` / `stateAfter` automatically include cached switch connections.
- **Captive Portal (`ShelfSense-Setup`):** WPA2-protected AP at `http://192.168.4.1` launched after a 30s disconnect grace period or via `portal` / `clrwifi`.
- **Local LAN Web Dashboard:** Available at `http://<ESP32-IP>:8080` and `http://shelfsense.local:8080` whenever connected to Wi-Fi (even without internet access), showing LCD mirror, RFID state, LED zone, runtime limit switches, `Students / Books / Switches` counts, RAM/queue counters, and filterable logs.

### Serial Monitor Commands (`115200` baud)

| Category | Commands |
| --- | --- |
| Help | `com` |
| Hardware & Cloud Tests | `testall`, `testled`, `testgreen`, `testred`, `teststrip`, `testbuzzer`, `testlcd`, `testserial`, `testrfid`, `testswitches`, `testinternet` |
| System & Queues | `all`, `pending`, `pendinglogs`, `flushpending`, `logsync` |
| Combined ROM / Sync (All 3) | `rom`, `upt`, `clr`, `clrupt` |
| Students Only | `roms`, `upts`, `clrs`, `clrupts` |
| Books Only | `romb`, `uptb`, `clrb`, `clruptb` |
| Switches Only (`switches_connection`) | `romsw`, `uptsw`, `clrsw`, `clruptsw` *(aliases: `*switch`, `*switches`)* |
| Wi-Fi & Portal | `wifi`, `portal`, `clrwifi` |

---

## Project Structure

```text
Shelf Sense 30pin esp/
├── .gitignore                 # Ignores .pio, .vscode browse files, and include/secrets.h
├── platformio.ini             # esp32dev config, huge_app.csv partition, lib_deps, 115200 monitor
├── README.md                  # 30-pin ESP32 wiring, pinout & usage guide
├── include/
│   ├── secrets.example.h      # Template for Wi-Fi & Firebase credentials
│   ├── secrets.h              # Local credentials (gitignored)
│   └── shelf_mapping.h        # 12-slot (24 series switches) GPIO map & WS2812B zone config
├── src/
│   └── main.cpp               # Main firmware adapted for 30-pin ESP32 (6,184 lines; shared NVS/Firestore/ROM helpers, mutex-safe switch snapshots, compact PROGMEM web assets)
├── lib/
└── test/
```

---

## Troubleshooting

- **Switch 9–12 (`GPIO 34, 35, 36, 39`) always flicker or read randomly:** Verify each has an external `10kΩ` resistor connected between the GPIO pin and `3.3V`, and switches are wired to `C` and `NO` (not `NC`).
- **ESP32 fails to boot (`flash read err, 1000`):** Make sure no external pull-up resistor is connected to `GPIO 12` (Switch 2).
- **Firmware upload fails to connect:** Disconnect `D2` (`GPIO 2`, WS2812B `DIN`) temporarily if the strip wiring loads the strapping pin during flashing.
- **RC522 returns `0x00` or `0xFF`:** Confirm `3.3V` power (not `5V`), common `GND`, and SPI pins `SCK=18, MISO=19, MOSI=23, SS=5, RST=4`.
- **Switch reads inverted (book placed shows `EMPTY` / `HIGH`):** You wired to `NC` instead of `NO`. Move the wire from `NC` to `NO`.
- **Switch stays `EMPTY` (`HIGH`) when only one lever is pressed:** Expected with **series (AND)** wiring — both Switch A and Switch B must be pressed simultaneously to pull the GPIO `LOW`.
