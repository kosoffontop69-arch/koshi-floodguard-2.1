/*
 * ============================================================================
 *  KOSHI FLOODGUARD 2.1
 *  Smart Flood Monitoring, Early Warning & Automatic Road Safety System
 * ----------------------------------------------------------------------------
 *  Competition prototype for the Mero Coding Class Robotics & IoT Challenge
 *  (Nepal) - Koshi Province flood-risk scenario.
 *
 *  Target board : ESP32 DevKit C V4 (Wokwi: board-esp32-devkit-c-v4)
 *  Simulation   : Wokwi (https://wokwi.com)
 *  Framework    : Arduino-ESP32
 *
 *  2.1 safety changes:
 *    - Fail-safe startup: barrier starts CLOSED, network starts last and never
 *      blocks the safety loop.
 *    - Continuous barrier interlocks (warning + rapid rise + heavy rain is
 *      evaluated every cycle, not only on a state transition).
 *    - Interrupt-driven, non-blocking ultrasonic acquisition with median of
 *      valid samples.
 *    - FreeRTOS network task: Wi-Fi, MQTT and HTTP cannot stall safety control.
 *    - Strict MQTT command parser and restricted remote acknowledgment.
 *    - Physical / Wokwi build modes, sensor health states and invalid-data
 *      handling (null, never a fake zero).
 *
 *  IMPORTANT: This is a DEMONSTRATION PROTOTYPE. It is not a certified flood
 *  warning system. Never use it as the sole basis for road closure or personal
 *  safety decisions.
 *
 *  Libraries (Wokwi Library Manager / libraries.txt):
 *    - LiquidCrystal I2C
 *    - DHT sensor library for ESPx
 *    - RTClib
 *    - ESP32Servo
 *    - PubSubClient
 * ============================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <SPI.h>
#include <SD.h>
#include <LiquidCrystal_I2C.h>
#include <DHTesp.h>
#include <RTClib.h>
#include <ESP32Servo.h>
#include <PubSubClient.h>
#include <math.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>
#include <freertos/task.h>

// ============================================================================
//  1. CONFIGURATION - build mode, pins, thresholds and timings
// ============================================================================

#define FW_VERSION "2.1.0"
#define SYSTEM_NAME "KOSHI FLOODGUARD 2.1"

// ---- Build mode ------------------------------------------------------------
// 1 = WOKWI_SIMULATION (default, verified in Wokwi)
// 2 = PHYSICAL_HARDWARE (ESP32 DevKit + DHT11 + analog sensors)
// Change this single value to compile the physical configuration.
#define KOSHI_MODE_WOKWI 1
#define KOSHI_MODE_PHYSICAL 2
#ifndef KOSHI_BUILD_MODE
#define KOSHI_BUILD_MODE KOSHI_MODE_WOKWI
#endif

// Optional physical secrets. Copy secrets.h.example to secrets.h and fill it
// in. secrets.h is git-ignored and is never added to the Wokwi project.
#if __has_include("secrets.h")
#include "secrets.h"
#define KOSHI_HAVE_SECRETS 1
#else
#define KOSHI_HAVE_SECRETS 0
#endif

#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
#define KOSHI_MODE_NAME "SIMULATION"
#define KOSHI_RUNTIME_SOURCE "WOKWI_ESP32"
#define KOSHI_WATER_SOURCE "SIMULATED_POTENTIOMETER"
#define KOSHI_RAIN_SOURCE "SIMULATED_POTENTIOMETER"
#define KOSHI_LIGHT_SOURCE "SIMULATED_PHOTORESISTOR"
#define KOSHI_DHT_NAME "DHT22"
#else
#define KOSHI_MODE_NAME "PHYSICAL"
#define KOSHI_RUNTIME_SOURCE "PHYSICAL_ESP32"
#define KOSHI_WATER_SOURCE "ANALOG_WATER_SENSOR"
#define KOSHI_RAIN_SOURCE "ANALOG_RAIN_SENSOR"
#define KOSHI_LIGHT_SOURCE "LDR_MODULE_AO"
#define KOSHI_DHT_NAME "DHT11"
#endif

// ---- I2C bus (LCD1602 backpack + DS1307 RTC) ----
constexpr uint8_t PIN_I2C_SDA = 21;
constexpr uint8_t PIN_I2C_SCL = 22;

// ---- Ultrasonic HC-SR04 ----
constexpr uint8_t PIN_ULTRA_TRIG = 26;
constexpr uint8_t PIN_ULTRA_ECHO = 27;

// ---- Analog sensors (ESP32 ADC1 only) ----
constexpr uint8_t PIN_WATER_POT = 34;   // water-level input (Wokwi: potentiometer)
constexpr uint8_t PIN_RAIN_POT = 35;    // rainfall input (Wokwi: potentiometer)
constexpr uint8_t PIN_LDR_AO = 32;      // photoresistor analog output

// ---- Digital devices ----
#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
constexpr uint8_t PIN_DHT = 15;  // Wokwi: GPIO4 DHT timing fails; GPIO15 verified
constexpr auto DHT_MODEL = DHTesp::DHT22;
#else
constexpr uint8_t PIN_DHT = 4;   // physical DHT11; 10 kOhm pull-up to 3.3 V
constexpr auto DHT_MODEL = DHTesp::DHT11;
#endif
constexpr uint8_t PIN_SERVO = 13;
constexpr uint8_t PIN_BUZZER = 14;
constexpr uint8_t PIN_LED_GREEN = 16;
constexpr uint8_t PIN_LED_YELLOW = 17;
constexpr uint8_t PIN_LED_RED = 25;
constexpr uint8_t PIN_BUTTON = 33;

// ---- microSD (SPI / VSPI) ----
constexpr uint8_t PIN_SD_CS = 5;
constexpr uint8_t PIN_SD_SCK = 18;
constexpr uint8_t PIN_SD_MISO = 19;
constexpr uint8_t PIN_SD_MOSI = 23;

// ---- Servo barrier angles ----
constexpr int BARRIER_OPEN_ANGLE = 15;
constexpr int BARRIER_CLOSED_ANGLE = 100;

// ---- Water-level warning thresholds (percent) ----
// Upward transitions use these values; downward transitions use threshold-5.
constexpr int WATER_CAUTION = 35;
constexpr int WATER_WARNING = 55;
constexpr int WATER_DANGER = 75;
constexpr int WATER_CRITICAL = 90;
constexpr int WATER_HYSTERESIS = 5;
constexpr int WATER_RECOVERY_LEVEL = 30;

// ---- Rapid-rise advisory ----
constexpr int RAPID_RISE_PERCENT = 8;          // percentage points
constexpr uint32_t RAPID_RISE_WINDOW_MS = 30000;
constexpr uint32_t RAPID_RISE_HOLD_MS = 30000;
// The sampling window accepts +/-5 s of jitter, derived from the configured
// window (never a separate hardcoded 25-35 s constant).
constexpr uint32_t RAPID_RISE_MIN_DT_MS = RAPID_RISE_WINDOW_MS - 5000UL;
constexpr uint32_t RAPID_RISE_MAX_DT_MS = RAPID_RISE_WINDOW_MS + 5000UL;

// ---- Dual-sensor validation ----
constexpr int SENSOR_MISMATCH_PERCENT = 20;
constexpr uint32_t SENSOR_MISMATCH_MS = 10000;
constexpr uint32_t SENSOR_AGREE_MS = 10000;

// ---- Recovery ----
constexpr uint32_t RECOVERY_STABLE_MS = 20000;
// Degraded opening with one healthy water sensor is allowed but stays visible
// in telemetry as degradedMode=true / trustedSensor="POT" or "ULTRA".
constexpr bool ALLOW_DEGRADED_OPEN = true;

// ---- Ultrasonic geometry (configurable) ----
constexpr float CHANNEL_EMPTY_CM = 100.0f;
constexpr float CHANNEL_FULL_CM = 10.0f;
constexpr float ULTRA_MIN_VALID_CM = 1.0f;
constexpr float ULTRA_MAX_VALID_CM = 450.0f;

// ---- Timing (all non-blocking, millis based) ----
constexpr uint32_t FAST_SENSOR_MS = 200;
constexpr uint32_t ULTRA_SENSOR_MS = 500;
constexpr uint32_t DHT_SENSOR_MS = 5000;
constexpr uint32_t STATE_UPDATE_MS = 250;
constexpr uint32_t RISE_SAMPLE_MS = 1000;
constexpr uint32_t LCD_REFRESH_MS = 500;
constexpr uint32_t LCD_PAGE_MS = 3000;
constexpr uint32_t HISTORY_MS = 5000;
constexpr uint32_t SENSOR_LOG_MS = 10000;
constexpr uint32_t CLOCK_MS = 1000;
constexpr uint32_t WIFI_RETRY_MS = 10000;
constexpr uint32_t SD_RETRY_MS = 30000;
constexpr uint32_t MQTT_PUBLISH_MS = 2000;
constexpr uint32_t MQTT_RETRY_MS = 15000;
constexpr uint32_t MQTT_DIAG_MS = 30000;
constexpr uint32_t SERVO_STEP_MS = 20;
constexpr int SERVO_STEP_DEG = 5;
constexpr uint32_t ALARM_MUTE_MS = 60000;

// ---- Startup / sensor-health timing ----
constexpr uint32_t STARTUP_SENSOR_GRACE_MS = 3000;
constexpr uint32_t ULTRA_TIMEOUT_MS = 60;       // pulseIn-free echo deadline
constexpr uint32_t ULTRA_SAMPLE_GAP_MS = 60;
constexpr int ULTRA_SAMPLE_TARGET = 3;
constexpr int ULTRA_ATTEMPT_LIMIT = 3;
constexpr uint32_t SENSOR_STALE_MS = 5000;
constexpr uint32_t DHT_STALE_MS = 15000;
constexpr uint32_t NETWORK_TASK_STACK = 12288;

// ---- Wi-Fi ---------------------------------------------------------------
#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
constexpr char WIFI_SSID[] = "Wokwi-GUEST";
constexpr char WIFI_PASS[] = "";
constexpr int WIFI_CHANNEL = 6;
#else
#if defined(KOSHI_WIFI_SSID)
constexpr char WIFI_SSID[] = KOSHI_WIFI_SSID;
#else
constexpr char WIFI_SSID[] = "";
#endif
#if defined(KOSHI_WIFI_PASS)
constexpr char WIFI_PASS[] = KOSHI_WIFI_PASS;
#else
constexpr char WIFI_PASS[] = "";
#endif
constexpr int WIFI_CHANNEL = 0;
#endif

// ---- MQTT live-telemetry bridge ------------------------------------------
// Override KOSHI_TOPIC_NAMESPACE in secrets.h for a private physical
// deployment. Keep the default for the Wokwi competition dashboard.
#ifndef KOSHI_TOPIC_NAMESPACE
#define KOSHI_TOPIC_NAMESPACE "koshi/floodguard2/sim2026"
#endif
constexpr char MQTT_TOPIC_PREFIX[] = KOSHI_TOPIC_NAMESPACE;
constexpr char MQTT_TELEMETRY_TOPIC[] = KOSHI_TOPIC_NAMESPACE "/telemetry";
constexpr char MQTT_EVENT_TOPIC[] = KOSHI_TOPIC_NAMESPACE "/events";
constexpr char MQTT_CMD_TOPIC[] = KOSHI_TOPIC_NAMESPACE "/cmd";

#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
constexpr char MQTT_HOST[] = "broker.emqx.io";
constexpr uint16_t MQTT_PORT = 1883;
constexpr bool MQTT_TLS_REQUIRED = false;
constexpr char MQTT_CA_CERT[] = "";
constexpr char MQTT_USER[] = "";
constexpr char MQTT_PASS[] = "";
#else
#if defined(KOSHI_MQTT_HOST)
constexpr char MQTT_HOST[] = KOSHI_MQTT_HOST;
#else
constexpr char MQTT_HOST[] = "";
#endif
#if defined(KOSHI_MQTT_PORT)
constexpr uint16_t MQTT_PORT = KOSHI_MQTT_PORT;
#else
constexpr uint16_t MQTT_PORT = 8883;
#endif
constexpr bool MQTT_TLS_REQUIRED = true;   // physical mode never falls back to plain MQTT
#if defined(KOSHI_MQTT_CA_CERT)
constexpr char MQTT_CA_CERT[] = KOSHI_MQTT_CA_CERT;
#else
constexpr char MQTT_CA_CERT[] = "";
#endif
#if defined(KOSHI_MQTT_USER)
constexpr char MQTT_USER[] = KOSHI_MQTT_USER;
#else
constexpr char MQTT_USER[] = "";
#endif
#if defined(KOSHI_MQTT_PASS)
constexpr char MQTT_PASS[] = KOSHI_MQTT_PASS;
#else
constexpr char MQTT_PASS[] = "";
#endif
#endif

// ---- Remote acknowledgment policy ---------------------------------------
// Only the exact JSON command {"cmd":"ack"} is accepted. A remote ACK may
// mute/unmute the audible alarm but can NEVER clear the critical-reset latch,
// change a threshold or open the barrier. The local button remains the only
// critical-reset authority.
#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
constexpr bool REMOTE_ACK_ENABLED = true;
constexpr char HTTP_CONTROL_TOKEN[] = "";   // demo mode: documented open ACK
#else
#if defined(KOSHI_HTTP_CONTROL_TOKEN) && defined(KOSHI_MQTT_HOST) && defined(KOSHI_MQTT_CA_CERT)
constexpr bool REMOTE_ACK_ENABLED = true;
constexpr char HTTP_CONTROL_TOKEN[] = KOSHI_HTTP_CONTROL_TOKEN;
#else
constexpr bool REMOTE_ACK_ENABLED = false;
constexpr char HTTP_CONTROL_TOKEN[] = "";
#endif
#endif
constexpr size_t MQTT_CMD_MAX_BYTES = 96;

// ---- Analog calibration ---------------------------------------------------
#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
constexpr int WATER_RAW_DRY = 0;
constexpr int WATER_RAW_WET = 4095;
constexpr bool WATER_INVERTED = false;
constexpr int RAIN_RAW_DRY = 0;
constexpr int RAIN_RAW_WET = 4095;
#else
// Starting points only: calibrate against YOUR sensor in air and in water.
// See docs/SENSOR_CALIBRATION.md.
constexpr int WATER_RAW_DRY = 0;
constexpr int WATER_RAW_WET = 3000;
constexpr bool WATER_INVERTED = false;
constexpr int RAIN_RAW_DRY = 4095;   // typical FC-37 dry reading
constexpr int RAIN_RAW_WET = 1200;   // typical FC-37 wet reading
#endif
constexpr int LDR_DAY_MAX_RAW = 1200;
constexpr int LDR_LOW_MAX_RAW = 2600;

// ---- Optional safety rule: close during WARNING only if an independent
//      combination of rapid rise + heavy rain is present. ----
constexpr bool CLOSE_ON_WARNING_RAPID_HEAVY_RAIN = true;
constexpr int HEAVY_RAIN_PERCENT = 70;

// ---- I2C devices ----
constexpr uint8_t LCD_I2C_ADDRESS = 0x27;
constexpr uint8_t LCD_COLS = 16;
constexpr uint8_t LCD_ROWS = 2;

// ============================================================================
//  2. TYPES AND GLOBAL STATE
// ============================================================================

enum WarningState : uint8_t {
  STATE_NORMAL = 0,
  STATE_CAUTION = 1,
  STATE_WARNING = 2,
  STATE_DANGER = 3,
  STATE_CRITICAL = 4,
  STATE_SENSOR_FAILURE = 5
};

enum EventSeverity : uint8_t {
  SEV_INFO = 0,
  SEV_WARN = 1,
  SEV_DANGER = 2,
  SEV_CRITICAL = 3,
  SEV_FAULT = 4
};

struct EventRecord {
  char timestamp[20];
  char type[18];
  char severity[10];
  int water;
  char description[96];
};

struct HistorySample {
  uint32_t uptime;
  int16_t water;        // -1 = no valid water measurement (chart gap)
  int16_t ultrasonic;   // -1 = no valid ultrasonic measurement
  int16_t rain;
  uint8_t warning;
};

struct RiseSample {
  uint32_t ms;
  uint8_t level;
};

constexpr int EVENT_CAPACITY = 24;
constexpr int HISTORY_CAPACITY = 48;
constexpr int RISE_CAPACITY = 31;

// ---- Hardware objects ----
LiquidCrystal_I2C lcd(LCD_I2C_ADDRESS, LCD_COLS, LCD_ROWS);
DHTesp dht;
RTC_DS1307 rtc;
Servo barrierServo;
WebServer server(80);
#if KOSHI_BUILD_MODE == KOSHI_MODE_PHYSICAL
WiFiClientSecure mqttNet;
#else
WiFiClient mqttNet;
#endif
PubSubClient mqtt(mqttNet);

// ---- Sensor values ----
int waterRaw = 0;
int waterPct = 0;
int waterFiltered = 0;
bool waterValid = true;

int ultraDistanceCm = -1;
int ultraPct = -1;
bool ultraValid = false;
int ultraValidSamples = 0;

int rainRaw = 0;
int rainPct = 0;
const char* rainLabel = "DRY";

float temperature = 24.0f;
float humidity = 45.0f;
bool dhtValid = false;
bool dhtEverValid = false;

int lightRaw = 0;
int lightPct = 0;
const char* lightLabel = "DAYTIME";

int fusedLevel = 0;
bool fusedValid = false;
const char* levelSource = "NONE";

// ---- Warning / safety state ----
WarningState currentState = STATE_NORMAL;
bool rapidRise = false;
uint32_t lastRapidRiseMs = 0;
float riseRatePerMin = 0.0f;
bool sensorMismatch = false;
uint32_t mismatchSinceMs = 0;
uint32_t agreementSinceMs = 0;
bool sensorFailure = false;

bool barrierClosed = false;
int servoAngle = BARRIER_OPEN_ANGLE;
int servoTargetAngle = BARRIER_OPEN_ANGLE;
bool criticalResetRequired = false;
uint32_t recoveryStartMs = 0;

bool alarmMuted = false;
uint32_t alarmMuteUntilMs = 0;
bool toneActive = false;
int toneFrequency = 0;

// ---- Environment / infrastructure ----
bool rtcOk = false;
bool sdReady = false;
bool wifiConnected = false;
bool wifiManualOff = false;
bool mqttConnected = false;
bool wifiWasConnected = false;
bool sdErrorReported = false;
bool mqttErrorReported = false;
char timestampText[20] = "T+0s";
char ipText[16] = "0.0.0.0";
char sensorHealthText[16] = "OK";
int wifiRssi = 0;

// ---- Wi-Fi / MQTT link diagnostics ---------------------------------------
// These exist so a stalled link is visible on the serial console instead of
// silently showing "waiting for telemetry" on the dashboard. No credentials
// are ever logged.
uint32_t wifiConnectAttempts = 0;
uint32_t wifiResetCount = 0;
uint32_t wifiStateChanges = 0;
int lastWifiStatusCode = -1;
uint32_t mqttReconnectCount = 0;
uint32_t mqttPublishOk = 0;
uint32_t mqttPublishFail = 0;
uint32_t lastMqttPublishOkMs = 0;
uint16_t lastMqttPublishLen = 0;
uint32_t lastMqttDiagMs = 0;
char mqttClientId[40] = "";

// ---- Test / demonstration fault injection (serial console only) ----
bool injectWaterFault = false;
bool injectUltraFault = false;
bool injectDhtFault = false;
const char* injectedFaultLabel = "NONE";

// ---- Counters / diagnostics ----
uint32_t bootMs = 0;
uint32_t lastFastMs = 0;
uint32_t lastUltraMs = 0;
uint32_t lastDhtMs = 0;
uint32_t lastStateMs = 0;
uint32_t lastRiseMs = 0;
uint32_t lastLcdMs = 0;
uint32_t lastHistoryMs = 0;
uint32_t lastSensorLogMs = 0;
uint32_t lastClockMs = 0;
uint32_t lastWifiRetryMs = 0;
uint32_t lastSdRetryMs = 0;
uint32_t lastMqttPublishMs = 0;
uint32_t lastMqttRetryMs = 0;
uint32_t lastServoStepMs = 0;
uint32_t lastButtonCheckMs = 0;
int lastButtonReading = HIGH;
int stableButtonReading = HIGH;
uint32_t buttonChangeMs = 0;

// ---- 2.1 fail-safe, threading and health state ----
SemaphoreHandle_t stateMutex = nullptr;
QueueHandle_t commandQueue = nullptr;
QueueHandle_t netEventQueue = nullptr;
QueueHandle_t eventPublishQueue = nullptr;
QueueHandle_t storageQueue = nullptr;

struct StorageRecord {
  uint8_t kind;          // 0 = sensor row, 1 = event row
  char line[320];
};

enum : uint8_t {
  STORAGE_SENSOR = 0,
  STORAGE_EVENT = 1
};

struct ControlCommand {
  uint8_t type;
};

enum : uint8_t {
  CMD_REMOTE_ACK = 1
};

struct NetEventMsg {
  char type[12];
  char severity[8];
  char description[96];
};

bool startupInterlock = true;          // barrier stays CLOSED until first safe recovery
uint32_t startupGraceUntilMs = 0;      // sensor initialisation grace at boot
bool degradedMode = false;             // only one water sensor is healthy
const char* trustedSensor = "BOTH";    // BOTH / POT / ULTRA / NONE
bool wifiReconnectRequested = false;

uint32_t waterLastGoodMs = 0;
uint32_t ultraLastGoodMs = 0;
uint32_t dhtLastGoodMs = 0;
uint32_t rainLastGoodMs = 0;
uint32_t lightLastGoodMs = 0;
bool waterInitialised = false;
bool ultraInitialised = false;
bool dhtInitialised = false;
bool rainInitialised = false;
bool lightInitialised = false;

bool injectSdFault = false;

char barrierReasonText[64] = "Normal operation";

// ---- Asynchronous ultrasonic state machine ----
enum UltraPhase : uint8_t {
  ULTRA_IDLE = 0,
  ULTRA_WAIT_ECHO = 1,
  ULTRA_COOLDOWN = 2
};

volatile uint32_t ultraEchoRiseUs = 0;
volatile uint32_t ultraEchoWidthUs = 0;
volatile bool ultraEchoActive = false;
volatile bool ultraEchoReady = false;
portMUX_TYPE ultraIsrMux = portMUX_INITIALIZER_UNLOCKED;

UltraPhase ultraPhase = ULTRA_IDLE;
uint32_t ultraPhaseSinceMs = 0;
uint32_t ultraCycleStartMs = 0;
uint32_t ultraTriggerUs = 0;
int ultraSampleValues[ULTRA_SAMPLE_TARGET];
int ultraSampleCount = 0;
int ultraAttemptCount = 0;
uint32_t ultraLastMeasureUs = 0;
uint32_t ultraMaxMeasureUs = 0;
uint32_t ultraMaxCycleMs = 0;
uint32_t ultraLastCycleMs = 0;

// ---- Safety-loop and network diagnostics ----
uint32_t loopLastStartUs = 0;
uint32_t loopMaxUs = 0;
uint32_t loopSumUs = 0;
uint32_t loopSamples = 0;
uint32_t loopGapMaxUs = 0;
uint32_t lockMaxWaitUs = 0;
uint32_t netLastConnectMs = 0;
uint32_t netMaxConnectMs = 0;
uint32_t netConnectAttempts = 0;
uint32_t netConnectFailures = 0;

// ---- Buffers ----
EventRecord events[EVENT_CAPACITY];
int eventHead = 0;
int eventCount = 0;

HistorySample history[HISTORY_CAPACITY];
int historyHead = 0;
int historyCount = 0;

RiseSample riseBuffer[RISE_CAPACITY];
int riseHead = 0;
int riseCount = 0;

char lcdLastLine0[17] = "";
char lcdLastLine1[17] = "";
int lcdPage = -1;

// ---- Function prototypes ----
void initializePins();
void initializeDisplay();
void initializeRTC();
void initializeSD();
bool tryInitSD();
void initializeSensors();
void initializeNetwork();
void createSyncObjects();
void networkTask(void* parameter);

void serviceSensors(uint32_t now);
void IRAM_ATTR ultraEchoIsr();
void readWaterLevel();
void serviceUltrasonic(uint32_t now);
void readRainfall();
void readTemperatureHumidity();
void readAmbientLight();
void computeFusedLevel();
void updateSensorValidation(uint32_t now);
void updateRiseDetection(uint32_t now);
void determineWarningState(uint32_t now);

void updateBarrierServo(uint32_t now);
void updateBarrierInterlocks();
const char* activeBarrierClosureReason();
void closeBarrier(const char* reason, const char* severity);
void openBarrier(const char* reason);
void updateRecovery(uint32_t now);
void handleAlarmAcknowledgment(bool remote);
void serviceButton(uint32_t now);

void updateLEDs(uint32_t now);
void updateBuzzer();
void updateLCD(bool force);
void serviceClock(uint32_t now);

void writeSensorLog();
void writeEventLog(const EventRecord& ev);
void addEvent(const char* type, const char* severity, int water, const char* description);
void addHistorySample(uint32_t now);
void serviceSDRetry(uint32_t now);

void serviceWiFiNet(uint32_t now);
void serviceMQTTNet(uint32_t now);
void queueNetEvent(const char* type, const char* severity, const char* description);
void processControlCommands();
void processNetEvents();
void drainEventPublishQueue();
void drainStorageQueue();
void mqttCallback(char* topic, byte* payload, unsigned int length);
bool parseAckCommand(const char* text);
bool mqttConfigured();
void publishMqttStatus();
void publishMqttEvent(const EventRecord& ev);

void handleRoot();
void handleApiStatus();
void handleApiHistory();
void handleApiEvents();
void handleApiHealth();
void handleApiAck();
void handleOptions();
void handleNotFound();
void addCorsHeaders();

void buildStatusJson(char* out, size_t outSize);
void buildHistoryJson(String& out);
void buildEventsJson(String& out);
void buildHealthJson(char* out, size_t outSize);
const char* stateName(WarningState s);
const char* sensorStatusText(bool initialised, bool valid, uint32_t lastGoodMs,
                             uint32_t staleAfterMs, bool simulated);
void formatAge(char* out, size_t outSize, uint32_t lastGoodMs, bool initialised);
bool httpAuthorized();
bool remoteAckAllowed();
const char* stateShort(WarningState s);
const char* severityName(EventSeverity s);
const char* severityForState(WarningState s);
int stateRank(WarningState s);

void serviceSerialConsole();
void handleSerialCommand(char* cmd);
void printHelp();
void printStatusLine();

// ---- Small helpers ----
static inline bool reached(uint32_t now, uint32_t last, uint32_t interval) {
  return (uint32_t)(now - last) >= interval;
}

static inline int clampInt(int value, int low, int high) {
  if (value < low) return low;
  if (value > high) return high;
  return value;
}

static inline int mapClamped(int value, int inLow, int inHigh, int outLow, int outHigh) {
  if (value <= inLow) return outLow;
  if (value >= inHigh) return outHigh;
  long mapped = (long)(value - inLow) * (outHigh - outLow) / (inHigh - inLow) + outLow;
  return (int)mapped;
}

static inline const char* boolText(bool value) {
  return value ? "true" : "false";
}

static void copyText(char* dest, size_t destSize, const char* src) {
  if (destSize == 0) return;
  snprintf(dest, destSize, "%s", src ? src : "");
}

static void padLcdLine(char* out, const char* text) {
  size_t len = 0;
  if (text) {
    while (text[len] && len < LCD_COLS) {
      out[len] = text[len];
      len++;
    }
  }
  while (len < LCD_COLS) out[len++] = ' ';
  out[LCD_COLS] = '\0';
}

// ============================================================================
//  3. HARDWARE INITIALISATION
// ============================================================================

void initializePins() {
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_YELLOW, LOW);
  digitalWrite(PIN_LED_RED, LOW);

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  pinMode(PIN_ULTRA_TRIG, OUTPUT);
  digitalWrite(PIN_ULTRA_TRIG, LOW);
  pinMode(PIN_ULTRA_ECHO, INPUT);
  // Edge capture is installed before the first trigger. The ISR only records
  // micros() timestamps; all distance maths happens in the safety loop.
  attachInterrupt(digitalPinToInterrupt(PIN_ULTRA_ECHO), ultraEchoIsr, CHANGE);

  pinMode(PIN_BUTTON, INPUT_PULLUP);

  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);

  pinMode(PIN_WATER_POT, INPUT);
  pinMode(PIN_RAIN_POT, INPUT);
  pinMode(PIN_LDR_AO, INPUT);

  // FAIL-SAFE STARTUP: the barrier is driven to CLOSED before any sensor or
  // network code runs. It cannot open again until the full recovery gate in
  // updateRecovery() is satisfied.
  barrierServo.setPeriodHertz(50);
  barrierServo.attach(PIN_SERVO, 500, 2400);
  barrierServo.write(BARRIER_CLOSED_ANGLE);
  servoAngle = BARRIER_CLOSED_ANGLE;
  servoTargetAngle = BARRIER_CLOSED_ANGLE;
  barrierClosed = true;
  startupInterlock = true;
  copyText(barrierReasonText, sizeof(barrierReasonText), "Startup interlock: barrier closed");
  delay(250);  // local servo settle only; no network work happens here
}

void initializeDisplay() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("KOSHI FLOODGUARD");
  lcd.setCursor(0, 1);
  lcd.print("Booting...");
}

void initializeRTC() {
  if (!rtc.begin()) {
    rtcOk = false;
    addEvent("RTC", "WARN", 0, "DS1307 not detected - using uptime fallback");
    Serial.println("[RTC] DS1307 not detected - uptime timestamps");
    return;
  }
  DateTime now = rtc.now();
  if (!rtc.isrunning() || now.year() < 2024) {
    rtc.adjust(DateTime(__DATE__, __TIME__));
    Serial.println("[RTC] time initialised from build time");
  }
  rtcOk = true;
  Serial.println("[RTC] DS1307 online");
}

static bool csvHasCurrentSchema(const char* path) {
  File f = SD.open(path, FILE_READ);
  if (!f) return false;
  String header = f.readStringUntil('\n');
  f.close();
  return header.indexOf("schema") >= 0;
}

static void ensureCsvSchema(const char* path, const char* oldPath, const char* header) {
  if (SD.exists(path) && !csvHasCurrentSchema(path)) {
    // Preserve the v2.0 file rather than mixing incompatible columns.
    if (SD.exists(oldPath)) SD.remove(oldPath);
    if (!SD.rename(path, oldPath)) {
      SD.remove(path);  // last resort: never append v2.1 rows to a v2.0 file
    }
  }
  if (!SD.exists(path)) {
    File f = SD.open(path, FILE_WRITE);
    if (f) {
      f.println(header);
      f.close();
    }
  }
}

bool tryInitSD() {
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);
  SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  if (!SD.begin(PIN_SD_CS, SPI, 4000000)) {
    return false;
  }
  ensureCsvSchema("/sensor_log.csv", "/sensor_log_v20.csv",
                  "schema,timestamp,water_level,fused_valid,pot_level,pot_valid,"
                  "ultrasonic_distance_cm,ultrasonic_level_pct,ultrasonic_valid,"
                  "rainfall,rain_valid,temperature,humidity,dht_valid,"
                  "ambient_light_pct,ambient_light_raw,warning_state,barrier_state,"
                  "startup_interlock,recovery_active,recovery_remaining_s,"
                  "rapid_rise,sensor_mismatch,sensor_failure,degraded_mode,"
                  "trusted_sensor,mode,sensor_health,loop_max_us");
  ensureCsvSchema("/event_log.csv", "/event_log_v20.csv",
                  "schema,timestamp,event_type,severity,water_level,mode,"
                  "barrier_state,startup_interlock,recovery_active,rapid_rise,"
                  "sensor_mismatch,description");
  return true;
}

void initializeSD() {
  sdReady = tryInitSD();
  if (sdReady) {
    Serial.println("[SD] card ready");
    addEvent("SD", "INFO", 0, "microSD card ready - CSV logging enabled");
  } else {
    sdErrorReported = true;
    Serial.println("[SD] init failed - Serial fallback active");
    addEvent("SD", "WARN", 0, "microSD init failed - Serial fallback active");
  }
}

void initializeSensors() {
  dht.setup(PIN_DHT, DHT_MODEL);
  readWaterLevel();
  readRainfall();
  readAmbientLight();
  readTemperatureHumidity();
  computeFusedLevel();

  ultraInitialised = false;
  ultraPhase = ULTRA_IDLE;
  lastUltraMs = millis() - ULTRA_SENSOR_MS;  // trigger the first cycle immediately
  startupGraceUntilMs = millis() + STARTUP_SENSOR_GRACE_MS;

  lastFastMs = millis();
  lastDhtMs = millis();
  lastStateMs = millis();
  lastRiseMs = millis();
}

// ============================================================================
//  4. SENSOR ACQUISITION
// ============================================================================

static int readAnalogAveraged(uint8_t pin, uint8_t samples) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < samples; i++) {
    sum += (uint16_t)analogRead(pin);
    delayMicroseconds(200);
  }
  return (int)(sum / samples);
}

void readWaterLevel() {
  waterInitialised = true;
  if (injectWaterFault) {
    waterValid = false;
    waterRaw = 0;
    waterPct = 0;
    return;
  }
  int avg = readAnalogAveraged(PIN_WATER_POT, 8);
  waterRaw = avg;
  int lo = min(WATER_RAW_DRY, WATER_RAW_WET);
  int hi = max(WATER_RAW_DRY, WATER_RAW_WET);
  int outLo = (WATER_RAW_DRY < WATER_RAW_WET) ? 0 : 100;
  int outHi = (WATER_RAW_DRY < WATER_RAW_WET) ? 100 : 0;
  int pct = mapClamped(avg, lo, hi, outLo, outHi);
  if (WATER_INVERTED) pct = 100 - pct;
  static bool filterInitialised = false;
  if (!filterInitialised) {
    waterFiltered = pct;
    filterInitialised = true;
  } else {
    waterFiltered = (waterFiltered * 55 + pct * 45 + 50) / 100;
  }
  waterPct = clampInt(waterFiltered, 0, 100);
  waterValid = true;
  waterLastGoodMs = millis();
}

// ECHO edge capture: record only timestamps; no maths, Serial or allocation
// inside the ISR. A 60 ms service deadline guarantees a stuck measurement
// cannot remain active forever.
void IRAM_ATTR ultraEchoIsr() {
  uint32_t us = micros();
  bool high = (digitalRead(PIN_ULTRA_ECHO) == HIGH);
  portENTER_CRITICAL_ISR(&ultraIsrMux);
  if (high) {
    ultraEchoRiseUs = us;
    ultraEchoActive = true;
  } else if (ultraEchoActive) {
    ultraEchoWidthUs = us - ultraEchoRiseUs;
    ultraEchoActive = false;
    ultraEchoReady = true;
  }
  portEXIT_CRITICAL_ISR(&ultraIsrMux);
}

static void ultraTriggerMeasurement(uint32_t now) {
  portENTER_CRITICAL(&ultraIsrMux);
  ultraEchoReady = false;
  ultraEchoActive = false;
  portEXIT_CRITICAL(&ultraIsrMux);

  digitalWrite(PIN_ULTRA_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_ULTRA_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_ULTRA_TRIG, LOW);

  ultraTriggerUs = micros();
  ultraPhase = ULTRA_WAIT_ECHO;
  ultraPhaseSinceMs = now;
}

static void ultraFinalise(uint32_t now) {
  for (int i = 1; i < ultraSampleCount; i++) {
    int key = ultraSampleValues[i];
    int j = i - 1;
    while (j >= 0 && ultraSampleValues[j] > key) {
      ultraSampleValues[j + 1] = ultraSampleValues[j];
      j--;
    }
    ultraSampleValues[j + 1] = key;
  }

  ultraLastCycleMs = now - ultraCycleStartMs;
  if (ultraLastCycleMs > ultraMaxCycleMs) ultraMaxCycleMs = ultraLastCycleMs;

  ultraValidSamples = ultraSampleCount;
  ultraInitialised = true;
  if (ultraSampleCount >= 2) {
    int median = (ultraSampleCount == 2)
                     ? (ultraSampleValues[0] + ultraSampleValues[1]) / 2
                     : ultraSampleValues[1];
    float pct = (CHANNEL_EMPTY_CM - (float)median) /
                (CHANNEL_EMPTY_CM - CHANNEL_FULL_CM) * 100.0f;
    ultraDistanceCm = median;
    ultraPct = clampInt((int)(pct + 0.5f), 0, 100);
    ultraValid = true;
    ultraLastGoodMs = now;
  } else {
    ultraDistanceCm = -1;
    ultraPct = -1;
    ultraValid = false;
  }
  ultraPhase = ULTRA_IDLE;
  ultraPhaseSinceMs = now;
  lastUltraMs = now;
}

void serviceUltrasonic(uint32_t now) {
  if (injectUltraFault) {
    if (ultraPhase != ULTRA_IDLE) {
      portENTER_CRITICAL(&ultraIsrMux);
      ultraEchoReady = false;
      ultraEchoActive = false;
      portEXIT_CRITICAL(&ultraIsrMux);
      ultraPhase = ULTRA_IDLE;
    }
    ultraDistanceCm = -1;
    ultraPct = -1;
    ultraValid = false;
    ultraValidSamples = 0;
    ultraInitialised = true;
    lastUltraMs = now;
    return;
  }

  switch (ultraPhase) {
    case ULTRA_IDLE:
      if (!reached(now, lastUltraMs, ULTRA_SENSOR_MS)) return;
      ultraSampleCount = 0;
      ultraAttemptCount = 0;
      ultraCycleStartMs = now;
      ultraTriggerMeasurement(now);
      break;

    case ULTRA_WAIT_ECHO: {
      bool ready;
      uint32_t width;
      portENTER_CRITICAL(&ultraIsrMux);
      ready = ultraEchoReady;
      width = ultraEchoWidthUs;
      portEXIT_CRITICAL(&ultraIsrMux);

      if (ready) {
        portENTER_CRITICAL(&ultraIsrMux);
        ultraEchoReady = false;
        portEXIT_CRITICAL(&ultraIsrMux);

        uint32_t tookUs = micros() - ultraTriggerUs;
        if (tookUs > ultraMaxMeasureUs) ultraMaxMeasureUs = tookUs;
        ultraLastMeasureUs = tookUs;

        float cm = ((float)width * 0.0343f) / 2.0f;
        if (width > 0 && cm >= ULTRA_MIN_VALID_CM && cm <= ULTRA_MAX_VALID_CM) {
          if (ultraSampleCount < ULTRA_SAMPLE_TARGET) {
            ultraSampleValues[ultraSampleCount++] = (int)(cm + 0.5f);
          }
        }
        ultraAttemptCount++;
        ultraPhase = ULTRA_COOLDOWN;
        ultraPhaseSinceMs = now;
      } else if (reached(now, ultraPhaseSinceMs, ULTRA_TIMEOUT_MS)) {
        portENTER_CRITICAL(&ultraIsrMux);
        ultraEchoReady = false;
        ultraEchoActive = false;
        portEXIT_CRITICAL(&ultraIsrMux);
        ultraAttemptCount++;
        ultraPhase = ULTRA_COOLDOWN;
        ultraPhaseSinceMs = now;
        static uint32_t lastTimeoutLogMs = 0;
        if (lastTimeoutLogMs == 0 || reached(now, lastTimeoutLogMs, 5000)) {
          lastTimeoutLogMs = now;
          Serial.println("[ULTRA] echo timeout - sample rejected");
        }
      }
      break;
    }

    case ULTRA_COOLDOWN:
      if (!reached(now, ultraPhaseSinceMs, ULTRA_SAMPLE_GAP_MS)) return;
      if (ultraAttemptCount < ULTRA_ATTEMPT_LIMIT &&
          ultraSampleCount < ULTRA_SAMPLE_TARGET) {
        ultraTriggerMeasurement(now);
      } else {
        ultraFinalise(now);
      }
      break;
  }
}

void readRainfall() {
  rainInitialised = true;
  int avg = readAnalogAveraged(PIN_RAIN_POT, 8);
  rainRaw = avg;
  int lo = min(RAIN_RAW_DRY, RAIN_RAW_WET);
  int hi = max(RAIN_RAW_DRY, RAIN_RAW_WET);
  int outLo = (RAIN_RAW_DRY < RAIN_RAW_WET) ? 0 : 100;
  int outHi = (RAIN_RAW_DRY < RAIN_RAW_WET) ? 100 : 0;
  rainPct = mapClamped(avg, lo, hi, outLo, outHi);
  rainLastGoodMs = millis();
  if (rainPct <= 20) rainLabel = "DRY";
  else if (rainPct <= 40) rainLabel = "LIGHT";
  else if (rainPct <= 70) rainLabel = "MODERATE";
  else rainLabel = "HEAVY";
}

void readAmbientLight() {
  lightInitialised = true;
  int avg = readAnalogAveraged(PIN_LDR_AO, 6);
  lightRaw = avg;
  // The Wokwi photoresistor module's AO falls as illumination rises.
  // Report brightness (100 = bright) while keeping the raw ADC in the API.
  lightPct = 100 - mapClamped(avg, 0, 4095, 0, 100);
  lightLastGoodMs = millis();
  if (avg <= LDR_DAY_MAX_RAW) lightLabel = "DAYTIME";
  else if (avg <= LDR_LOW_MAX_RAW) lightLabel = "LOW LIGHT";
  else lightLabel = "NIGHTTIME";
}

void readTemperatureHumidity() {
  dhtInitialised = true;
  if (injectDhtFault) {
    dhtValid = false;
    return;
  }
  TempAndHumidity th = dht.getTempAndHumidity();
  float t = th.temperature;
  float h = th.humidity;
  bool ok = !isnan(t) && !isnan(h) && t > -40.0f && t < 80.0f && h >= 0.0f && h <= 100.0f;

  // Rate-limit DHT event logging: a flaky one-wire bus must not flood the log.
  static uint32_t lastDhtEventMs = 0;
  bool canLog = (lastDhtEventMs == 0) || reached(millis(), lastDhtEventMs, 60000);

  if (ok) {
    temperature = t;
    humidity = h;
    if (!dhtValid && dhtEverValid && canLog) {
      lastDhtEventMs = millis();
      addEvent("DHT", "INFO", fusedLevel, KOSHI_DHT_NAME " readings restored");
    }
    dhtValid = true;
    dhtEverValid = true;
    dhtLastGoodMs = millis();
  } else {
    if (dhtValid && canLog) {
      lastDhtEventMs = millis();
      addEvent("DHT", "FAULT", fusedLevel, KOSHI_DHT_NAME " read failed - last good values kept");
    }
    dhtValid = false;
  }
}

void computeFusedLevel() {
  bool w = waterValid;
  bool u = ultraValid;
  fusedValid = (w || u);
  degradedMode = fusedValid && !(w && u);

  if (w && u) {
    // Conservative safety fusion: the HIGHER sensor wins. Never average.
    if (waterFiltered >= ultraPct) {
      fusedLevel = waterFiltered;
      levelSource = "POT_MAX";
    } else {
      fusedLevel = ultraPct;
      levelSource = "ULTRA_MAX";
    }
    trustedSensor = "BOTH";
  } else if (w) {
    fusedLevel = waterFiltered;
    levelSource = "POT";
    trustedSensor = "POT";
  } else if (u) {
    fusedLevel = ultraPct;
    levelSource = "ULTRA";
    trustedSensor = "ULTRA";
  } else {
    // No valid water measurement. This is NOT a legitimate 0% reading.
    fusedLevel = 0;
    fusedValid = false;
    levelSource = "NONE";
    trustedSensor = "NONE";
  }
  sensorFailure = (!w && !u);
}

void serviceSensors(uint32_t now) {
  if (reached(now, lastFastMs, FAST_SENSOR_MS)) {
    readWaterLevel();
    readRainfall();
    readAmbientLight();
    lastFastMs = now;
  }
  serviceUltrasonic(now);
  if (reached(now, lastDhtMs, DHT_SENSOR_MS)) {
    readTemperatureHumidity();
    lastDhtMs = now;
  }
  if (reached(now, lastStateMs, STATE_UPDATE_MS)) {
    computeFusedLevel();
    updateSensorValidation(now);
    updateRiseDetection(now);
    determineWarningState(now);
    updateRecovery(now);
    lastStateMs = now;
  }
}

// ============================================================================
//  5. VALIDATION, RAPID RISE AND WARNING CLASSIFICATION
// ============================================================================

void updateSensorValidation(uint32_t now) {
  if (waterValid && ultraValid) {
    int diff = waterFiltered - ultraPct;
    if (diff < 0) diff = -diff;
    if (diff > SENSOR_MISMATCH_PERCENT) {
      agreementSinceMs = 0;
      if (mismatchSinceMs == 0) mismatchSinceMs = now;
      if (!sensorMismatch && reached(now, mismatchSinceMs, SENSOR_MISMATCH_MS)) {
        sensorMismatch = true;
        char desc[72];
        snprintf(desc, sizeof(desc), "Sensors disagree by %d%% (limit %d%%)", diff, SENSOR_MISMATCH_PERCENT);
        addEvent("SENSOR", "WARN", fusedLevel, desc);
      }
    } else {
      mismatchSinceMs = 0;
      if (sensorMismatch) {
        if (agreementSinceMs == 0) agreementSinceMs = now;
        if (reached(now, agreementSinceMs, SENSOR_AGREE_MS)) {
          sensorMismatch = false;
          agreementSinceMs = 0;
          addEvent("SENSOR", "INFO", fusedLevel, "Pot and ultrasonic readings agree again");
        }
      } else {
        agreementSinceMs = 0;
      }
    }
  } else {
    mismatchSinceMs = 0;
    agreementSinceMs = 0;
    // Keep an existing mismatch flag while one sensor is unavailable; the
    // degraded state must remain visible until both sensors agree again.
  }
}

void updateRiseDetection(uint32_t now) {
  if (!reached(now, lastRiseMs, RISE_SAMPLE_MS)) return;
  lastRiseMs = now;
  if (!waterValid && !ultraValid) {
    riseCount = 0;
    riseHead = 0;
    rapidRise = false;
    riseRatePerMin = 0.0f;
    return;
  }

  riseBuffer[riseHead].ms = now;
  riseBuffer[riseHead].level = (uint8_t)clampInt(fusedLevel, 0, 100);
  riseHead = (riseHead + 1) % RISE_CAPACITY;
  if (riseCount < RISE_CAPACITY) riseCount++;

  if (riseCount < (RISE_CAPACITY - 1)) return;

  int oldestIndex = (riseHead - riseCount + RISE_CAPACITY) % RISE_CAPACITY;
  int newestIndex = (riseHead - 1 + RISE_CAPACITY) % RISE_CAPACITY;
  RiseSample oldest = riseBuffer[oldestIndex];
  RiseSample newest = riseBuffer[newestIndex];
  uint32_t dt = newest.ms - oldest.ms;
  int delta = (int)newest.level - (int)oldest.level;
  if (dt > 0) {
    riseRatePerMin = ((float)delta * 60000.0f) / (float)dt;
  }

  bool trigger = (delta >= RAPID_RISE_PERCENT) &&
                 (dt >= RAPID_RISE_MIN_DT_MS) &&
                 (dt <= RAPID_RISE_MAX_DT_MS);
  if (trigger) {
    if (!rapidRise) {
      rapidRise = true;
      char desc[72];
      snprintf(desc, sizeof(desc), "Rise %d%% in %.1fs", delta, (float)dt / 1000.0f);
      addEvent("RAPID_RISE", "WARN", fusedLevel, desc);
      Serial.print("[RAPID RISE] ");
      Serial.println(desc);
    }
    lastRapidRiseMs = now;
  } else if (rapidRise && reached(now, lastRapidRiseMs, RAPID_RISE_HOLD_MS)) {
    rapidRise = false;
    addEvent("RAPID_RISE", "INFO", fusedLevel, "Rapid-rise advisory cleared");
  }
}

static int thresholdForState(int severity) {
  switch (severity) {
    case 1: return WATER_CAUTION;
    case 2: return WATER_WARNING;
    case 3: return WATER_DANGER;
    case 4: return WATER_CRITICAL;
    default: return 0;
  }
}

void determineWarningState(uint32_t now) {
  WarningState next;
  bool inStartupGrace = ((int32_t)(startupGraceUntilMs - now) > 0);
  if (sensorFailure && !inStartupGrace) {
    next = STATE_SENSOR_FAILURE;
  } else {
    int severity;
    if (fusedLevel >= WATER_CRITICAL) severity = 4;
    else if (fusedLevel >= WATER_DANGER) severity = 3;
    else if (fusedLevel >= WATER_WARNING) severity = 2;
    else if (fusedLevel >= WATER_CAUTION) severity = 1;
    else severity = 0;

    if (currentState != STATE_SENSOR_FAILURE && severity < (int)currentState) {
      int threshold = thresholdForState((int)currentState);
      if (fusedLevel > threshold - WATER_HYSTERESIS) {
        severity = (int)currentState;
      }
    }
    next = (WarningState)severity;
  }

  if (next == currentState) return;

  WarningState previous = currentState;
  currentState = next;

  if (next == STATE_DANGER || next == STATE_CRITICAL) {
    closeBarrier("Barrier CLOSED: dangerous water level", "DANGER");
    alarmMuted = false;
    alarmMuteUntilMs = 0;
    if (next == STATE_CRITICAL) criticalResetRequired = true;
  } else if (next == STATE_SENSOR_FAILURE) {
    closeBarrier("Barrier CLOSED: both water sensors invalid (fail-safe)", "FAULT");
  } else if (next == STATE_WARNING && CLOSE_ON_WARNING_RAPID_HEAVY_RAIN &&
             rapidRise && rainPct >= HEAVY_RAIN_PERCENT) {
    closeBarrier("Barrier CLOSED: warning + rapid rise + heavy rain", "DANGER");
  }

  char desc[72];
  snprintf(desc, sizeof(desc), "%s -> %s (water %d%%)",
           stateName(previous), stateName(next), fusedLevel);
  addEvent("STATE", severityForState(next), fusedLevel, desc);
  Serial.print("[STATE] ");
  Serial.println(desc);
  updateLCD(true);
}

// Continuously evaluated. This is what makes WARNING + RAPID RISE + HEAVY RAIN
// close the barrier even when those inputs become true AFTER the WARNING
// transition. It is called on every safety-loop iteration.
const char* activeBarrierClosureReason() {
  bool inStartupGrace = ((int32_t)(startupGraceUntilMs - millis()) > 0);
  if (sensorFailure && !inStartupGrace) {
    return "Barrier CLOSED: both water sensors invalid (fail-safe)";
  }
  if (currentState == STATE_DANGER || currentState == STATE_CRITICAL) {
    return "Barrier CLOSED: dangerous water level";
  }
  if (currentState == STATE_WARNING && CLOSE_ON_WARNING_RAPID_HEAVY_RAIN &&
      rapidRise && rainPct >= HEAVY_RAIN_PERCENT) {
    return "Barrier CLOSED: warning + rapid rise + heavy rain";
  }
  if (criticalResetRequired) {
    return "Barrier CLOSED: critical reset latch (local ACK required)";
  }
  if (startupInterlock) {
    return "Barrier CLOSED: startup interlock";
  }
  return nullptr;
}

void updateBarrierInterlocks() {
  const char* reason = activeBarrierClosureReason();
  if (reason == nullptr || barrierClosed) return;

  const char* severity = "DANGER";
  if (sensorFailure && millis() >= startupGraceUntilMs) severity = "FAULT";
  else if (criticalResetRequired && currentState <= STATE_CAUTION) severity = "WARN";
  else if (startupInterlock) severity = "INFO";
  closeBarrier(reason, severity);
}

// ============================================================================
//  6. BARRIER, RECOVERY AND ACKNOWLEDGEMENT
// ============================================================================

void closeBarrier(const char* reason, const char* severity) {
  if (barrierClosed) return;
  barrierClosed = true;
  servoTargetAngle = BARRIER_CLOSED_ANGLE;
  recoveryStartMs = 0;
  copyText(barrierReasonText, sizeof(barrierReasonText), reason);
  addEvent("BARRIER", severity, fusedLevel, reason);
  Serial.print("[BARRIER] CLOSED - ");
  Serial.println(reason);
}

void openBarrier(const char* reason) {
  if (!barrierClosed) return;
  barrierClosed = false;
  startupInterlock = false;
  servoTargetAngle = BARRIER_OPEN_ANGLE;
  recoveryStartMs = 0;
  copyText(barrierReasonText, sizeof(barrierReasonText), reason);
  addEvent("BARRIER", "INFO", fusedLevel, reason);
  Serial.print("[BARRIER] OPEN - ");
  Serial.println(reason);
}

void updateBarrierServo(uint32_t now) {
  if (!reached(now, lastServoStepMs, SERVO_STEP_MS)) return;
  lastServoStepMs = now;
  if (servoAngle == servoTargetAngle) return;
  if (servoAngle < servoTargetAngle) {
    servoAngle = min(servoAngle + SERVO_STEP_DEG, servoTargetAngle);
  } else {
    servoAngle = max(servoAngle - SERVO_STEP_DEG, servoTargetAngle);
  }
  barrierServo.write(servoAngle);
}

void updateRecovery(uint32_t now) {
  if (!barrierClosed) {
    recoveryStartMs = 0;
    return;
  }

  bool sensorsHealthy = fusedValid && !sensorFailure;
  if (!ALLOW_DEGRADED_OPEN && degradedMode) sensorsHealthy = false;
  bool warningCombination = (currentState == STATE_WARNING) && rapidRise &&
                            (rainPct >= HEAVY_RAIN_PERCENT);
  bool safeLevel = (currentState == STATE_NORMAL || currentState == STATE_CAUTION) &&
                   (fusedLevel <= WATER_RECOVERY_LEVEL) &&
                   !rapidRise && !sensorMismatch && !warningCombination;

  if (sensorsHealthy && safeLevel && !criticalResetRequired) {
    if (recoveryStartMs == 0) {
      recoveryStartMs = now;
      Serial.print("[RECOVERY] stable period started");
      if (startupInterlock) Serial.print(" (startup interlock)");
      if (degradedMode) {
        Serial.print(" (degraded: ");
        Serial.print(trustedSensor);
        Serial.print(")");
      }
      Serial.println();
    } else if (reached(now, recoveryStartMs, RECOVERY_STABLE_MS)) {
      char reason[64];
      if (startupInterlock) {
        snprintf(reason, sizeof(reason),
                 "Startup checks complete: %d s stable - barrier reopened", (int)(RECOVERY_STABLE_MS / 1000));
      } else if (degradedMode) {
        snprintf(reason, sizeof(reason),
                 "Stable safe level 20 s (degraded, %s) - barrier reopened", trustedSensor);
      } else {
        copyText(reason, sizeof(reason), "Stable safe level for 20 s - barrier reopened");
      }
      openBarrier(reason);
    }
  } else {
    if (recoveryStartMs != 0) Serial.println("[RECOVERY] interrupted");
    recoveryStartMs = 0;
  }
}

void handleAlarmAcknowledgment(bool remote) {
  uint32_t now = millis();

  if (remote) {
    if (!REMOTE_ACK_ENABLED) {
      addEvent("ACK", "WARN", fusedLevel, "Remote ACK rejected: remote control disabled");
      Serial.println("[ACK] remote rejected - remote control disabled");
      return;
    }
    // A remote ACK may only mute/unmute the audible alarm. It can never clear
    // the critical-reset latch, change a threshold or open the barrier.
    if (criticalResetRequired) {
      if (!alarmMuted) {
        alarmMuted = true;
        alarmMuteUntilMs = now + ALARM_MUTE_MS;
        addEvent("ACK", "WARN", fusedLevel,
                 "Remote ACK muted alarm; critical reset remains latched (local ACK required)");
      } else {
        addEvent("ACK", "WARN", fusedLevel,
                 "Remote ACK rejected: critical reset requires local authorization");
      }
      Serial.println("[ACK] remote: critical reset remains latched");
      return;
    }
    if (currentState == STATE_NORMAL) {
      addEvent("ACK", "INFO", fusedLevel, "Remote ACK ignored - no active warning");
      Serial.println("[ACK] remote ignored - no active warning");
      return;
    }
    if (alarmMuted) {
      alarmMuted = false;
      alarmMuteUntilMs = 0;
      addEvent("ACK", "INFO", fusedLevel, "Audible alarm unmuted by remote acknowledgment");
      Serial.println("[ACK] remote: alarm unmuted");
    } else {
      alarmMuted = true;
      alarmMuteUntilMs = now + ALARM_MUTE_MS;
      addEvent("ACK", "INFO", fusedLevel,
               "Audible alarm muted 60 s by remote acknowledgment - visuals unchanged");
      Serial.println("[ACK] remote: alarm muted for 60 s");
    }
    return;
  }

  if (currentState == STATE_NORMAL && !criticalResetRequired) {
    addEvent("ACK", "INFO", fusedLevel, "Acknowledgment ignored - no active warning");
    Serial.println("[ACK] no active warning");
    return;
  }
  if (criticalResetRequired && currentState <= STATE_CAUTION) {
    criticalResetRequired = false;
    recoveryStartMs = now;
    addEvent("ACK", "INFO", fusedLevel,
             "Critical reset acknowledged locally - 20 s stability check started");
    Serial.println("[ACK] local: critical reset cleared; recovery timer started");
    return;
  }
  if (alarmMuted) {
    alarmMuted = false;
    alarmMuteUntilMs = 0;
    addEvent("ACK", "INFO", fusedLevel, "Audible alarm unmuted by operator");
    Serial.println("[ACK] alarm unmuted");
  } else {
    alarmMuted = true;
    alarmMuteUntilMs = now + ALARM_MUTE_MS;
    addEvent("ACK", "INFO", fusedLevel,
             "Audible alarm muted 60 s - visual warnings remain active");
    Serial.println("[ACK] alarm muted for 60 s (visuals unchanged)");
  }
}

void serviceButton(uint32_t now) {
  int reading = digitalRead(PIN_BUTTON);
  if (reading != lastButtonReading) {
    lastButtonReading = reading;
    buttonChangeMs = now;
  }
  if (reached(now, buttonChangeMs, 50) && reading != stableButtonReading) {
    stableButtonReading = reading;
    if (stableButtonReading == LOW) {
      handleAlarmAcknowledgment(false);   // physical button = local authority
    }
  }
  lastButtonCheckMs = now;
}

// ============================================================================
//  7. OUTPUTS - LEDs, buzzer, LCD, clock
// ============================================================================

void updateLEDs(uint32_t now) {
  bool green = false;
  bool yellow = false;
  bool red = false;
  uint32_t phase = now;

  switch (currentState) {
    case STATE_NORMAL:
      green = true;
      break;
    case STATE_CAUTION:
      yellow = true;
      break;
    case STATE_WARNING:
      yellow = ((phase % 1000UL) < 500UL);
      break;
    case STATE_DANGER:
      red = true;
      break;
    case STATE_CRITICAL:
      red = ((phase % 500UL) < 250UL);
      break;
    case STATE_SENSOR_FAILURE: {
      uint32_t m = phase % 1200UL;
      red = (m < 150UL) || (m >= 300UL && m < 450UL);
      break;
    }
  }

  digitalWrite(PIN_LED_GREEN, green ? HIGH : LOW);
  digitalWrite(PIN_LED_YELLOW, yellow ? HIGH : LOW);
  digitalWrite(PIN_LED_RED, red ? HIGH : LOW);
}

void updateBuzzer() {
  uint32_t now = millis();
  if (alarmMuted && (int32_t)(now - alarmMuteUntilMs) >= 0) {
    alarmMuted = false;
    alarmMuteUntilMs = 0;
  }

  bool audible = !alarmMuted && (currentState != STATE_NORMAL);
  if (!audible) {
    if (toneActive) {
      noTone(PIN_BUZZER);
      digitalWrite(PIN_BUZZER, LOW);
      toneActive = false;
      toneFrequency = 0;
    }
    return;
  }

  bool on = false;
  int frequency = 2000;

  switch (currentState) {
    case STATE_CAUTION: {
      uint32_t m = now % 5000UL;
      on = (m < 120UL);
      frequency = 1800;
      break;
    }
    case STATE_WARNING: {
      uint32_t m = now % 2200UL;
      on = (m < 140UL) || (m >= 300UL && m < 440UL);
      frequency = 2000;
      break;
    }
    case STATE_DANGER: {
      uint32_t m = now % 900UL;
      on = (m < 450UL);
      frequency = 2400;
      break;
    }
    case STATE_CRITICAL: {
      uint32_t m = now % 600UL;
      on = (m < 420UL);
      frequency = (m < 210UL) ? 2200 : 2800;
      break;
    }
    case STATE_SENSOR_FAILURE: {
      uint32_t m = now % 1600UL;
      on = (m < 90UL) || (m >= 220UL && m < 310UL) || (m >= 440UL && m < 530UL);
      frequency = 1200;
      break;
    }
    default:
      on = false;
      break;
  }

  if (on) {
    if (!toneActive || frequency != toneFrequency) {
      tone(PIN_BUZZER, frequency);
      toneActive = true;
      toneFrequency = frequency;
    }
  } else if (toneActive) {
    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);
    toneActive = false;
    toneFrequency = 0;
  }
}

void updateLCD(bool force) {
  uint32_t now = millis();
  int page = (int)((now / LCD_PAGE_MS) % 5);
  if (page != lcdPage) {
    lcdPage = page;
    force = true;
  }
  if (!force && !reached(now, lastLcdMs, LCD_REFRESH_MS)) return;
  lastLcdMs = now;

  char text0[24];
  char text1[24];
  text0[0] = '\0';
  text1[0] = '\0';

  switch (page) {
    case 0:
      snprintf(text0, sizeof(text0), "WATER: %d%%", fusedLevel);
      snprintf(text1, sizeof(text1), "STATUS: %s", stateShort(currentState));
      break;
    case 1:
      if (ultraValid) snprintf(text0, sizeof(text0), "ULTRA: %dcm", ultraDistanceCm);
      else snprintf(text0, sizeof(text0), "ULTRA: FAULT");
      if (dhtEverValid) {
        snprintf(text1, sizeof(text1), "T:%.0fC H:%.0f%%%s",
                 temperature, humidity, dhtValid ? "" : "?");
      } else {
        snprintf(text1, sizeof(text1), "T:-- H:--");
      }
      break;
    case 2:
      snprintf(text0, sizeof(text0), "RAIN: %s", rainLabel);
      snprintf(text1, sizeof(text1), "LIGHT: %s", lightLabel);
      break;
    case 3:
      snprintf(text0, sizeof(text0), "ROAD: %s", barrierClosed ? "CLOSED" : "OPEN");
      if (startupInterlock) {
        snprintf(text1, sizeof(text1), "STARTUP CHECK");
      } else if (criticalResetRequired && currentState <= STATE_CAUTION) {
        snprintf(text1, sizeof(text1), "ACK TO RESET");
      } else if (sensorFailure) {
        snprintf(text1, sizeof(text1), "SENSOR FAILURE");
      } else if (sensorMismatch) {
        snprintf(text1, sizeof(text1), "SENSOR CHECK");
      } else if (rapidRise) {
        snprintf(text1, sizeof(text1), "RAPID RISE");
      } else {
        snprintf(text1, sizeof(text1), "ALERT: %s", stateShort(currentState));
      }
      break;
    default:
      snprintf(text0, sizeof(text0), "WIFI: %s", wifiConnected ? "CONNECTED" : "OFFLINE");
      snprintf(text1, sizeof(text1), "SD: %s", sdReady ? "READY" : "ERROR");
      break;
  }

  char line0[17];
  char line1[17];
  padLcdLine(line0, text0);
  padLcdLine(line1, text1);

  if (strcmp(line0, lcdLastLine0) == 0 && strcmp(line1, lcdLastLine1) == 0) {
    return;
  }
  lcd.setCursor(0, 0);
  lcd.print(line0);
  lcd.setCursor(0, 1);
  lcd.print(line1);
  copyText(lcdLastLine0, sizeof(lcdLastLine0), line0);
  copyText(lcdLastLine1, sizeof(lcdLastLine1), line1);
}

void serviceClock(uint32_t now) {
  if (!reached(now, lastClockMs, CLOCK_MS)) return;
  lastClockMs = now;
  if (rtcOk) {
    DateTime dt = rtc.now();
    if (dt.year() >= 2024) {
      snprintf(timestampText, sizeof(timestampText), "%04d-%02d-%02d %02d:%02d:%02d",
               dt.year(), dt.month(), dt.day(), dt.hour(), dt.minute(), dt.second());
      return;
    }
    rtcOk = false;
    addEvent("RTC", "WARN", fusedLevel, "RTC time invalid - uptime fallback");
  }
  snprintf(timestampText, sizeof(timestampText), "T+%lus",
           (unsigned long)(now / 1000UL));
}

// ============================================================================
//  8. EVENT AND HISTORY LOGGING
// ============================================================================

const char* stateName(WarningState s) {
  switch (s) {
    case STATE_NORMAL: return "NORMAL";
    case STATE_CAUTION: return "CAUTION";
    case STATE_WARNING: return "WARNING";
    case STATE_DANGER: return "DANGER";
    case STATE_CRITICAL: return "CRITICAL";
    case STATE_SENSOR_FAILURE: return "SENSOR_FAILURE";
    default: return "UNKNOWN";
  }
}

const char* stateShort(WarningState s) {
  if (s == STATE_SENSOR_FAILURE) return "FAULT";
  return stateName(s);
}

const char* severityName(EventSeverity s) {
  switch (s) {
    case SEV_INFO: return "INFO";
    case SEV_WARN: return "WARN";
    case SEV_DANGER: return "DANGER";
    case SEV_CRITICAL: return "CRITICAL";
    case SEV_FAULT: return "FAULT";
    default: return "INFO";
  }
}

const char* severityForState(WarningState s) {
  switch (s) {
    case STATE_WARNING: return "WARN";
    case STATE_DANGER: return "DANGER";
    case STATE_CRITICAL: return "CRITICAL";
    case STATE_SENSOR_FAILURE: return "FAULT";
    default: return "INFO";
  }
}

int stateRank(WarningState s) {
  return (int)s;
}

static bool appendSdLine(const char* path, const char* line) {
  File f = SD.open(path, FILE_APPEND);
  if (!f) return false;
  f.println(line);
  f.close();
  return true;
}

void writeEventLog(const EventRecord& ev) {
  if (!sdReady || injectSdFault) return;

  char waterText[8];
  if (fusedValid) snprintf(waterText, sizeof(waterText), "%d", ev.water);
  else copyText(waterText, sizeof(waterText), "");

  char line[256];
  snprintf(line, sizeof(line), "21,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%s",
           ev.timestamp, ev.type, ev.severity, waterText, KOSHI_MODE_NAME,
           barrierClosed ? "CLOSED" : "OPEN",
           startupInterlock ? 1 : 0,
           recoveryStartMs != 0 ? 1 : 0,
           rapidRise ? 1 : 0,
           sensorMismatch ? 1 : 0,
           ev.description);

  // SD writes happen in the network task, never in the safety loop.
  if (storageQueue != nullptr) {
    StorageRecord rec;
    rec.kind = STORAGE_EVENT;
    copyText(rec.line, sizeof(rec.line), line);
    if (xQueueSend(storageQueue, &rec, 0) != pdTRUE) {
      Serial.println("[SD] storage queue full - event row dropped");
    }
    return;
  }

  if (!appendSdLine("/event_log.csv", line)) {
    sdReady = false;
    Serial.println("[SD] event log open failed - disabling SD until retry");
  }
}

void addEvent(const char* type, const char* severity, int water, const char* description) {
  EventRecord& ev = events[eventHead];
  copyText(ev.timestamp, sizeof(ev.timestamp), timestampText);
  copyText(ev.type, sizeof(ev.type), type);
  copyText(ev.severity, sizeof(ev.severity), severity);
  ev.water = water;
  copyText(ev.description, sizeof(ev.description), description);

  eventHead = (eventHead + 1) % EVENT_CAPACITY;
  if (eventCount < EVENT_CAPACITY) eventCount++;

  writeEventLog(ev);
  // Never publish MQTT from the safety loop. The network task drains this
  // bounded queue, so a broker outage cannot delay safety control.
  if (mqttConnected && eventPublishQueue != nullptr) {
    EventRecord copy = ev;
    xQueueSend(eventPublishQueue, &copy, 0);
  }

  Serial.print("[EVENT] ");
  Serial.print(ev.timestamp);
  Serial.print(" | ");
  Serial.print(ev.type);
  Serial.print(" | ");
  Serial.print(ev.severity);
  Serial.print(" | ");
  Serial.println(ev.description);
}

void writeSensorLog() {
  char waterText[8] = "";
  char potText[8] = "";
  char distText[8] = "";
  char ultraPctText[8] = "";
  char tempText[10] = "";
  char humText[10] = "";

  if (fusedValid) snprintf(waterText, sizeof(waterText), "%d", fusedLevel);
  if (waterValid) snprintf(potText, sizeof(potText), "%d", waterFiltered);
  if (ultraValid) {
    snprintf(distText, sizeof(distText), "%d", ultraDistanceCm);
    snprintf(ultraPctText, sizeof(ultraPctText), "%d", ultraPct);
  }
  if (dhtValid) {
    snprintf(tempText, sizeof(tempText), "%.1f", temperature);
    snprintf(humText, sizeof(humText), "%.1f", humidity);
  }

  if (sensorFailure) copyText(sensorHealthText, sizeof(sensorHealthText), "BOTH_FAULT");
  else if (!waterValid) copyText(sensorHealthText, sizeof(sensorHealthText), "WATER_FAULT");
  else if (!ultraValid) copyText(sensorHealthText, sizeof(sensorHealthText), "ULTRA_FAULT");
  else if (!dhtValid) copyText(sensorHealthText, sizeof(sensorHealthText), "DHT_FAULT");
  else if (degradedMode) copyText(sensorHealthText, sizeof(sensorHealthText), "DEGRADED");
  else copyText(sensorHealthText, sizeof(sensorHealthText), "OK");

  int recoveryRemaining = 0;
  if (barrierClosed && recoveryStartMs != 0) {
    uint32_t elapsed = millis() - recoveryStartMs;
    if (elapsed < RECOVERY_STABLE_MS) {
      recoveryRemaining = (int)((RECOVERY_STABLE_MS - elapsed + 999UL) / 1000UL);
    }
  }

  // 28 columns. Invalid measurements are EMPTY fields plus an explicit
  // validity column - never a fake zero.
  char line[320];
  snprintf(line, sizeof(line),
           "21,%s,%s,%d,%s,%d,%s,%s,%d,%d,1,%s,%s,%d,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%s,%s,%s,%lu",
           timestampText,
           waterText, fusedValid ? 1 : 0,
           potText, waterValid ? 1 : 0,
           distText, ultraPctText, ultraValid ? 1 : 0,
           rainPct,
           tempText, humText, dhtValid ? 1 : 0,
           lightPct, lightRaw,
           stateName(currentState),
           barrierClosed ? "CLOSED" : "OPEN",
           startupInterlock ? 1 : 0,
           recoveryStartMs != 0 ? 1 : 0,
           recoveryRemaining,
           rapidRise ? 1 : 0,
           sensorMismatch ? 1 : 0,
           sensorFailure ? 1 : 0,
           degradedMode ? 1 : 0,
           trustedSensor,
           KOSHI_MODE_NAME,
           sensorHealthText,
           (unsigned long)loopMaxUs);

  Serial.print("[DATA] ");
  Serial.println(line);

  if (!sdReady || injectSdFault) return;

  if (storageQueue != nullptr) {
    StorageRecord rec;
    rec.kind = STORAGE_SENSOR;
    copyText(rec.line, sizeof(rec.line), line);
    if (xQueueSend(storageQueue, &rec, 0) != pdTRUE) {
      Serial.println("[SD] storage queue full - sensor row dropped");
    }
    return;
  }

  if (!appendSdLine("/sensor_log.csv", line)) {
    sdReady = false;
    Serial.println("[SD] sensor log open failed - disabling SD until retry");
  }
}

void addHistorySample(uint32_t now) {
  HistorySample& sample = history[historyHead];
  sample.uptime = now / 1000UL;
  sample.water = fusedValid ? (int16_t)clampInt(fusedLevel, 0, 100) : -1;
  sample.ultrasonic = ultraValid ? (int16_t)clampInt(ultraPct, 0, 100) : -1;
  sample.rain = (int16_t)clampInt(rainPct, 0, 100);
  sample.warning = (uint8_t)currentState;
  historyHead = (historyHead + 1) % HISTORY_CAPACITY;
  if (historyCount < HISTORY_CAPACITY) historyCount++;
}

void serviceSDRetry(uint32_t now) {
  if (sdReady || injectSdFault) return;
  if (!reached(now, lastSdRetryMs, SD_RETRY_MS)) return;
  lastSdRetryMs = now;
  Serial.println("[SD] retrying card initialisation...");
  if (tryInitSD()) {
    sdReady = true;
    sdErrorReported = false;
    addEvent("SD", "INFO", fusedLevel, "microSD recovered - CSV logging resumed");
  }
}

// ============================================================================
//  9. WI-FI AND MQTT
// ============================================================================

bool mqttConfigured() {
  if (strlen(MQTT_HOST) == 0) return false;
  if (MQTT_TLS_REQUIRED && strlen(MQTT_CA_CERT) == 0) return false;
  return true;
}

void createSyncObjects() {
  stateMutex = xSemaphoreCreateMutex();
  commandQueue = xQueueCreate(8, sizeof(ControlCommand));
  netEventQueue = xQueueCreate(12, sizeof(NetEventMsg));
  eventPublishQueue = xQueueCreate(16, sizeof(EventRecord));
  storageQueue = xQueueCreate(16, sizeof(StorageRecord));
  if (!stateMutex || !commandQueue || !netEventQueue || !eventPublishQueue ||
      !storageQueue) {
    Serial.println("[RTOS] FATAL: synchronization objects could not be created");
  }
}

void initializeNetwork() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (strlen(WIFI_SSID) > 0) {
    WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);  // never blocks setup
    Serial.print("[WIFI] asynchronous connect to ");
    Serial.println(WIFI_SSID);
  } else {
    Serial.println("[WIFI] no credentials - local-only mode (safety unaffected)");
  }

  initializeWebServer();

  if (mqttConfigured()) {
    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(mqttCallback);
    mqtt.setBufferSize(2048);
    // 120 s keepalive tolerates Wokwi's slowed simulated clock; a physical
    // ESP32 runs in real time and pings every 120 s as well.
    mqtt.setKeepAlive(120);
    mqtt.setSocketTimeout(3);
#if KOSHI_BUILD_MODE == KOSHI_MODE_PHYSICAL
    mqttNet.setCACert(MQTT_CA_CERT);
#endif
    Serial.print("[MQTT] configured ");
    Serial.print(MQTT_HOST);
    Serial.print(":");
    Serial.print(MQTT_PORT);
    Serial.println(MQTT_TLS_REQUIRED ? " (TLS, certificate required)" : " (demo)");
  } else {
    Serial.println("[MQTT] disabled - no complete secure configuration");
  }
}

void networkTask(void* parameter) {
  (void)parameter;
  for (;;) {
    uint32_t now = millis();
    serviceWiFiNet(now);
    serviceMQTTNet(now);
    server.handleClient();
    drainEventPublishQueue();
    drainStorageQueue();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void queueNetEvent(const char* type, const char* severity, const char* description) {
  if (netEventQueue == nullptr) return;
  NetEventMsg msg;
  copyText(msg.type, sizeof(msg.type), type);
  copyText(msg.severity, sizeof(msg.severity), severity);
  copyText(msg.description, sizeof(msg.description), description);
  xQueueSend(netEventQueue, &msg, 0);
}

void processControlCommands() {
  if (commandQueue == nullptr) return;
  ControlCommand cmd;
  while (xQueueReceive(commandQueue, &cmd, 0) == pdTRUE) {
    if (cmd.type == CMD_REMOTE_ACK) handleAlarmAcknowledgment(true);
  }
}

void processNetEvents() {
  if (netEventQueue == nullptr) return;
  NetEventMsg msg;
  while (xQueueReceive(netEventQueue, &msg, 0) == pdTRUE) {
    addEvent(msg.type, msg.severity, fusedLevel, msg.description);
  }
}

void drainEventPublishQueue() {
  if (eventPublishQueue == nullptr || !mqttConnected) return;
  EventRecord ev;
  while (xQueueReceive(eventPublishQueue, &ev, 0) == pdTRUE) {
    publishMqttEvent(ev);
  }
}

void drainStorageQueue() {
  if (storageQueue == nullptr) return;
  StorageRecord rec;
  while (xQueueReceive(storageQueue, &rec, 0) == pdTRUE) {
    bool ready;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    ready = sdReady;
    xSemaphoreGive(stateMutex);
    if (!ready || injectSdFault) continue;

    const char* path = (rec.kind == STORAGE_EVENT) ? "/event_log.csv"
                                                   : "/sensor_log.csv";
    if (!appendSdLine(path, rec.line)) {
      xSemaphoreTake(stateMutex, portMAX_DELAY);
      sdReady = false;
      xSemaphoreGive(stateMutex);
      Serial.println("[SD] write failed in storage task - SD marked ERROR");
      while (xQueueReceive(storageQueue, &rec, 0) == pdTRUE) {
        // discard queued rows; safety monitoring continues
      }
      return;
    }
  }
}

void serviceWiFiNet(uint32_t now) {
  bool manualOff;
  bool reconnectRequest;
  xSemaphoreTake(stateMutex, portMAX_DELAY);
  manualOff = wifiManualOff;
  reconnectRequest = wifiReconnectRequested;
  wifiReconnectRequested = false;
  xSemaphoreGive(stateMutex);

  if (manualOff) {
    bool wasConnected;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    wasConnected = wifiConnected;
    wifiConnected = false;
    copyText(ipText, sizeof(ipText), "0.0.0.0");
    wifiRssi = 0;
    xSemaphoreGive(stateMutex);
    if (WiFi.status() == WL_CONNECTED) WiFi.disconnect(true);
    if (wasConnected) {
      queueNetEvent("WIFI", "WARN", "Wi-Fi disabled for bench test - local monitoring continues");
    }
    return;
  }

  if (reconnectRequest && strlen(WIFI_SSID) > 0) {
    WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
  }

  bool connected = (WiFi.status() == WL_CONNECTED);
  bool changed = false;
  xSemaphoreTake(stateMutex, portMAX_DELAY);
  changed = (connected != wifiConnected);
  wifiConnected = connected;
  if (connected) {
    copyText(ipText, sizeof(ipText), WiFi.localIP().toString().c_str());
    wifiRssi = WiFi.RSSI();
  } else {
    copyText(ipText, sizeof(ipText), "0.0.0.0");
    wifiRssi = 0;
  }
  xSemaphoreGive(stateMutex);

  if (changed) {
    if (connected) queueNetEvent("WIFI", "INFO", "Wi-Fi connected");
    else queueNetEvent("WIFI", "WARN", "Wi-Fi lost - local monitoring continues");
  }

  if (connected) {
    // Healthy link: reset the retry budget so a later outage gets a full
    // set of attempts.
    lastWifiRetryMs = now;
    if (changed) {
      Serial.print("[WIFI] connected ip=");
      Serial.print(ipText);
      Serial.print(" rssi=");
      Serial.println(wifiRssi);
    }
    return;
  }

  // Report each status transition once. A station that never associates
  // otherwise looks exactly like "no telemetry yet" from the outside.
  int statusCode = (int)WiFi.status();
  if (statusCode != lastWifiStatusCode) {
    lastWifiStatusCode = statusCode;
    wifiStateChanges++;
    Serial.print("[WIFI] status=");
    Serial.print(statusCode);
    Serial.println(" (0=idle 1=no_ssid 3=connected 4=connect_failed 5=connection_lost 6=disconnected)");
  }

  if (strlen(WIFI_SSID) == 0) return;

  // Only start a new association when the radio is idle or the previous
  // attempt has definitively failed. Calling WiFi.begin() while an
  // association is still in progress aborts it; Wokwi's gateway can take
  // several seconds to associate, so an unguarded retry can livelock.
  bool retryable = (statusCode == WL_NO_SSID_AVAIL || statusCode == WL_CONNECT_FAILED ||
                    statusCode == WL_CONNECTION_LOST || statusCode == WL_DISCONNECTED ||
                    statusCode == WL_IDLE_STATUS);
  if (!retryable || !reached(now, lastWifiRetryMs, WIFI_RETRY_MS)) return;

  lastWifiRetryMs = now;
  wifiConnectAttempts++;

  // A station that stays IDLE across several retries is wedged: reset the
  // interface instead of calling begin() forever.
  if (statusCode == WL_IDLE_STATUS && wifiConnectAttempts > 2) {
    wifiResetCount++;
    Serial.print("[WIFI] station idle - full reset #");
    Serial.println(wifiResetCount);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_STA);
  }

  Serial.print("[WIFI] begin attempt=");
  Serial.println(wifiConnectAttempts);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
}

static const char* skipJsonWhitespace(const char* p) {
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
  return p;
}

// Strict parser: the ONLY accepted command is exactly {"cmd":"ack"}.
// Substring matching, extra keys, wrong types and trailing data are rejected.
bool parseAckCommand(const char* text) {
  const char* p = skipJsonWhitespace(text);
  if (*p++ != '{') return false;
  p = skipJsonWhitespace(p);
  if (strncmp(p, "\"cmd\"", 5) != 0) return false;
  p += 5;
  p = skipJsonWhitespace(p);
  if (*p++ != ':') return false;
  p = skipJsonWhitespace(p);
  if (strncmp(p, "\"ack\"", 5) != 0) return false;
  p += 5;
  p = skipJsonWhitespace(p);
  if (*p++ != '}') return false;
  p = skipJsonWhitespace(p);
  return (*p == '\0');
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  static uint32_t lastRejectLogMs = 0;

  if (!REMOTE_ACK_ENABLED) {
    Serial.println("[MQTT] command ignored - remote control disabled");
    return;
  }
  if (strcmp(topic, MQTT_CMD_TOPIC) != 0) {
    Serial.println("[MQTT] command rejected - wrong topic");
    return;
  }
  if (length == 0 || length > MQTT_CMD_MAX_BYTES) {
    if (lastRejectLogMs == 0 || reached(millis(), lastRejectLogMs, 10000)) {
      lastRejectLogMs = millis();
      Serial.println("[MQTT] command rejected - empty or oversized payload");
    }
    return;
  }

  char command[MQTT_CMD_MAX_BYTES + 1];
  memcpy(command, payload, length);
  command[length] = '\0';

  if (!parseAckCommand(command)) {
    if (lastRejectLogMs == 0 || reached(millis(), lastRejectLogMs, 10000)) {
      lastRejectLogMs = millis();
      Serial.print("[MQTT] command rejected - expected {\"cmd\":\"ack\"}, got: ");
      Serial.println(command);
    }
    return;
  }

  ControlCommand cmd{CMD_REMOTE_ACK};
  if (commandQueue != nullptr && xQueueSend(commandQueue, &cmd, 0) == pdTRUE) {
    Serial.println("[MQTT] valid remote ACK queued for the safety loop");
  } else {
    Serial.println("[MQTT] command queue full - ACK dropped");
  }
}

void publishMqttStatus() {
  if (!mqtt.connected()) return;
  char payload[2048];
  buildStatusJson(payload, sizeof(payload));
  const uint16_t len = (uint16_t)strlen(payload);
  if (mqtt.publish(MQTT_TELEMETRY_TOPIC, payload)) {
    mqttPublishOk++;
    lastMqttPublishOkMs = millis();
    lastMqttPublishLen = len;
  } else {
    mqttPublishFail++;
    Serial.print("[MQTT] publish FAILED topic=");
    Serial.print(MQTT_TELEMETRY_TOPIC);
    Serial.print(" len=");
    Serial.print(len);
    Serial.print(" state=");
    Serial.println((int)mqtt.state());
  }
}

void publishMqttEvent(const EventRecord& ev) {
  if (!mqtt.connected()) return;
  char payload[320];
  snprintf(payload, sizeof(payload),
           "{\"source\":\"WOKWI_ESP32\",\"ts\":\"%s\",\"type\":\"%s\",\"severity\":\"%s\",\"water\":%d,\"desc\":\"%s\"}",
           ev.timestamp, ev.type, ev.severity, ev.water, ev.description);
  mqtt.publish(MQTT_EVENT_TOPIC, payload);
}

void serviceMQTTNet(uint32_t now) {
  bool wifiUp;
  xSemaphoreTake(stateMutex, portMAX_DELAY);
  wifiUp = wifiConnected;
  xSemaphoreGive(stateMutex);

  if (!mqttConfigured() || !wifiUp) {
    if (mqtt.connected()) mqtt.disconnect();
    bool wasConnected;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    wasConnected = mqttConnected;
    mqttConnected = false;
    xSemaphoreGive(stateMutex);
    if (wasConnected) {
      queueNetEvent("MQTT", "WARN", "MQTT disconnected - local monitoring continues");
    }
    return;
  }

  if (!mqtt.connected()) {
    bool wasConnected;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    wasConnected = mqttConnected;
    mqttConnected = false;
    xSemaphoreGive(stateMutex);
    if (wasConnected) queueNetEvent("MQTT", "WARN", "MQTT connection lost");

    if (lastMqttRetryMs != 0 && !reached(now, lastMqttRetryMs, MQTT_RETRY_MS)) return;
    if (lastMqttRetryMs != 0) mqttReconnectCount++;
    lastMqttRetryMs = now;

    // Board identity + a per-boot instance token. Two simulator windows (or
    // a device that reconnects before the broker expires the old session)
    // must never share a client ID: the broker then keeps kicking both
    // sessions and neither can publish. The chip prefix still identifies the
    // physical board; only the suffix changes per boot.
    uint16_t chip = (uint16_t)(ESP.getEfuseMac() & 0xFFFFULL);
    static const uint16_t bootToken = (uint16_t)(esp_random() & 0xFFFF);
    char clientId[40];
    snprintf(clientId, sizeof(clientId), "koshi-fg21-%04X-%04X", chip, bootToken);
    copyText(mqttClientId, sizeof(mqttClientId), clientId);
    Serial.print("[MQTT] connecting as ");
    Serial.print(clientId);
    Serial.print(" ... ");

    uint32_t connectStart = millis();
    bool ok;
    if (strlen(MQTT_USER) > 0) {
      ok = mqtt.connect(clientId, MQTT_USER, MQTT_PASS);
    } else {
      ok = mqtt.connect(clientId);
    }
    uint32_t connectMs = millis() - connectStart;
    netLastConnectMs = connectMs;
    if (connectMs > netMaxConnectMs) netMaxConnectMs = connectMs;
    netConnectAttempts++;

    if (ok) {
      xSemaphoreTake(stateMutex, portMAX_DELAY);
      mqttConnected = true;
      xSemaphoreGive(stateMutex);
      mqttErrorReported = false;
      if (REMOTE_ACK_ENABLED) mqtt.subscribe(MQTT_CMD_TOPIC);
      Serial.println("connected");
      Serial.print("[MQTT] publish topic=");
      Serial.print(MQTT_TELEMETRY_TOPIC);
      Serial.print(" interval=");
      Serial.print(MQTT_PUBLISH_MS);
      Serial.print("ms reconnects=");
      Serial.println(mqttReconnectCount);
      queueNetEvent("MQTT", "INFO", "MQTT live telemetry connected");
      publishMqttStatus();
      lastMqttPublishMs = now;
      lastMqttDiagMs = now;
    } else {
      netConnectFailures++;
      xSemaphoreTake(stateMutex, portMAX_DELAY);
      mqttConnected = false;
      xSemaphoreGive(stateMutex);
      Serial.print("failed, state=");
      Serial.println((int)mqtt.state());
      if (!mqttErrorReported) {
        mqttErrorReported = true;
        queueNetEvent("MQTT", "WARN", "MQTT broker unreachable - local monitoring unaffected");
      }
    }
    return;
  }

  mqtt.loop();
  if (reached(now, lastMqttPublishMs, MQTT_PUBLISH_MS)) {
    lastMqttPublishMs = now;
    publishMqttStatus();
  }

  // Periodic link diagnostic: proves the publish path is alive even when the
  // dashboard is not being watched. Prints no credentials.
  if (reached(now, lastMqttDiagMs, MQTT_DIAG_MS)) {
    lastMqttDiagMs = now;
    uint32_t okAge = lastMqttPublishOkMs == 0 ? 0 : (now - lastMqttPublishOkMs);
    Serial.print("[MQTT] diag client=");
    Serial.print(mqttClientId);
    Serial.print(" topic=");
    Serial.print(MQTT_TELEMETRY_TOPIC);
    Serial.print(" len=");
    Serial.print(lastMqttPublishLen);
    Serial.print(" ok=");
    Serial.print(mqttPublishOk);
    Serial.print(" fail=");
    Serial.print(mqttPublishFail);
    Serial.print(" reconnects=");
    Serial.print(mqttReconnectCount);
    Serial.print(" lastOkAge=");
    Serial.print(okAge);
    Serial.println("ms");
  }
}

// ============================================================================
//  10. JSON BUILDERS
// ============================================================================

extern const char DASHBOARD_HTML[] PROGMEM;

void buildStatusJson(char* out, size_t outSize) {
  if (stateMutex != nullptr) xSemaphoreTake(stateMutex, portMAX_DELAY);

  char tempText[12];
  char humText[12];
  char waterText[8];
  char potText[8];
  char ultraDistanceText[12];
  char ultraLevelText[12];
  char healthText[16];

  if (dhtValid) snprintf(tempText, sizeof(tempText), "%.1f", temperature);
  else copyText(tempText, sizeof(tempText), "null");
  if (dhtValid) snprintf(humText, sizeof(humText), "%.1f", humidity);
  else copyText(humText, sizeof(humText), "null");
  if (fusedValid) snprintf(waterText, sizeof(waterText), "%d", fusedLevel);
  else copyText(waterText, sizeof(waterText), "null");
  if (waterValid) snprintf(potText, sizeof(potText), "%d", waterFiltered);
  else copyText(potText, sizeof(potText), "null");
  if (ultraValid) snprintf(ultraDistanceText, sizeof(ultraDistanceText), "%d", ultraDistanceCm);
  else copyText(ultraDistanceText, sizeof(ultraDistanceText), "null");
  if (ultraValid) snprintf(ultraLevelText, sizeof(ultraLevelText), "%d", ultraPct);
  else copyText(ultraLevelText, sizeof(ultraLevelText), "null");

  if (sensorFailure) copyText(healthText, sizeof(healthText), "BOTH_FAULT");
  else if (!waterValid) copyText(healthText, sizeof(healthText), "WATER_FAULT");
  else if (!ultraValid) copyText(healthText, sizeof(healthText), "ULTRA_FAULT");
  else if (!dhtValid) copyText(healthText, sizeof(healthText), "DHT_FAULT");
  else if (degradedMode) copyText(healthText, sizeof(healthText), "DEGRADED");
  else copyText(healthText, sizeof(healthText), "OK");

  int recoveryRemaining = 0;
  if (barrierClosed && recoveryStartMs != 0) {
    uint32_t elapsed = millis() - recoveryStartMs;
    if (elapsed < RECOVERY_STABLE_MS) {
      recoveryRemaining = (int)((RECOVERY_STABLE_MS - elapsed + 999UL) / 1000UL);
    }
  }
  bool warningCombination = (currentState == STATE_WARNING) && rapidRise &&
                            (rainPct >= HEAVY_RAIN_PERCENT);

#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
  constexpr bool simSensors = true;
#else
  constexpr bool simSensors = false;
#endif
  const char* waterStatus = sensorStatusText(waterInitialised, waterValid, waterLastGoodMs,
                                             SENSOR_STALE_MS, simSensors);
  const char* ultraStatus = sensorStatusText(ultraInitialised, ultraValid, ultraLastGoodMs,
                                             SENSOR_STALE_MS, simSensors);
  const char* dhtStatus = sensorStatusText(dhtInitialised, dhtValid, dhtLastGoodMs,
                                           DHT_STALE_MS, simSensors);
  const char* rainStatus = sensorStatusText(rainInitialised, true, rainLastGoodMs,
                                            SENSOR_STALE_MS, simSensors);
  const char* lightStatus = sensorStatusText(lightInitialised, true, lightLastGoodMs,
                                             SENSOR_STALE_MS, simSensors);
  const char* sdStatus = injectSdFault ? "FAULT" : (sdReady ? "READY" : "ERROR");
  uint32_t avgLoopUs = (loopSamples > 0) ? (loopSumUs / loopSamples) : 0;

  snprintf(out, outSize,
           "{\"system\":\"%s\",\"version\":\"%s\",\"mode\":\"%s\",\"source\":\"%s\","
           "\"waterLevel\":%s,\"fusedValid\":%s,\"waterPotLevel\":%s,\"waterRaw\":%d,\"waterValid\":%s,"
           "\"ultrasonicDistance\":%s,\"ultrasonicWaterLevel\":%s,\"ultrasonicValid\":%s,"
           "\"rainfall\":%d,\"rainLabel\":\"%s\",\"temperature\":%s,\"humidity\":%s,\"dhtValid\":%s,"
           "\"lightLevel\":%d,\"lightRaw\":%d,\"lightLabel\":\"%s\","
           "\"warning\":\"%s\",\"rapidRise\":%s,\"riseRate\":%.1f,\"sensorMismatch\":%s,\"sensorFailure\":%s,"
           "\"levelSource\":\"%s\",\"degradedMode\":%s,\"trustedSensor\":\"%s\","
           "\"barrier\":\"%s\",\"barrierAngle\":%d,\"barrierReason\":\"%s\",\"startupInterlock\":%s,"
           "\"recoveryActive\":%s,\"recoveryRemaining\":%d,\"warningCombination\":%s,"
           "\"criticalReset\":%s,\"alarmMuted\":%s,"
           "\"sensorHealth\":\"%s\",\"waterSensorStatus\":\"%s\",\"ultrasonicStatus\":\"%s\",\"dhtStatus\":\"%s\","
           "\"rainStatus\":\"%s\",\"lightStatus\":\"%s\","
           "\"wifi\":\"%s\",\"ip\":\"%s\",\"rssi\":%d,\"sdCard\":\"%s\",\"rtc\":\"%s\",\"mqtt\":\"%s\","
           "\"remoteControl\":%s,\"remoteAckMode\":\"MUTE_ONLY\","
           "\"loopMaxUs\":%lu,\"loopAvgUs\":%lu,\"loopGapMaxUs\":%lu,"
           "\"ultraMaxMeasureUs\":%lu,\"ultraMaxCycleMs\":%lu,\"netMaxConnectMs\":%lu,"
           "\"netConnectAttempts\":%lu,\"netConnectFailures\":%lu,"
           "\"timestamp\":\"%s\",\"uptime\":%lu,\"injectedFault\":\"%s\"}",
           SYSTEM_NAME, FW_VERSION, KOSHI_MODE_NAME, KOSHI_RUNTIME_SOURCE,
           waterText, boolText(fusedValid), potText, waterRaw, boolText(waterValid),
           ultraDistanceText, ultraLevelText, boolText(ultraValid),
           rainPct, rainLabel, tempText, humText, boolText(dhtValid),
           lightPct, lightRaw, lightLabel,
           stateName(currentState), boolText(rapidRise), riseRatePerMin,
           boolText(sensorMismatch), boolText(sensorFailure),
           levelSource, boolText(degradedMode), trustedSensor,
           barrierClosed ? "CLOSED" : "OPEN", servoAngle, barrierReasonText,
           boolText(startupInterlock),
           boolText(recoveryStartMs != 0), recoveryRemaining, boolText(warningCombination),
           boolText(criticalResetRequired), boolText(alarmMuted),
           healthText, waterStatus, ultraStatus, dhtStatus, rainStatus, lightStatus,
           wifiConnected ? "CONNECTED" : "DISCONNECTED", ipText, wifiRssi,
           sdStatus, rtcOk ? "ONLINE" : "FAULT",
           mqttConnected ? "CONNECTED" : "DISCONNECTED",
           boolText(REMOTE_ACK_ENABLED),
           (unsigned long)loopMaxUs, (unsigned long)avgLoopUs, (unsigned long)loopGapMaxUs,
           (unsigned long)ultraMaxMeasureUs, (unsigned long)ultraMaxCycleMs,
           (unsigned long)netMaxConnectMs,
           (unsigned long)netConnectAttempts, (unsigned long)netConnectFailures,
           timestampText, (unsigned long)(millis() / 1000UL), injectedFaultLabel);

  if (stateMutex != nullptr) xSemaphoreGive(stateMutex);
}

void buildHistoryJson(String& out) {
  if (stateMutex != nullptr) xSemaphoreTake(stateMutex, portMAX_DELAY);
  out = "[";
  out.reserve((size_t)historyCount * 90 + 8);
  for (int i = 0; i < historyCount; i++) {
    int index = (historyHead - historyCount + i + HISTORY_CAPACITY) % HISTORY_CAPACITY;
    const HistorySample& s = history[index];
    char waterText[8];
    char ultraText[8];
    if (s.water < 0) copyText(waterText, sizeof(waterText), "null");
    else snprintf(waterText, sizeof(waterText), "%d", s.water);
    if (s.ultrasonic < 0) copyText(ultraText, sizeof(ultraText), "null");
    else snprintf(ultraText, sizeof(ultraText), "%d", s.ultrasonic);

    char item[110];
    snprintf(item, sizeof(item),
             "%s{\"up\":%lu,\"w\":%s,\"u\":%s,\"r\":%d,\"s\":\"%s\"}",
             (i == 0) ? "" : ",",
             (unsigned long)s.uptime, waterText, ultraText, s.rain,
             stateName((WarningState)s.warning));
    out += item;
  }
  out += "]";
  if (stateMutex != nullptr) xSemaphoreGive(stateMutex);
}

void buildEventsJson(String& out) {
  if (stateMutex != nullptr) xSemaphoreTake(stateMutex, portMAX_DELAY);
  out = "[";
  out.reserve((size_t)eventCount * 220 + 8);
  for (int i = 0; i < eventCount; i++) {
    int index = (eventHead - eventCount + i + EVENT_CAPACITY) % EVENT_CAPACITY;
    const EventRecord& ev = events[index];
    char item[300];
    snprintf(item, sizeof(item),
             "%s{\"ts\":\"%s\",\"type\":\"%s\",\"severity\":\"%s\",\"water\":%d,\"desc\":\"%s\"}",
             (i == 0) ? "" : ",",
             ev.timestamp, ev.type, ev.severity, ev.water, ev.description);
    out += item;
  }
  out += "]";
  if (stateMutex != nullptr) xSemaphoreGive(stateMutex);
}

const char* sensorStatusText(bool initialised, bool valid, uint32_t lastGoodMs,
                             uint32_t staleAfterMs, bool simulated) {
  if (!initialised) return "INITIALIZING";
  uint32_t now = millis();
  bool stale = (lastGoodMs != 0) && ((uint32_t)(now - lastGoodMs) > staleAfterMs);
  if (!valid) return stale ? "STALE" : "FAULT";
  if (stale) return "STALE";
  return simulated ? "SIMULATED" : "ONLINE";
}

void formatAge(char* out, size_t outSize, uint32_t lastGoodMs, bool initialised) {
  if (!initialised || lastGoodMs == 0) {
    copyText(out, outSize, "null");
    return;
  }
  snprintf(out, outSize, "%lu", (unsigned long)(millis() - lastGoodMs));
}

void buildHealthJson(char* out, size_t outSize) {
  if (stateMutex != nullptr) xSemaphoreTake(stateMutex, portMAX_DELAY);

#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
  constexpr bool simSensors = true;
#else
  constexpr bool simSensors = false;
#endif

  const char* waterStatus = sensorStatusText(waterInitialised, waterValid, waterLastGoodMs,
                                             SENSOR_STALE_MS, simSensors);
  const char* ultraStatus = sensorStatusText(ultraInitialised, ultraValid, ultraLastGoodMs,
                                             SENSOR_STALE_MS, simSensors);
  const char* dhtStatus = sensorStatusText(dhtInitialised, dhtValid, dhtLastGoodMs,
                                           DHT_STALE_MS, simSensors);
  const char* rainStatus = sensorStatusText(rainInitialised, true, rainLastGoodMs,
                                            SENSOR_STALE_MS, simSensors);
  const char* lightStatus = sensorStatusText(lightInitialised, true, lightLastGoodMs,
                                             SENSOR_STALE_MS, simSensors);
  const char* rtcStatus = rtcOk ? "ONLINE" : "FAULT";
  const char* sdStatus = injectSdFault ? "FAULT" : (sdReady ? "READY" : "ERROR");
  const char* wifiStatus = wifiConnected ? "CONNECTED" : "DISCONNECTED";
  const char* mqttStatus = mqttConnected ? "CONNECTED" : "DISCONNECTED";

  char waterAge[16], ultraAge[16], dhtAge[16], rainAge[16], lightAge[16];
  formatAge(waterAge, sizeof(waterAge), waterLastGoodMs, waterInitialised);
  formatAge(ultraAge, sizeof(ultraAge), ultraLastGoodMs, ultraInitialised);
  formatAge(dhtAge, sizeof(dhtAge), dhtLastGoodMs, dhtInitialised);
  formatAge(rainAge, sizeof(rainAge), rainLastGoodMs, rainInitialised);
  formatAge(lightAge, sizeof(lightAge), lightLastGoodMs, lightInitialised);

  snprintf(out, outSize,
           "{\"mode\":\"%s\",\"source\":\"%s\","
           "\"waterSensor\":{\"status\":\"%s\",\"source\":\"%s\",\"lastGoodAgeMs\":%s},"
           "\"ultrasonic\":{\"status\":\"%s\",\"source\":\"HC-SR04\",\"lastGoodAgeMs\":%s},"
           "\"rainSensor\":{\"status\":\"%s\",\"source\":\"%s\",\"lastGoodAgeMs\":%s},"
           "\"temperature\":{\"status\":\"%s\",\"lastGoodAgeMs\":%s},"
           "\"humidity\":{\"status\":\"%s\",\"lastGoodAgeMs\":%s},"
           "\"ldr\":{\"status\":\"%s\",\"source\":\"%s\",\"lastGoodAgeMs\":%s},"
           "\"rtc\":{\"status\":\"%s\"},\"sdCard\":{\"status\":\"%s\"},"
           "\"wifi\":{\"status\":\"%s\",\"rssi\":%d},"
           "\"mqtt\":{\"status\":\"%s\"},"
           "\"servo\":{\"status\":\"CONFIGURED\",\"feedback\":false},"
           "\"lcd\":{\"status\":\"CONFIGURED\",\"feedback\":false},"
           "\"remoteControl\":%s,\"remoteAckMode\":\"MUTE_ONLY\","
           "\"startupInterlock\":%s,\"degradedMode\":%s,\"trustedSensor\":\"%s\","
           "\"loopMaxUs\":%lu,\"loopGapMaxUs\":%lu,\"ultraMaxMeasureUs\":%lu}",
           KOSHI_MODE_NAME, KOSHI_RUNTIME_SOURCE,
           waterStatus, KOSHI_WATER_SOURCE, waterAge,
           ultraStatus, ultraAge,
           rainStatus, KOSHI_RAIN_SOURCE, rainAge,
           dhtStatus, dhtAge,
           dhtStatus, dhtAge,
           lightStatus, KOSHI_LIGHT_SOURCE, lightAge,
           rtcStatus, sdStatus, wifiStatus, wifiRssi, mqttStatus,
           boolText(REMOTE_ACK_ENABLED),
           boolText(startupInterlock), boolText(degradedMode), trustedSensor,
           (unsigned long)loopMaxUs, (unsigned long)loopGapMaxUs,
           (unsigned long)ultraMaxMeasureUs);

  if (stateMutex != nullptr) xSemaphoreGive(stateMutex);
}

// ============================================================================
//  11. HTTP SERVER AND API
// ============================================================================

void addCorsHeaders() {
#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
  // Documented demonstration configuration: the public Wokwi dashboard may
  // read telemetry and enqueue a MUTE-ONLY acknowledgment. No control can
  // open the barrier or clear the critical latch.
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  server.sendHeader("Access-Control-Max-Age", "86400");
#else
  // Physical hardware: same-origin only. No permissive CORS headers.
#endif
}

bool remoteAckAllowed() {
  return REMOTE_ACK_ENABLED;
}

bool httpAuthorized() {
#if KOSHI_BUILD_MODE == KOSHI_MODE_WOKWI
  return REMOTE_ACK_ENABLED;
#else
  if (!REMOTE_ACK_ENABLED || HTTP_CONTROL_TOKEN[0] == '\0') return false;
  if (!server.hasHeader("X-Koshi-Token")) return false;
  return strcmp(server.header("X-Koshi-Token").c_str(), HTTP_CONTROL_TOKEN) == 0;
#endif
}

void handleRoot() {
  addCorsHeaders();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html", DASHBOARD_HTML);
}

void handleApiStatus() {
  char payload[2048];
  buildStatusJson(payload, sizeof(payload));
  addCorsHeaders();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", payload);
}

void handleApiHistory() {
  String payload;
  buildHistoryJson(payload);
  addCorsHeaders();
  server.send(200, "application/json", payload);
}

void handleApiEvents() {
  String payload;
  buildEventsJson(payload);
  addCorsHeaders();
  server.send(200, "application/json", payload);
}

void handleApiHealth() {
  char payload[1280];
  buildHealthJson(payload, sizeof(payload));
  addCorsHeaders();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", payload);
}

void handleApiAck() {
  addCorsHeaders();
  if (!REMOTE_ACK_ENABLED) {
    server.send(403, "application/json",
                "{\"ok\":false,\"error\":\"remote acknowledgment disabled\"}");
    return;
  }
  if (!httpAuthorized()) {
    server.send(401, "application/json",
                "{\"ok\":false,\"error\":\"missing or invalid control token\"}");
    return;
  }

  bool queued = false;
  if (commandQueue != nullptr) {
    ControlCommand cmd{CMD_REMOTE_ACK};
    queued = (xQueueSend(commandQueue, &cmd, 0) == pdTRUE);
  }

  bool criticalReset;
  bool muted;
  WarningState warning;
  xSemaphoreTake(stateMutex, portMAX_DELAY);
  criticalReset = criticalResetRequired;
  muted = alarmMuted;
  warning = currentState;
  xSemaphoreGive(stateMutex);

  char payload[200];
  snprintf(payload, sizeof(payload),
           "{\"ok\":%s,\"queued\":%s,\"remoteAck\":\"MUTE_ONLY\",\"muted\":%s,"
           "\"criticalReset\":%s,\"warning\":\"%s\"}",
           boolText(queued), boolText(queued), boolText(muted),
           boolText(criticalReset), stateName(warning));
  server.send(queued ? 200 : 503, "application/json", payload);
}

void handleOptions() {
  addCorsHeaders();
  server.send(204, "text/plain", "");
}

void handleNotFound() {
  addCorsHeaders();
  server.send(404, "application/json", "{\"error\":\"not found\"}");
}

void initializeWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleApiStatus);
  server.on("/api/history", HTTP_GET, handleApiHistory);
  server.on("/api/events", HTTP_GET, handleApiEvents);
  server.on("/api/health", HTTP_GET, handleApiHealth);
  server.on("/api/ack", HTTP_POST, handleApiAck);

  server.on("/api/status", HTTP_OPTIONS, handleOptions);
  server.on("/api/history", HTTP_OPTIONS, handleOptions);
  server.on("/api/events", HTTP_OPTIONS, handleOptions);
  server.on("/api/health", HTTP_OPTIONS, handleOptions);
  server.on("/api/ack", HTTP_OPTIONS, handleOptions);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("[HTTP] dashboard server started on port 80");
}

// ============================================================================
//  12. SERIAL BENCH CONSOLE (demonstration / test only)
// ============================================================================

void printHelp() {
  Serial.println();
  Serial.println("--- KOSHI FLOODGUARD BENCH COMMANDS ---");
  Serial.println("  status              print current state");
  Serial.println("  metrics             safety-loop and network timing metrics");
  Serial.println("  ack                 LOCAL ACK (same as the physical button)");
  Serial.println("  ack remote          remote ACK (mute only; cannot clear critical reset)");
  Serial.println("  wifi off            simulate loss of Wi-Fi (local mode test)");
  Serial.println("  wifi on             restore Wi-Fi");
  Serial.println("  fault water on|off  inject/clear water-sensor fault");
  Serial.println("  fault ultra on|off  inject/clear ultrasonic fault");
  Serial.println("  fault dht on|off    inject/clear DHT fault");
  Serial.println("  fault sd on|off     inject/clear microSD write failure");
  Serial.println("  fault clear         clear all injected faults");
  Serial.println("  reboot              restart the ESP32 (startup-safety tests)");
  Serial.println("--------------------------------------");
}

void printStatusLine() {
  Serial.printf("[STATUS] state=%s water=%d%% fusedValid=%s pot=%d%% potValid=%s "
                "ultra=%d%% dist=%dcm ultraValid=%s rain=%d%% temp=%.1fC hum=%.1f%% "
                "light=%d barrier=%s startup=%s recovery=%s degraded=%s trusted=%s "
                "criticalReset=%s wifi=%s sd=%s mqtt=%s loopMaxUs=%lu faults=%s\n",
                stateName(currentState), fusedLevel, boolText(fusedValid),
                waterValid ? waterFiltered : -1, boolText(waterValid),
                ultraValid ? ultraPct : -1, ultraValid ? ultraDistanceCm : -1,
                boolText(ultraValid), rainPct, temperature, humidity, lightRaw,
                barrierClosed ? "CLOSED" : "OPEN",
                boolText(startupInterlock),
                recoveryStartMs != 0 ? "ACTIVE" : "IDLE",
                boolText(degradedMode), trustedSensor,
                boolText(criticalResetRequired),
                wifiConnected ? "CONNECTED" : "DISCONNECTED",
                injectSdFault ? "FAULT" : (sdReady ? "READY" : "ERROR"),
                mqttConnected ? "CONNECTED" : "DISCONNECTED",
                (unsigned long)loopMaxUs, injectedFaultLabel);
}

void printMetrics() {
  uint32_t avg = (loopSamples > 0) ? (loopSumUs / loopSamples) : 0;
  Serial.printf("[METRICS] loop samples=%lu max=%luus avg=%luus maxGap=%luus "
                "lockMaxWait=%luus ultraMaxMeasure=%luus ultraMaxCycle=%lums "
                "netConnects=%lu netFails=%lu netLastConnect=%lums netMaxConnect=%lums "
                "wifiAttempts=%lu wifiResets=%lu mqttReconnects=%lu pubOk=%lu pubFail=%lu\n",
                (unsigned long)loopSamples, (unsigned long)loopMaxUs,
                (unsigned long)avg, (unsigned long)loopGapMaxUs,
                (unsigned long)lockMaxWaitUs, (unsigned long)ultraMaxMeasureUs,
                (unsigned long)ultraMaxCycleMs,
                (unsigned long)netConnectAttempts, (unsigned long)netConnectFailures,
                (unsigned long)netLastConnectMs, (unsigned long)netMaxConnectMs,
                (unsigned long)wifiConnectAttempts, (unsigned long)wifiResetCount,
                (unsigned long)mqttReconnectCount,
                (unsigned long)mqttPublishOk, (unsigned long)mqttPublishFail);
}

void handleSerialCommand(char* cmd) {
  if (strcmp(cmd, "help") == 0) {
    printHelp();
  } else if (strcmp(cmd, "status") == 0) {
    printStatusLine();
  } else if (strcmp(cmd, "metrics") == 0) {
    printMetrics();
    printStatusLine();
  } else if (strcmp(cmd, "ack") == 0) {
    handleAlarmAcknowledgment(false);
  } else if (strcmp(cmd, "ack remote") == 0) {
    handleAlarmAcknowledgment(true);
  } else if (strcmp(cmd, "wifi off") == 0) {
    wifiManualOff = true;
    addEvent("TEST", "WARN", fusedLevel, "Bench test: Wi-Fi disabled");
    Serial.println("[TEST] Wi-Fi disable requested - local warnings continue");
  } else if (strcmp(cmd, "wifi on") == 0) {
    wifiManualOff = false;
    wifiReconnectRequested = true;
    addEvent("TEST", "INFO", fusedLevel, "Bench test: Wi-Fi re-enabled");
    Serial.println("[TEST] Wi-Fi reconnect requested");
  } else if (strcmp(cmd, "reboot") == 0) {
    addEvent("TEST", "WARN", fusedLevel, "Bench test: reboot requested");
    Serial.println("[TEST] rebooting - startup safety sequence will run");
    Serial.flush();
    delay(100);
    ESP.restart();
  } else if (strncmp(cmd, "fault", 5) == 0) {
    if (strstr(cmd, "clear") != NULL) {
      injectWaterFault = false;
      injectUltraFault = false;
      injectDhtFault = false;
      injectSdFault = false;
      injectedFaultLabel = "NONE";
      addEvent("TEST", "INFO", fusedLevel, "Bench test: all injected faults cleared");
      Serial.println("[TEST] all injected faults cleared");
      return;
    }
    bool turnOn = (strstr(cmd, " on") != NULL);
    bool turnOff = (strstr(cmd, " off") != NULL);
    if (!turnOn && !turnOff) {
      Serial.println("Use: fault water|ultra|dht|sd on|off");
      return;
    }
    if (strstr(cmd, "water") != NULL) {
      injectWaterFault = turnOn;
      addEvent("TEST", turnOn ? "WARN" : "INFO", fusedLevel,
               turnOn ? "Bench test: water sensor fault injected"
                      : "Bench test: water sensor fault cleared");
    } else if (strstr(cmd, "ultra") != NULL) {
      injectUltraFault = turnOn;
      addEvent("TEST", turnOn ? "WARN" : "INFO", fusedLevel,
               turnOn ? "Bench test: ultrasonic fault injected"
                      : "Bench test: ultrasonic fault cleared");
    } else if (strstr(cmd, "dht") != NULL) {
      injectDhtFault = turnOn;
      addEvent("TEST", turnOn ? "WARN" : "INFO", fusedLevel,
               turnOn ? "Bench test: DHT fault injected"
                      : "Bench test: DHT fault cleared");
    } else if (strstr(cmd, "sd") != NULL) {
      injectSdFault = turnOn;
      addEvent("SD", turnOn ? "FAULT" : "INFO", fusedLevel,
               turnOn ? "Bench test: microSD write failure injected"
                      : "Bench test: microSD write function restored");
    } else {
      Serial.println("Unknown fault target. Use water, ultra, dht or sd.");
      return;
    }
    if (injectWaterFault && injectUltraFault) injectedFaultLabel = "WATER+ULTRA";
    else if (injectWaterFault) injectedFaultLabel = "WATER";
    else if (injectUltraFault) injectedFaultLabel = "ULTRA";
    else if (injectDhtFault) injectedFaultLabel = "DHT";
    else if (injectSdFault) injectedFaultLabel = "SD";
    else injectedFaultLabel = "NONE";
    printStatusLine();
  } else {
    Serial.println("Unknown command. Type 'help'.");
  }
}

void serviceSerialConsole() {
  static char commandBuffer[48];
  static int commandLength = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (commandLength > 0) {
        commandBuffer[commandLength] = '\0';
        handleSerialCommand(commandBuffer);
        commandLength = 0;
      }
    } else if (commandLength < (int)sizeof(commandBuffer) - 1) {
      commandBuffer[commandLength++] = c;
    }
  }
}

// ============================================================================
//  13. SETUP AND LOOP
// ============================================================================

extern const char DASHBOARD_HTML[] PROGMEM;

void setup() {
  Serial.begin(115200);
  delay(300);
  bootMs = millis();

  Serial.println();
  Serial.println("==========================================================");
  Serial.println("  KOSHI FLOODGUARD 2.1");
  Serial.println("  Smart Flood Monitoring & Automatic Road Safety System");
  Serial.println("  DEMONSTRATION PROTOTYPE - NOT A CERTIFIED SYSTEM");
  Serial.println("  Startup: barrier CLOSED before sensors and network");
  Serial.println("==========================================================");

  // 1. Safety GPIOs first, including the barrier in the CLOSED position.
  initializePins();
  // 2. Local display / clock / storage / sensors. No network is touched here.
  initializeDisplay();
  initializeRTC();
  serviceClock(millis());
  initializeSD();
  initializeSensors();
  addEvent("BOOT", "INFO", 0,
           "Fail-safe startup: barrier closed; local sensors initialising");
  // 3. Synchronisation objects, then the asynchronous network task.
  createSyncObjects();
  initializeNetwork();

  Serial.print("[MQTT] topic ");
  Serial.println(MQTT_TOPIC_PREFIX);
  printHelp();
  printStatusLine();

  lastHistoryMs = millis();
  lastSensorLogMs = millis();
  updateLEDs(millis());
  updateBuzzer();
  updateLCD(true);

  // The network task starts LAST. Wi-Fi, MQTT and HTTP can never delay the
  // local safety initialisation above.
  BaseType_t taskOk = xTaskCreatePinnedToCore(
      networkTask, "koshi-net", NETWORK_TASK_STACK, nullptr, 1, nullptr, 0);
  if (taskOk != pdPASS) {
    Serial.println("[RTOS] network task creation FAILED - local safety continues");
  } else {
    Serial.println("[RTOS] network task started on core 0 (safety loop on core 1)");
  }
}

void loop() {
  uint32_t startUs = micros();
  uint32_t now = millis();

  if (loopLastStartUs != 0) {
    uint32_t gapUs = startUs - loopLastStartUs;
    if (gapUs > loopGapMaxUs) loopGapMaxUs = gapUs;
  }
  loopLastStartUs = startUs;

  bool locked = false;
  if (stateMutex != nullptr) {
    uint32_t waitStartUs = micros();
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    uint32_t waitedUs = micros() - waitStartUs;
    if (waitedUs > lockMaxWaitUs) lockMaxWaitUs = waitedUs;
    locked = true;
  }

  // Commands/events from the network task are applied here, in the safety
  // loop, never in the network task itself.
  processControlCommands();
  processNetEvents();
  serviceSerialConsole();

  serviceSensors(now);
  serviceButton(now);
  updateBarrierInterlocks();
  updateBarrierServo(now);
  updateLEDs(now);
  updateBuzzer();
  updateLCD(false);
  serviceClock(now);
  serviceSDRetry(now);

  if (reached(now, lastHistoryMs, HISTORY_MS)) {
    lastHistoryMs = now;
    addHistorySample(now);
  }
  if (reached(now, lastSensorLogMs, SENSOR_LOG_MS)) {
    lastSensorLogMs = now;
    writeSensorLog();
  }

  uint32_t durationUs = micros() - startUs;
  if (durationUs > loopMaxUs) loopMaxUs = durationUs;
  loopSumUs += durationUs;
  loopSamples++;

  if (locked) xSemaphoreGive(stateMutex);
  delay(2);  // yield to the idle task; network runs independently on core 0
}

// ============================================================================
//  14. ESP32-SERVED DASHBOARD (single-file, no CDN dependencies)
//      Live when opened through the Wokwi Private IoT Gateway:
//      http://localhost:9080/
// ============================================================================

const char DASHBOARD_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Koshi FloodGuard 2.1</title>
<style>
:root{
  --bg:#06101d; --panel:#0b1a2b; --panel2:#0e2136; --line:#18344f;
  --ink:#e9f3ff; --muted:#90a9c3; --cyan:#38bdf8; --green:#22c55e;
  --yellow:#f5b301; --red:#ff4d4d; --orange:#fb923c;
}
*{box-sizing:border-box}
html,body{margin:0;padding:0}
body{
  background:radial-gradient(1200px 600px at 15% -10%,#0c2a46 0%,var(--bg) 55%);
  color:var(--ink);font-family:ui-sans-serif,system-ui,"Segoe UI",Roboto,Arial,sans-serif;
  min-height:100vh;
}
header{
  display:flex;justify-content:space-between;align-items:center;gap:16px;flex-wrap:wrap;
  padding:18px 22px;border-bottom:1px solid var(--line);
  background:rgba(6,16,29,.82);position:sticky;top:0;z-index:5;backdrop-filter:blur(10px);
}
.brand{display:flex;align-items:center;gap:12px}
.logo{
  width:42px;height:42px;border-radius:12px;display:grid;place-items:center;
  background:linear-gradient(135deg,#0ea5e9,#22c55e);color:#04202f;font-weight:900;font-size:15px;
  box-shadow:0 8px 24px rgba(14,165,233,.25);
}
.brand h1{font-size:17px;margin:0;letter-spacing:.12em}
.brand p{margin:2px 0 0;color:var(--muted);font-size:11.5px}
.tags{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.tag{font-size:10px;font-weight:800;letter-spacing:.1em;padding:7px 10px;border-radius:999px}
.proto{background:rgba(245,179,1,.12);color:#ffd15c;border:1px solid rgba(245,179,1,.35)}
.live{background:rgba(34,197,94,.12);color:#73e79a;border:1px solid rgba(34,197,94,.35)}
.offline{background:rgba(255,77,77,.12);color:#ff9a9a;border:1px solid rgba(255,77,77,.35)}
main{max-width:1240px;margin:0 auto;padding:20px 22px 40px}
.panel{background:linear-gradient(180deg,var(--panel2),var(--panel));border:1px solid var(--line);border-radius:16px;padding:16px}
.eyebrow{font-size:10px;letter-spacing:.16em;color:var(--muted);font-weight:800;margin-bottom:8px}
.hero{display:grid;grid-template-columns:1.35fr .65fr;gap:16px;margin-bottom:16px}
.gaugeWrap{display:flex;gap:22px;align-items:center}
.tank{
  position:relative;width:92px;height:178px;border-radius:14px;overflow:hidden;
  border:2px solid #2a4a69;background:linear-gradient(180deg,#08192a,#06111d);
  flex:0 0 auto;
}
.fill{
  position:absolute;left:0;right:0;bottom:0;height:20%;
  background:linear-gradient(180deg,#38bdf8,#0284c7);transition:height .7s ease,background .4s ease;
}
.fill::after{content:"";position:absolute;left:0;right:0;top:-4px;height:8px;background:rgba(255,255,255,.25);border-radius:50%}
.tank::before{
  content:"";position:absolute;inset:0;z-index:2;pointer-events:none;
  background:repeating-linear-gradient(180deg,transparent 0 34px,rgba(255,255,255,.10) 34px 35px);
}
.waterBig{font-size:52px;font-weight:900;line-height:1;letter-spacing:-.03em}
.pill{display:inline-block;margin-top:10px;padding:7px 12px;border-radius:999px;font-size:12px;font-weight:900;letter-spacing:.08em}
.pill.normal{background:rgba(34,197,94,.15);color:#68e792;border:1px solid rgba(34,197,94,.4)}
.pill.caution,.pill.warning{background:rgba(245,179,1,.15);color:#ffd15c;border:1px solid rgba(245,179,1,.4)}
.pill.danger,.pill.critical,.pill.fault{background:rgba(255,77,77,.15);color:#ff9a9a;border:1px solid rgba(255,77,77,.4)}
.hint{color:var(--muted);font-size:12.5px;margin-top:9px;line-height:1.45}
.recovery{color:#ffd15c;font-size:12px;font-weight:700;margin-top:8px;min-height:16px}
.barrier{font-size:40px;font-weight:900;letter-spacing:.02em}
.barrier.open{color:var(--green)} .barrier.closed{color:var(--red)}
.sub{color:var(--muted);font-size:12px;margin-top:4px}
.alertRow{display:flex;gap:8px;flex-wrap:wrap;margin:14px 0}
.chip{font-size:10.5px;font-weight:800;letter-spacing:.06em;padding:6px 9px;border-radius:8px;border:1px solid var(--line);color:var(--muted)}
.chip.on{color:#ffd15c;border-color:rgba(245,179,1,.5);background:rgba(245,179,1,.10)}
.chip.fault{color:#ff9a9a;border-color:rgba(255,77,77,.5);background:rgba(255,77,77,.10)}
.ackRow{display:flex;gap:8px;flex-wrap:wrap;margin-top:12px}
button{
  border:0;border-radius:10px;padding:11px 14px;font-weight:900;font-size:11.5px;letter-spacing:.07em;
  cursor:pointer;background:linear-gradient(135deg,#0ea5e9,#22c55e);color:#041824;
}
button.ghost{background:transparent;color:var(--ink);border:1px solid var(--line)}
button:disabled{opacity:.55;cursor:wait}
.cards{display:grid;grid-template-columns:repeat(5,1fr);gap:12px;margin-bottom:16px}
.card{background:linear-gradient(180deg,var(--panel2),var(--panel));border:1px solid var(--line);border-radius:14px;padding:13px 14px;min-width:0}
.card .k{font-size:9.5px;letter-spacing:.14em;color:var(--muted);font-weight:800;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.card .v{font-size:23px;font-weight:900;margin-top:6px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.card .s{font-size:10.5px;color:var(--muted);margin-top:3px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.card.warn .v{color:var(--yellow)} .card.bad .v{color:var(--red)} .card.ok .v{color:var(--green)}
.chartPanel{margin-bottom:16px}
.panelHead{display:flex;justify-content:space-between;align-items:flex-start;gap:12px;flex-wrap:wrap;margin-bottom:8px}
.panelHead h2{margin:0;font-size:15px}
.legend{display:flex;gap:12px;color:var(--muted);font-size:10.5px;flex-wrap:wrap}
.dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:5px}
svg{width:100%;height:220px;display:block}
.twoCol{display:grid;grid-template-columns:1.15fr .85fr;gap:16px}
#events{list-style:none;margin:0;padding:0;max-height:310px;overflow:auto}
#events li{display:flex;justify-content:space-between;gap:10px;padding:9px 0;border-bottom:1px solid rgba(24,52,79,.65);font-size:12px}
#events li:last-child{border-bottom:0}
#events strong{font-size:10px;letter-spacing:.08em;margin-right:7px}
#events time{color:var(--muted);font-size:10px;white-space:nowrap}
.sev-INFO strong{color:var(--cyan)} .sev-WARN strong{color:var(--yellow)}
.sev-DANGER strong,.sev-CRITICAL strong,.sev-FAULT strong{color:var(--red)}
.health{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.hitem{display:flex;justify-content:space-between;gap:6px;background:#08182a;border:1px solid var(--line);border-radius:9px;padding:8px 9px;font-size:10.5px}
.hitem b{font-weight:800}
.hitem .ok{color:#6ee79a}.hitem .bad{color:#ff9a9a}.hitem .sim{color:#7dd3fc}
.meta{color:var(--muted);font-size:10.5px;margin-top:12px;line-height:1.6}
footer{text-align:center;color:#5f7893;font-size:10.5px;padding:0 20px 26px}
@media(max-width:1000px){.cards{grid-template-columns:repeat(3,1fr)}.hero{grid-template-columns:1fr}.twoCol{grid-template-columns:1fr}}
@media(max-width:640px){
  header{padding:14px}.brand h1{font-size:14px}.brand p{font-size:10px}
  main{padding:14px}
  .cards{grid-template-columns:repeat(2,1fr)}
  .waterBig{font-size:44px}.tank{height:150px}
  .gaugeWrap{gap:16px}
  .health{grid-template-columns:1fr}
  svg{height:170px}
}
</style>
</head>
<body>
<header>
  <div class="brand">
    <div class="logo">KF</div>
    <div><h1>KOSHI FLOODGUARD</h1><p>Smart Flood Monitoring &amp; Road Safety System</p></div>
  </div>
  <div class="tags">
    <span class="tag proto">DEMONSTRATION PROTOTYPE</span>
    <span class="tag live" id="source">LIVE ESP32</span>
  </div>
</header>

<main>
  <section class="hero">
    <div class="panel">
      <div class="eyebrow">WATER LEVEL — SAFETY READING</div>
      <div class="gaugeWrap">
        <div class="tank"><div class="fill" id="fill"></div></div>
        <div>
          <div class="waterBig" id="waterBig">--%</div>
          <div class="pill normal" id="statePill">NORMAL</div>
          <div class="hint" id="stateHint">Waiting for telemetry…</div>
          <div class="recovery" id="recovery"></div>
        </div>
      </div>
    </div>
    <div class="panel">
      <div class="eyebrow">ROAD SAFETY</div>
      <div class="barrier open" id="barrierBig">OPEN</div>
      <div class="sub">Servo barrier angle <b id="barrierAngle">15°</b></div>
      <div class="alertRow">
        <span class="chip" id="rapidChip">RAPID RISE</span>
        <span class="chip" id="mismatchChip">SENSOR CHECK</span>
      </div>
      <div class="alertRow" id="alertLine"></div>
      <div class="ackRow">
        <button id="ackBtn">ACKNOWLEDGE (MUTE ONLY)</button>
        <button class="ghost" id="refreshBtn">REFRESH</button>
      </div>
    </div>
  </section>

  <section class="cards">
    <div class="card" id="cardWater"><div class="k">FUSED WATER</div><div class="v">--</div><div class="s">pot + ultrasonic</div></div>
    <div class="card" id="cardUltra"><div class="k">ULTRASONIC</div><div class="v">--</div><div class="s">HC-SR04</div></div>
    <div class="card" id="cardRain"><div class="k">RAINFALL</div><div class="v">--</div><div class="s">context only</div></div>
    <div class="card" id="cardTemp"><div class="k">TEMPERATURE</div><div class="v">--</div><div class="s">DHT22</div></div>
    <div class="card" id="cardHum"><div class="k">HUMIDITY</div><div class="v">--</div><div class="s">DHT22</div></div>
    <div class="card" id="cardLight"><div class="k">AMBIENT LIGHT</div><div class="v">--</div><div class="s">photoresistor</div></div>
    <div class="card" id="cardWarn"><div class="k">WARNING STATE</div><div class="v">--</div><div class="s">water driven</div></div>
    <div class="card" id="cardBarrier"><div class="k">BARRIER</div><div class="v">--</div><div class="s">servo</div></div>
    <div class="card" id="cardWifi"><div class="k">WI-FI</div><div class="v">--</div><div class="s">Wokwi-GUEST</div></div>
    <div class="card" id="cardSd"><div class="k">MICROSD / RTC</div><div class="v">--</div><div class="s">data logging</div></div>
  </section>

  <section class="panel chartPanel">
    <div class="panelHead">
      <div><div class="eyebrow">ROLLING WINDOW</div><h2>Water &amp; rainfall trend</h2></div>
      <div class="legend">
        <span><i class="dot" style="background:#38bdf8"></i>Fused water</span>
        <span><i class="dot" style="background:#22c55e"></i>Ultrasonic</span>
        <span><i class="dot" style="background:#f5b301"></i>Rainfall</span>
      </div>
    </div>
    <svg id="chart" viewBox="0 0 720 220" preserveAspectRatio="none" aria-label="Water and rainfall chart">
      <line x1="30" y1="30" x2="710" y2="30" stroke="#18344f" stroke-width="1"/>
      <line x1="30" y1="110" x2="710" y2="110" stroke="#18344f" stroke-width="1"/>
      <line x1="30" y1="190" x2="710" y2="190" stroke="#18344f" stroke-width="1"/>
      <text x="2" y="34" fill="#90a9c3" font-size="10">100</text>
      <text x="8" y="114" fill="#90a9c3" font-size="10">50</text>
      <text x="14" y="194" fill="#90a9c3" font-size="10">0</text>
      <polyline id="lineWater" fill="none" stroke="#38bdf8" stroke-width="2.5" points=""/>
      <polyline id="lineUltra" fill="none" stroke="#22c55e" stroke-width="1.8" points="" opacity=".85"/>
      <polyline id="lineRain" fill="none" stroke="#f5b301" stroke-width="1.8" points="" opacity=".8"/>
    </svg>
  </section>

  <section class="twoCol">
    <div class="panel">
      <div class="panelHead"><div><div class="eyebrow">CHRONOLOGICAL</div><h2>Event history</h2></div></div>
      <ul id="events"></ul>
    </div>
    <div class="panel">
      <div class="panelHead"><div><div class="eyebrow">COMPONENT STATUS</div><h2>Sensor health</h2></div></div>
      <div class="health" id="health"></div>
      <div class="meta" id="meta"></div>
    </div>
  </section>
</main>

<footer>Koshi FloodGuard 2.1 — competition prototype for Nepal. Not a certified flood warning system.</footer>

<script>
const $ = id => document.getElementById(id);
const STATE_CLASS = {NORMAL:'normal',CAUTION:'caution',WARNING:'warning',DANGER:'danger',CRITICAL:'critical',SENSOR_FAILURE:'fault'};

async function getJson(path){
  const r = await fetch(path, {cache:'no-store'});
  if(!r.ok) throw new Error(path);
  return r.json();
}
function setSource(ok){
  const el = $('source');
  el.textContent = ok ? 'LIVE ESP32' : 'OFFLINE';
  el.className = 'tag ' + (ok ? 'live' : 'offline');
}
function setCard(id, value, sub, cls){
  const el = $(id);
  el.querySelector('.v').textContent = value;
  if(sub !== undefined) el.querySelector('.s').textContent = sub;
  el.className = 'card' + (cls ? ' ' + cls : '');
}
function renderStatus(s){
  const state = s.warning || 'NORMAL';
  const cls = STATE_CLASS[state] || 'normal';
  $('waterBig').textContent = (s.waterLevel === null || s.waterLevel === undefined)
    ? '--%' : s.waterLevel + '%';
  $('statePill').textContent = state.replace('_',' ');
  $('statePill').className = 'pill ' + cls;
  const fill = $('fill');
  fill.style.height = Math.max(0, Math.min(100, s.waterLevel || 0)) + '%';
  fill.style.background = (state === 'NORMAL') ? 'linear-gradient(180deg,#38bdf8,#0284c7)'
    : ((state === 'CAUTION' || state === 'WARNING') ? 'linear-gradient(180deg,#fbbf24,#d97706)'
    : 'linear-gradient(180deg,#fb7185,#b91c1c)');
  $('stateHint').textContent = 'Potentiometer ' + (s.waterPotLevel ?? '—') + '% · Ultrasonic ' +
    (s.ultrasonicWaterLevel ?? '—') + '% · source ' + (s.levelSource || '—');
  let rec = '';
  if(s.startupInterlock) rec = 'STARTUP INTERLOCK — barrier stays closed until checks pass.';
  else if(s.criticalReset) rec = 'CRITICAL RESET REQUIRED — press the LOCAL button when safe.';
  else if(s.recoveryRemaining > 0) rec = 'Recovery stable: ' + s.recoveryRemaining + ' s / 20 s';
  $('recovery').textContent = rec;

  $('barrierBig').textContent = s.barrier || '—';
  $('barrierBig').className = 'barrier ' + ((s.barrier === 'CLOSED') ? 'closed' : 'open');
  $('barrierAngle').textContent = (s.barrierAngle ?? '—') + '°';

  const remoteOk = s.remoteControl !== false;
  $('ackBtn').disabled = !remoteOk;
  if (!remoteOk) $('ackBtn').textContent = 'REMOTE ACK DISABLED';

  $('rapidChip').className = 'chip' + (s.rapidRise ? ' on' : '');
  $('mismatchChip').className = 'chip' + (s.sensorMismatch ? ' on' : '');
  const alerts = [];
  if(s.startupInterlock) alerts.push('STARTUP INTERLOCK');
  if(s.sensorFailure) alerts.push('SENSOR FAILURE');
  if(s.rapidRise) alerts.push('RAPID RISE ' + (s.riseRate ? '(' + s.riseRate.toFixed(1) + '%/min)' : ''));
  if(s.sensorMismatch) alerts.push('SENSOR CHECK');
  if(s.degradedMode) alerts.push('DEGRADED · ' + (s.trustedSensor || 'ONE SENSOR'));
  if(s.alarmMuted) alerts.push('ALARM MUTED');
  $('alertLine').innerHTML = alerts.map(a => '<span class="chip fault">' + a + '</span>').join('');

  setCard('cardWater', (s.waterLevel ?? '—') + '%', 'pot ' + (s.waterPotLevel ?? '—') + '%', (s.waterLevel >= 75) ? 'bad' : (s.waterLevel >= 35 ? 'warn' : 'ok'));
  setCard('cardUltra', s.ultrasonicValid ? (s.ultrasonicDistance + ' cm') : 'FAULT', s.ultrasonicValid ? (s.ultrasonicWaterLevel + '% parsed') : 'no echo', s.ultrasonicValid ? '' : 'bad');
  setCard('cardRain', (s.rainfall ?? '—') + '%', (s.rainLabel || '—') + ' · context only', (s.rainfall >= 70) ? 'warn' : '');
  setCard('cardTemp', (s.temperature ?? '—') + ' °C', s.dhtValid ? 'DHT22 online' : 'DHT22 fault', s.dhtValid ? '' : 'bad');
  setCard('cardHum', (s.humidity ?? '—') + '%', s.dhtValid ? 'relative humidity' : 'DHT22 fault', s.dhtValid ? '' : 'bad');
  setCard('cardLight', (s.lightLevel ?? '—') + '%', (s.lightLabel || '—') + ' · ' + (s.lightRaw ?? '—'), '');
  setCard('cardWarn', state.replace('_',' '), s.rapidRise ? 'rapid rise active' : 'water driven', (state === 'DANGER' || state === 'CRITICAL' || state === 'SENSOR_FAILURE') ? 'bad' : ((state === 'CAUTION' || state === 'WARNING') ? 'warn' : 'ok'));
  setCard('cardBarrier', s.barrier || '—', (s.barrierAngle ?? '—') + '° servo', (s.barrier === 'CLOSED') ? 'bad' : 'ok');
  setCard('cardWifi', s.wifi || '—', s.ip || '—', (s.wifi === 'CONNECTED') ? 'ok' : 'bad');
  setCard('cardSd', (s.sdCard || '—') + ' / ' + (s.rtc || '—'), 'MQTT ' + (s.mqtt || '—'), (s.sdCard !== 'READY') ? 'bad' : 'ok');
  $('meta').textContent = 'Timestamp ' + (s.timestamp || '—') + ' · uptime ' + (s.uptime ?? '—') + ' s · ' + (s.mode || 'SIMULATION');
}
function renderHistory(history){
  if(!Array.isArray(history) || history.length < 2) return;
  const n = history.length;
  const pointsFor = key => history.map((h,i) => {
    const x = 30 + (i * 680) / (n - 1);
    const v = Math.max(0, Math.min(100, Number(h[key]) || 0));
    const y = 190 - (v / 100) * 160;
    return x.toFixed(1) + ',' + y.toFixed(1);
  }).join(' ');
  $('lineWater').setAttribute('points', pointsFor('w'));
  $('lineUltra').setAttribute('points', pointsFor('u'));
  $('lineRain').setAttribute('points', pointsFor('r'));
}
function renderEvents(events){
  const list = $('events');
  list.textContent = '';
  if(!Array.isArray(events) || !events.length){
    const li = document.createElement('li');
    li.textContent = 'No events yet.';
    list.appendChild(li);
    return;
  }
  events.slice(-8).reverse().forEach(ev => {
    const li = document.createElement('li');
    li.className = 'sev-' + (ev.severity || 'INFO');
    const left = document.createElement('div');
    const strong = document.createElement('strong');
    strong.textContent = ev.type || 'EVENT';
    const span = document.createElement('span');
    span.textContent = ev.desc || '';
    left.appendChild(strong); left.appendChild(span);
    const time = document.createElement('time');
    time.textContent = ev.ts || '';
    li.appendChild(left); li.appendChild(time);
    list.appendChild(li);
  });
}
function renderHealth(health){
  const box = $('health');
  box.textContent = '';
  const entries = [
    ['Water', health.waterSensor], ['Ultrasonic', health.ultrasonic],
    ['Rain', health.rainSensor], ['Temp / Hum', health.temperature],
    ['RTC', health.rtc], ['microSD', health.sdCard],
    ['Wi-Fi', health.wifi], ['MQTT', health.mqtt]
  ];
  entries.forEach(([label, item]) => {
    const div = document.createElement('div');
    div.className = 'hitem';
    const b = document.createElement('b'); b.textContent = label;
    const status = document.createElement('span');
    const value = item ? item.status : 'UNKNOWN';
    status.textContent = value;
    status.className = (value === 'ONLINE' || value === 'READY' || value === 'CONNECTED') ? 'ok'
      : (value === 'SIMULATED' || value === 'CONFIGURED' || value === 'INITIALIZING') ? 'sim' : 'bad';
    div.appendChild(b); div.appendChild(status); box.appendChild(div);
  });
}
let ackBusy = false;
let controlToken = '';
try { controlToken = sessionStorage.getItem('kf2.controlToken') || ''; } catch(e) { /* storage optional */ }
async function postAck(){
  return fetch('/api/ack', {
    method:'POST',
    headers: controlToken ? {'X-Koshi-Token': controlToken} : {}
  });
}
$('ackBtn').addEventListener('click', async () => {
  if(ackBusy) return;
  ackBusy = true;
  const btn = $('ackBtn');
  const old = btn.textContent;
  btn.textContent = 'SENDING…';
  try{
    let res = await postAck();
    if(res.status === 401){
      const entered = prompt('Control token for physical acknowledgment:');
      if(entered){
        controlToken = entered;
        try { sessionStorage.setItem('kf2.controlToken', controlToken); } catch(e) { /* optional */ }
        res = await postAck();
      }
    }
    if(!res.ok) throw new Error('ACK rejected');
    btn.textContent = 'ACKNOWLEDGED';
    setTimeout(() => { btn.textContent = old; }, 1200);
    await refresh();
  }catch(err){
    btn.textContent = 'FAILED';
    setTimeout(() => { btn.textContent = old; }, 1200);
  }finally{ ackBusy = false; }
});
$('refreshBtn').addEventListener('click', refresh);

async function refresh(){
  try{
    const [status, history, events, health] = await Promise.all([
      getJson('/api/status'), getJson('/api/history'), getJson('/api/events'), getJson('/api/health')
    ]);
    renderStatus(status);
    renderHistory(history);
    renderEvents(events);
    renderHealth(health);
    setSource(true);
  }catch(err){
    setSource(false);
  }
}
refresh();
setInterval(refresh, 1500);
</script>
</body>
</html>
)HTML";

