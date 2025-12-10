/*
 * Graded Pavlovian Texture Discrimination with Sound
 * Written by Candice Lee
 
 * For a given trial, the more the mouse anticipatory licks, the bigger the reward. 

 * Uses 4 total stimulus positions: CS+ at 0° & 180°, CS- at 90° & 270°
 * 
 * This system randomly selects one of two positions within each trial type
 * and uses random rotations to prevent anticipatory behavior.

 * Optional timeout functionality. Set timeoutEnabled to true/false
 *
 * Requirements:
 * - Stepper motor for changing texture wheel position
 * - Linear actuator (servo) for advancing/retracting texture 
 * - MPR121 capacitive touch sensor for lick detection
 * - solenoid for delivering reward
 * - Speaker for auditory feedback
 * - TTL output pins for external recording
 */

// ============================================================================
// INCLUDES AND LIBRARIES
// ============================================================================
#include <Servo.h>  // library for moving linear actuator
#include <Wire.h>  // library for I2C communication
#include <Adafruit_MPR121.h>  // library for capacitive touch sensor

// ============================================================================
// HARDWARE CONFIGURATION
// ============================================================================

// Pin Definitions
const int SPEAKER_PIN = 3;
const int STEP_ENABLE_PIN = 7;
const int STEP_PIN = 6;
const int STEP_DIR_PIN = 8;
const int SERVO_PIN = 13;
const int R_REWARD_PIN = 4;

// TTL output pins 
const int CSplus_TTL_PIN = 10;   
const int CSminus_TTL_PIN = 11;  
const int LICK_TTL_PIN = 12;     

// ============================================================================
// MOTOR CONFIGURATION
// ============================================================================

// Stepper Motor 
const int STEP_MICROSTEPS = 16;
const int STEP_HALFDELAY_US = 4000;

// Linear Actuator settings
const int SERVO_FAR = 1000;     // Retracted position
const int SERVO_CLOSE = 1600;   // Extended position

// Position System (4 positions, 90° apart)
const int CSplus_POSITIONS[2] = {0, 180};    // CS+ positions in degrees
const int CSminus_POSITIONS[2] = {90, 270};  // CS- positions in degrees
const int INITIAL_WHEEL_POSITION = 270;      // Starting position

// ============================================================================
// BEHAVIORAL CONFIGURATION
// ============================================================================

// Sound Configuration
const int HIT_TONE_DURATION = 1000;  // Duration in ms
const int HIT_TONE = 10000;          // Frequency in Hz

// Timing Configuration
const int ANTICIPATORY_PERIOD = 2736;       // Anticipatory licking period (ms) - from servo start to reward
const int ITI_MIN = 4;                       // Minimum inter-trial interval (seconds)
const int ITI_MAX = 7;                       // Maximum inter-trial interval (seconds)

// Reward Configuration - Graded Rewards
const int SMALL_REWARD_TIME = 10;            // Small reward delivery time (ms) - 0 anticipatory licks
const int MEDIUM_REWARD_TIME = 18;           // Medium reward delivery time (ms) - 1-2 anticipatory licks  
const int LARGE_REWARD_TIME = 26;            // Large reward delivery time (ms) - 3+ anticipatory licks

// Behavioral Parameters
const int CSm_thr = 1;           // Anticipatory lick threshold for CS-
const int timeout_min_dur = 8000;   // Minimum timeout duration (ms)
const int timeout_max_dur = 10000;  // Maximum timeout duration (ms)

// Timeout Toggle Configuration
bool timeoutEnabled = true;      // Enable/disable timeout functionality

// MPR121 Touch Sensor Configuration
const int TOUCH_THRESHOLD = 22;     // Touch detection threshold (higher = less sensitive)
const int RELEASE_THRESHOLD = 15;   // Touch release threshold (lower = less sensitive)

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

// Hardware Objects
Servo linServo;
Adafruit_MPR121 cap = Adafruit_MPR121();

// Position Tracking
int wheelPosition = INITIAL_WHEEL_POSITION;
int targetPosition = 0;

// Trial Management
int trialNumber = 0;
int lastThreeNumber[3] = {0, 1, 0};  //  Prevents >3 consecutive same trials

// Lick Monitoring
int lickCount = 0;
int csplusAnticipatoryLicks = 0;   // Count of licks during CS+ anticipatory period
int csminusAnticipatoryLicks = 0;  // Count of licks during CS- anticipatory period
uint16_t lastTouchState = 0;

// ============================================================================
// SETUP AND INITIALIZATION
// ============================================================================

void setup() {
  initializeHardware();
  initializeSerial();
  initializeSensors();
  initializePositioning();
  Serial.println("System initialized!");
}

void initializeHardware() {
  // Configure pin modes
  pinMode(STEP_ENABLE_PIN, OUTPUT);
  pinMode(STEP_PIN, OUTPUT);
  pinMode(STEP_DIR_PIN, OUTPUT);
  pinMode(R_REWARD_PIN, OUTPUT);
  pinMode(CSplus_TTL_PIN, OUTPUT);
  pinMode(CSminus_TTL_PIN, OUTPUT);
  pinMode(LICK_TTL_PIN, OUTPUT);
  pinMode(SPEAKER_PIN, OUTPUT);
  
  // Initialize stepper
  digitalWrite(STEP_ENABLE_PIN, LOW);
  
  // Initialize servo
  linServo.attach(SERVO_PIN);
  linServo.write(SERVO_FAR);
}

void initializeSerial() {
  Serial.begin(115200);
  Serial.println("=== Pavlovian Texture (with sound) Discrimination ===");
  Serial.print("Timeout functionality: ");
  Serial.println(timeoutEnabled ? "ENABLED" : "DISABLED");
  if (timeoutEnabled) {
    Serial.print("Timeout parameters: Threshold=");
    Serial.print(CSm_thr);
    Serial.print(" licks, Duration=");
    Serial.print(timeout_min_dur);
    Serial.print("-");
    Serial.print(timeout_max_dur);
    Serial.println(" ms");
  }
}

void initializeSensors() {
  // Initialize touch sensor
  if (!cap.begin(0x5A)) {
    Serial.println("ERROR: MPR121 not found");
    while (1);  // Halt execution
  }
  
  // Configure touch thresholds
  cap.setThresholds(TOUCH_THRESHOLD, RELEASE_THRESHOLD);
  Serial.println("Touch sensor initialized");
}

void initializePositioning() {
  // Initialize random seed
  randomSeed(analogRead(0));
}

// ============================================================================
// BEHAVIORAL CONTROL FUNCTIONS
// ============================================================================

void CSplus_trial() {
  Serial.print(millis());
  Serial.println(" CS+");
  
  // Reset anticipatory lick counter
  csplusAnticipatoryLicks = 0;
  
  // Present stimulus and count anticipatory licks
  digitalWrite(CSplus_TTL_PIN, HIGH);
  linServo.write(SERVO_CLOSE);
  digitalWrite(CSplus_TTL_PIN, LOW);
  
  // Monitor anticipatory licking period (entire time until reward)
  sampleLicksAnticipatory(ANTICIPATORY_PERIOD);
  
  // Calculate and deliver graded reward
  int rewardSize = calculateRewardSize(csplusAnticipatoryLicks);
  deliverReward(rewardSize);
  
  // Retract stimulus
  digitalWrite(CSplus_TTL_PIN, HIGH);
  linServo.write(SERVO_FAR);
  digitalWrite(CSplus_TTL_PIN, LOW);
  
  // Continue tone for remaining duration
  sampleLicks(HIT_TONE_DURATION - rewardSize);
  noTone(SPEAKER_PIN);
  
  // Print trial results
  Serial.print("Anticipatory licks: ");
  Serial.print(csplusAnticipatoryLicks);
  Serial.print(", Reward: ");
  Serial.print(rewardSize);
  Serial.println("ms");
}

void CSminus_trial() { 
  Serial.print(millis());
  Serial.println(" CS-");
  
  // Reset CS- anticipatory lick counter
  csminusAnticipatoryLicks = 0;
  
  // Present stimulus (no reward)
  digitalWrite(CSminus_TTL_PIN, HIGH);
  linServo.write(SERVO_CLOSE);
  digitalWrite(CSminus_TTL_PIN, LOW);
  
  // Monitor anticipatory licking during CS- presentation
  sampleLicksCSminusAnticipatory(ANTICIPATORY_PERIOD + SMALL_REWARD_TIME);
  
  // Retract stimulus
  digitalWrite(CSminus_TTL_PIN, HIGH);
  linServo.write(SERVO_FAR);
  digitalWrite(CSminus_TTL_PIN, LOW);
  
  // Check for false alarms and apply timeout if enabled
  if (timeoutEnabled) {
    checkForFalseAlarm();
  }
}

int calculateRewardSize(int antLicks) {
  if (antLicks == 0) {
    return SMALL_REWARD_TIME;  // Small reward: 10ms
  } else if (antLicks <= 2) {
    return MEDIUM_REWARD_TIME;  // Medium reward: 18ms
  } else {
    return LARGE_REWARD_TIME;   // Large reward: 26ms
  }
}

void deliverReward(int rewardDuration) {
  tone(SPEAKER_PIN, HIT_TONE);
  Serial.print(millis());
  Serial.println(" REWARD");
  
  digitalWrite(R_REWARD_PIN, HIGH);
  sampleLicks(rewardDuration);
  digitalWrite(R_REWARD_PIN, LOW);
}

void checkForFalseAlarm() {
  // Check for false alarms by comparing licks with the threshold
  if (csminusAnticipatoryLicks >= CSm_thr) {
    long rTimeout = random(timeout_min_dur, timeout_max_dur+1); 
    Serial.print("Lick counting: ");
    Serial.println(csminusAnticipatoryLicks);
    Serial.print("FALSE ALARM - Timeout: ");
    Serial.println(rTimeout);
    
    // Apply the timeout with white noise and track licks during the timeout period
    playWhiteNoise(rTimeout); 
  } else {
    Serial.print("CS- Anticipatory licks: ");
    Serial.println(csminusAnticipatoryLicks);
  }
}

// ============================================================================
// LICK MONITORING
// ============================================================================

void playWhiteNoise(int duration) {
  // Play white noise and monitor licks during timeout
  unsigned long startTime = millis();
  unsigned long lastLickCheck = 0;
  uint16_t lastTouchState = 0;

  while (millis() - startTime < duration) {
    analogWrite(SPEAKER_PIN, random(256)); // Random PWM values (0-255)

    // lick detection 
    unsigned long currentTime = millis();
    if (currentTime - lastLickCheck >= 1) { 
      uint16_t currentTouchState = cap.touched();

      for (uint8_t i = 0; i < 2; i++) { // Loop through touch inputs
        if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))) { // If touch state changes
          if (currentTouchState & _BV(i)) { // If a new lick is detected
            Serial.print(millis());
            digitalWrite(LICK_TTL_PIN, HIGH);
            Serial.println(" LICK");
            digitalWrite(LICK_TTL_PIN, LOW);
            lickCount++; // Count the lick
          }
        }
      }

      lastTouchState = currentTouchState; // Update previous touch state
      lastLickCheck = currentTime; // Update last lick check time
    }
  }
  analogWrite(SPEAKER_PIN, 0); // Stop noise
}

void sampleLicksAnticipatory(int duration) {
  /*
   * Monitor for licks during anticipatory period and count them
   */
  unsigned long startTime = millis();
  
  while (millis() - startTime < duration) {
    uint16_t currentTouchState = cap.touched();
    
    uint8_t i = 3; 
    {
      if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))) {
        if (currentTouchState & _BV(i)) {
          recordLickAnticipatory(i);
        }
      }
    }
    lastTouchState = currentTouchState;
  }
}

void sampleLicksCSminusAnticipatory(int duration) {
  /*
   * Monitor for licks during CS- anticipatory period and count them
   */
  unsigned long startTime = millis();
  
  while (millis() - startTime < duration) {
    uint16_t currentTouchState = cap.touched();
    
    uint8_t i = 3; 
    {
      if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))) {
        if (currentTouchState & _BV(i)) {
          recordLickCSminusAnticipatory(i);
        }
      }
    }
    lastTouchState = currentTouchState;
  }
}

void sampleLicks(int duration) {
  /*
   * Monitor for licks during specified duration
   */
  unsigned long startTime = millis();
  
  while (millis() - startTime < duration) {
    uint16_t currentTouchState = cap.touched();
    
    uint8_t i = 3; 
    {
      if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))) {
        if (currentTouchState & _BV(i)) {
          recordLick(i);
        }
      }
    }
    lastTouchState = currentTouchState;
  }
}

void recordLickAnticipatory(uint8_t electrode) {
  Serial.print(millis());
  Serial.println(" LICK");
  
  digitalWrite(LICK_TTL_PIN, HIGH);
  lickCount++;
  csplusAnticipatoryLicks++;  // Count for reward calculation
  digitalWrite(LICK_TTL_PIN, LOW);
}

void recordLickCSminusAnticipatory(uint8_t electrode) {
  Serial.print(millis());
  Serial.println(" LICK");
  
  digitalWrite(LICK_TTL_PIN, HIGH);
  lickCount++;
  csminusAnticipatoryLicks++;  // Count for false alarm detection
  digitalWrite(LICK_TTL_PIN, LOW);
}

void recordLick(uint8_t electrode) {
  Serial.print(millis());
  Serial.println(" LICK");
  
  digitalWrite(LICK_TTL_PIN, HIGH);
  lickCount++;
  digitalWrite(LICK_TTL_PIN, LOW);
}

// ============================================================================
// MOTOR CONTROL FUNCTIONS
// ============================================================================

void rotate(long nSteps) {
  /*
   * Low-level stepper motor rotation
   */
  long nondirectionalSteps;

  // Set direction
  if (nSteps < 0) {
    nondirectionalSteps = -nSteps * STEP_MICROSTEPS;
    digitalWrite(STEP_DIR_PIN, LOW);  // Clockwise
  } else {
    nondirectionalSteps = nSteps * STEP_MICROSTEPS;
    digitalWrite(STEP_DIR_PIN, HIGH); // Counter-clockwise
  }
  
  // Execute steps
  for (long i = 0; i < nondirectionalSteps; i++) {
    rotateOneStep();
  }
}

void rotateOneStep() {
  digitalWrite(STEP_PIN, HIGH);
  delayMicroseconds(STEP_HALFDELAY_US / STEP_MICROSTEPS);
  digitalWrite(STEP_PIN, LOW);
  delayMicroseconds(STEP_HALFDELAY_US / STEP_MICROSTEPS);  
}

// ============================================================================
// POSITIONING FUNCTIONS
// ============================================================================

void rotateRandom() {
  /*
   * Perform random rotations to confuse subject
   */
  int rotationOptions[] = {90, 180, 270, 360};
  
  // First random rotation
  executeRandomRotation(rotationOptions);
  sampleLicks(200);
  
  // Second random rotation
  executeRandomRotation(rotationOptions);
  sampleLicks(200);
}

void executeRandomRotation(int rotationOptions[]) {
  int rotationAngle = rotationOptions[random(0, 4)];
  int spinDirection = random(0, 2) == 0 ? -1 : 1;  // -1 = CCW, 1 = CW
  int steps = (rotationAngle / 90) * 50;  // 50 steps = 90°
  
  rotate(spinDirection * steps);
  
  // Update position tracking
  wheelPosition = (wheelPosition + (spinDirection * rotationAngle) + 360) % 360;
}

void rotateToPosition(int targetPos) {
  /*
   * Move wheel to specific target position using shortest path
   */
  int rotationNeeded = calculateShortestRotation(wheelPosition, targetPos);
  
  if (rotationNeeded == 0) {
    executeConfusionRotation();
  } else {
    executePreciseRotation(targetPos, rotationNeeded);
  }
  
  // Post-rotation delay
  long delayTime = random(1500, 3000);
  sampleLicks(delayTime);
}

void executeConfusionRotation() {
  int confusionRotation = random(0, 2) == 0 ? 180 : 360;
  int confusionSteps = confusionRotation == 180 ? 100 : 200;
  rotate(confusionSteps);
}

void executePreciseRotation(int targetPos, int rotationNeeded) {
  // Convert degrees to steps (50 steps = 90°)
  int stepsNeeded = abs(rotationNeeded) / 90 * 50;
  if (rotationNeeded < 0) {
    stepsNeeded = -stepsNeeded;
  }
  
  rotate(stepsNeeded);
  wheelPosition = targetPos;  // Update position tracker
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

int calculateShortestRotation(int currentPos, int targetPos) {
  /*
   * Calculate the shortest rotation path between two positions
   */
  int cwDistance = (targetPos - currentPos + 360) % 360;
  int ccwDistance = (currentPos - targetPos + 360) % 360;
  
  if (cwDistance <= ccwDistance) {
    return cwDistance;
  } else {
    return -ccwDistance;
  }
}

int selectTrialType() {
  /*
   * Select CS+ or CS- trial type with constraint:
   * Prevents more than 3 consecutive identical trials
   */
  if (lastThreeNumber[0] == lastThreeNumber[1] && 
      lastThreeNumber[1] == lastThreeNumber[2]) {
    return 1 - lastThreeNumber[0];  // Force opposite type
  } else {
    return random(0, 2);  // Random selection
  }
}

void updateTrialHistory(int trialType) {
  lastThreeNumber[0] = lastThreeNumber[1];
  lastThreeNumber[1] = lastThreeNumber[2];
  lastThreeNumber[2] = trialType;
}

void intertrialIntervalWithRotation(int targetPos) {
  /*
   * Execute inter-trial interval with positioning
   */
  long itiDuration = random(ITI_MIN, ITI_MAX + 1) * 1000;
  long itiHalf = itiDuration / 2;
  
  sampleLicks(itiHalf);
  rotateRandom();              // Random confusing rotations
  rotateToPosition(targetPos); // Move to target position
  sampleLicks(itiHalf);       // Complete ITI
}

void handleSerialCommands() {
  /*
   * Process incoming serial commands for manual control
   */
  if (Serial.available() > 0) {
    char received = Serial.read();
    
    switch (received) {
      case 'b':
        Serial.println("Manual brake");
        linServo.write(SERVO_FAR);
        rotateToPosition(270);  // Move to CS- position 270°
        while(1);  // Stop execution
        break;
        
      default:
        Serial.println("Unknown command. Available: b(rake)");
        break;
    }
  }
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
  // Initialize trial
  trialNumber++;
  Serial.print(millis());
  Serial.print(" Trial ");
  Serial.println(trialNumber);
  
  // Select trial type
  int trialType = selectTrialType();
  
  if (trialType > 0) {
    // CS+ Trial
    int selectedPosition = CSplus_POSITIONS[random(0, 2)];
    targetPosition = selectedPosition;
    
    intertrialIntervalWithRotation(selectedPosition);
    CSplus_trial();
    
  } else {
    // CS- Trial
    int selectedPosition = CSminus_POSITIONS[random(0, 2)];
    targetPosition = selectedPosition;
    
    intertrialIntervalWithRotation(selectedPosition);
    CSminus_trial();
  }
  
  // Update trial history
  updateTrialHistory(trialType);
  
  // Handle any incoming commands
  handleSerialCommands();
}


