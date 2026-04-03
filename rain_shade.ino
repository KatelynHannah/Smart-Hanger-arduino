#include <Servo.h>

Servo myServo;

// Pin definitions
const int rainSensorPin = 2;
const int servoPin = 9;
const int buzzerPin = 6;

// RGB LED pins (Common Cathode)
const int redPin = 3;
const int greenPin = 4;
const int bluePin = 5;

// States
bool folded = false;        // Servo folded
bool finalState = false;    // Dry confirmed green state
unsigned long noRainStartTime = 0;  // Timer start
unsigned long accumulatedDryTime = 0; // Time dry before interruption
bool timerRunning = false;  // Is dry timer running

// 🎨 RGB LED control
void setColor(int r, int g, int b) {
  digitalWrite(redPin, r ? HIGH : LOW);
  digitalWrite(greenPin, g ? HIGH : LOW);
  digitalWrite(bluePin, b ? HIGH : LOW);
}

// 🔔 Continuous beep for rain
void continuousBeep5s() {
  digitalWrite(buzzerPin, HIGH);
  delay(5000);
  digitalWrite(buzzerPin, LOW);
}

// 🔔 Intermittent beep for dry-confirmed state
void intermittentBeep5s() {
  for (int i = 0; i < 5; i++) {
    digitalWrite(buzzerPin, HIGH);
    delay(300);
    digitalWrite(buzzerPin, LOW);
    delay(700);
  }
}

void setup() {
  pinMode(rainSensorPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);

  myServo.attach(servoPin);

  // INITIAL STATE
  myServo.write(0);         // Servo unfolded
  setColor(0, 0, 255);      // Blue LED
  digitalWrite(buzzerPin, LOW);

  Serial.begin(9600);
}

void loop() {
  int rainStatus = digitalRead(rainSensorPin);
  Serial.println(rainStatus);

  if (!finalState) {

    // 🌧 RAIN DETECTED
    if (rainStatus == LOW) {  // Use HIGH if sensor is active HIGH
      // Pause dry timer
      if (timerRunning) {
        accumulatedDryTime += millis() - noRainStartTime;
        timerRunning = false;
      }

      if (!folded) {
        myServo.write(90);      // Fold servo
        folded = true;
      }

      setColor(255, 0, 0);      // Red LED
      continuousBeep5s();
    }

    // ☀ NO RAIN
    else {
      // Resume or start timer
      if (!timerRunning) {
        noRainStartTime = millis();
        timerRunning = true;
      }

      // Servo unfolds while drying (<15s)
      if (folded) {
        myServo.write(0);
        folded = false;
      }

      // Calculate total dry time
      unsigned long totalDry = accumulatedDryTime + (millis() - noRainStartTime);

      if (totalDry < 15000) {
        setColor(0, 0, 255);    // Blue LED
      } else if (totalDry >= 15000 && !finalState) {
        myServo.write(90);      // Fold servo
        folded = true;

        setColor(0, 255, 0);    // Green LED
        intermittentBeep5s();

        finalState = true;      // Lock final state
      }
    }
  }

  // If final state reached → keep folded and green
  if (finalState) {
    myServo.write(90);
    setColor(0, 255, 0);
  }
}
