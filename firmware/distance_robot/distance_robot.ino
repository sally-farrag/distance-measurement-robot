/*
  Distance Measurement Robot - ultrasonic scanning and autonomous navigation

  A servo sweeps an HC-SR04 ultrasonic sensor across the front of the robot,
  measuring the distance to whatever is ahead at each angle. The robot drives
  forward while the path is clear and turns toward the direction with the most
  room when it is not.

  Only the Servo library is used, and that ships with the Arduino IDE.

  Hardware: Arduino Uno, HC-SR04, SG90 servo, L298N motor driver, two DC
  motors, chassis. See WIRING.md. This cannot run without the physical robot.
*/

#include <Servo.h>

// ---------------------------------------------------------------- settings
const int SAFE_CM = 30;          // closer than this counts as blocked
const int SCAN_STEP_DEG = 20;    // angular resolution of the sweep
const int SCAN_MIN_DEG = 20;
const int SCAN_MAX_DEG = 160;
const int SERVO_SETTLE_MS = 120; // time for the servo to stop wobbling
const unsigned long TELEMETRY_MS = 500;

// ------------------------------------------------------------------- pins
const uint8_t PIN_TRIG = 7;
const uint8_t PIN_ECHO = 8;
const uint8_t PIN_SERVO = 9;
const uint8_t PIN_LED = 13;

const uint8_t PIN_MOTOR_LEFT_FWD = 12;
const uint8_t PIN_MOTOR_LEFT_BACK = A1;
const uint8_t PIN_MOTOR_RIGHT_FWD = A2;
const uint8_t PIN_MOTOR_RIGHT_BACK = A3;

Servo scanServo;

const int SCAN_POINTS = (SCAN_MAX_DEG - SCAN_MIN_DEG) / SCAN_STEP_DEG + 1;
int distances[SCAN_POINTS];
int angles[SCAN_POINTS];
unsigned long lastTelemetry = 0;

// ------------------------------------------------------------- ultrasonic
// One reading in centimetres, or -1 when no echo came back.
int readDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long duration = pulseIn(PIN_ECHO, HIGH, 30000UL);
  if (duration == 0) {
    return -1;
  }
  return (int)(duration / 58UL);
}

// Three readings, take the middle one: a single bad echo should not steer.
int readDistanceMedianCm() {
  int samples[3];
  for (int i = 0; i < 3; i++) {
    samples[i] = readDistanceCm();
    delay(12);
  }
  // Insertion sort of three values.
  for (int i = 1; i < 3; i++) {
    int key = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > key) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = key;
  }
  return samples[1];
}

// ------------------------------------------------------------------ scan
void scanEnvironment() {
  for (int i = 0; i < SCAN_POINTS; i++) {
    int angle = SCAN_MIN_DEG + i * SCAN_STEP_DEG;
    angles[i] = angle;
    scanServo.write(angle);
    delay(SERVO_SETTLE_MS);
    distances[i] = readDistanceMedianCm();
  }
  scanServo.write(90);  // look straight ahead again
  delay(SERVO_SETTLE_MS);
}

// Distance straight ahead, from the middle of the last sweep.
int distanceAhead() {
  int middle = SCAN_POINTS / 2;
  return distances[middle];
}

// Angle of the clearest direction. -1 values (no echo) count as far away.
int bestDirection() {
  int bestIndex = SCAN_POINTS / 2;
  int bestValue = -1;
  for (int i = 0; i < SCAN_POINTS; i++) {
    int value = (distances[i] < 0) ? 400 : distances[i];
    if (value > bestValue) {
      bestValue = value;
      bestIndex = i;
    }
  }
  return angles[bestIndex];
}

// --------------------------------------------------------------- movement
void stopMotors() {
  digitalWrite(PIN_MOTOR_LEFT_FWD, LOW);
  digitalWrite(PIN_MOTOR_LEFT_BACK, LOW);
  digitalWrite(PIN_MOTOR_RIGHT_FWD, LOW);
  digitalWrite(PIN_MOTOR_RIGHT_BACK, LOW);
}

void driveForward() {
  digitalWrite(PIN_MOTOR_LEFT_FWD, HIGH);
  digitalWrite(PIN_MOTOR_LEFT_BACK, LOW);
  digitalWrite(PIN_MOTOR_RIGHT_FWD, HIGH);
  digitalWrite(PIN_MOTOR_RIGHT_BACK, LOW);
}

void turnLeft() {
  digitalWrite(PIN_MOTOR_LEFT_FWD, LOW);
  digitalWrite(PIN_MOTOR_LEFT_BACK, HIGH);
  digitalWrite(PIN_MOTOR_RIGHT_FWD, HIGH);
  digitalWrite(PIN_MOTOR_RIGHT_BACK, LOW);
}

void turnRight() {
  digitalWrite(PIN_MOTOR_LEFT_FWD, HIGH);
  digitalWrite(PIN_MOTOR_LEFT_BACK, LOW);
  digitalWrite(PIN_MOTOR_RIGHT_FWD, LOW);
  digitalWrite(PIN_MOTOR_RIGHT_BACK, HIGH);
}

void turnTo(int angle) {
  // Crude proportional turn: further from centre means a longer pulse.
  int offset = angle - 90;
  int durationMs = 150 + abs(offset) * 4;
  if (offset < 0) {
    turnLeft();
  } else {
    turnRight();
  }
  delay(durationMs);
  stopMotors();
}

// ------------------------------------------------------------- telemetry
void printScan() {
  Serial.println(F("angle_cm:"));
  for (int i = 0; i < SCAN_POINTS; i++) {
    Serial.print(F("  "));
    Serial.print(angles[i]);
    Serial.print(F(" deg : "));
    if (distances[i] < 0) {
      Serial.println(F("no echo"));
    } else {
      Serial.print(distances[i]);
      Serial.println(F(" cm"));
    }
  }
}

// ------------------------------------------------------------------ setup
void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_MOTOR_LEFT_FWD, OUTPUT);
  pinMode(PIN_MOTOR_LEFT_BACK, OUTPUT);
  pinMode(PIN_MOTOR_RIGHT_FWD, OUTPUT);
  pinMode(PIN_MOTOR_RIGHT_BACK, OUTPUT);
  stopMotors();

  scanServo.attach(PIN_SERVO);
  scanServo.write(90);
  delay(300);
  Serial.println(F("distance measurement robot ready"));
}

// ------------------------------------------------------------------- loop
void loop() {
  scanEnvironment();

  int ahead = distanceAhead();
  Serial.print(F("ahead: "));
  if (ahead < 0) {
    Serial.println(F("no echo"));
  } else {
    Serial.print(ahead);
    Serial.println(F(" cm"));
  }

  if (ahead < 0 || ahead >= SAFE_CM) {
    digitalWrite(PIN_LED, LOW);
    driveForward();
    delay(400);
    stopMotors();
    return;
  }

  // Blocked: pick the roomiest direction and turn toward it.
  digitalWrite(PIN_LED, HIGH);
  int best = bestDirection();
  Serial.print(F("blocked, clearest direction: "));
  Serial.print(best);
  Serial.println(F(" deg"));
  turnTo(best);

  unsigned long now = millis();
  if (now - lastTelemetry > TELEMETRY_MS) {
    lastTelemetry = now;
    printScan();
  }
}
