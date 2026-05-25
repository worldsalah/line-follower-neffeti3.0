/*
 ╔══════════════════════════════════════════════════════════════╗
 ║   COMPETITION LINE FOLLOWER — ARDUINO NANO  v4               ║
 ║   Hardware:                                                  ║
 ║     MCU     : Arduino Nano (ATmega328P)                      ║
 ║     Sensors : Pololu QTR-8A (ANALOG, 6 used)                 ║
 ║     Driver  : TB6612FNG                                      ║
 ║     Motors  : JGA25-371 12V 620RPM + encoders                ║
 ║     Wheels  : Silicon (high-grip)                            ║
 ║     Display : SSD1306 OLED 128×64 I2C                        ║
 ║                                                              ║
 ║  BUTTON LOGIC (v4):                                          ║
 ║    D11 START  → HOLD = lights OLED, arms robot               ║
 ║                 RELEASE = LAUNCH at full speed               ║
 ║    D12 STOP   → emergency stop at any time                   ║
 ║                                                              ║
 ╚══════════════════════════════════════════════════════════════╝

 PIN MAP  (Arduino Nano)
 ─────────────────────────────────────────────────────────────
  D2  ← Left  encoder channel A  [INT0]
  D3  ← Right encoder channel A  [INT1]
  D4  → TB6612 STBY
  D5  → TB6612 PWMA  (Left  motor PWM)   ★ PWM
  D6  → TB6612 PWMB  (Right motor PWM)   ★ PWM
  D7  → TB6612 AIN1  (Left  dir 1)
  D8  → TB6612 AIN2  (Left  dir 2)
  D9  → TB6612 BIN1  (Right dir 1)
  D10 → TB6612 BIN2  (Right dir 2)
  D11 → Button START  (INPUT_PULLUP → GND)   ← HOLD to arm, RELEASE to GO
  D12 → Button STOP   (INPUT_PULLUP → GND)   ← emergency stop
  A0  ← QTR-8A Sensor 1  (leftmost)
  A1  ← QTR-8A Sensor 2
  A2  ← QTR-8A Sensor 3
  A3  ← QTR-8A Sensor 4
  A4  ↔ OLED SDA  (I2C)
  A5  ↔ OLED SCL  (I2C)
  A6  ← QTR-8A Sensor 5
  A7  ← QTR-8A Sensor 6  (rightmost)
 ─────────────────────────────────────────────────────────────
*/

// ════════════════════════════════════════════
//  INCLUDES
// ════════════════════════════════════════════
#include <QTRSensors.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h>

// ════════════════════════════════════════════
//  OLED  128×64  I2C
// ════════════════════════════════════════════
#define SCREEN_W   128
#define SCREEN_H    64
Adafruit_SSD1306 oled(SCREEN_W, SCREEN_H, &Wire, -1);
bool oledOK = false;

// ════════════════════════════════════════════
//  QTR-8A  (ANALOG)  — 6 sensors
// ════════════════════════════════════════════
#define NUM_SENSORS   6
#define CENTER_POS    2500
const uint8_t SENSOR_PINS[NUM_SENSORS] = {A0, A1, A2, A3, A6, A7};
QTRSensors qtr;
uint16_t sensorRaw[NUM_SENSORS];
uint16_t sensorNorm[NUM_SENSORS];
uint16_t sensorMin[NUM_SENSORS];
uint16_t sensorMax[NUM_SENSORS];

// ════════════════════════════════════════════
//  MOTOR DRIVER  TB6612FNG
// ════════════════════════════════════════════
#define STBY    4
#define ML_PWM  5
#define MR_PWM  6
#define ML_IN1  7
#define ML_IN2  8
#define MR_IN1  9
#define MR_IN2  10

// ════════════════════════════════════════════
//  ENCODERS
// ════════════════════════════════════════════
#define ENC_LEFT   2
#define ENC_RIGHT  3

volatile int32_t encLeft  = 0;
volatile int32_t encRight = 0;

// Wheel circumference & encoder resolution for distance
// JGA25-371: tune ENCODER_PPR to your gear ratio
#define ENCODER_PPR       341      // pulses per wheel revolution
#define WHEEL_DIAM_MM     65.0f    // wheel diameter in mm — TUNE THIS
#define MM_PER_PULSE      (3.14159f * WHEEL_DIAM_MM / ENCODER_PPR)

float   distanceMM  = 0.0f;       // total distance this run (mm)
float   distanceM   = 0.0f;       // same in metres

float   rpmLeft  = 0;
float   rpmRight = 0;
int32_t lastEncLeft  = 0;
int32_t lastEncRight = 0;
uint32_t lastSpeedTime = 0;
#define SPEED_INTERVAL  80

// ════════════════════════════════════════════
//  BUTTONS  (2 only — START & STOP)
//  START  (D11) : held LOW → robot is armed (OLED lit)
//                 released  → robot launches
//  STOP   (D12) : any rising edge → emergency stop
// ════════════════════════════════════════════
#define BTN_START  11
#define BTN_STOP   12
#define DEBOUNCE_MS  30

// Raw debounced state for each button
bool     startRaw     = HIGH;
bool     startLast    = HIGH;
uint32_t startDebMs   = 0;
bool     startHeld    = false;   // currently held down
bool     startArmed   = false;   // was held and now released → launch

bool     stopRaw      = HIGH;
bool     stopLast     = HIGH;
uint32_t stopDebMs    = 0;
bool     stopPressed  = false;

// ════════════════════════════════════════════
//  ROBOT STATE MACHINE
// ════════════════════════════════════════════
enum State : uint8_t {
  ST_IDLE,       // waiting for button hold
  ST_ARMED,      // button held — OLED glowing, ready
  ST_RUNNING,
  ST_LOST,
  ST_RECOVERY,
  ST_FINISHED,
  ST_ERROR
};
State state = ST_IDLE;

// ════════════════════════════════════════════
//  OPERATING MODE  (single, can cycle with STOP in IDLE)
// ════════════════════════════════════════════
enum Mode : uint8_t {
  MODE_NORMAL = 0,
  MODE_FAST,
  MODE_PRECISION,
  MODE_WHITE_LINE,
  MODE_COUNT
};
const char* const modeStr[] PROGMEM = {
  "Normal", "Fast", "Precision", "White Line"
};
Mode currentMode = MODE_NORMAL;

// ════════════════════════════════════════════
//  PID
// ════════════════════════════════════════════
float Kp = 0.09f;
float Ki = 0.000f;
float Kd = 0.70f;

float pidErr    = 0;
float pidPrevErr = 0;
float pidInteg  = 0;
float pidDeriv  = 0;
float pidOut    = 0;
int16_t linePos = CENTER_POS;
int16_t lastPos = CENTER_POS;

#define INTEGRAL_LIMIT  400.0f
#define DERIV_ALPHA     0.35f

// ════════════════════════════════════════════
//  MOTOR SPEEDS
// ════════════════════════════════════════════
int baseSpeed  = 160;   // pushed higher for "so fucking fast" launch
int maxSpeed   = 240;
int leftSpeed  = 0;
int rightSpeed = 0;
int curLeft    = 0;
int curRight   = 0;

#define RAMP_STEP         8      // faster ramp for aggressive launch
#define STRAIGHT_THR    180
#define CURVE_THR      1200
#define SHARP_THR      2500

// ════════════════════════════════════════════
//  LOST LINE / RECOVERY
// ════════════════════════════════════════════
bool     lineLost    = false;
bool     inGap       = false;
int8_t   lastDir     = 0;
uint32_t lostTime    = 0;
uint32_t gapTime     = 0;

#define GAP_HOLD_MS       120
#define LOST_TIMEOUT_MS  1800

uint8_t  recPhase    = 0;
uint32_t recTimer    = 0;

// ════════════════════════════════════════════
//  TIMER / LAP / RESULTS
// ════════════════════════════════════════════
uint32_t startMs    = 0;
uint32_t lapMs      = 0;
uint32_t bestLap    = 0;
float    bestDist   = 0.0f;

// ════════════════════════════════════════════
//  INTERSECTION / FINISH
// ════════════════════════════════════════════
uint8_t xCount = 0;

// ════════════════════════════════════════════
//  CALIBRATION
// ════════════════════════════════════════════
bool     calDone   = false;
uint8_t  calPhase  = 0;
uint16_t calCount  = 0;
uint32_t calTimer2 = 0;
#define  CAL_SAMPLES  70

// ════════════════════════════════════════════
//  EEPROM LAYOUT
// ════════════════════════════════════════════
#define EE_MAGIC    0
#define EE_KP       2
#define EE_KD       6
#define EE_KI      10
#define EE_BSPD    14
#define EE_MSPD    15
#define EE_MODE    16
#define EE_BEST    17
#define EE_CMIN    21
#define EE_CMAX    33
#define EE_MAGVAL  0xAB43   // bumped version so old EEPROM doesn't load wrong data

// ════════════════════════════════════════════
//  DISPLAY THROTTLE
// ════════════════════════════════════════════
uint32_t dispTimer = 0;
#define  DISP_MS    90

// Armed animation counter
uint8_t  armAnim   = 0;
uint32_t armTimer  = 0;


// ╔══════════════════════════════════════════╗
//   ENCODER ISRs
// ╚══════════════════════════════════════════╝
void isrLeft()  { encLeft++;  }
void isrRight() { encRight++; }


// ╔══════════════════════════════════════════╗
//   SETUP
// ╚══════════════════════════════════════════╝
void setup() {
  Serial.begin(115200);

  // Buttons
  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BTN_STOP,  INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);

  // Motor driver
  pinMode(STBY,   OUTPUT); digitalWrite(STBY, LOW);
  pinMode(ML_PWM, OUTPUT); pinMode(ML_IN1, OUTPUT); pinMode(ML_IN2, OUTPUT);
  pinMode(MR_PWM, OUTPUT); pinMode(MR_IN1, OUTPUT); pinMode(MR_IN2, OUTPUT);

  // Encoders
  pinMode(ENC_LEFT,  INPUT_PULLUP);
  pinMode(ENC_RIGHT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_LEFT),  isrLeft,  RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_RIGHT), isrRight, RISING);

  // QTR-8A
  qtr.setTypeAnalog();
  qtr.setSensorPins(SENSOR_PINS, NUM_SENSORS);

  // OLED
  oledOK = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (oledOK) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    showSplash();
  }

  // Load settings
  loadEEPROM();

  if (!calDone) {
    for (uint8_t i = 0; i < NUM_SENSORS; i++) {
      sensorMin[i] = 100;
      sensorMax[i] = 900;
    }
  }

  state = ST_IDLE;
}


// ╔══════════════════════════════════════════╗
//   MAIN LOOP
// ╚══════════════════════════════════════════╝
void loop() {
  readButtons();
  updateSpeed();
  updateDistance();

  switch (state) {
    case ST_IDLE:     handleIdle();     break;
    case ST_ARMED:    handleArmed();    break;
    case ST_RUNNING:  handleRunning();  break;
    case ST_LOST:     handleLost();     break;
    case ST_RECOVERY: handleRecovery(); break;
    case ST_FINISHED: handleFinished(); break;
    case ST_ERROR:    handleError();    break;
  }

  // OLED refresh
  if (oledOK && millis() - dispTimer >= DISP_MS) {
    dispTimer = millis();
    drawDisplay();
  }

  // Serial debug
  if (state == ST_RUNNING && Serial) {
    static uint32_t dbgTimer = 0;
    if (millis() - dbgTimer > 150) {
      dbgTimer = millis();
      Serial.print(F("Pos:")); Serial.print(linePos);
      Serial.print(F(" E:")); Serial.print((int)pidErr);
      Serial.print(F(" O:")); Serial.print((int)pidOut);
      Serial.print(F(" L:")); Serial.print(curLeft);
      Serial.print(F(" R:")); Serial.print(curRight);
      Serial.print(F(" Dm:")); Serial.print(distanceMM, 0);
      Serial.print(F(" rL:")); Serial.print(rpmLeft,  0);
      Serial.print(F(" rR:")); Serial.println(rpmRight, 0);
    }
  }
}


// ╔══════════════════════════════════════════╗
//   BUTTON READING
//   START: track held / just-released
//   STOP:  detect falling edge (press)
// ╚══════════════════════════════════════════╝
void readButtons() {
  uint32_t now = millis();

  // ── START button ──────────────────────────
  bool sRead = digitalRead(BTN_START);
  if (sRead != startLast) startDebMs = now;
  if (now - startDebMs > DEBOUNCE_MS) {
    bool wasHeld = startHeld;
    startHeld = (sRead == LOW);          // LOW = pressed (INPUT_PULLUP)

    // Detect release: was held, now not
    if (wasHeld && !startHeld) {
      startArmed = true;                 // signal to state machine
    }
  }
  startLast = sRead;

  // ── STOP button ───────────────────────────
  bool pRead = digitalRead(BTN_STOP);
  if (pRead != stopLast) stopDebMs = now;
  if (now - stopDebMs > DEBOUNCE_MS) {
    if (stopLast == HIGH && pRead == LOW) {  // falling edge = pressed
      stopPressed = true;
    }
  }
  stopLast = pRead;
}


// ╔══════════════════════════════════════════╗
//   STATE HANDLERS
// ╚══════════════════════════════════════════╝

// ─── IDLE ──────────────────────────────────
// Waiting. Show splash/idle screen.
// Hold START → go ARMED
// STOP press → cycle mode
void handleIdle() {
  stopMotors();

  if (startHeld && state == ST_IDLE) {
    // Transition to armed the moment button is held
    state = ST_ARMED;
    armAnim = 0;
    armTimer = millis();
    return;
  }

  if (stopPressed) {
    stopPressed = false;
    // Cycle mode while idle
    currentMode = (Mode)((currentMode + 1) % MODE_COUNT);
    saveEEPROM();
  }
}

// ─── ARMED ─────────────────────────────────
// Button is held. OLED glows with "ARMED" animation.
// Run calibration sweep while waiting if not done.
// On RELEASE → launch!
void handleArmed() {
  // Pulsing LED while armed
  if (millis() - armTimer > 200) {
    armTimer = millis();
    armAnim++;
    digitalWrite(LED_BUILTIN, armAnim & 1);
  }

  // Auto-calibrate if not done yet (gentle sweep)
  if (!calDone) {
    runQuickCal();
  }

  // Emergency stop
  if (stopPressed) {
    stopPressed = false;
    startArmed  = false;
    digitalWrite(LED_BUILTIN, LOW);
    state = ST_IDLE;
    return;
  }

  // Button released → LAUNCH
  if (!startHeld) {
    if (startArmed) {
      startArmed = false;
      launchRobot();
    } else {
      // Fell here without proper arm (shouldn't happen, but safe)
      state = ST_IDLE;
    }
  }
}

// Quick inline calibration while button is held
// (runs a gentle oscillation so sensors see line + background)
void runQuickCal() {
  static uint8_t qcPhase = 0;
  static uint16_t qcCount = 0;

  if (qcPhase == 0) {
    for (uint8_t i = 0; i < NUM_SENSORS; i++) { sensorMin[i] = 1023; sensorMax[i] = 0; }
    qcPhase = 1; qcCount = 0;
    setMotors(-60, 60);
  }

  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    uint16_t v = analogRead(SENSOR_PINS[i]);
    if (v < sensorMin[i]) sensorMin[i] = v;
    if (v > sensorMax[i]) sensorMax[i] = v;
  }
  qcCount++;

  if (qcPhase == 1 && qcCount >= 50) { qcPhase = 2; qcCount = 0; setMotors(60, -60); }
  if (qcPhase == 2 && qcCount >= 50) { qcPhase = 3; qcCount = 0; setMotors(-60, 60); }
  if (qcPhase == 3 && qcCount >= 25) {
    stopMotors();
    qcPhase = 0; qcCount = 0;
    calDone = true;
    saveEEPROM();
  }
}

// Launch: reset all state and go FULL SEND
void launchRobot() {
  noInterrupts();
    encLeft  = 0;
    encRight = 0;
  interrupts();
  lastEncLeft  = 0;
  lastEncRight = 0;

  pidInteg   = 0;
  pidPrevErr = 0;
  pidDeriv   = 0;
  curLeft    = 0;
  curRight   = 0;
  lineLost   = false;
  inGap      = false;
  xCount     = 0;
  distanceMM = 0.0f;
  distanceM  = 0.0f;
  startMs    = millis();
  lapMs      = 0;

  digitalWrite(LED_BUILTIN, LOW);
  digitalWrite(STBY, HIGH);
  state = ST_RUNNING;
}

// ─── RUNNING ───────────────────────────────
void handleRunning() {
  lapMs = millis() - startMs;

  if (stopPressed) { stopPressed = false; emergencyStop(); return; }

  readSensors();

  if (detectFinish()) { state = ST_FINISHED; return; }

  computePID();

  int spd = dynamicSpeed();
  leftSpeed  = constrain(spd + (int)pidOut, -maxSpeed, maxSpeed);
  rightSpeed = constrain(spd - (int)pidOut, -maxSpeed, maxSpeed);

  curLeft  = rampVal(curLeft,  leftSpeed);
  curRight = rampVal(curRight, rightSpeed);

  setMotors(curLeft, curRight);
}

// ─── LOST LINE ─────────────────────────────
void handleLost() {
  if (stopPressed) { stopPressed = false; emergencyStop(); return; }

  readSensors();

  if (!allWhite()) {
    lineLost = false;
    inGap    = false;
    state    = ST_RUNNING;
    return;
  }

  if (inGap && (millis() - gapTime < GAP_HOLD_MS)) {
    int gs = baseSpeed * 55 / 100;
    setMotors(gs, gs);
    return;
  }

  inGap = false;

  if (millis() - lostTime > LOST_TIMEOUT_MS) {
    state    = ST_RECOVERY;
    recPhase = 0;
    recTimer = millis();
    return;
  }

  int ss = baseSpeed * 50 / 100;
  if (lastDir < 0)      setMotors(-ss, ss);
  else if (lastDir > 0) setMotors(ss, -ss);
  else                  setMotors(ss, ss);
}

// ─── RECOVERY ──────────────────────────────
void handleRecovery() {
  if (stopPressed) { stopPressed = false; emergencyStop(); return; }

  readSensors();
  if (!allWhite()) { state = ST_RUNNING; return; }

  uint32_t el  = millis() - recTimer;
  int      spd = baseSpeed * 60 / 100;

  switch (recPhase) {
    case 0:
      setMotors(-spd, -spd);
      if (el > 280) { recPhase = 1; recTimer = millis(); }
      break;
    case 1:
      if (lastDir >= 0) setMotors(spd, -spd);
      else              setMotors(-spd, spd);
      if (el > 550) { recPhase = 2; recTimer = millis(); }
      break;
    case 2:
      if (lastDir >= 0) setMotors(-spd, spd);
      else              setMotors(spd, -spd);
      if (el > 750) { state = ST_ERROR; }
      break;
  }
}

// ─── FINISHED ──────────────────────────────
void handleFinished() {
  stopMotors();
  lapMs      = millis() - startMs;
  distanceM  = distanceMM / 1000.0f;

  bool newRecord = (bestLap == 0 || lapMs < bestLap);
  if (newRecord) {
    bestLap  = lapMs;
    bestDist = distanceM;
    saveEEPROM();
  }

  // Victory flash
  for (uint8_t i = 0; i < 10; i++) {
    digitalWrite(LED_BUILTIN, HIGH); delay(80);
    digitalWrite(LED_BUILTIN, LOW);  delay(80);
  }

  // Show result for 5s, then back to IDLE
  drawResultScreen(newRecord);
  delay(5000);

  state = ST_IDLE;
}

// ─── ERROR ─────────────────────────────────
void handleError() {
  stopMotors();
  static uint32_t errBlink = 0;
  if (millis() - errBlink > 150) {
    errBlink = millis();
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }
  if (stopPressed) {
    stopPressed = false;
    state = ST_IDLE;
  }
}


// ╔══════════════════════════════════════════╗
//   DISTANCE TRACKING
// ╚══════════════════════════════════════════╝
void updateDistance() {
  if (state != ST_RUNNING && state != ST_LOST && state != ST_RECOVERY) return;

  // Average of both encoders → linear distance
  int32_t el, er;
  noInterrupts();
    el = encLeft;
    er = encRight;
  interrupts();

  int32_t avgPulses = (el + er) / 2;
  distanceMM = (float)avgPulses * MM_PER_PULSE;
  distanceM  = distanceMM / 1000.0f;
}


// ╔══════════════════════════════════════════╗
//   SENSOR FUNCTIONS
// ╚══════════════════════════════════════════╝
void readSensors() {
  long wSum = 0, wTot = 0;

  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    uint16_t raw = analogRead(SENSOR_PINS[i]);
    sensorRaw[i] = raw;

    uint16_t rng = sensorMax[i] - sensorMin[i];
    if (rng < 50) rng = 50;
    int16_t norm = (int32_t)(raw - sensorMin[i]) * 1000 / rng;
    norm = constrain(norm, 0, 1000);
    sensorNorm[i] = (uint16_t)norm;

    uint16_t val = (currentMode == MODE_WHITE_LINE)
                   ? (1000 - sensorNorm[i]) : sensorNorm[i];

    if (val > 200) wSum += (long)val * i * 1000L;
    wTot += val;
  }

  if (wTot < 50) {
    if (!lineLost) {
      lineLost = true;
      lostTime = millis();
      gapTime  = millis();
      inGap    = true;
    }
    if (state == ST_RUNNING) state = ST_LOST;
  } else {
    linePos  = (int16_t)(wSum / wTot);
    lastPos  = linePos;
    lineLost = false;
    inGap    = false;

    if      (linePos < CENTER_POS - 350) lastDir = -1;
    else if (linePos > CENTER_POS + 350) lastDir =  1;
    else                                 lastDir  = 0;
  }
}

bool allWhite() {
  for (uint8_t i = 0; i < NUM_SENSORS; i++)
    if (sensorNorm[i] > 300) return false;
  return true;
}

bool allBlack() {
  uint8_t cnt = 0;
  for (uint8_t i = 0; i < NUM_SENSORS; i++)
    if (sensorNorm[i] > 650) cnt++;
  return cnt >= NUM_SENSORS - 1;
}

bool detectFinish() {
  static uint8_t finCnt = 0;
  if (allBlack()) {
    finCnt++;
    if (finCnt >= 4 && xCount >= 1 && lapMs > 3000) return true;
  } else {
    if (finCnt > 0) finCnt--;
  }
  return false;
}


// ╔══════════════════════════════════════════╗
//   PID
// ╚══════════════════════════════════════════╝
void computePID() {
  pidErr = (float)(CENTER_POS - linePos);

  pidInteg += pidErr;
  if (pidInteg >  INTEGRAL_LIMIT) pidInteg =  INTEGRAL_LIMIT;
  if (pidInteg < -INTEGRAL_LIMIT) pidInteg = -INTEGRAL_LIMIT;

  float rawD = pidErr - pidPrevErr;
  pidDeriv   = DERIV_ALPHA * rawD + (1.0f - DERIV_ALPHA) * pidDeriv;

  pidOut     = Kp * pidErr + Ki * pidInteg + Kd * pidDeriv;
  pidPrevErr = pidErr;
}

int dynamicSpeed() {
  float absErr = pidErr < 0 ? -pidErr : pidErr;
  int   spd;

  if      (absErr < STRAIGHT_THR) spd = min(maxSpeed, baseSpeed + 40);  // FULL BLAST
  else if (absErr < CURVE_THR)    spd = baseSpeed;
  else if (absErr < SHARP_THR)    spd = baseSpeed * 78 / 100;
  else                            spd = baseSpeed * 58 / 100;

  if (currentMode == MODE_FAST)       spd = min(255, spd + 40);
  if (currentMode == MODE_PRECISION)  spd = max(60,  spd - 40);

  return spd;
}


// ╔══════════════════════════════════════════╗
//   ENCODER SPEED MEASUREMENT
// ╚══════════════════════════════════════════╝
void updateSpeed() {
  if (millis() - lastSpeedTime < SPEED_INTERVAL) return;
  uint32_t dt = millis() - lastSpeedTime;
  lastSpeedTime = millis();

  int32_t dL, dR;
  noInterrupts();
    dL = encLeft  - lastEncLeft;
    dR = encRight - lastEncRight;
    lastEncLeft  = encLeft;
    lastEncRight = encRight;
  interrupts();

  rpmLeft  = (float)dL / ENCODER_PPR / dt * 60000.0f;
  rpmRight = (float)dR / ENCODER_PPR / dt * 60000.0f;
}


// ╔══════════════════════════════════════════╗
//   MOTOR CONTROL
// ╚══════════════════════════════════════════╝
void setMotors(int L, int R) {
  digitalWrite(STBY, HIGH);

  if (L >= 0) { digitalWrite(ML_IN1, HIGH); digitalWrite(ML_IN2, LOW); }
  else         { digitalWrite(ML_IN1, LOW);  digitalWrite(ML_IN2, HIGH); L = -L; }
  analogWrite(ML_PWM, constrain(L, 0, 255));

  if (R >= 0) { digitalWrite(MR_IN1, HIGH); digitalWrite(MR_IN2, LOW); }
  else         { digitalWrite(MR_IN1, LOW);  digitalWrite(MR_IN2, HIGH); R = -R; }
  analogWrite(MR_PWM, constrain(R, 0, 255));
}

void stopMotors() {
  analogWrite(ML_PWM, 0);
  analogWrite(MR_PWM, 0);
  digitalWrite(STBY, LOW);
  curLeft  = 0;
  curRight = 0;
}

void emergencyStop() {
  stopMotors();
  state = ST_IDLE;
}

int rampVal(int cur, int tgt) {
  if (cur < tgt) return min(cur + RAMP_STEP, tgt);
  if (cur > tgt) return max(cur - RAMP_STEP, tgt);
  return cur;
}


// ╔══════════════════════════════════════════╗
//   EEPROM
// ╚══════════════════════════════════════════╝
void saveEEPROM() {
  uint16_t magic = EE_MAGVAL;
  EEPROM.put(EE_MAGIC, magic);
  EEPROM.put(EE_KP,    Kp);
  EEPROM.put(EE_KD,    Kd);
  EEPROM.put(EE_KI,    Ki);
  EEPROM.write(EE_BSPD, (uint8_t)baseSpeed);
  EEPROM.write(EE_MSPD, (uint8_t)maxSpeed);
  EEPROM.write(EE_MODE, (uint8_t)currentMode);
  EEPROM.put(EE_BEST,   bestLap);
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    EEPROM.put(EE_CMIN + i * 2, sensorMin[i]);
    EEPROM.put(EE_CMAX + i * 2, sensorMax[i]);
  }
}

void loadEEPROM() {
  uint16_t magic;
  EEPROM.get(EE_MAGIC, magic);
  if (magic != EE_MAGVAL) return;

  EEPROM.get(EE_KP, Kp);
  EEPROM.get(EE_KD, Kd);
  EEPROM.get(EE_KI, Ki);
  baseSpeed   = EEPROM.read(EE_BSPD);
  maxSpeed    = EEPROM.read(EE_MSPD);
  currentMode = (Mode)EEPROM.read(EE_MODE);
  EEPROM.get(EE_BEST, bestLap);
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    EEPROM.get(EE_CMIN + i * 2, sensorMin[i]);
    EEPROM.get(EE_CMAX + i * 2, sensorMax[i]);
  }
  calDone = true;
}


// ╔══════════════════════════════════════════╗
//   OLED DISPLAY
// ╚══════════════════════════════════════════╝

void showSplash() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(8,  4); oled.print(F("LINE FOLLOWER v4"));
  oled.drawLine(0, 13, 127, 13, SSD1306_WHITE);
  oled.setCursor(5,  18); oled.print(F("Hold START to arm"));
  oled.setCursor(5,  28); oled.print(F("Release to LAUNCH"));
  oled.setCursor(5,  38); oled.print(F("STOP = emergency"));
  oled.setCursor(20, 52); oled.print(F("[ READY ]"));
  oled.display();
  delay(2000);
}

void drawDisplay() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);

  switch (state) {

    // ── IDLE ─────────────────────────────
    case ST_IDLE:
      oled.setCursor(8,  0); oled.print(F("LINE FOLLOWER v4"));
      oled.drawLine(0, 9, 127, 9, SSD1306_WHITE);
      oled.setCursor(0, 14); oled.print(F("Mode: "));
      oled.print((__FlashStringHelper*)pgm_read_word(&modeStr[currentMode]));
      oled.setCursor(0, 26); oled.print(F("Hold START to arm"));
      oled.setCursor(0, 36); oled.print(F("STOP = next mode"));
      if (bestLap > 0) {
        oled.setCursor(0, 50); oled.print(F("Best: ")); printMs(bestLap);
        oled.setCursor(0, 58); oled.print(F("Dist: ")); oled.print(bestDist, 2); oled.print(F("m"));
      } else {
        oled.setCursor(15, 52); oled.print(F("No record yet"));
      }
      break;

    // ── ARMED ────────────────────────────
    case ST_ARMED: {
      // Big centred ARMED text that pulses
      oled.setTextSize(2);
      oled.setCursor(16, 4);
      oled.print(F("ARMED"));
      oled.setTextSize(1);
      oled.drawLine(0, 22, 127, 22, SSD1306_WHITE);

      // Animated progress bar (fills while held)
      static uint32_t armStart = 0;
      if (armStart == 0) armStart = millis();
      uint32_t held = millis() - armStart;
      int barW = min(126, (int)(held / 20));  // fills over ~2.5s
      oled.drawRect(1, 27, 126, 8, SSD1306_WHITE);
      oled.fillRect(1, 27, barW, 8, SSD1306_WHITE);

      oled.setCursor(10, 40);
      oled.print(F("Release = LAUNCH!"));

      if (!calDone) {
        oled.setCursor(10, 52); oled.print(F("Calibrating..."));
      } else {
        oled.setCursor(20, 52); oled.print(F("CAL OK  GO GO!"));
      }
      break;
    }

    // ── RUNNING / LOST / RECOVERY ────────
    case ST_RUNNING:
    case ST_LOST:
    case ST_RECOVERY:
      drawRunning();
      break;

    // ── FINISHED ─────────────────────────
    case ST_FINISHED:
      drawResultScreen(bestLap == lapMs);
      break;

    // ── ERROR ────────────────────────────
    case ST_ERROR:
      oled.setCursor(30, 10); oled.print(F("!! ERROR !!"));
      oled.setCursor(5,  26); oled.print(F("Line lost/timeout"));
      oled.setCursor(10, 44); oled.print(F("STOP to reset"));
      break;

    default: break;
  }

  oled.display();
}

void drawRunning() {
  const char* stLbl = (state == ST_RUNNING)  ? "RUN" :
                      (state == ST_LOST)      ? "LOST" : "REC";
  oled.setCursor(0, 0);
  oled.print(stLbl);
  oled.print(F(" "));
  oled.print((__FlashStringHelper*)pgm_read_word(&modeStr[currentMode]));
  oled.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  oled.setCursor(0, 11);
  oled.print(F("T:")); printMs(lapMs);
  oled.print(F(" B:")); printMs(bestLap);

  oled.setCursor(0, 21);
  oled.print(F("E:")); oled.print((int)pidErr);
  oled.print(F(" O:")); oled.print((int)pidOut);

  oled.setCursor(0, 31);
  oled.print(F("L:")); oled.print(curLeft);
  oled.print(F(" R:")); oled.print(curRight);

  oled.setCursor(0, 41);
  // Distance in metres
  oled.print(F("Dist:")); oled.print(distanceM, 2); oled.print(F("m"));

  // Sensor bar graph (bottom 10px)
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    int h = map(sensorNorm[i], 0, 1000, 0, 10);
    oled.fillRect(i * 21 + 1, 63 - h, 19, h, SSD1306_WHITE);
  }
}

void drawResultScreen(bool isRecord) {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);

  oled.setCursor(28, 0);  oled.print(F("-- RESULT --"));
  oled.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  oled.setCursor(0, 12);
  oled.print(F("Time : ")); printMs(lapMs);

  oled.setCursor(0, 22);
  oled.print(F("Dist : ")); oled.print(distanceM, 2); oled.print(F(" m"));

  oled.setCursor(0, 34);
  oled.print(F("Best : ")); printMs(bestLap);

  oled.setCursor(0, 44);
  oled.print(F("Bst D: ")); oled.print(bestDist, 2); oled.print(F(" m"));

  if (isRecord) {
    oled.setCursor(8, 56);
    oled.print(F("** NEW RECORD!! **"));
  } else {
    oled.setCursor(20, 56);
    oled.print(F("Hold START again"));
  }

  oled.display();
}

// Print mm:ss.ms
void printMs(uint32_t ms) {
  uint8_t  m   = ms / 60000;
  uint8_t  s   = (ms / 1000) % 60;
  uint16_t ms3 = ms % 1000;
  if (m < 10)   oled.print('0');
  oled.print(m);   oled.print(':');
  if (s < 10)   oled.print('0');
  oled.print(s);   oled.print('.');
  if (ms3 < 100) oled.print('0');
  if (ms3 < 10)  oled.print('0');
  oled.print(ms3);
}
