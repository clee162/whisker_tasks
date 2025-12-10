/*
 * Test program for MPR121 capacitive touch sensor
 * Detects lick events during a 20-second sampling window and also controls a servo
 * Moves servo to start position
 */

#include <Wire.h>
#include <Adafruit_MPR121.h>
#include <Servo.h>

// You can have up to 4 on one i2c bus but one is enough for most cases.
Adafruit_MPR121 cap = Adafruit_MPR121();

// Last touch state
uint16_t lastTouchState = 0;

// servo
const int SERVO_PIN = 13;
const int SERVO_FAR = 1100;
const int SERVO_CLOSE = 1850;

Servo linServo;

void setup() {
  Serial.begin(9600);
  
  // Initialize MPR121
  if (!cap.begin(0x5A)) {
    Serial.println("MPR121 not found, check your connections");
    while (1);
  }
  
  Serial.println("MPR121 found!");
  
  // servo
  linServo.attach(SERVO_PIN);
  linServo.write(SERVO_FAR);

}

void loop() {
  // Get the current touch state
  uint16_t currentTouchState = cap.touched();
  
  linServo.write(SERVO_CLOSE);

  // Start the sampling window
  unsigned long samplingStartTime = millis();
  Serial.println("Lick start!");
  while (millis() - samplingStartTime < 20000) { // 20000 milliseconds = 20 seconds
    // Get the current touch state
    currentTouchState = cap.touched();
  
    // Check if any touch state has changed
    for (uint8_t i=0; i<12; i++) {
      // if it was touched and now isn't, or vice versa
      if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))) {
        if (currentTouchState & _BV(i)) {
          unsigned long timestamp = millis();
          Serial.print("Lick event detected at ");
          Serial.print(timestamp);
          Serial.println(" ms");
        }
      }
    }
  
    // Save the current state for the next loop iteration
    lastTouchState = currentTouchState;
  }

  linServo.write(SERVO_FAR);
  Serial.println("Delay start!");
  delay(5000);
}

