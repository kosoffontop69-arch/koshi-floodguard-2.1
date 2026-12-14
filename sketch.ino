/*
 * ============================================================================
 *  THE HYDROALERT 1.0
 *  Flood Monitoring & Automatic Road Safety System
 * ----------------------------------------------------------------------------
 *  Board      : Arduino Uno
 *  Simulation : Wokwi (https://wokwi.com/projects/483388908063301633)
 *  Libraries  : LiquidCrystal I2C, Servo
 *
 *  The system watches a road channel with two independent water-level
 *  methods. A rising level drives green / yellow / red warnings, a buzzer,
 *  and a servo road barrier. A photoresistor switches the streetlights on
 *  when it gets dark.
 *
 *  ULTRASONIC CALIBRATION (measured from 3d-design/THE_HYDROALERT.blend):
 *    HC-SR04 acoustic face  Z = 86.4 mm above the table
 *    Dry riverbed (0 %)     Z = 21.2 mm  -> EMPTY_GAP_MM = 65.2 mm
 *    Basin rim (100 %)      Z = 55.0 mm  -> FULL_GAP_MM  = 31.4 mm
 *    Water levels in the model: NORMAL 32.0 mm (~32 %), CAUTION 41.8 mm
 *    (~61 %), DANGER 48.9 mm (~82 %).  These are nominal CAD values: always
 *    verify the gap with a ruler on the physical build and update the two
 *    constants below (see docs/WIRING.md section 6).
 *
 *  IMPORTANT: This is a school demonstration prototype. It is not a
 *  certified flood-warning or road-safety system.
 * ============================================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo barrier;

// 1. Pin connections (do not change - matches Wokwi, wiring docs and 3D model)
const byte TRIG_PIN = 2, ECHO_PIN = 3;
const byte GREEN_LED = 5, YELLOW_LED = 6, RED_LED = 7;
const byte STREET_1 = 8, STREET_2 = 9;
const byte SERVO_PIN = 10, BUZZER_PIN = 11;
const byte WATER_PIN = A0, LDR_PIN = A1;

// 2. Ultrasonic calibration in millimetres (keeps fractional precision)
//    distance_mm = echo_duration_us * 0.1715  (speed of sound 343 m/s, round trip)
constexpr float ULTRASONIC_MM_PER_US = 0.1715f;
constexpr float EMPTY_GAP_MM = 65.2f;  // acoustic face -> dry riverbed  =   0 %
constexpr float FULL_GAP_MM  = 31.4f;  // acoustic face -> basin rim    = 100 %
constexpr float MIN_GAP_MM   = 20.0f;  // HC-SR04 minimum usable range (2 cm)
constexpr float MAX_GAP_MM   = EMPTY_GAP_MM + 30.0f;  // beyond dry + 3 cm -> FAULT

// 3. Adjustable settings (calibrate for your physical model)
const int WATER_DRY = 0, WATER_FULL = 1023;
const int CAUTION_LEVEL = 50, DANGER_LEVEL = 75;
const int REOPEN_LEVEL = 65;
const int DARK_ON = 700, LIGHT_OFF = 550;
const int OPEN_ANGLE = 0, CLOSED_ANGLE = 90;
const unsigned long SAMPLE_MS = 250, RECOVERY_MS = 5000;

// Calibration ranges must have a non-zero span, otherwise the scaling divides by zero.
static_assert(EMPTY_GAP_MM > FULL_GAP_MM, "EMPTY_GAP_MM must be greater than FULL_GAP_MM");
static_assert(FULL_GAP_MM >= MIN_GAP_MM, "FULL_GAP_MM is below the HC-SR04 minimum range");
static_assert(WATER_DRY != WATER_FULL, "WATER_DRY and WATER_FULL must differ");

// 4. System state
enum Risk { NORMAL, CAUTION, DANGER, FAULT };
Risk risk = FAULT;
bool gateClosed = true, streetlightsOn = false, recovering = false;
unsigned long lastSample = 0, safeSince = 0;
float waterLevel = 0.0f;   // higher of the two valid readings, 0..100 %
int waterPercent = 0;      // rounded value for the LCD and thresholds

// Convert the water probe ADC reading into a percentage (fractional).
float readWaterProbe() {
  long total = 0;
  for (byte i = 0; i < 4; i++) total += analogRead(WATER_PIN);

  float raw = total / 4.0f;
  float percent = (raw - WATER_DRY) * 100.0f / (WATER_FULL - WATER_DRY);
  return constrain(percent, 0.0f, 100.0f);
}

// Measure the air gap above the water and convert it to a percentage.
// Returns -1.0f for an invalid / out-of-range echo (produces FAULT).
float readUltrasonic() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000UL);
  if (duration == 0) return -1.0f;

  // Millimetre-precision air gap - never rounded to whole centimetres first.
  float gapMm = (float)duration * ULTRASONIC_MM_PER_US;
  if (gapMm < MIN_GAP_MM || gapMm > MAX_GAP_MM) return -1.0f;

  float percent = (EMPTY_GAP_MM - gapMm) * 100.0f
                  / (EMPTY_GAP_MM - FULL_GAP_MM);
  return constrain(percent, 0.0f, 100.0f);
}

// Move the barrier only when its position changes.
void setBarrier(bool closed) {
  if (closed == gateClosed) return;

  gateClosed = closed;
  barrier.write(closed ? CLOSED_ANGLE : OPEN_ANGLE);
}

// 5. Flood warning and automatic barrier logic
void updateFlood(float probe, float ultrasonic, unsigned long now) {
  // Keep the higher valid reading so a high level is not averaged away.
  waterLevel = max(probe, ultrasonic);
  waterPercent = (int)(waterLevel + 0.5f);

  if (ultrasonic < 0.0f) risk = FAULT;
  else if (waterPercent >= DANGER_LEVEL) risk = DANGER;
  else if (waterPercent >= CAUTION_LEVEL) risk = CAUTION;
  else risk = NORMAL;

  if (risk == FAULT || risk == DANGER) {
    setBarrier(true);
    recovering = false;
  } else if (gateClosed) {
    // Reopen only after 5 continuous seconds at a safe level.
    if (waterPercent <= REOPEN_LEVEL) {
      if (!recovering) {
        recovering = true;
        safeSince = now;
      } else if (now - safeSince >= RECOVERY_MS) {
        setBarrier(false);
        recovering = false;
      }
    } else recovering = false;
  }

  digitalWrite(GREEN_LED, risk == NORMAL);
  digitalWrite(YELLOW_LED, risk == CAUTION);
  digitalWrite(RED_LED, risk == DANGER || risk == FAULT);
}

// 6. Automatic streetlights (two thresholds prevent flicker near dusk)
void updateStreetlights() {
  int light = analogRead(LDR_PIN);

  if (light >= DARK_ON) streetlightsOn = true;
  else if (light <= LIGHT_OFF) streetlightsOn = false;

  digitalWrite(STREET_1, streetlightsOn);
  digitalWrite(STREET_2, streetlightsOn);
}

// 7. Different audible warnings
void updateBuzzer(unsigned long now) {
  int frequency = 0;

  if (risk == CAUTION && now % 2000UL < 150) frequency = 1000;
  if (risk == DANGER) frequency = 2000;
  if (risk == FAULT && now % 1000UL < 250) frequency = 1500;

  static int previous = -1;

  if (frequency != previous) {
    if (frequency) tone(BUZZER_PIN, frequency);
    else noTone(BUZZER_PIN);

    previous = frequency;
  }
}

// Print exactly 16 columns.
void printLine(byte row, const char* text) {
  lcd.setCursor(0, row);
  byte i = 0;

  while (i < 16 && text[i] != '\0') lcd.print(text[i++]);
  while (i++ < 16) lcd.print(' ');
}

// 8. LCD information
void updateLCD() {
  const char* name =
    risk == NORMAL ? "NORMAL" :
    risk == CAUTION ? "CAUTION" :
    risk == DANGER ? "DANGER" : "FAULT";

  char line[17];

  if (risk == FAULT) {
    printLine(0, "Ultrasonic fault");
  } else {
    snprintf(line, sizeof(line), "Water: %3d%%", waterPercent);
    printLine(0, line);
  }

  snprintf(line, sizeof(line), "%s | %s",
           name, gateClosed ? "CLOSED" : "OPEN");

  printLine(1, line);
}

// 9. Initialization
void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(WATER_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  pinMode(STREET_1, OUTPUT);
  pinMode(STREET_2, OUTPUT);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);

  // Start closed until the sensors confirm a safe water level.
  barrier.attach(SERVO_PIN);
  barrier.write(CLOSED_ANGLE);

  lcd.init();
  lcd.backlight();

  printLine(0, "HYDROALERT");
  printLine(1, "Starting...");
  delay(600);  // keep the startup message visible on the LCD

  lastSample = millis() - SAMPLE_MS;
}

// 10. Main loop
void loop() {
  unsigned long now = millis();

  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;

    float probe = readWaterProbe();
    float ultrasonic = readUltrasonic();

    updateFlood(probe, ultrasonic, now);
    updateStreetlights();
    updateLCD();

    Serial.print(F("Probe: "));
    Serial.print(probe, 1);

    Serial.print(F("% | Ultrasonic: "));
    Serial.print(ultrasonic, 1);

    Serial.print(F("% | Level: "));
    Serial.print(waterPercent);

    Serial.print(F("% | Gate: "));
    Serial.println(gateClosed ? F("CLOSED") : F("OPEN"));
  }

  updateBuzzer(millis());
}
