/*
 * Pavlovian Texture Discrimination with Sound
 * Written by Candice Lee and Ziyue Liu
 * Sound = reward tone
 * 4-Position System: CS+ at 0° & 180°, CS- at 90° & 270°
  
 * This system randomly selects one of two positions within each trial type
 * and uses random rotations to prevent anticipatory behavior.
 * optional timeout functionality

 * Optional timeout functionality. Set timeoutEnabled to true/false
  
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
#include <Servo.h>
#include <Wire.h>
#include <Adafruit_MPR121.h>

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

// TTL output pin definitions 
const int CSplus_TTL_PIN = 10;    
const int CSminus_TTL_PIN = 11;  
const int LICK_TTL_PIN = 12;     

// ============================================================================
// MOTOR CONFIGURATION
// ============================================================================

// Stepper Motor Configuration
const int STEP_MICROSTEPS = 16;
const int STEP_HALFDELAY_US = 4000;

// Servo Configuration
const int SERVO_FAR = 1000;     // Retracted position
const int SERVO_CLOSE = 1510;   // Extended position

// ============================================================================
// EXPERIMENTAL CONFIGURATION
// ============================================================================

// Sound Configuration
const int HIT_TONE_DURATION = 1000;  // Duration in ms
const int HIT_TONE = 10000;          // Frequency in Hz

// Timing Configuration
const int STIM_MAX_PRESENTATION = 2736;      // Max stimulus presentation time (ms)
const int ITI_MIN = 4;                       // Minimum inter-trial interval (seconds)
const int ITI_MAX = 7;                       // Maximum inter-trial interval (seconds)

// Reward Configuration
const int SOLENOID_TIME = 25;                // Reward delivery time (ms)

// Position System (4 positions, 90° apart)
const int CSplus_POSITIONS[2] = {0, 180};    // CS+ positions in degrees
const int CSminus_POSITIONS[2] = {90, 270};  // CS- positions in degrees
const int INITIAL_WHEEL_POSITION = 270;      // Starting position

// Behavioral Parameters
const int CSm_thr = 1;              // Anticipatory lick threshold for CS- (number of licks)
const int timeout_min_dur = 10000;   // Minimum timeout duration (ms)
const int timeout_max_dur = 12000;   // Maximum timeout duration (ms)

// Timeout Toggle Configuration
bool timeoutEnabled = true;         // Enable/disable timeout functionality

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
int lastThreeNumber[3] = {0, 1, 0};  // Prevents >3 consecutive same trials

// Lick Monitoring
int lickCount = 0;
uint16_t lastTouchState = 0;


// ============================================================================
// SETUP AND INITIALIZATION
// ============================================================================

void setup() {
  initializeHardware();
  initializeSerial();
  initializeSensors();
  initializePositioning();
  Serial.println("System initialized successfully!");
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
  Serial.println("4-Position System");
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
    Serial.println("ERROR: MPR121 not found, check your connections");
    while (1);  // Halt execution
  }
  
  // Configure touch thresholds (higher values = less sensitive)
  cap.setThresholds(TOUCH_THRESHOLD, RELEASE_THRESHOLD);
  Serial.print("Touch sensor initialized - Touch: ");
  Serial.print(TOUCH_THRESHOLD);
  Serial.print(", Release: ");
  Serial.println(RELEASE_THRESHOLD);
  
  // Print baseline values for debugging
  printSensorBaselines();
}

void printSensorBaselines() {
  Serial.println("MPR121 Baseline Values:");
  for (uint8_t i = 0; i < 12; i++) {
    Serial.print("Electrode ");
    Serial.print(i);
    Serial.print(": ");
    Serial.println(cap.baselineData(i));
  }
  Serial.println("--- End Baselines ---");
}

void initializePositioning() {
  // Validate starting position
  bool isCSplus = (wheelPosition == 0 || wheelPosition == 180);
  bool isCSminus = (wheelPosition == 90 || wheelPosition == 270);
  
  // Initialize random seed
  randomSeed(analogRead(0));
}

// ============================================================================
// BEHAVIORAL CONTROL FUNCTIONS
// ============================================================================

void CSplus_trial() {
  Serial.print(millis());
  Serial.println(" CS+ ");
  
  // Present stimulus
  digitalWrite(CSplus_TTL_PIN, HIGH);
  linServo.write(SERVO_CLOSE);
  digitalWrite(CSplus_TTL_PIN, LOW);
  
  sampleLicks(STIM_MAX_PRESENTATION);
  
  // Deliver reward with sound
  deliverReward();
  
  // Retract stimulus
  digitalWrite(CSplus_TTL_PIN, HIGH);
  linServo.write(SERVO_FAR);
  digitalWrite(CSplus_TTL_PIN, LOW);
  
  // Continue tone for remaining duration
  sampleLicks(HIT_TONE_DURATION - SOLENOID_TIME);
  noTone(SPEAKER_PIN);
}

void CSminus_trial() { 
  Serial.print(millis());
  Serial.println(" CS- ");
  
  // Present stimulus (no reward)
  digitalWrite(CSminus_TTL_PIN, HIGH);
  linServo.write(SERVO_CLOSE);
  digitalWrite(CSminus_TTL_PIN, LOW);
  
  // Use timeout-enabled lick sampling if timeout is enabled
  if (timeoutEnabled) {
    sampleLicksWithCounting(STIM_MAX_PRESENTATION + SOLENOID_TIME);
  } else {
    sampleLicks(STIM_MAX_PRESENTATION + SOLENOID_TIME);
  }
  
  // Retract stimulus
  digitalWrite(CSminus_TTL_PIN, HIGH);
  linServo.write(SERVO_FAR);
  digitalWrite(CSminus_TTL_PIN, LOW);
  
  // Check for false alarms and apply timeout if enabled
  if (timeoutEnabled) {
    checkForFalseAlarm();
  }
}

void deliverReward() {
  tone(SPEAKER_PIN, HIT_TONE);
  Serial.print(millis());
  Serial.println(" REWARD");
  
  digitalWrite(R_REWARD_PIN, HIGH);
  sampleLicks(SOLENOID_TIME);
  digitalWrite(R_REWARD_PIN, LOW);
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

void sampleLicks(int duration) {
  /*
   * Monitor for licks during specified duration
   * Updates global lickCount and sends TTL pulses
   */
  unsigned long startTime = millis();
  
  while (millis() - startTime < duration) {
    uint16_t currentTouchState = cap.touched();
    
    // Check each electrode (typically using 0 and 1 for dual-electrode setup)
    uint8_t i = 3; 
    {
      if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))) {
        if (currentTouchState & _BV(i)) {
          // Touch detected - no debouncing
          recordLick(i);
        }
      }
    }
    lastTouchState = currentTouchState;
    
  }
}

void recordLick(uint8_t electrode) {
  Serial.print(millis());
  Serial.println(" LICK");
  
  digitalWrite(LICK_TTL_PIN, HIGH);
  lickCount++;
  digitalWrite(LICK_TTL_PIN, LOW);
  
}

void printSensorStatus() {
  Serial.println("=== MPR121 Real-time Status ===");
  for (uint8_t i = 0; i < 2; i++) {
    Serial.print("Electrode ");
    Serial.print(i);
    Serial.print(" - Filtered: ");
    Serial.print(cap.filteredData(i));
    Serial.print(", Baseline: ");
    Serial.print(cap.baselineData(i));
    Serial.print(", Touch: ");
    Serial.println((cap.touched() & _BV(i)) ? "YES" : "NO");
  }
  Serial.println("===============================");
}

// ============================================================================
// TIMEOUT FUNCTIONALITY
// ============================================================================

void sampleLicksWithCounting(int duration) {
  /*
   * Monitor for licks during specified duration with lick counting
   * Used for CS- trials when timeout is enabled
   */
  lickCount = 0;  // Reset lick count
  unsigned long startTime = millis();
  
  while (millis() - startTime < duration) {
    uint16_t currentTouchState = cap.touched();
    
    // Check each electrode (typically using electrode 3 for this setup)
    uint8_t i = 3; 
    {
      if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))) {
        if (currentTouchState & _BV(i)) {
          // Touch detected - count the lick
          lickCount++;
          recordLick(i);
        }
      }
    }
    lastTouchState = currentTouchState;
    
  }
}

void checkForFalseAlarm() {
  /*
   * Check for false alarms by comparing licks with the threshold
   * Apply timeout with white noise if threshold is exceeded
   */
  if (lickCount >= CSm_thr) {
    long timeoutDuration = random(timeout_min_dur, timeout_max_dur + 1);
    
    
    Serial.print("Lick count: ");
    Serial.println(lickCount);
    Serial.print("Timeout: ");
    Serial.println(timeoutDuration);
    
    // Apply the timeout with white noise and track licks during the timeout period
    playWhiteNoise(timeoutDuration);
  }
}

// ============================================================================
// MOTOR CONTROL FUNCTIONS
// ============================================================================

void rotate(long nSteps) {
  /*
   * Low-level stepper motor rotation
   * nSteps: number of steps (positive = CCW, negative = CW)
   * Note: 200 steps = 360° rotation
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
   * Perform random rotations to confuse subject before presenting target texture.
   * This prevents the subject from using auditory/vibrational cues to predict 
   * which texture is coming based on rotation distance from previous position.
   */
  
  int rotationOptions[] = {90, 180, 270, 360};
  
  // First random rotation
  executeRandomRotation(rotationOptions, "first");
  sampleLicks(200);
  
  // Second random rotation
  executeRandomRotation(rotationOptions, "second");
  sampleLicks(200);
}

void executeRandomRotation(int rotationOptions[], String rotationName) {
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
   * If already at target, perform random confusion rotation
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
   * Returns: degrees to rotate (positive = CW, negative = CCW)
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
   * Includes random rotations and movement to target position
   */
  long itiDuration = random(ITI_MIN, ITI_MAX + 1) * 1000;
  long itiHalf = itiDuration / 2;
  
  
  sampleLicks(itiHalf);
  rotateRandom();              // Random confusing rotations
  rotateToPosition(targetPos); // Move to target position
  sampleLicks(itiHalf);       // Complete ITI
}


void testTouchSensitivity() {
  /*
   * Test touch sensitivity for 10 seconds
   * Continuously reports sensor values to help with calibration
   */
  unsigned long testStart = millis();
  unsigned long lastPrint = 0;
  
  Serial.println("Touch test active - try touching electrodes 0 and 1");
  Serial.println("Electrode | Filtered | Baseline | Touched");
  Serial.println("----------|----------|----------|--------");
  
  while (millis() - testStart < 10000) {  // 10 second test
    if (millis() - lastPrint > 500) {  // Print every 500ms
      for (uint8_t i = 0; i < 2; i++) {
        Serial.print("    ");
        Serial.print(i);
        Serial.print("     |   ");
        Serial.print(cap.filteredData(i));
        Serial.print("   |    ");
        Serial.print(cap.baselineData(i));
        Serial.print("    |   ");
        Serial.println((cap.touched() & _BV(i)) ? "YES" : "NO ");
      }
      Serial.println();
      lastPrint = millis();
    }
    
    // Still process touches during test
    uint16_t currentTouchState = cap.touched();
    for (uint8_t i = 0; i < 2; i++) {
      if ((currentTouchState & _BV(i)) != (lastTouchState & _BV(i))) {
        if (currentTouchState & _BV(i)) {
          Serial.print(">>> TOUCH DETECTED on electrode ");
          Serial.println(i);
        }
      }
    }
    lastTouchState = currentTouchState;
  }
  
  Serial.println("Touch test complete!");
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
  
}


