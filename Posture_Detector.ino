#include <Wire.h>
#include <math.h>

// Pin configuration
#define MPU_ADDR 0x68
#define SDA_PIN 21
#define SCL_PIN 22
#define BUZZER 27
#define BUTTON 32
#define BLUE_LED 2

// Posture detection parameters
#define THRESHOLD 15.0
#define ALERT_DELAY 3000

float refX, refY, refZ;

bool calibrated = false;
bool bending = false;
bool alertState = false;
bool lastButton = HIGH;

unsigned long bendStart = 0;
unsigned long lastBlink = 0;

// Initialize MPU6050
void initializeMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission();
}

// Read accelerometer values
bool readMPU(float &x, float &y, float &z) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  Wire.requestFrom(MPU_ADDR, 6, true);

  if (Wire.available() < 6) {
    return false;
  }

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();

  x = ax / 16384.0;
  y = ay / 16384.0;
  z = az / 16384.0;

  return true;
}

// Buzzer function
void beep(int duration) {
  tone(BUZZER, 2000);
  delay(duration);
  noTone(BUZZER);
  digitalWrite(BUZZER, HIGH);
}

// Stop posture alert
void stopAlert() {
  noTone(BUZZER);
  digitalWrite(BUZZER, HIGH);
  alertState = false;
}

// Calibration function
void calibrate() {
  calibrated = false;
  bending = false;
  stopAlert();

  float sumX = 0;
  float sumY = 0;
  float sumZ = 0;

  Serial.println("Calibration started...");
  Serial.println("Sit straight and remain still.");

  for (int i = 0; i < 100; i++) {
    float x, y, z;

    if (!readMPU(x, y, z)) {
      Serial.println("Calibration failed!");
      digitalWrite(BLUE_LED, LOW);
      return;
    }

    sumX += x;
    sumY += y;
    sumZ += z;

    digitalWrite(BLUE_LED, (i / 5) % 2);

    delay(30);
  }

  float magnitude = sqrt(
    sumX * sumX +
    sumY * sumY +
    sumZ * sumZ
  );

  if (magnitude < 80 || magnitude > 120) {
    Serial.println("Invalid calibration. Try again.");
    return;
  }

  // Normalize reference vector
  refX = sumX / magnitude;
  refY = sumY / magnitude;
  refZ = sumZ / magnitude;

  calibrated = true;

  digitalWrite(BLUE_LED, HIGH);

  // Two confirmation beeps
  beep(150);
  delay(150);
  beep(150);

  Serial.println("Calibration successful!");
  Serial.println("Posture monitoring started.");
}

// Setup
void setup() {
  Serial.begin(115200);

  pinMode(BUZZER, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(BLUE_LED, OUTPUT);

  digitalWrite(BUZZER, HIGH);
  digitalWrite(BLUE_LED, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);

  initializeMPU();

  delay(500);

  beep(200);

  Serial.println("Smart Wearable Posture Detection System");
  Serial.println("Press button to calibrate.");
}

// Main loop
void loop() {

  // Check calibration button
  bool buttonState = digitalRead(BUTTON);

  if (lastButton == HIGH && buttonState == LOW) {
    delay(50);

    if (digitalRead(BUTTON) == LOW) {
      calibrate();
    }
  }

  lastButton = buttonState;

  // Wait for calibration
  if (!calibrated) {

    stopAlert();

    digitalWrite(
      BLUE_LED,
      (millis() / 500) % 2
    );

    delay(50);
    return;
  }

  float x, y, z;

  // Read current acceleration
  if (!readMPU(x, y, z)) {
    Serial.println("MPU6050 sensor error!");

    calibrated = false;
    bending = false;

    stopAlert();

    for (int i = 0; i < 3; i++) {
      beep(100);
      delay(100);
    }

    return;
  }

  // Calculate magnitude
  float magnitude = sqrt(
    x * x + y * y + z * z
  );

  if (magnitude < 0.01) {
    return;
  }

  // Normalize current vector
  x /= magnitude;
  y /= magnitude;
  z /= magnitude;

  // Calculate dot product
  float dot =
    x * refX +
    y * refY +
    z * refZ;

  dot = constrain(dot, -1.0, 1.0);

  // Calculate angular deviation
  float angle = acos(dot) * 180.0 / PI;

  Serial.print("Tilt Angle: ");
  Serial.print(angle, 2);
  Serial.print(" degrees | ");

  // Detect incorrect posture
  if (angle > THRESHOLD) {

    if (!bending) {
      bending = true;
      bendStart = millis();
    }

    // Check continuous bending duration
    if (millis() - bendStart >= ALERT_DELAY) {

      Serial.println("POOR POSTURE!");

      // Intermittent buzzer and LED alert
      if (millis() - lastBlink >= 500) {

        lastBlink = millis();
        alertState = !alertState;

        digitalWrite(BLUE_LED, alertState);

        if (alertState) {
          tone(BUZZER, 2000);
        } else {
          noTone(BUZZER);
          digitalWrite(BUZZER, HIGH);
        }
      }

    } else {

      Serial.println("BENDING - Waiting");

      stopAlert();
      digitalWrite(BLUE_LED, HIGH);
    }

  } else {

    // Correct posture
    bending = false;

    stopAlert();

    digitalWrite(BLUE_LED, HIGH);

    Serial.println("GOOD POSTURE");
  }

  delay(100);
}
