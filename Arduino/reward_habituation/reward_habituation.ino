// Operant lick conditioning 
// Ziyue LiuAug 2023

// This is write to habituate mice with water reward when they lick port.

#include <Adafruit_MPR121.h>

//Initialize the lick sensor
Adafruit_MPR121 cap = Adafruit_MPR121();

//define reward constants pins
const int R_REWARD_PIN = 4;
const int SOLENOID_TIME = 13;

uint16_t lastTouchState = 0;

// Initialize the trial number
int trialNumber = 0;

void setup() {
  // Start serial communication
  Serial.begin(115200);
  Serial.println("HABITUATION");

  // Set up the pin mode for reward
  pinMode(R_REWARD_PIN, OUTPUT);
  // Set the reward mode as close
  digitalWrite(R_REWARD_PIN, LOW);

  // Start the lick sensor. If the sensor was not detected, the error message will return.
  if (!cap.begin(0x5A)) {
    Serial.println("MPR121 not found, check your connections");
    while (1);
  }

  // Notice the MPR121 was detected
  Serial.println("MPR121");
}

void loop() {
  // Get the current touch state
  uint16_t currentTouchState = cap.touched();
  digitalWrite(R_REWARD_PIN, LOW);
 
  for (int i = 0; i < 12; i++) { // Search through all 12 channels of MPR121
    //if (currentTouchState & (1<<i)){
    if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))){
      if (currentTouchState & _BV(i)){
        // when the channel was activated by lick
        Serial.print(millis());
        Serial.println(" LICK");
        digitalWrite(R_REWARD_PIN, HIGH); // Start to give reward
        delay(SOLENOID_TIME); // for solenoid_time ms
        digitalWrite(R_REWARD_PIN, LOW); // Stop to give reward
        //break; // After the reward, stop the loop
      }
    }
    lastTouchState = currentTouchState;
  }

  
      
  //quit with ctrl + c in python
  if (Serial.available() > 0) {
    char received = Serial.read();
    if (received == 'b') {
      while(1);
    }
  }
}
