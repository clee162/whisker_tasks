#include <Servo.h>
#include <Wire.h>
#include <Adafruit_MPR121.h>


// define constants for pins
// light
const int HOUSE_LIGHT_PIN = 3;
// stepper
const int STEP_ENABLE = 7;
const int STEP_PIN = 6;
const int STEP_DIR_PIN = 8;
const int STEP_MICROSTEPS = 8;
const int STEP_HALFDELAY_US = 4000;
// servo
const int SERVO_PIN = 13;
const int SERVO_FAR = 1000;
const int SERVO_CLOSE = 1600;
// reward
const int R_REWARD_PIN = 4;
const int SOLENOID_TIME = 30;
// pressor
Adafruit_MPR121 cap = Adafruit_MPR121();


String currentTexture = "CS-"; // CS- texture

// Last touch state
uint16_t lastTouchState = 0;
//int trialStartTime = 0;

// class to use Servo library
Servo linServo;

// trial number
int trialNumber = 0;

void setup() {
  pinMode(HOUSE_LIGHT_PIN, OUTPUT);
  pinMode(STEP_ENABLE, OUTPUT);
  pinMode(STEP_PIN, OUTPUT);
  pinMode(STEP_DIR_PIN, OUTPUT);

  Serial.begin(9600);
  Serial.println("Pavlovian_Texture_Discrimination");
  
  // error message
  if (!cap.begin(0x5A)) {
    Serial.println("MPR121 not found, check your connections");
    while (1);
  }
  
  Serial.println("MPR121");

  digitalWrite(STEP_ENABLE, LOW);

  linServo.attach(SERVO_PIN);
  linServo.write(SERVO_FAR);

  // set up output display
}


// Initialize the position of servo
void initialization(){
  linServo.write(SERVO_FAR);
  delay(1000);
}

void loop(){
  while(1);
  
}