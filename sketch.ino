/*
 * ============================================================================
 *  THE HYDROALERT 1.0
 *  Flood Monitoring & Automatic Road Safety System
 * ----------------------------------------------------------------------------
 *  Board      : Arduino Uno
 *  Simulation : Wokwi (https://wokwi.com/projects/483382377614205953)
 *  Libraries  : LiquidCrystal I2C, Servo
 *
 *  The system watches a road channel with two independent water-level
 *  methods. A rising level drives green / yellow / red warnings, a buzzer,
 *  and a servo road barrier. A photoresistor switches the streetlights on
 *  when it gets dark.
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

// 1. Pin connections
const byte TRIG_PIN = 2, ECHO_PIN = 3;
const byte GREEN_LED = 5, YELLOW_LED = 6, RED_LED = 7;
const byte STREET_1 = 8, STREET_2 = 9;
const byte SERVO_PIN = 10, BUZZER_PIN = 11;
const byte WATER_PIN = A0, LDR_PIN = A1;

// 2. Adjustable settings (calibrate for your physical model)
const int EMPTY_CM = 20, FULL_CM = 4;
const int WATER_DRY = 0, WATER_FULL = 1023;
const int CAUTION_LEVEL = 50, DANGER_LEVEL = 75;
const int REOPEN_LEVEL = 65;
const int DARK_ON = 700, LIGHT_OFF = 550;
const int OPEN_ANGLE = 0, CLOSED_ANGLE = 90;
const unsigned long SAMPLE_MS = 250, RECOVERY_MS = 5000;

// Calibration ranges must have a non-zero span, otherwise map() divides by zero.
static_assert(EMPTY_CM != FULL_CM, "EMPTY_CM and FULL_CM must differ");
static_assert(WATER_DRY != WATER_FULL, "WATER_DRY and WATER_FULL must differ");

// 3. System state
enum Risk { NORMAL, CAUTION, DANGER, FAULT };
Risk risk = FAULT;
bool gateClosed = true, streetlightsOn = false, recovering = false;
unsigned long lastSample = 0, safeSince = 0;
int waterPercent = 0;

// Convert the water probe ADC reading into a percentage.
int readWaterProbe() {
  int total = 0;
  for (byte i = 0; i < 4; i++) total += analogRead(WATER_PIN);
  return constrain(map(total / 4, WATER_DRY, WATER_FULL, 0, 100), 0, 100);
}

// Measure the air gap above the water. Return -1 for an invalid reading.
int readUltrasonic() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000UL);
  if (duration == 0) return -1;

  int distance = (duration + 29) / 58;  // rounded distance in cm
  if (distance < 2 || distance > EMPTY_CM + 3) return -1;

  return constrain(map(distance, EMPTY_CM, FULL_CM, 0, 100), 0, 100);
}

// Move the barrier only when its position changes.
void setBarrier(bool closed) {
  if (closed == gateClosed) return;

  gateClosed = closed;
  barrier.write(closed ? CLOSED_ANGLE : OPEN_ANGLE);
}

// 4. Flood warning and automatic barrier logic
void updateFlood(int probe, int ultrasonic, unsigned long now) {
  // Keep the higher valid reading so a high level is not averaged away.
  waterPercent = max(probe, ultrasonic);

  if (ultrasonic < 0) risk = FAULT;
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

// 5. Automatic streetlights (two thresholds prevent flicker near dusk)
void updateStreetlights() {
  int light = analogRead(LDR_PIN);

  if (light >= DARK_ON) streetlightsOn = true;
  else if (light <= LIGHT_OFF) streetlightsOn = false;

  digitalWrite(STREET_1, streetlightsOn);
  digitalWrite(STREET_2, streetlightsOn);
}

// 6. Different audible warnings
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

// 7. LCD information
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

// 8. Initialization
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

// 9. Main loop
void loop() {
  unsigned long now = millis();

  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;

    int probe = readWaterProbe();
    int ultrasonic = readUltrasonic();

    updateFlood(probe, ultrasonic, now);
    updateStreetlights();
    updateLCD();

    Serial.print(F("Probe: "));
    Serial.print(probe);

    Serial.print(F("% | Ultrasonic: "));
    Serial.print(ultrasonic);

    Serial.print(F("% | Gate: "));
    Serial.println(gateClosed ? F("CLOSED") : F("OPEN"));
  }

  updateBuzzer(millis());
}
