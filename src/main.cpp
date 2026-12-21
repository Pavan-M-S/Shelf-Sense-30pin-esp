/*
 * =========================================================================================
 *                   SHELFSENSE - 30-PIN ESP32 PIN CONNECTION GUIDE
 * =========================================================================================
 * Target Board: Standard 30-pin ESP32 DevKit (esp32dev / DOIT DevKit V1)
 * Safety Note : Uses ONLY broken-out, safe GPIOs on a 30-pin ESP32.
 *               NO internal flash pins (GPIO 6-11) and NO GPIO 0 (BOOT) are used.
 *               TX0 (GPIO 1) & RX0 (GPIO 3) remain reserved for USB Serial (115200 baud).
 * 
 * 1. RC522 RFID READER (SPI Interface - VSPI)
 * -----------------------------------------------------------------------------------------
 *   RC522 Pin  | ESP32 Pin      | Configurable in Code? | Notes
 *  ------------+----------------+-----------------------+----------------------------------
 *   VCC (3.3V) | 3.3V           | No (Fixed Power)      | CRITICAL: 3.3V ONLY! 5V will burn RC522!
 *   RST        | GPIO 4         | YES (RST_PIN)         | Configurable in code
 *   GND        | GND            | No (Fixed Ground)     | Common Ground
 *   IRQ        | Not Connected  | -                     | Not needed for this project
 *   MISO       | GPIO 19        | NO (Hardware SPI)     | Default VSPI MISO
 *   MOSI       | GPIO 23        | NO (Hardware SPI)     | Default VSPI MOSI
 *   SCK        | GPIO 18        | NO (Hardware SPI)     | Default VSPI SCK (Clock)
 *   SDA / SS   | GPIO 5         | YES (SS_PIN)          | Configurable in code (Slave Select)
 * 
 * 2. 16x2 LCD DISPLAY with I2C Backpack (I2C Interface)
 * -----------------------------------------------------------------------------------------
 *   LCD Pin    | ESP32 Pin      | Configurable in Code? | Notes
 *  ------------+----------------+-----------------------+----------------------------------
 *   GND        | GND            | No (Fixed Ground)     | Common Ground
 *   VCC        | 5V / VIN       | No (Fixed Power)      | Requires 5V for backlight & contrast
 *   SDA        | GPIO 21        | NO (Hardware I2C)     | Default Hardware I2C SDA
 *   SCL        | GPIO 22        | NO (Hardware I2C)     | Default Hardware I2C SCL
 *   * Note: Default I2C address is usually 0x27 or 0x3F. Turn potentiometer to adjust contrast.
 * 
 * 3. STATUS INDICATORS (Buzzer, Red LED & Green LED)
 * -----------------------------------------------------------------------------------------
 *   Component  | Pin / Terminal       | ESP32 Pin  | Configurable? | Notes
 *  ------------+----------------------+------------+---------------+-----------------------
 *   Buzzer     | Positive (+)         | GPIO 27    | YES           | Configurable (BUZZER_PIN)
 *              | Negative (-)         | GND        | No (Fixed)    | Common Ground
 *   Red LED    | Anode (+) [Long leg] | GPIO 26    | YES           | Configurable (RED_LED_PIN)
 *              | Cathode (-)          | GND        | No (Fixed)    | Connect with 220Ω resistor
 *   Green LED  | Anode (+) [Long leg] | GPIO 25    | YES           | Configurable (GREEN_LED_PIN)
 *              | Cathode (-)          | GND        | No (Fixed)    | Connect with 220Ω resistor
 * 
 * 4. WS2812B ADDRESSABLE LED STRIP (60 LEDs, Adafruit_NeoPixel)
 * -----------------------------------------------------------------------------------------
 *   Strip Pin  | ESP32 / Power        | Configurable? | Notes
 *  ------------+----------------------+---------------+----------------------------------
 *   DIN (Data) | GPIO 2 (D2)          | YES           | Moved from GPIO 13 -> GPIO 2 (LED_STRIP_PIN)
 *              |                      |               | to free GPIO 13 for Limit Switch 1.
 *              |                      |               | Add 330-470Ω series resistor on DIN; keep
 *              |                      |               | D2 unpulled HIGH at boot (strapping pin /
 *              |                      |               | onboard blue LED; disconnect if flash fails).
 *   5V (VCC)   | External 5V / MB102  | No (Power)    | Brightness capped at 60/255 for MB102
 *   GND        | Common GND           | No (Fixed)    | Must share common GND with ESP32
 * 
 * 4b. BOOK PRESENCE LIMIT SWITCHES (24 Lever Switches = 12 Book Slots, Series / AND Logic)
 * -----------------------------------------------------------------------------------------
 *   IMPORTANT — SWITCH TERMINALS:
 *     Every lever micro limit switch MUST use the C (COM) and NO (Normally Open) terminals.
 *     DO NOT use the NC (Normally Closed) terminal!
 *   SERIES WIRING (2 switches chained in series per book slot -> 1 GPIO pin):
 *     GND -> SW_A(C) -> SW_A(NO) -> SW_B(C) -> SW_B(NO) -> slot ESP32 GPIO pin
 *     Active-LOW AND logic (50ms debounce):
 *       - LOW  = Book PLACED          (BOTH lever switches pressed -> shorted to GND)
 *       - HIGH = EMPTY / MISALIGNED   (0 or 1 switch pressed -> chain open, pulled to 3.3V)
 *       * Note: Series guarantees both switches are pressed, but 0 and 1 pressed both read HIGH.
 *   Layout: Rack 1 = Bottom, Rack 2 = Top | Shelf 1 = Left Side, Shelf 2 = Right Side
 *   Switch #   | ESP32 GPIO | Pin Mode     | Physical Assignment     | Notes
 *  ------------+------------+--------------+-------------------------+----------------------
 *   Switch 1   | GPIO 13    | INPUT_PULLUP | Shelf 1, Rack 1, Slot 1 | 2 switches in series
 *   Switch 2   | GPIO 12    | INPUT_PULLUP | Shelf 1, Rack 1, Slot 2 | MTDI: NO ext pull-up!
 *   Switch 3   | GPIO 14    | INPUT_PULLUP | Shelf 1, Rack 1, Slot 3 | 2 switches in series
 *   Switch 4   | GPIO 15    | INPUT_PULLUP | Shelf 1, Rack 2, Slot 1 | MTDO boot log pin
 *   Switch 5   | GPIO 16    | INPUT_PULLUP | Shelf 1, Rack 2, Slot 2 | RX2 (unused UART2)
 *   Switch 6   | GPIO 17    | INPUT_PULLUP | Shelf 1, Rack 2, Slot 3 | TX2 (unused UART2)
 *   Switch 7   | GPIO 32    | INPUT_PULLUP | Shelf 2, Rack 1, Slot 1 | 2 switches in series
 *   Switch 8   | GPIO 33    | INPUT_PULLUP | Shelf 2, Rack 1, Slot 2 | 2 switches in series
 *   Switch 9   | GPIO 34    | INPUT        | Shelf 2, Rack 1, Slot 3 | Input-only: ext 10kΩ->3.3V
 *   Switch 10  | GPIO 35    | INPUT        | Shelf 2, Rack 2, Slot 1 | Input-only: ext 10kΩ->3.3V
 *   Switch 11  | GPIO 36    | INPUT        | Shelf 2, Rack 2, Slot 2 | VP Input-only: ext 10kΩ->3.3V
 *   Switch 12  | GPIO 39    | INPUT        | Shelf 2, Rack 2, Slot 3 | VN Input-only: ext 10kΩ->3.3V
 *   * GPIOs 34, 35, 36, 39 have NO internal pull-up resistors — external 10kΩ pull-ups to
 *     3.3V are mandatory. Do NOT place an external pull-up on GPIO 12 (causes 1.8V flash
 *     boot error). Internal INPUT_PULLUP on GPIO 12 is enabled only after boot in setup().
 * 
 * 5. INTERACTIVE SERIAL MONITOR COMMANDS (115200 Baud)
 * -----------------------------------------------------------------------------------------
 *   Scope    | Command      | Action & Behavior
 *  ----------+--------------+--------------------------------------------------------------
 *   Help     | com          | Lists all supported Serial CLI commands and describes each
 *            |              | command's function (Serial & Firestore log only; no LCD).
 *  ----------+--------------+--------------------------------------------------------------
 *   Hardware | testall      | Runs full diagnostics across all devices (Green/Red LEDs,
 *   & Cloud  |              | Buzzer, Strip, LCD I2C, RFID, Serial, NVS ROM, Internet).
 *   Tests    | testled      | Tests both Green (GPIO25) & Red (GPIO26) LEDs (shown on LCD).
 *            | testgreen    | Tests Green LED (GPIO25) only (shown on LCD). Alias: testled green
 *            | testred      | Tests Red LED (GPIO26) only (shown on LCD). Alias: testled red
 *            | teststrip    | Tests 60-LED WS2812B strip colors & zones (shown on LCD).
 *            | testbuzzer   | Tests Active Buzzer on GPIO27 (shown on LCD).
 *            | testlcd      | Tests 16x2 I2C LCD bus ACK & backlight (no LCD display).
 *            | testserial   | Tests USB Serial UART 115200 link (no LCD display).
 *            | testrfid     | Tests RC522 SPI reader & antenna registers (no LCD display).
 *            | testswitches | Tests all 12 limit switch slots & mapped books (no LCD display).
 *            | testinternet | Tests Wi-Fi, DNS, HTTPS TCP:443, NTP & Firebase (no LCD).
 *  ----------+--------------+--------------------------------------------------------------
 *   System   | all          | ESP32 Task Manager: Displays live FreeRTOS tasks on Core 0 & 1,
 *            |              | RAM heap/stack metrics, ROM NVS namespaces, and system state.
 *            | pending      | Pending Tasks Summary: Shows active timers, queued sync flags,
 *            |              | RAM/offline queues, portal state & FreeRTOS task states (no LCD).
 *            | pendinglogs  | Pending Logs Queue: Lists all offline ROM logs ('off_logs')
 *            |              | & RAM retry buffers waiting for Firestore upload (no LCD).
 *            | flushpending | Flush Pending Now: Immediately drains offline ROM logs, command
 *            |              | retry buffer, and pending cloud syncs on Core 0 (no LCD).
 *            | logsync      | Manual Log Sync: Immediately uploads pending offline & RAM logs
 *            |              | to Firebase ('library_logs/records' & 'commands-log') [NO LCD].
 *  ----------+--------------+--------------------------------------------------------------
 *   Combined | rom          | Inspect Persistent ROM: Dumps students, books, switches, offline logs,
 *   (All 3)  |              | free heap RAM, and Wi-Fi link status.
 *            | upt          | Update & Sync All 3: Triggers on-demand sync of 'student_names',
 *            |              | 'book_names' & 'switches_connection' to ROM and flushes offline logs.
 *            | clr          | Clear All ROM & REST Mode: Erases students, books, switches & offline
 *            |              | logs from persistent ROM and enters REST mode. LCD alerts 'ROM Empty'.
 *            | clrupt       | Clean Reset & Sync All 3: Clears full ROM and memory, then pulls fresh
 *            |              | students, books & switches from Firestore without reboot.
 *  ----------+--------------+--------------------------------------------------------------
 *   Students | roms         | Inspect Students ROM: Dumps cached student roster only ('students').
 *   Only     | upts         | Update & Sync Students: On-demand sync of 'student_names' collection.
 *            | clrs         | Clear Students ROM: Erases 'students' namespace from persistent ROM.
 *            | clrupts      | Clean Sync Students: Clears student ROM & pulls fresh student roster.
 *  ----------+--------------+--------------------------------------------------------------
 *   Books    | romb         | Inspect Books ROM: Dumps cached book catalog only ('books').
 *   Only     | uptb         | Update & Sync Books: On-demand sync of 'book_names' collection.
 *            | clrb         | Clear Books ROM: Erases 'books' namespace from persistent ROM.
 *            | clruptb      | Clean Sync Books: Clears book ROM & pulls fresh book catalog.
 *  ----------+--------------+--------------------------------------------------------------
 *   Switches | romsw        | Inspect Switches ROM: Dumps cached switch config ('switches').
 *   Only     | uptsw        | Update & Sync Switches: On-demand sync of 'switches_connection'.
 *            | clrsw        | Clear Switches ROM: Erases 'switches' namespace from persistent ROM.
 *            | clruptsw     | Clean Sync Switches: Clears switch ROM & pulls fresh config.
 *  ----------+--------------+--------------------------------------------------------------
 *   Wi-Fi    | wifi         | Inspect Wi-Fi metrics, signal RSSI, IP & Captive Portal status.
 *            | portal       | Start Captive Portal ('ShelfSense-Setup') manually.
 *            | clrwifi      | Clear saved Wi-Fi from ROM and launch Captive Portal.
 * 
 * -----------------------------------------------------------------------------------------
 * CRITICAL ARCHITECTURAL RULES:
 *  - COMMAND AUDIT TRAIL: Every Serial CLI command execution is automatically captured with
 *    full pre-execution state, Serial Monitor output, and post-execution state, and synced
 *    to a dedicated Firestore collection 'commands-log' with timestamp document IDs.
 *  - 30-SECOND SYSTEM CLOCK BROADCAST: Every 30 seconds, full calendar and time details
 *    (Year, Month, Date, Day of Week, Time 24h/12h, Timezone, Uptime) are printed to Serial.
 *  - SILENT BACKGROUND CLOUD SYNC: Every 20s when idle (with Serial countdown at
 *    18, 15, 13, 8, 5, 4, 3, 2, 1s), 'student_names' & 'book_names' diff-sync on Core 0,
 *    and 'switches_connection' syncs every alternate cycle (1st: all 3, 2nd: students+books,
 *    3rd: all 3, ...). Return events log into 'library_logs/records/{anonymous,successful,unsuccessful}'.
 *  - LCD SEPARATION: Hardware LED/buzzer/strip tests show on LCD; all system/pending/flush
 *    CLI commands and cloud diagnostics stay strictly on Serial & Firestore.
 *  - SERIAL DIAGNOSTICS: Every network change, NTP sync, RFID read, switch change,
 *    return verification, and Firestore upload logs clear tags:
 *    [BOOT], [WIFI], [TIME], [RFID], [AUTH], [LIMIT-SW], [SWITCH-SYNC], [RETURN], [ROM-SYNC], [PENDING-TASKS], [FIREBASE], [COMMANDS-LOG].
 *  - ACCURATE TIMESTAMPING: Local time synchronized via NTP (pool.ntp.org) with IST offset
 *    (GMT+5:30 / 19800 seconds). Injected as "YYYY-MM-DD HH:MM:SS" in every Firestore document.
 * =========================================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <time.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_NeoPixel.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <Preferences.h>
#include <esp_task_wdt.h>
#include <esp_idf_version.h>
#include <vector>
#include <algorithm>
#include "secrets.h"
#include "shelf_mapping.h"

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
// ESP-IDF v5+ Task Watchdog compatibility overload
inline esp_err_t esp_task_wdt_init(uint32_t timeout_sec, bool panic) {
  esp_task_wdt_config_t twdt_config = {
    .timeout_ms = timeout_sec * 1000,
    .idle_core_mask = 0,
    .trigger_panic = panic
  };
  esp_err_t err = esp_task_wdt_reconfigure(&twdt_config);
  if (err == ESP_ERR_INVALID_STATE) {
    err = esp_task_wdt_init(&twdt_config);
  }
  return err;
}
#endif

// Compatibility alias for Mobizt Firebase library Firestore collection listing
#define GET_DOCS_4(fb, proj, db, col) listDocuments((fb), (proj), (db), (col), 100, "", "", "", false)
#define GET_DOCS_9(fb, proj, db, col, sz, tok, ord, mask, missing) listDocuments((fb), (proj), (db), (col), (sz), (tok), (ord), (mask), (missing))
#define GET_DOCS_CHOOSER(_1, _2, _3, _4, _5, _6, _7, _8, _9, NAME, ...) NAME
#ifndef getDocuments
#define getDocuments(...) GET_DOCS_CHOOSER(__VA_ARGS__, GET_DOCS_9, _8, _7, _6, _5, GET_DOCS_4)(__VA_ARGS__)
#endif

// =========================================================================================
// SECTION 1: HARDWARE PINS & SYSTEM CONFIGURATION
// =========================================================================================

// RC522 RFID Reader Pins (SPI)
#define RST_PIN             4       // Reset pin for RC522
#define SS_PIN              5       // Slave Select / SDA pin for RC522

// Feedback Peripherals
#define BUZZER_PIN            27      // Active Buzzer positive pin
#define RED_LED_PIN           26      // Error / Alert Red LED pin (220Ω resistor)
#define GREEN_LED_PIN         25      // Success / Location Green LED pin (220Ω resistor)

// WS2812B Addressable LED Strip Configuration (60 LEDs)
// Moved from GPIO 13 -> GPIO 2 (D2) on 30-pin ESP32 so GPIO 13 serves Limit Switch 1.
// Note: GPIO 2 shares the onboard blue LED and is a boot strapping pin (must not be pulled HIGH at boot).
#define LED_STRIP_PIN         2       // Data In (DIN) pin for WS2812B LED strip (30-pin D2)
#define NUM_LEDS              60      // Total LEDs on strip (indices 0-59)
#define LED_STRIP_BRIGHTNESS  60      // Safe brightness cap (0-255) for MB102 breadboard power supply
// Note: Limit switch pins, LED shelf/rack zones & book-to-switch mappings live in include/shelf_mapping.h

// LCD I2C Configuration
#define LCD_I2C_ADDR          0x27    // Standard I2C address (0x27 or 0x3F)
#define LCD_COLUMNS           16      // 16 characters wide
#define LCD_ROWS              2       // 2 lines high

// Session & Return Placement Timeout Configuration
#define SESSION_TIMEOUT_MS         18000   // 18-second non-blocking inactivity window for book scanning
#define BOOK_PLACEMENT_TIMEOUT_MS  18000   // 18-second waiting window to physically keep book on shelf/rack switch

// Baud Rate for USB Serial Debugging
#define SERIAL_BAUD         115200

// Local LAN Web Dashboard Port (accessible by any device on the same Wi-Fi, with or without internet)
const uint16_t DASHBOARD_PORT = 8080;

// Google Cloud Firestore Collection Names (credentials defined in include/secrets.h)
#define FIRESTORE_COLLECTION          "library_logs"
#define FIRESTORE_LOGS_PARENT_DOC     "library_logs/records"
#define FIRESTORE_COL_ANONYMOUS       "library_logs/records/anonymous"
#define FIRESTORE_COL_SUCCESSFUL      "library_logs/records/successful"
#define FIRESTORE_COL_UNSUCCESSFUL    "library_logs/records/unsuccessful"
#define FIRESTORE_COMMANDS_COLLECTION "commands-log"
#define FIRESTORE_STUDENTS            "student_names"
#define FIRESTORE_STUDENTS_COLLECTION FIRESTORE_STUDENTS
#define FIRESTORE_BOOKS               "book_names"
#define FIRESTORE_BOOKS_COLLECTION    FIRESTORE_BOOKS
#define FIRESTORE_SWITCHES            "switches_connection"
#define FIRESTORE_SWITCHES_COLLECTION FIRESTORE_SWITCHES

// NTP Time Synchronization Configuration (IST: UTC + 5:30 = 19800 seconds)
#define NTP_SERVER_1        "pool.ntp.org"
#define NTP_SERVER_2        "time.google.com"
#define GMT_OFFSET_SEC      19800   // IST: 5 hours 30 mins = 19800 seconds
#define DAYLIGHT_OFFSET_SEC 0       // No daylight saving time in IST

// =========================================================================================
// SECTION 2: HARDWARE & CLOUD OBJECT INSTANCES
// =========================================================================================

// MFRC522 instance communicating over SPI (SCK=18, MISO=19, MOSI=23, SS=5, RST=4)
MFRC522 mfrc522(SS_PIN, RST_PIN);

// LiquidCrystal_I2C instance communicating over standard I2C (SDA=21, SCL=22)
LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLUMNS, LCD_ROWS);

// Adafruit_NeoPixel instance for 60-LED WS2812B shelf guidance strip (GPIO 2 / D2)
Adafruit_NeoPixel strip(NUM_LEDS, LED_STRIP_PIN, NEO_GRB + NEO_KHZ800);

// Mobizt Firebase Data Objects (Dedicated to Core 0 background Firestore worker)
FirebaseData fbdo;     // Core 0: Background Firestore worker (20s roster sync, log queue, offline flush)
FirebaseAuth auth;
FirebaseConfig config;
volatile bool firebaseReadyState = false; // Thread-safe mirror of Firebase.ready() for Core 1 reads

// ESP32 Non-Volatile Storage (Preferences) for offline-first student roster, book catalog & offline log buffering
Preferences studentPrefs;
Preferences bookPrefs;
Preferences switchPrefs;      // Persistent NVS namespace "switches" for 'switches_connection'
Preferences offlineLogsPrefs;
Preferences wifiPrefs; // Persistent NVS namespace "wifi_cred" for custom provisioned Wi-Fi

// WiFiManager instance for Wi-Fi provisioning via Captive Portal
WiFiManager wm;

// Local LAN Web Dashboard server instance on configurable DASHBOARD_PORT
WebServer dashboardServer(DASHBOARD_PORT);
bool dashboardServerStarted = false;
bool mdnsStarted = false;

// Live hardware & sensor mirror state for Local LAN Dashboard
char lastLcdLine1[64] = "Booting...";
char lastLcdLine2[64] = "";
int activeLedZone = -1;
char lastRfidUID[32] = "None";
char lastRfidEvent[64] = "Waiting for scan";
bool cachedLcdI2cOk = false;
uint8_t cachedLcdI2cAddr = LCD_I2C_ADDR;

// Thread-safe circular log buffer for Live Dashboard
#define MAX_DASHBOARD_LOGS 20
struct DashboardLogEntry {
  uint32_t seq;
  char time[20];
  char cat[12];
  char tag[16];
  char msg[128];
};
DashboardLogEntry dashLogs[MAX_DASHBOARD_LOGS];
size_t dashLogHead = 0;
size_t dashLogCount = 0;
uint32_t dashLogSeq = 0;
portMUX_TYPE dashLogMux = portMUX_INITIALIZER_UNLOCKED;

void addDashboardLog(const char* category, const char* tag, const char* message);

// Captive Portal runtime state variables
volatile bool captivePortalRunning = false;
bool portalCredentialsSubmitted = false;
bool manualPortalRequested = false;
bool wifiConnectionFailedReported = false;
unsigned long wifiDisconnectedStartTime = 0;
bool gracePeriodReconnectAttempted = false;
unsigned long lastPortalAutoRetryTime = 0;
const unsigned long WIFI_DISCONNECT_GRACE_PERIOD_MS = 30000; // 30-second grace period before starting captive portal
const unsigned long PORTAL_AUTO_RETRY_INTERVAL_MS  = 25000; // Retry known Wi-Fi every 25s if no client is on AP

// FreeRTOS Queue, Task & Mutex handles for background Firestore sync & thread-safe NVS
QueueHandle_t firestoreQueue = NULL;
QueueHandle_t commandLogQueue = NULL;
TaskHandle_t firestoreTaskHandle = NULL;
SemaphoreHandle_t nvsMutex = NULL;        // FreeRTOS Thread-Safety Mutex on NVS (Preferences)
SemaphoreHandle_t pendingCmdMutex = NULL; // FreeRTOS Mutex protecting pendingCommandLogs across Core 0/1

// Cloud Update Notification Flag: set when roster or book catalog diff is detected from Firestore
volatile bool cloudDataUpdated = false;

// Post-Round Cloud Sync Flag: triggers immediate background roster sync after completing one book round
volatile bool triggerPostRoundSync = false;

// Manual Cloud Sync & Flush Flags: triggered via Serial commands 'upt', 'upts', 'uptb', 'uptsw', 'flushpending'
volatile bool triggerSyncStudents = false;
volatile bool triggerSyncBooks = false;
volatile bool triggerSyncSwitches = false;
volatile bool triggerFlushOfflineLogs = false;
volatile bool sharedInitialSyncDone = false;
volatile unsigned long sharedLastRosterCheckMs = 0;
volatile uint32_t sharedPeriodicSyncCycle = 0;

// Clean ROM Reset & Sync Flags: triggers ROM clear and fresh sync via 'clrupt', 'clrupts', 'clruptb', 'clruptsw'
volatile bool triggerCleanSyncStudents = false;
volatile bool triggerCleanSyncBooks = false;
volatile bool triggerCleanSyncSwitches = false;
volatile bool cleanSyncFinished = false;
volatile bool cleanSyncFailed = false;

// System REST mode flag: set via serial command 'clr'; pauses periodic auto-sync until 'upt', 'upts', 'uptb', 'clrupt' etc. is executed
volatile bool systemRestMode = false;

// LCD Backlight Auto-Dim / Sleep Timer (5-minute inactivity in WAITING_FOR_STUDENT)
#define LCD_BACKLIGHT_TIMEOUT_MS  300000  // 5-minute inactivity timer (300,000 ms)
unsigned long lastUserActivityTime = 0;
bool lcdBacklightOn = true;
void wakeLcdBacklight();

// =========================================================================================
// SECTION 3: SYSTEM STATES & IN-MEMORY DATABASES
// =========================================================================================

// Finite State Machine (FSM) States
enum SystemState {
  WAITING_FOR_STUDENT,   // Ready state: Waiting for student ID card to be scanned
  WAITING_FOR_BOOK       // Authenticated state: Waiting for book tag to be scanned
};

// Variable holding the current system state (cross-core shared, marked volatile)
volatile SystemState currentState = WAITING_FOR_STUDENT;

// Session timer tracking (inactivity detection in WAITING_FOR_BOOK)
unsigned long sessionStartTime = 0;
unsigned long lastSessionSecondLogged = 0;

// Authenticated student session variables
char activeStudentName[128] = "";
char activeStudentUID[32]   = "";
char activeLoginTime[25]    = "";

// ShelfZone, shelfZones[], LimitSwitchSlot, limitSwitches[], and BOOK_SWITCH_MAP[]
// are configured in include/shelf_mapping.h.
portMUX_TYPE limitSwMux = portMUX_INITIALIZER_UNLOCKED;

// Structure modeling a Firestore log event for background asynchronous queueing
struct FirestoreLogEvent {
  char docId[32];             // Formatted Document ID without spaces or colons: "YYYY-MM-DD_HHMMSS"
  char collectionPath[44];    // Target Firestore subcollection (anonymous / successful / unsuccessful)
  char eventType[28];         // STUDENT_SCAN_SUCCESS, BOOK_RETURNED, BOOK_NOT_RETURNED, BOOK_PROCESSED, WRONG_TAG_ORDER, SECURITY_ALERT, SESSION_TIMEOUT
  char category[16];          // "successful", "unsuccessful", or "anonymous"
  char action[64];            // Human-readable summary of what occurred (e.g. "Student Scan Successful")
  char studentName[128];      // Authenticated student name (supports full names up to 127 chars)
  char studentUID[32];        // Authenticated student UID
  char studentScanStatus[24]; // "SUCCESS", "SUSPENDED", "UNRECOGNIZED", "WRONG_ORDER", "N/A"
  char loginTime[25];         // Login timestamp "YYYY-MM-DD HH:MM:SS"
  char bookTitle[128];        // Scanned book title (supports long titles up to 127 chars)
  char bookUID[32];           // Scanned book UID (or empty)
  char bookScanStatus[24];    // "SUCCESS", "WAITING", "SUSPENDED", "UNRECOGNIZED", "WRONG_ORDER", "TIMEOUT", "N/A"
  uint8_t shelf;              // Physical shelf location
  uint8_t rack;               // Physical rack location
  char returnStatus[32];      // "RETURNED_SWITCH_ACTIVE", "NOT_RETURNED_TIMEOUT", "GUIDANCE_ONLY_NO_SWITCH", "WAITING_BOOK_SCAN", "FAILED"
  char switchInfo[64];        // Mapped/triggered switch info (e.g. "SW#1 (GPIO13 S1R1#1) -> PRESENT")
  char timestamp[25];         // Processed timestamp "YYYY-MM-DD HH:MM:SS"
  char statusNote[192];       // Detailed diagnostic explanation
};

// Structure modeling a Command Log event for background Firestore synchronization
struct CommandLogItem {
  String docId;
  String timestamp;
  String command;
  String stateBefore;
  String actionSummary;
  String serialOutput;
  String stateAfter;
  String executionStatus;
  String systemMode;
  uint32_t freeHeapBefore;
  uint32_t freeHeapAfter;
};

// Pending command logs buffer in RAM if Wi-Fi is temporarily offline
static std::vector<CommandLogItem*> pendingCommandLogs;

// -----------------------------------------------------------------------------------------
// DATABASE ENTRIES: Cloud-Synced Catalog Architecture
// Note: Both student roster ('student_names' -> NVS "students") and book catalog
// ('book_names' -> NVS "books", including title, shelf, rack, and active) are loaded
// dynamically from Google Cloud Firestore without hardcoded fallback records.
// -----------------------------------------------------------------------------------------

// =========================================================================================
// SECTION 4: SERIAL LOGGING & DIAGNOSTIC HELPERS
// =========================================================================================

// Returns human-readable state string
const char* getStateName(SystemState state) {
  switch (state) {
    case WAITING_FOR_STUDENT:   return "WAITING_FOR_STUDENT";
    case WAITING_FOR_BOOK:      return "WAITING_FOR_BOOK";
    default:                    return "UNKNOWN_STATE";
  }
}

// Thread-safe circular logger for the Local LAN Dashboard
void addDashboardLog(const char* category, const char* tag, const char* message) {
  char tBuf[20];
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 0)) {
    strftime(tBuf, sizeof(tBuf), "%H:%M:%S", &timeinfo);
  } else {
    unsigned long sec = millis() / 1000;
    snprintf(tBuf, sizeof(tBuf), "+%02lu:%02lu:%02lu", (sec / 3600) % 24, (sec / 60) % 60, sec % 60);
  }

  portENTER_CRITICAL(&dashLogMux);
  dashLogSeq++;
  DashboardLogEntry& e = dashLogs[dashLogHead];
  e.seq = dashLogSeq;
  strncpy(e.time, tBuf, sizeof(e.time) - 1);
  e.time[sizeof(e.time) - 1] = '\0';
  strncpy(e.cat, category ? category : "SYSTEM", sizeof(e.cat) - 1);
  e.cat[sizeof(e.cat) - 1] = '\0';
  strncpy(e.tag, tag ? tag : "INFO", sizeof(e.tag) - 1);
  e.tag[sizeof(e.tag) - 1] = '\0';
  strncpy(e.msg, message ? message : "", sizeof(e.msg) - 1);
  e.msg[sizeof(e.msg) - 1] = '\0';

  dashLogHead = (dashLogHead + 1) % MAX_DASHBOARD_LOGS;
  if (dashLogCount < MAX_DASHBOARD_LOGS) {
    dashLogCount++;
  }
  portEXIT_CRITICAL(&dashLogMux);
}

// Log general informational messages
void logInfo(const __FlashStringHelper* message) {
  Serial.print(F("[INFO]     "));
  Serial.println(message);
  String s(message);
  addDashboardLog("SYSTEM", "INFO", s.c_str());
}
void logInfo(const char* message) {
  Serial.print(F("[INFO]     "));
  Serial.println(message);
  addDashboardLog("SYSTEM", "INFO", message);
}

// Log success events
void logSuccess(const __FlashStringHelper* message) {
  Serial.print(F("[SUCCESS]  "));
  Serial.println(message);
  String s(message);
  addDashboardLog("SYSTEM", "SUCCESS", s.c_str());
}
void logSuccess(const char* message) {
  Serial.print(F("[SUCCESS]  "));
  Serial.println(message);
  addDashboardLog("SYSTEM", "SUCCESS", message);
}

// Log warning messages
void logWarn(const __FlashStringHelper* message) {
  Serial.print(F("[WARN]     "));
  Serial.println(message);
  String s(message);
  addDashboardLog("SYSTEM", "WARN", s.c_str());
}
void logWarn(const char* message) {
  Serial.print(F("[WARN]     "));
  Serial.println(message);
  addDashboardLog("SYSTEM", "WARN", message);
}

// Log error events
void logError(const __FlashStringHelper* message) {
  Serial.print(F("[ERROR]    "));
  Serial.println(message);
  String s(message);
  addDashboardLog("ERROR", "ERROR", s.c_str());
}
void logError(const char* message) {
  Serial.print(F("[ERROR]    "));
  Serial.println(message);
  addDashboardLog("ERROR", "ERROR", message);
}

// Log state machine transitions
void logStateTransition(SystemState fromState, SystemState toState) {
  wakeLcdBacklight();
  Serial.print(F("[STATE]    Transition: "));
  Serial.print(getStateName(fromState));
  Serial.print(F(" -> "));
  Serial.println(getStateName(toState));
  char msg[96];
  snprintf(msg, sizeof(msg), "State: %s -> %s", getStateName(fromState), getStateName(toState));
  addDashboardLog("SYSTEM", "STATE", msg);
}

// =========================================================================================
// SECTION 5: ACCURATE TIMESTAMPING VIA NTP
// =========================================================================================

// Formats the current local time into "YYYY-MM-DD HH:MM:SS"
// If NTP synchronization is pending or unavailable, provides graceful fallback without stalling
void getCurrentTimestamp(char* outBuf, size_t maxLen) {
  struct tm timeinfo;
  // Non-blocking query with 20ms timeout so execution is never stalled
  if (getLocalTime(&timeinfo, 20)) {
    strftime(outBuf, maxLen, "%Y-%m-%d %H:%M:%S", &timeinfo);
  } else {
    // Graceful fallback timestamp based on ESP32 runtime uptime
    unsigned long sec = millis() / 1000;
    unsigned long h   = (sec / 3600) % 24;
    unsigned long m   = (sec / 60) % 60;
    unsigned long s   = sec % 60;
    snprintf(outBuf, maxLen, "1970-01-01 %02lu:%02lu:%02lu", h, m, s);
    Serial.println(F("[TIME]     NTP sync pending; formatted fallback uptime timestamp"));
  }
}

// Formats current local time into human-readable timestamp AND custom document ID without spaces or colons
void getCurrentTimestamps(char* humanReadable, size_t maxHumanLen, char* docId, size_t maxDocIdLen) {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 20)) {
    strftime(humanReadable, maxHumanLen, "%Y-%m-%d %H:%M:%S", &timeinfo);
    strftime(docId, maxDocIdLen, "%Y-%m-%d_%H%M%S", &timeinfo);
  } else {
    unsigned long sec = millis() / 1000;
    unsigned long h   = (sec / 3600) % 24;
    unsigned long m   = (sec / 60) % 60;
    unsigned long s   = sec % 60;
    snprintf(humanReadable, maxHumanLen, "1970-01-01 %02lu:%02lu:%02lu", h, m, s);
    snprintf(docId, maxDocIdLen, "1970-01-01_%02lu%02lu%02lu", h, m, s);
    Serial.println(F("[TIME]     NTP sync pending; formatted fallback uptime timestamp"));
  }
}

// =========================================================================================
// SECTION 6: BACKGROUND FIRESTORE SYNCHRONIZATION (FREERTOS WORKER TASK)
// =========================================================================================

// Resolves target Firestore subcollection path inside library_logs/records
const char* resolveLogCollection(const char* explicitCol, const char* eventType) {
  if (explicitCol != nullptr && explicitCol[0] != '\0') {
    return explicitCol;
  }
  if (eventType != nullptr) {
    if (strcmp(eventType, "STUDENT_SCAN_SUCCESS") == 0 ||
        strcmp(eventType, "BOOK_RETURNED") == 0 ||
        strcmp(eventType, "BOOK_PROCESSED") == 0) {
      return FIRESTORE_COL_SUCCESSFUL;
    }
    if (strcmp(eventType, "BOOK_NOT_RETURNED") == 0) {
      return FIRESTORE_COL_UNSUCCESSFUL;
    }
  }
  return FIRESTORE_COL_ANONYMOUS;
}

// Extracts short collection category name ("successful" / "unsuccessful" / "anonymous")
const char* getCategoryFromCollectionPath(const char* collectionPath) {
  if (collectionPath != nullptr) {
    if (strstr(collectionPath, "/unsuccessful") != nullptr) return "unsuccessful";
    if (strstr(collectionPath, "/successful") != nullptr) return "successful";
  }
  return "anonymous";
}

// Shared builder populating Firestore JSON document fields for both online uploads and offline ROM flushes
void buildFirestoreLogPayload(const FirestoreLogEvent& ev, FirebaseJson& content) {
  content.set("fields/eventType/stringValue", ev.eventType);
  content.set("fields/category/stringValue", ev.category[0] ? ev.category : getCategoryFromCollectionPath(ev.collectionPath));
  content.set("fields/action/stringValue", ev.action[0] ? ev.action : ev.eventType);
  content.set("fields/studentName/stringValue", ev.studentName);
  content.set("fields/studentUID/stringValue", ev.studentUID);
  content.set("fields/studentScanStatus/stringValue", ev.studentScanStatus[0] ? ev.studentScanStatus : "N/A");
  content.set("fields/loginTime/stringValue", ev.loginTime);
  content.set("fields/bookTitle/stringValue", ev.bookTitle);
  content.set("fields/bookUID/stringValue", ev.bookUID);
  content.set("fields/bookScanStatus/stringValue", ev.bookScanStatus[0] ? ev.bookScanStatus : "N/A");
  content.set("fields/shelf/integerValue", String(ev.shelf));
  content.set("fields/rack/integerValue", String(ev.rack));
  content.set("fields/returnStatus/stringValue", ev.returnStatus[0] ? ev.returnStatus : "N/A");
  content.set("fields/switchInfo/stringValue", ev.switchInfo[0] ? ev.switchInfo : "None");
  content.set("fields/timestamp/stringValue", ev.timestamp);
  content.set("fields/statusNote/stringValue", ev.statusNote);
}

// Ensures parent document 'library_logs/records' exists cleanly in Firestore Console (Core 0 only)
void ensureLibraryLogsParentDoc() {
  static bool parentDocReady = false;
  if (parentDocReady || WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
    return;
  }
  char nowBuf[25];
  getCurrentTimestamp(nowBuf, sizeof(nowBuf));

  FirebaseJson parentJson;
  parentJson.set("fields/system/stringValue", "ShelfSense");
  parentJson.set("fields/collections/stringValue", "anonymous, successful, unsuccessful");
  parentJson.set("fields/updatedAt/stringValue", nowBuf);

  if (Firebase.Firestore.patchDocument(&fbdo, FIREBASE_PROJECT_ID, "", FIRESTORE_LOGS_PARENT_DOC, parentJson.raw(), "")) {
    if (fbdo.httpCode() == 200) {
      parentDocReady = true;
      Serial.println(F("[FIREBASE] Parent container doc 'library_logs/records' verified for 3 log subcollections."));
    }
  } else {
    fbdo.clear();
  }
}

// Dispatches a Firestore log event to the FreeRTOS background queue (Zero-blocking execution)
void queueFirestoreLog(const char* eventType,
                       const char* studentName,
                       const char* studentUID,
                       const char* loginTime,
                       const char* bookTitle,
                       const char* bookUID,
                       uint8_t shelf,
                       uint8_t rack,
                       const char* statusNote,
                       const char* targetCollection = nullptr,
                       const char* action = nullptr,
                       const char* studentScanStatus = nullptr,
                       const char* bookScanStatus = nullptr,
                       const char* returnStatus = nullptr,
                       const char* switchInfo = nullptr) {
  if (firestoreQueue == NULL) {
    Serial.println(F("[FIREBASE] ERROR: Firestore background queue not initialized!"));
    return;
  }

  FirestoreLogEvent logEvent;
  memset(&logEvent, 0, sizeof(logEvent));

  getCurrentTimestamps(logEvent.timestamp, sizeof(logEvent.timestamp), logEvent.docId, sizeof(logEvent.docId));

  // Ensure unique docId if multiple Firestore events occur within the same second
  static char lastFsDocId[32] = "";
  static uint16_t fsDupSeq = 0;
  if (strcmp(logEvent.docId, lastFsDocId) == 0) {
    fsDupSeq++;
    char dedupId[32];
    snprintf(dedupId, sizeof(dedupId), "%.25s_%u", lastFsDocId, (unsigned int)fsDupSeq);
    strncpy(logEvent.docId, dedupId, sizeof(logEvent.docId) - 1);
    logEvent.docId[sizeof(logEvent.docId) - 1] = '\0';
  } else {
    strncpy(lastFsDocId, logEvent.docId, sizeof(lastFsDocId) - 1);
    lastFsDocId[sizeof(lastFsDocId) - 1] = '\0';
    fsDupSeq = 0;
  }

  const char* resolvedCol = resolveLogCollection(targetCollection, eventType);
  strncpy(logEvent.collectionPath,    resolvedCol, sizeof(logEvent.collectionPath) - 1);
  strncpy(logEvent.category,          getCategoryFromCollectionPath(resolvedCol), sizeof(logEvent.category) - 1);
  strncpy(logEvent.eventType,         eventType         ? eventType         : "", sizeof(logEvent.eventType) - 1);
  strncpy(logEvent.action,            action            ? action            : (eventType ? eventType : ""), sizeof(logEvent.action) - 1);
  strncpy(logEvent.studentName,       studentName       ? studentName       : "", sizeof(logEvent.studentName) - 1);
  strncpy(logEvent.studentUID,        studentUID        ? studentUID        : "", sizeof(logEvent.studentUID) - 1);
  strncpy(logEvent.studentScanStatus, studentScanStatus ? studentScanStatus : "N/A", sizeof(logEvent.studentScanStatus) - 1);
  strncpy(logEvent.loginTime,         loginTime         ? loginTime         : "", sizeof(logEvent.loginTime) - 1);
  strncpy(logEvent.bookTitle,         bookTitle         ? bookTitle         : "", sizeof(logEvent.bookTitle) - 1);
  strncpy(logEvent.bookUID,           bookUID           ? bookUID           : "", sizeof(logEvent.bookUID) - 1);
  strncpy(logEvent.bookScanStatus,    bookScanStatus    ? bookScanStatus    : "N/A", sizeof(logEvent.bookScanStatus) - 1);
  logEvent.shelf = shelf;
  logEvent.rack  = rack;
  strncpy(logEvent.returnStatus,      returnStatus      ? returnStatus      : "N/A", sizeof(logEvent.returnStatus) - 1);
  strncpy(logEvent.switchInfo,        switchInfo        ? switchInfo        : "None", sizeof(logEvent.switchInfo) - 1);
  strncpy(logEvent.statusNote,        statusNote        ? statusNote        : "", sizeof(logEvent.statusNote) - 1);

  Serial.print(F("[FIREBASE] Dispatching '"));
  Serial.print(logEvent.eventType);
  Serial.print(F("' -> "));
  Serial.print(logEvent.collectionPath);
  Serial.print(F(" (Doc ID: '"));
  Serial.print(logEvent.docId);
  Serial.println(F("')"));

  // Send to queue non-blockingly (timeout = 0 ticks)
  if (xQueueSend(firestoreQueue, &logEvent, 0) != pdTRUE) {
    Serial.println(F("[FIREBASE] WARN: Background queue full! Dropping oldest log event."));
  }

  char dashMsg[128];
  snprintf(dashMsg, sizeof(dashMsg), "%.24s | Student:%.40s | Book:%.40s",
           logEvent.eventType,
           logEvent.studentName[0] ? logEvent.studentName : "-",
           logEvent.bookTitle[0] ? logEvent.bookTitle : "-");
  addDashboardLog("RFID", logEvent.eventType, dashMsg);
  strncpy(lastRfidEvent, dashMsg, sizeof(lastRfidEvent) - 1);
  lastRfidEvent[sizeof(lastRfidEvent) - 1] = '\0';
}

// Structure representing cached student record in ROM (Preferences NVS)
struct StudentRecord {
  char name[128]; // Supports long full names up to 127 characters
  bool active;
};

// Student authentication states for dual-check verification
enum StudentAuthStatus {
  STUDENT_AUTH_ACTIVE,      // Authenticated active student
  STUDENT_AUTH_SUSPENDED,   // Registered student with active: false (Suspended Card)
  STUDENT_AUTH_NOT_FOUND,   // Unregistered card (not in cloud or ROM)
  STUDENT_AUTH_ROM_REMOVED  // Card was cached in ROM but deleted from Firestore
};

// Structure representing cached book record in ROM (Preferences NVS)
struct BookRecord {
  char title[128]; // Supports long titles up to 127 characters
  uint8_t shelf;   // Physical shelf location (1 = Left, 2 = Right)
  uint8_t rack;    // Physical rack location (1 = Bottom, 2 = Top)
  uint8_t slot;    // Optional assigned limit switch # (1..MAX_LIMIT_SWITCHES, 0 = auto-assign by shelf+rack)
  bool active;     // Active / available status
};

// Book authentication states for verification
enum BookAuthStatus {
  BOOK_AUTH_ACTIVE,     // Registered active book
  BOOK_AUTH_SUSPENDED,  // Registered book with active: false (Suspended / Under Repair)
  BOOK_AUTH_NOT_FOUND   // Unregistered book tag (not in cloud or ROM)
};

// Forward declarations for offline caching & roster/catalog synchronization
void wakeLcdBacklight();
bool saveOfflineLogToROM(const FirestoreLogEvent& event);
void flushOfflineLogsFromROM();
bool compareAndSyncRoster(bool isBoot, bool &outDiffDetected);
bool syncStudentsFromCloud();
bool compareAndSyncBooks(bool isBoot, bool &outDiffDetected);
bool syncBooksFromCloud();
struct SwitchConfigEntry {
  String docId;
  uint8_t id;
  uint8_t pin;
  bool hasInternalPullup;
  uint8_t shelf;
  uint8_t rack;
  uint8_t slot;
  String bookUID;
  bool active;
};
bool isSafeEsp32SwitchPin(uint8_t pin);
bool getSwitchFromROM(const char* docId, SwitchConfigEntry& outEntry);
void saveSwitchToROM(const SwitchConfigEntry& entry);
void removeSwitchFromROM(const char* docId);
std::vector<String> getAllROMSwitchIDs();
void seedDefaultSwitchesToROM();
bool seedDefaultSwitchesToCloud();
void applySwitchesFromList(const std::vector<SwitchConfigEntry>& list);
bool compareAndSyncSwitches(bool isBoot, bool &outDiffDetected);
bool syncSwitchesFromCloud();
bool verifyStudentFromROM(const char* uid, char* outName, size_t maxLen, StudentAuthStatus& outStatus);
bool verifyStudentWithCache(const char* uid, char* outName, size_t maxLen);
bool getStudentFromROM(const char* uid, StudentRecord& outRecord);
void saveStudentToROM(const char* uid, const char* name, bool active);
void removeStudentFromROM(const char* uid);
std::vector<String> getAllROMUIDs();
bool verifyBookFromROM(const char* uid, BookRecord& outRecord, BookAuthStatus& outStatus);
bool verifyBookWithCache(const char* uid, BookRecord& outRecord);
bool getBookFromROM(const char* uid, BookRecord& outRecord);
void saveBookToROM(const char* uid, const char* title, uint8_t shelf, uint8_t rack, bool active, uint8_t slot = 0);
void removeBookFromROM(const char* uid);
std::vector<String> getAllROMBookUIDs();
void initLimitSwitches();
void refreshBookSwitchMappings();
int findLimitSwitchForBook(const char* uid);
void updateLimitSwitches();
bool runLimitSwitchesTest(String& summaryOut);
void printROMCacheSummary();
void dumpROMStudents();
void dumpROMBooks();
void dumpROMSwitches();
void dumpAllROMData();
void clearStudentROMData();
void clearBookROMData();
void clearSwitchROMData();
void clearAllROMData();
void executeCleanResetAndSyncStudents();
void executeCleanResetAndSyncBooks();
void executeCleanResetAndSyncSwitches();
void executeCleanResetAndSync();
void dumpTaskManagerAll();
void dumpPendingTasks(String& summaryOut);
void dumpPendingLogsDetail(String& summaryOut);
bool triggerFlushPendingTasks(String& summaryOut);
bool triggerManualLogSync(String& summaryOut);
void printPeriodicFullTime();
String captureDetailedStateSummary();
void queueCommandLog(const String& cmd,
                     const String& stateBefore,
                     const String& serialOutput,
                     const String& stateAfter,
                     const String& actionSummary,
                     const String& executionStatus,
                     uint32_t freeHeapBefore,
                     uint32_t freeHeapAfter);
void checkSerialCommands();
void showWiFiConnectionErrorLCD();
void redirectToCaptivePortal();
void startProvisioningPortal();
void stopProvisioningPortal();
void initWiFiConnection();
void handleWiFiProvisioning();
void resetSystem(bool showSplash = true);
uint32_t stripColor(uint8_t r, uint8_t g, uint8_t b);
void clearLedStrip();
int findShelfZoneIndex(uint8_t shelf, uint8_t rack);
void highlightShelfZone(int zoneIndex, uint32_t color, bool clearOthers = true);
void lcdWriteScreen16x2(const char* line1, const char* line2);
void displayBookLocationGuidance(const char* title, uint8_t shelf, uint8_t rack);
void restoreLcdAfterTest();
void printAllCommandsHelp();
bool runGreenLedTest(bool restoreLcd = true);
bool runRedLedTest(bool restoreLcd = true);
bool runIndicatorLedsTest(bool restoreLcd = true);
bool runBuzzerTest(bool restoreLcd = true);
bool runStripTest(bool restoreLcd = true);
bool runLcdHardwareTest(String& summaryOut);
bool runSerialTest(String& summaryOut);
bool runRfidTest(String& summaryOut);
bool runInternetAndFirebaseTest(String& summaryOut);
bool runAllComponentsTest(String& summaryOut);
void runLedColorTest();

// Maximum number of offline log events buffered in persistent ROM (NVS)
const uint16_t MAX_OFFLINE_LOGS = 20;

// Temporarily stores an unsent Firestore log event in ROM if Wi-Fi drops or upload fails
bool saveOfflineLogToROM(const FirestoreLogEvent& event) {
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t count = offlineLogsPrefs.getUShort("count", 0);
  if (count >= MAX_OFFLINE_LOGS) {
    Serial.println(F("[OFFLINE-ROM] Warning: ROM offline log buffer full. Overwriting oldest log."));
    for (uint16_t i = 1; i < count; i++) {
      String srcKey = "l_" + String(i);
      String dstKey = "l_" + String(i - 1);
      FirestoreLogEvent temp;
      if (offlineLogsPrefs.getBytes(srcKey.c_str(), &temp, sizeof(temp)) == sizeof(temp)) {
        offlineLogsPrefs.putBytes(dstKey.c_str(), &temp, sizeof(temp));
      }
    }
    count = MAX_OFFLINE_LOGS - 1;
  }

  String key = "l_" + String(count);
  size_t written = offlineLogsPrefs.putBytes(key.c_str(), &event, sizeof(FirestoreLogEvent));
  bool success = false;
  if (written == sizeof(FirestoreLogEvent)) {
    offlineLogsPrefs.putUShort("count", count + 1);
    success = true;
  }
  xSemaphoreGive(nvsMutex);

  if (success) {
    Serial.print(F("[OFFLINE-ROM] Event cached in ROM (Pending offline logs: "));
    Serial.print(count + 1);
    Serial.print(F("). Doc ID: '"));
    Serial.print(event.docId);
    Serial.println(F("'"));
    return true;
  }
  Serial.println(F("[OFFLINE-ROM] ERROR: Failed to write log event to ROM!"));
  return false;
}

// Background sync: Drains and uploads buffered offline logs from ROM to Firestore upon Wi-Fi reconnection
void flushOfflineLogsFromROM() {
  if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
    return;
  }

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t count = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);
  if (count == 0) {
    return;
  }

  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[OFFLINE-ROM] Network link active. Synchronizing "));
  Serial.print(count);
  Serial.println(F(" offline log(s) from ROM to Firestore..."));

  uint16_t syncedCount = 0;

  for (uint16_t i = 0; i < count; i++) {
    if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
      Serial.println(F("[OFFLINE-ROM] Wi-Fi lost during flush. Retaining remaining in ROM."));
      break;
    }

    String key = "l_" + String(i);
    FirestoreLogEvent offEvent;
    xSemaphoreTake(nvsMutex, portMAX_DELAY);
    size_t readLen = offlineLogsPrefs.getBytes(key.c_str(), &offEvent, sizeof(offEvent));
    xSemaphoreGive(nvsMutex);

    if (readLen != sizeof(offEvent)) {
      Serial.print(F("[OFFLINE-ROM] Invalid ROM entry at index "));
      Serial.print(i);
      Serial.println(F(". Removing."));
      xSemaphoreTake(nvsMutex, portMAX_DELAY);
      offlineLogsPrefs.remove(key.c_str());
      xSemaphoreGive(nvsMutex);
      syncedCount++;
      continue;
    }

    FirebaseJson content;
    buildFirestoreLogPayload(offEvent, content);

    const char* offTargetCol = resolveLogCollection(offEvent.collectionPath, offEvent.eventType);
    ensureLibraryLogsParentDoc();

    Serial.print(F("[OFFLINE-ROM] Uploading pending log to '"));
    Serial.print(offTargetCol);
    Serial.print(F("' (Doc ID: '"));
    Serial.print(offEvent.docId);
    Serial.println(F("')..."));

    bool success = Firebase.Firestore.createDocument(&fbdo, FIREBASE_PROJECT_ID, "", offTargetCol, offEvent.docId, content.raw(), "");
    int httpCode = fbdo.httpCode();
    String errorReason = (!success || httpCode != 200) ? fbdo.errorReason() : "";

    if (success && httpCode == 200) {
      Serial.print(F("[OFFLINE-ROM] Document sync SUCCESS! Doc ID: '"));
      Serial.print(offEvent.docId);
      Serial.println(F("'. Deleted from ROM."));
      xSemaphoreTake(nvsMutex, portMAX_DELAY);
      offlineLogsPrefs.remove(key.c_str());
      xSemaphoreGive(nvsMutex);
      syncedCount++;
    } else {
      Serial.print(F("[OFFLINE-ROM] Document sync FAILED! HTTP: "));
      Serial.print(httpCode);
      Serial.print(F(" | Reason: "));
      Serial.println(errorReason);
      fbdo.clear();
      if (httpCode == 409 || httpCode == 400) {
        Serial.println(F(" (Already exists or invalid doc; dropping from ROM queue to unblock newer logs.)"));
        xSemaphoreTake(nvsMutex, portMAX_DELAY);
        offlineLogsPrefs.remove(key.c_str());
        xSemaphoreGive(nvsMutex);
        syncedCount++;
      } else {
        Serial.println(F(". Stopping flush for next retry."));
        break;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }

  if (syncedCount > 0) {
    uint16_t remaining = (count >= syncedCount) ? (count - syncedCount) : 0;
    xSemaphoreTake(nvsMutex, portMAX_DELAY);
    if (remaining > 0) {
      for (uint16_t i = 0; i < remaining; i++) {
        String srcKey = "l_" + String(i + syncedCount);
        String dstKey = "l_" + String(i);
        FirestoreLogEvent temp;
        if (offlineLogsPrefs.getBytes(srcKey.c_str(), &temp, sizeof(temp)) == sizeof(temp)) {
          offlineLogsPrefs.putBytes(dstKey.c_str(), &temp, sizeof(temp));
          offlineLogsPrefs.remove(srcKey.c_str());
        }
      }
    }
    offlineLogsPrefs.putUShort("count", remaining);
    xSemaphoreGive(nvsMutex);
    Serial.print(F("[OFFLINE-ROM] Flush progress: "));
    Serial.print(syncedCount);
    Serial.print(F(" synced, "));
    Serial.print(remaining);
    Serial.println(F(" remaining in ROM."));
  }
  Serial.println(F("---------------------------------------------------"));
}

// FreeRTOS Background Task running on Core 0 to handle Wi-Fi, Firestore sync & 20s roster polling
void firestoreSyncTask(void* pvParameters) {
  Serial.println(F("[FIREBASE] Background Firestore sync worker task started on Core 0"));

  // 1. Proactive Wi-Fi connection loop (waits for Core 1 Wi-Fi provisioning controller)
  while (WiFi.status() != WL_CONNECTED || WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
    vTaskDelay(pdMS_TO_TICKS(500));
  }

  Serial.print(F("[WIFI]     Connected! IP: "));
  Serial.print(WiFi.localIP());
  Serial.print(F(" | RSSI: "));
  Serial.print(WiFi.RSSI());
  Serial.println(F(" dBm"));

  // 2. Ensure NTP system clock is valid before authenticating with Google/Firebase
  // (BearSSL requires valid system time to verify SSL certificates, otherwise auth fails)
  Serial.println(F("[TIME]     Waiting for NTP system clock synchronization..."));
  time_t now = time(nullptr);
  unsigned long ntpStart = millis();
  while (now < 1700000000 && (millis() - ntpStart < 8000)) {
    vTaskDelay(pdMS_TO_TICKS(200));
    now = time(nullptr);
  }

  if (now >= 1700000000) {
    char timeStr[32];
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
    Serial.print(F("[TIME]     NTP Clock synchronized successfully: "));
    Serial.println(timeStr);
  } else {
    Serial.println(F("[TIME]     WARN: NTP sync timed out. Proceeding with caution."));
  }

  // 3. Configure and initialize Firebase Authentication
  Serial.println(F("[FIREBASE] Configuring Email/Password Authentication..."));
  config.api_key = FIREBASE_API_KEY;
  auth.user.email = FIREBASE_USER_EMAIL;
  auth.user.password = FIREBASE_USER_PASSWORD;
  config.token_status_callback = tokenStatusCallback;

  // Extended Network Timeouts (optimized for mobile hotspots & high-latency cellular links)
  config.timeout.serverResponse = 30 * 1000;   // 30 seconds response read timeout (prevents -6 timeout on slow mobile hotspots)
  config.timeout.socketConnection = 25 * 1000; // 25 seconds socket connection & SSL handshake timeout
  config.timeout.wifiReconnect = 5 * 1000;

  Firebase.reconnectNetwork(true);
  fbdo.setResponseSize(8192);

  Firebase.begin(&config, &auth);
  Serial.print(F("[FIREBASE] Client library initialized for: "));
  Serial.println(FIREBASE_USER_EMAIL);

  // 4. Wait up to 10 seconds for initial Firebase token ready state
  Serial.println(F("[FIREBASE] Waiting for authentication token to become ready..."));
  unsigned long authStart = millis();
  while (!Firebase.ready() && (millis() - authStart < 10000)) {
    vTaskDelay(pdMS_TO_TICKS(200));
  }
  if (Firebase.ready()) {
    firebaseReadyState = true;
    Serial.println(F("[FIREBASE] Authentication SUCCESS! Client is ready for Firestore operations."));
  } else {
    firebaseReadyState = false;
    Serial.println(F("[FIREBASE] WARN: Firebase not ready yet after initial window. Will keep refreshing in loop."));
  }

  FirestoreLogEvent event;
  bool initialSyncDone = false;
  unsigned long lastRosterCheckTime = 0;
  unsigned long lastOfflineFlushTime = 0;
  const unsigned long ROSTER_CHECK_INTERVAL_MS = 20000;   // Auto-sync students & books from Firestore to ROM every 20s
  const unsigned long OFFLINE_FLUSH_INTERVAL_MS = 15000;  // Flush offline ROM logs every 15 seconds
  static const unsigned long syncCountdownMarks[] = { 18, 15, 13, 8, 5, 4, 3, 2, 1 };
  const size_t NUM_SYNC_COUNTDOWN_MARKS = sizeof(syncCountdownMarks) / sizeof(syncCountdownMarks[0]);
  size_t nextSyncMarkIdx = 0;

  // Infinite processing loop on Core 0
  for (;;) {
    // A. Wait cleanly while Wi-Fi STA is disconnected or obtaining IP (reconnection is managed on Core 1 / WiFi driver)
    if (WiFi.status() != WL_CONNECTED || WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
      firebaseReadyState = false;
      vTaskDelay(pdMS_TO_TICKS(captivePortalRunning ? 500 : 300));
      continue;
    }

    // B. Check if Firebase is ready (only called on Core 0 to avoid cross-core token/session races)
    bool fbReady = Firebase.ready();
    firebaseReadyState = fbReady;

    if (fbReady) {
      // Boot-Time Synchronization (executed once upon boot: students, books & switches)
      if (!initialSyncDone) {
        Serial.println(F("[AUTH-SYNC] Executing Boot-Time Students, Books & Switches Synchronization..."));
        bool sOk = syncStudentsFromCloud();
        vTaskDelay(pdMS_TO_TICKS(500));
        bool bOk = syncBooksFromCloud();
        vTaskDelay(pdMS_TO_TICKS(500));
        bool swOk = syncSwitchesFromCloud();
        initialSyncDone = sOk && bOk && swOk;
        if (initialSyncDone) {
          lastRosterCheckTime = millis();
          sharedLastRosterCheckMs = lastRosterCheckTime;
          sharedInitialSyncDone = true;
          nextSyncMarkIdx = 0;
          Serial.println(F("[AUTH-SYNC] Boot-Time Synchronization (all 3 collections) completed successfully."));
        } else {
          static int syncAttempts = 0;
          syncAttempts++;
          if (syncAttempts >= 3) {
            Serial.println(F("[AUTH-SYNC] Max initial sync attempts reached. Retaining existing local NVS cache."));
            initialSyncDone = true; // Fallback to local NVS cache so normal operation is not blocked
            lastRosterCheckTime = millis();
            sharedLastRosterCheckMs = lastRosterCheckTime;
            sharedInitialSyncDone = true;
            nextSyncMarkIdx = 0;
          } else {
            vTaskDelay(pdMS_TO_TICKS(2000));
          }
        }
      }

      // Flush any offline logs buffered in ROM (every 15 seconds, or immediately on 'flushpending')
      if (triggerFlushOfflineLogs || (millis() - lastOfflineFlushTime >= OFFLINE_FLUSH_INTERVAL_MS)) {
        bool manualFlush = triggerFlushOfflineLogs;
        triggerFlushOfflineLogs = false;
        lastOfflineFlushTime = millis();
        if (manualFlush) {
          Serial.println(F("[FLUSH]    Immediate pending flush requested! Draining offline logs & queues..."));
        }
        flushOfflineLogsFromROM();
      }

      // Manual On-Demand Cloud Sync Trigger (Triggered via Serial command "upt", "upts", "uptb", "uptsw")
      if (triggerSyncStudents || triggerSyncBooks || triggerSyncSwitches) {
        bool syncAll = triggerSyncStudents && triggerSyncBooks && triggerSyncSwitches;
        bool doStudents = triggerSyncStudents;
        bool doBooks = triggerSyncBooks;
        bool doSwitches = triggerSyncSwitches;
        triggerSyncStudents = false;
        triggerSyncBooks = false;
        triggerSyncSwitches = false;
        systemRestMode = false;
        lastRosterCheckTime = millis();
        sharedLastRosterCheckMs = lastRosterCheckTime;
        nextSyncMarkIdx = 0;
        Serial.println(F("---------------------------------------------------"));
        if (syncAll) {
          Serial.println(F("[MANUAL-SYNC] On-demand sync ('upt'): students, books & switches initiated..."));
        } else if (doStudents && !doBooks && !doSwitches) {
          Serial.println(F("[MANUAL-SYNC] On-demand sync ('upts'): students roster initiated..."));
        } else if (doBooks && !doStudents && !doSwitches) {
          Serial.println(F("[MANUAL-SYNC] On-demand sync ('uptb'): book catalog initiated..."));
        } else if (doSwitches && !doStudents && !doBooks) {
          Serial.println(F("[MANUAL-SYNC] On-demand sync ('uptsw'): switches_connection initiated..."));
        } else {
          Serial.println(F("[MANUAL-SYNC] On-demand sync initiated for requested collections..."));
        }
        flushOfflineLogsFromROM();
        bool sDiff = false;
        if (doStudents) {
          compareAndSyncRoster(false /* periodic */, sDiff);
          vTaskDelay(pdMS_TO_TICKS(500));
        }
        bool bDiff = false;
        if (doBooks) {
          compareAndSyncBooks(false /* periodic */, bDiff);
          vTaskDelay(pdMS_TO_TICKS(500));
        }
        bool swDiff = false;
        if (doSwitches) {
          compareAndSyncSwitches(false /* periodic */, swDiff);
          vTaskDelay(pdMS_TO_TICKS(500));
        }
        initialSyncDone = true;
        sharedInitialSyncDone = true;
        if (sDiff || bDiff || swDiff) {
          cloudDataUpdated = true;
        } else {
          Serial.println(F("[MANUAL-SYNC] Sync complete: Local ROM is fully up-to-date with Firestore."));
        }
        Serial.println(F("---------------------------------------------------"));
      }

      // Clean Reset & Sync Trigger (Triggered via Serial command "clrupt", "clrupts", "clruptb", "clruptsw")
      if (triggerCleanSyncStudents || triggerCleanSyncBooks || triggerCleanSyncSwitches) {
        bool cleanAll = triggerCleanSyncStudents && triggerCleanSyncBooks && triggerCleanSyncSwitches;
        bool doStudents = triggerCleanSyncStudents;
        bool doBooks = triggerCleanSyncBooks;
        bool doSwitches = triggerCleanSyncSwitches;
        triggerCleanSyncStudents = false;
        triggerCleanSyncBooks = false;
        triggerCleanSyncSwitches = false;
        systemRestMode = false;
        lastRosterCheckTime = millis();
        sharedLastRosterCheckMs = lastRosterCheckTime;
        nextSyncMarkIdx = 0;
        Serial.println(F("---------------------------------------------------"));
        if (cleanAll) {
          Serial.println(F("[CLRUPT]    Downloading fresh students, books & switches from Firestore..."));
        } else if (doStudents && !doBooks && !doSwitches) {
          Serial.println(F("[CLRUPTS]   Downloading fresh student roster from Firestore..."));
        } else if (doBooks && !doStudents && !doSwitches) {
          Serial.println(F("[CLRUPTB]   Downloading fresh book catalog from Firestore..."));
        } else if (doSwitches && !doStudents && !doBooks) {
          Serial.println(F("[CLRUPTSW]  Downloading fresh switches_connection from Firestore..."));
        } else {
          Serial.println(F("[CLRUPT]    Downloading fresh requested collections from Firestore..."));
        }
        bool unusedDiff = false;
        bool sOk = true;
        if (doStudents) {
          sOk = compareAndSyncRoster(true /* suppress restart countdown */, unusedDiff);
          vTaskDelay(pdMS_TO_TICKS(500));
        }
        bool bOk = true;
        if (doBooks) {
          bOk = compareAndSyncBooks(true /* suppress restart countdown */, unusedDiff);
          vTaskDelay(pdMS_TO_TICKS(500));
        }
        bool swOk = true;
        if (doSwitches) {
          swOk = compareAndSyncSwitches(true /* suppress restart countdown */, unusedDiff);
          vTaskDelay(pdMS_TO_TICKS(500));
        }
        initialSyncDone = true;
        sharedInitialSyncDone = true;
        if (sOk && bOk && swOk) {
          Serial.println(F("[CLRUPT]    Fresh download complete and cached in ROM!"));
          cleanSyncFinished = true;
        } else {
          Serial.println(F("[CLRUPT]    ERROR: Failed to fetch documents from Firestore. Check Wi-Fi / Firebase."));
          cleanSyncFailed = true;
        }
        Serial.println(F("---------------------------------------------------"));
      }

      // Immediate Post-Round Sync Trigger (Triggered after completing a student + book round)
      // Only runs after any pending queued transaction logs have finished uploading!
      if (initialSyncDone && triggerPostRoundSync) {
        if (uxQueueMessagesWaiting(firestoreQueue) == 0) {
          triggerPostRoundSync = false;
          lastRosterCheckTime = millis();
          sharedLastRosterCheckMs = lastRosterCheckTime;
          nextSyncMarkIdx = 0;
          Serial.println(F("---------------------------------------------------"));
          Serial.println(F("[AUTH-SYNC] Completed one full book round! Running background cloud sync..."));
          vTaskDelay(pdMS_TO_TICKS(500));
          bool studentDiff = false;
          compareAndSyncRoster(false /* periodic */, studentDiff);
          vTaskDelay(pdMS_TO_TICKS(500));
          bool bookDiff = false;
          compareAndSyncBooks(false /* periodic */, bookDiff);
          vTaskDelay(pdMS_TO_TICKS(500));
          if (studentDiff || bookDiff) {
            cloudDataUpdated = true;
          }
          Serial.println(F("---------------------------------------------------"));
        }
      }

      // Periodic 20-second diff sync (skipped during active patron interaction or queue load):
      //   - Odd cycles (1st, 3rd, 5th, ...): Students + Books + Switches (ALL 3)
      //   - Even cycles (2nd, 4th, 6th, ...): Students + Books ONLY
      if (!systemRestMode && initialSyncDone && currentState == WAITING_FOR_STUDENT &&
          uxQueueMessagesWaiting(firestoreQueue) == 0 && uxQueueMessagesWaiting(commandLogQueue) == 0) {
        unsigned long elapsedSinceSyncMs = millis() - lastRosterCheckTime;
        bool nextIncludesSwitches = (((sharedPeriodicSyncCycle + 1UL) % 2UL) == 1UL);
        if (elapsedSinceSyncMs < ROSTER_CHECK_INTERVAL_MS) {
          unsigned long remSec = (ROSTER_CHECK_INTERVAL_MS - elapsedSinceSyncMs + 999UL) / 1000UL;
          if (nextSyncMarkIdx < NUM_SYNC_COUNTDOWN_MARKS && remSec <= syncCountdownMarks[nextSyncMarkIdx]) {
            unsigned long markSec = syncCountdownMarks[nextSyncMarkIdx];
            nextSyncMarkIdx++;
            // Advance past any skipped marks if a blocking upload took >1s
            while (nextSyncMarkIdx < NUM_SYNC_COUNTDOWN_MARKS && remSec <= syncCountdownMarks[nextSyncMarkIdx]) {
              markSec = syncCountdownMarks[nextSyncMarkIdx];
              nextSyncMarkIdx++;
            }
            Serial.print(nextIncludesSwitches
                             ? F("[ROM-SYNC] Updating Student, Book & Switch ROM in ")
                             : F("[ROM-SYNC] Updating Student & Book ROM in "));
            Serial.print(markSec);
            Serial.println(F("s..."));
          }
        } else {
          lastRosterCheckTime = millis();
          sharedLastRosterCheckMs = lastRosterCheckTime;
          nextSyncMarkIdx = 0;
          sharedPeriodicSyncCycle = sharedPeriodicSyncCycle + 1UL;
          uint32_t curCycle = sharedPeriodicSyncCycle;
          bool syncSwitchesThisCycle = ((curCycle % 2UL) == 1UL);

          Serial.print(F("[ROM-SYNC] Auto-sync cycle #"));
          Serial.print(curCycle);
          Serial.println(syncSwitchesThisCycle
                             ? F(" (All 3: student_names, book_names, switches_connection)")
                             : F(" (2 only: student_names, book_names; switches skipped this cycle)"));

          Serial.println(F("[AUTH-SYNC] 20s idle interval elapsed. Checking Firestore 'student_names' vs ROM..."));
          bool studentDiff = false;
          compareAndSyncRoster(false /* periodic */, studentDiff);
          vTaskDelay(pdMS_TO_TICKS(500));

          Serial.println(F("[BOOK-SYNC] 20s idle interval elapsed. Checking Firestore 'book_names' vs ROM..."));
          bool bookDiff = false;
          compareAndSyncBooks(false /* periodic */, bookDiff);
          vTaskDelay(pdMS_TO_TICKS(500));

          bool switchDiff = false;
          if (syncSwitchesThisCycle) {
            Serial.println(F("[SWITCH-SYNC] Alternate 20s sync cycle. Checking Firestore 'switches_connection' vs ROM..."));
            compareAndSyncSwitches(false /* periodic */, switchDiff);
            vTaskDelay(pdMS_TO_TICKS(500));
          }

          if (studentDiff || bookDiff || switchDiff) {
            cloudDataUpdated = true;
          }
          lastRosterCheckTime = millis();
          sharedLastRosterCheckMs = lastRosterCheckTime;
          nextSyncMarkIdx = 0;
        }
      }
    }

    // 2. Dequeue and process incoming log events (waiting up to 100ms)
    if (xQueueReceive(firestoreQueue, &event, pdMS_TO_TICKS(100)) == pdTRUE) {
      Serial.println(F("---------------------------------------------------"));
      Serial.print(F("[FIREBASE] Processing queued event: "));
      Serial.println(event.eventType);

      bool sent = false;
      if (WiFi.status() == WL_CONNECTED && Firebase.ready()) {
        // Construct Firestore Document JSON using shared schema builder
        FirebaseJson content;
        buildFirestoreLogPayload(event, content);

        const char* onlineTargetCol = resolveLogCollection(event.collectionPath, event.eventType);
        ensureLibraryLogsParentDoc();

        Serial.print(F("[FIREBASE] Target Collection: '"));
        Serial.print(onlineTargetCol);
        Serial.print(F("' | Custom Doc ID (Time formatted): '"));
        Serial.print(event.docId);
        Serial.println(F("'"));
        Serial.print(F("[FIREBASE] Document JSON Payload: "));
        Serial.println(content.raw());

        if (Firebase.Firestore.createDocument(&fbdo, FIREBASE_PROJECT_ID, "", onlineTargetCol, event.docId, content.raw(), "")) {
          if (fbdo.httpCode() == 200) {
            sent = true;
            Serial.print(F("[FIREBASE] Document sync SUCCESS! HTTP Code: "));
            Serial.println(fbdo.httpCode());
            Serial.print(F("[FIREBASE] Server Response: "));
            Serial.println(fbdo.payload());
            vTaskDelay(pdMS_TO_TICKS(150));
          }
        }
        if (!sent) {
          Serial.print(F("[FIREBASE] Document sync FAILED! HTTP Code: "));
          Serial.print(fbdo.httpCode());
          Serial.print(F(" | Reason: "));
          Serial.println(fbdo.errorReason());
          fbdo.clear();
          vTaskDelay(pdMS_TO_TICKS(1000));
        }
      } else {
        Serial.println(F("[FIREBASE] Network offline or Firebase not ready."));
      }

      // If document could not be synced immediately, store in ROM for background retry
      if (!sent) {
        Serial.println(F("[FIREBASE] Storing unsent event in ROM for background retry..."));
        saveOfflineLogToROM(event);
      }
      Serial.println(F("---------------------------------------------------"));
    }

    // 3. Dequeue and process incoming command audit logs for 'commands-log' collection
    CommandLogItem* cmdEvent = nullptr;
    if (xQueueReceive(commandLogQueue, &cmdEvent, 0) == pdTRUE && cmdEvent != nullptr) {
      if (WiFi.status() == WL_CONNECTED && Firebase.ready()) {
        FirebaseJson cmdContent;
        cmdContent.set("fields/command/stringValue", cmdEvent->command);
        cmdContent.set("fields/timestamp/stringValue", cmdEvent->timestamp);
        cmdContent.set("fields/docId/stringValue", cmdEvent->docId);
        cmdContent.set("fields/stateBefore/stringValue", cmdEvent->stateBefore);
        cmdContent.set("fields/actionSummary/stringValue", cmdEvent->actionSummary);
        cmdContent.set("fields/serialOutput/stringValue", cmdEvent->serialOutput);
        cmdContent.set("fields/stateAfter/stringValue", cmdEvent->stateAfter);
        cmdContent.set("fields/executionStatus/stringValue", cmdEvent->executionStatus);
        cmdContent.set("fields/systemMode/stringValue", cmdEvent->systemMode);
        cmdContent.set("fields/freeHeapBefore/integerValue", String(cmdEvent->freeHeapBefore));
        cmdContent.set("fields/freeHeapAfter/integerValue", String(cmdEvent->freeHeapAfter));

        Serial.println(F("---------------------------------------------------"));
        Serial.print(F("[COMMANDS-LOG] Target Collection: '"));
        Serial.print(FIRESTORE_COMMANDS_COLLECTION);
        Serial.print(F("' | Custom Doc ID (Time formatted): '"));
        Serial.print(cmdEvent->docId);
        Serial.println(F("'"));
        Serial.print(F("[COMMANDS-LOG] Command: '"));
        Serial.print(cmdEvent->command);
        Serial.print(F("' | Status: "));
        Serial.println(cmdEvent->executionStatus);

        bool cmdOk = Firebase.Firestore.createDocument(&fbdo, FIREBASE_PROJECT_ID, "", FIRESTORE_COMMANDS_COLLECTION, cmdEvent->docId.c_str(), cmdContent.raw(), "");
        int cmdHttpCode = fbdo.httpCode();
        if (cmdOk && cmdHttpCode == 200) {
          Serial.print(F("[COMMANDS-LOG] Document sync SUCCESS! HTTP Code: "));
          Serial.println(cmdHttpCode);
          delete cmdEvent;
          vTaskDelay(pdMS_TO_TICKS(150));
        } else {
          Serial.print(F("[COMMANDS-LOG] Document sync FAILED! HTTP Code: "));
          Serial.print(cmdHttpCode);
          Serial.print(F(" | Reason: "));
          Serial.println(fbdo.errorReason());
          fbdo.clear();
          bool buffered = false;
          if (pendingCmdMutex != NULL) xSemaphoreTake(pendingCmdMutex, portMAX_DELAY);
          if (pendingCommandLogs.size() < 10) {
            pendingCommandLogs.push_back(cmdEvent);
            buffered = true;
          }
          if (pendingCmdMutex != NULL) xSemaphoreGive(pendingCmdMutex);
          if (buffered) {
            Serial.print(F("[COMMANDS-LOG] Stored '"));
            Serial.print(cmdEvent->command);
            Serial.println(F("' log in memory for background retry upon reconnect."));
          } else {
            Serial.println(F("[COMMANDS-LOG] WARN: Pending buffer full. Dropping command log."));
            delete cmdEvent;
          }
          vTaskDelay(pdMS_TO_TICKS(1000));
        }
        Serial.println(F("---------------------------------------------------"));
      } else {
        bool buffered = false;
        if (pendingCmdMutex != NULL) xSemaphoreTake(pendingCmdMutex, portMAX_DELAY);
        if (pendingCommandLogs.size() < 10) {
          pendingCommandLogs.push_back(cmdEvent);
          buffered = true;
        }
        if (pendingCmdMutex != NULL) xSemaphoreGive(pendingCmdMutex);
        if (buffered) {
          Serial.print(F("[COMMANDS-LOG] Network link offline. Buffered '"));
          Serial.print(cmdEvent->command);
          Serial.println(F("' log in memory for background retry upon reconnect."));
        } else {
          Serial.println(F("[COMMANDS-LOG] WARN: Pending buffer full. Dropping command log."));
          delete cmdEvent;
        }
      }
    }

    // Flush any pending command logs buffered during offline state
    CommandLogItem* pendingItem = nullptr;
    if (WiFi.status() == WL_CONNECTED && Firebase.ready()) {
      if (pendingCmdMutex != NULL) xSemaphoreTake(pendingCmdMutex, portMAX_DELAY);
      if (!pendingCommandLogs.empty()) {
        pendingItem = pendingCommandLogs.front();
        pendingCommandLogs.erase(pendingCommandLogs.begin());
      }
      if (pendingCmdMutex != NULL) xSemaphoreGive(pendingCmdMutex);
    }
    if (pendingItem != nullptr) {
      FirebaseJson cmdContent;
      cmdContent.set("fields/command/stringValue", pendingItem->command);
      cmdContent.set("fields/timestamp/stringValue", pendingItem->timestamp);
      cmdContent.set("fields/docId/stringValue", pendingItem->docId);
      cmdContent.set("fields/stateBefore/stringValue", pendingItem->stateBefore);
      cmdContent.set("fields/actionSummary/stringValue", pendingItem->actionSummary);
      cmdContent.set("fields/serialOutput/stringValue", pendingItem->serialOutput);
      cmdContent.set("fields/stateAfter/stringValue", pendingItem->stateAfter);
      cmdContent.set("fields/executionStatus/stringValue", pendingItem->executionStatus);
      cmdContent.set("fields/systemMode/stringValue", pendingItem->systemMode);
      cmdContent.set("fields/freeHeapBefore/integerValue", String(pendingItem->freeHeapBefore));
      cmdContent.set("fields/freeHeapAfter/integerValue", String(pendingItem->freeHeapAfter));

      Serial.print(F("[COMMANDS-LOG] Uploading buffered command log (Doc ID: '"));
      Serial.print(pendingItem->docId);
      Serial.println(F("')..."));

      bool pOk = Firebase.Firestore.createDocument(&fbdo, FIREBASE_PROJECT_ID, "", FIRESTORE_COMMANDS_COLLECTION, pendingItem->docId.c_str(), cmdContent.raw(), "");
      int pCode = fbdo.httpCode();
      if (pOk && pCode == 200) {
        Serial.print(F("[COMMANDS-LOG] Buffered sync SUCCESS! Doc ID: '"));
        Serial.print(pendingItem->docId);
        Serial.println(F("'"));
        delete pendingItem;
        vTaskDelay(pdMS_TO_TICKS(150));
      } else {
        Serial.print(F("[COMMANDS-LOG] Buffered sync FAILED! HTTP: "));
        Serial.print(pCode);
        Serial.print(F(" | Reason: "));
        Serial.println(fbdo.errorReason());
        fbdo.clear();
        if (pendingCmdMutex != NULL) xSemaphoreTake(pendingCmdMutex, portMAX_DELAY);
        pendingCommandLogs.insert(pendingCommandLogs.begin(), pendingItem);
        if (pendingCmdMutex != NULL) xSemaphoreGive(pendingCmdMutex);
        vTaskDelay(pdMS_TO_TICKS(2000));
      }
    }

    // Yield control to FreeRTOS watchdog & background token refresh
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// Wi-Fi Event Handler for detailed Serial diagnostic logging
void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_START:
      Serial.println(F("[WIFI]     Station mode started"));
      break;
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      Serial.print(F("[WIFI]     Connected to AP: \""));
      Serial.print(WiFi.SSID());
      Serial.println(F("\""));
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP: {
      char logBuf[96];
      IPAddress ip = WiFi.localIP();
      snprintf(logBuf, sizeof(logBuf), "Connected to %.32s @ %u.%u.%u.%u",
               WiFi.SSID().c_str(), ip[0], ip[1], ip[2], ip[3]);
      Serial.print(F("[WIFI]     IP Address obtained: "));
      Serial.print(ip);
      Serial.print(F(" | RSSI: "));
      Serial.print(WiFi.RSSI());
      Serial.println(F(" dBm"));
      addDashboardLog("CLOUD", "WIFI", logBuf);
      break;
    }
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED: {
      char logBuf[72];
      uint8_t reason = info.wifi_sta_disconnected.reason;
      snprintf(logBuf, sizeof(logBuf), "Disconnected from Wi-Fi (reason=%u); auto-reconnecting", (unsigned int)reason);
      Serial.print(F("[WIFI]     Disconnected from Wi-Fi! Reason code: "));
      Serial.print(reason);
      Serial.println(F(" (Auto-reconnecting in background...)"));
      addDashboardLog("CLOUD", "WIFI", logBuf);
      break;
    }
    case ARDUINO_EVENT_WIFI_AP_START:
      Serial.println(F("[PORTAL]   Captive Portal SoftAP started: 'ShelfSense-Setup'"));
      break;
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
      Serial.println(F("[PORTAL]   Phone / Client device connected to 'ShelfSense-Setup' hotspot!"));
      break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
      Serial.println(F("[PORTAL]   Phone / Client device disconnected from 'ShelfSense-Setup' hotspot."));
      break;
    default:
      break;
  }
}

// =========================================================================================
// SECTION 7: HARDWARE FEEDBACK & LCD DISPLAY HELPERS
// =========================================================================================

// Wakes LCD backlight and resets the 5-minute user activity sleep timer
void wakeLcdBacklight() {
  lastUserActivityTime = millis();
  if (!lcdBacklightOn) {
    lcd.backlight();
    lcdBacklightOn = true;
  }
}

// Writes a single 16-character space-padded row directly (avoids fragile 0x01 lcd.clear busy timing)
void lcdWriteRowPadded(uint8_t row, const char* text) {
  char buf[17];
  const char* src = (text != nullptr) ? text : "";
  snprintf(buf, sizeof(buf), "%-16.16s", src);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

// Writes both 16x2 rows cleanly and keeps HD44780 display/backlight active on I2C
void lcdWriteScreen16x2(const char* line1, const char* line2) {
  if (!cachedLcdI2cOk) return;
  lcd.display();
  lcdWriteRowPadded(0, line1);
  lcdWriteRowPadded(1, line2);
}

// Displays a message on the LCD and mirrors it to the Serial Monitor
void showMessage(const char* line1, const char* line2 = "") {
  wakeLcdBacklight();
  const char* safe1 = (line1 != nullptr) ? line1 : "";
  const char* safe2 = (line2 != nullptr) ? line2 : "";
  strncpy(lastLcdLine1, safe1, sizeof(lastLcdLine1) - 1);
  lastLcdLine1[sizeof(lastLcdLine1) - 1] = '\0';
  strncpy(lastLcdLine2, safe2, sizeof(lastLcdLine2) - 1);
  lastLcdLine2[sizeof(lastLcdLine2) - 1] = '\0';

  lcdWriteScreen16x2(safe1, safe2);

  Serial.print(F("[LCD]      Line 1: \""));
  Serial.print(safe1);
  Serial.print(F("\""));

  if (safe2[0] != '\0') {
    Serial.print(F(" | Line 2: \""));
    Serial.print(safe2);
    Serial.print(F("\""));
  }
  Serial.println();
}

// Scrolls line 1 smoothly from right to left so that the ENTIRE text is visible, regardless of length
void showMessageWithScroll(const char* line1, const char* line2 = "", int defaultSpeedMs = 180, int staticDurationMs = 2500) {
  wakeLcdBacklight();
  const char* safe1 = (line1 != nullptr) ? line1 : "";
  const char* safe2 = (line2 != nullptr) ? line2 : "";
  strncpy(lastLcdLine1, safe1, sizeof(lastLcdLine1) - 1);
  lastLcdLine1[sizeof(lastLcdLine1) - 1] = '\0';
  strncpy(lastLcdLine2, safe2, sizeof(lastLcdLine2) - 1);
  lastLcdLine2[sizeof(lastLcdLine2) - 1] = '\0';
  Serial.print(F("[LCD]      Line 1: \""));
  Serial.print(safe1);
  Serial.print(F("\""));
  if (safe2[0] != '\0') {
    Serial.print(F(" | Line 2: \""));
    Serial.print(safe2);
    Serial.print(F("\""));
  }
  Serial.println();

  lcd.display();
  lcdWriteRowPadded(1, safe2);

  size_t len1 = strlen(safe1);

  // If line 1 fits within 16 chars, simply display statically without scrolling
  if (len1 <= 16) {
    lcdWriteRowPadded(0, safe1);
    delay(staticDurationMs);
    return;
  }

  // Adaptive speed: comfortable readability for any length without excessive waiting
  int effectiveSpeed = defaultSpeedMs;
  if (len1 > 40) {
    effectiveSpeed = 150; // Smooth & responsive for extra long names (e.g. 50+ chars)
  } else if (len1 > 25) {
    effectiveSpeed = 180;
  } else {
    effectiveSpeed = 220;
  }

  // 1. Initial view pause so patron can comfortably read the beginning of the line
  char frame[17];
  strncpy(frame, safe1, 16);
  frame[16] = '\0';
  lcdWriteRowPadded(0, frame);
  delay(800);

  // 2. Scroll step-by-step from beginning until the very end of the text is reached
  int totalSteps = (int)len1 - 16;
  for (int step = 1; step <= totalSteps; step++) {
    strncpy(frame, safe1 + step, 16);
    frame[16] = '\0';
    lcdWriteRowPadded(0, frame);
    delay(effectiveSpeed);
  }

  // 3. Final pause on the last 16 characters so patron can read the end of their name
  delay(800);
}

// =========================================================================================
// WS2812B LED STRIP HELPERS
// =========================================================================================

// Red-channel calibration helper: scales Red to 75% so whites and mixed colors look balanced
uint32_t stripColor(uint8_t r, uint8_t g, uint8_t b) {
  uint8_t calibratedR = (uint8_t)(((uint16_t)r * 75) / 100);
  return strip.Color(calibratedR, g, b);
}

// Turns off all 60 LEDs on the WS2812B strip
void clearLedStrip() {
  activeLedZone = -1;
  strip.clear();
  strip.show();
}

// Maps a book's shelf & rack to a configured ShelfZone index
int findShelfZoneIndex(uint8_t shelf, uint8_t rack) {
  // 1. Exact match on both shelf and rack
  for (size_t i = 0; i < NUM_SHELF_ZONES; i++) {
    if (shelfZones[i].shelf == shelf && shelfZones[i].rack == rack) {
      return (int)i;
    }
  }
  // 2. Fallback: match by shelf number
  for (size_t i = 0; i < NUM_SHELF_ZONES; i++) {
    if (shelfZones[i].shelf == shelf) {
      Serial.print(F("[LED-STRIP] WARN: Exact Rack "));
      Serial.print(rack);
      Serial.print(F(" not mapped for Shelf "));
      Serial.print(shelf);
      Serial.print(F("; using Zone "));
      Serial.println(i + 1);
      return (int)i;
    }
  }
  // 3. Fallback: modulo zone mapping
  int fallbackIdx = (shelf > 0) ? (int)((shelf - 1) % NUM_SHELF_ZONES) : 0;
  Serial.print(F("[LED-STRIP] WARN: Unmapped Shelf "));
  Serial.print(shelf);
  Serial.print(F(" Rack "));
  Serial.print(rack);
  Serial.print(F("; falling back to Zone "));
  Serial.println(fallbackIdx + 1);
  return fallbackIdx;
}

// Lights up the specified ShelfZone (startLed..endLed) with the given calibrated color
void highlightShelfZone(int zoneIndex, uint32_t color, bool clearOthers) {
  if (clearOthers) {
    strip.clear();
  }
  if (zoneIndex >= 0 && zoneIndex < (int)NUM_SHELF_ZONES) {
    activeLedZone = zoneIndex;
    uint16_t startIdx = shelfZones[zoneIndex].startLed;
    uint16_t endIdx   = shelfZones[zoneIndex].endLed;
    if (endIdx >= NUM_LEDS) endIdx = NUM_LEDS - 1;
    for (uint16_t i = startIdx; i <= endIdx; i++) {
      strip.setPixelColor(i, color);
    }
  }
  strip.show();
}

// Displays book title + "Shelf:X  Rack:Y" on the 16x2 LCD (scrolls long titles once without lcd.clear glitch)
void displayBookLocationGuidance(const char* title, uint8_t shelf, uint8_t rack) {
  wakeLcdBacklight();
  char locationLine[24];
  snprintf(locationLine, sizeof(locationLine), "Shelf:%u  Rack:%u", (unsigned int)shelf, (unsigned int)rack);
  const char* safeTitle = (title != nullptr) ? title : "";
  strncpy(lastLcdLine1, safeTitle, sizeof(lastLcdLine1) - 1);
  lastLcdLine1[sizeof(lastLcdLine1) - 1] = '\0';
  strncpy(lastLcdLine2, locationLine, sizeof(lastLcdLine2) - 1);
  lastLcdLine2[sizeof(lastLcdLine2) - 1] = '\0';

  Serial.print(F("[LCD]      Book Title: \""));
  Serial.print(safeTitle);
  Serial.print(F("\" | Location: \""));
  Serial.print(locationLine);
  Serial.println(F("\""));

  lcd.display();
  lcdWriteRowPadded(1, locationLine);

  size_t titleLen = strlen(safeTitle);
  char frame[17];
  strncpy(frame, safeTitle, 16);
  frame[16] = '\0';
  lcdWriteRowPadded(0, frame);

  if (titleLen > 16) {
    int scrollSpeedMs = (titleLen > 45) ? 140 : ((titleLen > 25) ? 170 : 210);
    int totalSteps = (int)titleLen - 16;
    delay(600);
    for (int step = 1; step <= totalSteps; step++) {
      strncpy(frame, safeTitle + step, 16);
      frame[16] = '\0';
      lcdWriteRowPadded(0, frame);
      delay(scrollSpeedMs);
    }
    delay(500);
    strncpy(frame, safeTitle, 16);
    frame[16] = '\0';
    lcdWriteRowPadded(0, frame);
  }
}

// Restores the normal LCD screen after a hardware indicator test (LED / Buzzer / Strip)
void restoreLcdAfterTest() {
  if (currentState == WAITING_FOR_BOOK) {
    sessionStartTime = millis();
    lastSessionSecondLogged = 0;
    char waitLine1[32];
    if (activeStudentName[0] != '\0') {
      snprintf(waitLine1, sizeof(waitLine1), "Hi %.13s", activeStudentName);
    } else {
      snprintf(waitLine1, sizeof(waitLine1), "Student Ready   ");
    }
    showMessage(waitLine1, "Tap Book Tag... ");
  } else if (WiFi.status() != WL_CONNECTED && (captivePortalRunning || wifiConnectionFailedReported)) {
    showWiFiConnectionErrorLCD();
  } else {
    showMessage("Please Tap Your ", "Student ID Card ");
  }
}

// Prints a complete list of all Serial CLI commands and their descriptions (Serial only; no LCD)
void printAllCommandsHelp() {
  Serial.println();
  Serial.println(F("================================================================================"));
  Serial.println(F("                SHELFSENSE INTERACTIVE SERIAL COMMANDS ('com')                  "));
  Serial.println(F("================================================================================"));
  Serial.println(F("  HELP & DISCOVERY:"));
  Serial.println(F("    com          : List all available Serial CLI commands and describe each one."));
  Serial.println();
  Serial.println(F("  HARDWARE & CONNECTIVITY TESTS:"));
  Serial.println(F("    testall      : Test ALL devices & links (Green/Red LEDs, Buzzer, LED Strip,"));
  Serial.println(F("                   LCD I2C, RC522 RFID, Serial UART, Limit Switches, NVS, Wi-Fi)."));
  Serial.println(F("    testled      : Test both indicator LEDs (Green GPIO25 & Red GPIO26) [LCD ON]."));
  Serial.println(F("    testgreen    : Test Green indicator LED (GPIO25) only [LCD ON]."));
  Serial.println(F("                   (Aliases: 'testled green', 'test led green')"));
  Serial.println(F("    testred      : Test Red indicator LED (GPIO26) only [LCD ON]."));
  Serial.println(F("                   (Aliases: 'testled red', 'test led red')"));
  Serial.println(F("    teststrip    : Test 60-LED WS2812B strip colors & 4 shelf zones [LCD ON]."));
  Serial.println(F("    testbuzzer   : Test Active Buzzer (GPIO27) audio pulses [LCD ON]."));
  Serial.println(F("    testlcd      : Test 16x2 I2C LCD bus ACK (0x27/0x3F) & backlight [NO LCD]."));
  Serial.println(F("    testserial   : Test USB Serial Monitor UART (115200 baud) [NO LCD]."));
  Serial.println(F("    testrfid     : Test RC522 RFID SPI reader & antenna registers [NO LCD]."));
  Serial.println(F("    testswitches : Test 12 limit switch slots (24 series, active-LOW) [NO LCD]."));
  Serial.println(F("                   (Aliases: 'testswitch', 'switches')"));
  Serial.println(F("    testinternet : Test Wi-Fi, DNS, HTTPS TCP:443, NTP & Firebase [NO LCD]."));
  Serial.println(F("                   (Alias: 'testfirebase')"));
  Serial.println();
  Serial.println(F("  SYSTEM, TASK MANAGER & PENDING QUEUES:"));
  Serial.println(F("    all          : ESP32 Task Manager (Core 0/1 tasks, heap RAM, stack, ROM)."));
  Serial.println(F("    pending      : Show all pending background tasks, sync flags, queues & timers [NO LCD]."));
  Serial.println(F("                   (Aliases: 'pendingtasks', 'tasks')"));
  Serial.println(F("    pendinglogs  : Inspect all pending offline ROM logs & RAM upload queues [NO LCD]."));
  Serial.println(F("                   (Aliases: 'offlogs', 'queues')"));
  Serial.println(F("    flushpending : Immediately drain offline ROM logs, command queue & cloud sync [NO LCD]."));
  Serial.println(F("                   (Aliases: 'flush', 'runpending')"));
  Serial.println(F("    logsync      : Manually sync & upload pending logs to Firebase right now [NO LCD]."));
  Serial.println(F("                   (Alias: 'synclogs')"));
  Serial.println();
  Serial.println(F("  COMBINED ROM & CLOUD SYNC (STUDENTS + BOOKS + SWITCHES):"));
  Serial.println(F("    rom          : Inspect all NVS ROM data (students, books, switches, logs, RAM)."));
  Serial.println(F("    upt          : Trigger immediate Firestore sync for students, books, switches & logs."));
  Serial.println(F("    clr          : Clear all NVS ROM data (students, books, switches, logs) & enter REST mode."));
  Serial.println(F("    clrupt       : Clear all NVS ROM and pull fresh students, books & switches from Firestore."));
  Serial.println();
  Serial.println(F("  STUDENTS ONLY:"));
  Serial.println(F("    roms         : Inspect cached student roster in NVS ROM ('students')."));
  Serial.println(F("    upts         : Trigger immediate Firestore sync of 'student_names'."));
  Serial.println(F("    clrs         : Clear student roster from NVS ROM (keeps books, switches & logs)."));
  Serial.println(F("    clrupts      : Clear student ROM and pull fresh roster from Firestore."));
  Serial.println();
  Serial.println(F("  BOOKS ONLY:"));
  Serial.println(F("    romb         : Inspect cached book catalog in NVS ROM ('books')."));
  Serial.println(F("    uptb         : Trigger immediate Firestore sync of 'book_names'."));
  Serial.println(F("    clrb         : Clear book catalog from NVS ROM (keeps students, switches & logs)."));
  Serial.println(F("    clruptb      : Clear book ROM and pull fresh catalog from Firestore."));
  Serial.println();
  Serial.println(F("  SWITCHES ONLY ('switches_connection' — auto-syncs every 2nd cycle: 1st/3rd/5th...):"));
  Serial.println(F("    romsw        : Inspect cached switch connections in NVS ROM ('switches')."));
  Serial.println(F("                   (Aliases: 'romswitch', 'romswitches')"));
  Serial.println(F("    uptsw        : Trigger immediate Firestore sync of 'switches_connection'."));
  Serial.println(F("                   (Aliases: 'uptswitch', 'uptswitches')"));
  Serial.println(F("    clrsw        : Clear switch config from NVS ROM (keeps students, books & logs)."));
  Serial.println(F("                   (Aliases: 'clrswitch', 'clrswitches')"));
  Serial.println(F("    clruptsw     : Clear switch ROM and pull fresh 'switches_connection' from Firestore."));
  Serial.println(F("                   (Aliases: 'clruptswitch', 'clruptswitches')"));
  Serial.println();
  Serial.println(F("  WI-FI & CAPTIVE PORTAL:"));
  Serial.println(F("    wifi         : Inspect Wi-Fi connection, IP, RSSI & saved NVS credentials."));
  Serial.println(F("    portal       : Manually launch Captive Portal ('ShelfSense-Setup')."));
  Serial.println(F("    clrwifi      : Clear saved Wi-Fi credentials from ROM & launch Captive Portal."));
  Serial.println(F("--------------------------------------------------------------------------------"));
  Serial.println(F("  Note: Only buzzer, LED, and strip tests display on LCD. All commands are"));
  Serial.println(F("        logged to Serial Monitor and synced to Firestore 'commands-log'."));
  Serial.println(F("================================================================================"));
  Serial.println();
}

// Tests Green LED (GPIO 25) with LCD indicator feedback
bool runGreenLedTest(bool restoreLcd) {
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[TEST-LED] Testing GREEN LED on GPIO "));
  Serial.print(GREEN_LED_PIN);
  Serial.println(F("..."));
  showMessage("Testing Hardware", "Green LED (G25) ");

  pinMode(GREEN_LED_PIN, OUTPUT);
  for (int i = 0; i < 3; i++) {
    Serial.print(F("           -> Green LED Pulse "));
    Serial.print(i + 1);
    Serial.println(F("/3: HIGH"));
    digitalWrite(GREEN_LED_PIN, HIGH);
    delay(220);
    digitalWrite(GREEN_LED_PIN, LOW);
    delay(150);
  }
  digitalWrite(GREEN_LED_PIN, LOW);

  Serial.println(F("[TEST-LED] GREEN LED test PASS."));
  Serial.println(F("---------------------------------------------------"));
  if (restoreLcd) {
    restoreLcdAfterTest();
  }
  return true;
}

// Tests Red LED (GPIO 26) with LCD indicator feedback
bool runRedLedTest(bool restoreLcd) {
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[TEST-LED] Testing RED LED on GPIO "));
  Serial.print(RED_LED_PIN);
  Serial.println(F("..."));
  showMessage("Testing Hardware", "Red LED (GPIO26)");

  pinMode(RED_LED_PIN, OUTPUT);
  for (int i = 0; i < 3; i++) {
    Serial.print(F("           -> Red LED Pulse "));
    Serial.print(i + 1);
    Serial.println(F("/3: HIGH"));
    digitalWrite(RED_LED_PIN, HIGH);
    delay(220);
    digitalWrite(RED_LED_PIN, LOW);
    delay(150);
  }
  digitalWrite(RED_LED_PIN, LOW);

  Serial.println(F("[TEST-LED] RED LED test PASS."));
  Serial.println(F("---------------------------------------------------"));
  if (restoreLcd) {
    restoreLcdAfterTest();
  }
  return true;
}

// Tests both Green (GPIO 25) and Red (GPIO 26) indicator LEDs sequentially with LCD feedback
bool runIndicatorLedsTest(bool restoreLcd) {
  Serial.println(F("[TEST-LED] Running combined Indicator LED test (Green + Red)..."));
  bool gOk = runGreenLedTest(false);
  bool rOk = runRedLedTest(false);
  if (restoreLcd) {
    restoreLcdAfterTest();
  }
  return gOk && rOk;
}

// Tests Active Buzzer (GPIO 27) with LCD indicator feedback
bool runBuzzerTest(bool restoreLcd) {
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[TEST-BUZZER] Testing Active Buzzer on GPIO "));
  Serial.print(BUZZER_PIN);
  Serial.println(F("..."));
  showMessage("Testing Hardware", "Buzzer (GPIO27) ");

  pinMode(BUZZER_PIN, OUTPUT);
  const int durations[] = { 120, 120, 240 };
  for (int i = 0; i < 3; i++) {
    Serial.print(F("              -> Buzzer Beep "));
    Serial.print(i + 1);
    Serial.print(F("/3 ("));
    Serial.print(durations[i]);
    Serial.println(F(" ms)"));
    digitalWrite(BUZZER_PIN, HIGH);
    delay(durations[i]);
    digitalWrite(BUZZER_PIN, LOW);
    delay(120);
  }
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println(F("[TEST-BUZZER] Active Buzzer test PASS."));
  Serial.println(F("---------------------------------------------------"));
  if (restoreLcd) {
    restoreLcdAfterTest();
  }
  return true;
}

// Tests 60-LED WS2812B Strip (colors + 4 shelf zones) with LCD indicator feedback
bool runStripTest(bool restoreLcd) {
  struct TestColor {
    const char* name;
    uint8_t r;
    uint8_t g;
    uint8_t b;
  };
  const TestColor colors[] = {
    { "CALIBRATED RED (75%)",   255,   0,   0 },
    { "GREEN",                    0, 255,   0 },
    { "BLUE",                     0,   0, 255 },
    { "CALIBRATED WHITE (75% R)", 255, 255, 255 }
  };

  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[TEST-STRIP] Running 60-LED WS2812B strip test on GPIO "));
  Serial.print(LED_STRIP_PIN);
  Serial.println(F(" (Brightness: 60/255)..."));
  showMessage("Testing Hardware", "LED Strip (60)  ");

  for (size_t c = 0; c < sizeof(colors) / sizeof(colors[0]); c++) {
    Serial.print(F("             -> Filling all 60 LEDs: "));
    Serial.println(colors[c].name);
    uint32_t col = stripColor(colors[c].r, colors[c].g, colors[c].b);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, col);
    }
    strip.show();
    delay(400);
  }

  for (size_t z = 0; z < NUM_SHELF_ZONES; z++) {
    Serial.print(F("             -> Zone "));
    Serial.print(z + 1);
    Serial.print(F(" (Shelf "));
    Serial.print(shelfZones[z].shelf);
    Serial.print(F(", Rack "));
    Serial.print(shelfZones[z].rack);
    Serial.print(F(" | LEDs "));
    Serial.print(shelfZones[z].startLed);
    Serial.print(F("-"));
    Serial.print(shelfZones[z].endLed);
    Serial.println(F(")"));
    highlightShelfZone((int)z, stripColor(0, 255, 0), true);
    delay(250);
  }

  clearLedStrip();
  Serial.println(F("[TEST-STRIP] WS2812B 60-LED strip test PASS (strip cleared)."));
  Serial.println(F("---------------------------------------------------"));
  if (restoreLcd) {
    restoreLcdAfterTest();
  }
  return true;
}

// Legacy wrapper retained for internal compatibility
void runLedColorTest() {
  runStripTest(true);
}

// Tests 16x2 I2C LCD hardware connection on SDA=21 / SCL=22 WITHOUT writing to the LCD screen
bool runLcdHardwareTest(String& summaryOut) {
  Serial.println(F("---------------------------------------------------"));
  Serial.println(F("[TEST-LCD] Running I2C LCD hardware check (No LCD overwrite)..."));

  Wire.beginTransmission(LCD_I2C_ADDR);
  byte primaryErr = Wire.endTransmission();
  uint8_t foundAddr = 0;
  if (primaryErr == 0) {
    foundAddr = LCD_I2C_ADDR;
  } else {
    for (uint8_t addr = 1; addr < 127; addr++) {
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0) {
        foundAddr = addr;
        break;
      }
    }
  }

  bool ok = (foundAddr != 0);
  char hexAddr[8];
  snprintf(hexAddr, sizeof(hexAddr), "0x%02X", foundAddr);

  Serial.print(F("           -> I2C Bus Pins : SDA=GPIO 21, SCL=GPIO 22"));
  Serial.println();
  Serial.print(F("           -> Configured   : 0x"));
  Serial.println(LCD_I2C_ADDR, HEX);
  if (ok) {
    Serial.print(F("           -> Detected ACK : "));
    Serial.println(hexAddr);
    Serial.print(F("           -> Backlight    : "));
    Serial.println(lcdBacklightOn ? F("ON") : F("OFF (Auto-dimmed)"));
    Serial.println(F("[TEST-LCD] LCD I2C hardware test PASS (LCD screen left untouched)."));
    summaryOut = "[TEST-LCD] PASS: I2C LCD responded at " + String(hexAddr) +
                 " (SDA=21, SCL=22, Backlight=" + String(lcdBacklightOn ? "ON" : "OFF") + ", LCD untouched).";
  } else {
    Serial.println(F("[TEST-LCD] FAIL: No I2C LCD device responded on SDA=21 / SCL=22!"));
    summaryOut = "[TEST-LCD] FAIL: No I2C LCD ACK on SDA=21/SCL=22 (checked 0x" + String(LCD_I2C_ADDR, HEX) + " and full bus).";
  }
  Serial.println(F("---------------------------------------------------"));
  return ok;
}

// Tests USB Serial Monitor UART link WITHOUT touching the LCD screen
bool runSerialTest(String& summaryOut) {
  Serial.println(F("---------------------------------------------------"));
  Serial.println(F("[TEST-SERIAL] Running Serial Monitor UART diagnostic (No LCD output)..."));
  bool serialReady = (bool)Serial;
  int txAvail = Serial.availableForWrite();
  unsigned long upMs = millis();

  Serial.print(F("              -> UART Status   : "));
  Serial.println(serialReady ? F("ACTIVE") : F("INACTIVE"));
  Serial.print(F("              -> Baud Rate     : "));
  Serial.print(SERIAL_BAUD);
  Serial.println(F(" bps"));
  Serial.print(F("              -> TX Buffer Free: "));
  Serial.print(txAvail);
  Serial.println(F(" bytes"));
  Serial.print(F("              -> Echo Pattern  : SHELF_SENSE_UART_OK @ "));
  Serial.print(upMs);
  Serial.println(F(" ms"));

  if (serialReady) {
    Serial.println(F("[TEST-SERIAL] Serial Monitor test PASS."));
    summaryOut = "[TEST-SERIAL] PASS: UART active at " + String(SERIAL_BAUD) +
                 " bps, TX free=" + String(txAvail) + " B, uptime=" + String(upMs) + " ms.";
  } else {
    Serial.println(F("[TEST-SERIAL] Serial Monitor test FAIL."));
    summaryOut = "[TEST-SERIAL] FAIL: Serial interface reported inactive.";
  }
  Serial.println(F("---------------------------------------------------"));
  return serialReady;
}

// Tests RC522 RFID Reader SPI communication & antenna register WITHOUT touching the LCD screen
bool runRfidTest(String& summaryOut) {
  Serial.println(F("---------------------------------------------------"));
  Serial.println(F("[TEST-RFID] Running RC522 RFID SPI diagnostic (No LCD output)..."));

  byte version = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
  byte txCtrl  = mfrc522.PCD_ReadRegister(MFRC522::TxControlReg);
  bool antennaOn = (txCtrl & 0x03) == 0x03;

  String chipDesc = "Unknown";
  bool ok = true;
  if (version == 0x92) chipDesc = "MFRC522 v2.0";
  else if (version == 0x91) chipDesc = "MFRC522 v1.0";
  else if (version == 0x88) chipDesc = "FM17522 Clone (OK)";
  else if (version == 0x00 || version == 0xFF) {
    chipDesc = "NO RESPONSE";
    ok = false;
  }

  char verHex[8], txHex[8];
  snprintf(verHex, sizeof(verHex), "0x%02X", version);
  snprintf(txHex, sizeof(txHex), "0x%02X", txCtrl);

  Serial.print(F("            -> SPI Pins      : SCK=18, MISO=19, MOSI=23, SS="));
  Serial.print(SS_PIN);
  Serial.print(F(", RST="));
  Serial.println(RST_PIN);
  Serial.print(F("            -> VersionReg    : "));
  Serial.print(verHex);
  Serial.print(F(" ("));
  Serial.print(chipDesc);
  Serial.println(F(")"));
  Serial.print(F("            -> TxControlReg  : "));
  Serial.print(txHex);
  Serial.print(F(" (Antenna "));
  Serial.print(antennaOn ? F("ON") : F("OFF"));
  Serial.println(F(")"));

  if (ok) {
    Serial.println(F("[TEST-RFID] RC522 RFID test PASS."));
    summaryOut = "[TEST-RFID] PASS: " + chipDesc + " (" + String(verHex) + "), TxControl=" +
                 String(txHex) + " (Antenna " + String(antennaOn ? "ON" : "OFF") + ").";
  } else {
    Serial.println(F("[TEST-RFID] FAIL: RC522 SPI communication failed (check 3.3V & SPI wiring)."));
    summaryOut = "[TEST-RFID] FAIL: VersionReg=" + String(verHex) + " (No SPI response from RC522).";
  }
  Serial.println(F("---------------------------------------------------"));
  return ok;
}

// Tests Wi-Fi, DNS, HTTPS TCP:443 reachability, NTP, and Firebase Auth/Firestore readiness WITHOUT touching the LCD screen
bool runInternetAndFirebaseTest(String& summaryOut) {
  Serial.println(F("---------------------------------------------------"));
  Serial.println(F("[TEST-INTERNET] Running Internet, NTP & Firebase connectivity test (No LCD output)..."));

  bool wifiOk = (WiFi.status() == WL_CONNECTED);
  String ssid = wifiOk ? WiFi.SSID() : "";
  String ipStr = wifiOk ? WiFi.localIP().toString() : "0.0.0.0";
  String gwStr = wifiOk ? WiFi.gatewayIP().toString() : "0.0.0.0";
  String dnsStr = wifiOk ? WiFi.dnsIP().toString() : "0.0.0.0";
  int rssi = wifiOk ? WiFi.RSSI() : 0;

  Serial.print(F("                -> Wi-Fi Link    : "));
  Serial.println(wifiOk ? F("CONNECTED") : F("DISCONNECTED"));
  if (wifiOk) {
    Serial.print(F("                -> SSID / RSSI   : \""));
    Serial.print(ssid);
    Serial.print(F("\" ("));
    Serial.print(rssi);
    Serial.println(F(" dBm)"));
    Serial.print(F("                -> IP / GW / DNS : "));
    Serial.print(ipStr);
    Serial.print(F(" / "));
    Serial.print(gwStr);
    Serial.print(F(" / "));
    Serial.println(dnsStr);
  }

  IPAddress fsIp, ntpIp;
  bool dnsFsOk = wifiOk && (WiFi.hostByName("firestore.googleapis.com", fsIp) == 1);
  bool dnsNtpOk = wifiOk && (WiFi.hostByName(NTP_SERVER_1, ntpIp) == 1);

  Serial.print(F("                -> DNS Firestore : "));
  Serial.println(dnsFsOk ? fsIp.toString() : String("FAILED"));
  Serial.print(F("                -> DNS NTP       : "));
  Serial.println(dnsNtpOk ? ntpIp.toString() : String("FAILED"));

  bool tcp443Ok = false;
  unsigned long tcpLatencyMs = 0;
  if (dnsFsOk) {
    WiFiClient probeClient;
    unsigned long t0 = millis();
    tcp443Ok = probeClient.connect(fsIp, 443, 3000);
    tcpLatencyMs = millis() - t0;
    if (tcp443Ok) {
      probeClient.stop();
    }
  }
  Serial.print(F("                -> HTTPS TCP:443 : "));
  if (tcp443Ok) {
    Serial.print(F("REACHABLE ("));
    Serial.print(tcpLatencyMs);
    Serial.println(F(" ms)"));
  } else {
    Serial.println(F("UNREACHABLE"));
  }

  struct tm timeinfo;
  bool ntpOk = getLocalTime(&timeinfo, 20);
  char timeBuf[32] = "UNSYNCED";
  if (ntpOk) {
    strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &timeinfo);
  }
  Serial.print(F("                -> NTP Time Sync : "));
  Serial.print(ntpOk ? F("SYNCED (") : F("PENDING ("));
  Serial.print(timeBuf);
  Serial.println(F(")"));

  bool fbReady = firebaseReadyState;
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offLogCount = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);
  UBaseType_t fsQueuePending = (firestoreQueue != NULL) ? uxQueueMessagesWaiting(firestoreQueue) : 0;
  UBaseType_t cmdQueuePending = (commandLogQueue != NULL) ? uxQueueMessagesWaiting(commandLogQueue) : 0;

  Serial.print(F("                -> Firebase Auth : "));
  Serial.println(fbReady ? F("READY (Token Active)") : F("NOT READY"));
  Serial.print(F("                -> Project ID    : "));
  Serial.println(FIREBASE_PROJECT_ID);
  Serial.print(F("                -> Queues (FS/Cmd/ROM): "));
  Serial.print(fsQueuePending);
  Serial.print(F(" / "));
  Serial.print(cmdQueuePending);
  Serial.print(F(" / "));
  Serial.println(offLogCount);

  bool allOnlineOk = wifiOk && dnsFsOk && tcp443Ok && fbReady;
  Serial.print(F("[TEST-INTERNET] Overall Online/Firebase Test: "));
  Serial.println(allOnlineOk ? F("PASS") : F("FAIL / DEGRADED"));
  Serial.println(F("---------------------------------------------------"));

  summaryOut = "[TEST-INTERNET] " + String(allOnlineOk ? "PASS" : "FAIL") +
               " | WiFi=" + String(wifiOk ? ("CONNECTED(" + ssid + "," + String(rssi) + "dBm," + ipStr + ")") : "DISCONNECTED") +
               " | DNS_FS=" + String(dnsFsOk ? fsIp.toString() : "FAIL") +
               " | TCP443=" + String(tcp443Ok ? ("OK(" + String(tcpLatencyMs) + "ms)") : "FAIL") +
               " | NTP=" + String(ntpOk ? timeBuf : "PENDING") +
               " | Firebase=" + String(fbReady ? "READY" : "NOT_READY") +
               " | Queues(FS/Cmd/ROM)=" + String(fsQueuePending) + "/" + String(cmdQueuePending) + "/" + String(offLogCount);
  return allOnlineOk;
}

// Runs comprehensive diagnostics for ALL hardware devices and online connections
bool runAllComponentsTest(String& summaryOut) {
  Serial.println();
  Serial.println(F("================================================================================"));
  Serial.println(F("                  SHELFSENSE FULL SYSTEM DIAGNOSTICS ('testall')                "));
  Serial.println(F("================================================================================"));

  // Phase 1: Physical indicator tests (ONLY Green LED, Red LED, Buzzer, Strip display on LCD)
  bool greenOk  = runGreenLedTest(false);
  bool redOk    = runRedLedTest(false);
  bool buzzerOk = runBuzzerTest(false);
  bool stripOk  = runStripTest(false);
  restoreLcdAfterTest();

  // Phase 2: Internal, sensor, storage & online tests (NO LCD display)
  String lcdSum, rfidSum, serialSum, swSum, netSum;
  bool lcdOk    = runLcdHardwareTest(lcdSum);
  bool rfidOk   = runRfidTest(rfidSum);
  bool serialOk = runSerialTest(serialSum);
  bool swOk     = runLimitSwitchesTest(swSum);

  // NVS Persistent ROM check
  std::vector<String> sUids = getAllROMUIDs();
  std::vector<String> bUids = getAllROMBookUIDs();
  std::vector<String> swIds = getAllROMSwitchIDs();
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offCount = offlineLogsPrefs.getUShort("count", 0);
  String provSsid = wifiPrefs.getString("ssid", "");
  xSemaphoreGive(nvsMutex);
  bool nvsOk = (nvsMutex != NULL);
  Serial.println(F("---------------------------------------------------"));
  Serial.println(F("[TEST-NVS] Checking Persistent ROM Namespaces (No LCD output)..."));
  Serial.print(F("           -> Students Cached : ")); Serial.println(sUids.size());
  Serial.print(F("           -> Books Cached    : ")); Serial.println(bUids.size());
  Serial.print(F("           -> Switches Cached : ")); Serial.println(swIds.size());
  Serial.print(F("           -> Offline Logs    : ")); Serial.println(offCount);
  Serial.print(F("           -> Saved Wi-Fi     : ")); Serial.println(provSsid.length() > 0 ? provSsid : F("(none/fallback)"));
  Serial.print(F("           -> Free Heap RAM   : ")); Serial.print(ESP.getFreeHeap()); Serial.println(F(" bytes"));
  Serial.println(F("[TEST-NVS] Persistent ROM check PASS."));
  Serial.println(F("---------------------------------------------------"));

  bool netOk = runInternetAndFirebaseTest(netSum);

  bool allOk = greenOk && redOk && buzzerOk && stripOk && lcdOk && rfidOk && serialOk && swOk && nvsOk && netOk;

  Serial.println();
  Serial.println(F("================================================================================"));
  Serial.println(F("                         TESTALL SUMMARY REPORT                                 "));
  Serial.println(F("================================================================================"));
  Serial.print(F("  1. Green LED (GPIO 25)      : ")); Serial.println(greenOk  ? F("PASS") : F("FAIL"));
  Serial.print(F("  2. Red LED (GPIO 26)        : ")); Serial.println(redOk    ? F("PASS") : F("FAIL"));
  Serial.print(F("  3. Active Buzzer (GPIO 27)  : ")); Serial.println(buzzerOk ? F("PASS") : F("FAIL"));
  Serial.print(F("  4. WS2812B Strip (60 LEDs)  : ")); Serial.println(stripOk  ? F("PASS") : F("FAIL"));
  Serial.print(F("  5. 16x2 I2C LCD (SDA21/22)  : ")); Serial.println(lcdOk    ? F("PASS") : F("FAIL"));
  Serial.print(F("  6. RC522 RFID Reader (SPI)  : ")); Serial.println(rfidOk   ? F("PASS") : F("FAIL"));
  Serial.print(F("  7. Serial Monitor (115200)  : ")); Serial.println(serialOk ? F("PASS") : F("FAIL"));
  Serial.print(F("  8. Limit Switches (12xGPIO) : ")); Serial.println(swOk     ? F("PASS") : F("FAIL"));
  Serial.print(F("  9. Persistent NVS ROM       : ")); Serial.println(nvsOk    ? F("PASS") : F("FAIL"));
  Serial.print(F(" 10. Internet & Firebase      : ")); Serial.println(netOk    ? F("PASS") : F("FAIL"));
  Serial.println(F("--------------------------------------------------------------------------------"));
  Serial.print(F("  OVERALL SYSTEM STATUS       : "));
  Serial.println(allOk ? F("ALL COMPONENTS PASSED") : F("COMPLETED WITH FAILURES"));
  Serial.println(F("================================================================================"));
  Serial.println();

  summaryOut = "[TEST-ALL] Overall=" + String(allOk ? "PASS" : "FAIL") +
               " | GreenLED=" + String(greenOk ? "PASS" : "FAIL") +
               " | RedLED=" + String(redOk ? "PASS" : "FAIL") +
               " | Buzzer=" + String(buzzerOk ? "PASS" : "FAIL") +
               " | Strip=" + String(stripOk ? "PASS" : "FAIL") +
               " | NVS=" + String(nvsOk ? "PASS" : "FAIL") +
               " | " + lcdSum + " | " + rfidSum + " | " + serialSum + " | " + swSum + " | " + netSum;
  return allOk;
}

// Displays strict single-line Wi-Fi error on LCD as required (suppressing all portal/IP/SSID info)
void showWiFiConnectionErrorLCD() {
  wakeLcdBacklight();
  strncpy(lastLcdLine1, "wifi connection ", sizeof(lastLcdLine1) - 1);
  lastLcdLine1[sizeof(lastLcdLine1) - 1] = '\0';
  strncpy(lastLcdLine2, "     error      ", sizeof(lastLcdLine2) - 1);
  lastLcdLine2[sizeof(lastLcdLine2) - 1] = '\0';
  lcdWriteScreen16x2("wifi connection ", "     error      ");
  Serial.println(F("[LCD]      Displaying: \"wifi connection error\""));
}

// Directs all captive portal probe requests and root hits cleanly for Android, iOS, Windows & Ubuntu
void redirectToCaptivePortal() {
  String uri = wm.server->uri();
  if (uri == "/wifi" || uri == "/wifisave" || uri == "/info" || uri == "/status") {
    return;
  }

  String host = wm.server->hostHeader();
  String acceptHdr = wm.server->header("Accept");

  Serial.print(F("[PORTAL]   Captive probe on: '"));
  Serial.print(uri);
  Serial.print(F("' (Host: "));
  Serial.print(host);
  Serial.println(F(")"));

  wm.server->sendHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  wm.server->sendHeader(F("Pragma"), F("no-cache"));
  wm.server->sendHeader(F("Expires"), F("-1"));

  // 1. RFC 8908 / 8910 Captive Portal API JSON response (DHCP Option 114 clients)
  if (acceptHdr.indexOf("captive+json") >= 0 || uri == "/capport") {
    wm.server->send(200, F("application/captive+json"), F("{\"captive\":true,\"user-portal-url\":\"http://192.168.4.1/\"}"));
    return;
  }

  // 2. For external probe URLs (e.g. /generate_204, /connecttest.txt, connectivity-check.ubuntu.com/),
  //    return a fast standard 302 redirect to http://192.168.4.1/ (zero blocking scan delay).
  //    Apple CNA (/hotspot-detect.html) and direct 192.168.4.1/ hits receive 200 OK HTML below.
  bool isAppleProbe = (uri == "/hotspot-detect.html" || uri == "/library/test/success.html" || uri == "/success.html");
  bool isPortalRoot = (uri == "/" && (host == "192.168.4.1" || host == "192.168.4.1:80"));

  if (!isAppleProbe && !isPortalRoot) {
    Serial.println(F("[PORTAL]   -> Sending fast 302 redirect to http://192.168.4.1/"));
    wm.server->sendHeader(F("Location"), F("http://192.168.4.1/"), true);
    wm.server->send(302, F("text/plain"), "");
    return;
  }

  Serial.println(F("[PORTAL]   -> Serving instant 200 OK portal launcher (navigating to /wifi)"));

  const char redirectBody[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang='en'><head>
<meta charset='utf-8'>
<meta http-equiv='refresh' content='1;url=http://192.168.4.1/wifi'>
<meta name='viewport' content='width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no'>
<title>ShelfSense Wi-Fi Setup</title>
<style>
* { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
body {
  background: radial-gradient(circle at 50% 0%, #1e1b4b 0%, #0f172a 60%, #020617 100%);
  color: #f8fafc;
  font-family: system-ui, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
  display: flex;
  justify-content: center;
  align-items: center;
  min-height: 100vh;
  margin: 0;
  padding: 16px;
  text-align: center;
}
.c {
  background: rgba(15, 23, 42, 0.85);
  backdrop-filter: blur(20px);
  -webkit-backdrop-filter: blur(20px);
  border: 1px solid rgba(255, 255, 255, 0.12);
  padding: 30px 22px;
  border-radius: 24px;
  max-width: 380px;
  width: 100%;
  box-shadow: 0 20px 45px -10px rgba(0, 0, 0, 0.75), 0 0 28px -5px rgba(99, 102, 241, 0.35);
  animation: pop 0.4s ease-out;
}
@keyframes pop {
  from { opacity: 0; transform: translateY(14px) scale(0.97); }
  to { opacity: 1; transform: translateY(0) scale(1); }
}
@keyframes pulseGlow {
  0%, 100% { box-shadow: 0 0 16px rgba(99,102,241,0.3); transform: scale(1); }
  50% { box-shadow: 0 0 30px rgba(6,182,212,0.6); transform: scale(1.05); }
}
.i {
  width: 58px;
  height: 58px;
  margin: 0 auto 14px;
  border-radius: 50%;
  background: linear-gradient(135deg, rgba(99, 102, 241, 0.25), rgba(6, 182, 212, 0.25));
  border: 1px solid rgba(129, 140, 248, 0.5);
  display: flex;
  align-items: center;
  justify-content: center;
  animation: pulseGlow 2.6s infinite ease-in-out;
}
h2 {
  margin: 0 0 4px;
  color: #ffffff;
  font-size: 1.35rem;
  font-weight: 800;
  letter-spacing: -0.5px;
}
.sub {
  color: #94a3b8;
  font-size: 0.85rem;
  margin: 0 0 10px;
}
.badge {
  display: inline-block;
  padding: 3px 12px;
  background: rgba(99, 102, 241, 0.2);
  border: 1px solid rgba(99, 102, 241, 0.4);
  border-radius: 20px;
  color: #a5b4fc;
  font-size: 0.72rem;
  font-weight: 700;
  letter-spacing: 0.8px;
  text-transform: uppercase;
  margin-bottom: 16px;
}
p {
  margin: 0 0 20px;
  color: #cbd5e1;
  font-size: 0.9rem;
  line-height: 1.45;
}
a.btn {
  display: inline-block;
  width: 100%;
  padding: 13px;
  background: linear-gradient(135deg, #6366f1 0%, #4f46e5 50%, #06b6d4 100%);
  color: #ffffff;
  text-decoration: none;
  border-radius: 14px;
  font-weight: 700;
  font-size: 0.95rem;
  box-shadow: 0 10px 25px -5px rgba(99, 102, 241, 0.5);
  transition: all 0.25s ease;
}
a.btn:hover {
  filter: brightness(1.08);
  transform: translateY(-1px);
}
</style>
<script>setTimeout(function(){window.location.replace('http://192.168.4.1/wifi');},150);</script>
</head>
<body>
<div class='c'>
  <div class='i'>
    <svg width='30' height='30' viewBox='0 0 24 24' fill='none' stroke='#818cf8' stroke-width='2.2' stroke-linecap='round' stroke-linejoin='round'>
      <path d='M5 12.55a11 11 0 0 1 14.08 0'></path>
      <path d='M1.42 9a16 16 0 0 1 21.16 0'></path>
      <path d='M8.53 16.11a6 6 0 0 1 6.95 0'></path>
      <line x1='12' y1='20' x2='12.01' y2='20'></line>
    </svg>
  </div>
  <h2>ShelfSense</h2>
  <div class='sub'>Smart Library Setup</div>
  <div class='badge'>2.4 GHz Networks Only</div>
  <p>Connecting to Wi-Fi Setup Portal...</p>
  <a class='btn' href='http://192.168.4.1/wifi'>Open Wi-Fi Settings</a>
</div>
</body></html>)rawliteral";

  wm.server->send(200, F("text/html"), redirectBody);
}

// Aesthetic, high-performance styling and interactive script injected into Captive Portal <head>
const char PORTAL_STYLE_AND_SCRIPT[] PROGMEM = R"rawliteral(
<style>
@keyframes pulseGlow {
  0%, 100% { box-shadow: 0 0 16px rgba(99,102,241,0.3); transform: scale(1); }
  50% { box-shadow: 0 0 32px rgba(6,182,212,0.65); transform: scale(1.05); }
}
@keyframes floatOrb {
  0% { transform: translate(0, 0) scale(1); }
  100% { transform: translate(25px, 20px) scale(1.12); }
}
@keyframes cardAppear {
  from { opacity: 0; transform: translateY(16px); }
  to { opacity: 1; transform: translateY(0); }
}
@keyframes spin {
  to { transform: rotate(360deg); }
}

* { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }

body {
  background: radial-gradient(circle at 50% 0%, #1e1b4b 0%, #0f172a 55%, #020617 100%) !important;
  color: #f8fafc !important;
  font-family: system-ui, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif !important;
  margin: 0 !important;
  padding: 16px 12px 40px !important;
  min-height: 100vh !important;
  display: flex !important;
  justify-content: center !important;
  align-items: flex-start !important;
}

body::before, body::after {
  content: '';
  position: fixed;
  width: 260px;
  height: 260px;
  border-radius: 50%;
  filter: blur(80px);
  z-index: -1;
  opacity: 0.3;
  pointer-events: none;
  animation: floatOrb 10s infinite alternate ease-in-out;
}
body::before { background: #6366f1; top: -30px; left: -30px; }
body::after { background: #06b6d4; bottom: -30px; right: -30px; animation-delay: -5s; }

.wrap {
  width: 100% !important;
  max-width: 420px !important;
  background: rgba(15, 23, 42, 0.85) !important;
  backdrop-filter: blur(20px) !important;
  -webkit-backdrop-filter: blur(20px) !important;
  border: 1px solid rgba(255, 255, 255, 0.12) !important;
  box-shadow: 0 20px 45px -10px rgba(0, 0, 0, 0.75), 0 0 28px -5px rgba(99, 102, 241, 0.35) !important;
  border-radius: 24px !important;
  padding: 24px 18px !important;
  animation: cardAppear 0.4s cubic-bezier(0.16, 1, 0.3, 1) !important;
  text-align: left !important;
  margin: 0 auto !important;
}

h1 {
  display: none !important;
}

.portal-hero {
  text-align: center !important;
  margin-bottom: 20px !important;
  padding-bottom: 16px !important;
  border-bottom: 1px solid rgba(255, 255, 255, 0.08) !important;
}

.portal-icon {
  width: 56px;
  height: 56px;
  margin: 0 auto 12px;
  display: flex;
  align-items: center;
  justify-content: center;
  background: linear-gradient(135deg, rgba(99, 102, 241, 0.25), rgba(6, 182, 212, 0.25));
  border: 1px solid rgba(129, 140, 248, 0.5);
  border-radius: 50%;
  animation: pulseGlow 2.8s infinite ease-in-out;
}

.portal-title {
  font-size: 1.45rem;
  font-weight: 800;
  letter-spacing: -0.5px;
  background: linear-gradient(135deg, #ffffff 40%, #a5b4fc 100%);
  -webkit-background-clip: text;
  -webkit-text-fill-color: transparent;
  margin: 0 0 2px;
}

.portal-sub {
  color: #94a3b8;
  font-size: 0.86rem;
  font-weight: 500;
  margin: 0 0 10px;
}

.portal-badge {
  display: inline-block;
  padding: 3px 12px;
  background: rgba(99, 102, 241, 0.2);
  border: 1px solid rgba(99, 102, 241, 0.4);
  border-radius: 20px;
  color: #a5b4fc;
  font-size: 0.72rem;
  font-weight: 700;
  letter-spacing: 0.8px;
  text-transform: uppercase;
}

.portal-desc {
  color: #cbd5e1;
  font-size: 0.84rem;
  margin: 10px 0 0;
  line-height: 1.4;
}

/* Wi-Fi Scanned Network Cards */
.wrap > div:not(.portal-hero):not(.portal-footer) {
  background: rgba(30, 41, 59, 0.55) !important;
  border: 1px solid rgba(255, 255, 255, 0.08) !important;
  border-radius: 14px !important;
  margin: 8px 0 !important;
  padding: 12px 14px !important;
  display: flex !important;
  align-items: center !important;
  justify-content: space-between !important;
  transition: all 0.2s cubic-bezier(0.4, 0, 0.2, 1) !important;
  cursor: pointer !important;
  user-select: none !important;
  -webkit-user-select: none !important;
}

.wrap > div:not(.portal-hero):not(.portal-footer):hover,
.wrap > div:not(.portal-hero):not(.portal-footer):active,
.wrap > div:not(.portal-hero):not(.portal-footer).selected-net {
  background: rgba(99, 102, 241, 0.22) !important;
  border-color: #818cf8 !important;
  transform: translateY(-2px) !important;
  box-shadow: 0 6px 18px rgba(99, 102, 241, 0.25) !important;
}

.wrap > div:not(.portal-hero):not(.portal-footer) > a {
  color: #f8fafc !important;
  font-size: 0.94rem !important;
  font-weight: 600 !important;
  text-decoration: none !important;
  flex: 1 !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
  padding-right: 10px !important;
}

/* Signal Badges */
.q {
  font-size: 0.74rem !important;
  font-weight: 700 !important;
  color: #38bdf8 !important;
  background: rgba(56, 189, 248, 0.14) !important;
  border: 1px solid rgba(56, 189, 248, 0.3) !important;
  padding: 3px 8px !important;
  border-radius: 8px !important;
  display: inline-block !important;
  float: none !important;
  min-width: 44px !important;
  text-align: center !important;
  white-space: nowrap !important;
}

.sig-strong {
  color: #34d399 !important;
  background: rgba(16, 185, 129, 0.16) !important;
  border-color: rgba(52, 211, 153, 0.35) !important;
}

.sig-med {
  color: #38bdf8 !important;
  background: rgba(56, 189, 248, 0.16) !important;
  border-color: rgba(56, 189, 248, 0.35) !important;
}

.sig-weak {
  color: #f87171 !important;
  background: rgba(239, 68, 68, 0.16) !important;
  border-color: rgba(248, 113, 113, 0.35) !important;
}

form {
  margin-top: 18px !important;
  padding-top: 14px !important;
  border-top: 1px solid rgba(255, 255, 255, 0.1) !important;
}

label {
  display: block !important;
  color: #94a3b8 !important;
  font-size: 0.76rem !important;
  font-weight: 700 !important;
  text-transform: uppercase !important;
  letter-spacing: 0.8px !important;
  margin: 12px 0 4px !important;
}

input[type='text'], input[type='password'], input#s, input#p {
  width: 100% !important;
  background: rgba(2, 6, 23, 0.7) !important;
  border: 1px solid rgba(255, 255, 255, 0.16) !important;
  border-radius: 12px !important;
  color: #ffffff !important;
  font-size: 16px !important;
  padding: 12px 14px !important;
  margin: 4px 0 6px !important;
  outline: none !important;
  transition: all 0.25s ease !important;
}

input[type='text']:focus, input[type='password']:focus, input#s:focus, input#p:focus {
  border-color: #6366f1 !important;
  box-shadow: 0 0 0 3px rgba(99, 102, 241, 0.28) !important;
  background: rgba(2, 6, 23, 0.9) !important;
}

input[type='checkbox']#showpass {
  width: 18px !important;
  height: 18px !important;
  margin: 0 8px 0 0 !important;
  vertical-align: middle !important;
  accent-color: #6366f1 !important;
  cursor: pointer !important;
}

label[for='showpass'] {
  display: inline-flex !important;
  align-items: center !important;
  color: #cbd5e1 !important;
  font-size: 0.86rem !important;
  font-weight: 500 !important;
  text-transform: none !important;
  letter-spacing: normal !important;
  cursor: pointer !important;
  margin: 8px 0 4px !important;
  padding: 4px 0 !important;
  user-select: none !important;
  -webkit-user-select: none !important;
}

button[type='submit'], input[type='submit'] {
  width: 100% !important;
  margin-top: 16px !important;
  padding: 14px !important;
  background: linear-gradient(135deg, #6366f1 0%, #4f46e5 50%, #06b6d4 100%) !important;
  color: #ffffff !important;
  border: none !important;
  border-radius: 14px !important;
  font-size: 0.98rem !important;
  font-weight: 700 !important;
  letter-spacing: 0.5px !important;
  cursor: pointer !important;
  box-shadow: 0 10px 25px -5px rgba(99, 102, 241, 0.5) !important;
  transition: all 0.25s ease !important;
}

button[type='submit']:hover, input[type='submit']:hover {
  transform: translateY(-2px) !important;
  box-shadow: 0 14px 28px -4px rgba(99, 102, 241, 0.65) !important;
  filter: brightness(1.06) !important;
}

button[type='submit']:active, input[type='submit']:active {
  transform: translateY(1px) !important;
}

button[type='submit']:disabled, input[type='submit']:disabled {
  opacity: 0.6 !important;
  cursor: not-allowed !important;
  transform: none !important;
}

/* Secondary Button Refresh */
a[href*='wifi?refresh'] {
  display: flex !important;
  align-items: center !important;
  justify-content: center !important;
  gap: 8px !important;
  padding: 12px 16px !important;
  margin-top: 14px !important;
  background: rgba(255, 255, 255, 0.06) !important;
  border: 1px solid rgba(255, 255, 255, 0.14) !important;
  border-radius: 12px !important;
  color: #cbd5e1 !important;
  font-size: 0.85rem !important;
  font-weight: 600 !important;
  text-decoration: none !important;
  transition: all 0.2s ease !important;
}

a[href*='wifi?refresh']:hover {
  background: rgba(255, 255, 255, 0.12) !important;
  color: #ffffff !important;
  border-color: rgba(255, 255, 255, 0.3) !important;
  text-decoration: none !important;
}

/* Inline Validation Error & Connecting Feedback Banners */
.err-banner {
  display: none;
  background: rgba(239, 68, 68, 0.16);
  border: 1px solid rgba(248, 113, 113, 0.45);
  border-radius: 12px;
  padding: 10px 12px;
  margin-top: 12px;
  text-align: center;
  font-size: 0.84rem;
  font-weight: 600;
  color: #fecaca;
  animation: cardAppear 0.25s ease-out;
}

.connecting-banner {
  display: none;
  background: rgba(99, 102, 241, 0.18);
  border: 1px solid rgba(129, 140, 248, 0.4);
  border-radius: 12px;
  padding: 14px;
  margin-top: 14px;
  text-align: center;
  font-size: 0.88rem;
  font-weight: 600;
  color: #e0e7ff;
  box-shadow: 0 4px 15px rgba(0, 0, 0, 0.3);
  animation: cardAppear 0.3s ease-out;
}

.spinner {
  display: inline-block;
  width: 18px;
  height: 18px;
  border: 2.5px solid rgba(255, 255, 255, 0.25);
  border-top-color: #38bdf8;
  border-radius: 50%;
  animation: spin 0.75s linear infinite;
  vertical-align: middle;
  margin-right: 8px;
}

.portal-footer {
  margin-top: 18px;
  padding-top: 12px;
  border-top: 1px solid rgba(255, 255, 255, 0.08);
  text-align: center;
  color: #64748b;
  font-size: 0.76rem;
  line-height: 1.45;
}

.portal-footer code {
  color: #94a3b8;
  background: rgba(255, 255, 255, 0.06);
  padding: 2px 6px;
  border-radius: 6px;
  font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
  font-size: 0.75rem;
}
</style>
<script>
window.addEventListener('DOMContentLoaded', function() {
  var wrap = document.querySelector('.wrap');
  if (!wrap) return;

  // Insert branded ShelfSense Smart Library header with 2.4 GHz badge
  var hero = document.createElement('div');
  hero.className = 'portal-hero';
  hero.innerHTML = 
    "<div class='portal-icon'>" +
    "<svg width='30' height='30' viewBox='0 0 24 24' fill='none' stroke='#818cf8' stroke-width='2.2' stroke-linecap='round' stroke-linejoin='round'>" +
    "<path d='M5 12.55a11 11 0 0 1 14.08 0'></path>" +
    "<path d='M1.42 9a16 16 0 0 1 21.16 0'></path>" +
    "<path d='M8.53 16.11a6 6 0 0 1 6.95 0'></path>" +
    "<line x1='12' y1='20' x2='12.01' y2='20'></line>" +
    "</svg></div>" +
    "<div class='portal-title'>ShelfSense</div>" +
    "<div class='portal-sub'>Smart Library Management</div>" +
    "<div style='margin-bottom:12px;'><span class='portal-badge'>2.4 GHz Networks Only</span></div>" +
    "<p class='portal-desc'>Select your library Wi-Fi network below or enter credentials manually.</p>";
  wrap.insertBefore(hero, wrap.firstChild);

  // Format .q signal percentage badges into color-coded tiers
  wrap.querySelectorAll('.q').forEach(function(el) {
    var val = parseInt(el.textContent, 10);
    if (!isNaN(val)) {
      if (val >= 65) el.classList.add('sig-strong');
      else if (val >= 40) el.classList.add('sig-med');
      else el.classList.add('sig-weak');
    }
  });

  // Enhance refresh link with SVG icon
  var refLink = wrap.querySelector("a[href*='wifi?refresh']");
  if (refLink) {
    refLink.innerHTML = "<svg width='15' height='15' viewBox='0 0 24 24' fill='none' stroke='currentColor' stroke-width='2.2' stroke-linecap='round' stroke-linejoin='round'><path d='M21.5 2v6h-6M21.34 15.57a10 10 0 1 1-.57-8.38l5.67-5.67'/></svg> Rescan Wi-Fi Networks";
  }

  var sInput = document.getElementById('s');
  var pInput = document.getElementById('p');
  var errBanner = document.createElement('div');
  errBanner.className = 'err-banner';
  errBanner.id = 'errBanner';
  errBanner.textContent = 'Please select or enter a Wi-Fi network name (SSID).';

  if (sInput) {
    sInput.addEventListener('input', function() {
      if (sInput.value.trim()) errBanner.style.display = 'none';
    });
  }

  // Scanned network row selection, highlighting, and auto-scroll to #p
  wrap.querySelectorAll('.wrap > div:not(.portal-hero):not(.portal-footer)').forEach(function(row) {
    row.addEventListener('click', function() {
      wrap.querySelectorAll('.wrap > div').forEach(function(d) { d.classList.remove('selected-net'); });
      row.classList.add('selected-net');
      errBanner.style.display = 'none';
      var a = row.querySelector('a');
      if (a && sInput) {
        sInput.value = (a.innerText || a.textContent).trim();
      }
      if (pInput) {
        pInput.scrollIntoView({ behavior: 'smooth', block: 'center' });
        setTimeout(function() { pInput.focus(); }, 250);
      }
    });
  });

  // Empty-SSID validation, connecting banner, and submit button lock
  var form = wrap.querySelector('form');
  if (form) {
    var btn = form.querySelector('button[type="submit"], input[type="submit"]');
    if (btn) {
      if (btn.tagName === 'BUTTON') btn.innerText = 'Connect & Save to ROM';
      else btn.value = 'Connect & Save to ROM';
      form.insertBefore(errBanner, btn);
    } else {
      form.appendChild(errBanner);
    }

    var banner = document.createElement('div');
    banner.className = 'connecting-banner';
    banner.id = 'connBanner';
    banner.innerHTML = "<span class='spinner'></span> Saving to ROM & Connecting...";
    form.appendChild(banner);

    form.addEventListener('submit', function(e) {
      var ssidVal = sInput ? sInput.value.trim() : '';
      if (!ssidVal) {
        e.preventDefault();
        errBanner.style.display = 'block';
        banner.style.display = 'none';
        if (sInput) {
          sInput.scrollIntoView({ behavior: 'smooth', block: 'center' });
          setTimeout(function() { sInput.focus(); }, 200);
        }
        return false;
      }
      errBanner.style.display = 'none';
      banner.style.display = 'block';
      if (btn) {
        setTimeout(function() {
          btn.disabled = true;
        }, 20);
      }
    });
  }

  // Fallback IP footer hint
  var footer = document.createElement('div');
  footer.className = 'portal-footer';
  footer.innerHTML = "Portal popup delayed or closed? Visit <code>http://192.168.4.1</code>";
  wrap.appendChild(footer);
});
</script>
)rawliteral";

// Starts the Wi-Fi Provisioning Captive Portal on-demand or upon connection failure
void startProvisioningPortal() {
  if (captivePortalRunning) return;

  Serial.println();
  Serial.println(F("================================================================================"));
  Serial.println(F("[PORTAL]   >>> STARTING WI-FI PROVISIONING CAPTIVE PORTAL <<<"));
  Serial.print(F("[PORTAL]   Hotspot AP SSID : \""));
  Serial.print(PORTAL_AP_NAME);
  Serial.println(F("\" (WPA2 Password Protected)"));
  Serial.println(F("[PORTAL]   Server URL      : http://192.168.4.1"));
  Serial.println(F("[PORTAL]   Auto-Popup      : Enabled (Android / iOS / Windows / macOS CNA probes)"));
  Serial.println(F("[PORTAL]   Capabilities    : 2.4GHz Wi-Fi scan, credential entry, ROM NVS storage"));
  Serial.println(F("[PORTAL]   LCD Notice      : Strictly suppressed (displaying 'wifi connection error')"));
  Serial.println(F("================================================================================"));

  showWiFiConnectionErrorLCD();
  wifiConnectionFailedReported = true;

  // Keep ESP32 flash NVS (nvs.net80211) free of AP/AP_STA state; credentials are stored in wifiPrefs
  WiFi.persistent(false);
  WiFi.setSleep(false);

  // Set explicit AP static IP (192.168.4.1) so DHCP server hands out 192.168.4.1 as Gateway and DNS
  wm.setAPStaticIPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  wm.setConfigPortalBlocking(false); // Non-blocking!
  wm.setDisableConfigPortal(false);  // Prevent auto-shutdown before stopProvisioningPortal() (avoids double-shutdown null crash)
  wm.setBreakAfterConfig(false);     // Keep portal open if submitted credentials fail to connect
  wm.setCleanConnect(true);          // Cleanly reset stale STA state before associating
  wm.setConnectRetries(2);           // Retry STA association once on transient handshake failure
  wm.setWiFiAutoReconnect(true);
  wm.setConfigPortalTimeout(0);      // Keep open until configured or Wi-Fi reconnects
  wm.setConnectTimeout(15);          // 15 seconds connection timeout
  wm.setTitle("ShelfSense Wi-Fi Setup");
  wm.setScanDispPerc(true);          // Display signal strength as percentage
  wm.setRemoveDuplicateAPs(true);    // Filter duplicate SSIDs to keep scan list clean
  wm.setMinimumSignalQuality(5);     // Allow connecting to weaker 2.4GHz networks
  std::vector<const char *> menu = {"wifi"};
  wm.setMenu(menu);                  // Lock WiFiManager menu to Wi-Fi setup only
  wm.setCaptivePortalEnable(true);   // Ensure captive portal redirection is enabled
  wm.setAPClientCheck(true);         // Keep portal active while clients are connected
  wm.setCustomHeadElement(PORTAL_STYLE_AND_SCRIPT); // Inject aesthetic glassmorphism styling & animations

  wm.setAPCallback([](WiFiManager* myWiFiManager) {
    Serial.println(F("[PORTAL]   SoftAP Mode Active!"));
    Serial.print(F("[PORTAL]   Hotspot IP Address: "));
    Serial.println(WiFi.softAPIP());
    Serial.print(F("[PORTAL]   SoftAP MAC: "));
    Serial.println(WiFi.softAPmacAddress());
    Serial.println(F("[PORTAL]   Webpage hosted for 2.4GHz Wi-Fi scanning & credential configuration."));
    Serial.println(F("[PORTAL]   Auto-popup triggers active for Android, iOS, Windows, macOS CNA."));
  });

  wm.setWebServerCallback([]() {
    Serial.println(F("[PORTAL]   Installing Captive Portal auto-popup endpoints..."));
    const char* collectHdrs[] = {"Accept"};
    wm.server->collectHeaders(collectHdrs, 1);

    // 1. Root & RFC 8908/8910 Captive Portal API endpoint
    wm.server->on("/", redirectToCaptivePortal);
    wm.server->on("/capport", redirectToCaptivePortal);

    // 2. Android / Google / ChromeOS / Phone vendor captive detection URLs
    wm.server->on("/generate_204", redirectToCaptivePortal);
    wm.server->on("/gen_204", redirectToCaptivePortal);
    wm.server->on("/generate204", redirectToCaptivePortal);
    wm.server->on("/mobile/status.php", redirectToCaptivePortal);
    wm.server->on("/blank.html", redirectToCaptivePortal);
    wm.server->on("/kindle-wifi/wifistub.html", redirectToCaptivePortal);

    // 3. Apple iOS / macOS / iPadOS Captive Network Assistant (CNA) URLs
    wm.server->on("/hotspot-detect.html", redirectToCaptivePortal);
    wm.server->on("/library/test/success.html", redirectToCaptivePortal);
    wm.server->on("/success.html", redirectToCaptivePortal);

    // 4. Windows / Microsoft NCSI captive detection URLs
    wm.server->on("/connecttest.txt", redirectToCaptivePortal);
    wm.server->on("/ncsi.txt", redirectToCaptivePortal);
    wm.server->on("/redirect", redirectToCaptivePortal);
    wm.server->on("/fwlink", redirectToCaptivePortal);

    // 5. Ubuntu / GNOME NetworkManager & Firefox captive detection URLs
    wm.server->on("/check_network_status", redirectToCaptivePortal);
    wm.server->on("/check_network_status.txt", redirectToCaptivePortal);
    wm.server->on("/connectivity-check.html", redirectToCaptivePortal);
    wm.server->on("/canonical.html", redirectToCaptivePortal);
    wm.server->on("/success.txt", redirectToCaptivePortal);
  });

  wm.setPreSaveConfigCallback([]() {
    portalCredentialsSubmitted = true;
    Serial.println();
    Serial.println(F("---------------------------------------------------"));
    Serial.println(F("[PORTAL]   Wi-Fi credentials received from Captive Portal!"));
    showMessage("Credentials Recd", "Connecting WiFi ");
    Serial.println(F("---------------------------------------------------"));
  });

  wm.setSaveConfigCallback([]() {
    Serial.println();
    Serial.println(F("---------------------------------------------------"));
    Serial.println(F("[PORTAL]   New Wi-Fi credentials submitted via web page!"));
    String newSSID = wm.getWiFiSSID();
    String newPass = wm.getWiFiPass();
    Serial.print(F("[PORTAL]   Submitted SSID: \""));
    Serial.print(newSSID);
    Serial.println(F("\""));

    // Save permanently to persistent ROM (NVS)
    xSemaphoreTake(nvsMutex, portMAX_DELAY);
    wifiPrefs.putString("ssid", newSSID);
    wifiPrefs.putString("pass", newPass);
    xSemaphoreGive(nvsMutex);
    Serial.println(F("[NVS]      Saved new Wi-Fi credentials to persistent ROM (namespace 'wifi_cred')"));
    Serial.println(F("[WIFI]     ESP32 attempting connection to new network..."));
    Serial.println(F("---------------------------------------------------"));
  });

  wm.startConfigPortal(PORTAL_AP_NAME, PORTAL_AP_PASSWORD);
  WiFi.setSleep(false);
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 4, 2)
  if (WiFi.AP.enableDhcpCaptivePortal()) {
    Serial.println(F("[PORTAL]   RFC 8910 DHCP Option 114 Captive Portal URI enabled (http://192.168.4.1)"));
  }
#endif
  captivePortalRunning = true;
  lastPortalAutoRetryTime = millis();
}

// Stops the Wi-Fi Provisioning Captive Portal
void stopProvisioningPortal() {
  if (!captivePortalRunning && !wm.getConfigPortalActive()) return;
  Serial.println(F("[PORTAL]   Shutting down captive portal..."));
  if (wm.getConfigPortalActive()) {
    wm.stopConfigPortal();
  }
  if ((WiFi.getMode() & WIFI_AP) != 0) {
    WiFi.softAPdisconnect(false);
  }
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  captivePortalRunning = false;
  manualPortalRequested = false;
  wifiDisconnectedStartTime = 0;
  gracePeriodReconnectAttempted = false;
  wifiConnectionFailedReported = false;
  Serial.println(F("[PORTAL]   Captive portal closed."));
}

// Helper: connects STA to a given SSID/password and waits for both WL_CONNECTED and a valid DHCP IP
bool connectStaWithTimeout(const char* ssid, const char* pass, uint32_t timeoutMs) {
  if (!ssid || ssid[0] == '\0') return false;
  Serial.print(F("[WIFI]     Attempting connection to \""));
  Serial.print(ssid);
  Serial.println(F("\"..."));

  WiFi.mode(WIFI_STA);
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.disconnect(false);
    delay(150);
  }
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.setMinSecurity((pass && pass[0] != '\0') ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN);
  WiFi.begin(ssid, pass);

  unsigned long startWait = millis();
  while ((WiFi.status() != WL_CONNECTED || WiFi.localIP() == IPAddress(0, 0, 0, 0)) &&
         (millis() - startWait < timeoutMs)) {
    delay(250);
    Serial.print(F("."));
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
    Serial.print(F("[WIFI]     SUCCESS! Connected to \""));
    Serial.print(ssid);
    Serial.println(F("\""));
    return true;
  }

  Serial.print(F("[WIFI]     FAILED to connect to \""));
  Serial.print(ssid);
  Serial.println(F("\""));
  return false;
}

// Proactive Wi-Fi connection with fallback to hardcoded WIFI_SSID & Captive Portal
void initWiFiConnection() {
  // Never start SoftAP before trying STA Wi-Fi; keep RF config in RAM so AP never persists across reboots
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  String provSSID = wifiPrefs.getString("ssid", "");
  String provPass = wifiPrefs.getString("pass", "");
  xSemaphoreGive(nvsMutex);

  bool connected = false;

  // If secrets.h was updated for the same SSID as NVS, clear the stale NVS entry so secrets.h wins cleanly
  if (provSSID.length() > 0 && provSSID == WIFI_SSID && provPass != WIFI_PASSWORD) {
    Serial.println(F("[WIFI]     Detected updated password in secrets.h; clearing stale NVS Wi-Fi password..."));
    xSemaphoreTake(nvsMutex, portMAX_DELAY);
    wifiPrefs.remove("ssid");
    wifiPrefs.remove("pass");
    xSemaphoreGive(nvsMutex);
    provSSID = "";
    provPass = "";
  }

  // 1. Try saved / provisioned Wi-Fi credentials from ROM NVS first (if distinct from secrets.h)
  if (provSSID.length() > 0 && provSSID != WIFI_SSID) {
    Serial.println(F("---------------------------------------------------"));
    Serial.print(F("[WIFI]     Found provisioned credentials in ROM NVS: \""));
    Serial.print(provSSID);
    Serial.println(F("\""));
    connected = connectStaWithTimeout(provSSID.c_str(), provPass.c_str(), 12000);
  }

  // 2. Try default hardcoded network (#define WIFI_SSID in secrets.h)
  if (!connected) {
    Serial.println(F("---------------------------------------------------"));
    Serial.print(F("[WIFI]     Using default network from secrets.h: \""));
    Serial.print(WIFI_SSID);
    Serial.println(F("\""));
    connected = connectStaWithTimeout(WIFI_SSID, WIFI_PASSWORD, 15000);
  }

  // 3. Fallback: If neither connected, start Captive Portal and display error on LCD!
  if (!connected) {
    Serial.println(F("---------------------------------------------------"));
    Serial.println(F("[WIFI]     CRITICAL: No known Wi-Fi network could be connected!"));
    Serial.println(F("[LCD]      Displaying: \"wifi connection error\""));
    startProvisioningPortal();
  } else {
    Serial.print(F("[WIFI]     IP Address: "));
    Serial.print(WiFi.localIP());
    Serial.print(F(" | RSSI: "));
    Serial.print(WiFi.RSSI());
    Serial.println(F(" dBm"));
  }
}

// =========================================================================================
// LOCAL LAN WEB DASHBOARD (Works with or without Internet on DASHBOARD_PORT)
// =========================================================================================

String jsonEscape(const char* src) {
  if (!src) return "";
  String out;
  out.reserve(strlen(src) + 8);
  for (const char* p = src; *p; p++) {
    char c = *p;
    if (c == '\"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else if ((uint8_t)c >= 0x20) out += c;
  }
  return out;
}

const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ShelfSense Live Dashboard</title>
<style>
:root{--bg:#060913;--card:rgba(15,23,42,.86);--border:rgba(148,163,184,.14);--text:#f1f5f9;--muted:#94a3b8;--accent:#6366f1;--cyan:#06b6d4;--ok:#10b981;--warn:#f59e0b;--err:#ef4444}
*{box-sizing:border-box;margin:0;padding:0}
body{background:radial-gradient(circle at 15% 0%,#1e1b4b 0%,#060913 55%,#020617 100%);color:var(--text);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;min-height:100vh;padding:18px}
.wrap{max-width:1280px;margin:0 auto}
.topbar{display:flex;flex-wrap:wrap;gap:12px;align-items:center;justify-content:space-between;background:var(--card);border:1px solid var(--border);border-radius:18px;padding:16px 20px;margin-bottom:18px;backdrop-filter:blur(16px)}
.brand{display:flex;align-items:center;gap:12px}
.logo{width:42px;height:42px;border-radius:12px;background:linear-gradient(135deg,var(--accent),var(--cyan));display:flex;align-items:center;justify-content:center;font-weight:800;font-size:1.1rem;box-shadow:0 8px 20px -4px rgba(99,102,241,.5)}
.brand h1{font-size:1.25rem;font-weight:800;letter-spacing:-.3px}
.brand small{color:var(--muted);font-size:.78rem;display:block}
.pills{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
.pill{padding:6px 12px;border-radius:999px;font-size:.76rem;font-weight:700;border:1px solid var(--border);background:rgba(255,255,255,.04);display:inline-flex;align-items:center;gap:6px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--ok);box-shadow:0 0 8px var(--ok)}
.dot.off{background:var(--err);box-shadow:0 0 8px var(--err)}
.dot.warn{background:var(--warn);box-shadow:0 0 8px var(--warn)}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(290px,1fr));gap:16px;margin-bottom:18px}
.card{background:var(--card);border:1px solid var(--border);border-radius:18px;padding:18px;backdrop-filter:blur(16px)}
.card h2{font-size:.82rem;text-transform:uppercase;letter-spacing:.9px;color:var(--muted);margin-bottom:14px;display:flex;justify-content:space-between;align-items:center}
.lcd-box{background:linear-gradient(180deg,#0f3b24 0%,#082817 100%);border:3px solid #1e293b;border-radius:12px;padding:14px 16px;font-family:ui-monospace,SFMono-Regular,Menlo,monospace;color:#86efac;text-shadow:0 0 8px rgba(134,239,172,.45);box-shadow:inset 0 2px 12px rgba(0,0,0,.6)}
.lcd-box.dim{opacity:.45;filter:grayscale(.4)}
.lcd-line{font-size:1.05rem;line-height:1.5;min-height:1.5em;white-space:pre;overflow:hidden;text-overflow:ellipsis}
.kv{display:flex;justify-content:space-between;padding:7px 0;border-bottom:1px solid rgba(148,163,184,.08);font-size:.86rem}
.kv:last-child{border-bottom:none}
.kv span:first-child{color:var(--muted)}
.kv span:last-child{font-weight:600;text-align:right}
.badge{padding:2px 9px;border-radius:999px;font-size:.72rem;font-weight:700}
.b-ok{background:rgba(16,185,129,.16);color:#34d399;border:1px solid rgba(16,185,129,.35)}
.b-err{background:rgba(239,68,68,.16);color:#f87171;border:1px solid rgba(239,68,68,.35)}
.b-warn{background:rgba(245,158,11,.16);color:#fbbf24;border:1px solid rgba(245,158,11,.35)}
.b-info{background:rgba(99,102,241,.18);color:#a5b4fc;border:1px solid rgba(99,102,241,.35)}
.zones{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:10px}
.zone{padding:10px 6px;border-radius:10px;text-align:center;font-size:.75rem;border:1px solid var(--border);background:rgba(255,255,255,.03)}
.zone.active{background:rgba(16,185,129,.22);border-color:#10b981;color:#6ee7b7;box-shadow:0 0 16px rgba(16,185,129,.35)}
.logs-card{background:var(--card);border:1px solid var(--border);border-radius:18px;padding:18px}
.toolbar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;justify-content:space-between;margin-bottom:12px}
.filters{display:flex;flex-wrap:wrap;gap:6px}
.fbtn{background:rgba(255,255,255,.05);border:1px solid var(--border);color:var(--muted);padding:5px 11px;border-radius:999px;font-size:.75rem;font-weight:700;cursor:pointer}
.fbtn.active{background:var(--accent);color:#fff;border-color:var(--accent)}
.loglist{max-height:340px;overflow-y:auto;font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:.8rem;border:1px solid var(--border);border-radius:12px;background:rgba(2,6,23,.7)}
.logrow{display:grid;grid-template-columns:72px 74px 78px 1fr;gap:8px;padding:7px 12px;border-bottom:1px solid rgba(148,163,184,.07);align-items:center}
.logrow:last-child{border-bottom:none}
.ltime{color:#64748b}.lcat{font-weight:700}.ltag{color:var(--cyan)}.lmsg{color:#e2e8f0;word-break:break-word}
@media(max-width:640px){.logrow{grid-template-columns:62px 64px 1fr}.ltag{display:none}}
</style></head>
<body>
<div class="wrap">
  <div class="topbar">
    <div class="brand">
      <div class="logo">SS</div>
      <div>
        <h1>ShelfSense Live Dashboard</h1>
        <small id="subInfo">Connecting to ESP32...</small>
      </div>
    </div>
    <div class="pills">
      <span class="pill"><span class="dot" id="lanDot"></span><span id="lanTxt">LAN Live</span></span>
      <span class="pill"><span class="dot" id="fbDot"></span><span id="fbTxt">Cloud: --</span></span>
      <span class="pill" id="clockPill">--:--:--</span>
      <span class="pill" id="uptimePill">Uptime: --</span>
    </div>
  </div>

  <div class="grid">
    <div class="card">
      <h2>16x2 I2C LCD Live Mirror <span class="badge b-info" id="lcdStateBadge">--</span></h2>
      <div class="lcd-box" id="lcdBox">
        <div class="lcd-line" id="lcd1">ShelfSense</div>
        <div class="lcd-line" id="lcd2">Loading...</div>
      </div>
      <div style="margin-top:12px">
        <div class="kv"><span>I2C Bus</span><span id="lcdI2c">--</span></div>
        <div class="kv"><span>Backlight</span><span id="lcdBl">--</span></div>
      </div>
    </div>

    <div class="card">
      <h2>System &amp; Active Session <span class="badge b-info" id="fsmBadge">--</span></h2>
      <div class="kv"><span>Operating Mode</span><span id="sysMode">--</span></div>
      <div class="kv"><span>Active Student</span><span id="stuName">None</span></div>
      <div class="kv"><span>Student UID</span><span id="stuUid">--</span></div>
      <div class="kv"><span>Login Time</span><span id="stuTime">--</span></div>
      <div class="kv"><span>Book Scan Window</span><span id="sessTimer">--</span></div>
      <div class="kv"><span>Free Heap / CPU</span><span id="memCpu">--</span></div>
    </div>

    <div class="card">
      <h2>Sensors &amp; Indicators <span class="badge b-ok" id="rfidBadge">--</span></h2>
      <div class="kv"><span>RC522 RFID (SPI)</span><span id="rfidInfo">--</span></div>
      <div class="kv"><span>Last Card UID</span><span id="rfidLastUid">--</span></div>
      <div class="kv"><span>Last RFID Event</span><span id="rfidLastEv">--</span></div>
      <div class="kv"><span>Green LED (G25)</span><span id="gLed">--</span></div>
      <div class="kv"><span>Red LED (G26)</span><span id="rLed">--</span></div>
      <div class="kv"><span>Buzzer (G27)</span><span id="buz">--</span></div>
      <div class="kv"><span>Limit Switches</span><span id="swSum">--</span></div>
    </div>

    <div class="card">
      <h2>WS2812B Strip &amp; Storage <span class="badge b-info" id="stripBadge">60 LEDs</span></h2>
      <div class="zones" id="zonesBox">
        <div class="zone" id="z0">Zone 1<br>S1 R1 (0-14)</div>
        <div class="zone" id="z1">Zone 2<br>S1 R2 (15-29)</div>
        <div class="zone" id="z2">Zone 3<br>S2 R1 (30-44)</div>
        <div class="zone" id="z3">Zone 4<br>S2 R2 (45-59)</div>
      </div>
      <div style="margin-top:12px">
        <div class="kv"><span>Wi-Fi SSID / RSSI</span><span id="wifiInfo">--</span></div>
        <div class="kv"><span>Students / Books / Switches</span><span id="romCounts">--</span></div>
        <div class="kv"><span>Offline Logs / Queues</span><span id="qCounts">--</span></div>
      </div>
    </div>
  </div>

  <div class="logs-card">
    <div class="toolbar">
      <div class="filters">
        <button class="fbtn active" onclick="setFilter('ALL',this)">ALL</button>
        <button class="fbtn" onclick="setFilter('RFID',this)">RFID</button>
        <button class="fbtn" onclick="setFilter('SENSOR',this)">SWITCHES</button>
        <button class="fbtn" onclick="setFilter('SYSTEM',this)">SYSTEM</button>
        <button class="fbtn" onclick="setFilter('CLOUD',this)">CLOUD</button>
        <button class="fbtn" onclick="setFilter('COMMAND',this)">COMMANDS</button>
        <button class="fbtn" onclick="setFilter('ERROR',this)">ERRORS</button>
      </div>
      <span style="color:var(--muted);font-size:.78rem" id="logMeta">Auto-refresh: 1.5s</span>
    </div>
    <div class="loglist" id="logList"><div class="logrow"><span class="lmsg">Waiting for telemetry...</span></div></div>
  </div>
</div>
<script>
let curFilter='ALL', lastData=null;
function setFilter(f,btn){
  curFilter=f;
  document.querySelectorAll('.fbtn').forEach(b=>b.classList.remove('active'));
  btn.classList.add('active');
  if(lastData) renderLogs(lastData.logs);
}
function fmtUp(ms){
  let s=Math.floor(ms/1000),d=Math.floor(s/86400);s%=86400;
  let h=Math.floor(s/3600);s%=3600;let m=Math.floor(s/60);s%=60;
  return (d?d+'d ':'')+String(h).padStart(2,'0')+'h '+String(m).padStart(2,'0')+'m '+String(s).padStart(2,'0')+'s';
}
function esc(t){return String(t||'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));}
function renderLogs(logs){
  const box=document.getElementById('logList');
  const filtered=(logs||[]).filter(l=>curFilter==='ALL'||l.cat===curFilter);
  if(!filtered.length){box.innerHTML='<div class="logrow"><span class="lmsg">No logs in this category yet.</span></div>';return;}
  box.innerHTML=filtered.map(l=>{
    let c=l.cat==='ERROR'?'#f87171':(l.cat==='RFID'?'#34d399':(l.cat==='SENSOR'?'#22d3ee':(l.cat==='COMMAND'?'#fbbf24':'#a5b4fc')));
    return `<div class="logrow"><span class="ltime">${esc(l.time)}</span><span class="lcat" style="color:${c}">${esc(l.cat)}</span><span class="ltag">${esc(l.tag)}</span><span class="lmsg">${esc(l.msg)}</span></div>`;
  }).join('');
}
async function poll(){
  try{
    const r=await fetch('/api/status',{cache:'no-store'});
    const d=await r.json();
    lastData=d;
    document.getElementById('lanDot').className='dot';
    document.getElementById('lanTxt').textContent='LAN Live :'+d.system.port;
    document.getElementById('subInfo').textContent=`${d.network.ip} • ${d.network.mac} • ${d.system.ntpSynced?'IST Time':'Uptime Clock'}`;
    document.getElementById('clockPill').textContent=d.system.time;
    document.getElementById('uptimePill').textContent='Up: '+fmtUp(d.system.uptimeMs);
    const fbOn=d.network.firebaseReady;
    document.getElementById('fbDot').className='dot '+(fbOn?'':'warn');
    document.getElementById('fbTxt').textContent=fbOn?'Cloud: Online':'Cloud: Offline (Local Mode)';

    document.getElementById('lcd1').textContent=d.lcd.line1||' ';
    document.getElementById('lcd2').textContent=d.lcd.line2||' ';
    document.getElementById('lcdBox').className='lcd-box'+(d.lcd.backlight?'':' dim');
    document.getElementById('lcdI2c').textContent=d.lcd.i2cOk?('OK @ '+d.lcd.i2cAddr):'NOT FOUND';
    document.getElementById('lcdBl').textContent=d.lcd.backlight?'ON':'OFF (Auto-dimmed)';
    document.getElementById('lcdStateBadge').textContent=d.lcd.i2cOk?'I2C OK':'I2C ERR';

    document.getElementById('fsmBadge').textContent=d.system.state;
    document.getElementById('sysMode').textContent=d.system.restMode?'REST MODE':'NORMAL STANDBY';
    document.getElementById('stuName').textContent=d.session.active?d.session.studentName:'None';
    document.getElementById('stuUid').textContent=d.session.active?d.session.studentUID:'--';
    document.getElementById('stuTime').textContent=d.session.active?d.session.loginTime:'--';
    document.getElementById('sessTimer').textContent=d.session.active?(d.session.timeoutRemainSec+'s left'):'--';
    document.getElementById('memCpu').textContent=Math.round(d.system.freeHeap/1024)+' KB / '+d.system.cpuMhz+' MHz';

    const rf=d.sensors.rfid;
    document.getElementById('rfidBadge').className='badge '+(rf.online?'b-ok':'b-err');
    document.getElementById('rfidBadge').textContent=rf.online?'ONLINE':'OFFLINE';
    document.getElementById('rfidInfo').textContent=`Ver ${rf.versionHex} • Ant ${rf.antennaOn?'ON':'OFF'}`;
    document.getElementById('rfidLastUid').textContent=rf.lastUid;
    document.getElementById('rfidLastEv').textContent=rf.lastEvent;
    document.getElementById('gLed').textContent=d.sensors.greenLed.state?'HIGH (ON)':'LOW (OFF)';
    document.getElementById('rLed').textContent=d.sensors.redLed.state?'HIGH (ON)':'LOW (OFF)';
    document.getElementById('buz').textContent=d.sensors.buzzer.state?'ACTIVE':'IDLE';
    const sws=d.sensors.switches||[];
    document.getElementById('swSum').textContent=sws.map(s=>`#${s.id}(S${s.shelf}R${s.rack}:${s.present?'IN':'OUT'})`).join(' ');

    const az=d.sensors.strip.activeZone;
    document.getElementById('stripBadge').textContent=az>=0?('Zone '+(az+1)+' Lit'):'Idle (60 LEDs)';
    for(let i=0;i<4;i++){
      document.getElementById('z'+i).className='zone'+(i===az?' active':'');
    }
    document.getElementById('wifiInfo').textContent=`${d.network.ssid} (${d.network.rssi} dBm)`;
    document.getElementById('romCounts').textContent=`${d.storage.studentsCount}S / ${d.storage.booksCount}B / ${d.storage.switchesCount}SW`;
    document.getElementById('qCounts').textContent=`${d.storage.offlineLogsCount} ROM / Q:${d.storage.fsQueue}+${d.storage.cmdQueue}`;
    renderLogs(d.logs);
  }catch(e){
    document.getElementById('lanDot').className='dot off';
    document.getElementById('lanTxt').textContent='Reconnecting...';
  }
}
poll();
setInterval(poll,1500);
</script>
</body></html>)rawliteral";

void handleDashboardRoot() {
  dashboardServer.sendHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  dashboardServer.send_P(200, "text/html", DASHBOARD_HTML);
}

void handleDashboardStatus() {
  char nowBuf[32];
  getCurrentTimestamp(nowBuf, sizeof(nowBuf));
  struct tm ti;
  bool ntpOk = getLocalTime(&ti, 0);

  byte rfidVer = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
  byte rfidTx  = mfrc522.PCD_ReadRegister(MFRC522::TxControlReg);
  bool rfidOnline = (rfidVer != 0x00 && rfidVer != 0xFF);
  char verHex[8], txHex[8], lcdAddrHex[8];
  snprintf(verHex, sizeof(verHex), "0x%02X", rfidVer);
  snprintf(txHex, sizeof(txHex), "0x%02X", rfidTx);
  snprintf(lcdAddrHex, sizeof(lcdAddrHex), "0x%02X", cachedLcdI2cAddr);

  uint16_t sCount = 0, bCount = 0, offCount = 0;
  if (xSemaphoreTake(nvsMutex, pdMS_TO_TICKS(40)) == pdTRUE) {
    offCount = offlineLogsPrefs.getUShort("count", 0);
    xSemaphoreGive(nvsMutex);
  }
  sCount = (uint16_t)getAllROMUIDs().size();
  bCount = (uint16_t)getAllROMBookUIDs().size();

  int remSec = 0;
  if (currentState == WAITING_FOR_BOOK && sessionStartTime > 0) {
    unsigned long el = millis() - sessionStartTime;
    remSec = (el < SESSION_TIMEOUT_MS) ? (int)((SESSION_TIMEOUT_MS - el) / 1000) : 0;
  }

  String json;
  json.reserve(8192);
  json += "{\"system\":{";
  json += "\"uptimeMs\":" + String(millis());
  json += ",\"cpuMhz\":" + String(getCpuFrequencyMhz());
  json += ",\"freeHeap\":" + String(ESP.getFreeHeap());
  json += ",\"minFreeHeap\":" + String(ESP.getMinFreeHeap());
  json += ",\"state\":\"" + String(getStateName(currentState)) + "\"";
  json += ",\"restMode\":" + String(systemRestMode ? "true" : "false");
  json += ",\"time\":\"" + jsonEscape(nowBuf) + "\"";
  json += ",\"ntpSynced\":" + String(ntpOk ? "true" : "false");
  json += ",\"port\":" + String(DASHBOARD_PORT);

  json += "},\"session\":{";
  json += "\"active\":" + String(currentState == WAITING_FOR_BOOK ? "true" : "false");
  json += ",\"studentName\":\"" + jsonEscape(activeStudentName) + "\"";
  json += ",\"studentUID\":\"" + jsonEscape(activeStudentUID) + "\"";
  json += ",\"loginTime\":\"" + jsonEscape(activeLoginTime) + "\"";
  json += ",\"timeoutRemainSec\":" + String(remSec);

  json += "},\"lcd\":{";
  json += "\"line1\":\"" + jsonEscape(lastLcdLine1) + "\"";
  json += ",\"line2\":\"" + jsonEscape(lastLcdLine2) + "\"";
  json += ",\"backlight\":" + String(lcdBacklightOn ? "true" : "false");
  json += ",\"i2cOk\":" + String(cachedLcdI2cOk ? "true" : "false");
  json += ",\"i2cAddr\":\"" + String(lcdAddrHex) + "\"";

  json += "},\"sensors\":{";
  json += "\"rfid\":{\"online\":" + String(rfidOnline ? "true" : "false");
  json += ",\"versionHex\":\"" + String(verHex) + "\"";
  json += ",\"txCtrlHex\":\"" + String(txHex) + "\"";
  json += ",\"antennaOn\":" + String(((rfidTx & 0x03) == 0x03) ? "true" : "false");
  json += ",\"lastUid\":\"" + jsonEscape(lastRfidUID) + "\"";
  json += ",\"lastEvent\":\"" + jsonEscape(lastRfidEvent) + "\"}";
  json += ",\"greenLed\":{\"pin\":" + String(GREEN_LED_PIN) + ",\"state\":" + String(digitalRead(GREEN_LED_PIN) == HIGH ? "true" : "false") + "}";
  json += ",\"redLed\":{\"pin\":" + String(RED_LED_PIN) + ",\"state\":" + String(digitalRead(RED_LED_PIN) == HIGH ? "true" : "false") + "}";
  json += ",\"buzzer\":{\"pin\":" + String(BUZZER_PIN) + ",\"state\":" + String(digitalRead(BUZZER_PIN) == HIGH ? "true" : "false") + "}";
  json += ",\"strip\":{\"pin\":" + String(LED_STRIP_PIN) + ",\"numLeds\":" + String(NUM_LEDS) + ",\"brightness\":" + String(LED_STRIP_BRIGHTNESS) + ",\"activeZone\":" + String(activeLedZone) + "}";
  json += ",\"switches\":[";
  size_t dashSwCount = activeLimitSwitchCount;
  if (dashSwCount > MAX_LIMIT_SWITCHES) dashSwCount = MAX_LIMIT_SWITCHES;
  for (size_t i = 0; i < dashSwCount; i++) {
    bool isPresent = false;
    bool mapped = false;
    bool isActive = false;
    char docIdBuf[16] = "";
    char bookUid[32] = "";
    char bookTitle[128] = "";
    portENTER_CRITICAL(&limitSwMux);
    isPresent = limitSwitches[i].present;
    mapped = limitSwitches[i].hasMappedBook;
    isActive = limitSwitches[i].active;
    strncpy(docIdBuf, limitSwitches[i].docId, sizeof(docIdBuf) - 1);
    if (mapped) {
      strncpy(bookUid, limitSwitches[i].mappedBookUID, sizeof(bookUid) - 1);
      strncpy(bookTitle, limitSwitches[i].mappedBookTitle, sizeof(bookTitle) - 1);
    }
    portEXIT_CRITICAL(&limitSwMux);
    if (i > 0) json += ",";
    json += "{\"docId\":\"" + jsonEscape(docIdBuf) + "\"";
    json += ",\"id\":" + String(limitSwitches[i].id);
    json += ",\"pin\":" + String(limitSwitches[i].pin);
    json += ",\"pullup\":\"" + String(limitSwitches[i].hasInternalPullup ? "INTERNAL" : "EXT_10K") + "\"";
    json += ",\"active\":" + String(isActive ? "true" : "false");
    json += ",\"shelf\":" + String(limitSwitches[i].shelf);
    json += ",\"rack\":" + String(limitSwitches[i].rack);
    json += ",\"slot\":" + String(limitSwitches[i].slot);
    json += ",\"present\":" + String(isPresent ? "true" : "false");
    json += ",\"bookUid\":\"" + jsonEscape(bookUid) + "\"";
    json += ",\"bookTitle\":\"" + jsonEscape(bookTitle) + "\"}";
  }
  json += "]";

  json += "},\"network\":{";
  json += "\"wifiConnected\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false");
  json += ",\"ssid\":\"" + jsonEscape(WiFi.SSID().c_str()) + "\"";
  json += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  json += ",\"gateway\":\"" + WiFi.gatewayIP().toString() + "\"";
  json += ",\"rssi\":" + String(WiFi.RSSI());
  json += ",\"mac\":\"" + WiFi.macAddress() + "\"";
  json += ",\"firebaseReady\":" + String(firebaseReadyState ? "true" : "false");

  json += "},\"storage\":{";
  json += "\"studentsCount\":" + String(sCount);
  json += ",\"booksCount\":" + String(bCount);
  json += ",\"switchesCount\":" + String((uint16_t)getAllROMSwitchIDs().size());
  json += ",\"offlineLogsCount\":" + String(offCount);
  json += ",\"fsQueue\":" + String(firestoreQueue ? uxQueueMessagesWaiting(firestoreQueue) : 0);
  json += ",\"cmdQueue\":" + String(commandLogQueue ? uxQueueMessagesWaiting(commandLogQueue) : 0);

  json += "},\"logs\":[";
  static DashboardLogEntry snap[MAX_DASHBOARD_LOGS];
  size_t cnt = 0;
  portENTER_CRITICAL(&dashLogMux);
  cnt = dashLogCount;
  for (size_t i = 0; i < cnt; i++) {
    size_t idx = (dashLogHead + MAX_DASHBOARD_LOGS - 1 - i) % MAX_DASHBOARD_LOGS;
    snap[i] = dashLogs[idx];
  }
  portEXIT_CRITICAL(&dashLogMux);

  for (size_t i = 0; i < cnt; i++) {
    if (i > 0) json += ",";
    json += "{\"seq\":" + String(snap[i].seq);
    json += ",\"time\":\"" + jsonEscape(snap[i].time) + "\"";
    json += ",\"cat\":\"" + jsonEscape(snap[i].cat) + "\"";
    json += ",\"tag\":\"" + jsonEscape(snap[i].tag) + "\"";
    json += ",\"msg\":\"" + jsonEscape(snap[i].msg) + "\"}";
  }
  json += "]}";

  dashboardServer.sendHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  dashboardServer.send(200, "application/json", json);
}

void startDashboardServer() {
  if (WiFi.status() != WL_CONNECTED) return;

  if (!dashboardServerStarted) {
    dashboardServer.on("/", HTTP_GET, handleDashboardRoot);
    dashboardServer.on("/api/status", HTTP_GET, handleDashboardStatus);
    dashboardServer.onNotFound([]() {
      dashboardServer.sendHeader(F("Location"), F("/"), true);
      dashboardServer.send(302, F("text/plain"), "");
    });
    dashboardServer.begin();
    dashboardServerStarted = true;
  }

  if (!mdnsStarted) {
    if (MDNS.begin("shelfsense")) {
      MDNS.addService("http", "tcp", DASHBOARD_PORT);
      mdnsStarted = true;
    }
  }

  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[DASHBOARD] Local LAN Web Dashboard active on port "));
  Serial.println(DASHBOARD_PORT);
  Serial.print(F("[DASHBOARD] Open from any device on same Wi-Fi: http://"));
  Serial.print(WiFi.localIP());
  Serial.print(F(":"));
  Serial.println(DASHBOARD_PORT);
  if (mdnsStarted) {
    Serial.print(F("[DASHBOARD] Or mDNS URL: http://shelfsense.local:"));
    Serial.println(DASHBOARD_PORT);
  }
  Serial.println(F("---------------------------------------------------"));
  addDashboardLog("SYSTEM", "DASHBOARD", ("LAN Dashboard live @ http://" + WiFi.localIP().toString() + ":" + String(DASHBOARD_PORT)).c_str());
}

void handleDashboardServer() {
  if (!captivePortalRunning && WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
    if (!dashboardServerStarted) {
      startDashboardServer();
    }
    dashboardServer.handleClient();
  }
}

// Runtime Wi-Fi supervisor & non-blocking Captive Portal handler
void handleWiFiProvisioning() {
  if (captivePortalRunning) {
    wm.process();

    if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
      portalCredentialsSubmitted = false;
      Serial.println();
      Serial.println(F("==================================================="));
      Serial.println(F("[WIFI]     Connection established! Closing Captive Portal..."));
      Serial.print(F("[WIFI]     SSID: "));
      Serial.println(WiFi.SSID());
      Serial.print(F("[WIFI]     IP Address: "));
      Serial.print(WiFi.localIP());
      Serial.print(F(" | RSSI: "));
      Serial.print(WiFi.RSSI());
      Serial.println(F(" dBm"));
      Serial.println(F("==================================================="));

      showMessage("WiFi Connected! ", "Portal Closing  ");
      unsigned long waitFlush = millis();
      while (millis() - waitFlush < 1200) {
        wm.process();
        delay(50);
      }

      stopProvisioningPortal();
      startDashboardServer();
      resetSystem();
    } else if (portalCredentialsSubmitted) {
      portalCredentialsSubmitted = false;
      Serial.println(F("---------------------------------------------------"));
      Serial.println(F("[WIFI]     Connection FAILED with submitted credentials! Portal remains open."));
      Serial.println(F("---------------------------------------------------"));
      showMessage("WiFi Conn Failed", "Try Again...    ");
      unsigned long waitFail = millis();
      while (millis() - waitFail < 1800) {
        wm.process();
        delay(50);
      }
      showWiFiConnectionErrorLCD();
    } else if (!manualPortalRequested && WiFi.softAPgetStationNum() == 0 &&
               (millis() - lastPortalAutoRetryTime >= PORTAL_AUTO_RETRY_INTERVAL_MS)) {
      // No device is attached to SoftAP: silently try known Wi-Fi in background so AP closes automatically when router returns
      lastPortalAutoRetryTime = millis();
      static bool tryNvsNext = false;
      xSemaphoreTake(nvsMutex, portMAX_DELAY);
      String provSSID = wifiPrefs.getString("ssid", "");
      String provPass = wifiPrefs.getString("pass", "");
      xSemaphoreGive(nvsMutex);

      const char* targetSsid = WIFI_SSID;
      const char* targetPass = WIFI_PASSWORD;
      if (tryNvsNext && provSSID.length() > 0 && provSSID != WIFI_SSID) {
        targetSsid = provSSID.c_str();
        targetPass = provPass.c_str();
      }
      tryNvsNext = !tryNvsNext;

      Serial.print(F("[PORTAL]   No AP clients attached; background-checking \""));
      Serial.print(targetSsid);
      Serial.println(F("\"..."));
      WiFi.mode(WIFI_AP_STA);
      WiFi.begin(targetSsid, targetPass);
    }
  } else {
    // Portal is not active. Monitor Wi-Fi connection health.
    if (WiFi.status() != WL_CONNECTED) {
      if (wifiDisconnectedStartTime == 0) {
        wifiDisconnectedStartTime = millis();
        gracePeriodReconnectAttempted = false;
        Serial.println(F("[WIFI]     Wi-Fi disconnected! Starting 30s reconnection grace period..."));
      } else {
        unsigned long offlineMs = millis() - wifiDisconnectedStartTime;
        if (!gracePeriodReconnectAttempted && offlineMs >= (WIFI_DISCONNECT_GRACE_PERIOD_MS / 2)) {
          gracePeriodReconnectAttempted = true;
          Serial.println(F("[WIFI]     Still offline after 15s; trying fallback Wi-Fi reconnect..."));
          WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        } else if (offlineMs >= WIFI_DISCONNECT_GRACE_PERIOD_MS) {
          Serial.println(F("[WIFI]     Wi-Fi offline > 30 seconds! Network appears unavailable."));
          startProvisioningPortal();
        }
      }
    } else {
      if (wifiDisconnectedStartTime != 0) {
        wifiDisconnectedStartTime = 0;
        gracePeriodReconnectAttempted = false;
        Serial.println(F("[WIFI]     Wi-Fi connection restored during grace period!"));
        WiFi.setSleep(false);
      }
    }
  }
}

// Resets system back to the default student check-in state (turns off all LEDs & LED strip)
void resetSystem(bool showSplash) {
  SystemState previousState = currentState;
  currentState = WAITING_FOR_STUDENT;
  sessionStartTime = 0; // Reset session inactivity timer
  lastSessionSecondLogged = 0;

  // Clear active authenticated student credentials
  activeStudentName[0] = '\0';
  activeStudentUID[0]  = '\0';
  activeLoginTime[0]   = '\0';

  // Ensure indicator LEDs and WS2812B LED strip are OFF in standby
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, LOW);
  clearLedStrip();

  if (previousState != WAITING_FOR_STUDENT) {
    logStateTransition(previousState, WAITING_FOR_STUDENT);
  } else {
    logInfo(F("System reset to ready state (waiting for student ID)"));
  }

  // If Wi-Fi is currently in error/portal state, show required single error line on LCD
  if (WiFi.status() != WL_CONNECTED && (captivePortalRunning || wifiConnectionFailedReported)) {
    showWiFiConnectionErrorLCD();
  } else {
    if (showSplash) {
      // Show "ShelfSense Ready" for 1.8 seconds, then transition to steady "Please Tap Your Student ID Card"
      showMessage("ShelfSense Ready", " Smart Library  ");
      delay(1800);
    }
    showMessage("Please Tap Your ", "Student ID Card ");
  }
}

// SUCCESS FEEDBACK: Short buzzer chirp + Green LED flash SIMULTANEOUSLY
void indicateSuccess(int times = 1, int durationMs = 150) {
  Serial.print(F("[FEEDBACK] SUCCESS -> Green LED + Buzzer ("));
  Serial.print(times);
  Serial.print(F(" pulse(s) @ "));
  Serial.print(durationMs);
  Serial.println(F(" ms simultaneously)"));

  for (int i = 0; i < times; i++) {
    digitalWrite(GREEN_LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    delay(durationMs);

    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);

    if (i < times - 1) {
      delay(100);
    }
  }
}

// EMERGENCY ERROR FEEDBACK: Rapid Red LED + Buzzer pulsing alarm for unrecognized/invalid tags (2 seconds)
void showEmergencyAlarm(const char* line1, const char* line2, const char* serialReason) {
  Serial.print(F("[ERROR]    EMERGENCY ALARM TRIGGERED: "));
  Serial.println(serialReason);
  showMessage(line1, line2);
  delay(25); // Allow I2C LCD controller to finish latching before high-current buzzer pulses

  Serial.println(F("[FEEDBACK] EMERGENCY ALARM -> 10 rapid pulses (Red LED + Buzzer) across 2 seconds!"));

  // Rapid alarm: 10 fast pulses (100ms ON, 100ms OFF) = 2000ms (2 seconds)
  for (int i = 0; i < 10; i++) {
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);

    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }

  // Re-assert LCD screen after buzzer pulses so any voltage transient cannot blank the message
  delay(15);
  lcdWriteScreen16x2(line1, line2);
  lcd.backlight();
  delay(1200); // Allow user time to read the message on LCD
}

// STANDARD ERROR FEEDBACK: Red LED + Buzzer pulsing simultaneously (2 beeps @ 180 ms)
void showError(const char* line1, const char* line2, const char* serialReason) {
  Serial.print(F("[WARN]     NOTICE: "));
  Serial.println(serialReason);
  showMessage(line1, line2);
  delay(25); // Allow I2C LCD controller to finish latching before buzzer pulses

  Serial.println(F("[FEEDBACK] ERROR -> Red LED + Buzzer pulsing (2 beeps @ 180 ms)"));

  for (int i = 0; i < 2; i++) {
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    delay(180);

    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    if (i < 1) {
      delay(120);
    }
  }

  // Re-assert LCD message after inductive buzzer load settles, then hold cleanly for 2.5s
  delay(15);
  lcdWriteScreen16x2(line1, line2);
  lcd.backlight();
  unsigned long waitEnd = millis() + 2500;
  while (millis() < waitEnd) {
    updateLimitSwitches();
    handleDashboardServer();
    delay(25);
  }
}

// =========================================================================================
// SECTION 8: RFID & DATABASE LOOKUP FUNCTIONS
// =========================================================================================

// Fills outBuffer with formatted uppercase HEX UID (e.g. "37E09604")
void readCardUID(char* outBuffer, size_t maxLen) {
  outBuffer[0] = '\0';
  size_t offset = 0;
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (offset + 2 < maxLen) {
      snprintf(outBuffer + offset, maxLen - offset, "%02X", mfrc522.uid.uidByte[i]);
      offset += 2;
    }
  }

  // Log card technical details to Serial Monitor
  MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[RFID]     Card Detected! UID: "));
  Serial.print(outBuffer);
  Serial.print(F(" | Size: "));
  Serial.print(mfrc522.uid.size);
  Serial.print(F(" bytes | PICC Type: "));
  Serial.println(mfrc522.PICC_GetTypeName(piccType));
  Serial.print(F("[RFID]     Current System State: "));
  Serial.println(getStateName(currentState));

  // Halt card to prevent repeated reads in the same pass
  mfrc522.PICC_HaltA();
}

// =========================================================================================
// SECTION 8: OFFLINE-FIRST ROSTER SYNC & VERIFICATION (FIRESTORE & NVS FLASH)
// =========================================================================================

// Retrieve student record from persistent ROM (Preferences NVS)
bool getStudentFromROM(const char* uid, StudentRecord& outRecord) {
  if (!uid || uid[0] == '\0') return false;
  String cleanUID = String(uid);
  cleanUID.trim();
  cleanUID.toUpperCase();

  String val = "";
  bool found = false;

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  if (studentPrefs.isKey(cleanUID.c_str())) {
    val = studentPrefs.getString(cleanUID.c_str(), "");
    found = (val.length() > 0);
  }
  xSemaphoreGive(nvsMutex);

  if (!found) {
    return false;
  }

  int sep = val.indexOf('|');
  if (sep >= 0) {
    String nameStr = val.substring(0, sep);
    nameStr.trim();
    strncpy(outRecord.name, nameStr.c_str(), sizeof(outRecord.name) - 1);
    outRecord.name[sizeof(outRecord.name) - 1] = '\0';
    String actStr = val.substring(sep + 1);
    actStr.trim();
    outRecord.active = (actStr == "1" || actStr == "true");
  } else {
    strncpy(outRecord.name, val.c_str(), sizeof(outRecord.name) - 1);
    outRecord.name[sizeof(outRecord.name) - 1] = '\0';
    outRecord.active = true;
  }
  return true;
}

// Stores or updates student credentials & active status in persistent ROM (NVS)
void saveStudentToROM(const char* uid, const char* name, bool active) {
  if (!uid || uid[0] == '\0' || !name || name[0] == '\0') return;
  String cleanUID = String(uid);
  cleanUID.trim();
  cleanUID.toUpperCase();

  String val = String(name) + "|" + (active ? "1" : "0");

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  studentPrefs.putString(cleanUID.c_str(), val);

  // Maintain UID in __uids__ list
  String uids = studentPrefs.getString("__uids__", "");
  bool exists = false;
  int start = 0;
  while (start < uids.length()) {
    int comma = uids.indexOf(',', start);
    String token = (comma >= 0) ? uids.substring(start, comma) : uids.substring(start);
    token.trim();
    if (token == cleanUID) {
      exists = true;
      break;
    }
    if (comma < 0) break;
    start = comma + 1;
  }
  if (!exists) {
    if (uids.length() > 0) uids += ",";
    uids += cleanUID;
    studentPrefs.putString("__uids__", uids);
  }
  xSemaphoreGive(nvsMutex);
}

// Removes a student from persistent ROM (NVS)
void removeStudentFromROM(const char* uid) {
  if (!uid || uid[0] == '\0') return;
  String cleanUID = String(uid);
  cleanUID.trim();
  cleanUID.toUpperCase();

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  studentPrefs.remove(cleanUID.c_str());

  String uids = studentPrefs.getString("__uids__", "");
  if (uids.length() > 0) {
    String newUids = "";
    int start = 0;
    while (start < uids.length()) {
      int comma = uids.indexOf(',', start);
      String token = (comma >= 0) ? uids.substring(start, comma) : uids.substring(start);
      token.trim();
      if (token.length() > 0 && token != cleanUID) {
        if (newUids.length() > 0) newUids += ",";
        newUids += token;
      }
      if (comma < 0) break;
      start = comma + 1;
    }
    studentPrefs.putString("__uids__", newUids);
  }
  xSemaphoreGive(nvsMutex);
}

// Reads all student UIDs currently indexed in persistent ROM (NVS)
std::vector<String> getAllROMUIDs() {
  std::vector<String> list;
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  String uids = studentPrefs.getString("__uids__", "");
  xSemaphoreGive(nvsMutex);
  int start = 0;
  while (start < uids.length()) {
    int comma = uids.indexOf(',', start);
    String token = (comma >= 0) ? uids.substring(start, comma) : uids.substring(start);
    token.trim();
    if (token.length() > 0) {
      list.push_back(token);
    }
    if (comma < 0) break;
    start = comma + 1;
  }
  return list;
}

// Retrieve book record from persistent ROM (Preferences NVS)
bool getBookFromROM(const char* uid, BookRecord& outRecord) {
  if (!uid || uid[0] == '\0') return false;
  String cleanUID = String(uid);
  cleanUID.trim();
  cleanUID.toUpperCase();

  String val = "";
  bool foundInNVS = false;

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  if (bookPrefs.isKey(cleanUID.c_str())) {
    val = bookPrefs.getString(cleanUID.c_str(), "");
    foundInNVS = (val.length() > 0);
  }
  xSemaphoreGive(nvsMutex);

  if (foundInNVS) {
    // Parse format: title|shelf|rack|active(|slot) from right to left
    int pipeCount = 0;
    for (int i = 0; i < (int)val.length(); i++) {
      if (val[i] == '|') pipeCount++;
    }

    int actEnd = val.length();
    outRecord.slot = 0;
    if (pipeCount >= 4) {
      int p4 = val.lastIndexOf('|');
      if (p4 >= 0) {
        String slotStr = val.substring(p4 + 1);
        slotStr.trim();
        outRecord.slot = (uint8_t)slotStr.toInt();
        actEnd = p4;
      }
    }

    int p3 = val.lastIndexOf('|', actEnd - 1);
    if (p3 >= 0) {
      String actStr = val.substring(p3 + 1, actEnd);
      actStr.trim();
      outRecord.active = (actStr == "1" || actStr == "true");

      int p2 = val.lastIndexOf('|', p3 - 1);
      if (p2 >= 0) {
        String rackStr = val.substring(p2 + 1, p3);
        rackStr.trim();
        outRecord.rack = (uint8_t)rackStr.toInt();

        int p1 = val.lastIndexOf('|', p2 - 1);
        if (p1 >= 0) {
          String shelfStr = val.substring(p1 + 1, p2);
          shelfStr.trim();
          outRecord.shelf = (uint8_t)shelfStr.toInt();

          String titleStr = val.substring(0, p1);
          titleStr.trim();
          strncpy(outRecord.title, titleStr.c_str(), sizeof(outRecord.title) - 1);
          outRecord.title[sizeof(outRecord.title) - 1] = '\0';
          return true;
        }
      }
    }
    Serial.print(F("[BOOK-ROM] WARN: Malformed NVS entry for UID ["));
    Serial.print(cleanUID);
    Serial.println(F("]; ignoring record."));
    return false;
  }

  return false;
}

// Stores or updates book metadata in persistent ROM (NVS)
void saveBookToROM(const char* uid, const char* title, uint8_t shelf, uint8_t rack, bool active, uint8_t slot) {
  if (!uid || uid[0] == '\0' || !title || title[0] == '\0') return;
  String cleanUID = String(uid);
  cleanUID.trim();
  cleanUID.toUpperCase();

  String val = String(title) + "|" + String(shelf) + "|" + String(rack) + "|" + (active ? "1" : "0") + "|" + String(slot);

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  bookPrefs.putString(cleanUID.c_str(), val);

  // Maintain UID in __uids__ list
  String uids = bookPrefs.getString("__uids__", "");
  bool exists = false;
  int start = 0;
  while (start < uids.length()) {
    int comma = uids.indexOf(',', start);
    String token = (comma >= 0) ? uids.substring(start, comma) : uids.substring(start);
    token.trim();
    if (token == cleanUID) {
      exists = true;
      break;
    }
    if (comma < 0) break;
    start = comma + 1;
  }
  if (!exists) {
    if (uids.length() > 0) uids += ",";
    uids += cleanUID;
    bookPrefs.putString("__uids__", uids);
  }
  xSemaphoreGive(nvsMutex);
  refreshBookSwitchMappings();
}

// Removes a book from persistent ROM (NVS)
void removeBookFromROM(const char* uid) {
  if (!uid || uid[0] == '\0') return;
  String cleanUID = String(uid);
  cleanUID.trim();
  cleanUID.toUpperCase();

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  bookPrefs.remove(cleanUID.c_str());

  String uids = bookPrefs.getString("__uids__", "");
  if (uids.length() > 0) {
    String newUids = "";
    int start = 0;
    while (start < uids.length()) {
      int comma = uids.indexOf(',', start);
      String token = (comma >= 0) ? uids.substring(start, comma) : uids.substring(start);
      token.trim();
      if (token.length() > 0 && token != cleanUID) {
        if (newUids.length() > 0) newUids += ",";
        newUids += token;
      }
      if (comma < 0) break;
      start = comma + 1;
    }
    bookPrefs.putString("__uids__", newUids);
  }
  xSemaphoreGive(nvsMutex);
}

// Reads all book UIDs currently indexed in persistent ROM (NVS)
std::vector<String> getAllROMBookUIDs() {
  std::vector<String> list;
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  String uids = bookPrefs.getString("__uids__", "");
  xSemaphoreGive(nvsMutex);
  int start = 0;
  while (start < uids.length()) {
    int comma = uids.indexOf(',', start);
    String token = (comma >= 0) ? uids.substring(start, comma) : uids.substring(start);
    token.trim();
    if (token.length() > 0) {
      list.push_back(token);
    }
    if (comma < 0) break;
    start = comma + 1;
  }
  return list;
}

// Validates that a GPIO number is safe and exposed on ESP32 for limit-switch input
bool isSafeEsp32SwitchPin(uint8_t pin) {
  if (pin > 39) return false;
  if (pin == 0 || pin == 1 || pin == 3) return false;                 // BOOT, TX0, RX0
  if (pin >= 6 && pin <= 11) return false;                            // Internal SPI flash
  if (pin == 20 || pin == 24 || (pin >= 28 && pin <= 31)) return false; // Unexposed pads
  if (pin == 37 || pin == 38) return false;                           // Unexposed pads
  if (pin == RST_PIN || pin == SS_PIN) return false;                  // RC522 control
  if (pin == 18 || pin == 19 || pin == 23) return false;              // VSPI bus
  if (pin == 21 || pin == 22) return false;                           // I2C LCD bus
  if (pin == BUZZER_PIN || pin == RED_LED_PIN || pin == GREEN_LED_PIN) return false;
  if (pin == LED_STRIP_PIN) return false;                             // WS2812B DIN
  return true;
}

// Retrieve switch config entry from persistent ROM (Preferences NVS namespace "switches")
bool getSwitchFromROM(const char* docId, SwitchConfigEntry& outEntry) {
  if (!docId || docId[0] == '\0') return false;
  String cleanId = String(docId);
  cleanId.trim();
  cleanId.toUpperCase();

  String val = "";
  bool found = false;
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  if (switchPrefs.isKey(cleanId.c_str())) {
    val = switchPrefs.getString(cleanId.c_str(), "");
    found = (val.length() > 0);
  }
  xSemaphoreGive(nvsMutex);

  if (!found) return false;

  // Format: id|pin|hasInternalPullup|shelf|rack|slot|active|bookUID
  int p[7];
  int from = 0;
  for (int i = 0; i < 7; i++) {
    p[i] = val.indexOf('|', from);
    if (p[i] < 0) return false;
    from = p[i] + 1;
  }

  outEntry.docId = cleanId;
  outEntry.id = (uint8_t)val.substring(0, p[0]).toInt();
  outEntry.pin = (uint8_t)val.substring(p[0] + 1, p[1]).toInt();
  String puStr = val.substring(p[1] + 1, p[2]);
  puStr.trim();
  outEntry.hasInternalPullup = (puStr == "1" || puStr == "true");
  if (outEntry.pin == 34 || outEntry.pin == 35 || outEntry.pin == 36 || outEntry.pin == 39) {
    outEntry.hasInternalPullup = false; // Input-only pins have NO internal pull-up
  }
  outEntry.shelf = (uint8_t)val.substring(p[2] + 1, p[3]).toInt();
  outEntry.rack  = (uint8_t)val.substring(p[3] + 1, p[4]).toInt();
  outEntry.slot  = (uint8_t)val.substring(p[4] + 1, p[5]).toInt();
  String actStr = val.substring(p[5] + 1, p[6]);
  actStr.trim();
  outEntry.active = (actStr == "1" || actStr == "true");
  outEntry.bookUID = val.substring(p[6] + 1);
  outEntry.bookUID.trim();
  outEntry.bookUID.toUpperCase();
  return true;
}

// Stores or updates a switch configuration entry in persistent ROM ("switches")
void saveSwitchToROM(const SwitchConfigEntry& entry) {
  if (entry.docId.length() == 0) return;
  String cleanId = entry.docId;
  cleanId.trim();
  cleanId.toUpperCase();
  String cleanBook = entry.bookUID;
  cleanBook.trim();
  cleanBook.toUpperCase();
  bool effectivePullup = entry.hasInternalPullup &&
                         !(entry.pin == 34 || entry.pin == 35 || entry.pin == 36 || entry.pin == 39);

  String val = String(entry.id) + "|" + String(entry.pin) + "|" + (effectivePullup ? "1" : "0") + "|" +
               String(entry.shelf) + "|" + String(entry.rack) + "|" + String(entry.slot) + "|" +
               (entry.active ? "1" : "0") + "|" + cleanBook;

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  switchPrefs.putString(cleanId.c_str(), val);
  String ids = switchPrefs.getString("__uids__", "");
  bool exists = false;
  int start = 0;
  while (start < ids.length()) {
    int comma = ids.indexOf(',', start);
    String token = (comma >= 0) ? ids.substring(start, comma) : ids.substring(start);
    token.trim();
    if (token == cleanId) {
      exists = true;
      break;
    }
    if (comma < 0) break;
    start = comma + 1;
  }
  if (!exists) {
    if (ids.length() > 0) ids += ",";
    ids += cleanId;
    switchPrefs.putString("__uids__", ids);
  }
  xSemaphoreGive(nvsMutex);
}

// Removes a switch configuration entry from persistent ROM ("switches")
void removeSwitchFromROM(const char* docId) {
  if (!docId || docId[0] == '\0') return;
  String cleanId = String(docId);
  cleanId.trim();
  cleanId.toUpperCase();

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  switchPrefs.remove(cleanId.c_str());
  String ids = switchPrefs.getString("__uids__", "");
  if (ids.length() > 0) {
    String newIds = "";
    int start = 0;
    while (start < ids.length()) {
      int comma = ids.indexOf(',', start);
      String token = (comma >= 0) ? ids.substring(start, comma) : ids.substring(start);
      token.trim();
      if (token.length() > 0 && token != cleanId) {
        if (newIds.length() > 0) newIds += ",";
        newIds += token;
      }
      if (comma < 0) break;
      start = comma + 1;
    }
    switchPrefs.putString("__uids__", newIds);
  }
  xSemaphoreGive(nvsMutex);
}

// Reads all switch doc IDs currently indexed in persistent ROM ("switches")
std::vector<String> getAllROMSwitchIDs() {
  std::vector<String> list;
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  String ids = switchPrefs.getString("__uids__", "");
  xSemaphoreGive(nvsMutex);
  int start = 0;
  while (start < ids.length()) {
    int comma = ids.indexOf(',', start);
    String token = (comma >= 0) ? ids.substring(start, comma) : ids.substring(start);
    token.trim();
    if (token.length() > 0) {
      list.push_back(token);
    }
    if (comma < 0) break;
    start = comma + 1;
  }
  return list;
}

// Builds SwitchConfigEntry vector from DEFAULT_LIMIT_SWITCHES[] in include/shelf_mapping.h
std::vector<SwitchConfigEntry> getDefaultSwitchEntries() {
  std::vector<SwitchConfigEntry> defaults;
  for (size_t i = 0; i < NUM_DEFAULT_LIMIT_SWITCHES; i++) {
    SwitchConfigEntry e;
    e.docId = String(DEFAULT_LIMIT_SWITCHES[i].docId);
    e.id = DEFAULT_LIMIT_SWITCHES[i].id;
    e.pin = DEFAULT_LIMIT_SWITCHES[i].pin;
    e.hasInternalPullup = DEFAULT_LIMIT_SWITCHES[i].hasInternalPullup;
    e.shelf = DEFAULT_LIMIT_SWITCHES[i].shelf;
    e.rack = DEFAULT_LIMIT_SWITCHES[i].rack;
    e.slot = DEFAULT_LIMIT_SWITCHES[i].slot;
    e.bookUID = String(DEFAULT_LIMIT_SWITCHES[i].pinnedBookUID);
    e.active = DEFAULT_LIMIT_SWITCHES[i].active;
    defaults.push_back(e);
  }
  return defaults;
}

// Seeds DEFAULT_LIMIT_SWITCHES[] into NVS "switches" (used on first boot when NVS is empty)
void seedDefaultSwitchesToROM() {
  std::vector<SwitchConfigEntry> defaults = getDefaultSwitchEntries();
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  switchPrefs.clear();
  String newIds = "";
  for (size_t i = 0; i < defaults.size(); i++) {
    const SwitchConfigEntry& e = defaults[i];
    String val = String(e.id) + "|" + String(e.pin) + "|" + (e.hasInternalPullup ? "1" : "0") + "|" +
                 String(e.shelf) + "|" + String(e.rack) + "|" + String(e.slot) + "|" +
                 (e.active ? "1" : "0") + "|" + e.bookUID;
    switchPrefs.putString(e.docId.c_str(), val);
    if (newIds.length() > 0) newIds += ",";
    newIds += e.docId;
  }
  switchPrefs.putString("__uids__", newIds);
  xSemaphoreGive(nvsMutex);
  Serial.print(F("[SWITCH-ROM] Seeded "));
  Serial.print(defaults.size());
  Serial.println(F(" default switch entries (SW1..SWN) into NVS 'switches' from shelf_mapping.h."));
}

// Seeds DEFAULT_LIMIT_SWITCHES[] to Firestore 'switches_connection' when collection is empty (Core 0 only)
bool seedDefaultSwitchesToCloud() {
  std::vector<SwitchConfigEntry> defaults = getDefaultSwitchEntries();
  bool allOk = true;
  Serial.print(F("[SWITCH-SYNC] Firestore 'switches_connection' is empty. Seeding "));
  Serial.print(defaults.size());
  Serial.println(F(" default switch doc(s)..."));

  for (size_t i = 0; i < defaults.size(); i++) {
    if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
      allOk = false;
      break;
    }
    const SwitchConfigEntry& e = defaults[i];
    FirebaseJson content;
    content.set("fields/id/integerValue", String(e.id));
    content.set("fields/pin/integerValue", String(e.pin));
    content.set("fields/pullup/stringValue", e.hasInternalPullup ? "INPUT_PULLUP" : "INPUT");
    content.set("fields/shelf/integerValue", String(e.shelf));
    content.set("fields/rack/integerValue", String(e.rack));
    content.set("fields/slot/integerValue", String(e.slot));
    content.set("fields/bookUID/stringValue", e.bookUID);
    content.set("fields/active/booleanValue", e.active);
    content.set("fields/wiring/stringValue", "SERIES_AND_C_NO");

    if (Firebase.Firestore.createDocument(&fbdo, FIREBASE_PROJECT_ID, "", FIRESTORE_SWITCHES, e.docId.c_str(), content.raw(), "")) {
      int code = fbdo.httpCode();
      if (code == 200 || code == 409) {
        Serial.print(F("[SWITCH-SYNC] Seeded '"));
        Serial.print(e.docId);
        Serial.print(F("' (GPIO "));
        Serial.print(e.pin);
        Serial.print(F(", S"));
        Serial.print(e.shelf);
        Serial.print(F("R"));
        Serial.print(e.rack);
        Serial.print(F("#"));
        Serial.print(e.slot);
        Serial.println(code == 200 ? F(") -> OK") : F(") -> already exists"));
      } else {
        allOk = false;
        Serial.print(F("[SWITCH-SYNC] Seed failed for '"));
        Serial.print(e.docId);
        Serial.print(F("' HTTP "));
        Serial.println(code);
      }
    } else {
      allOk = false;
      Serial.print(F("[SWITCH-SYNC] Seed failed for '"));
      Serial.print(e.docId);
      Serial.print(F("' HTTP "));
      Serial.print(fbdo.httpCode());
      Serial.print(F(" | "));
      Serial.println(fbdo.errorReason());
      fbdo.clear();
    }
    vTaskDelay(pdMS_TO_TICKS(80));
  }
  return allOk;
}

// Applies sorted switch config list into live limitSwitches[] runtime table & configures safe pinMode
void applySwitchesFromList(const std::vector<SwitchConfigEntry>& list) {
  std::vector<SwitchConfigEntry> valid;
  for (size_t i = 0; i < list.size() && valid.size() < MAX_LIMIT_SWITCHES; i++) {
    SwitchConfigEntry e = list[i];
    if (!isSafeEsp32SwitchPin(e.pin)) {
      Serial.print(F("[LIMIT-SW] WARN: Ignoring unsafe/conflicting GPIO "));
      Serial.print(e.pin);
      Serial.print(F(" on '"));
      Serial.print(e.docId);
      Serial.println(F("'"));
      continue;
    }
    if (e.pin == 34 || e.pin == 35 || e.pin == 36 || e.pin == 39) {
      e.hasInternalPullup = false;
    }
    valid.push_back(e);
  }

  std::sort(valid.begin(), valid.end(), [](const SwitchConfigEntry& a, const SwitchConfigEntry& b) {
    if (a.id != b.id) return a.id < b.id;
    return a.docId < b.docId;
  });

  // Configure pinMode outside critical section for all active safe pins
  for (size_t i = 0; i < valid.size(); i++) {
    if (!valid[i].active) continue;
    if (valid[i].hasInternalPullup) {
      // GPIOs with internal pull-up (on 30-pin: 13,12,14,15,16,17,32,33; GPIO 12 MTDI: NO ext pull-up!)
      pinMode(valid[i].pin, INPUT_PULLUP);
    } else {
      // Input-only GPIOs 34, 35, 36, 39 — REQUIRE external 10kΩ pull-up resistors to 3.3V!
      pinMode(valid[i].pin, INPUT);
    }
  }
  delay(5); // Allow internal pull-ups to settle before initial reads

  unsigned long nowMs = millis();
  portENTER_CRITICAL(&limitSwMux);
  for (size_t i = 0; i < valid.size(); i++) {
    LimitSwitchSlot& dst = limitSwitches[i];
    strncpy(dst.docId, valid[i].docId.c_str(), sizeof(dst.docId) - 1);
    dst.docId[sizeof(dst.docId) - 1] = '\0';
    dst.id = valid[i].id;
    dst.pin = valid[i].pin;
    dst.hasInternalPullup = valid[i].hasInternalPullup;
    dst.shelf = valid[i].shelf;
    dst.rack = valid[i].rack;
    dst.slot = valid[i].slot;
    strncpy(dst.pinnedBookUID, valid[i].bookUID.c_str(), sizeof(dst.pinnedBookUID) - 1);
    dst.pinnedBookUID[sizeof(dst.pinnedBookUID) - 1] = '\0';
    dst.active = valid[i].active;
    dst.mappedBookUID[0] = '\0';
    dst.mappedBookTitle[0] = '\0';
    dst.hasMappedBook = false;
    bool isPresent = dst.active ? (digitalRead(dst.pin) == LIMIT_SW_ACTIVE_STATE) : false;
    dst.rawState = isPresent;
    dst.present = isPresent;
    dst.lastChangeMs = nowMs;
  }
  activeLimitSwitchCount = valid.size();
  portEXIT_CRITICAL(&limitSwMux);
}

// Maps all synced books 1-to-1 onto active physical limit switch slots by Firestore bookUID, static map, or (shelf, rack)
void refreshBookSwitchMappings() {
  size_t swCount = activeLimitSwitchCount;
  if (swCount > MAX_LIMIT_SWITCHES) swCount = MAX_LIMIT_SWITCHES;

  std::vector<String> bookUids = getAllROMBookUIDs();
  struct SortableBook {
    String uid;
    BookRecord rec;
  };
  std::vector<SortableBook> books;
  for (size_t i = 0; i < bookUids.size(); i++) {
    BookRecord rec;
    if (getBookFromROM(bookUids[i].c_str(), rec)) {
      SortableBook sb;
      sb.uid = bookUids[i];
      sb.rec = rec;
      books.push_back(sb);
    }
  }

  // Deterministic ordering by title (case-insensitive) then UID so slots map predictably
  std::sort(books.begin(), books.end(), [](const SortableBook& a, const SortableBook& b) {
    int cmp = strcasecmp(a.rec.title, b.rec.title);
    if (cmp != 0) return cmp < 0;
    return a.uid < b.uid;
  });

  struct MappedSlot {
    char uid[32];
    char title[128];
  };
  std::vector<bool> swAssigned(swCount, false);
  std::vector<bool> bookAssigned(books.size(), false);
  std::vector<MappedSlot> mappedSlots(swCount);
  for (size_t s = 0; s < swCount; s++) {
    mappedSlots[s].uid[0] = '\0';
    mappedSlots[s].title[0] = '\0';
  }

  // Pass 1a: Honor explicit 'bookUID' pinning synced from Firestore 'switches_connection'
  for (size_t s = 0; s < swCount; s++) {
    if (!limitSwitches[s].active || limitSwitches[s].pinnedBookUID[0] == '\0') continue;
    String pinUid = String(limitSwitches[s].pinnedBookUID);
    pinUid.trim();
    pinUid.toUpperCase();
    if (pinUid.length() == 0) continue;

    swAssigned[s] = true;
    strncpy(mappedSlots[s].uid, pinUid.c_str(), sizeof(mappedSlots[s].uid) - 1);
    mappedSlots[s].uid[sizeof(mappedSlots[s].uid) - 1] = '\0';

    bool matchedRom = false;
    for (size_t i = 0; i < books.size(); i++) {
      if (books[i].uid == pinUid) {
        bookAssigned[i] = true;
        matchedRom = true;
        strncpy(mappedSlots[s].title, books[i].rec.title, sizeof(mappedSlots[s].title) - 1);
        mappedSlots[s].title[sizeof(mappedSlots[s].title) - 1] = '\0';
        break;
      }
    }
    if (!matchedRom) {
      strncpy(mappedSlots[s].title, "(Pinned UID)", sizeof(mappedSlots[s].title) - 1);
      mappedSlots[s].title[sizeof(mappedSlots[s].title) - 1] = '\0';
    }
  }

  // Pass 1b: Honor static fallback overrides from include/shelf_mapping.h (BOOK_SWITCH_MAP[])
  for (size_t p = 0; p < NUM_BOOK_SWITCH_PINS; p++) {
    uint8_t swId = BOOK_SWITCH_MAP[p].switchId;
    const char* rawUid = BOOK_SWITCH_MAP[p].bookUID;
    if (!rawUid || rawUid[0] == '\0') continue;

    String pinUid = String(rawUid);
    pinUid.trim();
    pinUid.toUpperCase();
    if (pinUid.length() == 0) continue;

    int idx = -1;
    for (size_t s = 0; s < swCount; s++) {
      if (limitSwitches[s].id == swId && limitSwitches[s].active) {
        idx = (int)s;
        break;
      }
    }
    if (idx < 0 || swAssigned[idx]) continue;

    swAssigned[idx] = true;
    strncpy(mappedSlots[idx].uid, pinUid.c_str(), sizeof(mappedSlots[idx].uid) - 1);
    mappedSlots[idx].uid[sizeof(mappedSlots[idx].uid) - 1] = '\0';

    bool matchedRom = false;
    for (size_t i = 0; i < books.size(); i++) {
      if (books[i].uid == pinUid) {
        bookAssigned[i] = true;
        matchedRom = true;
        strncpy(mappedSlots[idx].title, books[i].rec.title, sizeof(mappedSlots[idx].title) - 1);
        mappedSlots[idx].title[sizeof(mappedSlots[idx].title) - 1] = '\0';
        break;
      }
    }
    if (!matchedRom) {
      strncpy(mappedSlots[idx].title, "(Pinned UID)", sizeof(mappedSlots[idx].title) - 1);
      mappedSlots[idx].title[sizeof(mappedSlots[idx].title) - 1] = '\0';
    }
  }

  // Pass 2: Honor explicit 'slot'/'switch' assignments from Firestore 'book_names'
  for (size_t i = 0; i < books.size(); i++) {
    if (bookAssigned[i]) continue;
    uint8_t explicitSlot = books[i].rec.slot;
    if (explicitSlot >= 1) {
      int idx = -1;
      for (size_t s = 0; s < swCount; s++) {
        if (limitSwitches[s].id == explicitSlot && limitSwitches[s].active) {
          idx = (int)s;
          break;
        }
      }
      if (idx >= 0 && !swAssigned[idx]) {
        swAssigned[idx] = true;
        bookAssigned[i] = true;
        strncpy(mappedSlots[idx].uid, books[i].uid.c_str(), sizeof(mappedSlots[idx].uid) - 1);
        mappedSlots[idx].uid[sizeof(mappedSlots[idx].uid) - 1] = '\0';
        strncpy(mappedSlots[idx].title, books[i].rec.title, sizeof(mappedSlots[idx].title) - 1);
        mappedSlots[idx].title[sizeof(mappedSlots[idx].title) - 1] = '\0';
      }
    }
  }

  // Pass 3: Auto-map remaining books sequentially to free active switches matching their (shelf, rack)
  for (size_t i = 0; i < books.size(); i++) {
    if (bookAssigned[i]) continue;
    for (size_t s = 0; s < swCount; s++) {
      if (limitSwitches[s].active && !swAssigned[s] &&
          limitSwitches[s].shelf == books[i].rec.shelf &&
          limitSwitches[s].rack == books[i].rec.rack) {
        swAssigned[s] = true;
        bookAssigned[i] = true;
        strncpy(mappedSlots[s].uid, books[i].uid.c_str(), sizeof(mappedSlots[s].uid) - 1);
        mappedSlots[s].uid[sizeof(mappedSlots[s].uid) - 1] = '\0';
        strncpy(mappedSlots[s].title, books[i].rec.title, sizeof(mappedSlots[s].title) - 1);
        mappedSlots[s].title[sizeof(mappedSlots[s].title) - 1] = '\0';
        break;
      }
    }
  }

  portENTER_CRITICAL(&limitSwMux);
  for (size_t s = 0; s < swCount && s < activeLimitSwitchCount; s++) {
    limitSwitches[s].hasMappedBook = swAssigned[s];
    strncpy(limitSwitches[s].mappedBookUID, mappedSlots[s].uid, sizeof(limitSwitches[s].mappedBookUID) - 1);
    limitSwitches[s].mappedBookUID[sizeof(limitSwitches[s].mappedBookUID) - 1] = '\0';
    strncpy(limitSwitches[s].mappedBookTitle, mappedSlots[s].title, sizeof(limitSwitches[s].mappedBookTitle) - 1);
    limitSwitches[s].mappedBookTitle[sizeof(limitSwitches[s].mappedBookTitle) - 1] = '\0';
  }
  portEXIT_CRITICAL(&limitSwMux);

  Serial.print(F("[LIMIT-SW] Book <-> Limit Switch Mapping Table (Active Slots: "));
  Serial.print(swCount);
  Serial.println(F("):"));
  for (size_t s = 0; s < swCount; s++) {
    Serial.print(F("           "));
    Serial.print(limitSwitches[s].docId);
    Serial.print(F(" (GPIO"));
    Serial.print(limitSwitches[s].pin);
    Serial.print(limitSwitches[s].hasInternalPullup ? F(" PULLUP") : F(" INPUT+10k"));
    Serial.print(F(" | S"));
    Serial.print(limitSwitches[s].shelf);
    Serial.print(F(" R"));
    Serial.print(limitSwitches[s].rack);
    Serial.print(F(" Slot"));
    Serial.print(limitSwitches[s].slot);
    if (!limitSwitches[s].active) {
      Serial.println(F(") -> [DISABLED]"));
      continue;
    }
    Serial.print(F(") -> "));
    if (swAssigned[s]) {
      Serial.print(F("\""));
      Serial.print(mappedSlots[s].title);
      Serial.print(F("\" ["));
      Serial.print(mappedSlots[s].uid);
      Serial.print(F("] | State: "));
    } else {
      Serial.print(F("(Unassigned) | State: "));
    }
    Serial.println(limitSwitches[s].present ? F("PRESENT (LOW)") : F("EMPTY (HIGH)"));
  }
}

// Initializes all book-presence limit switch slots from NVS "switches" (or seeds defaults from shelf_mapping.h)
// Called from setup() via runHardwareDiagnostics().
//   - GPIOs 13, 12, 14, 15, 16, 17, 32, 33 -> pinMode(pin, INPUT_PULLUP)
//   - GPIOs 34, 35, 36, 39 (input-only)    -> pinMode(pin, INPUT)
//     NOTE: GPIOs 34, 35, 36, 39 have NO internal pull-up resistors and REQUIRE external
//           10kΩ pull-up resistors connected from each GPIO pin to 3.3V!
//   - Active-LOW AND logic: LOW = BOTH switches pressed (book placed), HIGH = 0 or 1 pressed (open).
void initLimitSwitches() {
  std::vector<String> ids = getAllROMSwitchIDs();
  std::vector<SwitchConfigEntry> loaded;
  for (size_t i = 0; i < ids.size(); i++) {
    SwitchConfigEntry e;
    if (getSwitchFromROM(ids[i].c_str(), e)) {
      loaded.push_back(e);
    }
  }

  if (loaded.empty()) {
    seedDefaultSwitchesToROM();
    loaded = getDefaultSwitchEntries();
  } else {
    Serial.print(F("[SWITCH-ROM] Loaded "));
    Serial.print(loaded.size());
    Serial.println(F(" switch slot(s) from NVS 'switches'."));
  }

  applySwitchesFromList(loaded);

  Serial.print(F("[BOOT]     Limit Switches initialized ("));
  Serial.print(activeLimitSwitchCount);
  Serial.println(F(" slot(s), 2-in-series per slot, active-LOW):"));
  Serial.println(F("           *  GPIO 12 (MTDI): internal INPUT_PULLUP only — DO NOT add external pull-up!"));
  Serial.println(F("           ** GPIOs 34, 35, 36, 39: input-only — require external 10kΩ pull-up to 3.3V."));
  Serial.println(F("           Series wiring: GND -> SW_A(C/NO) -> SW_B(C/NO) -> GPIO (DO NOT use NC!)."));
  refreshBookSwitchMappings();
}

// Returns mapped switch index (0..activeLimitSwitchCount-1) for a book UID, or -1 if unmapped
int findLimitSwitchForBook(const char* uid) {
  if (!uid || uid[0] == '\0') return -1;
  int foundIdx = -1;
  portENTER_CRITICAL(&limitSwMux);
  size_t swCount = activeLimitSwitchCount;
  if (swCount > MAX_LIMIT_SWITCHES) swCount = MAX_LIMIT_SWITCHES;
  for (size_t i = 0; i < swCount; i++) {
    if (limitSwitches[i].active && limitSwitches[i].hasMappedBook &&
        strcasecmp(limitSwitches[i].mappedBookUID, uid) == 0) {
      foundIdx = (int)i;
      break;
    }
  }
  portEXIT_CRITICAL(&limitSwMux);
  return foundIdx;
}

// Non-blocking debounced limit switch monitor called every loop() iteration
void updateLimitSwitches() {
  unsigned long nowMs = millis();
  size_t swCount = activeLimitSwitchCount;
  if (swCount > MAX_LIMIT_SWITCHES) swCount = MAX_LIMIT_SWITCHES;
  for (size_t i = 0; i < swCount; i++) {
    if (!limitSwitches[i].active) continue;
    bool reading = (digitalRead(limitSwitches[i].pin) == LIMIT_SW_ACTIVE_STATE);
    if (reading != limitSwitches[i].rawState) {
      limitSwitches[i].rawState = reading;
      limitSwitches[i].lastChangeMs = nowMs;
    }

    if ((nowMs - limitSwitches[i].lastChangeMs) >= LIMIT_SW_DEBOUNCE_MS &&
        reading != limitSwitches[i].present) {
      char bookTitle[128] = "";
      char bookUid[32] = "";
      char docIdBuf[16] = "";
      bool mapped = false;
      portENTER_CRITICAL(&limitSwMux);
      limitSwitches[i].present = reading;
      mapped = limitSwitches[i].hasMappedBook;
      strncpy(docIdBuf, limitSwitches[i].docId, sizeof(docIdBuf) - 1);
      if (mapped) {
        strncpy(bookTitle, limitSwitches[i].mappedBookTitle, sizeof(bookTitle) - 1);
        strncpy(bookUid, limitSwitches[i].mappedBookUID, sizeof(bookUid) - 1);
      }
      portEXIT_CRITICAL(&limitSwMux);

      Serial.print(F("[LIMIT-SW] "));
      Serial.print(docIdBuf);
      Serial.print(F(" (GPIO"));
      Serial.print(limitSwitches[i].pin);
      Serial.print(F(" | S"));
      Serial.print(limitSwitches[i].shelf);
      Serial.print(F(" R"));
      Serial.print(limitSwitches[i].rack);
      Serial.print(F(" Slot"));
      Serial.print(limitSwitches[i].slot);
      Serial.print(F(")"));
      if (mapped) {
        Serial.print(F(" \""));
        Serial.print(bookTitle);
        Serial.print(F("\" ["));
        Serial.print(bookUid);
        Serial.print(F("]"));
      }
      Serial.println(reading ? F(" -> BOOK PLACED (BOTH PRESSED/LOW)") : F(" -> EMPTY OR 1 PRESSED (OPEN/HIGH)"));

      char logMsg[128];
      snprintf(logMsg, sizeof(logMsg), "%s(G%u S%uR%u#%u) %.64s -> %s",
               docIdBuf,
               (unsigned int)limitSwitches[i].pin,
               (unsigned int)limitSwitches[i].shelf,
               (unsigned int)limitSwitches[i].rack,
               (unsigned int)limitSwitches[i].slot,
               mapped ? bookTitle : "Unassigned",
               reading ? "PRESENT" : "EMPTY");
      addDashboardLog("SENSOR", "LIMIT-SW", logMsg);
    }
  }
}

// Tests all active book limit switch slots (synced from 'switches_connection') WITHOUT touching LCD
bool runLimitSwitchesTest(String& summaryOut) {
  size_t swCount = activeLimitSwitchCount;
  if (swCount > MAX_LIMIT_SWITCHES) swCount = MAX_LIMIT_SWITCHES;
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[TEST-SWITCH] Checking "));
  Serial.print(swCount);
  Serial.println(F(" Book Limit Switch Slot(s) (series AND, active-LOW, No LCD output)..."));

  summaryOut = "[TEST-SWITCH] ";
  if (swCount == 0) {
    Serial.println(F("              (No switches loaded in ROM/runtime. Run 'uptsw' or 'clruptsw'.)"));
    summaryOut += "NONE_LOADED";
    Serial.println(F("---------------------------------------------------"));
    return false;
  }

  for (size_t i = 0; i < swCount; i++) {
    bool isActive = limitSwitches[i].active;
    bool isPresent = isActive ? (digitalRead(limitSwitches[i].pin) == LIMIT_SW_ACTIVE_STATE) : false;
    char bookTitle[128] = "";
    char bookUid[32] = "";
    char docIdBuf[16] = "";
    bool mapped = false;

    portENTER_CRITICAL(&limitSwMux);
    if (isActive) {
      limitSwitches[i].present = isPresent;
      limitSwitches[i].rawState = isPresent;
    }
    strncpy(docIdBuf, limitSwitches[i].docId, sizeof(docIdBuf) - 1);
    mapped = limitSwitches[i].hasMappedBook;
    if (mapped) {
      strncpy(bookTitle, limitSwitches[i].mappedBookTitle, sizeof(bookTitle) - 1);
      strncpy(bookUid, limitSwitches[i].mappedBookUID, sizeof(bookUid) - 1);
    }
    portEXIT_CRITICAL(&limitSwMux);

    Serial.print(F("              "));
    Serial.print(docIdBuf);
    if (strlen(docIdBuf) < 4) Serial.print(F(" "));
    Serial.print(F(" | GPIO "));
    Serial.print(limitSwitches[i].pin);
    Serial.print(limitSwitches[i].hasInternalPullup ? F(" (INT_PULLUP)") : F(" (EXT_10K)   "));
    Serial.print(F(" | S"));
    Serial.print(limitSwitches[i].shelf);
    Serial.print(F(" R"));
    Serial.print(limitSwitches[i].rack);
    Serial.print(F(" Slot "));
    Serial.print(limitSwitches[i].slot);
    Serial.print(F(" | "));
    if (!isActive) {
      Serial.println(F("DISABLED"));
    } else {
      Serial.print(F("State: "));
      Serial.print(isPresent ? F("PRESENT (LOW) ") : F("EMPTY   (HIGH)"));
      Serial.print(F(" | Book: "));
      if (mapped) {
        Serial.print(F("\""));
        Serial.print(bookTitle);
        Serial.print(F("\" ["));
        Serial.print(bookUid);
        Serial.println(F("]"));
      } else {
        Serial.println(F("(Unassigned)"));
      }
    }

    if (i > 0) summaryOut += " | ";
    summaryOut += String(docIdBuf) + "(G" + String(limitSwitches[i].pin) +
                  ",S" + String(limitSwitches[i].shelf) + "R" + String(limitSwitches[i].rack) +
                  ")=" + String(!isActive ? "DISABLED" : (isPresent ? "PRESENT" : "EMPTY")) +
                  (mapped ? ("[" + String(bookTitle) + "]") : "");
  }
  Serial.println(F("[TEST-SWITCH] Limit switch read check PASS (active-LOW, C+NO series AND, 50ms debounce)."));
  Serial.println(F("---------------------------------------------------"));
  return true;
}

// Inspects and logs all student records and books currently stored in persistent ROM (NVS)
void printROMCacheSummary() {
  std::vector<String> uids = getAllROMUIDs();
  Serial.println(F("==================================================="));
  Serial.print(F("[ROM-CACHE] Registered Student Cards in ROM (Total: "));
  Serial.print(uids.size());
  Serial.println(F("):"));
  for (size_t i = 0; i < uids.size(); i++) {
    StudentRecord rec;
    if (getStudentFromROM(uids[i].c_str(), rec)) {
      Serial.print(F("            ["));
      Serial.print(i + 1);
      Serial.print(F("] UID: "));
      Serial.print(uids[i]);
      Serial.print(F(" | Name: \""));
      Serial.print(rec.name);
      Serial.print(F("\" | Status: "));
      Serial.println(rec.active ? F("ACTIVE") : F("SUSPENDED"));
    }
  }
  if (uids.empty()) {
    Serial.println(F("            (No student cards cached in ROM yet)"));
  }

  std::vector<String> bookUids = getAllROMBookUIDs();
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[ROM-CACHE] Registered Book Tags in ROM (Total: "));
  Serial.print(bookUids.size());
  Serial.println(F("):"));
  for (size_t i = 0; i < bookUids.size(); i++) {
    BookRecord bRec;
    if (getBookFromROM(bookUids[i].c_str(), bRec)) {
      Serial.print(F("            ["));
      Serial.print(i + 1);
      Serial.print(F("] UID: "));
      Serial.print(bookUids[i]);
      Serial.print(F(" | Title: \""));
      Serial.print(bRec.title);
      Serial.print(F("\" | Shelf: "));
      Serial.print(bRec.shelf);
      Serial.print(F(" | Rack: "));
      Serial.print(bRec.rack);
      Serial.print(F(" | Status: "));
      Serial.println(bRec.active ? F("ACTIVE") : F("SUSPENDED"));
    }
  }
  if (bookUids.empty()) {
    Serial.println(F("            (No book tags cached in ROM yet)"));
  }

  std::vector<String> swIds = getAllROMSwitchIDs();
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[ROM-CACHE] Switch Connections in ROM (Total: "));
  Serial.print(swIds.size());
  Serial.println(F("):"));
  for (size_t i = 0; i < swIds.size(); i++) {
    SwitchConfigEntry e;
    if (getSwitchFromROM(swIds[i].c_str(), e)) {
      Serial.print(F("            ["));
      Serial.print(i + 1);
      Serial.print(F("] "));
      Serial.print(e.docId);
      Serial.print(F(" | GPIO "));
      Serial.print(e.pin);
      Serial.print(e.hasInternalPullup ? F(" (INPUT_PULLUP)") : F(" (INPUT+10k)"));
      Serial.print(F(" | S"));
      Serial.print(e.shelf);
      Serial.print(F(" R"));
      Serial.print(e.rack);
      Serial.print(F(" Slot "));
      Serial.print(e.slot);
      Serial.print(F(" | Status: "));
      Serial.println(e.active ? F("ACTIVE") : F("DISABLED"));
    }
  }
  if (swIds.empty()) {
    Serial.println(F("            (No switch config cached in ROM yet — defaults will seed on init)"));
  }
  Serial.println(F("==================================================="));
}

// Dumps student roster cache ("students" namespace) to Serial Monitor
void dumpROMStudents() {
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("        STUDENT ROSTER ROM CACHE ('students')      "));
  Serial.println(F("==================================================="));
  std::vector<String> uids = getAllROMUIDs();
  Serial.print(F("[ROM-STUDENTS] Total Registered Students: "));
  Serial.println(uids.size());
  if (uids.empty()) {
    Serial.println(F("               (No student records found in ROM)"));
  } else {
    for (size_t i = 0; i < uids.size(); i++) {
      StudentRecord rec;
      if (getStudentFromROM(uids[i].c_str(), rec)) {
        Serial.print(F("  ["));
        Serial.print(i + 1);
        Serial.print(F("] UID: "));
        Serial.print(uids[i]);
        Serial.print(F(" | Name: \""));
        Serial.print(rec.name);
        Serial.print(F("\" | Status: "));
        Serial.println(rec.active ? F("ACTIVE") : F("SUSPENDED"));
      } else {
        Serial.print(F("  ["));
        Serial.print(i + 1);
        Serial.print(F("] UID: "));
        Serial.print(uids[i]);
        Serial.println(F(" | Error reading record"));
      }
    }
  }
  Serial.println(F("==================================================="));
  Serial.println();
}

// Dumps book catalog cache ("books" namespace) to Serial Monitor
void dumpROMBooks() {
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("         BOOK CATALOG ROM CACHE ('books')          "));
  Serial.println(F("==================================================="));
  std::vector<String> bookUids = getAllROMBookUIDs();
  Serial.print(F("[ROM-BOOKS] Total Registered Books: "));
  Serial.println(bookUids.size());
  if (bookUids.empty()) {
    Serial.println(F("             (No book records found in ROM)"));
  } else {
    for (size_t i = 0; i < bookUids.size(); i++) {
      BookRecord bRec;
      if (getBookFromROM(bookUids[i].c_str(), bRec)) {
        Serial.print(F("  ["));
        Serial.print(i + 1);
        Serial.print(F("] UID: "));
        Serial.print(bookUids[i]);
        Serial.print(F(" | Title: \""));
        Serial.print(bRec.title);
        Serial.print(F("\" | Shelf: "));
        Serial.print(bRec.shelf);
        Serial.print(F(" | Rack: "));
        Serial.print(bRec.rack);
        int swIdx = findLimitSwitchForBook(bookUids[i].c_str());
        if (swIdx >= 0) {
          Serial.print(F(" | SW#"));
          Serial.print(limitSwitches[swIdx].id);
          Serial.print(F("(G"));
          Serial.print(limitSwitches[swIdx].pin);
          Serial.print(limitSwitches[swIdx].present ? F(":PRESENT") : F(":EMPTY"));
          Serial.print(F(")"));
        }
        Serial.print(F(" | Status: "));
        Serial.println(bRec.active ? F("ACTIVE") : F("SUSPENDED"));
      } else {
        Serial.print(F("  ["));
        Serial.print(i + 1);
        Serial.print(F("] UID: "));
        Serial.print(bookUids[i]);
        Serial.println(F(" | Error reading book record"));
      }
    }
  }
  Serial.println(F("==================================================="));
  Serial.println();
}

// Dumps switch configuration cache ("switches" namespace) to Serial Monitor
void dumpROMSwitches() {
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("      SWITCH CONNECTIONS ROM CACHE ('switches')    "));
  Serial.println(F("==================================================="));
  std::vector<String> swIds = getAllROMSwitchIDs();
  Serial.print(F("[ROM-SWITCHES] Total Cached Switches: "));
  Serial.println(swIds.size());
  if (swIds.empty()) {
    Serial.println(F("               (No switch records found in ROM)"));
  } else {
    for (size_t i = 0; i < swIds.size(); i++) {
      SwitchConfigEntry e;
      if (getSwitchFromROM(swIds[i].c_str(), e)) {
        Serial.print(F("  [")); Serial.print(i + 1); Serial.print(F("] "));
        Serial.print(e.docId);
        Serial.print(F(" (ID:")); Serial.print(e.id);
        Serial.print(F(") | GPIO: ")); Serial.print(e.pin);
        Serial.print(e.hasInternalPullup ? F(" (INPUT_PULLUP)") : F(" (INPUT+10k)"));
        Serial.print(F(" | S")); Serial.print(e.shelf);
        Serial.print(F(" R")); Serial.print(e.rack);
        Serial.print(F(" Slot ")); Serial.print(e.slot);
        if (e.bookUID.length() > 0) {
          Serial.print(F(" | PinnedBook: ")); Serial.print(e.bookUID);
        }
        Serial.print(F(" | Status: "));
        Serial.println(e.active ? F("ACTIVE") : F("DISABLED"));
      } else {
        Serial.print(F("  [")); Serial.print(i + 1); Serial.print(F("] "));
        Serial.print(swIds[i]);
        Serial.println(F(" | Error reading switch record"));
      }
    }
  }
  Serial.println(F("==================================================="));
  Serial.println();
}

// Dumps all persistent ROM data (Student Roster, Book Catalog, Switches & Offline Logs) to Serial Monitor
void dumpAllROMData() {
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("              ESP32 ROM (NVS) DATA DUMP            "));
  Serial.println(F("==================================================="));

  // 1. Student Roster Cache ("students" namespace)
  std::vector<String> uids = getAllROMUIDs();
  Serial.print(F("[ROM-STUDENTS] Total Registered Students: "));
  Serial.println(uids.size());
  if (uids.empty()) {
    Serial.println(F("               (No student records found in ROM)"));
  } else {
    for (size_t i = 0; i < uids.size(); i++) {
      StudentRecord rec;
      if (getStudentFromROM(uids[i].c_str(), rec)) {
        Serial.print(F("  ["));
        Serial.print(i + 1);
        Serial.print(F("] UID: "));
        Serial.print(uids[i]);
        Serial.print(F(" | Name: \""));
        Serial.print(rec.name);
        Serial.print(F("\" | Status: "));
        Serial.println(rec.active ? F("ACTIVE") : F("SUSPENDED"));
      } else {
        Serial.print(F("  ["));
        Serial.print(i + 1);
        Serial.print(F("] UID: "));
        Serial.print(uids[i]);
        Serial.println(F(" | Error reading record"));
      }
    }
  }
  Serial.println(F("---------------------------------------------------"));

  // 2. Book Catalog Cache ("books" namespace)
  std::vector<String> bookUids = getAllROMBookUIDs();
  Serial.print(F("[ROM-BOOKS] Total Registered Books: "));
  Serial.println(bookUids.size());
  if (bookUids.empty()) {
    Serial.println(F("             (No book records found in ROM)"));
  } else {
    for (size_t i = 0; i < bookUids.size(); i++) {
      BookRecord bRec;
      if (getBookFromROM(bookUids[i].c_str(), bRec)) {
        Serial.print(F("  ["));
        Serial.print(i + 1);
        Serial.print(F("] UID: "));
        Serial.print(bookUids[i]);
        Serial.print(F(" | Title: \""));
        Serial.print(bRec.title);
        Serial.print(F("\" | Shelf: "));
        Serial.print(bRec.shelf);
        Serial.print(F(" | Rack: "));
        Serial.print(bRec.rack);
        int swIdx = findLimitSwitchForBook(bookUids[i].c_str());
        if (swIdx >= 0) {
          Serial.print(F(" | SW#"));
          Serial.print(limitSwitches[swIdx].id);
          Serial.print(F("(G"));
          Serial.print(limitSwitches[swIdx].pin);
          Serial.print(limitSwitches[swIdx].present ? F(":PRESENT") : F(":EMPTY"));
          Serial.print(F(")"));
        }
        Serial.print(F(" | Status: "));
        Serial.println(bRec.active ? F("ACTIVE") : F("SUSPENDED"));
      } else {
        Serial.print(F("  ["));
        Serial.print(i + 1);
        Serial.print(F("] UID: "));
        Serial.print(bookUids[i]);
        Serial.println(F(" | Error reading book record"));
      }
    }
  }
  Serial.println(F("---------------------------------------------------"));

  // 3. Switch Connections Cache ("switches" namespace)
  std::vector<String> swIds = getAllROMSwitchIDs();
  Serial.print(F("[ROM-SWITCHES] Total Cached Switches: "));
  Serial.println(swIds.size());
  if (swIds.empty()) {
    Serial.println(F("               (No switch records found in ROM)"));
  } else {
    for (size_t i = 0; i < swIds.size(); i++) {
      SwitchConfigEntry e;
      if (getSwitchFromROM(swIds[i].c_str(), e)) {
        Serial.print(F("  [")); Serial.print(i + 1); Serial.print(F("] "));
        Serial.print(e.docId);
        Serial.print(F(" | GPIO ")); Serial.print(e.pin);
        Serial.print(e.hasInternalPullup ? F(" (INPUT_PULLUP)") : F(" (INPUT+10k)"));
        Serial.print(F(" | S")); Serial.print(e.shelf);
        Serial.print(F(" R")); Serial.print(e.rack);
        Serial.print(F(" Slot ")); Serial.print(e.slot);
        if (e.bookUID.length() > 0) {
          Serial.print(F(" | Book: ")); Serial.print(e.bookUID);
        }
        Serial.print(F(" | Status: "));
        Serial.println(e.active ? F("ACTIVE") : F("DISABLED"));
      }
    }
  }
  Serial.println(F("---------------------------------------------------"));

  // 4. Offline Logs Buffer ("off_logs" namespace)
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offCount = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);
  Serial.print(F("[ROM-OFFLINE-LOGS] Total Buffered Offline Logs: "));
  Serial.println(offCount);
  if (offCount == 0) {
    Serial.println(F("                   (No pending offline logs in ROM)"));
  } else {
    for (uint16_t i = 0; i < offCount; i++) {
      String key = "l_" + String(i);
      FirestoreLogEvent offEvent;
      xSemaphoreTake(nvsMutex, portMAX_DELAY);
      size_t readLen = offlineLogsPrefs.getBytes(key.c_str(), &offEvent, sizeof(offEvent));
      xSemaphoreGive(nvsMutex);
      if (readLen == sizeof(offEvent)) {
        Serial.print(F("  [Log #"));
        Serial.print(i + 1);
        Serial.print(F("] Doc ID: '"));
        Serial.print(offEvent.docId);
        Serial.print(F("' | Event: "));
        Serial.print(offEvent.eventType);
        Serial.print(F(" | Student: "));
        Serial.print(offEvent.studentName);
        Serial.print(F(" ("));
        Serial.print(offEvent.studentUID);
        Serial.print(F(") | Book: \""));
        Serial.print(offEvent.bookTitle[0] ? offEvent.bookTitle : "N/A");
        Serial.print(F("\" | Shelf: "));
        Serial.print(offEvent.shelf);
        Serial.print(F(" | Rack: "));
        Serial.print(offEvent.rack);
        Serial.print(F(" | Time: "));
        Serial.println(offEvent.timestamp);
      } else {
        Serial.print(F("  [Log #"));
        Serial.print(i + 1);
        Serial.println(F("] (Corrupted or incomplete entry in ROM)"));
      }
    }
  }

  // 4. System & Network State Summary
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F("[SYSTEM-STATUS] Free Heap RAM: "));
  Serial.print(ESP.getFreeHeap());
  Serial.print(F(" bytes | Wi-Fi: "));
  Serial.print(WiFi.status() == WL_CONNECTED ? F("CONNECTED (") : F("DISCONNECTED"));
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(WiFi.localIP());
    Serial.print(F(")"));
  }
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println();
}

// Clears in-memory session/placement state and turns off LED strip without disturbing LCD
void clearActiveSessionStateOnly() {
  activeStudentName[0] = '\0';
  activeStudentUID[0]  = '\0';
  activeLoginTime[0]   = '\0';
  sessionStartTime     = 0;
  lastSessionSecondLogged = 0;
  currentState         = WAITING_FOR_STUDENT;
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, LOW);
  clearLedStrip();
}

// Erases student records from persistent ROM (leaves books and offline logs intact)
void clearStudentROMData() {
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  studentPrefs.clear();
  xSemaphoreGive(nvsMutex);
  clearActiveSessionStateOnly();

  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("[ROM-CLEAR] Student Roster Cache Cleared (Background)!"));
  Serial.println(F("            - Student roster cache ('students') erased"));
  Serial.println(F("            - Book catalog and offline logs retained"));
  Serial.println(F("            - Type 'upts' or 'clrupts' to sync students from Firestore"));
  Serial.println(F("==================================================="));
  Serial.println();
}

// Erases book records from persistent ROM (leaves students and offline logs intact)
void clearBookROMData() {
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  bookPrefs.clear();
  xSemaphoreGive(nvsMutex);
  clearActiveSessionStateOnly();
  refreshBookSwitchMappings();

  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("[ROM-CLEAR] Book Catalog Cache Cleared (Background)!"));
  Serial.println(F("            - Book catalog cache ('books') erased"));
  Serial.println(F("            - Student roster and offline logs retained"));
  Serial.println(F("            - Type 'uptb' or 'clruptb' to sync books from Firestore"));
  Serial.println(F("==================================================="));
  Serial.println();
}

// Erases switch configuration records from persistent ROM (leaves students, books & offline logs intact)
void clearSwitchROMData() {
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  switchPrefs.clear();
  xSemaphoreGive(nvsMutex);
  portENTER_CRITICAL(&limitSwMux);
  activeLimitSwitchCount = 0;
  portEXIT_CRITICAL(&limitSwMux);
  refreshBookSwitchMappings();

  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("[ROM-CLEAR] Switch Connections Cache Cleared (Background)!"));
  Serial.println(F("            - Switch connections cache ('switches') erased"));
  Serial.println(F("            - Student roster, book catalog & offline logs retained"));
  Serial.println(F("            - Type 'uptsw' or 'clruptsw' to sync 'switches_connection' from Firestore"));
  Serial.println(F("==================================================="));
  Serial.println();
}

// Erases all student records, books, switches, and offline logs from persistent ROM and enters REST mode
// Zero LCD disruption: runs entirely in the background and logs to Serial only
void clearAllROMData() {
  systemRestMode = true;
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  studentPrefs.clear();
  bookPrefs.clear();
  switchPrefs.clear();
  offlineLogsPrefs.clear();
  xSemaphoreGive(nvsMutex);
  portENTER_CRITICAL(&limitSwMux);
  activeLimitSwitchCount = 0;
  portEXIT_CRITICAL(&limitSwMux);
  // Clear in-memory session credentials without disturbing the LCD display
  clearActiveSessionStateOnly();
  refreshBookSwitchMappings();

  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("[ROM-CLEAR] Full Persistent ROM Completely Cleared (Background)!"));
  Serial.println(F("            - Student roster cache ('students') erased"));
  Serial.println(F("            - Book catalog cache ('books') erased"));
  Serial.println(F("            - Switch connections cache ('switches') erased"));
  Serial.println(F("            - Offline logs buffer ('off_logs') erased"));
  Serial.println(F("            - System is now in REST MODE."));
  Serial.println(F("            - LCD display remains untouched (dedicated to user guidance)."));
  Serial.println(F("            - If a patron taps a card before sync, LCD will alert:"));
  Serial.println(F("              Line 1: '   ROM Empty    ' | Line 2: 'System Rest Mode'"));
  Serial.println(F("            - Type 'upt' or 'clrupt' to exit REST mode and sync from Firestore."));
  Serial.println(F("==================================================="));
  Serial.println();
}

// Clears student cache & pulls fresh student roster from Firestore without hardware reboot
void executeCleanResetAndSyncStudents() {
  systemRestMode = false;
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("[CLRUPTS]   Executing background student erase and fresh Firestore sync..."));
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  studentPrefs.clear();
  xSemaphoreGive(nvsMutex);
  clearActiveSessionStateOnly();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("[CLRUPTS]   WARN: Wi-Fi currently disconnected. Sync will begin upon link connect."));
  }
  triggerCleanSyncStudents = true;
}

// Clears book cache & pulls fresh book catalog from Firestore without hardware reboot
void executeCleanResetAndSyncBooks() {
  systemRestMode = false;
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("[CLRUPTB]   Executing background book erase and fresh Firestore sync..."));
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  bookPrefs.clear();
  xSemaphoreGive(nvsMutex);
  clearActiveSessionStateOnly();
  refreshBookSwitchMappings();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("[CLRUPTB]   WARN: Wi-Fi currently disconnected. Sync will begin upon link connect."));
  }
  triggerCleanSyncBooks = true;
}

// Clears switch cache & pulls fresh 'switches_connection' from Firestore without hardware reboot
void executeCleanResetAndSyncSwitches() {
  systemRestMode = false;
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("[CLRUPTSW]  Executing background switch erase and fresh Firestore sync..."));
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  switchPrefs.clear();
  xSemaphoreGive(nvsMutex);
  portENTER_CRITICAL(&limitSwMux);
  activeLimitSwitchCount = 0;
  portEXIT_CRITICAL(&limitSwMux);
  refreshBookSwitchMappings();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("[CLRUPTSW]  WARN: Wi-Fi currently disconnected. Sync will begin upon link connect."));
  }
  triggerCleanSyncSwitches = true;
}

// Clears ROM & memory and immediately pulls fresh students, books & switches from Firestore without reboot
// Zero LCD disruption: runs entirely in the background and logs to Serial only
void executeCleanResetAndSync() {
  systemRestMode = false;
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("[CLRUPT]    Executing background ROM erase and fresh Firestore sync (students, books & switches)..."));
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  studentPrefs.clear();
  bookPrefs.clear();
  switchPrefs.clear();
  offlineLogsPrefs.clear();
  xSemaphoreGive(nvsMutex);
  portENTER_CRITICAL(&limitSwMux);
  activeLimitSwitchCount = 0;
  portEXIT_CRITICAL(&limitSwMux);
  // Clear in-memory session credentials without disturbing the LCD display
  clearActiveSessionStateOnly();
  refreshBookSwitchMappings();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("[CLRUPT]    WARN: Wi-Fi currently disconnected. Sync will begin as soon as link connects."));
  }

  triggerCleanSyncStudents = true;
  triggerCleanSyncBooks = true;
  triggerCleanSyncSwitches = true;
}

// Captures a detailed snapshot of ROM cache data, memory, and system state
String captureDetailedStateSummary() {
  String out = "";
  std::vector<String> sUids = getAllROMUIDs();
  out += "Students (" + String(sUids.size()) + "): ";
  if (sUids.empty()) {
    out += "[None]";
  } else {
    for (size_t i = 0; i < sUids.size(); i++) {
      if (i > 0) out += ", ";
      StudentRecord rec;
      if (getStudentFromROM(sUids[i].c_str(), rec)) {
        out += "[" + String(i + 1) + "] " + sUids[i] + " (\"" + String(rec.name) + "\", " + (rec.active ? "ACTIVE" : "SUSPENDED") + ")";
      } else {
        out += "[" + String(i + 1) + "] " + sUids[i] + " (Read Err)";
      }
    }
  }

  std::vector<String> bUids = getAllROMBookUIDs();
  out += " | Books (" + String(bUids.size()) + "): ";
  if (bUids.empty()) {
    out += "[None]";
  } else {
    for (size_t i = 0; i < bUids.size(); i++) {
      if (i > 0) out += ", ";
      BookRecord bRec;
      if (getBookFromROM(bUids[i].c_str(), bRec)) {
        out += "[" + String(i + 1) + "] " + bUids[i] + " (\"" + String(bRec.title) + "\", S" + String(bRec.shelf) + "R" + String(bRec.rack) + ", " + (bRec.active ? "ACTIVE" : "SUSPENDED") + ")";
      } else {
        out += "[" + String(i + 1) + "] " + bUids[i] + " (Read Err)";
      }
    }
  }

  std::vector<String> swIds = getAllROMSwitchIDs();
  out += " | Switches (" + String(swIds.size()) + "): ";
  if (swIds.empty()) {
    out += "[None]";
  } else {
    for (size_t i = 0; i < swIds.size(); i++) {
      if (i > 0) out += ", ";
      SwitchConfigEntry swE;
      if (getSwitchFromROM(swIds[i].c_str(), swE)) {
        out += swE.docId + "(G" + String(swE.pin) + ",S" + String(swE.shelf) + "R" + String(swE.rack) + "#" + String(swE.slot) + "," + (swE.active ? "ACTIVE" : "DISABLED") + ")";
      } else {
        out += swIds[i] + "(Err)";
      }
    }
  }

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offCount = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);
  out += " | Offline Logs: " + String(offCount);
  out += " | Free Heap: " + String(ESP.getFreeHeap()) + " B";
  out += " | Mode: " + String(systemRestMode ? "REST_MODE" : "NORMAL_STANDBY");
  out += " | State: " + String(getStateName(currentState));
  out += " | Wi-Fi: " + String(WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED");

  return out;
}

// Dispatches a command execution audit event to the FreeRTOS background queue for 'commands-log' collection
void queueCommandLog(const String& cmd,
                     const String& stateBefore,
                     const String& serialOutput,
                     const String& stateAfter,
                     const String& actionSummary,
                     const String& executionStatus,
                     uint32_t freeHeapBefore,
                     uint32_t freeHeapAfter) {
  if (commandLogQueue == NULL) {
    Serial.println(F("[COMMANDS-LOG] ERROR: Command log queue not initialized!"));
    return;
  }

  CommandLogItem* item = new CommandLogItem();
  if (!item) {
    Serial.println(F("[COMMANDS-LOG] ERROR: Memory allocation failed for command log!"));
    return;
  }

  char humanTime[64];
  char rawDocId[32];
  getCurrentTimestamps(humanTime, sizeof(humanTime), rawDocId, sizeof(rawDocId));

  // Ensure unique docId if multiple commands run within the same second
  static String lastDocId = "";
  static int duplicateSeq = 0;
  String finalDocId = String(rawDocId);
  if (finalDocId == lastDocId) {
    duplicateSeq++;
    finalDocId += "_" + String(duplicateSeq);
  } else {
    lastDocId = finalDocId;
    duplicateSeq = 0;
  }

  item->docId = finalDocId;
  item->timestamp = String(humanTime);
  item->command = cmd;
  item->stateBefore = stateBefore;
  item->actionSummary = actionSummary;
  item->serialOutput = serialOutput;
  item->stateAfter = stateAfter;
  item->executionStatus = executionStatus;
  item->systemMode = systemRestMode ? "REST_MODE" : "NORMAL_STANDBY";
  item->freeHeapBefore = freeHeapBefore;
  item->freeHeapAfter = freeHeapAfter;

  Serial.print(F("[COMMANDS-LOG] Enqueuing '"));
  Serial.print(cmd);
  Serial.print(F("' command log (Doc ID: '"));
  Serial.print(item->docId);
  Serial.println(F("') to background Firestore queue..."));

  if (xQueueSend(commandLogQueue, &item, 0) != pdTRUE) {
    Serial.println(F("[COMMANDS-LOG] WARN: Background queue full! Dropping oldest log."));
    delete item;
  }

  String cmdDashMsg = "CLI '" + cmd + "' -> " + executionStatus;
  addDashboardLog("COMMAND", "CLI", cmdDashMsg.c_str());
}

// Periodic 30-second system clock & calendar broadcaster with full details
void printPeriodicFullTime() {
  struct tm timeinfo;
  bool timeValid = getLocalTime(&timeinfo, 20);

  Serial.println();
  Serial.println(F("================================================================================"));
  Serial.println(F("              ESP32 SYSTEM CLOCK & CALENDAR (30-SECOND UPDATE)                 "));
  Serial.println(F("================================================================================"));

  if (timeValid) {
    char dateStr[64];
    strftime(dateStr, sizeof(dateStr), "%A, %d %B %Y", &timeinfo);

    char time24Str[32];
    strftime(time24Str, sizeof(time24Str), "%H:%M:%S", &timeinfo);

    char time12Str[32];
    strftime(time12Str, sizeof(time12Str), "%I:%M:%S %p", &timeinfo);

    char monthStr[32];
    strftime(monthStr, sizeof(monthStr), "%B", &timeinfo);

    char dayOfWeek[32];
    strftime(dayOfWeek, sizeof(dayOfWeek), "%A", &timeinfo);

    char isoStr[40];
    strftime(isoStr, sizeof(isoStr), "%Y-%m-%dT%H:%M:%S+05:30", &timeinfo);

    Serial.print(F("[TIME-30S] Full Date & Time : "));
    Serial.print(dateStr);
    Serial.print(F(" | "));
    Serial.println(time24Str);

    Serial.print(F("           • Day of Week    : "));
    Serial.println(dayOfWeek);

    Serial.print(F("           • Date (Day)     : "));
    Serial.println(timeinfo.tm_mday);

    Serial.print(F("           • Month          : "));
    Serial.print(monthStr);
    Serial.print(F(" (Month "));
    Serial.print(timeinfo.tm_mon + 1);
    Serial.println(F(" of 12)"));

    Serial.print(F("           • Year           : "));
    Serial.print(timeinfo.tm_year + 1900);
    Serial.print(F(" (Day "));
    Serial.print(timeinfo.tm_yday + 1);
    Serial.println(F(" of Year)"));

    Serial.print(F("           • Time (24-Hour) : "));
    Serial.print(time24Str);
    Serial.println(F(" IST"));

    Serial.print(F("           • Time (12-Hour) : "));
    Serial.print(time12Str);
    Serial.println(F(" IST"));

    Serial.print(F("           • ISO-8601 Stamp : "));
    Serial.println(isoStr);

    Serial.println(F("           • Timezone       : Indian Standard Time (IST, UTC+05:30, GMT Offset: +19800s)"));
  } else {
    Serial.println(F("[TIME-30S] System Clock     : NTP Synchronization Pending (Connecting to pool.ntp.org)..."));
  }

  // System Uptime
  unsigned long totalSec = millis() / 1000;
  unsigned long days     = totalSec / 86400;
  unsigned long hours    = (totalSec % 86400) / 3600;
  unsigned long mins     = (totalSec % 3600) / 60;
  unsigned long secs     = totalSec % 60;

  Serial.print(F("           • System Uptime  : "));
  Serial.print(days);
  Serial.print(F("d "));
  Serial.print(hours);
  Serial.print(F("h "));
  Serial.print(mins);
  Serial.print(F("m "));
  Serial.print(secs);
  Serial.print(F("s ("));
  Serial.print(millis());
  Serial.println(F(" ms)"));
  Serial.println(F("================================================================================"));
  Serial.println();
}

// ESP32 Task Manager: Dumps chip overview, dual-core workloads, live FreeRTOS tasks, RAM and ROM
void dumpTaskManagerAll() {
  Serial.println();
  Serial.println(F("================================================================================"));
  Serial.println(F("                   SHELFSENSE ESP32 TASK MANAGER & SYSTEM MONITOR               "));
  Serial.println(F("================================================================================"));

  // --- SECTION 1: HARDWARE & SYSTEM ARCHITECTURE ---
  Serial.println(F("[1] HARDWARE & SYSTEM ARCHITECTURE:"));
  Serial.print(F("    • Chip Model        : "));
  Serial.print(ESP.getChipModel());
  Serial.print(F(" (Revision "));
  Serial.print(ESP.getChipRevision());
  Serial.println(F(")"));
  Serial.print(F("    • CPU Cores         : "));
  Serial.print(ESP.getChipCores());
  Serial.print(F(" cores running @ "));
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(F(" MHz"));
  Serial.print(F("    • SDK / IDF Version : "));
  Serial.println(ESP.getSdkVersion());

  unsigned long totalSec = millis() / 1000;
  unsigned long days     = totalSec / 86400;
  unsigned long hours    = (totalSec % 86400) / 3600;
  unsigned long mins     = (totalSec % 3600) / 60;
  unsigned long secs     = totalSec % 60;
  Serial.print(F("    • System Uptime     : "));
  Serial.print(days); Serial.print(F("d "));
  Serial.print(hours); Serial.print(F("h "));
  Serial.print(mins); Serial.print(F("m "));
  Serial.print(secs); Serial.println(F("s"));
  Serial.print(F("    • Network Status    : Wi-Fi "));
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("CONNECTED (SSID: \""));
    Serial.print(WiFi.SSID());
    Serial.print(F("\", IP: "));
    Serial.print(WiFi.localIP());
    Serial.print(F(", RSSI: "));
    Serial.print(WiFi.RSSI());
    Serial.println(F(" dBm)"));
  } else {
    Serial.print(F("DISCONNECTED"));
    if (captivePortalRunning) {
      Serial.print(F(" [Captive Portal ACTIVE: \""));
      Serial.print(PORTAL_AP_NAME);
      Serial.print(F("\" @ http://192.168.4.1]"));
    }
    Serial.println();
  }

  // --- SECTION 2: DUAL-CORE 0 & CORE 1 WORKLOAD RESPONSIBILITIES ---
  Serial.println(F("--------------------------------------------------------------------------------"));
  Serial.println(F("[2] DUAL-CORE TASK WORKLOAD ASSIGNMENTS:"));
  Serial.println(F("    ► CORE 0 [Cloud, Network & Storage Engine]:"));
  Serial.println(F("        - Dedicated Task    : 'firestoreTask' (Pinned to Core 0, Priority 1 - LOW BACKGROUND PRIORITY)"));
  Serial.println(F("        - Cloud Sync        : Periodic 20s diff sync for 'student_names' and 'book_names' (idle only)"));
  Serial.println(F("        - Logging Services  : Asynchronous Firestore logger ('library_logs' & 'commands-log')"));
  Serial.println(F("        - Offline Buffer    : Automatic ROM offline log drainer and flusher (every 15s)"));
  Serial.println(F("        - Network Services  : Wi-Fi reconnect supervisor, NTP clock sync, Firebase Auth"));
  Serial.println(F("        - System Daemons    : ESP32 TCP/IP stack ('wifi', 'tiT', 'sys_evt')"));
  Serial.println(F("    ► CORE 1 [Real-Time Sensor & Interactive UI Engine]:"));
  Serial.println(F("        - Dedicated Task    : 'loopTask' (Pinned to Core 1, Priority 3 - TOP REAL-TIME PRIORITY)"));
  Serial.println(F("        - RFID Sensing      : RC522 SPI high-frequency polling loop (Zero Latency)"));
  Serial.println(F("        - Display Actuation : LiquidCrystal I2C 16x2 real-time guidance & animated titles"));
  Serial.println(F("        - Peripherals       : Buzzer, Red/Green LEDs & 60-LED WS2812B strip"));
  Serial.println(F("        - Interactive CLI   : Non-blocking Serial Monitor command listener"));
  Serial.println(F("        - Timers & Security : 18s scan / 18s placement watchdogs, 30s clock, state machine"));

  // --- SECTION 3: FREERTOS ACTIVE TASK MANAGER TABLE ---
  Serial.println(F("--------------------------------------------------------------------------------"));
  Serial.println(F("[3] FREERTOS TASK MANAGER TABLE (LIVE TASKS):"));
  UBaseType_t numTasks = uxTaskGetNumberOfTasks();
  TaskStatus_t *pxTaskStatusArray = (TaskStatus_t *)pvPortMalloc(numTasks * sizeof(TaskStatus_t));
  if (pxTaskStatusArray != NULL) {
    numTasks = uxTaskGetSystemState(pxTaskStatusArray, numTasks, NULL);
    Serial.println(F("    Idx | Task Name        | Core Affinity | State     | Priority | Min Stack Free"));
    Serial.println(F("    ----+------------------+---------------+-----------+----------+---------------"));
    for (UBaseType_t i = 0; i < numTasks; i++) {
      char line[110];
      const char* stateStr = "UNKNOWN";
      switch (pxTaskStatusArray[i].eCurrentState) {
        case eRunning:   stateStr = "RUNNING  "; break;
        case eReady:     stateStr = "READY    "; break;
        case eBlocked:   stateStr = "BLOCKED  "; break;
        case eSuspended: stateStr = "SUSPENDED"; break;
        case eDeleted:   stateStr = "DELETED  "; break;
        default: break;
      }
      const char* coreStr = "Any Core";
      if (pxTaskStatusArray[i].xCoreID == 0) coreStr = "Core 0  ";
      else if (pxTaskStatusArray[i].xCoreID == 1) coreStr = "Core 1  ";

      snprintf(line, sizeof(line), "    %3u | %-16s | %-13s | %-9s | %4u/%-4u | %5u bytes",
               (unsigned int)pxTaskStatusArray[i].xTaskNumber,
               pxTaskStatusArray[i].pcTaskName,
               coreStr,
               stateStr,
               (unsigned int)pxTaskStatusArray[i].uxCurrentPriority,
               (unsigned int)pxTaskStatusArray[i].uxBasePriority,
               (unsigned int)(pxTaskStatusArray[i].usStackHighWaterMark * sizeof(StackType_t)));
      Serial.println(line);
    }
    vPortFree(pxTaskStatusArray);
  } else {
    Serial.println(F("    (Unable to allocate memory to query FreeRTOS task status)"));
  }

  // --- SECTION 4: RAM (INTERNAL MEMORY) UTILIZATION ---
  Serial.println(F("--------------------------------------------------------------------------------"));
  Serial.println(F("[4] RAM (INTERNAL MEMORY) UTILIZATION:"));
  uint32_t totalHeap = ESP.getHeapSize();
  uint32_t freeHeap  = ESP.getFreeHeap();
  uint32_t usedHeap  = totalHeap >= freeHeap ? (totalHeap - freeHeap) : 0;
  float heapUsagePct = totalHeap > 0 ? ((float)usedHeap * 100.0f / (float)totalHeap) : 0.0f;
  uint32_t minFree   = ESP.getMinFreeHeap();
  uint32_t maxAlloc  = ESP.getMaxAllocHeap();

  Serial.print(F("    • Total Heap Size   : "));
  Serial.print(totalHeap);
  Serial.print(F(" bytes ("));
  Serial.print(totalHeap / 1024);
  Serial.println(F(" KB)"));

  Serial.print(F("    • Used Heap RAM     : "));
  Serial.print(usedHeap);
  Serial.print(F(" bytes ("));
  Serial.print(usedHeap / 1024);
  Serial.print(F(" KB, "));
  Serial.print(heapUsagePct, 1);
  Serial.println(F("% used)"));

  Serial.print(F("    • Free Heap RAM     : "));
  Serial.print(freeHeap);
  Serial.print(F(" bytes ("));
  Serial.print(freeHeap / 1024);
  Serial.println(F(" KB)"));

  Serial.print(F("    • Lowest Free Watermark : "));
  Serial.print(minFree);
  Serial.print(F(" bytes ("));
  Serial.print(minFree / 1024);
  Serial.println(F(" KB)"));

  Serial.print(F("    • Max Contiguous Block  : "));
  Serial.print(maxAlloc);
  Serial.print(F(" bytes ("));
  Serial.print(maxAlloc / 1024);
  Serial.println(F(" KB)"));

  if (ESP.getPsramSize() > 0) {
    Serial.print(F("    • PSRAM Total / Free: "));
    Serial.print(ESP.getPsramSize());
    Serial.print(F(" / "));
    Serial.print(ESP.getFreePsram());
    Serial.println(F(" bytes"));
  } else {
    Serial.println(F("    • PSRAM External RAM: None detected (Using high-speed internal SRAM)"));
  }

  // Active FreeRTOS Queue Load in RAM
  UBaseType_t fqWaiting = firestoreQueue != NULL ? uxQueueMessagesWaiting(firestoreQueue) : 0;
  UBaseType_t cqWaiting = commandLogQueue != NULL ? uxQueueMessagesWaiting(commandLogQueue) : 0;
  Serial.print(F("    • Queues Waiting in RAM : firestoreQueue: "));
  Serial.print(fqWaiting);
  Serial.print(F("/10 | commandLogQueue: "));
  Serial.print(cqWaiting);
  Serial.println(F("/10"));

  // In-Memory Active Session Variables
  Serial.print(F("    • Active State in RAM   : "));
  Serial.print(getStateName(currentState));
  Serial.print(F(" | System Mode: "));
  Serial.println(systemRestMode ? F("REST MODE (Active)") : F("NORMAL STANDBY"));
  if (activeStudentName[0] != '\0') {
    Serial.print(F("    • Active Patron in RAM  : "));
    Serial.print(activeStudentName);
    Serial.print(F(" (UID: "));
    Serial.print(activeStudentUID);
    Serial.print(F(", Login: "));
    Serial.print(activeLoginTime);
    Serial.println(F(")"));
  }

  // --- SECTION 5: ROM (FLASH STORAGE & PERSISTENT NVS) ---
  Serial.println(F("--------------------------------------------------------------------------------"));
  Serial.println(F("[5] ROM (FLASH STORAGE & PERSISTENT NVS DATA):"));
  Serial.print(F("    • Total Flash Size  : "));
  Serial.print(ESP.getFlashChipSize());
  Serial.print(F(" bytes ("));
  Serial.print(ESP.getFlashChipSize() / (1024 * 1024));
  Serial.println(F(" MB)"));

  Serial.print(F("    • Flash Chip Speed  : "));
  Serial.print(ESP.getFlashChipSpeed() / 1000000);
  Serial.print(F(" MHz | Mode: "));
  FlashMode_t fMode = ESP.getFlashChipMode();
  Serial.println(fMode == FM_QIO ? F("QIO") : fMode == FM_QOUT ? F("QOUT") : fMode == FM_DIO ? F("DIO") : F("DOUT"));

  Serial.print(F("    • App Firmware Size : "));
  Serial.print(ESP.getSketchSize());
  Serial.print(F(" bytes (Free App Space: "));
  Serial.print(ESP.getFreeSketchSpace());
  Serial.println(F(" bytes)"));

  // 1. Student Roster in ROM
  std::vector<String> sUids = getAllROMUIDs();
  Serial.print(F("    ► Persistent 'students' Namespace: Total Registered: "));
  Serial.println(sUids.size());
  if (sUids.empty()) {
    Serial.println(F("        (No student records stored in ROM)"));
  } else {
    for (size_t i = 0; i < sUids.size(); i++) {
      StudentRecord rec;
      if (getStudentFromROM(sUids[i].c_str(), rec)) {
        Serial.print(F("        [")); Serial.print(i + 1); Serial.print(F("] UID: "));
        Serial.print(sUids[i]);
        Serial.print(F(" | Name: \"")); Serial.print(rec.name); Serial.print(F("\" | Status: "));
        Serial.println(rec.active ? F("ACTIVE") : F("SUSPENDED"));
      }
    }
  }

  // 2. Book Catalog in ROM
  std::vector<String> bUids = getAllROMBookUIDs();
  Serial.print(F("    ► Persistent 'books' Namespace: Total Registered: "));
  Serial.println(bUids.size());
  if (bUids.empty()) {
    Serial.println(F("        (No book records stored in ROM)"));
  } else {
    for (size_t i = 0; i < bUids.size(); i++) {
      BookRecord bRec;
      if (getBookFromROM(bUids[i].c_str(), bRec)) {
        Serial.print(F("        [")); Serial.print(i + 1); Serial.print(F("] UID: "));
        Serial.print(bUids[i]);
        Serial.print(F(" | Title: \"")); Serial.print(bRec.title);
        Serial.print(F("\" | Shelf: ")); Serial.print(bRec.shelf);
        Serial.print(F(" | Rack: ")); Serial.print(bRec.rack);
        Serial.print(F(" | Status: "));
        Serial.println(bRec.active ? F("ACTIVE") : F("SUSPENDED"));
      }
    }
  }

  // 3. Switch Connections Cache in ROM
  std::vector<String> swIds = getAllROMSwitchIDs();
  Serial.print(F("    ► Persistent 'switches' Namespace: Total Cached Switches: "));
  Serial.println(swIds.size());
  if (swIds.empty()) {
    Serial.println(F("        (No switch records stored in ROM)"));
  } else {
    for (size_t i = 0; i < swIds.size(); i++) {
      SwitchConfigEntry e;
      if (getSwitchFromROM(swIds[i].c_str(), e)) {
        Serial.print(F("        [")); Serial.print(i + 1); Serial.print(F("] "));
        Serial.print(e.docId);
        Serial.print(F(" | GPIO ")); Serial.print(e.pin);
        Serial.print(e.hasInternalPullup ? F(" (PULLUP)") : F(" (INPUT+10k)"));
        Serial.print(F(" | S")); Serial.print(e.shelf);
        Serial.print(F(" R")); Serial.print(e.rack);
        Serial.print(F(" Slot ")); Serial.print(e.slot);
        Serial.print(F(" | Status: "));
        Serial.println(e.active ? F("ACTIVE") : F("DISABLED"));
      }
    }
  }

  // 4. Offline Logs Buffer in ROM
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offCount = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);
  Serial.print(F("    ► Persistent 'off_logs' Namespace: Total Buffered Offline Logs: "));
  Serial.println(offCount);
  if (offCount == 0) {
    Serial.println(F("        (No pending offline logs in ROM)"));
  } else {
    for (uint16_t i = 0; i < offCount; i++) {
      String key = "l_" + String(i);
      FirestoreLogEvent offEvent;
      xSemaphoreTake(nvsMutex, portMAX_DELAY);
      size_t readLen = offlineLogsPrefs.getBytes(key.c_str(), &offEvent, sizeof(offEvent));
      xSemaphoreGive(nvsMutex);
      if (readLen == sizeof(offEvent)) {
        Serial.print(F("        [Log #")); Serial.print(i + 1);
        Serial.print(F("] Doc ID: '")); Serial.print(offEvent.docId);
        Serial.print(F("' | Event: ")); Serial.print(offEvent.eventType);
        Serial.print(F(" | Student: ")); Serial.print(offEvent.studentName);
        Serial.print(F(" (")); Serial.print(offEvent.studentUID);
        Serial.print(F(") | Book: \"")); Serial.print(offEvent.bookTitle[0] ? offEvent.bookTitle : "N/A");
        Serial.print(F("\" | Shelf: ")); Serial.print(offEvent.shelf);
        Serial.print(F(" | Rack: ")); Serial.print(offEvent.rack);
        Serial.print(F(" | Time: ")); Serial.println(offEvent.timestamp);
      }
    }
  }

  // 4. Provisioned Wi-Fi Credentials in ROM
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  String provSSID = wifiPrefs.getString("ssid", "");
  xSemaphoreGive(nvsMutex);
  Serial.print(F("    ► Persistent 'wifi_cred' Namespace: Provisioned SSID: "));
  if (provSSID.length() > 0) {
    Serial.print(F("\""));
    Serial.print(provSSID);
    Serial.println(F("\" (ROM NVS)"));
  } else {
    Serial.print(F("None stored (using fallback \""));
    Serial.print(WIFI_SSID);
    Serial.println(F("\")"));
  }

  Serial.println(F("================================================================================"));
  Serial.println();
}

// Displays all currently pending background tasks, timers, sync flags, queues & FreeRTOS tasks (No LCD)
void dumpPendingTasks(String& summaryOut) {
  UBaseType_t fqWaiting = (firestoreQueue != NULL) ? uxQueueMessagesWaiting(firestoreQueue) : 0;
  UBaseType_t cqWaiting = (commandLogQueue != NULL) ? uxQueueMessagesWaiting(commandLogQueue) : 0;

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offCount = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);

  size_t cmdBufCount = 0;
  std::vector<String> cmdBufList;
  if (pendingCmdMutex != NULL) xSemaphoreTake(pendingCmdMutex, portMAX_DELAY);
  cmdBufCount = pendingCommandLogs.size();
  for (size_t i = 0; i < pendingCommandLogs.size(); i++) {
    if (pendingCommandLogs[i] != nullptr) {
      cmdBufList.push_back(pendingCommandLogs[i]->command + " (" + pendingCommandLogs[i]->docId + ")");
    }
  }
  if (pendingCmdMutex != NULL) xSemaphoreGive(pendingCmdMutex);

  Serial.println();
  Serial.println(F("================================================================================"));
  Serial.println(F("                    SHELFSENSE PENDING TASKS & QUEUES SUMMARY                   "));
  Serial.println(F("================================================================================"));

  // 1. Active User / Session Timers
  Serial.println(F("[1] ACTIVE PATRON SESSION & TIMERS:"));
  Serial.print(F("    • FSM State         : "));
  Serial.print(getStateName(currentState));
  if (currentState == WAITING_FOR_BOOK && sessionStartTime > 0) {
    unsigned long elMs = millis() - sessionStartTime;
    unsigned long remSec = (elMs < SESSION_TIMEOUT_MS) ? ((SESSION_TIMEOUT_MS - elMs + 999UL) / 1000UL) : 0UL;
    Serial.print(F(" | Student: \""));
    Serial.print(activeStudentName);
    Serial.print(F("\" | Timeout in: "));
    Serial.print(remSec);
    Serial.println(F("s"));
  } else {
    Serial.println(F(" (No active student-to-book wait timer)"));
  }

  Serial.print(F("    • Auto 20s ROM Sync : "));
  if (!sharedInitialSyncDone) {
    Serial.println(F("Waiting for initial boot sync to finish"));
  } else if (systemRestMode) {
    Serial.println(F("PAUSED (System in REST_MODE after 'clr')"));
  } else if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("PAUSED (Wi-Fi disconnected)"));
  } else if (currentState != WAITING_FOR_STUDENT) {
    Serial.println(F("DEFERRED (Patron session active)"));
  } else {
    unsigned long elSync = millis() - sharedLastRosterCheckMs;
    unsigned long remSyncSec = (elSync < 20000UL) ? ((20000UL - elSync + 999UL) / 1000UL) : 0UL;
    uint32_t nextCycle = sharedPeriodicSyncCycle + 1UL;
    bool nextHasSw = ((nextCycle % 2UL) == 1UL);
    Serial.print(F("Cycle #"));
    Serial.print(nextCycle);
    Serial.print(nextHasSw ? F(" (All 3: S+B+SW) in ") : F(" (S+B only) in "));
    Serial.print(remSyncSec);
    Serial.println(F("s"));
  }

  // 2. Pending Cloud / Sync Flags
  Serial.println(F("[2] PENDING CLOUD & SYNC TRIGGERS:"));
  Serial.print(F("    • Initial Boot Sync   : ")); Serial.println(sharedInitialSyncDone ? F("DONE") : F("PENDING"));
  Serial.print(F("    • Students Sync Flag  : ")); Serial.println(triggerSyncStudents ? F("QUEUED") : F("IDLE"));
  Serial.print(F("    • Books Sync Flag     : ")); Serial.println(triggerSyncBooks ? F("QUEUED") : F("IDLE"));
  Serial.print(F("    • Switches Sync Flag  : ")); Serial.println(triggerSyncSwitches ? F("QUEUED") : F("IDLE"));
  Serial.print(F("    • Clean Students Sync : ")); Serial.println(triggerCleanSyncStudents ? F("QUEUED") : F("IDLE"));
  Serial.print(F("    • Clean Books Sync    : ")); Serial.println(triggerCleanSyncBooks ? F("QUEUED") : F("IDLE"));
  Serial.print(F("    • Clean Switches Sync : ")); Serial.println(triggerCleanSyncSwitches ? F("QUEUED") : F("IDLE"));
  Serial.print(F("    • Post-Round Sync     : ")); Serial.println(triggerPostRoundSync ? F("QUEUED") : F("IDLE"));
  Serial.print(F("    • Manual Log Flush    : ")); Serial.println(triggerFlushOfflineLogs ? F("QUEUED") : F("IDLE"));
  Serial.print(F("    • LCD Update Notice   : ")); Serial.println(cloudDataUpdated ? F("PENDING DISPLAY") : F("IDLE"));
  Serial.print(F("    • Captive Portal AP   : "));
  if (captivePortalRunning) {
    Serial.print(F("ACTIVE (Clients attached: "));
    Serial.print(WiFi.softAPgetStationNum());
    Serial.println(F(")"));
  } else if (WiFi.status() != WL_CONNECTED && wifiDisconnectedStartTime > 0) {
    unsigned long offMs = millis() - wifiDisconnectedStartTime;
    unsigned long graceRem = (offMs < WIFI_DISCONNECT_GRACE_PERIOD_MS) ? ((WIFI_DISCONNECT_GRACE_PERIOD_MS - offMs) / 1000UL) : 0UL;
    Serial.print(F("INACTIVE (Wi-Fi grace period: "));
    Serial.print(graceRem);
    Serial.println(F("s left)"));
  } else {
    Serial.println(F("INACTIVE (Wi-Fi STA connected)"));
  }

  // 3. Pending Upload Queues & Offline ROM Logs
  Serial.println(F("[3] PENDING UPLOAD QUEUES & OFFLINE BUFFERS:"));
  Serial.print(F("    • RAM firestoreQueue  : ")); Serial.print(fqWaiting); Serial.println(F(" / 10 event(s)"));
  Serial.print(F("    • RAM commandLogQueue : ")); Serial.print(cqWaiting); Serial.println(F(" / 10 command(s)"));
  Serial.print(F("    • RAM pendingCmdLogs  : ")); Serial.print(cmdBufCount); Serial.println(F(" / 10 retry item(s)"));
  for (size_t i = 0; i < cmdBufList.size(); i++) {
    Serial.print(F("        - Retry #")); Serial.print(i + 1); Serial.print(F(": "));
    Serial.println(cmdBufList[i]);
  }
  Serial.print(F("    • NVS 'off_logs' ROM  : ")); Serial.print(offCount); Serial.println(F(" / 20 buffered log(s)"));

  // 4. Live FreeRTOS Tasks Snapshot
  Serial.println(F("[4] LIVE FREERTOS OS TASKS:"));
  UBaseType_t numTasks = uxTaskGetNumberOfTasks();
  TaskStatus_t* pxTasks = (TaskStatus_t*)pvPortMalloc(numTasks * sizeof(TaskStatus_t));
  if (pxTasks != NULL) {
    numTasks = uxTaskGetSystemState(pxTasks, numTasks, NULL);
    for (UBaseType_t i = 0; i < numTasks; i++) {
      const char* st = "?";
      switch (pxTasks[i].eCurrentState) {
        case eRunning:   st = "RUNNING"; break;
        case eReady:     st = "READY"; break;
        case eBlocked:   st = "BLOCKED"; break;
        case eSuspended: st = "SUSPENDED"; break;
        case eDeleted:   st = "DELETED"; break;
        default: break;
      }
      Serial.print(F("    • "));
      Serial.print(pxTasks[i].pcTaskName);
      Serial.print(F(" [Core "));
      if (pxTasks[i].xCoreID == 0 || pxTasks[i].xCoreID == 1) Serial.print(pxTasks[i].xCoreID);
      else Serial.print(F("Any"));
      Serial.print(F(" | "));
      Serial.print(st);
      Serial.print(F(" | Prio "));
      Serial.print((unsigned int)pxTasks[i].uxCurrentPriority);
      Serial.print(F(" | MinStack "));
      Serial.print((unsigned int)(pxTasks[i].usStackHighWaterMark * sizeof(StackType_t)));
      Serial.println(F(" B]"));
    }
    vPortFree(pxTasks);
  }
  Serial.println(F("================================================================================"));
  Serial.println();

  summaryOut = "[PENDING-TASKS] State=" + String(getStateName(currentState)) +
               " | SyncCycle=" + String(sharedPeriodicSyncCycle) +
               " | SyncFlags(S/B/SW/Flush)=" + String(triggerSyncStudents ? "1" : "0") + "/" +
               String(triggerSyncBooks ? "1" : "0") + "/" +
               String(triggerSyncSwitches ? "1" : "0") + "/" +
               String(triggerFlushOfflineLogs ? "1" : "0") +
               " | Queues(FS=" + String(fqWaiting) + ",Cmd=" + String(cqWaiting) +
               ",CmdBuf=" + String(cmdBufCount) + ",OffROM=" + String(offCount) + ")";
}

// Inspects every individual pending offline ROM log and RAM command retry item (No LCD)
void dumpPendingLogsDetail(String& summaryOut) {
  UBaseType_t fqWaiting = (firestoreQueue != NULL) ? uxQueueMessagesWaiting(firestoreQueue) : 0;
  UBaseType_t cqWaiting = (commandLogQueue != NULL) ? uxQueueMessagesWaiting(commandLogQueue) : 0;

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offCount = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);

  size_t cmdBufCount = 0;
  std::vector<String> cmdLines;
  if (pendingCmdMutex != NULL) xSemaphoreTake(pendingCmdMutex, portMAX_DELAY);
  cmdBufCount = pendingCommandLogs.size();
  for (size_t i = 0; i < pendingCommandLogs.size(); i++) {
    if (pendingCommandLogs[i] != nullptr) {
      cmdLines.push_back("'" + pendingCommandLogs[i]->command + "' (Doc: " + pendingCommandLogs[i]->docId + ", Status: " + pendingCommandLogs[i]->executionStatus + ")");
    }
  }
  if (pendingCmdMutex != NULL) xSemaphoreGive(pendingCmdMutex);

  Serial.println();
  Serial.println(F("================================================================================"));
  Serial.println(F("                 SHELFSENSE PENDING CLOUD & OFFLINE LOGS QUEUE                  "));
  Serial.println(F("================================================================================"));
  Serial.print(F("  RAM Queues: firestoreQueue="));
  Serial.print(fqWaiting);
  Serial.print(F("/10 | commandLogQueue="));
  Serial.print(cqWaiting);
  Serial.println(F("/10"));

  Serial.print(F("  Buffered Retry Command Logs (pendingCommandLogs): "));
  Serial.println(cmdBufCount);
  for (size_t i = 0; i < cmdLines.size(); i++) {
    Serial.print(F("    [Cmd #")); Serial.print(i + 1); Serial.print(F("] "));
    Serial.println(cmdLines[i]);
  }

  Serial.print(F("  Persistent Offline Logs in ROM ('off_logs'): "));
  Serial.println(offCount);
  if (offCount == 0) {
    Serial.println(F("    (No pending offline logs stored in NVS ROM)"));
  } else {
    for (uint16_t i = 0; i < offCount; i++) {
      String key = "l_" + String(i);
      FirestoreLogEvent offEvent;
      xSemaphoreTake(nvsMutex, portMAX_DELAY);
      size_t readLen = offlineLogsPrefs.getBytes(key.c_str(), &offEvent, sizeof(offEvent));
      xSemaphoreGive(nvsMutex);
      if (readLen == sizeof(offEvent)) {
        const char* col = resolveLogCollection(offEvent.collectionPath, offEvent.eventType);
        Serial.print(F("    [ROM #")); Serial.print(i + 1);
        Serial.print(F("] Doc='")); Serial.print(offEvent.docId);
        Serial.print(F("' | Col=")); Serial.print(col);
        Serial.print(F(" | Event=")); Serial.print(offEvent.eventType);
        Serial.print(F(" | Student=")); Serial.print(offEvent.studentName[0] ? offEvent.studentName : "-");
        Serial.print(F(" | Book=")); Serial.print(offEvent.bookTitle[0] ? offEvent.bookTitle : "-");
        Serial.print(F(" (S")); Serial.print(offEvent.shelf);
        Serial.print(F(" R")); Serial.print(offEvent.rack);
        Serial.print(F(") | Time=")); Serial.println(offEvent.timestamp);
      } else {
        Serial.print(F("    [ROM #")); Serial.print(i + 1);
        Serial.println(F("] (Stale pre-upgrade entry; will auto-clean on next flush)"));
      }
    }
  }
  Serial.println(F("================================================================================"));
  Serial.println();

  summaryOut = "[PENDING-LOGS] OffROM=" + String(offCount) +
               " | CmdBuf=" + String(cmdBufCount) +
               " | FSQueue=" + String(fqWaiting) +
               " | CmdQueue=" + String(cqWaiting);
}

// Immediately triggers Core 0 to drain offline ROM logs, command retries, and pending syncs (No LCD)
bool triggerFlushPendingTasks(String& summaryOut) {
  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offCount = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);

  size_t cmdBufCount = 0;
  if (pendingCmdMutex != NULL) xSemaphoreTake(pendingCmdMutex, portMAX_DELAY);
  cmdBufCount = pendingCommandLogs.size();
  if (pendingCmdMutex != NULL) xSemaphoreGive(pendingCmdMutex);

  triggerFlushOfflineLogs = true;
  if (WiFi.status() == WL_CONNECTED && firebaseReadyState) {
    systemRestMode = false;
    triggerSyncStudents = true;
    triggerSyncBooks = true;
    triggerSyncSwitches = true;
  }

  Serial.println(F("---------------------------------------------------"));
  Serial.println(F("[FLUSH]    Immediate pending tasks & offline logs flush dispatched to Core 0!"));
  Serial.print(F("           Offline ROM logs queued : ")); Serial.println(offCount);
  Serial.print(F("           Command retry logs      : ")); Serial.println(cmdBufCount);
  Serial.print(F("           Network / Firebase      : "));
  Serial.println((WiFi.status() == WL_CONNECTED && firebaseReadyState) ? F("ONLINE (Uploading now)") : F("OFFLINE/WAITING (Will upload on connect)"));
  Serial.println(F("---------------------------------------------------"));

  addDashboardLog("SYSTEM", "FLUSH", "Manual pending flush dispatched to Core 0");
  summaryOut = "[FLUSH] Triggered Core 0 drain: OffROM=" + String(offCount) +
               ", CmdRetry=" + String(cmdBufCount) +
               ", Online=" + String((WiFi.status() == WL_CONNECTED && firebaseReadyState) ? "YES" : "NO");
  return true;
}

// Immediately triggers manual upload of pending offline/RAM logs to Firebase without changing ROM catalogs (No LCD)
bool triggerManualLogSync(String& summaryOut) {
  UBaseType_t fqWaiting = (firestoreQueue != NULL) ? uxQueueMessagesWaiting(firestoreQueue) : 0;
  UBaseType_t cqWaiting = (commandLogQueue != NULL) ? uxQueueMessagesWaiting(commandLogQueue) : 0;

  xSemaphoreTake(nvsMutex, portMAX_DELAY);
  uint16_t offCount = offlineLogsPrefs.getUShort("count", 0);
  xSemaphoreGive(nvsMutex);

  size_t cmdBufCount = 0;
  if (pendingCmdMutex != NULL) xSemaphoreTake(pendingCmdMutex, portMAX_DELAY);
  cmdBufCount = pendingCommandLogs.size();
  if (pendingCmdMutex != NULL) xSemaphoreGive(pendingCmdMutex);

  bool onlineReady = (WiFi.status() == WL_CONNECTED && firebaseReadyState);
  triggerFlushOfflineLogs = true;

  Serial.println(F("---------------------------------------------------"));
  Serial.println(F("[LOG-SYNC] Manual Firebase Log Sync ('logsync') triggered!"));
  Serial.print(F("           Offline ROM logs ('off_logs') : ")); Serial.println(offCount);
  Serial.print(F("           RAM firestoreQueue waiting    : ")); Serial.println(fqWaiting);
  Serial.print(F("           RAM commandLogQueue / retry   : "));
  Serial.print(cqWaiting); Serial.print(F(" / ")); Serial.println(cmdBufCount);
  Serial.print(F("           Firebase Status               : "));
  Serial.println(onlineReady ? F("READY (Uploading all logs to Firebase now)") : F("OFFLINE / NOT READY (Queued to upload once connected)"));
  Serial.println(F("---------------------------------------------------"));

  addDashboardLog("CLOUD", "LOG-SYNC", onlineReady ? "Manual log sync to Firebase triggered" : "Manual log sync queued (offline)");
  summaryOut = "[LOG-SYNC] OffROM=" + String(offCount) +
               ", FSQueue=" + String(fqWaiting) +
               ", CmdQueue=" + String(cqWaiting) +
               ", CmdRetry=" + String(cmdBufCount) +
               ", Firebase=" + String(onlineReady ? "READY" : "OFFLINE");
  return true;
}
// First reads ROM, then reads Firestore 'student_names'. If differences exist, updates ROM.
bool compareAndSyncRoster(bool isBoot, bool &outDiffDetected) {
  outDiffDetected = false;
  if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
    return false;
  }

  Serial.println(F("[AUTH-SYNC] Reading ROM cache & checking Firestore student_names collection..."));

  // 1. Read current ROM roster
  std::vector<String> romUIDs = getAllROMUIDs();
  struct RosterEntry {
    String uid;
    String name;
    bool active;
  };
  std::vector<RosterEntry> romList;
  for (size_t i = 0; i < romUIDs.size(); i++) {
    StudentRecord rec;
    if (getStudentFromROM(romUIDs[i].c_str(), rec)) {
      RosterEntry e;
      e.uid = romUIDs[i];
      e.name = String(rec.name);
      e.active = rec.active;
      romList.push_back(e);
    }
  }

  // 2. Fetch Firestore student_names collection on Core 0 with pagination support
  std::vector<RosterEntry> cloudList;
  String pageToken = "";
  bool fetchFailed = false;

  fbdo.clear();

  do {
    if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
      firebaseReadyState = false;
      fetchFailed = true;
      break;
    }
    Serial.println(F("[AUTH-SYNC] Sending GET collection request to Firestore..."));
    Serial.printf("[HEAP] Free: %lu | Max Alloc: %lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());
    bool getOk = Firebase.Firestore.listDocuments(&fbdo, FIREBASE_PROJECT_ID, "", FIRESTORE_STUDENTS, 20, pageToken.c_str(), "", "", false);
    int httpCode = fbdo.httpCode();
    String payload = "";
    String errorReason = "";

    if (getOk && httpCode == 200) {
      payload = fbdo.payload();
      Serial.print(F("[AUTH-SYNC] Received collection response (HTTP 200). Size: "));
      Serial.print(payload.length());
      Serial.println(F(" bytes. Parsing page data..."));
    } else {
      errorReason = fbdo.errorReason();
      Serial.print(F("[AUTH-SYNC] Failed to fetch documents from Firestore. HTTP: "));
      Serial.print(httpCode);
      Serial.print(F(" | Error: "));
      Serial.println(errorReason);
      fbdo.clear();
      vTaskDelay(pdMS_TO_TICKS(1000));
      fetchFailed = true;
      break;
    }

    FirebaseJson json;
    json.setJsonData(payload);
    fbdo.clear();
    payload = "";

    // Extract nextPageToken if present
    FirebaseJsonData nextTokenData;
    if (json.get(nextTokenData, "nextPageToken") && nextTokenData.success) {
      pageToken = nextTokenData.stringValue;
      pageToken.trim();
    } else {
      pageToken = "";
    }

    FirebaseJsonData docsData;
    json.get(docsData, "documents");

    if (docsData.success && docsData.type == "array") {
      FirebaseJsonArray arr;
      docsData.getArray(arr);
      size_t numDocs = arr.size();

      for (size_t i = 0; i < numDocs; i++) {
        FirebaseJsonData itemData;
        arr.get(itemData, i);
        if (itemData.success) {
          FirebaseJson docJson;
          itemData.getJSON(docJson);

          FirebaseJsonData resNameData, nameData;
          docJson.get(resNameData, "name");
          docJson.get(nameData, "fields/name/stringValue");

          // Parse active status supporting booleanValue, stringValue ("true"/"false"), integerValue (1/0), and raw active object
          bool isActive = true;
          FirebaseJsonData bVal, sVal, iVal, rawActive;
          if (docJson.get(bVal, "fields/active/booleanValue") && bVal.success) {
            String bStr = bVal.stringValue;
            bStr.trim();
            bStr.toLowerCase();
            if (bStr == "false" || bStr == "0") {
              isActive = false;
            } else {
              isActive = bVal.boolValue;
            }
          } else if (docJson.get(sVal, "fields/active/stringValue") && sVal.success) {
            String s = sVal.stringValue;
            s.trim();
            s.toLowerCase();
            isActive = (s == "true" || s == "1");
          } else if (docJson.get(iVal, "fields/active/integerValue") && iVal.success) {
            isActive = (iVal.intValue != 0);
          } else if (docJson.get(rawActive, "fields/active") && rawActive.success) {
            String raw = rawActive.stringValue;
            raw.trim();
            raw.toLowerCase();
            if (raw == "false" || raw == "0" || raw.indexOf("false") >= 0) {
              isActive = false;
            }
          }

          if (resNameData.success && nameData.success) {
            String fullPath = resNameData.stringValue;
            int lastSlash = fullPath.lastIndexOf('/');
            String uid = (lastSlash >= 0) ? fullPath.substring(lastSlash + 1) : fullPath;
            uid.trim();
            uid.toUpperCase();

            String studentName = nameData.stringValue;
            studentName.trim();

            if (uid.length() > 0 && studentName.length() > 0) {
              RosterEntry e;
              e.uid = uid;
              e.name = studentName;
              e.active = isActive;
              cloudList.push_back(e);
            }
          }
        }
      }
    }
  } while (pageToken.length() > 0);

  if (fetchFailed) {
    return false;
  }

  // 3. Compare romList with cloudList
  bool diff = false;
  if (romList.size() != cloudList.size()) {
    diff = true;
    Serial.print(F("[AUTH-SYNC] Difference: Student count changed (ROM: "));
    Serial.print(romList.size());
    Serial.print(F(", Cloud: "));
    Serial.print(cloudList.size());
    Serial.println(F(")"));
  } else {
    for (size_t c = 0; c < cloudList.size(); c++) {
      bool found = false;
      for (size_t r = 0; r < romList.size(); r++) {
        if (cloudList[c].uid == romList[r].uid) {
          found = true;
          if (cloudList[c].name != romList[r].name) {
            diff = true;
            Serial.print(F("[AUTH-SYNC] Difference: Student name changed for UID "));
            Serial.print(cloudList[c].uid);
            Serial.print(F(" (\""));
            Serial.print(romList[r].name);
            Serial.print(F("\" -> \""));
            Serial.print(cloudList[c].name);
            Serial.println(F("\")"));
          }
          if (cloudList[c].active != romList[r].active) {
            diff = true;
            Serial.print(F("[AUTH-SYNC] Difference: Student active status changed for UID "));
            Serial.print(cloudList[c].uid);
            Serial.print(F(" ("));
            Serial.print(romList[r].active ? F("active") : F("suspended"));
            Serial.print(F(" -> "));
            Serial.print(cloudList[c].active ? F("active") : F("suspended"));
            Serial.println(F(")"));
          }
          break;
        }
      }
      if (!found) {
        diff = true;
        Serial.print(F("[AUTH-SYNC] Difference: Student UID in cloud not found in ROM: "));
        Serial.println(cloudList[c].uid);
        break;
      }
      if (diff) break;
    }
  }

  if (diff) {
    Serial.println(F("[AUTH-SYNC] Updating ROM cache with fresh Firestore roster..."));
    xSemaphoreTake(nvsMutex, portMAX_DELAY);
    studentPrefs.clear();
    String newUids = "";
    for (size_t i = 0; i < cloudList.size(); i++) {
      String val = cloudList[i].name + "|" + (cloudList[i].active ? "1" : "0");
      studentPrefs.putString(cloudList[i].uid.c_str(), val);
      if (newUids.length() > 0) newUids += ",";
      newUids += cloudList[i].uid;
      Serial.print(F("[AUTH-SYNC] Cached: \""));
      Serial.print(cloudList[i].name);
      Serial.print(F("\" [UID: "));
      Serial.print(cloudList[i].uid);
      Serial.print(F(" | Active: "));
      Serial.print(cloudList[i].active ? F("true") : F("false"));
      Serial.println(F("]"));
    }
    studentPrefs.putString("__uids__", newUids);
    xSemaphoreGive(nvsMutex);
    Serial.print(F("[AUTH-SYNC] ROM update complete. Total students cached: "));
    Serial.println(cloudList.size());

    if (!isBoot) {
      outDiffDetected = true;
      Serial.println(F("[AUTH-SYNC] Roster hot-reloaded in NVS (no reboot required)."));
    }
  } else {
    Serial.println(F("[AUTH-SYNC] Periodic 20s check: ROM cache and Firestore match perfectly. No changes."));
  }

  return true;
}

// Boot-Time Roster Synchronization entry point
bool syncStudentsFromCloud() {
  bool unused = false;
  return compareAndSyncRoster(true /* isBoot */, unused);
}

// Parses a small integer field (e.g. shelf/rack) from a Firestore REST document across candidate field names
uint8_t parseFirestoreIntField(FirebaseJson& docJson, const char* const* fieldNames, size_t count, uint8_t defaultVal, bool& outFound) {
  outFound = false;
  FirebaseJsonData fieldData;
  char path[64];

  for (size_t i = 0; i < count; i++) {
    snprintf(path, sizeof(path), "fields/%s/integerValue", fieldNames[i]);
    if (docJson.get(fieldData, path) && fieldData.success) {
      long v = fieldData.intValue;
      outFound = true;
      return (uint8_t)((v < 0) ? 0 : (v > 255 ? 255 : v));
    }

    snprintf(path, sizeof(path), "fields/%s/doubleValue", fieldNames[i]);
    if (docJson.get(fieldData, path) && fieldData.success) {
      long v = (long)fieldData.doubleValue;
      outFound = true;
      return (uint8_t)((v < 0) ? 0 : (v > 255 ? 255 : v));
    }

    snprintf(path, sizeof(path), "fields/%s/stringValue", fieldNames[i]);
    if (docJson.get(fieldData, path) && fieldData.success) {
      String s = fieldData.stringValue;
      s.trim();
      if (s.length() > 0) {
        long v = s.toInt();
        outFound = true;
        return (uint8_t)((v < 0) ? 0 : (v > 255 ? 255 : v));
      }
    }
  }
  return defaultVal;
}

// Periodic (every 20s) & Boot-Time Book Catalog Synchronization with Diff Detection
// First reads ROM, then reads Firestore 'book_names'. If differences exist, updates ROM.
bool compareAndSyncBooks(bool isBoot, bool &outDiffDetected) {
  outDiffDetected = false;
  if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
    return false;
  }

  Serial.println(F("[BOOK-SYNC] Reading ROM book cache & checking Firestore book_names collection..."));

  // 1. Read current ROM book catalog
  std::vector<String> romUIDs = getAllROMBookUIDs();
  struct BookEntry {
    String uid;
    String title;
    uint8_t shelf;
    uint8_t rack;
    uint8_t slot;
    bool active;
  };
  std::vector<BookEntry> romList;
  for (size_t i = 0; i < romUIDs.size(); i++) {
    BookRecord rec;
    if (getBookFromROM(romUIDs[i].c_str(), rec)) {
      BookEntry e;
      e.uid = romUIDs[i];
      e.title = String(rec.title);
      e.shelf = rec.shelf;
      e.rack = rec.rack;
      e.slot = rec.slot;
      e.active = rec.active;
      romList.push_back(e);
    }
  }

  // 2. Fetch Firestore book_names collection on Core 0 with pagination support
  std::vector<BookEntry> cloudList;
  String pageToken = "";
  bool fetchFailed = false;

  fbdo.clear();

  do {
    if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
      firebaseReadyState = false;
      fetchFailed = true;
      break;
    }
    Serial.println(F("[BOOK-SYNC] Sending GET collection request to Firestore (book_names)..."));
    bool getOk = Firebase.Firestore.listDocuments(&fbdo, FIREBASE_PROJECT_ID, "", FIRESTORE_BOOKS, 20, pageToken.c_str(), "", "", false);
    int httpCode = fbdo.httpCode();
    String payload = "";
    String errorReason = "";

    if (getOk && httpCode == 200) {
      payload = fbdo.payload();
      Serial.print(F("[BOOK-SYNC] Received collection response (HTTP 200). Size: "));
      Serial.print(payload.length());
      Serial.println(F(" bytes. Parsing page data..."));
    } else {
      errorReason = fbdo.errorReason();
      Serial.print(F("[BOOK-SYNC] Failed to fetch documents from Firestore. HTTP: "));
      Serial.print(httpCode);
      Serial.print(F(" | Error: "));
      Serial.println(errorReason);
      fbdo.clear();
      vTaskDelay(pdMS_TO_TICKS(1000));
      fetchFailed = true;
      break;
    }

    FirebaseJson json;
    json.setJsonData(payload);
    fbdo.clear();
    payload = "";

    // Extract nextPageToken if present
    FirebaseJsonData nextTokenData;
    if (json.get(nextTokenData, "nextPageToken") && nextTokenData.success) {
      pageToken = nextTokenData.stringValue;
      pageToken.trim();
    } else {
      pageToken = "";
    }

    FirebaseJsonData docsData;
    json.get(docsData, "documents");

    if (docsData.success && docsData.type == "array") {
      FirebaseJsonArray arr;
      docsData.getArray(arr);
      size_t numDocs = arr.size();

      for (size_t i = 0; i < numDocs; i++) {
        FirebaseJsonData itemData;
        arr.get(itemData, i);
        if (itemData.success) {
          FirebaseJson docJson;
          itemData.getJSON(docJson);

          FirebaseJsonData resNameData, titleData, nameData;
          docJson.get(resNameData, "name");

          String bookTitle = "";
          if (docJson.get(titleData, "fields/title/stringValue") && titleData.success) {
            bookTitle = titleData.stringValue;
          } else if (docJson.get(nameData, "fields/name/stringValue") && nameData.success) {
            bookTitle = nameData.stringValue;
          }
          bookTitle.trim();

          static const char* const shelfFieldNames[] = {"shelf"};
          static const char* const rackFieldNames[]  = {"rack"};
          static const char* const slotFieldNames[]  = {"slot", "switch"};
          bool shelfFound = false;
          bool rackFound  = false;
          bool slotFound  = false;
          uint8_t shelf = parseFirestoreIntField(docJson, shelfFieldNames, 1, 1, shelfFound);
          uint8_t rack  = parseFirestoreIntField(docJson, rackFieldNames, 1, 1, rackFound);
          uint8_t slot  = parseFirestoreIntField(docJson, slotFieldNames, 2, 0, slotFound);

          // Active parsing
          bool isActive = true;
          FirebaseJsonData bVal, sVal, iVal, rawActive;
          if (docJson.get(bVal, "fields/active/booleanValue") && bVal.success) {
            String bStr = bVal.stringValue;
            bStr.trim();
            bStr.toLowerCase();
            if (bStr == "false" || bStr == "0") {
              isActive = false;
            } else {
              isActive = bVal.boolValue;
            }
          } else if (docJson.get(sVal, "fields/active/stringValue") && sVal.success) {
            String s = sVal.stringValue;
            s.trim();
            s.toLowerCase();
            isActive = (s == "true" || s == "1");
          } else if (docJson.get(iVal, "fields/active/integerValue") && iVal.success) {
            isActive = (iVal.intValue != 0);
          } else if (docJson.get(rawActive, "fields/active") && rawActive.success) {
            String raw = rawActive.stringValue;
            raw.trim();
            raw.toLowerCase();
            if (raw == "false" || raw == "0" || raw.indexOf("false") >= 0) {
              isActive = false;
            }
          }

          if (resNameData.success) {
            String fullPath = resNameData.stringValue;
            int lastSlash = fullPath.lastIndexOf('/');
            String uid = (lastSlash >= 0) ? fullPath.substring(lastSlash + 1) : fullPath;
            uid.trim();
            uid.toUpperCase();

            if (uid.length() > 0 && bookTitle.length() > 0) {
              if (!shelfFound || !rackFound) {
                Serial.print(F("[BOOK-SYNC] WARN: Book UID "));
                Serial.print(uid);
                Serial.println(F(" is missing integer 'shelf' or 'rack' in Firestore; defaulting missing field to 1."));
              }
              BookEntry e;
              e.uid = uid;
              e.title = bookTitle;
              e.shelf = shelf;
              e.rack = rack;
              e.slot = slot;
              e.active = isActive;
              cloudList.push_back(e);
            }
          }
        }
      }
    }
  } while (pageToken.length() > 0);

  if (fetchFailed) {
    return false;
  }

  // 3. Compare romList with cloudList
  bool diff = false;
  if (romList.size() != cloudList.size()) {
    diff = true;
    Serial.print(F("[BOOK-SYNC] Difference: Book count changed (ROM: "));
    Serial.print(romList.size());
    Serial.print(F(", Cloud: "));
    Serial.print(cloudList.size());
    Serial.println(F(")"));
  } else {
    for (size_t c = 0; c < cloudList.size(); c++) {
      bool found = false;
      for (size_t r = 0; r < romList.size(); r++) {
        if (cloudList[c].uid == romList[r].uid) {
          found = true;
          if (cloudList[c].title != romList[r].title) {
            diff = true;
            Serial.print(F("[BOOK-SYNC] Difference: Book title changed for UID "));
            Serial.print(cloudList[c].uid);
            Serial.print(F(" (\""));
            Serial.print(romList[r].title);
            Serial.print(F("\" -> \""));
            Serial.print(cloudList[c].title);
            Serial.println(F("\")"));
          }
          if (cloudList[c].shelf != romList[r].shelf) {
            diff = true;
            Serial.print(F("[BOOK-SYNC] Difference: Shelf location changed for UID "));
            Serial.print(cloudList[c].uid);
            Serial.print(F(" ("));
            Serial.print(romList[r].shelf);
            Serial.print(F(" -> "));
            Serial.print(cloudList[c].shelf);
            Serial.println(F(")"));
          }
          if (cloudList[c].rack != romList[r].rack) {
            diff = true;
            Serial.print(F("[BOOK-SYNC] Difference: Rack location changed for UID "));
            Serial.print(cloudList[c].uid);
            Serial.print(F(" ("));
            Serial.print(romList[r].rack);
            Serial.print(F(" -> "));
            Serial.print(cloudList[c].rack);
            Serial.println(F(")"));
          }
          if (cloudList[c].slot != romList[r].slot) {
            diff = true;
            Serial.print(F("[BOOK-SYNC] Difference: Switch slot changed for UID "));
            Serial.print(cloudList[c].uid);
            Serial.print(F(" ("));
            Serial.print(romList[r].slot);
            Serial.print(F(" -> "));
            Serial.print(cloudList[c].slot);
            Serial.println(F(")"));
          }
          if (cloudList[c].active != romList[r].active) {
            diff = true;
            Serial.print(F("[BOOK-SYNC] Difference: Book active status changed for UID "));
            Serial.print(cloudList[c].uid);
            Serial.print(F(" ("));
            Serial.print(romList[r].active ? F("active") : F("suspended"));
            Serial.print(F(" -> "));
            Serial.print(cloudList[c].active ? F("active") : F("suspended"));
            Serial.println(F(")"));
          }
          break;
        }
      }
      if (!found) {
        diff = true;
        Serial.print(F("[BOOK-SYNC] Difference: Book UID in cloud not found in ROM: "));
        Serial.println(cloudList[c].uid);
        break;
      }
      if (diff) break;
    }
  }

  if (diff) {
    Serial.println(F("[BOOK-SYNC] Updating ROM book cache with fresh Firestore catalog..."));
    xSemaphoreTake(nvsMutex, portMAX_DELAY);
    bookPrefs.clear();
    String newUids = "";
    for (size_t i = 0; i < cloudList.size(); i++) {
      String val = cloudList[i].title + "|" + String(cloudList[i].shelf) + "|" + String(cloudList[i].rack) + "|" + (cloudList[i].active ? "1" : "0") + "|" + String(cloudList[i].slot);
      bookPrefs.putString(cloudList[i].uid.c_str(), val);
      if (newUids.length() > 0) newUids += ",";
      newUids += cloudList[i].uid;
      Serial.print(F("[BOOK-SYNC] Cached: \""));
      Serial.print(cloudList[i].title);
      Serial.print(F("\" [UID: "));
      Serial.print(cloudList[i].uid);
      Serial.print(F(" | Shelf: "));
      Serial.print(cloudList[i].shelf);
      Serial.print(F(" | Rack: "));
      Serial.print(cloudList[i].rack);
      Serial.print(F(" | Active: "));
      Serial.print(cloudList[i].active ? F("true") : F("false"));
      Serial.println(F("]"));
    }
    bookPrefs.putString("__uids__", newUids);
    xSemaphoreGive(nvsMutex);
    Serial.print(F("[BOOK-SYNC] ROM book update complete. Total books cached: "));
    Serial.println(cloudList.size());
    refreshBookSwitchMappings();

    if (!isBoot) {
      outDiffDetected = true;
      Serial.println(F("[BOOK-SYNC] Book catalog hot-reloaded in NVS (no reboot required)."));
    }
  } else {
    Serial.println(F("[BOOK-SYNC] Periodic 20s check: ROM book cache and Firestore match perfectly. No changes."));
  }

  return true;
}

// Boot-Time Book Catalog Synchronization entry point
bool syncBooksFromCloud() {
  bool unused = false;
  return compareAndSyncBooks(true /* isBoot */, unused);
}

// Periodic (every alternate 20s cycle) & Boot-Time Switch Connections Sync with Diff Detection
// Reads ROM "switches", then reads Firestore 'switches_connection'. Seeds defaults if Firestore is empty.
bool compareAndSyncSwitches(bool isBoot, bool &outDiffDetected) {
  outDiffDetected = false;
  if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
    return false;
  }

  Serial.println(F("[SWITCH-SYNC] Reading ROM switch cache & checking Firestore 'switches_connection'..."));

  // 1. Read current ROM switch config list
  std::vector<String> romIDs = getAllROMSwitchIDs();
  std::vector<SwitchConfigEntry> romList;
  for (size_t i = 0; i < romIDs.size(); i++) {
    SwitchConfigEntry e;
    if (getSwitchFromROM(romIDs[i].c_str(), e)) {
      romList.push_back(e);
    }
  }

  // 2. Fetch Firestore 'switches_connection' collection with pagination support
  std::vector<SwitchConfigEntry> cloudList;
  String pageToken = "";
  bool fetchFailed = false;

  fbdo.clear();

  do {
    if (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
      firebaseReadyState = false;
      fetchFailed = true;
      break;
    }
    Serial.println(F("[SWITCH-SYNC] Sending GET collection request to Firestore (switches_connection)..."));
    bool getOk = Firebase.Firestore.listDocuments(&fbdo, FIREBASE_PROJECT_ID, "", FIRESTORE_SWITCHES, 20, pageToken.c_str(), "", "", false);
    int httpCode = fbdo.httpCode();
    String payload = "";
    String errorReason = "";

    if (getOk && httpCode == 200) {
      payload = fbdo.payload();
      Serial.print(F("[SWITCH-SYNC] Received collection response (HTTP 200). Size: "));
      Serial.print(payload.length());
      Serial.println(F(" bytes. Parsing page data..."));
    } else {
      errorReason = fbdo.errorReason();
      Serial.print(F("[SWITCH-SYNC] Failed to fetch documents from Firestore. HTTP: "));
      Serial.print(httpCode);
      Serial.print(F(" | Error: "));
      Serial.println(errorReason);
      fbdo.clear();
      vTaskDelay(pdMS_TO_TICKS(1000));
      fetchFailed = true;
      break;
    }

    FirebaseJson json;
    json.setJsonData(payload);
    fbdo.clear();
    payload = "";

    FirebaseJsonData nextTokenData;
    if (json.get(nextTokenData, "nextPageToken") && nextTokenData.success) {
      pageToken = nextTokenData.stringValue;
      pageToken.trim();
    } else {
      pageToken = "";
    }

    FirebaseJsonData docsData;
    json.get(docsData, "documents");

    if (docsData.success && docsData.type == "array") {
      FirebaseJsonArray arr;
      docsData.getArray(arr);
      size_t numDocs = arr.size();

      for (size_t i = 0; i < numDocs; i++) {
        FirebaseJsonData itemData;
        arr.get(itemData, i);
        if (!itemData.success) continue;

        FirebaseJson docJson;
        itemData.getJSON(docJson);

        FirebaseJsonData resNameData;
        if (!docJson.get(resNameData, "name") || !resNameData.success) continue;

        String fullPath = resNameData.stringValue;
        int lastSlash = fullPath.lastIndexOf('/');
        String docId = (lastSlash >= 0) ? fullPath.substring(lastSlash + 1) : fullPath;
        docId.trim();
        docId.toUpperCase();
        if (docId.length() == 0) continue;

        // Parse numeric switch ID from 'id' field or trailing digits of docId (e.g. "SW12" -> 12)
        static const char* const idNames[]    = {"id", "switchId"};
        static const char* const pinNames[]   = {"pin", "gpio"};
        static const char* const shelfNames[] = {"shelf"};
        static const char* const rackNames[]  = {"rack"};
        static const char* const slotNames[]  = {"slot"};
        bool idFound = false, pinFound = false, shelfFound = false, rackFound = false, slotFound = false;

        uint8_t derivedId = 0;
        for (size_t k = 0; k < docId.length(); k++) {
          if (isdigit((unsigned char)docId[k])) {
            derivedId = (uint8_t)docId.substring(k).toInt();
            break;
          }
        }
        uint8_t swId  = parseFirestoreIntField(docJson, idNames, 2, derivedId, idFound);
        uint8_t pin   = parseFirestoreIntField(docJson, pinNames, 2, 255, pinFound);
        uint8_t shelf = parseFirestoreIntField(docJson, shelfNames, 1, 1, shelfFound);
        uint8_t rack  = parseFirestoreIntField(docJson, rackNames, 1, 1, rackFound);
        uint8_t slot  = parseFirestoreIntField(docJson, slotNames, 1, 1, slotFound);

        if (!pinFound || !isSafeEsp32SwitchPin(pin)) {
          Serial.print(F("[SWITCH-SYNC] WARN: Skipping '"));
          Serial.print(docId);
          Serial.print(F("' — missing or unsafe GPIO "));
          Serial.println(pin);
          continue;
        }

        // Parse pull-up mode (auto-force false on input-only GPIOs 34, 35, 36, 39)
        bool hasPullup = !(pin == 34 || pin == 35 || pin == 36 || pin == 39);
        FirebaseJsonData puData;
        if (docJson.get(puData, "fields/pullup/stringValue") && puData.success) {
          String pu = puData.stringValue;
          pu.trim();
          pu.toUpperCase();
          if (pu == "INPUT" || pu == "EXT" || pu == "EXT_10K" || pu == "EXTERNAL") {
            hasPullup = false;
          } else if (pu == "INPUT_PULLUP" || pu == "INTERNAL" || pu == "PULLUP") {
            hasPullup = !(pin == 34 || pin == 35 || pin == 36 || pin == 39);
          }
        }

        // Parse optional pinned Book UID
        String bookUid = "";
        FirebaseJsonData buData;
        if (docJson.get(buData, "fields/bookUID/stringValue") && buData.success) {
          bookUid = buData.stringValue;
          bookUid.trim();
          bookUid.toUpperCase();
        }

        // Parse active flag (defaults to true)
        bool isActive = true;
        FirebaseJsonData bVal, sVal, iVal, rawActive;
        if (docJson.get(bVal, "fields/active/booleanValue") && bVal.success) {
          String bStr = bVal.stringValue;
          bStr.trim();
          bStr.toLowerCase();
          isActive = !(bStr == "false" || bStr == "0") && bVal.boolValue;
        } else if (docJson.get(sVal, "fields/active/stringValue") && sVal.success) {
          String s = sVal.stringValue;
          s.trim();
          s.toLowerCase();
          isActive = (s == "true" || s == "1");
        } else if (docJson.get(iVal, "fields/active/integerValue") && iVal.success) {
          isActive = (iVal.intValue != 0);
        } else if (docJson.get(rawActive, "fields/active") && rawActive.success) {
          String raw = rawActive.stringValue;
          raw.trim();
          raw.toLowerCase();
          if (raw == "false" || raw == "0" || raw.indexOf("false") >= 0) {
            isActive = false;
          }
        }

        SwitchConfigEntry e;
        e.docId = docId;
        e.id = (swId > 0) ? swId : (uint8_t)(cloudList.size() + 1);
        e.pin = pin;
        e.hasInternalPullup = hasPullup;
        e.shelf = shelf;
        e.rack = rack;
        e.slot = slot;
        e.bookUID = bookUid;
        e.active = isActive;
        cloudList.push_back(e);
      }
    }
  } while (pageToken.length() > 0);

  if (fetchFailed) {
    return false;
  }

  // If Firestore 'switches_connection' has 0 documents, seed defaults from shelf_mapping.h
  if (cloudList.empty()) {
    seedDefaultSwitchesToCloud();
    cloudList = getDefaultSwitchEntries();
    if (romList.empty()) {
      seedDefaultSwitchesToROM();
      applySwitchesFromList(cloudList);
      refreshBookSwitchMappings();
      if (!isBoot) outDiffDetected = true;
    }
    return true;
  }

  std::sort(cloudList.begin(), cloudList.end(), [](const SwitchConfigEntry& a, const SwitchConfigEntry& b) {
    if (a.id != b.id) return a.id < b.id;
    return a.docId < b.docId;
  });

  // 3. Compare romList with cloudList
  bool diff = false;
  if (romList.size() != cloudList.size()) {
    diff = true;
    Serial.print(F("[SWITCH-SYNC] Difference: Switch count changed (ROM: "));
    Serial.print(romList.size());
    Serial.print(F(", Cloud: "));
    Serial.print(cloudList.size());
    Serial.println(F(")"));
  } else {
    for (size_t c = 0; c < cloudList.size(); c++) {
      bool found = false;
      for (size_t r = 0; r < romList.size(); r++) {
        if (cloudList[c].docId == romList[r].docId) {
          found = true;
          if (cloudList[c].id != romList[r].id ||
              cloudList[c].pin != romList[r].pin ||
              cloudList[c].hasInternalPullup != romList[r].hasInternalPullup ||
              cloudList[c].shelf != romList[r].shelf ||
              cloudList[c].rack != romList[r].rack ||
              cloudList[c].slot != romList[r].slot ||
              cloudList[c].bookUID != romList[r].bookUID ||
              cloudList[c].active != romList[r].active) {
            diff = true;
            Serial.print(F("[SWITCH-SYNC] Difference detected for '"));
            Serial.print(cloudList[c].docId);
            Serial.println(F("'"));
          }
          break;
        }
      }
      if (!found) {
        diff = true;
        Serial.print(F("[SWITCH-SYNC] Difference: Switch ID in cloud not found in ROM: "));
        Serial.println(cloudList[c].docId);
        break;
      }
      if (diff) break;
    }
  }

  if (diff) {
    Serial.println(F("[SWITCH-SYNC] Updating ROM switch cache with fresh Firestore 'switches_connection'..."));
    xSemaphoreTake(nvsMutex, portMAX_DELAY);
    switchPrefs.clear();
    String newIds = "";
    for (size_t i = 0; i < cloudList.size(); i++) {
      const SwitchConfigEntry& e = cloudList[i];
      String val = String(e.id) + "|" + String(e.pin) + "|" + (e.hasInternalPullup ? "1" : "0") + "|" +
                   String(e.shelf) + "|" + String(e.rack) + "|" + String(e.slot) + "|" +
                   (e.active ? "1" : "0") + "|" + e.bookUID;
      switchPrefs.putString(e.docId.c_str(), val);
      if (newIds.length() > 0) newIds += ",";
      newIds += e.docId;
      Serial.print(F("[SWITCH-SYNC] Cached: "));
      Serial.print(e.docId);
      Serial.print(F(" [GPIO "));
      Serial.print(e.pin);
      Serial.print(e.hasInternalPullup ? F(" PULLUP") : F(" INPUT+10k"));
      Serial.print(F(" | S"));
      Serial.print(e.shelf);
      Serial.print(F(" R"));
      Serial.print(e.rack);
      Serial.print(F(" Slot "));
      Serial.print(e.slot);
      Serial.print(F(" | Active: "));
      Serial.print(e.active ? F("true") : F("false"));
      Serial.println(F("]"));
    }
    switchPrefs.putString("__uids__", newIds);
    xSemaphoreGive(nvsMutex);

    applySwitchesFromList(cloudList);
    refreshBookSwitchMappings();
    Serial.print(F("[SWITCH-SYNC] ROM switch update complete. Total switches cached: "));
    Serial.println(cloudList.size());

    if (!isBoot) {
      outDiffDetected = true;
      Serial.println(F("[SWITCH-SYNC] Switch connections hot-reloaded in NVS (no reboot required)."));
    }
  } else {
    Serial.println(F("[SWITCH-SYNC] Switch check: ROM cache and Firestore match perfectly. No changes."));
  }

  return true;
}

// Boot-Time Switch Connections Synchronization entry point
bool syncSwitchesFromCloud() {
  bool unused = false;
  return compareAndSyncSwitches(true /* isBoot */, unused);
}

// Instant Local ROM Book Verification: Zero network latency, instant LCD & buzzer feedback
bool verifyBookFromROM(const char* uid, BookRecord& outRecord, BookAuthStatus& outStatus) {
  if (uid == nullptr || uid[0] == '\0') {
    outStatus = BOOK_AUTH_NOT_FOUND;
    return false;
  }

  String uidStr = String(uid);
  uidStr.trim();
  uidStr.toUpperCase();
  const char* cleanUID = uidStr.c_str();

  if (getBookFromROM(cleanUID, outRecord)) {
    if (outRecord.active) {
      outStatus = BOOK_AUTH_ACTIVE;
      Serial.print(F("[BOOK-ROM] Instant Match: Found active book \""));
      Serial.print(outRecord.title);
      Serial.print(F("\" [UID: "));
      Serial.print(cleanUID);
      Serial.print(F(" -> Shelf "));
      Serial.print(outRecord.shelf);
      Serial.print(F(", Rack "));
      Serial.print(outRecord.rack);
      Serial.println(F("]"));
      return true;
    } else {
      outStatus = BOOK_AUTH_SUSPENDED;
      Serial.print(F("[BOOK-ROM] Instant Match: Book is SUSPENDED: \""));
      Serial.print(outRecord.title);
      Serial.print(F("\" [UID: "));
      Serial.print(cleanUID);
      Serial.println(F("]"));
      return false;
    }
  }

  outStatus = BOOK_AUTH_NOT_FOUND;
  Serial.print(F("[BOOK-ROM] UID ["));
  Serial.print(cleanUID);
  Serial.println(F("] not recognized in local ROM book cache."));
  return false;
}

// Book Verification: Read book metadata directly from ROM cache
bool verifyBookWithCache(const char* uid, BookRecord& outRecord) {
  return getBookFromROM(uid, outRecord);
}

// Instant Local ROM Student Verification: Zero network latency, instant LCD & buzzer feedback
bool verifyStudentFromROM(const char* uid, char* outName, size_t maxLen, StudentAuthStatus& outStatus) {
  if (uid == nullptr || uid[0] == '\0') {
    outStatus = STUDENT_AUTH_NOT_FOUND;
    return false;
  }

  String uidStr = String(uid);
  uidStr.trim();
  uidStr.toUpperCase();
  const char* cleanUID = uidStr.c_str();

  StudentRecord romRecord;
  if (getStudentFromROM(cleanUID, romRecord)) {
    if (outName && maxLen > 0) {
      strncpy(outName, romRecord.name, maxLen - 1);
      outName[maxLen - 1] = '\0';
    }
    if (romRecord.active) {
      outStatus = STUDENT_AUTH_ACTIVE;
      Serial.print(F("[AUTH-ROM] Instant Match: Found active student \""));
      Serial.print(romRecord.name);
      Serial.print(F("\" [UID: "));
      Serial.print(cleanUID);
      Serial.println(F("]"));
      return true;
    } else {
      outStatus = STUDENT_AUTH_SUSPENDED;
      Serial.print(F("[AUTH-ROM] Instant Match: Card is SUSPENDED: \""));
      Serial.print(romRecord.name);
      Serial.print(F("\" [UID: "));
      Serial.print(cleanUID);
      Serial.println(F("]"));
      return false;
    }
  }

  outStatus = STUDENT_AUTH_NOT_FOUND;
  Serial.print(F("[AUTH-ROM] UID ["));
  Serial.print(cleanUID);
  Serial.println(F("] not recognized in local ROM cache."));
  return false;
}

// Student Verification: Read student name directly from ROM cache
bool verifyStudentWithCache(const char* uid, char* outName, size_t maxLen) {
  StudentRecord rec;
  if (getStudentFromROM(uid, rec)) {
    if (outName && maxLen > 0) {
      strncpy(outName, rec.name, maxLen - 1);
      outName[maxLen - 1] = '\0';
    }
    return true;
  }
  return false;
}

// Searches ROM book cache for UID. Returns 0 if found, -1 if not found
int findBookIndex(const char* uid) {
  Serial.print(F("[LOOKUP]   Searching ROM book cache for UID ["));
  Serial.print(uid);
  Serial.println(F("]..."));

  BookRecord rec;
  if (getBookFromROM(uid, rec)) {
    Serial.print(F("[LOOKUP]   Match found in ROM cache! Book: \""));
    Serial.print(rec.title);
    Serial.print(F("\" -> Shelf "));
    Serial.print(rec.shelf);
    Serial.print(F(", Rack "));
    Serial.println(rec.rack);
    return 0;
  }

  Serial.println(F("[LOOKUP]   No match found in book database!"));
  return -1;
}

// =========================================================================================
// SECTION 9: STEP HANDLERS & FINITE STATE MACHINE LOGIC
// =========================================================================================

// Handles Student Check-In (State 1: WAITING_FOR_STUDENT)
void handleStudentScan(const char* uid) {
  // Check if ROM is empty or system is in REST mode (e.g. after 'clr' command)
  std::vector<String> romUIDs = getAllROMUIDs();
  std::vector<String> romBookUIDs = getAllROMBookUIDs();
  if ((romUIDs.empty() && romBookUIDs.empty()) || systemRestMode) {
    Serial.print(F("[AUTH]     System in REST mode / ROM is EMPTY! Card ["));
    Serial.print(uid);
    Serial.println(F("] scanned. Please sync from Firestore ('upt' or 'clrupt')."));

    // 2 warning beeps on buzzer + Red LED
    for (int i = 0; i < 2; i++) {
      digitalWrite(RED_LED_PIN, HIGH);
      digitalWrite(BUZZER_PIN, HIGH);
      delay(150);
      digitalWrite(RED_LED_PIN, LOW);
      digitalWrite(BUZZER_PIN, LOW);
      if (i < 1) delay(100);
    }

    showMessage("   ROM Empty    ", "System Rest Mode");
    delay(1500);
    showMessage("System Rest Mode", "Please Wait...  ");
    delay(1500);
    resetSystem();
    return;
  }

  char verifiedName[128] = "";
  StudentAuthStatus authStatus = STUDENT_AUTH_NOT_FOUND;

  verifyStudentFromROM(uid, verifiedName, sizeof(verifiedName), authStatus);

  if (authStatus == STUDENT_AUTH_ACTIVE) {
    // 1. Authorized Active Student authenticated
    Serial.print(F("[SUCCESS]  Student authenticated: "));
    Serial.print(verifiedName);
    Serial.print(F(" ("));
    Serial.print(uid);
    Serial.println(F(")"));

    // Immediate local feedback: short green LED flash + simultaneous buzzer beep
    indicateSuccess(1, 100);

    // Store authenticated student credentials & login time in session memory
    strncpy(activeStudentName, verifiedName, sizeof(activeStudentName) - 1);
    activeStudentName[sizeof(activeStudentName) - 1] = '\0';
    strncpy(activeStudentUID, uid, sizeof(activeStudentUID) - 1);
    activeStudentUID[sizeof(activeStudentUID) - 1] = '\0';
    getCurrentTimestamp(activeLoginTime, sizeof(activeLoginTime));

    Serial.print(F("[SESSION]  Student login recorded: "));
    Serial.print(activeStudentName);
    Serial.print(F(" ("));
    Serial.print(activeStudentUID);
    Serial.print(F(") at "));
    Serial.println(activeLoginTime);

    // Audit student scan success immediately to Firestore 'library_logs/records/successful'
    char stuScanNote[192];
    snprintf(stuScanNote, sizeof(stuScanNote),
             "Student scan successful for \"%.64s\" (UID: %.24s); awaiting book tag scan",
             activeStudentName, activeStudentUID);
    queueFirestoreLog("STUDENT_SCAN_SUCCESS",
                      activeStudentName,
                      activeStudentUID,
                      activeLoginTime,
                      "",
                      "",
                      0,
                      0,
                      stuScanNote,
                      FIRESTORE_COL_SUCCESSFUL,
                      "Student Scan Successful",
                      "SUCCESS",
                      "WAITING",
                      "WAITING_BOOK_SCAN",
                      "None");

    // Transition state
    logStateTransition(WAITING_FOR_STUDENT, WAITING_FOR_BOOK);
    currentState = WAITING_FOR_BOOK;

    // Display student greeting: smoothly scrolls full name across screen without premature cutoff
    char studentLine[144];
    snprintf(studentLine, sizeof(studentLine), "Hi %s", activeStudentName);
    showMessageWithScroll(studentLine, "Tap Book Tag...");

    // Start 18-second non-blocking session timer after greeting display
    sessionStartTime = millis();
    lastSessionSecondLogged = 0;
    Serial.print(F("[INFO]     Session timer started ("));
    Serial.print(SESSION_TIMEOUT_MS / 1000);
    Serial.println(F("s window for book scan)"));

    Serial.println(F("[INFO]     Ready for book tag. Waiting for book scan..."));
    return;
  }

  if (authStatus == STUDENT_AUTH_SUSPENDED) {
    // 2. Student Card Suspended (active: false in ROM) -> anonymous collection audit
    Serial.print(F("[AUTH]     Student Card SUSPENDED (active=false): \""));
    Serial.print(verifiedName);
    Serial.print(F("\" [UID: "));
    Serial.print(uid);
    Serial.println(F("]"));

    char suspReason[192];
    snprintf(suspReason, sizeof(suspReason), "Suspended student card scanned at Step 1 (UID: %s)", uid);
    queueFirestoreLog("CARD_SUSPENDED", verifiedName, uid, "", "", "", 0, 0, suspReason,
                      FIRESTORE_COL_ANONYMOUS, "Suspended Student Card", "SUSPENDED", "N/A", "FAILED", "None");

    showError(" Card Suspended ", " Contact Admin  ", "Suspended student card scanned at Step 1");
    resetSystem(false);
    return;
  }

  // 3. Book tag scanned instead of Student ID Card -> anonymous collection audit + clear LCD prompt
  BookRecord scannedBook;
  BookAuthStatus bStatus = BOOK_AUTH_NOT_FOUND;
  if (verifyBookFromROM(uid, scannedBook, bStatus) || bStatus == BOOK_AUTH_SUSPENDED) {
    Serial.print(F("[WARN]     Book tag (\""));
    Serial.print(scannedBook.title);
    Serial.println(F("\") scanned at Step 1 instead of Student ID!"));

    char wrongReason[192];
    snprintf(wrongReason, sizeof(wrongReason), "Book tag \"%s\" tapped at Step 1 before Student ID (Book UID: %s)", scannedBook.title, uid);
    queueFirestoreLog("WRONG_TAG_ORDER", "ANONYMOUS", "", "", scannedBook.title, uid,
                      scannedBook.shelf, scannedBook.rack, wrongReason,
                      FIRESTORE_COL_ANONYMOUS, "Book Tag Scanned Before Student ID", "WRONG_ORDER", "SCANNED_EARLY", "FAILED", "None");

    // Red LED + error buzz + re-asserted 2-line prompt so LCD clearly shows instruction
    showError("Tap Student Tag ", "First! (NotBook)", "Book tag scanned before student ID authentication");

    // Snap directly back to standby prompt
    resetSystem(false);
    return;
  }

  // 4. Unrecognized tag scanned -> Emergency alarm & SECURITY_ALERT ('anonymous' collection)
  Serial.print(F("[ERROR]    Unrecognized tag UID: "));
  Serial.println(uid);
  char reason[192];
  snprintf(reason, sizeof(reason), "Unrecognized card scanned at Step 1 (UID: %s)", uid);

  // Silent Background Cloud Sync: Dispatch SECURITY_ALERT document to Firestore 'anonymous'
  queueFirestoreLog("SECURITY_ALERT", "UNKNOWN", uid, "", "", "", 0, 0, reason,
                    FIRESTORE_COL_ANONYMOUS, "Unrecognized Card at Student Step", "UNRECOGNIZED", "N/A", "FAILED", "None");

  // Emergency Alarm: 10 rapid pulses of Red LED + Buzzer across 2 seconds
  showEmergencyAlarm("Unrecognized ID ", " Access Denied! ", reason);
  resetSystem(false);
}

// Resolves physical limit switch index(es) monitoring a returned book by exact UID/slot or (shelf, rack)
void resolveReturnSwitches(const char* bookUid, uint8_t shelf, uint8_t rack,
                           int* outIndices, size_t maxOut, size_t& outCount, bool& outExactBookMatch) {
  outCount = 0;
  outExactBookMatch = false;

  int exactIdx = findLimitSwitchForBook(bookUid);
  if (exactIdx >= 0 && maxOut > 0) {
    outIndices[0] = exactIdx;
    outCount = 1;
    outExactBookMatch = true;
    return;
  }

  size_t swCount = activeLimitSwitchCount;
  if (swCount > MAX_LIMIT_SWITCHES) swCount = MAX_LIMIT_SWITCHES;
  for (size_t i = 0; i < swCount && outCount < maxOut; i++) {
    if (limitSwitches[i].active && limitSwitches[i].shelf == shelf && limitSwitches[i].rack == rack) {
      outIndices[outCount++] = (int)i;
    }
  }
}

// Handles Book Scanning, Shelf Guidance & Switch-Verified Physical Return (State 2: WAITING_FOR_BOOK)
void handleBookScan(const char* uid) {
  BookRecord foundBook;
  BookAuthStatus bStatus = BOOK_AUTH_NOT_FOUND;
  verifyBookFromROM(uid, foundBook, bStatus);

  if (bStatus == BOOK_AUTH_ACTIVE) {
    // 1. Registered Active Book Tag identified in NVS
    Serial.print(F("[SUCCESS]  Book identified in NVS: \""));
    Serial.print(foundBook.title);
    Serial.print(F("\" located on Shelf "));
    Serial.print(foundBook.shelf);
    Serial.print(F(", Rack "));
    Serial.println(foundBook.rack);

    // Immediate confirmation chirp + green LED flash
    indicateSuccess(1, 150);

    // Stop book-scan inactivity timer
    sessionStartTime = 0;
    lastSessionSecondLogged = 0;

    // Resolve target ShelfZone and highlight it in bright Green on the WS2812B LED strip
    int targetZoneIndex = findShelfZoneIndex(foundBook.shelf, foundBook.rack);
    highlightShelfZone(targetZoneIndex, stripColor(0, 255, 0), true);
    digitalWrite(GREEN_LED_PIN, HIGH);
    Serial.print(F("[LED-STRIP] Highlighting Zone "));
    Serial.print(targetZoneIndex + 1);
    Serial.print(F(" (LEDs "));
    Serial.print(shelfZones[targetZoneIndex].startLed);
    Serial.print(F("-"));
    Serial.print(shelfZones[targetZoneIndex].endLed);
    Serial.println(F(") in GREEN"));

    // Resolve switch(es) for this book / (shelf, rack) from NVS + switches_connection
    size_t swCount = activeLimitSwitchCount;
    if (swCount > MAX_LIMIT_SWITCHES) swCount = MAX_LIMIT_SWITCHES;
    int targetSwIndices[MAX_LIMIT_SWITCHES];
    size_t targetSwCount = 0;
    bool exactBookMatch = false;
    resolveReturnSwitches(uid, foundBook.shelf, foundBook.rack,
                          targetSwIndices, MAX_LIMIT_SWITCHES, targetSwCount, exactBookMatch);
    bool hasTargetSwitches = (targetSwCount > 0);

    // Snapshot pre-scan states of all switches (before student places book, target switch is OFF/EMPTY)
    bool initialAllPresent[MAX_LIMIT_SWITCHES] = {false};
    bool wrongSwitchWarned[MAX_LIMIT_SWITCHES] = {false};
    bool sawEmptyForTarget[MAX_LIMIT_SWITCHES] = {false};
    bool isTargetSwitch[MAX_LIMIT_SWITCHES]    = {false};

    for (size_t i = 0; i < swCount; i++) {
      if (!limitSwitches[i].active) continue;
      bool rawActive = (digitalRead(limitSwitches[i].pin) == LIMIT_SW_ACTIVE_STATE);
      initialAllPresent[i] = rawActive;
      portENTER_CRITICAL(&limitSwMux);
      limitSwitches[i].rawState = rawActive;
      limitSwitches[i].present = rawActive;
      limitSwitches[i].lastChangeMs = millis();
      portEXIT_CRITICAL(&limitSwMux);
    }

    if (!hasTargetSwitches) {
      Serial.print(F("[RETURN]   WARN: Book \""));
      Serial.print(foundBook.title);
      Serial.print(F("\" is on Shelf "));
      Serial.print(foundBook.shelf);
      Serial.print(F(", Rack "));
      Serial.print(foundBook.rack);
      Serial.println(F(" — no physical limit switch is wired on this shelf/rack in shelf_mapping.h."));
      Serial.println(F("[RETURN]   Running 18s guidance display only (no switch trigger on this rack)."));
    } else {
      for (size_t k = 0; k < targetSwCount; k++) {
        int swIdx = targetSwIndices[k];
        isTargetSwitch[swIdx] = true;
        sawEmptyForTarget[k] = !initialAllPresent[swIdx];
        Serial.print(F("[RETURN]   Waiting 18s on "));
        Serial.print(exactBookMatch ? F("mapped ") : F("rack "));
        Serial.print(F("SW#"));
        Serial.print(limitSwitches[swIdx].id);
        Serial.print(F(" (GPIO"));
        Serial.print(limitSwitches[swIdx].pin);
        Serial.print(F(" | S"));
        Serial.print(limitSwitches[swIdx].shelf);
        Serial.print(F(" R"));
        Serial.print(limitSwitches[swIdx].rack);
        Serial.print(F(" Slot"));
        Serial.print(limitSwitches[swIdx].slot);
        Serial.print(F(") | Pre-scan: "));
        Serial.println(initialAllPresent[swIdx]
                           ? F("PRESENT (already active; waiting release & fresh placement)")
                           : F("EMPTY (ready for book placement)"));
      }
    }

    // Wait up to BOOK_PLACEMENT_TIMEOUT_MS (18s) while guiding on LCD + non-blocking title scroll + clear placement prompt
    unsigned long waitStart = millis();
    unsigned long lastTitleScrollStepMs = waitStart;
    size_t titleLen = strlen(foundBook.title);
    int totalScrollSteps = (titleLen > 16) ? ((int)titleLen - 16) : 0;
    int scrollSpeedMs = (titleLen > 45) ? 140 : ((titleLen > 25) ? 170 : 210);
    int scrollStep = 0;
    bool titlePhaseDone = false;
    unsigned long titlePauseEndMs = waitStart + ((totalScrollSteps > 0) ? 600UL : 1600UL);
    bool titleFinalHoldStarted = false;
    unsigned long lastCountdownSecShown = 999UL;

    char shelfLine[24];
    snprintf(shelfLine, sizeof(shelfLine), "Shelf:%u  Rack:%u", (unsigned int)foundBook.shelf, (unsigned int)foundBook.rack);

    wakeLcdBacklight();
    strncpy(lastLcdLine1, foundBook.title, sizeof(lastLcdLine1) - 1);
    lastLcdLine1[sizeof(lastLcdLine1) - 1] = '\0';
    strncpy(lastLcdLine2, shelfLine, sizeof(lastLcdLine2) - 1);
    lastLcdLine2[sizeof(lastLcdLine2) - 1] = '\0';
    lcdWriteScreen16x2(foundBook.title, shelfLine);

    bool bookPlaced = false;
    int placedSwitchIdx = -1;

    while ((millis() - waitStart) < BOOK_PLACEMENT_TIMEOUT_MS) {
      unsigned long nowMs = millis();
      lastUserActivityTime = nowMs;

      // Poll debounced limit switches & background LAN/Wi-Fi/CLI tasks every ~20ms
      updateLimitSwitches();
      handleDashboardServer();
      handleWiFiProvisioning();
      checkSerialCommands();

      // Check immediately if any target switch became active (book placed!)
      if (hasTargetSwitches) {
        for (size_t k = 0; k < targetSwCount; k++) {
          int swIdx = targetSwIndices[k];
          bool isNowPresent = false;
          portENTER_CRITICAL(&limitSwMux);
          isNowPresent = limitSwitches[swIdx].present;
          portEXIT_CRITICAL(&limitSwMux);

          if (!isNowPresent) {
            sawEmptyForTarget[k] = true;
          }
          if (isNowPresent && sawEmptyForTarget[k]) {
            bookPlaced = true;
            placedSwitchIdx = swIdx;
            break;
          }
        }
        if (bookPlaced) {
          break;
        }
      }

      // Warn in Serial/Dashboard if patron places the book on a switch belonging to another shelf/rack
      for (size_t i = 0; i < swCount; i++) {
        if (!limitSwitches[i].active || isTargetSwitch[i] || wrongSwitchWarned[i]) continue;
        bool nowOther = false;
        portENTER_CRITICAL(&limitSwMux);
        nowOther = limitSwitches[i].present;
        portEXIT_CRITICAL(&limitSwMux);
        if (!initialAllPresent[i] && nowOther) {
          wrongSwitchWarned[i] = true;
          Serial.print(F("[WARN]     Book placed on WRONG switch SW#"));
          Serial.print(limitSwitches[i].id);
          Serial.print(F(" (S"));
          Serial.print(limitSwitches[i].shelf);
          Serial.print(F(" R"));
          Serial.print(limitSwitches[i].rack);
          Serial.print(F(") instead of S"));
          Serial.print(foundBook.shelf);
          Serial.print(F(" R"));
          Serial.println(foundBook.rack);
          char wMsg[96];
          snprintf(wMsg, sizeof(wMsg), "Wrong slot pressed: SW#%u (S%uR%u), expected S%uR%u",
                   (unsigned int)limitSwitches[i].id, (unsigned int)limitSwitches[i].shelf,
                   (unsigned int)limitSwitches[i].rack, (unsigned int)foundBook.shelf, (unsigned int)foundBook.rack);
          addDashboardLog("SENSOR", "WRONG-SLOT", wMsg);
        }
      }

      // Non-blocking LCD title scroll -> then alternate "Plz Put Book In / Given Place XXs" & "Shelf:X Rack:Y / Put Book (XXs)"
      if (!titlePhaseDone) {
        if (totalScrollSteps == 0) {
          if (nowMs >= titlePauseEndMs) {
            titlePhaseDone = true;
          }
        } else {
          if (scrollStep == 0) {
            if (nowMs >= titlePauseEndMs) {
              scrollStep = 1;
              lastTitleScrollStepMs = nowMs;
              char frame[17];
              strncpy(frame, foundBook.title + scrollStep, 16);
              frame[16] = '\0';
              lcdWriteRowPadded(0, frame);
            }
          } else if (scrollStep < totalScrollSteps) {
            if (nowMs - lastTitleScrollStepMs >= (unsigned long)scrollSpeedMs) {
              lastTitleScrollStepMs = nowMs;
              scrollStep++;
              char frame[17];
              strncpy(frame, foundBook.title + scrollStep, 16);
              frame[16] = '\0';
              lcdWriteRowPadded(0, frame);
              if (scrollStep == totalScrollSteps) {
                titleFinalHoldStarted = true;
                titlePauseEndMs = nowMs + 500;
              }
            }
          } else if (titleFinalHoldStarted && nowMs >= titlePauseEndMs) {
            titlePhaseDone = true;
          }
        }
      } else {
        unsigned long elapsedMs = nowMs - waitStart;
        unsigned long remSec = (elapsedMs < BOOK_PLACEMENT_TIMEOUT_MS)
                                   ? ((BOOK_PLACEMENT_TIMEOUT_MS - elapsedMs + 999UL) / 1000UL)
                                   : 0UL;
        if (remSec != lastCountdownSecShown) {
          lastCountdownSecShown = remSec;
          char row1Buf[24];
          char row2Buf[24];
          if (((remSec / 2UL) % 2UL) == 0UL) {
            snprintf(row1Buf, sizeof(row1Buf), "Plz Put Book In ");
            snprintf(row2Buf, sizeof(row2Buf), "Given Place %2lus ", remSec);
          } else {
            snprintf(row1Buf, sizeof(row1Buf), "%-16.16s", shelfLine);
            snprintf(row2Buf, sizeof(row2Buf), hasTargetSwitches ? "Put Book (%2lus)  " : "Guidance (%2lus)  ", remSec);
          }
          strncpy(lastLcdLine1, row1Buf, sizeof(lastLcdLine1) - 1);
          lastLcdLine1[sizeof(lastLcdLine1) - 1] = '\0';
          strncpy(lastLcdLine2, row2Buf, sizeof(lastLcdLine2) - 1);
          lastLcdLine2[sizeof(lastLcdLine2) - 1] = '\0';
          lcdWriteScreen16x2(row1Buf, row2Buf);

          Serial.print(F("[TIMER]    Waiting for book return on Shelf "));
          Serial.print(foundBook.shelf);
          Serial.print(F(", Rack "));
          Serial.print(foundBook.rack);
          Serial.print(F(": "));
          Serial.print(remSec);
          Serial.println(F("s remaining"));
        }
      }

      delay(20);
    }

    if (!hasTargetSwitches) {
      // No wired switch on this shelf/rack -> complete guidance cleanly to 'successful' after 18s
      char note[192];
      snprintf(note, sizeof(note), "Student & book scan successful; guided \"%.64s\" to Shelf %u, Rack %u (no switch configured)",
               foundBook.title, (unsigned int)foundBook.shelf, (unsigned int)foundBook.rack);
      queueFirestoreLog("BOOK_PROCESSED",
                        activeStudentName,
                        activeStudentUID,
                        activeLoginTime,
                        foundBook.title,
                        uid,
                        foundBook.shelf,
                        foundBook.rack,
                        note,
                        FIRESTORE_COL_SUCCESSFUL,
                        "Book Scan & Guidance Successful",
                        "SUCCESS",
                        "SUCCESS",
                        "GUIDANCE_ONLY_NO_SWITCH",
                        "No switch configured for rack");
      clearLedStrip();
      digitalWrite(GREEN_LED_PIN, LOW);
      triggerPostRoundSync = true;
      Serial.println(F("[AUTH-SYNC] Completed guidance round (unwired rack). Scheduled background sync."));
      resetSystem(true);
      return;
    }

    if (bookPlaced && placedSwitchIdx >= 0) {
      // SUCCESSFUL RETURN: Limit switch went active -> Book kept cleanly!
      Serial.print(F("[RETURN]   BOOK RETURNED SUCCESSFULLY! Verified on SW#"));
      Serial.print(limitSwitches[placedSwitchIdx].id);
      Serial.print(F(" (GPIO"));
      Serial.print(limitSwitches[placedSwitchIdx].pin);
      Serial.print(F(" | S"));
      Serial.print(limitSwitches[placedSwitchIdx].shelf);
      Serial.print(F(" R"));
      Serial.print(limitSwitches[placedSwitchIdx].rack);
      Serial.print(F(" Slot"));
      Serial.print(limitSwitches[placedSwitchIdx].slot);
      Serial.println(F(")"));

      char okNote[192];
      snprintf(okNote, sizeof(okNote), "Student scan + Book scan + Return successful: \"%.56s\" placed at Shelf %u, Rack %u (SW#%u Slot %u PRESENT)",
               foundBook.title, (unsigned int)foundBook.shelf, (unsigned int)foundBook.rack,
               (unsigned int)limitSwitches[placedSwitchIdx].id,
               (unsigned int)limitSwitches[placedSwitchIdx].slot);
      char okSwInfo[64];
      snprintf(okSwInfo, sizeof(okSwInfo), "SW#%u (GPIO%u S%uR%u#%u) -> PRESENT",
               (unsigned int)limitSwitches[placedSwitchIdx].id,
               (unsigned int)limitSwitches[placedSwitchIdx].pin,
               (unsigned int)limitSwitches[placedSwitchIdx].shelf,
               (unsigned int)limitSwitches[placedSwitchIdx].rack,
               (unsigned int)limitSwitches[placedSwitchIdx].slot);

      // Dispatch immediately to Firestore 'library_logs/records/successful'
      queueFirestoreLog("BOOK_RETURNED",
                        activeStudentName,
                        activeStudentUID,
                        activeLoginTime,
                        foundBook.title,
                        uid,
                        foundBook.shelf,
                        foundBook.rack,
                        okNote,
                        FIRESTORE_COL_SUCCESSFUL,
                        "Book Scan & Return Successful",
                        "SUCCESS",
                        "SUCCESS",
                        "RETURNED_SWITCH_ACTIVE",
                        okSwInfo);

      highlightShelfZone(targetZoneIndex, stripColor(0, 255, 0), true);
      showMessage("Book Returned!  ", "  Successful!   ");
      delay(25);
      indicateSuccess(2, 120);
      delay(15);
      lcdWriteScreen16x2("Book Returned!  ", "  Successful!   ");
      lcd.backlight();
      digitalWrite(GREEN_LED_PIN, HIGH);

      unsigned long holdEnd = millis() + 2500;
      while (millis() < holdEnd) {
        handleDashboardServer();
        handleWiFiProvisioning();
        delay(25);
      }

      clearLedStrip();
      digitalWrite(GREEN_LED_PIN, LOW);
      triggerPostRoundSync = true;
      Serial.println(F("[AUTH-SYNC] Completed verified book return round. Scheduled background cloud sync."));
      resetSystem(true);
      return;
    } else {
      // UNSUCCESSFUL RETURN: Wait timer expired and book was NOT kept on the switch!
      Serial.print(F("[WARN]     RETURN FAILED! Student \""));
      Serial.print(activeStudentName);
      Serial.print(F("\" scanned \""));
      Serial.print(foundBook.title);
      Serial.print(F("\" but did NOT place it on Shelf "));
      Serial.print(foundBook.shelf);
      Serial.print(F(", Rack "));
      Serial.print(foundBook.rack);
      Serial.print(F(" within "));
      Serial.print(BOOK_PLACEMENT_TIMEOUT_MS / 1000);
      Serial.println(F("s!"));

      char failNote[192];
      snprintf(failNote, sizeof(failNote),
               "Student scan + Book scan succeeded, but \"%.48s\" NOT kept on Shelf %u, Rack %u within %us (SW#%u stayed EMPTY)",
               foundBook.title, (unsigned int)foundBook.shelf, (unsigned int)foundBook.rack,
               (unsigned int)(BOOK_PLACEMENT_TIMEOUT_MS / 1000),
               (unsigned int)limitSwitches[targetSwIndices[0]].id);
      char failSwInfo[64];
      snprintf(failSwInfo, sizeof(failSwInfo), "SW#%u (GPIO%u S%uR%u#%u) -> EMPTY (18s Timeout)",
               (unsigned int)limitSwitches[targetSwIndices[0]].id,
               (unsigned int)limitSwitches[targetSwIndices[0]].pin,
               (unsigned int)limitSwitches[targetSwIndices[0]].shelf,
               (unsigned int)limitSwitches[targetSwIndices[0]].rack,
               (unsigned int)limitSwitches[targetSwIndices[0]].slot);

      // Dispatch immediately to Firestore 'library_logs/records/unsuccessful'
      queueFirestoreLog("BOOK_NOT_RETURNED",
                        activeStudentName,
                        activeStudentUID,
                        activeLoginTime,
                        foundBook.title,
                        uid,
                        foundBook.shelf,
                        foundBook.rack,
                        failNote,
                        FIRESTORE_COL_UNSUCCESSFUL,
                        "Book Scanned But Not Returned",
                        "SUCCESS",
                        "SUCCESS",
                        "NOT_RETURNED_TIMEOUT",
                        failSwInfo);
      addDashboardLog("ERROR", "NOT_RETURNED", failNote);

      digitalWrite(GREEN_LED_PIN, LOW);
      highlightShelfZone(targetZoneIndex, stripColor(255, 0, 0), true);

      showMessage("Warning: Book   ", "Not Returned!   ");
      delay(25);
      for (int i = 0; i < 3; i++) {
        digitalWrite(RED_LED_PIN, HIGH);
        digitalWrite(BUZZER_PIN, HIGH);
        delay(200);
        digitalWrite(RED_LED_PIN, LOW);
        digitalWrite(BUZZER_PIN, LOW);
        if (i < 2) delay(150);
      }
      delay(15);
      lcdWriteScreen16x2("Warning: Book   ", "Not Returned!   ");
      lcd.backlight();

      unsigned long warnEnd = millis() + 3000;
      while (millis() < warnEnd) {
        updateLimitSwitches();
        handleDashboardServer();
        handleWiFiProvisioning();
        delay(25);
      }

      clearLedStrip();
      triggerPostRoundSync = true;
      resetSystem(false);
      return;
    }
  }

  if (bStatus == BOOK_AUTH_SUSPENDED) {
    // Book tag is marked inactive/suspended in Firestore -> anonymous collection audit
    Serial.print(F("[AUTH]     Book tag SUSPENDED (active=false): \""));
    Serial.print(foundBook.title);
    Serial.print(F("\" [UID: "));
    Serial.print(uid);
    Serial.println(F("]"));

    char suspBookReason[192];
    snprintf(suspBookReason, sizeof(suspBookReason), "Student \"%.48s\" scanned unavailable/suspended book \"%.48s\" (UID: %.24s)", activeStudentName, foundBook.title, uid);
    queueFirestoreLog("BOOK_SUSPENDED", activeStudentName, activeStudentUID, activeLoginTime,
                      foundBook.title, uid, foundBook.shelf, foundBook.rack, suspBookReason,
                      FIRESTORE_COL_ANONYMOUS, "Unavailable / Suspended Book Tag", "SUCCESS", "SUSPENDED", "FAILED", "None");

    showError("Book Unavailable", " Contact Admin  ", "Suspended book tag scanned at Step 2");

    // Renew session timer (+18s) and restore 2-line book prompt
    sessionStartTime = millis();
    lastSessionSecondLogged = 0;
    Serial.println(F("[INFO]     Session timer renewed (+18s). Ready for book tag retry..."));
    char retryLine1[32];
    snprintf(retryLine1, sizeof(retryLine1), "Hi %.13s", activeStudentName);
    showMessage(retryLine1, "Tap Book Tag... ");
    return;
  }

  // 2. Student card scanned again instead of book tag -> anonymous collection audit + clear LCD prompt
  char checkName[128] = "";
  if (verifyStudentWithCache(uid, checkName, sizeof(checkName))) {
    Serial.print(F("[WARN]     Student ID (\""));
    Serial.print(checkName);
    Serial.println(F("\") scanned again instead of a book! Prompting for book tag..."));

    char wrongBookReason[192];
    snprintf(wrongBookReason, sizeof(wrongBookReason), "Student ID \"%s\" (%s) tapped during Step 2 instead of book tag", checkName, uid);
    queueFirestoreLog("WRONG_TAG_ORDER", checkName, uid, activeLoginTime, "", "", 0, 0,
                      wrongBookReason, FIRESTORE_COL_ANONYMOUS,
                      "Student ID Tapped Instead of Book Tag", "SUCCESS", "WRONG_ORDER", "FAILED", "None");

    showError("Please Tap Book ", "Tag (Not Stu ID)", "Student ID card tapped during book scan step");

    // Renew session timer (+18s) and restore 2-line book prompt
    sessionStartTime = millis();
    lastSessionSecondLogged = 0;
    Serial.println(F("[INFO]     Session timer renewed (+18s). Ready for book tag retry..."));
    char retryLine1[32];
    snprintf(retryLine1, sizeof(retryLine1), "Hi %.13s", activeStudentName);
    showMessage(retryLine1, "Tap Book Tag... ");
    return;
  }

  // 3. Unrecognized tag scanned during book scan -> Emergency alarm & SECURITY_ALERT ('anonymous' collection)
  Serial.print(F("[ERROR]    Unrecognized tag UID: "));
  Serial.print(uid);
  Serial.println(F(" during book lookup step!"));
  char reason[192];
  snprintf(reason, sizeof(reason), "Student \"%s\" scanned unrecognized tag UID %s at Step 2", activeStudentName, uid);

  // Silent Background Cloud Sync: Dispatch SECURITY_ALERT document to Firestore 'anonymous'
  queueFirestoreLog("SECURITY_ALERT", activeStudentName, activeStudentUID, activeLoginTime,
                    "UNKNOWN", uid, 0, 0, reason, FIRESTORE_COL_ANONYMOUS,
                    "Unrecognized Tag at Book Step", "SUCCESS", "UNRECOGNIZED", "FAILED", "None");

  // Emergency Alarm: 10 rapid pulses of Red LED + Buzzer across 2 seconds
  showEmergencyAlarm("Unrecognized ID ", "Unknown Book Tag", reason);

  // Renew session timer (+18s) and restore 2-line book prompt
  sessionStartTime = millis();
  lastSessionSecondLogged = 0;
  Serial.println(F("[INFO]     Session timer renewed (+18s). Ready for book tag retry..."));
  char retryLine1[32];
  snprintf(retryLine1, sizeof(retryLine1), "Hi %.13s", activeStudentName);
  showMessage(retryLine1, "Tap Book Tag... ");
}

// =========================================================================================
// SECTION 10: HARDWARE DIAGNOSTICS AT BOOT
// =========================================================================================

void runHardwareDiagnostics() {
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F("         SHELFSENSE ESP32 SYSTEM STARTUP           "));
  Serial.println(F("==================================================="));
  Serial.print(F("[BOOT]     CPU Frequency: "));
  Serial.print(getCpuFrequencyMhz());
  Serial.println(F(" MHz"));
  Serial.print(F("[BOOT]     Free Heap RAM: "));
  Serial.print(ESP.getFreeHeap());
  Serial.println(F(" bytes"));

  // 1. Initialize I2C Bus & Scan for LCD Display
  Serial.println(F("[BOOT]     Initializing I2C bus and scanning for LCD..."));
  Wire.begin(21, 22); // Explicit SDA=21, SCL=22
  Wire.setTimeOut(50);
  Wire.setClock(100000);
  delay(50);

  uint8_t targetAddr = LCD_I2C_ADDR;
  Wire.beginTransmission(targetAddr);
  byte i2cError = Wire.endTransmission();

  // If configured address does not reply, dynamically scan bus
  if (i2cError != 0) {
    Serial.print(F("[BOOT]     LCD not found at 0x"));
    Serial.print(targetAddr, HEX);
    Serial.println(F(", scanning I2C bus..."));
    for (uint8_t addr = 1; addr < 127; addr++) {
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0) {
        Serial.print(F("[BOOT]     Found I2C device at address 0x"));
        Serial.println(addr, HEX);
        targetAddr = addr;
        i2cError = 0;
        break;
      }
    }
  }

  if (i2cError == 0) {
    cachedLcdI2cOk = true;
    cachedLcdI2cAddr = targetAddr;
    Serial.print(F("[BOOT]     I2C LCD detected at address 0x"));
    Serial.println(targetAddr, HEX);
    lcd = LiquidCrystal_I2C(targetAddr, LCD_COLUMNS, LCD_ROWS);
    lcd.init();
    Wire.setTimeOut(50);
    Wire.setClock(100000);
    lcd.backlight();
    lcdBacklightOn = true;
    lastUserActivityTime = millis();
    lcd.clear();

    // Welcome splash screens (ABPS Nandyal Branding)
    showMessage("  ABPS Nandyal  ", "    Welcome!    ");
    delay(2000);
    showMessage("   ShelfSense   ", " Smart Library  ");
    delay(2000);
  } else {
    logError(F("I2C LCD NOT responding! Check 5V power and SDA(21)/SCL(22) wiring."));
  }

  // 2. Initialize SPI Bus & RC522 RFID Reader
  Serial.println(F("[BOOT]     Initializing SPI and RC522 Reader..."));
  SPI.begin();
  mfrc522.PCD_Init();

  byte readerVersion = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.print(F("[BOOT]     RC522 Firmware Version Register: 0x"));
  Serial.println(readerVersion, HEX);

  if (readerVersion == 0x92) {
    logSuccess(F("RC522 Reader verified (Version 2.0 detected)"));
  } else if (readerVersion == 0x91) {
    logSuccess(F("RC522 Reader verified (Version 1.0 detected)"));
  } else if (readerVersion == 0x88) {
    logSuccess(F("RC522 Reader verified (FM17522 clone detected - OK)"));
  } else if (readerVersion == 0x00 || readerVersion == 0xFF) {
    logError(F("RC522 RFID READER COMMUNICATION FAILED!"));
    Serial.println(F("           [Troubleshooting RC522]:"));
    Serial.println(F("           - CRITICAL: VCC must be connected to 3.3V ONLY (5V can burn RC522)"));
    Serial.println(F("           - Ensure common GND with ESP32"));
    Serial.println(F("           - Verify SPI Pins: SCK=18, MISO=19, MOSI=23, SS=5, RST=4"));
  } else {
    Serial.print(F("[WARN]     Unrecognized RC522 version 0x"));
    Serial.print(readerVersion, HEX);
    Serial.println(F(" (Reader may still operate)"));
  }

  // 3. Test Output Indicators (Active Buzzer, Red LED, Green LED)
  Serial.println(F("[BOOT]     Testing Buzzer (GPIO 27), Red LED (GPIO 26), Green LED (GPIO 25)..."));
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);

  // Quick sequential peripheral test
  digitalWrite(GREEN_LED_PIN, HIGH);
  delay(120);
  digitalWrite(GREEN_LED_PIN, LOW);
  delay(80);

  digitalWrite(RED_LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(120);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  logSuccess(F("Buzzer and Dual-LED hardware diagnostic test passed"));

  // 3b. Initialize WS2812B 60-LED Strip & Run Quick Startup Sweep
  Serial.print(F("[BOOT]     Initializing WS2812B LED Strip (GPIO "));
  Serial.print(LED_STRIP_PIN);
  Serial.print(F(", "));
  Serial.print(NUM_LEDS);
  Serial.print(F(" LEDs, Brightness "));
  Serial.print(LED_STRIP_BRIGHTNESS);
  Serial.println(F("/255)..."));

  strip.begin();
  strip.setBrightness(LED_STRIP_BRIGHTNESS);
  clearLedStrip();

  // Quick non-glaring startup sweep across all 60 LEDs
  uint32_t sweepColor = stripColor(0, 200, 120);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    strip.clear();
    strip.setPixelColor(i, sweepColor);
    strip.show();
    delay(12);
  }
  clearLedStrip();
  logSuccess(F("WS2812B 60-LED strip startup sweep complete (strip cleared)"));

  // 3c. Initialize Book-Presence Limit Switches (12 slots = 24 series lever switches,
  //     8x INPUT_PULLUP + 4x INPUT with external 10kΩ pull-ups) & Map ROM Books
  initLimitSwitches();

  // 4. Print Database Configuration Summary
  Serial.println(F("[BOOT]     Database Configuration:"));
  Serial.println(F("           - Student Roster: Offline-First Cloud Cache (Firestore: student_names / NVS: \"students\")"));
  Serial.println(F("           - Book Catalog:   Offline-First Cloud Cache (Firestore: book_names / NVS: \"books\")"));
  std::vector<String> initBookUids = getAllROMBookUIDs();
  Serial.print(F("           - Cached Books in ROM: "));
  Serial.println(initBookUids.size());
  for (size_t i = 0; i < initBookUids.size(); i++) {
    BookRecord bRec;
    if (getBookFromROM(initBookUids[i].c_str(), bRec)) {
      Serial.print(F("             ["));
      Serial.print(i + 1);
      Serial.print(F("] \""));
      Serial.print(bRec.title);
      Serial.print(F("\" (UID: "));
      Serial.print(initBookUids[i]);
      Serial.print(F(" -> Shelf "));
      Serial.print(bRec.shelf);
      Serial.print(F(", Rack "));
      Serial.print(bRec.rack);
      Serial.print(F(" | "));
      Serial.print(bRec.active ? F("ACTIVE") : F("SUSPENDED"));
      Serial.println(F(")"));
    }
  }
  if (initBookUids.empty()) {
    Serial.println(F("             (ROM book cache empty; will populate upon Firestore sync or use default catalog)"));
  }

  Serial.println(F("==================================================="));
  Serial.println(F("[BOOT]     Hardware Diagnostics Complete."));
  Serial.println(F("==================================================="));
  Serial.println();
}

// =========================================================================================
// SECTION 11: MAIN SETUP & LOOP
// =========================================================================================

void setup() {
  // Start Serial Monitor at 115200 baud
  Serial.begin(SERIAL_BAUD);
  delay(500); // Allow USB serial link to stabilize

  Serial.print(F("[BOOT]     Reset Reason Code: "));
  Serial.println((int)esp_reset_reason());

  // Initialize Task Watchdog with an extended 30-second window and disable panic reset during cryptographic operations
  esp_task_wdt_init(30, false);

  // Initialize FreeRTOS Mutexes for thread-safe NVS & pending command log buffer across Core 0 and Core 1
  nvsMutex = xSemaphoreCreateMutex();
  if (nvsMutex == NULL) {
    Serial.println(F("[NVS]      FATAL: Failed to create NVS mutex!"));
  }
  pendingCmdMutex = xSemaphoreCreateMutex();
  if (pendingCmdMutex == NULL) {
    Serial.println(F("[FIREBASE] WARN: Failed to create pendingCmdMutex!"));
  }

  // Initialize NVS Preferences for offline-first student roster, book catalog, switches & offline log buffering
  studentPrefs.begin("students", false);
  bookPrefs.begin("books", false);
  switchPrefs.begin("switches", false);
  offlineLogsPrefs.begin("off_logs", false);
  wifiPrefs.begin("wifi_cred", false);
  Serial.println(F("[NVS]      Preferences namespaces \"students\", \"books\", \"switches\", \"off_logs\" & \"wifi_cred\" initialized"));

  // Check and display what is currently stored in persistent ROM at boot
  printROMCacheSummary();

  // Create FreeRTOS Queue for non-blocking Firestore document synchronization (up to 10 events)
  firestoreQueue = xQueueCreate(10, sizeof(FirestoreLogEvent));
  if (firestoreQueue == NULL) {
    Serial.println(F("[FIREBASE] ERROR: Failed to create FreeRTOS Firestore queue!"));
  }

  // Create FreeRTOS Queue for non-blocking command execution audit logging ('commands-log')
  commandLogQueue = xQueueCreate(10, sizeof(CommandLogItem*));
  if (commandLogQueue == NULL) {
    Serial.println(F("[FIREBASE] ERROR: Failed to create FreeRTOS Command Log queue!"));
  }

  // Perform full hardware diagnostics & welcome display sequence BEFORE Wi-Fi/Captive Portal
  // so LCD is initialized first and SoftAP does not broadcast while boot delays block wm.process().
  // Also initializes all 12 limit switch pins via initLimitSwitches():
  //   - pinMode(pin, INPUT_PULLUP) for GPIOs 13, 12, 14, 15, 16, 17, 32, 33
  //   - pinMode(pin, INPUT) for input-only GPIOs 34, 35, 36, 39 (require external 10kΩ pull-ups to 3.3V)
  runHardwareDiagnostics();

  // Register Wi-Fi Event Handler for diagnostic monitoring
  WiFi.onEvent(onWiFiEvent);

  // Connect to provisioned Wi-Fi from NVS, or fallback to default WIFI_SSID, or launch Captive Portal
  initWiFiConnection();

  // Start NTP synchronization safely at boot
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER_1, NTP_SERVER_2);
  Serial.println(F("[TIME]     NTP synchronization started (pool.ntp.org, IST GMT+5:30)"));

  // Elevate Arduino loopTask on Core 1 to HIGH PRIORITY (Priority 3)
  // Ensures RFID SPI scanning, buzzer, dual LEDs, and I2C LCD always have top scheduling priority
  vTaskPrioritySet(NULL, 3);

  // Launch background Firestore sync task on Core 0 with LOW PRIORITY (Priority 1)
  // and 12KB stack for TLS / Firestore operations
  xTaskCreatePinnedToCore(
    firestoreSyncTask,
    "FirestoreSyncTask",
    12288,
    NULL,
    1,
    &firestoreTaskHandle,
    0
  );

  // Reset system to ready state (Line 1: "Please Tap Your ", Line 2: "Student ID Card ")
  resetSystem();

  Serial.println(F("[SERIAL]   Interactive Commands Ready (Type 'com' for full descriptions):"));
  Serial.println(F("           Help & Diagnostics:"));
  Serial.println(F("           - 'com'          : List all commands and describe their functions"));
  Serial.println(F("           - 'testall'      : Test all hardware devices & online connections"));
  Serial.println(F("           - 'testled'      : Test Green & Red indicator LEDs [LCD ON]"));
  Serial.println(F("           - 'testgreen'    : Test Green LED only (or 'testled green') [LCD ON]"));
  Serial.println(F("           - 'testred'      : Test Red LED only (or 'testled red') [LCD ON]"));
  Serial.println(F("           - 'teststrip'    : Test 60-LED WS2812B strip & zones [LCD ON]"));
  Serial.println(F("           - 'testbuzzer'   : Test Active Buzzer [LCD ON]"));
  Serial.println(F("           - 'testlcd'      : Test I2C LCD hardware & backlight [NO LCD]"));
  Serial.println(F("           - 'testserial'   : Test USB Serial UART link [NO LCD]"));
  Serial.println(F("           - 'testrfid'     : Test RC522 RFID SPI reader [NO LCD]"));
  Serial.println(F("           - 'testswitches' : Test 12 book limit switch slots & mappings [NO LCD]"));
  Serial.println(F("           - 'testinternet' : Test Wi-Fi, DNS, HTTPS, NTP & Firebase [NO LCD]"));
  Serial.println(F("           System, Task Manager & Pending Tasks:"));
  Serial.println(F("           - 'all'          : ESP32 Task Manager (RAM, ROM, Core 0 & Core 1 tasks)"));
  Serial.println(F("           - 'pending'      : Show all pending background tasks, sync flags & queues [NO LCD]"));
  Serial.println(F("           - 'pendinglogs'  : Inspect pending offline ROM logs & RAM retry queues [NO LCD]"));
  Serial.println(F("           - 'flushpending' : Immediately drain pending offline logs & cloud syncs [NO LCD]"));
  Serial.println(F("           - 'logsync'      : Manually sync & upload pending logs to Firebase [NO LCD]"));
  Serial.println(F("           Combined (All 3):"));
  Serial.println(F("           - 'rom'     : Inspect all persistent ROM (students, books, switches, logs & RAM)"));
  Serial.println(F("           - 'upt'     : Force immediate on-demand Firestore sync of all 3"));
  Serial.println(F("           - 'clr'     : Clear all ROM data and enter REST mode"));
  Serial.println(F("           - 'clrupt'  : Clear all ROM and fresh sync all 3 from Firestore"));
  Serial.println(F("           Students Only:"));
  Serial.println(F("           - 'roms'    : Inspect student roster ROM cache only"));
  Serial.println(F("           - 'upts'    : Force immediate Firestore sync of 'student_names'"));
  Serial.println(F("           - 'clrs'    : Clear student roster from persistent ROM"));
  Serial.println(F("           - 'clrupts' : Clear student ROM and fresh sync from Firestore"));
  Serial.println(F("           Books Only:"));
  Serial.println(F("           - 'romb'    : Inspect book catalog ROM cache only"));
  Serial.println(F("           - 'uptb'    : Force immediate Firestore sync of 'book_names'"));
  Serial.println(F("           - 'clrb'    : Clear book catalog from persistent ROM"));
  Serial.println(F("           - 'clruptb' : Clear book ROM and fresh sync from Firestore"));
  Serial.println(F("           Switches Only ('switches_connection', auto-syncs every 2nd cycle):"));
  Serial.println(F("           - 'romsw'   : Inspect switch connections ROM cache only"));
  Serial.println(F("           - 'uptsw'   : Force immediate Firestore sync of 'switches_connection'"));
  Serial.println(F("           - 'clrsw'   : Clear switch connections from persistent ROM"));
  Serial.println(F("           - 'clruptsw': Clear switch ROM and fresh sync from Firestore"));
  Serial.println(F("           Wi-Fi & Provisioning:"));
  Serial.println(F("           - 'wifi'    : Inspect Wi-Fi metrics, signal RSSI, IP & Captive Portal"));
  Serial.println(F("           - 'portal'  : Start Captive Portal ('ShelfSense-Setup') manually"));
  Serial.println(F("           - 'clrwifi' : Clear saved Wi-Fi from ROM and launch Captive Portal"));
  Serial.println(F("           Audit Log: All command executions are automatically logged to Firestore 'commands-log'."));
}

// Non-blocking serial command listener for runtime diagnostics (type 'com' for full command list)
void checkSerialCommands() {
  static String serialBuffer = "";
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      serialBuffer.trim();
      if (serialBuffer.length() > 0) {
        String cmd = serialBuffer;
        cmd.toLowerCase();
        String normCmd = cmd;
        normCmd.replace(" ", "");

        // 1. Snapshot State BEFORE Command Execution
        String stateBefore = captureDetailedStateSummary();
        uint32_t heapBefore = ESP.getFreeHeap();
        String actionSummary = "";
        String serialOutput = "";
        String execStatus = "COMPLETED";

        // 0. Help / Command Reference ('com') & System Task Manager / Pending Tasks
        if (normCmd == "com") {
          printAllCommandsHelp();
          actionSummary = "Listed all supported ShelfSense Serial CLI commands with descriptions (Serial & Firestore only; no LCD display).";
          serialOutput = "[COM-LIST] Displayed full command reference including pending/pendinglogs/flushpending.";
        } else if (normCmd == "all") {
          dumpTaskManagerAll();
          actionSummary = "Executed ESP32 Task Manager: dumped dual-core status, FreeRTOS live tasks, RAM heap/stack metrics, and ROM NVS namespaces.";
          serialOutput = "[TASK-MANAGER] ESP32 Task Manager report displayed: Core 0 cloud/storage engine & Core 1 real-time UI engine workloads, live FreeRTOS task table, RAM heap breakdown, and ROM NVS namespaces ('students', 'books', 'off_logs').";
        } else if (normCmd == "pending" || normCmd == "pendingtasks" || normCmd == "tasks") {
          dumpPendingTasks(serialOutput);
          actionSummary = "Displayed all pending background tasks, sync flags, countdown timers, upload queues, offline ROM logs & FreeRTOS task states without touching LCD.";
        } else if (normCmd == "pendinglogs" || normCmd == "offlogs" || normCmd == "queues") {
          dumpPendingLogsDetail(serialOutput);
          actionSummary = "Inspected all pending offline NVS logs ('off_logs') and RAM command/Firestore upload queues without touching LCD.";
        } else if (normCmd == "flushpending" || normCmd == "flush" || normCmd == "runpending") {
          triggerFlushPendingTasks(serialOutput);
          actionSummary = "Immediately triggered Core 0 flush for pending offline logs, command retry buffer, and queued cloud syncs without touching LCD.";
          execStatus = "TRIGGERED";
        } else if (normCmd == "logsync" || normCmd == "synclogs" || normCmd == "uploadlogs") {
          triggerManualLogSync(serialOutput);
          actionSummary = "Manually triggered immediate upload of all pending offline and RAM logs to Firebase without touching LCD.";
          execStatus = "TRIGGERED";

        // 1. ROM Inspection Commands
        } else if (cmd == "rom") {
          dumpAllROMData();
          actionSummary = "Inspected all persistent ROM data (students, books, switches, offline logs, and heap RAM).";
          serialOutput = "[ROM-INSPECT] Complete persistent ROM dump executed: displayed student roster ('students'), book catalog ('books'), switch connections ('switches'), offline logs ('off_logs'), and free heap RAM.";
        } else if (cmd == "roms") {
          dumpROMStudents();
          actionSummary = "Inspected student roster cache in persistent ROM ('students' namespace).";
          serialOutput = "[ROM-STUDENTS] Student roster cache dump executed: displayed all registered student UIDs, names, and active/suspended statuses.";
        } else if (cmd == "romb") {
          dumpROMBooks();
          actionSummary = "Inspected book catalog cache in persistent ROM ('books' namespace).";
          serialOutput = "[ROM-BOOKS] Book catalog cache dump executed: displayed all registered book UIDs, titles, shelf, rack, and active/suspended statuses.";
        } else if (normCmd == "romsw" || normCmd == "romswitch" || normCmd == "romswitches") {
          dumpROMSwitches();
          actionSummary = "Inspected switch connections cache in persistent ROM ('switches' namespace).";
          serialOutput = "[ROM-SWITCHES] Switch connections ROM dump executed: displayed all cached SW* IDs, GPIOs, pull-up modes, shelf/rack/slot, pinned bookUID, and active/disabled statuses.";

        // 2. On-Demand Firestore Synchronization Commands
        } else if (cmd == "upt") {
          systemRestMode = false;
          Serial.println(F("[SERIAL]   Manual sync 'upt' (students, books & switches) received! Dispatching..."));
          if (WiFi.status() != WL_CONNECTED) {
            Serial.println(F("[WARN]     Wi-Fi currently disconnected. Sync will execute upon reconnect."));
          }
          triggerSyncStudents = true;
          triggerSyncBooks = true;
          triggerSyncSwitches = true;
          actionSummary = "Triggered immediate on-demand manual synchronization of students, books & switches_connection from Firestore.";
          serialOutput = "[SERIAL] Manual sync 'upt' (students, books & switches) received! Dispatching background cloud sync on Core 0.";
          execStatus = "TRIGGERED";
        } else if (cmd == "upts") {
          systemRestMode = false;
          Serial.println(F("[SERIAL]   Manual sync 'upts' (students only) received! Dispatching..."));
          if (WiFi.status() != WL_CONNECTED) {
            Serial.println(F("[WARN]     Wi-Fi currently disconnected. Sync will execute upon reconnect."));
          }
          triggerSyncStudents = true;
          actionSummary = "Triggered immediate on-demand manual synchronization of student roster ('student_names') from Firestore.";
          serialOutput = "[SERIAL] Manual sync 'upts' (students only) received! Dispatching background cloud sync on Core 0.";
          execStatus = "TRIGGERED";
        } else if (cmd == "uptb") {
          systemRestMode = false;
          Serial.println(F("[SERIAL]   Manual sync 'uptb' (books only) received! Dispatching..."));
          if (WiFi.status() != WL_CONNECTED) {
            Serial.println(F("[WARN]     Wi-Fi currently disconnected. Sync will execute upon reconnect."));
          }
          triggerSyncBooks = true;
          actionSummary = "Triggered immediate on-demand manual synchronization of book catalog ('book_names') from Firestore.";
          serialOutput = "[SERIAL] Manual sync 'uptb' (books only) received! Dispatching background cloud sync on Core 0.";
          execStatus = "TRIGGERED";
        } else if (normCmd == "uptsw" || normCmd == "uptswitch" || normCmd == "uptswitches") {
          systemRestMode = false;
          Serial.println(F("[SERIAL]   Manual sync 'uptsw' (switches_connection only) received! Dispatching..."));
          if (WiFi.status() != WL_CONNECTED) {
            Serial.println(F("[WARN]     Wi-Fi currently disconnected. Sync will execute upon reconnect."));
          }
          triggerSyncSwitches = true;
          actionSummary = "Triggered immediate on-demand manual synchronization of 'switches_connection' from Firestore.";
          serialOutput = "[SERIAL] Manual sync 'uptsw' (switches_connection only) received! Dispatching background cloud sync on Core 0.";
          execStatus = "TRIGGERED";

        // 3. ROM Clear Commands
        } else if (cmd == "clr") {
          clearAllROMData();
          actionSummary = "Erased all persistent ROM data (students, books, switches, offline logs), cleared active session in RAM, and entered system REST mode.";
          serialOutput = "[ROM-CLEAR] Full Persistent ROM Completely Cleared (Background)! Student roster ('students'), Book catalog ('books'), Switch connections ('switches'), and Offline logs ('off_logs') erased; System entered REST MODE.";
        } else if (cmd == "clrs") {
          clearStudentROMData();
          actionSummary = "Erased student roster cache from persistent ROM ('students' namespace); retained books, switches and offline logs.";
          serialOutput = "[ROM-CLEAR] Student Roster Cache Cleared (Background)! Student roster cache ('students') erased, Book catalog, switches and offline logs retained, Session credentials reset.";
        } else if (cmd == "clrb") {
          clearBookROMData();
          actionSummary = "Erased book catalog cache from persistent ROM ('books' namespace); retained student roster, switches and offline logs.";
          serialOutput = "[ROM-CLEAR] Book Catalog Cache Cleared (Background)! Book catalog cache ('books') erased, Student roster, switches and offline logs retained.";
        } else if (normCmd == "clrsw" || normCmd == "clrswitch" || normCmd == "clrswitches") {
          clearSwitchROMData();
          actionSummary = "Erased switch connections cache from persistent ROM ('switches' namespace); retained student roster, books and offline logs.";
          serialOutput = "[ROM-CLEAR] Switch Connections Cache Cleared (Background)! Switch connections cache ('switches') erased, Student roster, books and offline logs retained.";

        // 4. Clean ROM Reset & Fresh Sync Commands
        } else if (cmd == "clrupt") {
          executeCleanResetAndSync();
          actionSummary = "Erased full persistent ROM (students, books, switches, offline logs) and dispatched background clean download of all 3 collections from Firestore.";
          serialOutput = "[CLRUPT] Executing background ROM erase and fresh Firestore sync (students, books & switches). Dispatching download on Core 0.";
          execStatus = "TRIGGERED";
        } else if (cmd == "clrupts") {
          executeCleanResetAndSyncStudents();
          actionSummary = "Erased student roster from persistent ROM and dispatched background clean download of 'student_names' from Firestore.";
          serialOutput = "[CLRUPTS] Executing background student erase and fresh Firestore sync. Dispatching download on Core 0.";
          execStatus = "TRIGGERED";
        } else if (cmd == "clruptb") {
          executeCleanResetAndSyncBooks();
          actionSummary = "Erased book catalog from persistent ROM and dispatched background clean download of 'book_names' from Firestore.";
          serialOutput = "[CLRUPTB] Executing background book erase and fresh Firestore sync. Dispatching download on Core 0.";
          execStatus = "TRIGGERED";
        } else if (normCmd == "clruptsw" || normCmd == "clruptswitch" || normCmd == "clruptswitches") {
          executeCleanResetAndSyncSwitches();
          actionSummary = "Erased switch connections from persistent ROM and dispatched background clean download of 'switches_connection' from Firestore.";
          serialOutput = "[CLRUPTSW] Executing background switch erase and fresh Firestore sync. Dispatching download on Core 0.";
          execStatus = "TRIGGERED";

        // 5. Wi-Fi & Captive Portal Provisioning Commands
        } else if (cmd == "wifi") {
          Serial.println(F("---------------------------------------------------"));
          Serial.println(F("[WIFI-INFO] Current Wi-Fi Diagnostics:"));
          Serial.print(F("            Status          : "));
          Serial.println(WiFi.status() == WL_CONNECTED ? F("CONNECTED") : F("DISCONNECTED"));
          if (WiFi.status() == WL_CONNECTED) {
            Serial.print(F("            Active SSID     : \""));
            Serial.print(WiFi.SSID());
            Serial.println(F("\""));
            Serial.print(F("            IP Address      : "));
            Serial.println(WiFi.localIP());
            Serial.print(F("            Signal (RSSI)   : "));
            Serial.print(WiFi.RSSI());
            Serial.println(F(" dBm"));
            Serial.print(F("            LAN Dashboard   : http://"));
            Serial.print(WiFi.localIP());
            Serial.print(F(":"));
            Serial.println(DASHBOARD_PORT);
          }
          xSemaphoreTake(nvsMutex, portMAX_DELAY);
          String pSSID = wifiPrefs.getString("ssid", "");
          xSemaphoreGive(nvsMutex);
          Serial.print(F("            Provisioned SSID: "));
          Serial.println(pSSID.length() > 0 ? ("\"" + pSSID + "\"") : "(none stored in NVS)");
          Serial.print(F("            Fallback SSID   : \""));
          Serial.print(WIFI_SSID);
          Serial.println(F("\""));
          Serial.print(F("            Captive Portal  : "));
          Serial.println(captivePortalRunning ? F("ACTIVE (\"ShelfSense-Setup\" @ 192.168.4.1)") : F("INACTIVE"));
          Serial.println(F("---------------------------------------------------"));
          actionSummary = "Inspected live Wi-Fi connection metrics, NVS stored credentials, and Captive Portal state.";
          serialOutput = "[WIFI-INFO] Wi-Fi Status: " + String(WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED") + ", SSID: '" + WiFi.SSID() + "', Provisioned: '" + pSSID + "', Portal: " + (captivePortalRunning ? "ACTIVE" : "INACTIVE");
        } else if (cmd == "portal") {
          Serial.println(F("[SERIAL]   Manual trigger: Starting Captive Portal 'ShelfSense-Setup'..."));
          WiFi.disconnect(false, true);
          manualPortalRequested = true;
          startProvisioningPortal();
          actionSummary = "Manually triggered Wi-Fi Provisioning Captive Portal ('ShelfSense-Setup').";
          serialOutput = "[PORTAL] Captive Portal started manually on 'ShelfSense-Setup' @ http://192.168.4.1.";
        } else if (cmd == "clrwifi") {
          Serial.println(F("[SERIAL]   Manual trigger: Clearing provisioned Wi-Fi credentials from ROM..."));
          xSemaphoreTake(nvsMutex, portMAX_DELAY);
          wifiPrefs.remove("ssid");
          wifiPrefs.remove("pass");
          xSemaphoreGive(nvsMutex);
          wm.resetSettings();
          Serial.println(F("[SERIAL]   Provisioned Wi-Fi erased from ROM. Launching Captive Portal 'ShelfSense-Setup'..."));
          WiFi.disconnect(true, true);
          manualPortalRequested = true;
          startProvisioningPortal();
          actionSummary = "Erased provisioned Wi-Fi credentials from NVS ROM and triggered Captive Portal 'ShelfSense-Setup'.";
          serialOutput = "[PORTAL] Erased provisioned Wi-Fi from ROM; started Captive Portal 'ShelfSense-Setup'.";

        // 6. Hardware, Component & Online Connectivity Test Commands
        } else if (normCmd == "testall") {
          bool ok = runAllComponentsTest(serialOutput);
          actionSummary = "Executed full system diagnostics across all hardware components (Green/Red LEDs, Buzzer, Strip on LCD) and internal/online subsystems (LCD I2C, RFID, Serial, NVS ROM, Internet/Firebase without LCD).";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testled") {
          bool ok = runIndicatorLedsTest(true);
          actionSummary = "Tested both indicator LEDs (Green GPIO25 & Red GPIO26) with live status displayed on LCD.";
          serialOutput = "[TEST-LED] Tested Green LED (GPIO 25) and Red LED (GPIO 26) sequentially with LCD feedback: " + String(ok ? "PASS" : "FAIL") + ".";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testgreen" || normCmd == "testledgreen" || normCmd == "testgreenled") {
          bool ok = runGreenLedTest(true);
          actionSummary = "Tested Green indicator LED (GPIO25) with live status displayed on LCD.";
          serialOutput = "[TEST-LED] Tested Green LED (GPIO 25) with LCD feedback: " + String(ok ? "PASS" : "FAIL") + ".";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testred" || normCmd == "testledred" || normCmd == "testredled") {
          bool ok = runRedLedTest(true);
          actionSummary = "Tested Red indicator LED (GPIO26) with live status displayed on LCD.";
          serialOutput = "[TEST-LED] Tested Red LED (GPIO 26) with LCD feedback: " + String(ok ? "PASS" : "FAIL") + ".";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "teststrip") {
          bool ok = runStripTest(true);
          actionSummary = "Executed calibrated 60-LED WS2812B strip color & 4-zone shelf test with live status displayed on LCD.";
          serialOutput = "[TEST-STRIP] Tested 60-LED WS2812B strip (Red 75%, Green, Blue, White + 4 shelf zones) with LCD feedback: " + String(ok ? "PASS" : "FAIL") + ".";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testbuzzer") {
          bool ok = runBuzzerTest(true);
          actionSummary = "Tested Active Buzzer (GPIO27) audio pulses with live status displayed on LCD.";
          serialOutput = "[TEST-BUZZER] Tested Active Buzzer (GPIO 27, 3 pulses) with LCD feedback: " + String(ok ? "PASS" : "FAIL") + ".";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testlcd") {
          bool ok = runLcdHardwareTest(serialOutput);
          actionSummary = "Tested 16x2 I2C LCD hardware ACK (SDA=21, SCL=22) and backlight state without modifying LCD screen.";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testserial") {
          bool ok = runSerialTest(serialOutput);
          actionSummary = "Tested USB Serial Monitor UART link (115200 baud) without displaying on LCD.";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testrfid") {
          bool ok = runRfidTest(serialOutput);
          actionSummary = "Tested RC522 RFID SPI reader and antenna registers without displaying on LCD.";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testswitches" || normCmd == "testswitch" || normCmd == "switches") {
          bool ok = runLimitSwitchesTest(serialOutput);
          actionSummary = "Tested all 12 book limit switch slots (8x INPUT_PULLUP + 4x INPUT w/ ext 10k pull-up) and displayed live book-to-switch mappings without displaying on LCD.";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "testinternet" || normCmd == "testfirebase") {
          bool ok = runInternetAndFirebaseTest(serialOutput);
          actionSummary = "Tested Wi-Fi link, DNS resolution, HTTPS TCP:443 reachability, NTP clock sync, and Firebase Auth/Firestore readiness without displaying on LCD.";
          execStatus = ok ? "COMPLETED" : "FAILED";
        } else if (normCmd == "test") {
          Serial.println(F("[SERIAL] Specify a component to test, or use 'testall':"));
          Serial.println(F("         'testall', 'testled', 'testgreen', 'testred', 'teststrip', 'testbuzzer', 'testlcd', 'testserial', 'testrfid', 'testswitches', 'testinternet'"));
          actionSummary = "Incomplete 'test' command received; printed available test subcommands.";
          serialOutput = "[SERIAL] Incomplete 'test' command. Available tests: testall, testled, testgreen, testred, teststrip, testbuzzer, testlcd, testserial, testrfid, testswitches, testinternet.";
          execStatus = "HELP_SHOWN";

        } else {
          Serial.print(F("[SERIAL] Unknown command: '"));
          Serial.print(serialBuffer);
          Serial.println(F("'. Type 'com' for full descriptions. Supported commands:"));
          Serial.println(F("         Help/Tests: 'com', 'testall', 'testled', 'testgreen', 'testred', 'teststrip', 'testbuzzer', 'testlcd', 'testserial', 'testrfid', 'testswitches', 'testinternet'"));
          Serial.println(F("         System:     'all', 'pending', 'pendinglogs', 'flushpending', 'logsync'"));
          Serial.println(F("         Combined:   'rom', 'upt', 'clr', 'clrupt'"));
          Serial.println(F("         Students:   'roms', 'upts', 'clrs', 'clrupts'"));
          Serial.println(F("         Books:      'romb', 'uptb', 'clrb', 'clruptb'"));
          Serial.println(F("         Switches:   'romsw', 'uptsw', 'clrsw', 'clruptsw'"));
          Serial.println(F("         Wi-Fi:      'wifi', 'portal', 'clrwifi'"));
          actionSummary = "Unrecognized command received in Serial CLI.";
          serialOutput = "[SERIAL] Unknown command: '" + serialBuffer + "'. Type 'com' for full list. Supported: com, testall, testled, testgreen, testred, teststrip, testbuzzer, testlcd, testserial, testrfid, testswitches, testinternet, all, pending, pendinglogs, flushpending, logsync, rom, roms, romb, romsw, upt, upts, uptb, uptsw, clr, clrs, clrb, clrsw, clrupt, clrupts, clruptb, clruptsw, wifi, portal, clrwifi.";
          execStatus = "UNKNOWN_COMMAND";
        }

        // 2. Snapshot State AFTER Command Execution
        String stateAfter = captureDetailedStateSummary();
        uint32_t heapAfter = ESP.getFreeHeap();

        // 3. Dispatch Complete Command Execution Log to Firestore ("commands-log" collection)
        queueCommandLog(cmd, stateBefore, serialOutput, stateAfter, actionSummary, execStatus, heapBefore, heapAfter);

        serialBuffer = "";
      }
    } else {
      if (serialBuffer.length() < 64) {
        serialBuffer += c;
      }
    }
  }
}

void loop() {
  // Runtime Wi-Fi supervisor & non-blocking Captive Portal handler
  handleWiFiProvisioning();

  // Local LAN Web Dashboard handler (available whenever Wi-Fi is connected, even offline)
  handleDashboardServer();

  // Check for interactive Serial Monitor commands (e.g. typing "all", "rom", "upt", "clr", "clrupt")
  checkSerialCommands();

  // Poll 12 debounced book-presence limit switch slots (24 series switches, active-LOW, non-blocking)
  updateLimitSwitches();

  // Periodic 30-second system clock & calendar broadcast to Serial Monitor
  static unsigned long last30sTimePrint = 0;
  if (millis() - last30sTimePrint >= 30000) {
    last30sTimePrint = millis();
    printPeriodicFullTime();
  }

  // Handle clean sync completion notice from Core 0 (silent background - zero LCD interruption)
  if (cleanSyncFinished) {
    cleanSyncFinished = false;
  } else if (cleanSyncFailed) {
    cleanSyncFailed = false;
  }

  // Cloud update notification on LCD and Serial (hot-reload notice without ESP restart)
  if (cloudDataUpdated && currentState == WAITING_FOR_STUDENT) {
    cloudDataUpdated = false;
    Serial.println(F("[SYSTEM]   Roster or Book catalog update detected in Firestore! Data updated in NVS (no reboot required)."));
    showMessage(" Data Updated!  ", " Sync Complete! ");
    delay(2000);
    if (WiFi.status() != WL_CONNECTED && (captivePortalRunning || wifiConnectionFailedReported)) {
      showWiFiConnectionErrorLCD();
    } else {
      showMessage("Please Tap Your ", "Student ID Card ");
    }
  }

  // LCD Backlight Auto-Dim / Sleep Timer (5-minute inactivity in WAITING_FOR_STUDENT)
  if (currentState == WAITING_FOR_STUDENT && !captivePortalRunning) {
    if (lcdBacklightOn && (millis() - lastUserActivityTime >= LCD_BACKLIGHT_TIMEOUT_MS)) {
      lcd.noBacklight();
      lcdBacklightOn = false;
    }
  }

  // Non-blocking inactivity detection in WAITING_FOR_BOOK (18-second timeout)
  if (currentState == WAITING_FOR_BOOK) {
    unsigned long elapsedMs = millis() - sessionStartTime;
    unsigned long elapsedSec = elapsedMs / 1000;

    // Log second-by-second countdown in Serial Monitor while waiting for book scan
    if (elapsedSec > lastSessionSecondLogged && elapsedSec <= (SESSION_TIMEOUT_MS / 1000)) {
      lastSessionSecondLogged = elapsedSec;
      Serial.print(F("[TIMER]    Waiting for book scan: Second "));
      Serial.print(elapsedSec);
      Serial.print(F(" of "));
      Serial.print(SESSION_TIMEOUT_MS / 1000);
      Serial.println(F("s"));
    }

    if (elapsedMs >= SESSION_TIMEOUT_MS) {
      Serial.print(F("[WARN]     Session timed out: No book scan received within "));
      Serial.print(SESSION_TIMEOUT_MS / 1000);
      Serial.println(F(" seconds."));

      // Silent Background Cloud Sync: Dispatch SESSION_TIMEOUT document to Firestore 'anonymous'
      char timeoutReason[192];
      snprintf(timeoutReason, sizeof(timeoutReason), "Student \"%.64s\" (%.24s) did not scan a book within %us",
               activeStudentName, activeStudentUID, (unsigned int)(SESSION_TIMEOUT_MS / 1000));
      queueFirestoreLog("SESSION_TIMEOUT", activeStudentName, activeStudentUID, activeLoginTime, "", "", 0, 0,
                        timeoutReason, FIRESTORE_COL_ANONYMOUS,
                        "Session Timeout (No Book Scanned)", "SUCCESS", "TIMEOUT", "ABANDONED_BEFORE_BOOK", "None");

      // Auditory and visual timeout notification on LCD and status peripherals
      showError("Session Expired ", "Please Try Again", "Student did not scan book tag within 18s");

      // Revert to WAITING_FOR_STUDENT, clear active session, and restore standby display
      resetSystem(false);
      return;
    }
  }

  // Check if a new RFID card is present on the reader
  if (!mfrc522.PICC_IsNewCardPresent()) {
    delay(captivePortalRunning ? 5 : 50);
    return;
  }

  // Read card serial number
  if (!mfrc522.PICC_ReadCardSerial()) {
    delay(captivePortalRunning ? 5 : 50);
    return;
  }

  // Wakes LCD backlight and resets activity timer on card tap without dropping read
  wakeLcdBacklight();

  // Retrieve formatted UID into stack buffer (prevents dynamic heap fragmentation)
  char scannedUID[32];
  readCardUID(scannedUID, sizeof(scannedUID));
  strncpy(lastRfidUID, scannedUID, sizeof(lastRfidUID) - 1);
  lastRfidUID[sizeof(lastRfidUID) - 1] = '\0';

  // Route scanned card to the appropriate state handler
  if (currentState == WAITING_FOR_STUDENT) {
    handleStudentScan(scannedUID);
  } else if (currentState == WAITING_FOR_BOOK) {
    handleBookScan(scannedUID);
  }
}
